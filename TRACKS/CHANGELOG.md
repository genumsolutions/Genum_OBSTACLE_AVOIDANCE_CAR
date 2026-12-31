# Changelog — Genum_OBSTACLE_AVOIDANCE_CAR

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
