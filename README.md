# HomeKit Gate Opener (ESP32 + Servo)

Control a parking-gate remote from Apple Home and Siri. An ESP32 runs native HomeKit firmware ([HomeSpan](https://github.com/HomeSpan/HomeSpan)); when you toggle a switch in the Home app, a small servo physically presses the button on the existing remote.

**Why:** we had one remote for two people. Instead of cloning the 433 MHz signal, a servo presses the real button, so the original remote stays untouched, nothing is reverse-engineered, and both of us can open the gate from our phones (and with a HomePod, from anywhere).

<p align="center">
  <img src="images/servo-on-remote.jpg" width="520" alt="Servo arm positioned over the remote's button"><br>
  <em>The SG90 servo arm sits over the remote's button and presses it on demand.</em>
</p>

## How it works

```
iPhone / HomePod / Siri
        │  HomeKit (Wi-Fi, no cloud, no hub app)
        ▼
 ESP32 (HomeSpan)  ──PWM on GPIO18──►  SG90 servo  ──presses──►  gate remote  ──433 MHz──►  gate
```

- The ESP32 shows up in Apple Home as a **Switch** named `Gate`.
- Turning it on moves the servo to the "press" angle, holds 600 ms, returns to "rest", and the switch turns itself off (a momentary button).
- The servo only receives a signal while pressing; the PWM is detached in between (see [Troubleshooting](#troubleshooting--problems-we-hit-and-how-we-fixed-them), problem 5).
- A HomePod / Apple TV / iPad acts as the home hub for remote access and automations.

## Parts

| Part | Notes |
|---|---|
| ESP32 DevKit (30/38-pin), CP2102, USB-C | Any classic ESP32 dev board works. Mine is an ESP32-D0WD-V3 with 4 MB flash |
| SG90 micro servo (9 g) | Comes with a 3-pin female connector and plastic horns |
| 3 Dupont jumper wires (male-female) | To go from the servo connector to the board header |
| Double-sided tape + a flat base | I used a wooden coaster. Cardboard works too |
| The gate remote you already have | Mine is a 433.92 MHz 4-button key-fob remote |
| USB-C cable **that carries data** | Charge-only cables will not work for flashing |
| A HomeKit hub (HomePod / Apple TV) | Optional, needed for control away from home |

Total cost is roughly a few dollars on top of the remote.

## Wiring

SG90 wire colors vary between manufacturers. **Check yours**: the brown/black wire is always ground, the middle wire is always power, the remaining one is the signal.

| Servo wire (my unit) | Function | ESP32 pin |
|---|---|---|
| Brown | GND | `GND` |
| Orange | +5 V | `VIN` / `5V` (not `3V3`) |
| Yellow | Signal | `GPIO18` (labeled `P18` / `D18` on boards) |

Some SG90s use brown / red / orange instead. In that case red is power and orange is signal. See problem 4 below for what happens if you mix this up.

<p align="center">
  <img src="images/wiring.jpg" width="420" alt="ESP32 board and servo with jumper wires"><br>
  <em>ESP32 on the left, servo connected through three jumper wires.</em>
</p>

Connect the wires with the USB cable **unplugged**, then double-check that no wire touches a neighboring pin.

## Software setup

Tested with: ESP32 Arduino core **3.3.12**, HomeSpan **2.1.8**, arduino-cli, macOS.

### 1. Install the toolchain (macOS)

```bash
brew install arduino-cli
arduino-cli core update-index
arduino-cli core install esp32:esp32
arduino-cli lib install HomeSpan
```

(You can use the Arduino IDE instead. Install the *esp32 by Espressif* board package and the *HomeSpan* library, and pick **Partition Scheme → Huge APP**.)

### 2. Find the board

```bash
ls /dev/cu.usb*
```

You should see something like `/dev/cu.usbserial-0001`. If nothing shows up, see Troubleshooting problem 1.

### 3. Compile and flash

```bash
arduino-cli compile --fqbn esp32:esp32:esp32:PartitionScheme=huge_app gate
arduino-cli upload  -p /dev/cu.usbserial-0001 --fqbn esp32:esp32:esp32:PartitionScheme=huge_app gate
```

The `huge_app` partition scheme is required (problem 2). If the upload fails with a connection or "Device not configured" error, run it again.

### 4. Give the board your Wi-Fi

```bash
arduino-cli monitor -p /dev/cu.usbserial-0001 -c baudrate=115200
```

Press the **EN** button on the board once to reboot and watch the log end with `Gate is READY!`. Then, in the monitor (commands are case sensitive and need Enter):

1. Type `W` and Enter. HomeSpan lists nearby networks.
2. Pick your network (**2.4 GHz only**) and type the password. It is stored in the board's flash, never in the code.
3. Type `A` and Enter to save and restart.

### 5. Pair with Apple Home

1. Home app → **+** → **Add Accessory** → **More options** (or enter code manually).
2. Select `Gate` and enter the pairing code from the sketch (`11122333`). **Change it before using this in your own home** (`homeSpan.setPairingCode(...)` in `gate/gate.ino`). It must be 8 digits and not a trivial sequence.
3. Accept the "uncertified accessory" prompt.
4. To let your partner use it: Home → Home Settings → **Invite People**.

### 6. Calibrate the servo

In `gate/gate.ino`:

```cpp
const int REST  = 90;   // arm resting just above / lightly touching the button
const int PRESS = 120;  // arm pressing the button
const int HOLD_MS = 600;
```

- If the arm moves the wrong way, swap the direction (e.g. `PRESS = 60` instead of `120`). In my build `120` is correct.
- If the press is too weak, move `PRESS` further from `REST`. If it is too hard, move it closer.
- Re-flash after every change.

## Mounting

The servo arm has to sweep in a vertical arc over the button, like a finger. That means the servo's output shaft must be **parallel to the table**, so mount the servo on its side next to the remote.

<p align="center">
  <img src="images/setup-overview.jpg" width="420" alt="Complete setup: ESP32, servo and remote"><br>
  <em>Full setup on a window sill: ESP32 (left), servo on its base, remote.</em>
</p>

1. Stick the remote button-side up on a flat base with double-sided tape.
2. Stick the servo on the same base, on its side, so the horn extends over the button you want to press.
3. Hold everything in place by hand first and trigger the switch from Home. Only tape things down when the press works reliably.
4. If the horn is too short, tape a small stub (a piece of plastic or a short pencil end) to its tip.

## Troubleshooting / problems we hit and how we fixed them

### 1. The Mac doesn't see the board (or it disappears mid-upload)
- **Symptom:** `ls /dev/cu.usb*` shows nothing, or the port vanishes while flashing (`Device not configured`, `Could not configure port`).
- **Cause:** charge-only or damaged USB cable, loose connector, or the servo drawing current from the same USB port.
- **Fix:** use a data cable, plug straight into the Mac (no hub), unplug the servo while flashing, and simply retry the upload. It often fails on the first try after replugging and succeeds on the second.

### 2. `text section exceeds available space in board`
- **Cause:** HomeSpan (Wi-Fi + HomeKit crypto) doesn't fit in the default 1.2 MB app partition.
- **Fix:** compile with `PartitionScheme=huge_app` (about 3 MB app partition). Sketch uses about 45% of it.

### 3. Serial monitor is empty / HomeSpan prints nothing
- **Cause 1:** the board had already booted before the monitor opened. Press **EN** to reboot it.
- **Cause 2:** HomeSpan 2.x on this core stayed silent until the serial port was initialised. Call `Serial.begin(115200)` before `homeSpan.begin()`.
- **Also:** HomeSpan commands are case sensitive. Use a capital `W`, not `w`.

### 4. Home toggles, log says `Updating aid=1 iid=4 (okay)`, but the servo doesn't move
- **Cause:** wiring. My servo has brown / orange / yellow wires, where **orange is power and yellow is signal**, not the red/orange of the usual SG90 color code. I had wired orange to the signal pin.
- **How we narrowed it down:** the log proved the software path worked, so we flashed [`tools/servo-sweep-test`](tools/servo-sweep-test/servo-sweep-test.ino), a standalone sketch that sweeps the servo between two angles forever. That separated the hardware from the HomeKit code. It started moving as soon as the wires were fixed.
- **Note:** for a moment 5 V was applied to the signal pin; the GPIO survived, but check your wiring first.

### 5. Boot loop with `Interrupt watchdog` when the servo is connected
- **Symptom:** serial log restarted every few seconds (`rst:0x8 (TG1WDT_SYS_RESET)`, `Reset Reason: Interrupt watchdog`) and Home showed "No Response". With the servo unplugged the board was perfectly stable (the log showed the iPhone connecting and verifying).
- **Likely cause:** the servo's current spike at power-up on a USB port.
- **Fix in code:** the PWM is attached only while pressing and detached after the release (the pin is then driven low), so the servo draws nothing and doesn't jitter while idle. Stable in testing after this change.
- **If it still resets:** power the board from a wall charger (5 V / 1 A or more) and/or add a 470 µF capacitor across `VIN` and `GND` near the servo.

### 6. Home shows "No Response"
The board is off, rebooting (see 5), or not on the Wi-Fi. Open the serial monitor. If it says `WIFI CREDENTIALS DATA NOT FOUND`, repeat the Wi-Fi step. Remember that the network must be 2.4 GHz.

### 7. The arm moves in the wrong direction
Change `PRESS` from `60` to `120` (or the other way around) and re-flash.

### 8. Library choice: ESP32Servo vs. native PWM
I started with the `ESP32Servo` library, then replaced it with the ESP32 core's built-in LEDC PWM (`ledcAttach` / `ledcWrite`, 50 Hz, 16-bit, 500–2500 µs). It's only a few lines, so the project has a single dependency (HomeSpan). The "HomeSpan prints nothing" problem I saw while switching was caused by the missing `Serial.begin` (see 3), not by the servo library.

## Project layout

```
gate/gate.ino                          Main firmware (HomeSpan switch + servo press)
tools/servo-sweep-test/                Standalone servo test sketch for wiring debug
images/                                Photos of the build
```

## How the firmware works (short)

- `GateButton` is a HomeSpan `Service::Switch`. `update()` runs when HomeKit changes the switch. On "on" it attaches PWM and moves to `PRESS`.
- `loop()` runs continuously. After `HOLD_MS` it moves back to `REST`, sets the switch to off, and 600 ms later detaches PWM and drives the pin low.
- Wi-Fi credentials and HomeKit pairing keys live in NVS flash and are managed by HomeSpan.

## Safety notes

- This only presses a button on a remote that you own, for a gate that you are allowed to open. No radio signals are cloned or replayed.
- Anyone with access to your Home can open the gate. Share it only with people you trust.
- Change the pairing code in the sketch before building your own.

## Possible next steps

- Home automation: open when arriving home (Home app → Automation → "When I arrive").
- Use a transistor / optocoupler across the remote's button pads instead of a servo for a fully electronic press.
- 3D-print a bracket so the servo and remote sit in a fixed enclosure.

## License

MIT, see [LICENSE](LICENSE).
