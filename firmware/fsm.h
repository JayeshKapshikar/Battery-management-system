#pragma once
#include <stdint.h>

namespace bms {
enum SysState : uint8_t { NORMAL, DEGRADED, FAILSAFE, SHUTDOWN };
enum Event : uint8_t { EV_OK, EV_WARN, EV_CRIT, EV_FATAL, EV_VERIFIED, EV_RESET };
// Fault IDs are bits, so several sources can be active together.
enum FaultId : uint8_t { F_NONE = 0, F_CELL = 1, F_ADC = 2, F_RELAY = 4, F_COMM = 8 };

const SysState TABLE[4][6] = {
  // OK        WARN      CRIT      FATAL     VERIFIED  RESET
  { NORMAL,   DEGRADED, FAILSAFE, SHUTDOWN, NORMAL,   NORMAL   },  // NORMAL
  { DEGRADED, DEGRADED, FAILSAFE, SHUTDOWN, NORMAL,   DEGRADED },  // DEGRADED
  { FAILSAFE, FAILSAFE, FAILSAFE, SHUTDOWN, DEGRADED, FAILSAFE },  // FAILSAFE
  { SHUTDOWN, SHUTDOWN, SHUTDOWN, SHUTDOWN, SHUTDOWN, FAILSAFE },  // SHUTDOWN
};
inline const char* sysName(SysState s) {
  const char* n[] = {"NORMAL", "DEGRADED", "FAILSAFE", "SHUTDOWN"};
  return n[s];
}

class Fsm {
 public:
  typedef void (*LogFn)(uint32_t ms, SysState from, SysState to, uint8_t fault, int cell);
  explicit Fsm(LogFn log) : log_(log) {}

  // input is EV_OK, EV_WARN, EV_CRIT or EV_FATAL
  void update(Event input, uint8_t faults, int cell, uint32_t now) {
    if (faults) { faults_ = faults; cell_ = cell; }   // remember the source
    // Verification: FAILSAFE needs 8 s without critical faults,
    // DEGRADED needs 3 s completely healthy.
    bool good = (state_ == FAILSAFE && input <= EV_WARN) ||
                (state_ == DEGRADED && input == EV_OK);
    if (!good) goodSince_ = now;
    uint32_t need = state_ == FAILSAFE ? 8000 : 3000;
    if (good && now - goodSince_ >= need) apply(EV_VERIFIED, now);
    else apply(input, now);
  }
  void reset(uint32_t now) { apply(EV_RESET, now); }
  SysState state() const { return state_; }
  uint8_t faults() const { return faults_; }
  bool allowRelay() const { return state_ == NORMAL || state_ == DEGRADED; }

 private:
  void apply(Event e, uint32_t now) {
    SysState next = TABLE[state_][e];
    if (next == state_) return;
    log_(now, state_, next, faults_, cell_);
    state_ = next;
    goodSince_ = now;
    if (state_ == NORMAL) { faults_ = F_NONE; cell_ = 0; }
  }
  LogFn log_;
  SysState state_ = NORMAL;
  uint8_t faults_ = F_NONE;
  int cell_ = 0;                 // 1-based, 0 = not a cell
  uint32_t goodSince_ = 0;
};
}
