# Task 5: Event-driven telemetry

## Events
Sent only on a change of relay, system state or fault ID, or a cell change of 50 mV or more (at most once a second).

## Offline queue
20 events, oldest sent first, one per second. When full, the oldest is dropped and counted.

## Wi-Fi
State machine: start, connecting, up, wait 3 s and retry. No delay().

## Dashboard datastreams
V0-V3 cell mV (integer), V4 weakest/strongest (string), V5 relay (0/1), V6 state and fault (string),
V7 RSSI dBm (integer, -100 to 0), V8 queue depth (integer), V9 LIVE/QUEUED label (string).

## Limitations
- Blynk's own server reconnect may briefly block; not measured.
- No delivery confirmation: an event can be lost if the link drops during sending.
- The queue is in RAM and is lost on reset. Outage is simulated with the `w` key.
- RSSI updates only when an event is sent.
