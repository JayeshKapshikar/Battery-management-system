#include <cassert>
#include <cstdio>
#include "../firmware/bms_analysis.h"
using namespace bms;

int main() {
  Analyzer a;
  uint16_t mv[CELL_COUNT];
  auto fill = [&](uint16_t spread) {
    for (size_t i = 0; i < CELL_COUNT; ++i) mv[i] = 3700;
    mv[0] = 3700 - spread;
    mv[CELL_COUNT - 1] = 3710;
  };
  fill(30);
  const Report& r = a.update(mv, 50, 0);
  assert(r.weakest == 0 && r.strongest == CELL_COUNT - 1);
  assert(r.imbalanceMv == 40 && !r.imbalanced && r.trend == Trend::Unknown);
  assert(adaptiveThresholdMv(10, 0) == 80 && adaptiveThresholdMv(90, 0) == 60);
  assert(adaptiveThresholdMv(50, 1) == 60 && adaptiveThresholdMv(50, 9) == 100);
  for (int i = 0; i < 8; ++i) { fill(30 + i * 10); a.update(mv, 50, 0); }
  assert(r.trend == Trend::Increasing && r.imbalanced);
  for (int i = 0; i < 8; ++i) { fill(100 - i * 10); a.update(mv, 50, 0); }
  assert(r.trend == Trend::Decreasing);
  for (int i = 0; i < 8; ++i) { fill(20); a.update(mv, 50, 0); }
  assert(r.trend == Trend::Stable);
  mv[0] = 0;
  a.update(mv, 50, 0);
  assert(!r.valid && !r.imbalanced && r.trend == Trend::Unknown);
  std::printf("PASS cells=%zu Report=%zuB Analyzer=%zuB\n", CELL_COUNT, sizeof(Report), sizeof(Analyzer));
}
