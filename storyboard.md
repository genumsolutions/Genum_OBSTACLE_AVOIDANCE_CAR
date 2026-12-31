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
3. Serial prints firmware name, version `0.0.0.1` and the unique ID
   (`OBS-XXXXXX`, generated once and kept in EEPROM).
4. Restore saved speed, max speed cap, ramp and last mode from EEPROM.
   Blank EEPROM starts at speed 109, max speed 250, ramp ON, mode `4WD4M`.

## Pairing

- Pair to Bluetooth device `OBS_US_CAR` (HC-06 module name; set once with
  `AT+NAMEOBS_US_CAR`, PIN `1234`).
- On first received byte the firmware sends `CAPS;...` and `STATE;...`.

## Modes

| Token | State | Behaviour |
|---|---|---|
| `4WD4M` | LIVE | Manual F/B/L/R/S drive over Bluetooth; auto-stop after 400 ms of command silence. `BT` is accepted as an alias. |
| `OBS_US` | LIVE | Read L/C/R ultrasonic distances; avoid obstacles (see below). `F/B/L/R` are ignored; `S` pauses and `OBS_US` resumes. |
| `GSTR_CNTRL` | CS (planned) | Reserved for gesture control; reply `NACK;E=MODE_NOT_READY;ARG=GSTR_CNTRL`. |
| `PATH`, `OBS_IR`, `MAN`, `AUTO`, `2WD1M`, `ESP_SER`, `ESP_CLI` | CS | Announced as CS for fleet compatibility. |

`CAPS;4WD4M:LIVE;PATH:CS;OBS_US:LIVE;OBS_IR:CS;MAN:CS;AUTO:CS;2WD1M:CS;GSTR_CNTRL:CS`

Retired `ESP_SER` / `ESP_CLI` are omitted (GONE in the app). Coming-soon modes
are accepted in a stopped stub state (`CAP=STUB`, not saved).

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

## Settings, restart and factory reset

- `#nnn` or `SPDnnn` sets speed (clamped to 1..`MAXSPD`); speed persists in
  EEPROM address 0 and is written immediately (no 2 s throttle).
- `SPD0` / `#0` is a neutral stop: motors stop, stored speed is unchanged
  (so the next drive or `OBS_US` forward still moves).
- `RAMP;ON` / `RAMP;OFF` toggles motor ramping; persists in address 2.
- `MAXSPDnnn` sets the beginner cap (100–255); persists in address 3.
- `DISTnnn` sets the OBS_US avoid distance (5–150 cm, default 20); persists in
  address 5; echoed as `DIST=` on STATE.
- Mode changes persist in address 1; the saved mode is restored on boot.
- `RESTART` stops motors, answers `REPLY=RESTART;OK` on `STATE`, then resets
  the Uno through the watchdog.
- `FACTORY;RESET` restores speed 109, max speed 250, ramp ON and mode `4WD4M`,
  answers `REPLY=FACTORY;CLEARED`, restarts the Uno with defaults, and keeps
  the unique `OBS-XXXXXX` ID.
 
## Power wiring

- 3 × 3.7 V cells (3S pack) feed the L298N motor supply and the DC-DC buck
  converter in parallel.
- Buck 5 V rail feeds 3 × HC-SR04, the HC-06 and the Arduino Uno 5V pin.
- L298N is a shield stacked (cascaded) over the Uno; the Uno is powered by
  the 5 V rail and also through the stacked L298N shield.
- Full pin map and power tree for customer circuit diagrams:
  `ecosystem/24_OBSTACLE_AVOIDANCE_CAR_HARDWARE_WIRING_2026-12-31.md`.

## Telemetry

- `STATE;MODE=<token>;SPD=<0..255>;STATUS=<label>;DIR=<direction>;ID=OBS-XXXXXX;RAMP=<ON|OFF>;MAXSPD=<cap>;DIST=<cm>`
  (`;CAP=STUB` in a coming-soon mode; movement repeats do not echo STATE)
  every 1.5 s while connected, on mode/movement change and on `REQ_STATE`.
- In `OBS_US`, `STATE` also appends `;L=<cm>;C=<cm>;R=<cm>`.
- `STATUS` in `OBS_US` is `Avoiding` or `Paused`; `DIR` is `Forward`,
  `Backward`, `Left`, `Right` or `Stop`.
- `CAPS;...` on connect and on `CAPS` / `REQ_STATE`.

## App mirror for `OBS_US`

- The car OLED mirror uses a dedicated `OBS_US` layout when the mode token is
  `OBS_US`: inverted `OBSTACLE CAR` / `OBS_US` header, L/C/R cm values with
  proximity bars, `DIR` and `SPD`, link/PAUSED text and the unique car ID.
- The app `OBS_US` deck shows the sensors, direction, ID, Run/Resume, Pause,
  speed, max speed, ramp, restart and factory reset. It has no drive pad.

## Round 3 notes (2026-12-31)

- Quiet PWM (~31 kHz) is set at boot with `setQuietPwm()`.
- Avoid distance (default 20 cm) is adjustable with `DISTnnn` (5..150).
- Coming-soon modes enter a stopped stub state (`CAP=STUB`) and are not saved.
- Drive repeats are not echoed on `STATE`; only a direction change is sent.
