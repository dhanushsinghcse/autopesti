# Wiring (Arduino Uno)

| Arduino | Connects to |
|---|---|
| D10 | HC-05 TXD |
| D11 | HC-05 RXD **through divider** (D11 - 1k - RXD - 2k - GND) |
| D4 | A4988 STEP |
| D5 | A4988 DIR |
| D6 | A4988 ENABLE |
| D7 | Pump MOSFET gate (10k pull-down to GND) |
| D9 | Servo signal |
| D3 | LED MOSFET gate (10k pull-down to GND) |
| A0 | LDR/10k junction (LDR to 5V, 10k to GND) |
| A4 (SDA), A5 (SCL) | DS3231 SDA, SCL |
| 5V / GND | HC-05, RTC, LDR, servo (use buck converter 5V for servo) |

## Power
- 12 V feeds: A4988 VMOT, pump, LED strip (through MOSFETs).
- Buck converter 12 V to 5 V feeds the Arduino 5V pin and servo.
- Connect **all grounds together**.
- Put a flyback diode across the pump (stripe toward +12 V).
- Set the A4988 current limit to match your motor before powering it.
- A4988 pins: RESET tied to SLEEP; MS1-MS3 pulled to set microstepping if desired.

## MOSFET (low side switching)
Pump or LED strip +  to +12 V, negative to MOSFET drain, source to GND, gate to Arduino pin.
