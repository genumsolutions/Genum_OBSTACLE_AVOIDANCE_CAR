# Changelog — Genum_OBSTACLE_AVOIDANCE_CAR

## 0.0.0.3 — 2027-01-01 (round 5, owner bench-test reports)

- Sensor retries a clear/no-echo ping once after 4 ms; filter changed from
  median to nearest of the last three readings so thin or intermittent targets
  are not dropped.
- Fresh probe of both side sensors before choosing a turn direction; the car
  will not turn into a freshly blocked side.
- Added `GUARD;ON` / `GUARD;OFF` (bare `GUARD` toggles), saved in EEPROM byte
  6 (ON by default), echoed as `GUARD=ON|OFF` in live `STATE` lines, and a
  Guard ON/OFF button in the 4WD4M Telemetry panel.
- Firmware version bumped to `0.0.0.3`.

## 0.0.0.2 — 2027-01-01 (round 4, owner bench-test reports)

- Sensor filtering (`Sensor.cpp`): one HC-SR04 at a time, 50 ms rotation,
  median of last 3 readings, clamp 2..200 cm. Fixes crosstalk and false
  echoes that confused avoidance.
- OBS_US avoidance state machine (`ObsUSMode.cpp`): turn until clear with a
  +8 cm hysteresis margin (min 220 ms, max 950 ms); back up 380 ms when all
  three sensors are blocked; settle 120 ms before the next decision; sensors
  keep updating while paused.
- 4WD4M forward crash guard: `F` stops the motors when any front sensor is
  below `DIST_NEAR`; the app has the avoid distance slider in the Telemetry
  tab for 4WD4M too. `STATE` now appends `L=`,`C=`,`R=` in every live mode.
- Prompt 4WD4M: STATE deferred while drive commands stream and sent when the
  link is quiet; `REQ_STATE` skipped while driving; ramp catches up with
  elapsed time and is faster (10 per 8 ms); stops remain immediate; serial
  loop debug print removed.
- Quieter buzzer (`Feedback.cpp`): ~1 kHz soft PWM at ~10% duty, shorter
  beeps (60-80 ms), no serial prints in the buzzer path.
- Retired modes `ESP_SER` / `ESP_CLI` removed from the parser and docs; app
  mode order/names updated too.
- Firmware version bumped to `0.0.0.2`.

## Unreleased — 2026-12-31

- Added stable unique car ID `OBS-XXXXXX` stored in EEPROM bytes 8..11 and
  announced as `ID=` in `STATE`; it survives factory reset.
- Added EEPROM settings memory: speed, last mode, ramp and max speed cap,
  with a settings magic byte. Boot restores them.
- Added `#nnn` speed parsing (fixes the app speed slider commit), `RAMP;ON/OFF`,
  `MAXSPDnnn`, `RESTART`/`REBOOT` and `FACTORY;RESET`.
- Added OBS_US telemetry `L=`, `C=`, `R=`, `DIR=`, `STATUS=Avoiding|Paused`;
  `S` pauses OBS_US and `OBS_US` resumes it. Manual `F/B/L/R` never move the car
  in OBS_US mode.
- Expanded `CAPS` to all fleet tokens with only `4WD4M` and `OBS_US` live.
- Added distinct OBS_US car OLED mirror design in the pro/remote apps.
- Added OBS_US app deck (sensors, direction, ID, speed/max/ramp, restart,
  factory reset) and bounded scrolling for the 2WD1M telemetry column.
- Recorded the 3S / buck 5V / L298P shield power wiring in Readme, storyboard
  and ecosystem docs for future circuit diagrams.
- Round 2 fixes (2026-12-31, after owner device test):
  - `SPD0` / `#0` (sent by the app on E-stop, disconnect and restart) is now a
    neutral stop: motors stop, stored SPEED is kept. It used to store SPD=0,
    which stopped 4WD4M and OBS_US forward from moving.
  - Speed is clamped to 1..`MAXSPD` and written to EEPROM immediately on every
    change (the 2 s write throttle is removed); boot repairs a 0 speed.
  - `FACTORY;RESET` now restarts the Uno after `REPLY=FACTORY;CLEARED`
    (same 250 ms ack delay as `RESTART`).
  - Owner-confirmed power note: the Uno 5V pin is fed by the buck 5 V rail and
    the stacked L298P shield shares that 5 V net (wiring doc ecosystem/24).

## 0.0.0.1 — 2026-12-30

- Rebased on Arduino Uno reference project V2.0.1_MOD hardware and pin map
  (HC-06 on pins 2/3, L298P ENA 10/IN1 12/IN2 9/ENB 11/IN3 13/IN4 8,
  ultrasonic A5/A4, A3/A2, A1/A0, mode switch 7, buzzer 4).
- Classic Bluetooth only; Wi-Fi transport removed.
- Bluetooth device name set to `OBS_US_CAR` (HC-06 module name).
- Firmware version starts at `0.0.0.1`.
- Modes: `4WD4M` (manual, alias `BT`) LIVE, `OBS_US` LIVE, `GSTR_CNTRL` CS.
- Added fleet `CAPS` / `STATE` telemetry and `BT`/`4WD4M` command alias.
- OLED not part of tested hardware yet (optional 0.9"/1.3" I2C TBD).

### 0.0.0.1 round 3 — 2026-12-31 (owner phone test reports)

- Latency/false-stop fix: `STATE` is sent only on a direction change (not on
  every repeated drive byte); `REQ_STATE` sends `STATE` only and is throttled;
  `MANUAL_TIMEOUT_MS` 400 -> 1200 ms; smoother ramp (6 per 10 ms);
  speed changes follow the ramp.
- Quiet motor PWM (~31 kHz) via `setQuietPwm()` in setup.
- CAPS: retired `ESP_SER` / `ESP_CLI` removed; coming-soon modes accepted as a
  stopped `CAP=STUB` stub (not saved) so the app mode cycle never gets stuck.
- User-adjustable OBS_US avoid distance: `DISTnnn` 5..150 cm, EEPROM byte 5,
  `DIST=` on STATE; factory reset -> 20; printed in STATE.
- README / storyboard updated; app changes in pro + remote (round 3).
