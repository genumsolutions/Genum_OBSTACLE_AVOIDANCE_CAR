#include <SoftwareSerial.h>
#include <EEPROM.h>
#include "Config.h"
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
long DIST_NEAR = 20;                 // cm, same as reference
unsigned long ECHO_TIMEOUT = 10000UL; // same as reference V2.0.1_MOD

int SPEED;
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
  pinMode(ENA, OUTPUT); pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(ENB, OUTPUT); pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(L_TRIG, OUTPUT); pinMode(L_ECHO, INPUT);
  pinMode(C_TRIG, OUTPUT); pinMode(C_ECHO, INPUT);
  pinMode(R_TRIG, OUTPUT); pinMode(R_ECHO, INPUT);
  pinMode(MODE_SWITCH, INPUT_PULLUP);
  pinMode(BUZZER, OUTPUT);

  Serial.begin(9600);
  BT.begin(BT_BAUD);
  BT.setTimeout(50);

  // Restore last saved speed from EEPROM; fallback to reference default (~109).
  SPEED = EEPROM.read(0);
  if (SPEED <= 0 || SPEED > 255) {
    SPEED = int(115 * 0.95);
  }

  stopCar();
  resetPWM();

  // Startup beep pattern (2 beeps, same as reference).
  buzzerNotify(2, 100, BUZZER);

  modeManager.init();
  Serial.print(FW_NAME);
  Serial.print(" v");
  Serial.println(FW_VERSION);
  Serial.println("Startup complete. Mode: 4WD4M (Bluetooth manual), BT name: OBS_US_CAR");
}

void loop() {
  updateMotorRamps();

  bool pressed = SWITCH_ACTIVE_LOW ? (digitalRead(MODE_SWITCH) == LOW)
                                   : (digitalRead(MODE_SWITCH) == HIGH);

  // Hardware button toggles 4WD4M <-> OBS_US (debounced).
  if (pressed && millis() - lastSwitchPress > SWITCH_DEBOUNCE) {
    lastSwitchPress = millis();
    if (modeManager.getActiveMode() == MODE_BLUETOOTH) {
      manualMode = false;
      stopCar(); resetPWM();
      buzzerNotify(2, 150, BUZZER);
      modeManager.setActiveMode(MODE_OBSUS);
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
