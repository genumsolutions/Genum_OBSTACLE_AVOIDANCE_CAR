# Obstacle Avoidance Car — behaviour storyboard (Arduino Uno, v0.0.0.2)

Hardware is the reference `UNO_Base_project_V2.0.1_MOD` setup: Arduino Uno,
HC-06 Classic Bluetooth (SoftwareSerial pins 2/3), L298P, 4 DC BO motors,
3 × HC-SR04 ultrasonic sensors, passive buzzer and a mode switch button.
No Wi-Fi. No OLED in the tested hardware; an optional 0.9" or 1.3" I2C OLED
is TBD (Uno I2C A4/A5 conflicts with the left ultrasonic pins).

The module list is in `config/device_models` as `obstacle-avoidance-car`:
`fwName` = `Obstacle Avoidance Car`, `fwVersion` = `0.0.0.2`,
`btName` = `OBS_US_CAR`, `transports` = `["classic-bt"]`.

## Power-on

1. Motors stop, PWM resets.
2. Buzzer beeps twice (100 ms each).
3. Serial prints firmware name, version `0.0.0.2` and the unique ID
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
| `4WD4M` | LIVE | Manual F/B/L/R/S drive over Bluetooth; forward guard stops F when a front sensor is below the avoid distance; auto-stop after 1200 ms of command silence. `BT` is accepted as an alias. |
| `OBS_US` | LIVE | Read L/C/R ultrasonic distances; avoid obstacles (see below). `F/B/L/R` are ignored; `S` pauses and `OBS_US` resumes. |
| `GSTR_CNTRL` | CS (planned) | Reserved for gesture control; reply `NACK;E=MODE_NOT_READY;ARG=GSTR_CNTRL`. |
| `PATH`, `OBS_IR`, `MAN`, `AUTO`, `2WD1M` | CS | Announced as CS for fleet compatibility. |

`CAPS;4WD4M:LIVE;PATH:CS;OBS_US:LIVE;OBS_IR:CS;MAN:CS;AUTO:CS;2WD1M:CS;GSTR_CNTRL:CS`

Retired modes are removed from the car and from the app mode order. Coming-soon
modes are accepted in a stopped stub state (`CAP=STUB`, not saved).

## Sensor read (round 4)

- One HC-SR04 at a time, rotating every 50 ms (150 ms for L/C/R).
- Median of the last three readings per sensor; clamp 2..200 cm
  (`pulseIn` timeout 10 ms; timeout returns 200 cm clear).
- This avoids crosstalk between the side-by-side sensors and single false
  echoes that made the car turn the wrong way.

## `OBS_US` behaviour

1. All three sensors clear: drive forward at the saved speed.
2. Center blocked: pivot toward the clear side (or the side with more space);
   keep pivoting until the path clears (+8 cm margin) or 950 ms max.
3. All three blocked: back up for 380 ms, settle 120 ms, then pivot toward the
   more open side.
4. One side blocked, center clear: pivot away from it until clear.
5. Both sides blocked, center clear: stop.
6. Turns use `millis()` timing; sensors keep updating while paused.

## `4WD4M` forward guard

- The same filtered sensors run in manual mode. If any front sensor reads
  below `DIST_NEAR` while `F` is commanded, the motors stop (once announced
  on `STATE`). The avoid distance is adjustable from the app Telemetry tab.

## Mode switch and buzzer

- Button on pin 7 (active LOW with `INPUT_PULLUP`) toggles `4WD4M` ↔ `OBS_US`.
- 1 beep = manual `4WD4M`; 2 beeps = `OBS_US`; startup = 2 beeps.
- Round 4: quieter buzzer via ~1 kHz soft PWM at ~10% duty; beeps are
  60-80 ms. For a fixed lower volume add a ~220 ohm series resistor.

## Settings, restart and factory reset

- `#nnn` or `SPDnnn` sets speed (clamped to 1..`MAXSPD`); speed persists in
  EEPROM address 0 and is written immediately (no 2 s throttle).
- `SPD0` / `#0` is a neutral stop: motors stop, stored speed is unchanged
  (so the next drive or `OBS_US` forward still moves).
- `RAMP;ON` / `RAMP;OFF` toggles motor ramping; persists in address 2.
- `MAXSPDnnn` sets the beginner cap (100–255); persists in address 3.
- `DISTnnn` sets the avoid distance (5–150 cm, default 20) for OBS_US and
  the 4WD4M forward guard; persists in address 5; echoed as `DIST=` on STATE.
- Mode changes persist in address 1; the saved mode is restored on boot.
- `RESTART` stops motors, answers `REPLY=RESTART;OK` on `STATE`, then resets
  the Uno through the watchdog.
- `FACTORY;RESET` restores speed 109, max speed 250, ramp ON and mode `4WD4M`,
  answers `REPLY=FACTORY;CLEARED`, restarts the Uno with defaults, and keeps
  the unique `OBS-XXXXXX` ID.
 
## Power wiring

- 3 × 3.7 V cells (3S pack) feed the L298P motor supply and the DC-DC buck
  converter in parallel.
- Buck 5 V rail feeds 3 × HC-SR04, the HC-06 and the Arduino Uno 5V pin.
- L298P is a shield stacked (cascaded) over the Uno; the Uno is powered by
  the 5 V rail and also through the stacked L298P shield.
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

- Both OLED mirrors are shown on the D-pad/Joystick decks and in the Telemetry
  tab middle column, following the active mode.
- The car OLED mirror uses a dedicated `OBS_US` layout when the mode token is
  `OBS_US`: inverted `OBSTACLE CAR` / `OBS_US` header, L/C/R cm values with
  proximity bars, `DIR` and `SPD`, link/PAUSED text and the unique car ID.
  In `4WD4M` it uses the fleet layout with `FW_NAME` `Obstacle Avoidance Car`.
- The remote OLED mirror uses the `OBS_US` body in `OBS_US` and the normal
  direction body in `4WD4M`; the bottom bar shows `Connected` while driving.
- The app Telemetry tab keeps the original 3-column layout: car telemetry,
  both OLED mirrors, and a bounded mode readout / obstacle panel. The panel
  shows sensors, direction, ID and avoid distance; OBS_US also has Run/Resume
  and Pause. Speed, Max speed, Ramp, Restart and Factory reset stay in the
  top strip / Settings.

## Round 4 notes (2027-01-01)

- Sensor filtering (one sensor at a time, 50 ms rotation, median of 3).
- Better OBS_US state machine (turn until clear, back up, settle).
- 4WD4M forward guard and Telemetry avoid distance slider for both modes.
- STATE deferred during drive; ramp catch-up; prompt start/stop.
- Quieter buzzer; retired modes removed from parser and app order.
- Telemetry tab restored to the 3-column design; OLED mirrors follow modes.

## Round 3 notes (2026-12-31)

- Quiet PWM (~31 kHz) is set at boot with `setQuietPwm()`.
- Avoid distance (default 20 cm) is adjustable with `DISTnnn` (5..150).
- Coming-soon modes enter a stopped stub state (`CAP=STUB`) and are not saved.
- Drive repeats are not echoed on `STATE`; only a direction change is sent.
