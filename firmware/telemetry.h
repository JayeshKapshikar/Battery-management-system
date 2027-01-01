#pragma once
#include <stddef.h>
#include <stdint.h>

struct Snapshot {
  uint32_t seq, ms;
  uint16_t mv[4];
  uint8_t weak, strong, relay, state, fault;
  bool madeOffline;
  uint8_t risk, health;
  uint16_t faultCount;
};

// Fixed-size FIFO. When full, the oldest event is dropped and counted.
class EventQueue {
 public:
  static const size_t SIZE = 20;
  void push(const Snapshot& s) {
    if (count_ == SIZE) { pop(); ++dropped_; }
    buf_[(head_ + count_++) % SIZE] = s;
  }
  const Snapshot& front() const { return buf_[head_]; }
  void pop() { if (count_) { head_ = (head_ + 1) % SIZE; --count_; } }
  size_t depth() const { return count_; }
  uint32_t dropped() const { return dropped_; }
 private:
  Snapshot buf_[SIZE]{};
  size_t head_ = 0, count_ = 0;
  uint32_t dropped_ = 0;
};
