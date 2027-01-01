#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "fsm.h"

namespace bms {
// state: 0 NORMAL, 1 DEGRADED, 2 FAILSAFE, 3 SHUTDOWN
class Analytics {
 public:
  // Call on every loop sample; counts a fault each time FAILSAFE/SHUTDOWN is entered.
  void track(uint8_t state, uint8_t fault, uint32_t now) {
    if (state == last_) return;
    if (state >= FAILSAFE) {
      if (last_ < FAILSAFE) { times_[count_ % 3] = now; ++count_; }
      // newest entry first, keep about three
      char line[40], old[sizeof history_];
      snprintf(line, sizeof line, "%lus %s 0x%02X; ", (unsigned long)(now / 1000),
               sysName((SysState)state), fault);
      strcpy(old, history_);
      snprintf(history_, sizeof history_, "%s%.60s", line, old);
    }
    last_ = state;
  }
  unsigned faults() const { return count_; }
  unsigned recent(uint32_t now) const {          // faults in last 10 minutes (max 3)
    unsigned n = 0;
    for (unsigned i = 0; i < 3 && i < count_; ++i) n += now - times_[i] <= 600000UL;
    return n;
  }
  const char* history() const { return history_[0] ? history_ : "No faults yet"; }

 private:
  uint8_t last_ = 0;
  unsigned count_ = 0;
  uint32_t times_[3]{};
  char history_[100] = "";
};

inline int imbalancePoints(uint16_t diff, uint16_t limit, int maxPts) {
  int p = limit ? (int)((uint32_t)diff * maxPts / limit) : 0;
  return p > maxPts ? maxPts : p;
}
// 0 = safe, 100 = very risky
inline int riskScore(uint16_t diff, uint16_t limit, bool rising, unsigned recentFaults,
                     uint8_t soc, uint8_t state) {
  int r = imbalancePoints(diff, limit, 30) + (rising ? 10 : 0) + (int)recentFaults * 10;
  r += soc < 20 ? 15 : (soc > 90 ? 10 : 0);
  if (state >= FAILSAFE) r += 15;
  return r > 100 ? 100 : r;
}
// Simple health index, not a measured State of Health.
inline int healthIndex(uint16_t diff, uint16_t limit, bool rising, unsigned faults) {
  int f = faults > 8 ? 40 : (int)faults * 5;
  return 100 - imbalancePoints(diff, limit, 40) - f - (rising ? 10 : 0);
}
inline const char* advice(uint8_t state, uint8_t fault, int risk) {
  if (state == SHUTDOWN) return "Check relay wiring, then reset.";
  if (fault & F_ADC && state != NORMAL) return "Check voltage sensors and ADC wiring.";
  if (fault & F_CELL && state != NORMAL) return "Inspect the flagged cell before use.";
  if (fault & F_COMM && state != NORMAL) return "Check the communication link.";
  if (risk >= 50) return "Balance cells and reduce load.";
  if (risk >= 25) return "Monitor imbalance closely.";
  return "Battery OK. No action needed.";
}
}
