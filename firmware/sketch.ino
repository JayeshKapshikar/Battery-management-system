#include <Arduino.h>
#include "bms_analysis.h"
#include "protection.h"
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "lcd_engine.h"

const uint8_t CELL_PINS[4] = {34, 35, 32, 33};
const uint8_t SOC_PIN = 36, LOAD_PIN = 39, RELAY_PIN = 26, CLEAR_PIN = 25;

LiquidCrystal_I2C lcd(0x27, 16, 2);
void lcdWrite(uint8_t col, uint8_t row, const char* s) { lcd.setCursor(col, row); lcd.print(s); }
LcdEngine screen(lcdWrite);
bms::Cause shownFault = bms::Cause::None;   // stays until CLEAR is pressed
uint32_t lastDraw, pageStart;
uint8_t page = 0;

void logChange(uint32_t ms, bms::State from, bms::State to, bms::Cause c) {
  Serial.printf("[%lu ms] %s -> %s (%s)\n", (unsigned long)ms,
                bms::stateName(from), bms::stateName(to), bms::causeName(c));
  if (to == bms::State::Tripped) shownFault = c;
}

bms::Analyzer analyzer;
bms::Protection protection(logChange);
uint16_t mv[bms::CELL_COUNT];
char inject = 'c';
uint16_t frozenValue;
uint32_t lastSample, lastPrint, tick;

void render() {
  char a[24], b[24];
  const bms::Report& r = analyzer.report();
  if (shownFault != bms::Cause::None) {
    snprintf(a, sizeof a, "!! FAULT !!");
    snprintf(b, sizeof b, "%s", bms::causeName(shownFault));
  } else if (page == 0) {                      // battery status
    snprintf(a, sizeof a, "SoC %u%% d=%umV", r.socPercent, r.imbalanceMv);
    snprintf(b, sizeof b, "Low C%u High C%u", unsigned(r.weakest + 1), unsigned(r.strongest + 1));
  } else if (page == 1) {                      // system state
    snprintf(a, sizeof a, "Relay %s", protection.relayClosed() ? "ON" : "OFF");
    snprintf(b, sizeof b, "%s", bms::stateName(protection.state()));
  } else {                                     // telemetry
    snprintf(a, sizeof a, "Load %.1fC", r.dischargeC);
    snprintf(b, sizeof b, "Up %lus", (unsigned long)(millis() / 1000));
  }
  screen.show(0, a);
  screen.show(1, b);
}

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(CLEAR_PIN, INPUT_PULLUP);
  lcd.init();
  lcd.backlight();
  Serial.println("Type: f=freeze o=out-of-range n=noise spike c=clear");
}

void loop() {
  uint32_t now = millis();
  if (Serial.available()) {
    char k = Serial.read();
    if (k == 'f' || k == 'o' || k == 'n' || k == 'c') {
      inject = k;
      frozenValue = mv[0];
      Serial.printf("Inject: %c\n", k);
    }
  }
  if (now - pageStart >= 3000) { pageStart = now; page = (page + 1) % 3; }
  if (now - lastDraw >= 250) { lastDraw = now; render(); }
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
  bms::Cause before = shownFault;
  protection.update(mv, load, now);
  // Clear works only after the fault is gone (RECOVERY or NORMAL).
  if (digitalRead(CLEAR_PIN) == LOW && (protection.state() == bms::State::Recovery ||
                                        protection.state() == bms::State::Normal))
    shownFault = bms::Cause::None;
  if (shownFault != before) render();          // show or remove fault screen at once
  digitalWrite(RELAY_PIN, protection.relayClosed());

  if (now - lastPrint >= 1000) {
    lastPrint = now;
    uint8_t soc = map(analogRead(SOC_PIN), 0, 4095, 0, 100);
    const bms::Report& r = analyzer.update(mv, soc, load);
    Serial.printf("diff=%umV limit=%umV trend=%s state=%s\n", r.imbalanceMv,
                  r.thresholdMv, bms::trendName(r.trend), bms::stateName(protection.state()));
  }
}
