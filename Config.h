#ifndef CONFIG_H
#define CONFIG_H

// =====================================================================
// Config.h - Genum_OBSTACLE_AVOIDANCE_CAR (Arduino Uno)
//
// Hardware and pin map match the reference project
// UNO_Base_Project_Obstacle Avoidance Car / UNO_Base_project_V2.0.1_MOD.
// Transport: Classic Bluetooth only (HC-06, SoftwareSerial pins 2/3).
// No Wi-Fi.
//
// Power setup (owner check 2026-12-30):
//   - 3 x 3.7 V cells (3S pack, ~11.1 V) in parallel feed:
//       * L298P motor supply (shield cascaded over the Uno), and
//       * DC-DC buck converter -> 5 V rail.
//   - The 5 V rail feeds the 3 x HC-SR04 ultrasonic sensors, the HC-06
//     Bluetooth module, and the Arduino Uno 5V pin.
//   - The L298P driver is a shield stacked (cascaded) over the Uno. The
//     owner also confirmed (2026-12-31) that the Uno is powered by the 5 V
//     rail: the buck 5 V rail feeds the Uno 5V pin, and the stacked L298P
//     shield shares that same 5 V connection over the Uno.
//
// OLED: optional 1.3" SH1106 on I2C A4 (SDA) / A5 (SCL). To free those
// pins the left ultrasonic sensor was moved to digital pins D5 (TRIG) /
// D6 (ECHO). See test.ino and Readme.md pin map. Tested in this test
// project; not yet in the main obstacle car firmware.
// =====================================================================

// Identity
#define FW_NAME    "Obstacle Avoidance Car"
#define FW_VERSION "0.0.0.3"
#define FW_VENDOR  "GENUM SOLUTIONS PVT. LTD."
#define FW_PROJECT "obstacleavoidancecar"

// HC-06 module name (configured with AT+NAMEOBS_US_CAR, PIN 1234).
#define BT_DEVICE_NAME "OBS_US_CAR"
#define BT_BAUD        9600

// Motor driver pins (same as reference project)
extern int ENA, IN1, IN2, ENB, IN3, IN4;

// Ultrasonic sensor pins (same as reference project)
extern int L_TRIG, L_ECHO, C_TRIG, C_ECHO, R_TRIG, R_ECHO;

// Mode switch + buzzer (same as reference project)
extern int MODE_SWITCH, BUZZER;

// Shared constants
// Obstacle threshold in cm. Default 20 cm (same as reference), adjustable by
// the user from the app (`DISTnnn`) and saved in EEPROM (factory reset -> 20).
extern long DIST_NEAR;
// pulseIn timeout, 10 ms (same as reference V2.0.1_MOD).
extern unsigned long ECHO_TIMEOUT;

// Telemetry cadence: STATE every 1.5 s, matching the fleet protocol.
#define STATE_INTERVAL_MS 1500UL
// Manual-mode auto-stop if no Bluetooth command arrives for this long.
// 1200 ms tolerates SoftwareSerial TX blocking, the 2 s REQ_STATE poll and
// Android BT write latency without false stops while the pad is held.
#define MANUAL_TIMEOUT_MS 1200UL

// Defaults
#define DEFAULT_SPEED 109
#define MIN_SPEED_CAP 100
#define MAX_SPEED_CAP 255
#define DEFAULT_MAX_SPD 250

// EEPROM layout (speed is byte 0, same as reference)
#define EEPROM_ADDR_SPEED   0
#define EEPROM_ADDR_MODE    1   // 0 = 4WD4M, 1 = OBS_US
#define EEPROM_ADDR_RAMP    2   // 0 = OFF, 1 = ON
#define EEPROM_ADDR_MAXSPD  3   // 100..255
#define EEPROM_ADDR_SETTINGS_MAGIC 4 // 0x5A = settings block initialized
#define EEPROM_SETTINGS_MAGIC 0x5A
#define EEPROM_ADDR_DIST    5   // obstacle avoid distance in cm (5..150)
#define EEPROM_ADDR_GUARD   6   // 4WD4M forward guard: 0 = OFF, 1 = ON
#define EEPROM_ADDR_ID_MAGIC 8  // 0xA5, bytes 9..11 hold the ID seed
#define EEPROM_MAGIC_ID     0xA5

#define DIST_NEAR_DEFAULT 20
#define DIST_NEAR_MIN 5
#define DIST_NEAR_MAX 150

#endif
