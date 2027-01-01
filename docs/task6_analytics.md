# Task 6: Analytics dashboard
- Risk (0-100): imbalance vs limit (30), rising trend (10), recent faults (30), SoC (15), FAILSAFE/SHUTDOWN (15).
- Health index: 100 minus imbalance, fault count and trend penalties. It is not a measured State of Health.
- History: newest fault states first, kept on the device (lost on reset).
- Updates: on events, plus a heartbeat every 30 s.
- V10 risk, V11 health, V12 fault count, V13 uptime (s), V14 advice, V15 severity, V16 history.
- Limit: a long outage can overflow the 20-event queue, so the oldest transitions are then lost.
