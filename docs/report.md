# Modular Battery Management System: Project Report

## Objective
Monitor and protect a simulated battery pack on an ESP32 in Wokwi.

## Modules
1. Cell analysis with adaptive imbalance limit ([details](task1_scaling.md))
2. Non-blocking protection relay ([details](task2_protection.md))
3. Flicker-free LCD ([details](task3_lcd.md))
4. Four-state fault machine ([details](task4_fsm.md))
5. Event-driven telemetry with offline queue ([details](task5_telemetry.md))
6. Analytics dashboard ([details](task6_analytics.md))

Architecture and workflow: [diagrams](diagrams.md).

## Testing
PC tests are in `tests/`. Wokwi results: (add your observations and screenshots).

## Limitations
Sensors, relay feedback and faults are simulated. Thresholds and scores are design choices.

## Conclusion
(Write two or three lines in your own words after testing.)
