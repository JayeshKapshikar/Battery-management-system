#include <cassert>
#include <cstdio>
#include "../firmware/fsm.h"
using namespace bms;
void logit(uint32_t, SysState, SysState, uint8_t, int) {}
Fsm f(logit);
uint32_t t = 0;
void run(Event e, int seconds, uint8_t id = F_NONE) {
  for (int i = 0; i < seconds * 10; ++i, t += 100) f.update(e, id, 1, t);
}
int main() {
  run(EV_WARN, 1, F_COMM); assert(f.state() == DEGRADED);
  run(EV_OK, 4);           assert(f.state() == NORMAL);
  run(EV_CRIT, 1, F_CELL); assert(f.state() == FAILSAFE && !f.allowRelay());
  run(EV_OK, 5);           assert(f.state() == FAILSAFE && f.faults() == F_CELL);
  run(EV_OK, 4);           assert(f.state() == DEGRADED);
  run(EV_OK, 4);           assert(f.state() == NORMAL);
  run(EV_FATAL, 1, F_RELAY); assert(f.state() == SHUTDOWN);
  run(EV_OK, 30);          assert(f.state() == SHUTDOWN);
  f.reset(t);              assert(f.state() == FAILSAFE);
  run(EV_OK, 13);          assert(f.state() == NORMAL);
  std::puts("PASS fsm");
}
