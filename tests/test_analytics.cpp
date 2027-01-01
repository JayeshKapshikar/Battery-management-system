#include <cassert>
#include "../firmware/analytics.h"
using namespace bms;
int main() {
  Analytics a;
  a.track(FAILSAFE, F_CELL, 5000);
  a.track(SHUTDOWN, F_RELAY, 6000);
  assert(a.faults() == 1 && a.recent(7000) == 1 && a.recent(700000) == 0);
  for (int i = 0; i < 20; ++i) { a.track(NORMAL, 0, i); a.track(FAILSAFE, F_ADC, i); }
  assert(a.faults() == 21 && strlen(a.history()) < 100);
  assert(riskScore(0, 40, false, 0, 50, NORMAL) == 0);
  assert(riskScore(500, 40, true, 3, 10, FAILSAFE) == 100);
  assert(healthIndex(0, 40, false, 0) == 100 && healthIndex(500, 40, true, 50) == 10);
  puts("PASS analytics");
}
