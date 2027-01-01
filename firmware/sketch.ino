#include "blynk_config.h"      // must come before Blynk
#include <Arduino.h>
#include "bms_analysis.h"
#include "protection.h"
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "lcd_engine.h"
#include "fsm.h"
#include "network.h"

const uint8_t CELL_PINS[4] = {34, 35, 32, 33};
const uint8_t SOC_PIN = 36, LOAD_PIN = 39, RELAY_PIN = 26, CLEAR_PIN = 25, FEEDBACK_PIN = 27;
bool relayCmd = false, commLost = false, relayFault = false;
uint8_t mismatch = 0;
char shownId[17] = "";

LiquidCrystal_I2C lcd(0x27, 16, 2);
void lcdWrite(uint8_t col, uint8_t row, const char* s) { lcd.setCursor(col, row); lcd.print(s); }
LcdEngine screen(lcdWrite);
bool faultScreen = false;                    // stays until CLEAR is pressed
uint32_t lastDraw, pageStart;
uint8_t page = 0;

void logChange(uint32_t ms, bms::State from, bms::State to, bms::Cause c) {
  Serial.printf("[%lu ms] %s -> %s (%s)\n", (unsigned long)ms,
                bms::stateName(from), bms::stateName(to), bms::causeName(c));
}

bms::Analyzer analyzer;
bms::Protection protection(logChange);
void logSystem(uint32_t ms, bms::SysState from, bms::SysState to, uint8_t f, int cell) {
  Serial.printf("LOG,ms=%lu,from=%s,to=%s,fault=0x%02X,cell=%d\n", (unsigned long)ms,
                bms::sysName(from), bms::sysName(to), f, cell);
  if (to == bms::FAILSAFE || to == bms::SHUTDOWN) {
    faultScreen = true;
    snprintf(shownId, sizeof shownId, "ID 0x%02X cell %d", f, cell);
  }
}
bms::Fsm fsm(logSystem);
uint16_t mv[bms::CELL_COUNT];
char inject = 'c';
uint16_t frozenValue;
uint32_t lastSample, lastPrint, tick;

void render() {
  char a[24], b[24];
  const bms::Report& r = analyzer.report();
  if (faultScreen) {
    if (fsm.allowRelay()) snprintf(a, sizeof a, "FIXED: PRESS CLR");
    else snprintf(a, sizeof a, "FAULT %s", bms::sysName(fsm.state()));
    snprintf(b, sizeof b, "%s", shownId);
  } else if (page == 0) {                      // battery status
    snprintf(a, sizeof a, "SoC %u%% d=%umV", r.socPercent, r.imbalanceMv);
    snprintf(b, sizeof b, "Low C%u High C%u", unsigned(r.weakest + 1), unsigned(r.strongest + 1));
  } else if (page == 1) {                      // system state
    snprintf(a, sizeof a, "Relay %s", relayCmd ? "ON" : "OFF");
    snprintf(b, sizeof b, "%s", bms::sysName(fsm.state()));
  } else {                                     // telemetry
    snprintf(a, sizeof a, "Load %.1fC", r.dischargeC);
    snprintf(b, sizeof b, "Up %lus", (unsigned long)(millis() / 1000));
  }
  screen.show(0, a);
  screen.show(1, b);
}

// Queue an event only when something meaningful changes.
void checkEvents(uint32_t now) {
  static Snapshot last{};
  static bool first = true;
  const bms::Report& r = analyzer.report();
  Snapshot s{};
  s.ms = now;
  if (r.cellMv[0] == 0) return;   // wait for the first analysis
for (int i = 0; i < 4 && i < (int)bms::CELL_COUNT; ++i) s.mv[i] = r.cellMv[i];
  s.weak = r.weakest + 1;
  s.strong = r.strongest + 1;
  s.relay = relayCmd;
  s.state = fsm.state();
  s.fault = fsm.faults();
  bool rising = r.trend == bms::Trend::Increasing;
  s.risk = bms::riskScore(r.imbalanceMv, r.thresholdMv, rising, analytics.recent(now),
                          r.socPercent, s.state);
  s.health = bms::healthIndex(r.imbalanceMv, r.thresholdMv, rising, analytics.faults());
  s.faultCount = analytics.faults();
  bool changed = first || s.relay != last.relay || s.state != last.state || s.fault != last.fault || abs((int)s.risk - (int)last.risk) >= 10;
  if (now - last.ms >= 30000) changed = true;   // heartbeat for graphs and uptime
  for (int i = 0; i < 4; ++i)
    if (abs((int)s.mv[i] - (int)last.mv[i]) >= 50 && now - last.ms >= 1000) changed = true;
  if (!changed) return;
  first = false;
  s.seq = ++seqNo;
  s.madeOffline = !online();
  queue.push(s);
  last = s;
  Serial.printf("EVENT #%lu queued, depth=%u dropped=%lu\n", (unsigned long)s.seq,
                (unsigned)queue.depth(), (unsigned long)queue.dropped());
}

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(CLEAR_PIN, INPUT_PULLUP);
  pinMode(FEEDBACK_PIN, INPUT);
  lcd.init();
  lcd.backlight();
  WiFi.mode(WIFI_STA);
  Blynk.config(BLYNK_AUTH_TOKEN);
  Serial.println("Type: f=freeze o=range n=noise h=comm loss m=relay mismatch c=clear r=reset");
}

void loop() {
  uint32_t now = millis();
  if (Serial.available()) {
    char k = Serial.read();
    if (k == 'h') commLost = true;
    if (k == 'w') {
      outage = !outage;
      if (outage) WiFi.disconnect();
      Serial.println(outage ? "Network OFF" : "Network ON");
    }
    if (k == 'm') relayFault = true;
    if (k == 'r') fsm.reset(now);
    if (k == 'f' || k == 'o' || k == 'n' || k == 'c') {
      if (k == 'c') commLost = relayFault = false;
      inject = k;
      frozenValue = mv[0];
      Serial.printf("Inject: %c\n", k);
    }
  }
  if (now - pageStart >= 3000) { pageStart = now; page = (page + 1) % 3; }
  if (now - lastDraw >= 250) { lastDraw = now; render(); }
  netUpdate(now);
  netSend(now);
  if (now - lastSample < 100) return;
  lastSample = now;
  ++tick;

  for (size_t i = 0; i < bms::CELL_COUNT; ++i) {
    uint16_t v = i < 4 ? map(analogRead(CELL_PINS[i]), 0, 4095, 1000, 4500)
                       : 3700 + (i % 4) * 5;
    mv[i] = v + (tick + i) % 3;        // small jitter, like real ADC noise
  }
  if (inject == 'f') mv[0] = frozenValue;
  if (inject == 'o') mv[0] = 5500;
  if (inject == 'n') { mv[0] += 600; inject = 'c'; }   // one sample only

  float load = analogRead(LOAD_PIN) * 3.0f / 4095.0f;
  bool before = faultScreen;
  protection.update(mv, load, now);
  // Clear works only after verification (DEGRADED or NORMAL).
  if (digitalRead(CLEAR_PIN) == LOW && fsm.allowRelay())
    faultScreen = false;
  if (faultScreen != before) render();          // show or remove fault screen at once

  // Relay feedback must match the last command ('m' fakes a wrong feedback).
  bool feedback = digitalRead(FEEDBACK_PIN) ^ relayFault;
  if (feedback != relayCmd) { if (mismatch < 3) ++mismatch; } else mismatch = 0;

  // Find the source of each fault.
  uint8_t faults = bms::F_NONE;
  bms::Cause why = protection.cause();
  int cell = 0;
  if (why != bms::Cause::None) {
    cell = protection.faultCell();
    faults |= (why == bms::Cause::Range || why == bms::Cause::Frozen) ? bms::F_ADC : bms::F_CELL;
  }
  if (mismatch >= 3) faults |= bms::F_RELAY;
  if (commLost) faults |= bms::F_COMM;

  bms::Event e = bms::EV_OK;
  if (commLost || analyzer.report().imbalanced || protection.state() == bms::State::Pending) e = bms::EV_WARN;
  if (protection.state() == bms::State::Tripped) e = bms::EV_CRIT;
  if (mismatch >= 3) e = bms::EV_FATAL;
  fsm.update(e, faults, cell, now);

  relayCmd = protection.relayClosed() && fsm.allowRelay();
  digitalWrite(RELAY_PIN, relayCmd);
  analytics.track(fsm.state(), fsm.faults(), now);
  checkEvents(now);

  if (now - lastPrint >= 1000) {
    lastPrint = now;
    uint8_t soc = map(analogRead(SOC_PIN), 0, 4095, 0, 100);
    const bms::Report& r = analyzer.update(mv, soc, load);
    Serial.printf("diff=%umV limit=%umV trend=%s state=%s\n", r.imbalanceMv,
                  r.thresholdMv, bms::trendName(r.trend), bms::stateName(protection.state()));
  }
}
