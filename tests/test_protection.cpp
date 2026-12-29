#include <cassert>
#include <cstdio>
#include "../firmware/protection.h"
using namespace bms;
int trips = 0;
void logit(uint32_t, State, State to, Cause) { if (to == State::Tripped) ++trips; }
Protection p(logit);
uint16_t mv[CELL_COUNT];
uint32_t t = 0;
void run(int n, uint16_t cell0, float load = 0, bool jitter = true) {
  for (int k = 0; k < n; ++k, t += 100) {
    for (size_t i = 0; i < CELL_COUNT; ++i) mv[i] = 3700 + (t / 100) % 3;
    mv[0] = cell0 + (jitter ? (t / 100) % 3 : 0);
    p.update(mv, load, t);
  }
}
int main() {
  run(20, 3700);
  run(1, 4300); run(10, 3700);                 // single spike ignored
  assert(p.state() == State::Normal && trips == 0);
  run(20, 3300, 2.0f);                         // real load step
  assert(p.state() == State::Normal);
  run(20, 3300); run(10, 5500);                // out of range
  assert(p.state() == State::Tripped && !p.relayClosed());
  run(30, 3700);
  assert(p.state() == State::Recovery);
  run(60, 3700);
  assert(p.state() == State::Normal);
  run(50, 3700, 0, false);                     // frozen
  assert(p.state() == State::Tripped);
  run(90, 3700);
  run(10, 3000);                               // jump with no load change
  assert(p.state() == State::Tripped);
  run(90, 3700);
  for (int i = 0; i < 1000; ++i) { run(10, 5500); run(15, 3700); }   // stress
  assert(!p.relayClosed());
  run(120, 3700);
  assert(p.state() == State::Normal);
  std::puts("PASS protection");
}
