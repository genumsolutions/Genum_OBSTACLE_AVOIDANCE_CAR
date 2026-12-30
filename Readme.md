Version 0.0.0.1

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
| Firmware version (`FW_VERSION`) | `0.0.0.1` (`Config.h` is the single source) |
| Project id (`FW_PROJECT`) | `obstacleavoidancecar` |
| Bluetooth device name | `OBS_US_CAR` (HC-06 module name; set with `AT+NAME=OBS_US_CAR`, default PIN `1234`) |
| Transport | Classic Bluetooth only (HC-06 on SoftwareSerial 2/3), **no Wi-Fi** |
| Board | Arduino Uno (`arduino:avr:uno`) |
| Core | Arduino AVR core 1.8.x or later |
| Display | Not in tested hardware yet. Optional 0.9" or 1.3" I2C OLED is TBD — note that Uno I2C uses A4/A5, which collide with the left ultrasonic pins in the reference map. |

## 2. Hardware (reference material list)

- Arduino Uno
- HC-06 Bluetooth module (Classic Bluetooth SPP)
- L298N motor driver
- 4 × DC BO motors (left/right)
- 3 × HC-SR04 ultrasonic sensors (front-left, front-center, front-right)
- Passive buzzer
- Push button (mode switch)
- Battery pack and power switch
- OLED: optional / not tested yet (0.9" or 1.3" I2C, supplier TBD)

## 3. Pin map (same as reference project)

| Function | Pin |
|---|---|
| Motor driver ENA | 10 |
| Motor driver IN1 | 12 |
| Motor driver IN2 | 9 |
| Motor driver ENB | 11 |
| Motor driver IN3 | 13 |
| Motor driver IN4 | 8 |
| Left ultrasonic TRIG / ECHO | A5 / A4 |
| Center ultrasonic TRIG / ECHO | A3 / A2 |
| Right ultrasonic TRIG / ECHO | A1 / A0 |
| Mode switch button | 7 (INPUT_PULLUP, active LOW) |
| Buzzer | 4 |
| HC-06 RX / TX (SoftwareSerial) | 2 / 3 |

Shared constants: `DIST_NEAR = 20` cm, `ECHO_TIMEOUT = 10000` µs,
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

Telemetry: `STATE;MODE=<token>;SPD=<0..255>;STATUS=<label>` every 1.5 s while
connected (on connect, on mode/movement change and on `REQ_STATE`).

## 5. Commands

- `F` forward, `B` backward, `L` strong left, `R` strong right, `S` stop
  (manual `4WD4M` mode only; auto-stop after 400 ms without a command)
- `SPDnnn` speed 0–255, restored from EEPROM
- `BT` or `4WD4M` select manual mode
- `OBS_US` select obstacle avoidance
- `CAPS` reply with availability map
- `REQ_STATE` reply with `CAPS` and `STATE`
- Planned tokens (`GSTR_CNTRL`, `PATH`, …) reply
  `NACK;E=MODE_NOT_READY;ARG=<token>`

## 6. Obstacle avoidance behavior (`OBS_US`)

Ported from `UNO_Base_project_V2.0.1_MOD`:

- Read left, center, right distance with `pulseIn` timeout 10 ms; a timeout
  returns 200 cm.
- Center < 20 cm: stop, pivot left if left > right else pivot right, for 500 ms.
- Left < 20 cm: pivot right for 300 ms.
- Right < 20 cm: pivot left for 300 ms.
- Otherwise: drive forward at the current speed.
- Turns are timed with `millis()` (non-blocking); sensor reads pause during a turn.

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
