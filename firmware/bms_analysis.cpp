#include "bms_analysis.h"

namespace bms {

uint16_t adaptiveThresholdMv(uint8_t soc, float c) {
  // Voltage changes steeply near empty and full, so allow more spread there.
  uint16_t base = soc < 20 ? 80 : (soc > 80 ? 60 : 40);
  // Load adds IR-drop differences: +20 mV per 1C, capped at 3C.
  if (!(c > 0)) c = 0;
  if (c > 3) c = 3;
  return base + static_cast<uint16_t>(c * 20.0f + 0.5f);
}

const char* trendName(Trend t) {
  switch (t) {
    case Trend::Stable:     return "STABLE";
    case Trend::Increasing: return "INCREASING";
    case Trend::Decreasing: return "DECREASING";
    default:                return "UNKNOWN";
  }
}

// Compares the average of the newer half of the window with the older half.
Trend Analyzer::pushAndClassify(uint16_t v) {
  history_[head_] = v;
  head_ = (head_ + 1) % TREND_WINDOW;
  if (count_ < TREND_WINDOW) ++count_;
  if (count_ < TREND_WINDOW) return Trend::Unknown;

  constexpr size_t HALF = TREND_WINDOW / 2;
  int32_t older = 0, newer = 0;
  for (size_t i = 0; i < TREND_WINDOW; ++i) {
    uint16_t s = history_[(head_ + i) % TREND_WINDOW];   // oldest first
    if (i < HALF) older += s; else newer += s;
  }
  const int32_t band = TREND_DEADBAND_MV * static_cast<int32_t>(HALF);
  if (newer - older > band) return Trend::Increasing;
  if (older - newer > band) return Trend::Decreasing;
  return Trend::Stable;
}

const Report& Analyzer::update(const uint16_t (&mv)[CELL_COUNT], uint8_t soc, float c) {
  size_t lo = 0, hi = 0;
  uint32_t sum = 0;
  bool valid = true;
  for (size_t i = 0; i < CELL_COUNT; ++i) {
    report_.cellMv[i] = mv[i];
    sum += mv[i];
    if (mv[i] < mv[lo]) lo = i;
    if (mv[i] > mv[hi]) hi = i;
    if (mv[i] < CELL_MIN_VALID_MV || mv[i] > CELL_MAX_VALID_MV) valid = false;
  }
  report_.weakest = lo;
  report_.strongest = hi;
  report_.minMv = mv[lo];
  report_.maxMv = mv[hi];
  report_.avgMv = sum / CELL_COUNT;
  report_.imbalanceMv = mv[hi] - mv[lo];
  report_.socPercent = soc > 100 ? 100 : soc;
  report_.dischargeC = c;
  report_.thresholdMv = adaptiveThresholdMv(report_.socPercent, c);
  report_.valid = valid;
  report_.imbalanced = valid && report_.imbalanceMv > report_.thresholdMv;
  if (valid) {
    report_.trend = pushAndClassify(report_.imbalanceMv);
  } else {                      // don't let bad data into the trend
    head_ = count_ = 0;
    report_.trend = Trend::Unknown;
  }
  return report_;
}
}
