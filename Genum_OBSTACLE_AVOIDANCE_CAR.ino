#include <SoftwareSerial.h>
#include <EEPROM.h>
#include <avr/wdt.h>
#include "Config.h"
#include "DeviceId.h"
#include "MotorControl.h"
#include "Sensor.h"
#include "Bluetooth.h"
#include "Feedback.h"
#include "ModeManager.h"

// Pin definitions (same as reference UNO_Base_project_V2.0.1_MOD)
int ENA = 10;
int IN1 = 12;
int IN2 = 9;
int ENB = 11;
int IN3 = 13;
int IN4 = 8;

int L_TRIG = A5;
int L_ECHO = A4;
int C_TRIG = A3;
int C_ECHO = A2;
int R_TRIG = A1;
int R_ECHO = A0;

int MODE_SWITCH = 7;
int BUZZER = 4;

// Shared constants
long DIST_NEAR = DIST_NEAR_DEFAULT;
unsigned long ECHO_TIMEOUT = 10000UL; // same as reference V2.0.1_MOD

int SPEED;
int maxSpeedCap = DEFAULT_MAX_SPD;
bool manualMode = true;
bool btConnected = false;

// HC-06 on SoftwareSerial pins 2 (RX) / 3 (TX), same as reference.
SoftwareSerial BT(2, 3);

unsigned long lastSwitchPress = 0;
const unsigned long SWITCH_DEBOUNCE = 300;

#define SWITCH_ACTIVE_LOW true

ModeManager modeManager;

unsigned long lastStateMs = 0;
unsigned long lastDebugPrint = 0;
const unsigned long DEBUG_INTERVAL = 2000;

void setup() {
  // Disable the watchdog and clear its reset flag (soft reset uses it).
  MCUSR = 0;
  wdt_disable();

  pinMode(ENA, OUTPUT); pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(ENB, OUTPUT); pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(L_TRIG, OUTPUT); pinMode(L_ECHO, INPUT);
  pinMode(C_TRIG, OUTPUT); pinMode(C_ECHO, INPUT);
  pinMode(R_TRIG, OUTPUT); pinMode(R_ECHO, INPUT);
  pinMode(MODE_SWITCH, INPUT_PULLUP);
  pinMode(BUZZER, OUTPUT);

  // Quiet motor PWM (~31 kHz instead of the default ~490 Hz whine).
  setQuietPwm();

  Serial.begin(9600);
  BT.begin(BT_BAUD);
  BT.setTimeout(50);

  initDeviceId();

  // Restore saved settings from EEPROM: speed, max speed cap, ramp, mode.
  // A magic byte separates a real saved block from blank (0xFF) EEPROM.
  if (EEPROM.read(EEPROM_ADDR_SETTINGS_MAGIC) != EEPROM_SETTINGS_MAGIC) {
    SPEED = DEFAULT_SPEED;
    maxSpeedCap = DEFAULT_MAX_SPD;
    setRampEnabled(true);
    EEPROM.update(EEPROM_ADDR_SPEED, (uint8_t)SPEED);
    EEPROM.update(EEPROM_ADDR_MODE, 0);
    EEPROM.update(EEPROM_ADDR_RAMP, 1);
    EEPROM.update(EEPROM_ADDR_MAXSPD, (uint8_t)maxSpeedCap);
    DIST_NEAR = DIST_NEAR_DEFAULT;
    EEPROM.update(EEPROM_ADDR_DIST, (uint8_t)DIST_NEAR_DEFAULT);
    EEPROM.update(EEPROM_ADDR_SETTINGS_MAGIC, EEPROM_SETTINGS_MAGIC);
  } else {
    uint8_t savedMax = EEPROM.read(EEPROM_ADDR_MAXSPD);
    maxSpeedCap = (savedMax >= MIN_SPEED_CAP && savedMax <= MAX_SPEED_CAP)
                    ? savedMax : DEFAULT_MAX_SPD;

    uint8_t savedSpeed = EEPROM.read(EEPROM_ADDR_SPEED);
    SPEED = (savedSpeed >= 1) ? savedSpeed : DEFAULT_SPEED;
    if (SPEED > maxSpeedCap) SPEED = maxSpeedCap;
    if (SPEED < 1) SPEED = 1;
    // Repair a 0/garbage speed left by an older build (SPD0 used to store 0).
    EEPROM.update(EEPROM_ADDR_SPEED, (uint8_t)SPEED);

    uint8_t savedRamp = EEPROM.read(EEPROM_ADDR_RAMP);
    setRampEnabled(savedRamp != 0);

    uint8_t savedDist = EEPROM.read(EEPROM_ADDR_DIST);
    DIST_NEAR = (savedDist >= DIST_NEAR_MIN && savedDist <= DIST_NEAR_MAX)
                  ? savedDist : DIST_NEAR_DEFAULT;
    EEPROM.update(EEPROM_ADDR_DIST, (uint8_t)DIST_NEAR);
  }

  stopCar();
  resetPWM();

  // Startup beep pattern (2 beeps, same as reference).
  buzzerNotify(2, 100, BUZZER);

  modeManager.init();
  manualMode = (modeManager.getActiveMode() == MODE_BLUETOOTH);

  Serial.print(FW_NAME);
  Serial.print(" v");
  Serial.println(FW_VERSION);
  Serial.print("Device ID: ");
  Serial.println(deviceId());
  Serial.print("Startup complete. Mode: ");
  Serial.print(modeManager.activeToken());
  Serial.println(", BT name: OBS_US_CAR");
}

void loop() {
  updateMotorRamps();

  bool pressed = SWITCH_ACTIVE_LOW ? (digitalRead(MODE_SWITCH) == LOW)
                                   : (digitalRead(MODE_SWITCH) == HIGH);

  // Hardware button toggles 4WD4M <-> OBS_US (debounced).
  if (pressed && millis() - lastSwitchPress > SWITCH_DEBOUNCE) {
    lastSwitchPress = millis();
    if (modeManager.isStubMode()) {
      // Leave a coming-soon stub with the hardware switch -> 4WD4M.
      manualMode = true;
      stopCar(); resetPWM();
      buzzerNotify(1, 150, BUZZER);
      modeManager.setActiveMode(MODE_BLUETOOTH);
    } else if (modeManager.getActiveMode() == MODE_BLUETOOTH) {
      manualMode = false;
      stopCar(); resetPWM();
      buzzerNotify(2, 150, BUZZER);
      modeManager.setActiveMode(MODE_OBSUS);
      modeManager.setObsPaused(false);
    } else {
      manualMode = true;
      stopCar(); resetPWM();
      buzzerNotify(1, 150, BUZZER);
      modeManager.setActiveMode(MODE_BLUETOOTH);
    }
    if (btConnected) sendStateLine();
  }

  checkBluetoothCommands();
  modeManager.update();
  updateBuzzer(BUZZER);

  // Periodic STATE broadcast for the app and ESP remote.
  if (btConnected && millis() - lastStateMs >= STATE_INTERVAL_MS) {
    lastStateMs = millis();
    sendStateLine();
  }

  // Rate-limited serial debug (does not touch Bluetooth).
  if (millis() - lastDebugPrint > DEBUG_INTERVAL) {
    lastDebugPrint = millis();
    Serial.print("Active mode: ");
    Serial.println(modeManager.activeToken());
  }
}
