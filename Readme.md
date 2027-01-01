Version 0.0.0.3

# Obstacle Avoidance Car — Genum_OBSTACLE_AVOIDANCE_CAR

Arduino Uno robot car with three HC-SR04 ultrasonic sensors. It drives
manually over Classic Bluetooth in `4WD4M` (reference manual mode, alias `BT`)
and avoids obstacles autonomously in `OBS_US`.

The firmware is based on the hardware and behaviour of
`UNO_Base_Project_Obstacle Avoidance Car/UNO_Base_project_V2.0.1_MOD`.
`GSTR_CNTRL` is reserved as the next planned mode (announced as `CS` in `CAPS`).

## 1. Identity

| Item | Value |
|---|---|
| Firmware name (`FW_NAME`) | `Obstacle Avoidance Car` |
| Firmware version (`FW_VERSION`) | `0.0.0.3` (`Config.h` is the single source) |
| Project id (`FW_PROJECT`) | `obstacleavoidancecar` |
| Bluetooth device name | `OBS_US_CAR` (HC-06 module name; set with `AT+NAME=OBS_US_CAR`, default PIN `1234`) |
| Transport | Classic Bluetooth only (HC-06 on SoftwareSerial 2/3), **no Wi-Fi** |
| Board | Arduino Uno (`arduino:avr:uno`) |
| Core | Arduino AVR core 1.8.x or later |
| Unique car ID | `OBS-XXXXXX` generated once from boot noise and stored in EEPROM bytes 8..11; sent as `ID=` in `STATE`; kept on factory reset |
| Display | 1.3" SH1106 OLED on I2C A4/A5 in this test project (left sensor moved to D5/D6). The app has a distinct `OBS_US` car OLED mirror design (see section 9). |

## 2. Hardware (reference material list)

- Arduino Uno
- HC-06 Bluetooth module (Classic Bluetooth SPP)
- L298P motor driver
- 4 × DC BO motors (left/right)
- 3 × HC-SR04 ultrasonic sensors (front-left, front-center, front-right)
- Passive buzzer
- Push button (mode switch)
- Battery pack and power switch
- 3S battery pack: 3 × 3.7 V cells (~11.1 V)
- DC-DC buck converter (3S input -> 5 V rail)
- OLED: 1.3" SH1106 on I2C A4 (SDA) / A5 (SCL) (test project; see Config.h)

### 2.1 Power wiring (owner check 2026-12-30; source for circuit diagrams)

```
3 × 3.7 V cells (3S pack, ~11.1 V)
  ├── L298P motor supply (shield cascaded over the Arduino Uno)
  └── DC-DC buck converter input -> 5 V rail
        5 V rail feeds:
          ├── 3 × HC-SR04 ultrasonic sensors
          ├── HC-06 Bluetooth module
          └── Arduino Uno 5V pin
```

- The 3S pack output splits in parallel to the L298P motor supply and to the
  buck converter.
- The L298P shield cascades (stacks) over the Uno. The owner confirmed that
  the Uno is powered by the 5 V rail at its 5V pin and also through the
  stacked L298P shield; both feed the same 5 V net (buck 5 V -> Uno 5V pin,
  shield stacked over the Uno).
- The HC-06 and all three HC-SR04 sensors share the same buck 5 V rail.
- Keep this wiring unchanged for future customer circuit diagrams.

## 3. Pin map (same as reference project)

| Function | Pin |
|---|---|
| Motor driver ENA | 10 |
| Motor driver IN1 | 12 |
| Motor driver IN2 | 9 |
| Motor driver ENB | 11 |
| Motor driver IN3 | 13 |
| Motor driver IN4 | 8 |
| Left ultrasonic TRIG / ECHO | D5 / D6 (moved from A5/A4 to free I2C for OLED) |
| Center ultrasonic TRIG / ECHO | A3 / A2 |
| Right ultrasonic TRIG / ECHO | A1 / A0 |
| Mode switch button | 7 (INPUT_PULLUP, active LOW) |
| Buzzer | 4 |
| HC-06 RX / TX (SoftwareSerial) | 2 / 3 |
| OLED SDA / SCL (I2C, 1.3" SH1106) | A4 / A5 |

Shared constants: `DIST_NEAR = 20` cm (user-adjustable 5–150 cm, saved in EEPROM;
see `DISTnnn`), `ECHO_TIMEOUT = 10000` µs,
`speed default ≈ 109` (restored from EEPROM).

## 4. Modes (`CAPS`)

| Token | State | Notes |
|---|---|---|
| `4WD4M` | LIVE | Manual drive (F/B/L/R/S, SPD) over Classic Bluetooth. Legacy reference alias `BT` accepted. |
| `OBS_US` | LIVE | Autonomous 3-sensor obstacle avoidance. |
| `GSTR_CNTRL` | CS (planned) | Reserved for the gesture-control phase. |
| `PATH`, `OBS_IR`, `MAN`, `AUTO`, `2WD1M` | CS | Fleet registry compatibility. |

`CAPS` reply:
`CAPS;4WD4M:LIVE;PATH:CS;OBS_US:LIVE;OBS_IR:CS;MAN:CS;AUTO:CS;2WD1M:CS;GSTR_CNTRL:CS`

Retired modes are removed from the car and the app mode cycle. Coming-soon tokens are accepted as a STOPPED stub
state: `STATE;MODE=<token>;...;CAP=STUB` (not saved; `4WD4M` / `OBS_US` leave
the stub). The hardware switch also leaves a stub to `4WD4M`.

Only `4WD4M` and `OBS_US` are live on this car. Every other fleet token is
`CS` (coming soon) and replies `NACK;E=MODE_NOT_READY;ARG=<token>`.

Telemetry: `STATE;MODE=<token>;SPD=<0..255>;STATUS=<label>;DIR=<direction>;ID=OBS-XXXXXX;RAMP=<ON|OFF>;MAXSPD=<100..255>;DIST=<5..150>`
every 1.5 s while connected (on connect, on mode change, when idle after
driving and on `REQ_STATE`). In every live mode the line also appends
`;L=<cm>;C=<cm>;R=<cm>` (filtered median distances). `STATUS` is `Avoiding`
or `Paused` in `OBS_US`; `DIR` is `Forward`, `Backward`, `Left`, `Right` or
`Stop`. `RESTART` / `FACTORY;RESET` send their ack in `REPLY=` on the
immediate `STATE` line. Retired modes (`ESP_SER`, `ESP_CLI`) are removed from
the car and the app mode order.

## 5. Commands

- `F` forward, `B` backward, `L` strong left, `R` strong right, `S` stop
  (manual `4WD4M` mode only; auto-stop after 1200 ms without a command).
  In `4WD4M`, `F` is blocked automatically when any front sensor reads below
  `DIST_NEAR` (forward crash guard). In `OBS_US`, `S` pauses autonomous
  motion and `F/B/L/R` are ignored (never move the car).
- `#nnn` or `SPDnnn` / `SPD:nnn` speed 1–255 (clamped to `MAXSPD`), persisted
  in EEPROM at once on every change (no write throttle). The app speed
  slider sends `#nnn` on commit.
- `SPD0` / `#0` is the fleet neutral-stop line: motors stop but the remembered
  speed is NOT changed (the app sends it on E-stop, disconnect and restart).
- `BT` or `4WD4M` select manual mode; `OBS_US` select obstacle avoidance
  (resumes if paused)
- `RAMP;ON` / `RAMP;OFF` motor ramp, persisted in EEPROM
- `MAXSPDnnn` beginner speed cap 100–255, persisted in EEPROM
- `DISTnnn` (or `DIST=nnn` / `DIST;nnn`) OBS_US avoid distance 5–150 cm,
  persisted in EEPROM address 5; `REPLY=DIST;OK;<n>` on STATE
- `RESTART` or `REBOOT` stop motors, reply `REPLY=RESTART;OK`, then reset
  the Uno (watchdog)
- `FACTORY;RESET` clear saved speed, speed cap, ramp and mode to defaults,
  reply `REPLY=FACTORY;CLEARED`, then restart the Uno with defaults;
  keep the unique car ID
- `ESTOP` stop motors; pauses `OBS_US`
- `CAPS` reply with availability map
- `REQ_STATE` reply with `STATE` only (throttled to skip if a STATE went out
  < 700 ms ago; `CAPS` is sent once on connect) to keep the 9600-baud link
  responsive
- Planned tokens (`GSTR_CNTRL`, `PATH`, …) reply
  `NACK;E=MODE_NOT_READY;ARG=<token>`

## 5.1 Settings memory (EEPROM)

| Address | Setting | Default |
|---|---|---|
| 0 | Speed (0–255) | 109 |
| 1 | Mode (0 = `4WD4M`, 1 = `OBS_US`) | 0 (`4WD4M`) |
| 2 | Ramp (0 = OFF, 1 = ON) | 1 (ON) |
| 3 | Max speed cap (100–255) | 250 |
| 4 | Settings block magic (`0x5A`) | initialized on first boot |
| 8–11 | Unique ID magic (`0xA5`) + 3 ID bytes | generated on first boot |

On boot the firmware restores speed, max speed cap, ramp and last mode. The
speed is always clamped to 1..`MAXSPD` (a 0 or out-of-range stored value is
repaired to the default at boot) and written back to EEPROM immediately on
every change. The unique ID is never cleared by `FACTORY;RESET`.

## 6. Obstacle avoidance behavior (`OBS_US`)

Round 4 (2027-01-01) replaced the blind timed turns with a filtered sensor
state machine; Round 5 (2027-01-01) made it react to thin and intermittent
targets:

- **Sensor read (`Sensor.cpp`):** only ONE HC-SR04 fires at a time, rotating
every 50 ms (150 ms for a full L/C/R update). If the first ping gets no
echo, the sensor retries once after 4 ms. Each sensor reports the NEAREST
of its last three readings, so a thin object that only echoes once is still
seen (the old median filter dropped it). Readings are clamped to 2..200 cm;
no echo = 200 cm clear. `pulseIn` timeout is 10 ms. Soft cushions absorb
ultrasound and still need an IR sensor or bumper switch to be detected.
- **Fresh side probe:** before choosing a turn direction, both side sensors
are probed fresh. A side that is blocked is never chosen, even if its last
filtered reading was clear.
- **Forward:** all three sensors at or above the avoid distance -> drive
forward.
- **Center blocked:** pivot toward the clear side (or the side with more
space). The car keeps pivoting until the path is clear (with a clear margin
of +8 cm) or 950 ms max, then settles and re-checks.
- **All three blocked:** back up for 380 ms, settle, then pivot toward the
more open side.
- **One side blocked, center clear:** pivot away from that side until it
clears or 950 ms max.
- **Both sides blocked, center clear:** stop; do not squeeze through.
- The avoid distance (`DIST_NEAR`, default 20 cm, 5..150 cm) is adjustable
from the app Telemetry tab (`DISTnnn`).
- Sensors keep updating while paused, so the app shows live distances.

### 6.0 Forward crash guard in `4WD4M`

The same filtered sensors run in manual `4WD4M`. If any front sensor reads
below `DIST_NEAR` while the user commands `F`, the firmware stops the motors
instead of driving into the obstacle. The app shows the live distances, the
avoid distance slider and a **Guard ON/OFF** button in the Telemetry tab for
`4WD4M`. `GUARD;ON` / `GUARD;OFF` is saved in EEPROM and echoed as
`GUARD=ON|OFF` in `STATE`; the guard is ON by default.

## 6.1 App / protocol additions (2027-01-01)

- `OBS_US` telemetry: `L`, `C`, `R` distances and `DIR` are parsed by the pro,
  remote and website protocol code (`CarTelemetry.leftDist`, `centerDist`,
  `rightDist`, `direction`, `id`).
- Telemetry tab layout is restored to the original three columns: car
  telemetry (left), BOTH OLED mirrors centred (middle), mode readout / OBS
  panel (right, bounded width so values are not stretched).
- The `ObsUsControls` panel is compact and has two variants: `OBS_US`
  (sensors, direction, ID, Run/Resume, Pause, avoid distance) and `4WD4M`
  (sensors, direction, ID, Guard ON/OFF button, avoid distance). Speed,
  Ramp, Max speed, Restart and Factory reset stay on the top strip / Settings
  and are not repeated.
- The 2WD1M telemetry readout column scrolls inside its bounded panel so it
  no longer overflows the top or bottom edge.

## 7. Build

Arduino CLI:

```bash
arduino-cli compile --fqbn arduino:avr:uno Genum_OBSTACLE_AVOIDANCE_CAR.ino
```

## 8. HC-06 setup

Set the module name once with a USB-serial adapter at 9600 baud (AT mode):

```
AT+NAMEOBS_US_CAR
AT+PIN1234
```

The module then advertises as `OBS_US_CAR` to the app, website pairing guide
and remote controller.

## 9. Car OLED mirror design (`OBS_US` only)

The real OLED is not fitted yet; the app mirrors a 128×64 SH1106 screen.
`OBS_US` uses a separate design from the 4WD4M/2WD1M dashboard:

- Inverted top band: `OBSTACLE CAR` (left) and `OBS_US` (right).
- Three sensor columns (`L`, `C`, `R`) with cm value and a proximity bar.
- Row: `DIR:<direction>` on the left, `SPD:<speed>` on the right.
- Bottom row: `OBS_US_CAR` (or `PAUSED` / `NO LINK`) on the left and the
  unique `OBS-XXXXXX` ID on the right.

`drawCarOled()` selects this layout only when `modeToken === "OBS_US"`.
For `4WD4M` the car OLED uses the fleet layout with `FW_NAME`
`Obstacle Avoidance Car` (the real `Config.h` name). The remote OLED mirror
shows its `OBS_US` body in `OBS_US` and the normal direction body in `4WD4M`;
its bottom status bar shows `Connected` while driving (direction is in the
body). Both OLEDs are shown on the D-pad/Joystick decks and in the Telemetry
tab middle column, following the active mode.

## 10. Round 3 (2026-12-31) — latency, quiet motors and adjust distance

- **Response latency / false stops in 4WD4M:** the old firmware sent a full
  `STATE` line (~130 chars ≈ 135 ms blocking) after every repeated drive byte
  at 9600 baud, and answered every 2 s `REQ_STATE` poll with `CAPS` + `STATE`
  (~250 ms). `MANUAL_TIMEOUT_MS` was 400 ms, so a blocked stream could time
  out and stop the car. Now: `STATE` echoes only when the direction changes,
  `REQ_STATE` sends `STATE` only (skipped if one went out < 700 ms ago),
  timeout is 1200 ms, and the ramp is smoother (6 per 10 ms). Speed changes
  while moving follow the ramp instead of jumping.
- **Quiet motors:** `setQuietPwm()` in `MotorControl.cpp` moves Timer1 (ENA,
  pin 10) and Timer2 (ENB, pin 11) from ~490 Hz to ~31 kHz. If the L298P ever
  runs hot, change the prescaler from `/1` (0x01) to `/8` (0x02) in `setup()`.
- **Mode cycle:** retired tokens are gone from `CAPS`; coming-soon modes are
  accepted in a stopped `CAP=STUB` state so the app can cycle all modes and
  never gets stuck at `AUTO`.
- **Adjustable avoid distance:** `DISTnnn` (5..150 cm, default 20) is saved
  in EEPROM address 5, echoed in `STATE` as `DIST=`, and shown in the app
  `OBS_US` deck as "Avoid distance". `FACTORY;RESET` returns it to 20.
- **App layout:** the D-pad / Joystick decks stay the normal drive pad for
  every mode. The OBS_US panel (sensors, direction, ID, Run/Pause, avoid
  distance) is shown in the **Telemetry** tab. Telemetry tab repeats no
  controls from the top strip (Speed, Ramp) or Settings (Max speed, Restart,
  Factory reset) and no OLED mirrors. The ESP-remote OLED mirror has an
  `OBS_US` body design (see `ecosystem/08_OLED_STATUS_LINE_SPEC.md`
  section 7).

## 11. Round 4 (2027-01-01) — better avoidance, prompt 4WD4M, guard, buzzer

- **Sensor filtering:** one HC-SR04 at a time, 50 ms rotation, median of last
  three readings, clamp 2..200 cm (`Sensor.cpp`).
- **Better OBS_US avoidance:** turn until clear (hysteresis +8 cm, min 220 ms,
  max 950 ms), back up when all three are blocked, then pivot to the open
  side; 120 ms settle before the next decision (`ObsUSMode.cpp`).
- **4WD4M forward guard:** `F` is blocked and motors stop when any front
  sensor is below `DIST_NEAR`; the app has the avoid distance slider in the
  Telemetry tab for `4WD4M`.
- **Prompt 4WD4M response:** STATE is deferred while drive commands stream
  and sent when the link is quiet (no 120 ms blocking TX during driving);
  ramp catches up with elapsed time; ramp is 10 per 8 ms (~88 ms 0->109);
  stops remain immediate. `STATE` is skipped for `REQ_STATE` during active
  driving.
- **Quieter buzzer:** `Feedback.cpp` drives the buzzer with ~1 kHz soft PWM at
  ~10% duty (quieter without wiring changes); beep durations are shorter
  (60-80 ms) and serial prints are removed from the buzzer path. For a fixed
  lower volume, add a ~220 ohm series resistor or use a passive buzzer.
- **Retired modes removed:** `ESP_SER` / `ESP_CLI` are removed from the
  firmware parser, CAPS docs, app mode order and display names.
- **App layout:** Telemetry tab restored to the 3-column design (car
  telemetry, both OLED mirrors centred, bounded mode/guard panel). Compact
  `ObsUsControls` with `obs` and `guard` variants; no Speed/Max speed/Ramp/
  Restart/Factory reset duplicates.
- **OLED mirrors:** car OLED uses `Obstacle Avoidance Car` (FW_NAME) in the
  4WD4M fleet layout; OBS_US keeps its own layout on both OLEDs; remote OLED
  bottom bar shows `Connected` while driving.

## 12. Round 5 (2027-01-01) — thin targets, right sensor, guard toggle

- **Thin targets:** sensor retries a missed ping once; filter changed from
  median to nearest of the last three readings. Soft cushions still need a
  non-ultrasonic sensor (IR or bumper) because foam/fabric absorbs 40 kHz.
- **Right sensor:** retry on clear, fresh probe of both sides before every
  turn, and nearest filtering; the car will not turn toward a freshly
  blocked side. If the right sensor still misses, check its TRIG/ECHO wiring
  (A1/A0), 5 V supply and mounting angle, or swap it with the left sensor.
- **Guard ON/OFF:** new `GUARD;ON` / `GUARD;OFF` command (bare `GUARD`
  toggles), saved in EEPROM byte 6, echoed as `;GUARD=ON|OFF` in `STATE`,
  and shown as a button plus chip in the 4WD4M guard panel.
- **App:** `CarTelemetry.guardEnabled`, hub state and setter, Guard button.
- **Firmware version:** `0.0.0.3`.
- **Flash/test status (2027-01-01):** compiled (15,414 bytes flash / 1,291
  bytes RAM, 757 free) and committed, but **NOT flashed yet**. Owner will
  flash and bench-test later. Pending test: thin chair legs, blocked right
  side turn choice, Guard ON/OFF button, and (hardware limit) cushions need
  an IR/bumper sensor. Flash command:
  `./.tools/arduino-cli/arduino-cli.exe upload -p COM6 --fqbn arduino:avr:uno --input-dir .build-uno`

See also `ecosystem/23_OBSTACLE_AVOIDANCE_CAR_LAUNCH_PLAN_2026-12-30.md`
section 9.7 and `ecosystem/08_OLED_STATUS_LINE_SPEC.md` for the full notes
and the port checklist for the other cars / ESP projects.
