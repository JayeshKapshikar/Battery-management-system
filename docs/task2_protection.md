# Task 2: Non-blocking protection relay

States: NORMAL -> PENDING -> TRIPPED -> RECOVERY -> NORMAL. Timing uses millis(), no delay().

| Item | Value |
|---|---|
| Sample time | 100 ms |
| Trip debounce | 500 ms |
| Healthy time before recovery | 1 s |
| Recovery wait | 5 s |
| Undervoltage trip / clear | 2.8 V / 2.9 V |
| Overvoltage trip / clear | 4.25 V / 4.15 V |
| Frozen | same value for 3 s |
| Jump | median moves over 300 mV with no load change |

A 5-sample median removes short noise spikes. A large change together with a load change is treated as genuine.

Limits: values were chosen for this simulation. Sensors are simulated, with small added jitter.
