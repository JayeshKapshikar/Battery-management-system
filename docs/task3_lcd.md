# Task 3: Flicker-free LCD

The program keeps a copy of the screen and rewrites only changed characters, without clearing the display.

## Refresh interval: 250 ms
- Character LCDs respond slowly, so very fast updates can look smeared.
- Four updates a second is enough for people to read battery values.
- A new fault does not wait for this timer. It is drawn as soon as the relay trips (after the 500 ms debounce; jumps also go through it).

## Pages
Battery status, system state and telemetry, 3 s each, timed with millis().

## Fault screen
It stays until CLEAR is pressed, and clearing works only after the fault is gone.
