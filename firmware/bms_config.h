#pragma once
#include <stddef.h>
#include <stdint.h>

#ifndef BMS_CELL_COUNT
#define BMS_CELL_COUNT 4            // change only this (4..16)
#endif

namespace bms {
constexpr size_t   CELL_COUNT        = BMS_CELL_COUNT;
static_assert(CELL_COUNT >= 2 && CELL_COUNT <= 16, "cell count must be 2..16");
constexpr size_t   TREND_WINDOW      = 8;     // samples, even
constexpr uint16_t TREND_DEADBAND_MV = 3;
constexpr uint16_t CELL_MIN_VALID_MV = 1500;
constexpr uint16_t CELL_MAX_VALID_MV = 5000;
}
