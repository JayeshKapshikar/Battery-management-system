#pragma once
#include "bms_config.h"

namespace bms {
enum class State : uint8_t { Normal, Pending, Tripped, Recovery };
enum class Cause : uint8_t { None, Range, Jump, Frozen, Undervolt, Overvolt };

inline const char* stateName(State s) {
  const char* n[] = {"NORMAL", "PENDING", "TRIPPED", "RECOVERY"};
  return n[static_cast<int>(s)];
}
inline const char* causeName(Cause c) {
  const char* n[] = {"none", "out-of-range", "jump", "frozen", "undervoltage", "overvoltage"};
  return n[static_cast<int>(c)];
}

class Protection {
 public:
  typedef void (*LogFn)(uint32_t ms, State from, State to, Cause cause);
  explicit Protection(LogFn log) : log_(log) {}

  // Call every 100 ms. Never blocks.
  void update(const uint16_t (&mv)[CELL_COUNT], float loadC, uint32_t now) {
    Cause c = detect(mv, loadC, now);
    cause_ = c;
    switch (state_) {
      case State::Normal:
        if (c != Cause::None) go(State::Pending, c, now);
        break;
      case State::Pending:                       // debounce before tripping
        if (c == Cause::None) go(State::Normal, c, now);
        else if (now - since_ >= 500) go(State::Tripped, c, now);
        break;
      case State::Tripped:                       // must stay healthy for 1 s
        if (c != Cause::None) healthySince_ = now;
        else if (now - healthySince_ >= 1000) go(State::Recovery, c, now);
        break;
      case State::Recovery:                      // 5 s wait before reconnecting
        if (c != Cause::None) go(State::Tripped, c, now);
        else if (now - since_ >= 5000) go(State::Normal, c, now);
        break;
    }
  }
  State state() const { return state_; }
  Cause cause() const { return cause_; }
  int faultCell() const { return cell_; }   // 1-based
  bool relayClosed() const { return state_ == State::Normal || state_ == State::Pending; }

 private:
  void go(State next, Cause c, uint32_t now) {
    log_(now, state_, next, c);
    state_ = next;
    since_ = healthySince_ = now;
  }

  static uint16_t median(const uint16_t (&w)[5]) {
    uint16_t s[5];
    for (int i = 0; i < 5; ++i) {                // insertion sort
      int j = i;
      for (; j > 0 && s[j - 1] > w[i]; --j) s[j] = s[j - 1];
      s[j] = w[i];
    }
    return s[2];
  }

  Cause detect(const uint16_t (&mv)[CELL_COUNT], float loadC, uint32_t now) {
    if (!started_) {
      for (size_t i = 0; i < CELL_COUNT; ++i) {
        for (int k = 0; k < 5; ++k) win_[i][k] = mv[i];
        med_[i] = last_[i] = mv[i];
      }
      for (float& l : load_) l = loadC;
      started_ = true;
    }
    load_[loadPos_] = loadC;
    loadPos_ = (loadPos_ + 1) % 10;
    float lo = load_[0], hi = load_[0];
    for (float l : load_) { if (l < lo) lo = l; if (l > hi) hi = l; }
    const bool loadStep = hi - lo > 0.5f;        // load changed in the last 1 s

    // Hysteresis: once tripped, limits are 100 mV stricter.
    const bool held = state_ == State::Tripped || state_ == State::Recovery;
    const uint16_t uv = held ? 2900 : 2800, ov = held ? 4150 : 4250;

    Cause found = Cause::None;
    for (size_t i = 0; i < CELL_COUNT; ++i) {
      win_[i][pos_] = mv[i];
      uint16_t m = median(win_[i]);              // ignores short noise spikes
      int diff = int(m) - int(med_[i]);
      med_[i] = m;
      if ((diff > 300 || diff < -300) && !loadStep) jumpAt_ = now, jumped_ = true, jumpCell_ = i + 1;

      if (mv[i] != last_[i]) same_[i] = 0;
      else if (same_[i] < 30) ++same_[i];        // 30 samples = 3 s
      last_[i] = mv[i];

      Cause c = Cause::None;
      if (mv[i] < CELL_MIN_VALID_MV || mv[i] > CELL_MAX_VALID_MV) c = Cause::Range;
      else if (same_[i] >= 30) c = Cause::Frozen;
      else if (m < uv) c = Cause::Undervolt;
      else if (m > ov) c = Cause::Overvolt;
      if (found == Cause::None && c != Cause::None) found = c, cell_ = i + 1;
    }
    pos_ = (pos_ + 1) % 5;
    if (jumped_ && now - jumpAt_ >= 1000) jumped_ = false;
    if (found == Cause::None && jumped_) found = Cause::Jump, cell_ = jumpCell_;   // held for 1 s
    return found;
  }

  LogFn log_;
  State state_ = State::Normal;
  uint32_t since_ = 0, healthySince_ = 0, jumpAt_ = 0;
  uint16_t win_[CELL_COUNT][5]{}, med_[CELL_COUNT]{}, last_[CELL_COUNT]{};
  uint8_t same_[CELL_COUNT]{}, pos_ = 0, loadPos_ = 0;
  float load_[10]{};
  bool started_ = false, jumped_ = false;
  Cause cause_ = Cause::None;
  int cell_ = 0, jumpCell_ = 0;
};
}
