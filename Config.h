#ifndef CONFIG_H
#define CONFIG_H

// =====================================================================
// Config.h - Genum_OBSTACLE_AVOIDANCE_CAR (Arduino Uno)
//
// Hardware and pin map match the reference project
// UNO_Base_Project_Obstacle Avoidance Car / UNO_Base_project_V2.0.1_MOD.
// Transport: Classic Bluetooth only (HC-06, SoftwareSerial pins 2/3).
// No Wi-Fi. OLED is NOT part of the tested hardware yet.
// =====================================================================

// Identity
#define FW_NAME    "Obstacle Avoidance Car"
#define FW_VERSION "0.0.0.1"
#define FW_VENDOR  "GENUM SOLUTIONS PVT. LTD."
#define FW_PROJECT "obstacleavoidancecar"

// HC-06 module name (configure the module once with AT+NAME=OBS_US_CAR).
#define BT_DEVICE_NAME "OBS_US_CAR"
#define BT_BAUD        9600

// Motor driver pins (same as reference project)
extern int ENA, IN1, IN2, ENB, IN3, IN4;

// Ultrasonic sensor pins (same as reference project)
extern int L_TRIG, L_ECHO, C_TRIG, C_ECHO, R_TRIG, R_ECHO;

// Mode switch + buzzer (same as reference project)
extern int MODE_SWITCH, BUZZER;

// Shared constants
// Obstacle threshold (same as reference: 20 cm).
extern long DIST_NEAR;
// pulseIn timeout, 10 ms (same as reference V2.0.1_MOD).
extern unsigned long ECHO_TIMEOUT;

// Telemetry cadence: STATE every 1.5 s, matching the fleet protocol.
#define STATE_INTERVAL_MS 1500UL
// Manual-mode auto-stop if no Bluetooth command arrives for this long.
#define MANUAL_TIMEOUT_MS 400UL

#endif
