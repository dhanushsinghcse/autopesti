# Auto Pest-Gum Trap

An Arduino Uno based pest trap that **cleans its own paper strip, applies fresh pest gum automatically**, and uses **UV/blue lights to attract insects**. Control it from your phone over Bluetooth.

## Features
- Automatic cycle: clean paper, then apply gum
- Daily schedule (saved in EEPROM, accurate time via DS3231 RTC)
- Attractant light: ON / OFF / AUTO (turns on at dusk using an LDR)
- Mobile control over Bluetooth (HC-05) with simple text commands
- Portable: runs on 12 V battery or solar

## How it works
Paper strip moves via a stepper motor. First it passes a servo-driven brush that wipes off dead pests and dust. Then it passes the gum outlet fed by a small pump. A timer repeats this every day, or you trigger it from your phone.

## Hardware
See [`hardware/parts_list.md`](hardware/parts_list.md) and [`hardware/wiring.md`](hardware/wiring.md).

## Run in VS Code (PlatformIO)
1. Install [VS Code](https://code.visualstudio.com/) and the **PlatformIO IDE** extension (search "PlatformIO IDE" in Extensions).
2. Restart VS Code, then **File > Open Folder** and choose this project folder (the one containing `platformio.ini`).
3. Wait while PlatformIO downloads the Arduino toolchain and the RTClib library (first time only).
4. Connect the Arduino Uno by USB.
5. Click the **checkmark** in the bottom blue bar to build, then the **right arrow** to upload.
6. Click the **plug icon** to open the Serial Monitor (9600 baud).

Disconnect the HC-05 TX/RX wires from D10/D11 only if upload ever fails; they normally do not interfere because the HC-05 uses SoftwareSerial pins, not the USB serial pins.

## Software setup (Arduino IDE alternative)
1. Install the Arduino IDE.
2. Library Manager: install **RTClib** (Adafruit).
3. Open `firmware/auto_pest_gum_trap/auto_pest_gum_trap.ino`, select **Arduino Uno**, upload.
4. Tune the values at the top of the sketch (steps, speed, servo angles, dusk threshold).

## Phone control
1. Pair your phone with the **HC-05** (PIN `1234` or `0000`).
2. Install an Android app such as **Serial Bluetooth Terminal**, connect to HC-05.
3. Send commands (see [`docs/usage.md`](docs/usage.md)), e.g. `CYCLE`, `LIGHT AUTO`, `SCHED 06:30`.

> iPhone note: HC-05 is Bluetooth Classic, which iOS does not support. Use an HM-10 (BLE) module with a BLE serial app instead; the commands are identical.

## Safety
- Use food-safe/pest-gum products as directed; wear gloves.
- Keep 12 V wiring fused and away from moisture. Use a weatherproof box outdoors.
- Keep UV lights away from eyes.

## License
MIT. See [LICENSE](LICENSE).
