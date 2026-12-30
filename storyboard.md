# Obstacle Avoidance Car — behaviour storyboard (Arduino Uno, v0.0.0.1)

Hardware is the reference `UNO_Base_project_V2.0.1_MOD` setup: Arduino Uno,
HC-06 Classic Bluetooth (SoftwareSerial pins 2/3), L298N, 4 DC BO motors,
3 × HC-SR04 ultrasonic sensors, passive buzzer and a mode switch button.
No Wi-Fi. No OLED in the tested hardware; an optional 0.9" or 1.3" I2C OLED
is TBD (Uno I2C A4/A5 conflicts with the left ultrasonic pins).

The module list is in `config/device_models` as `obstacle-avoidance-car`:
`fwName` = `Obstacle Avoidance Car`, `fwVersion` = `0.0.0.1`,
`btName` = `OBS_US_CAR`, `transports` = `["classic-bt"]`.

## Power-on

1. Motors stop, PWM resets.
2. Buzzer beeps twice (100 ms each).
3. Serial prints firmware name and version `0.0.0.1`.
4. Default mode: `4WD4M` (manual, Classic Bluetooth).

## Pairing

- Pair to Bluetooth device `OBS_US_CAR` (HC-06 module name; set once with
  `AT+NAMEOBS_US_CAR`, PIN `1234`).
- On first received byte the firmware sends `CAPS;...` and `STATE;...`.

## Modes

| Token | State | Behaviour |
|---|---|---|
| `4WD4M` | LIVE | Manual F/B/L/R/S drive over Bluetooth; auto-stop after 400 ms of command silence. `BT` is accepted as an alias. |
| `OBS_US` | LIVE | Read L/C/R ultrasonic distances; avoid obstacles (see below). |
| `GSTR_CNTRL` | CS (planned) | Reserved for gesture control; reply `NACK;E=MODE_NOT_READY;ARG=GSTR_CNTRL`. |
| `PATH`, `OBS_IR`, `MAN`, `AUTO`, `2WD1M` | CS | Announced as CS for fleet compatibility. |

`CAPS;4WD4M:LIVE;PATH:CS;OBS_US:LIVE;OBS_IR:CS;MAN:CS;AUTO:CS;2WD1M:CS;GSTR_CNTRL:CS`

## `OBS_US` behaviour

1. Every loop while not turning, read left, center and right distance
   (`pulseIn` timeout 10 ms; timeout returns 200 cm).
2. Center < 20 cm: stop, pivot left if left > right else right, for 500 ms.
3. Left < 20 cm: pivot right for 300 ms.
4. Right < 20 cm: pivot left for 300 ms.
5. Otherwise: drive forward at the saved speed.
6. Turns use `millis()` timing, not blocking delays.

## Mode switch and buzzer

- Button on pin 7 (active LOW with `INPUT_PULLUP`) toggles `4WD4M` ↔ `OBS_US`.
- 1 beep = manual `4WD4M`; 2 beeps = `OBS_US`; startup = 2 beeps.

## Telemetry

- `STATE;MODE=<4WD4M|OBS_US>;SPD=<0..255>;STATUS=<label>` every 1.5 s while
  connected, on mode/movement change and on `REQ_STATE`.
- `CAPS;...` on connect and on `CAPS` / `REQ_STATE`.
