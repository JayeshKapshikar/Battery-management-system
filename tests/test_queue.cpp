#include <cassert>
#include <cstdio>
#include "../firmware/telemetry.h"
int main() {
  EventQueue q;
  for (uint32_t i = 1; i <= 25; ++i) { Snapshot s{}; s.seq = i; q.push(s); }
  assert(q.depth() == 20 && q.dropped() == 5);
  for (uint32_t i = 6; i <= 25; ++i) { assert(q.front().seq == i); q.pop(); }
  assert(q.depth() == 0);
  std::puts("PASS queue");
}
