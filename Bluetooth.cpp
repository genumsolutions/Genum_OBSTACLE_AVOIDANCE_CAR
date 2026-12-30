/*
  Bluetooth.cpp
  Parser for Classic Bluetooth (HC-06) commands with ModeManager integration.
  Keeps the reference command set and adds fleet aliases / telemetry:
    F, B, L, R, S      movement (manual 4WD4M mode only)
    SPDnnn             speed 0..255, persisted in EEPROM
    BT | 4WD4M         manual mode (4WD4M)
    OBS_US             obstacle avoidance
    CAPS               reply with CAPS;...
    REQ_STATE          reply immediately with STATE;...
  GSTR_CNTRL, PATH and other fleet modes are announced CS; a request for them
  is answered with NACK;E=MODE_NOT_READY;ARG=<token>.
*/

#include <Arduino.h>
#include "Bluetooth.h"
#include "MotorControl.h"
#include "Feedback.h"
#include "Config.h"
#include "ModeManager.h"
#include <EEPROM.h>
#include <SoftwareSerial.h>

#define DEBUG 0

extern SoftwareSerial BT;   // defined in main sketch
extern bool btConnected;
extern bool manualMode;
extern int SPEED;
extern ModeManager modeManager;
extern int BUZZER;

static char lastMove = 'S';
unsigned long lastCmdTime = 0;

static char buffer[64];
static uint8_t bufIndex = 0;

unsigned long lastEEPROMWrite = 0;
const unsigned long EEPROM_INTERVAL = 2000;

// Send one newline-terminated line to the phone/remote.
static void btSendLine(const char* line) {
  if (!BT) return;
  BT.print(line);
  BT.print('\n');
}

void sendStateLine() {
  char out[96];
  const char* status = "Stop";
  if (modeManager.getActiveMode() == MODE_OBSUS) {
    status = "Avoiding";
  } else {
    switch (lastMove) {
      case 'F': status = "Forward"; break;
      case 'B': status = "Backward"; break;
      case 'L': status = "Left"; break;
      case 'R': status = "Right"; break;
      default:  status = "Stop"; break;
    }
  }
  snprintf(out, sizeof(out), "STATE;MODE=%s;SPD=%d;STATUS=%s",
           modeManager.activeToken(), SPEED, status);
  btSendLine(out);
}

void sendCapsLine() {
  char out[160];
  snprintf(out, sizeof(out), "CAPS;%s", buildCapsMap());
  btSendLine(out);
}

// --- robust sanitizer ---
static void sanitize(char* str) {
  size_t len = strlen(str);
  while (len > 0 &&
        (str[len-1] == '\n' || str[len-1] == '\r' || str[len-1] == ' ' || str[len-1] == '\t')) {
    str[len-1] = '\0';
    len--;
  }
  // Trim leading spaces
  size_t start = 0;
  while (str[start] == ' ' || str[start] == '\t') start++;
  if (start > 0) memmove(str, str + start, strlen(str + start) + 1);
}

// Returns true when the command was a mode/telemetry command (not movement).
static bool handleFleetAndModeCommand(const char* cmd) {
  // Exact/case-insensitive comparisons.
  if (strcasecmp(cmd, "CAPS") == 0) {
    sendCapsLine();
    return true;
  }
  if (strcasecmp(cmd, "REQ_STATE") == 0) {
    sendCapsLine();
    sendStateLine();
    return true;
  }
  if (strcasecmp(cmd, "BT") == 0 || strcasecmp(cmd, "4WD4M") == 0) {
    manualMode = true;
    stopCar(); resetPWM();
    lastMove = 'S';
    buzzerNotify(1, 150, BUZZER);
    modeManager.setActiveMode(MODE_BLUETOOTH);
    sendStateLine();
    return true;
  }
  if (strcasecmp(cmd, "OBS_US") == 0) {
    manualMode = false;
    stopCar(); resetPWM();
    lastMove = 'S';
    buzzerNotify(2, 150, BUZZER);
    modeManager.setActiveMode(MODE_OBSUS);
    sendStateLine();
    return true;
  }
  if (strcasecmp(cmd, "GSTR_CNTRL") == 0 || strcasecmp(cmd, "PATH") == 0 ||
      strcasecmp(cmd, "OBS_IR") == 0 || strcasecmp(cmd, "MAN") == 0 ||
      strcasecmp(cmd, "AUTO") == 0 || strcasecmp(cmd, "2WD1M") == 0) {
    char out[80];
    snprintf(out, sizeof(out), "NACK;E=MODE_NOT_READY;ARG=%s", cmd);
    btSendLine(out);
    return true;
  }
  return false;
}

void checkBluetoothCommands() {
  while (BT.available()) {
    char c = BT.read();

    if (!btConnected) {
      btConnected = true;
      buzzerNotify(1, 150, BUZZER);
      // On connect, announce the availability map and current state once.
      sendCapsLine();
      sendStateLine();
#if DEBUG
      Serial.println("Bluetooth connected");
#endif
    }

    if (c == '\n' || c == '\r' || bufIndex >= sizeof(buffer) - 1) {
      if (bufIndex == 0) continue;
      buffer[bufIndex] = '\0';
      bufIndex = 0;

      sanitize(buffer);
      if (buffer[0] == '\0') continue;

      // Speed update: "SPDnnn" always allowed in all modes.
      if (strncasecmp(buffer, "SPD", 3) == 0) {
        int val = atoi(buffer + 3);
        val = constrain(val, 0, 255);

        if (abs(val - SPEED) >= 5) {
          SPEED = val;
          if (millis() - lastEEPROMWrite > EEPROM_INTERVAL) {
            EEPROM.update(0, (uint8_t)SPEED);
            lastEEPROMWrite = millis();
          }
          if (manualMode && lastMove != 'S') {
            applyImmediateSpeed(lastMove);
          }
          Serial.print("Speed updated: ");
          Serial.println(SPEED);
        }
        lastCmdTime = millis();
        continue;
      }

      // Mode / telemetry commands are accepted in every mode.
      if (handleFleetAndModeCommand(buffer)) continue;

      // Movement commands only in manual mode (4WD4M).
      if (manualMode) {
        handleMovement(buffer);
        lastMove = buffer[0];
        lastCmdTime = millis();
        sendStateLine();
      }
    } else {
      buffer[bufIndex++] = c;
    }
  }

  // Timeout stop ONLY in manual mode.
  if (manualMode) {
    if (millis() - lastCmdTime > MANUAL_TIMEOUT_MS) {
      if (lastMove != 'S') {
        stopCar();
        lastMove = 'S';
        sendStateLine();
      }
    }
  }
}

void handleMovement(const char* cmdStr) {
  char cmd = cmdStr[0];
  switch (cmd) {
    case 'F': forward();     break;
    case 'B': backward();    break;
    case 'L': strongLeft();  break;
    case 'R': strongRight(); break;
    case 'S': stopCar();     break;
    default:  stopCar();     break;
  }
}
