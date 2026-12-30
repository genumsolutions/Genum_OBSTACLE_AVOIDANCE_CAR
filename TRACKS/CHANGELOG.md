# Changelog — Genum_OBSTACLE_AVOIDANCE_CAR

## 0.0.0.1 — 2026-12-30

- Rebased on Arduino Uno reference project V2.0.1_MOD hardware and pin map
  (HC-06 on pins 2/3, L298N ENA 10/IN1 12/IN2 9/ENB 11/IN3 13/IN4 8,
  ultrasonic A5/A4, A3/A2, A1/A0, mode switch 7, buzzer 4).
- Classic Bluetooth only; Wi-Fi transport removed.
- Bluetooth device name set to `OBS_US_CAR` (HC-06 module name).
- Firmware version starts at `0.0.0.1`.
- Modes: `4WD4M` (manual, alias `BT`) LIVE, `OBS_US` LIVE, `GSTR_CNTRL` CS.
- Added fleet `CAPS` / `STATE` telemetry and `BT`/`4WD4M` command alias.
- OLED not part of tested hardware yet (optional 0.9"/1.3" I2C TBD).
