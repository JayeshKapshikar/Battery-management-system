#pragma once
#include "bms_config.h"

namespace bms {

enum class Trend : uint8_t { Unknown, Stable, Increasing, Decreasing };

struct Report {                       // the interface later tasks reuse
  uint16_t cellMv[CELL_COUNT];
  size_t   weakest, strongest;        // 0-based index
  uint16_t minMv, maxMv, avgMv, imbalanceMv, thresholdMv;
  uint8_t  socPercent;
  float    dischargeC;
  Trend    trend;
  bool     imbalanced;
  bool     valid;                     // false: a reading is out of range
};

uint16_t adaptiveThresholdMv(uint8_t socPercent, float dischargeC);
const char* trendName(Trend t);

class Analyzer {
 public:
  const Report& update(const uint16_t (&cellMv)[CELL_COUNT], uint8_t socPercent, float dischargeC);
  const Report& report() const { return report_; }
 private:
  Trend pushAndClassify(uint16_t imbalanceMv);
  Report   report_{};
  uint16_t history_[TREND_WINDOW]{};
  size_t   head_ = 0, count_ = 0;
};
}
