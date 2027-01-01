# Task 4: Fault state machine

The transition table is in `firmware/fsm.h`. It works above the Task 2 relay logic.

| State | Meaning | Relay |
|---|---|---|
| NORMAL | healthy | can be on |
| DEGRADED | warning: imbalance, comm loss, fault being debounced | can be on |
| FAILSAFE | critical cell or ADC fault | off |
| SHUTDOWN | relay mismatch | off until `r` |

Recovery: FAILSAFE -> (8 s verified) -> DEGRADED -> (3 s healthy) -> NORMAL.
No deadlock: every state has a way out.

Fault ID bits: 0x01 cell, 0x02 ADC, 0x04 relay, 0x08 communication.

Communication loss and relay mismatch are simulated with serial keys. Relay feedback is a wire from GPIO26 to GPIO27.
