# Usage

Send each command followed by a newline (set the app's line ending to "LF" or "CR+LF").

| Command | What it does |
|---|---|
| `CYCLE` | Clean paper, then apply gum |
| `CLEAN` | Clean only |
| `GUM` | Apply gum only |
| `LIGHT ON` / `LIGHT OFF` | Force light on/off |
| `LIGHT AUTO` | Light turns on when it gets dark |
| `SCHED 06:30` | Run a cycle daily at 06:30 |
| `SCHED OFF` | Disable the daily cycle |
| `SETTIME 14:05` | Set clock time |
| `STATUS` | Show time, schedule, light mode, LDR value |
| `HELP` | List commands |

## First-time calibration
1. Send `CLEAN` and adjust `CLEAN_STEPS`, `BRUSH_UP`, `BRUSH_DOWN` until the brush touches the paper properly.
2. Send `GUM` and adjust `GUM_STEPS` and `PUMP_PRIME_MS` for an even gum layer.
3. Send `STATUS` at dusk and set `DUSK_THRESHOLD` just above the reading you see.

## Troubleshooting
- No Bluetooth reply: check HC-05 TX/RX are not swapped and baud is 9600.
- Motor does nothing: check A4988 power, `EN` wiring, and the current-limit pot.
- Clock wrong after power loss: replace the RTC coin cell.
