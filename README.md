# Modular Battery Management System

ESP32 project simulated in Wokwi. Tasks 1-3 of 6.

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
