#pragma once
#include "blynk_config.h"
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include "telemetry.h"
#include "analytics.h"

bms::Analytics analytics;

EventQueue queue;
bool outage = false;               // 'w' key simulates a network outage

// Non-blocking Wi-Fi state machine.
enum NetState { NET_START, NET_CONNECTING, NET_UP, NET_WAIT };
NetState net = NET_START;
uint32_t netSince = 0, lastSend = 0, seqNo = 0;

bool online() { return net == NET_UP && Blynk.connected(); }

void netUpdate(uint32_t now) {
  bool up = !outage && WiFi.status() == WL_CONNECTED;
  switch (net) {
    case NET_START:
      if (!outage) { WiFi.begin("Wokwi-GUEST", "", 6); net = NET_CONNECTING; netSince = now; }
      break;
    case NET_CONNECTING:
      if (up) { net = NET_UP; Serial.println("WiFi up"); }
      else if (now - netSince > 10000) { net = NET_WAIT; netSince = now; }
      break;
    case NET_UP:
      if (!up) { net = NET_WAIT; netSince = now; Serial.println("WiFi lost"); }
      else Blynk.run();
      break;
    case NET_WAIT:                 // retry after 3 s
      if (now - netSince > 3000) { WiFi.disconnect(); net = NET_START; }
      break;
  }
}

// Send one queued event per second, oldest first.
void netSend(uint32_t now) {
  if (!online() || !queue.depth() || now - lastSend < 1000) return;
  lastSend = now;
  const Snapshot& s = queue.front();
  bool old = s.madeOffline || now - s.ms > 3000;
  for (int i = 0; i < 4; ++i) Blynk.virtualWrite(i, s.mv[i]);
  char text[48];
  snprintf(text, sizeof text, "Weak C%u / Strong C%u", s.weak, s.strong);
  Blynk.virtualWrite(V4, text);
  Blynk.virtualWrite(V5, s.relay);
  snprintf(text, sizeof text, "%s fault=0x%02X", bms::sysName((bms::SysState)s.state), s.fault);
  Blynk.virtualWrite(V6, text);
  Blynk.virtualWrite(V7, WiFi.RSSI());
  Blynk.virtualWrite(V8, (int)queue.depth() - 1);
  snprintf(text, sizeof text, "%s #%lu age %lus", old ? "QUEUED" : "LIVE",
           (unsigned long)s.seq, (unsigned long)((now - s.ms) / 1000));
  Blynk.virtualWrite(V9, text);
  // Analytics pins (colours match the Task 4 states)
  const char* colour[] = {"#23C48E", "#ED9D00", "#D3435C", "#8B0000"};
  const char* icon[] = {"[OK]", "[!]", "[!!]", "[X]"};
  Blynk.virtualWrite(V10, s.risk);
  Blynk.virtualWrite(V11, s.health);
  Blynk.virtualWrite(V12, s.faultCount);
  Blynk.virtualWrite(V13, (unsigned long)(s.ms / 1000));
  Blynk.virtualWrite(V14, bms::advice(s.state, s.fault, s.risk));
  snprintf(text, sizeof text, "%s %s", icon[s.state], bms::sysName((bms::SysState)s.state));
  Blynk.virtualWrite(V15, text);
  Blynk.setProperty(V15, "color", colour[s.state]);
  Blynk.virtualWrite(V16, analytics.history());
  snprintf(text, sizeof text, "%s #%lu age %lus", old ? "QUEUED" : "LIVE",
           (unsigned long)s.seq, (unsigned long)((now - s.ms) / 1000));
  Serial.printf("SEND %s, left=%u\n", text, (unsigned)(queue.depth() - 1));
  queue.pop();
}
