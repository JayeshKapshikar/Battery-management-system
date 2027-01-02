# Modular Battery Management System

ESP32 project simulated in Wokwi. Tasks 1-6.

1. Cell analysis: weakest/strongest cell, imbalance, trend, adaptive limit
2. Non-blocking protection relay with fault detection and timed recovery
3. Flicker-free LCD with rotating pages and fault screen

Wokwi link: (add after saving your project)

## Folders
- `firmware/`: code and Wokwi files
- `tests/`: PC tests
- `docs/`: task notes, bug log, assumptions, checklist

## Run
Copy `firmware/` files into a Wokwi ESP32 project and press Play.
Serial keys: f=freeze, o=out-of-range, n=noise, c=clear. Red button clears the LCD fault screen.

## Test
    g++ -std=c++17 tests/test_bms.cpp firmware/bms_analysis.cpp -o t1 && ./t1
    g++ -std=c++17 tests/test_protection.cpp -o t2 && ./t2

## Task 2
Non-blocking protection relay: see docs/task2_protection.md.

    g++ -std=c++17 tests/test_protection.cpp -o testp && ./testp

## Task 3
Flicker-free LCD: see docs/task3_lcd.md.


## Task 4
Fault state machine: see docs/task4_fsm.md. Keys: h=comm loss, m=relay mismatch, r=reset.

    g++ -std=c++17 tests/test_fsm.cpp -o t3 && ./t3

## Task 5
Telemetry and Blynk dashboard: see docs/task5_telemetry.md. Put your Blynk values in `firmware/blynk_config.h` (in Wokwi only). Key `w` toggles a network outage.

## Task 6
Analytics dashboard: docs/task6_analytics.md. Report: docs/report.md.
