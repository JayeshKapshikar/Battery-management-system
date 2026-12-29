# Task 1: Scaling from 4 to 16 cells

Change BMS_CELL_COUNT in bms_config.h.

## Data structures
- Fixed arrays sized at compile time; no heap.
- A ring buffer of 8 imbalance values for the trend; its size does not depend on cell count.

## Memory (measured on a PC build; ESP32 sizes may differ slightly)
```
PASS cells=4 Report=48B Analyzer=80B
PASS cells=16 Report=72B Analyzer=104B
```
Cell data grows by 2 bytes per cell. Index fields are smaller on the 32-bit ESP32.

## Execution time
One pass over the cells, O(N), plus a fixed O(8) trend step. 16 cells means 4 times the cell loop iterations of 4 cells. ESP32 timing has not been measured yet.

## Hardware note
Cells 5 and above are simulated. Real 16-cell hardware would need a multiplexer or a BMS monitor IC.
