# System architecture
```mermaid
flowchart LR
  P[Cell, SoC, load inputs] --> A[Analysis]
  P --> R[Protection]
  A --> F[State machine]
  R --> F
  F --> Y[Relay]
  F --> L[LCD]
  A --> N[Analytics]
  F --> N
  N --> Q[Event queue] --> B[Blynk dashboard]
```

# Workflow
```mermaid
flowchart TD
  S[Read sensors every 100 ms] --> C{Critical fault?}
  C -- No --> U[Update LCD and relay]
  C -- Yes --> O[FAILSAFE or SHUTDOWN, relay off]
  O --> V[Verify recovery or reset] --> U
  U --> E{Meaningful change?}
  E -- Yes --> Q[Queue and send to Blynk]
  E -- No --> S
  Q --> S
```
