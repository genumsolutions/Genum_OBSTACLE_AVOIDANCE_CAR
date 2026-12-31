/*
  Bluetooth.cpp
  Parser for Classic Bluetooth (HC-06) commands with ModeManager integration.
  Keeps the reference command set and adds fleet telemetry, settings memory,
  restart/reset, and OBS_US sensor/direction telemetry:
    F, B, L, R, S      movement (4WD4M mode only; S pauses OBS_US)
    SPDnnn / #nnn      speed 1..maxSpeedCap, persisted in EEPROM (app slider uses #)
    SPD0 / #0          neutral stop: motors stop, stored speed is NOT changed
    BT | 4WD4M         manual mode (4WD4M)
    OBS_US             obstacle avoidance (also resumes OBS_US)
    RAMP;ON|OFF        motor ramping, persisted
    MAXSPDnnn          beginner max-speed cap, persisted
    DISTnnn            OBS_US avoid distance 5..150 cm, persisted
    GUARD;ON|OFF       4WD4M forward crash guard, persisted (bare GUARD toggles)
    RESTART | REBOOT   reply RESTART;OK, then reset the Uno
    FACTORY;RESET      clear saved settings, reply FACTORY;CLEARED
    CAPS               reply with CAPS;...
    REQ_STATE          reply with STATE (throttled; CAPS is sent on connect)
  Coming-soon fleet modes are accepted as a STOPPED stub state
  (MODE=<token>;CAP=STUB, not saved). Retired tokens answer UNKNOWN_MODE.
  Movement repeats do NOT echo STATE (only a direction change does) so a
  9600-baud SoftwareSerial TX cannot block the drive stream.
*/

#include <Arduino.h>
#include <avr/wdt.h>
#include "Bluetooth.h"
#include "MotorControl.h"
#include "Feedback.h"
#include "Config.h"
#include "ModeManager.h"
#include "DeviceId.h"
#include "Sensor.h"
#include <EEPROM.h>
#include <SoftwareSerial.h>

#define DEBUG 0

extern SoftwareSerial BT;   // defined in main sketch
extern bool btConnected;
extern bool manualMode;
extern int SPEED;
extern int maxSpeedCap;
extern bool guardEnabled;
extern ModeManager modeManager;
extern int BUZZER;

static char lastMove = 'S';
unsigned long lastCmdTime = 0;

static char buffer[64];
static uint8_t bufIndex = 0;

static char pendingReply[32] = "";
static unsigned long lastStateSentAt = 0;
static bool statePending = false;

// True while a manual drive command is streaming. STATE lines are deferred
// during this time because SoftwareSerial TX at 9600 baud disables RX
// interrupts and would drop the next held-direction byte.
static bool manualDriving() {
  return !modeManager.isStubMode() &&
         modeManager.getActiveMode() == MODE_BLUETOOTH &&
         (lastMove != 'S' || (millis() - lastCmdTime) < 250UL);
}

// Forward guard for 4WD4M: stop the car before it hits an obstacle.
static bool frontBlocked() {
  if (!guardEnabled) return false;
  return sensorCm(SENSOR_CENTER) < DIST_NEAR ||
         sensorCm(SENSOR_LEFT) < DIST_NEAR ||
         sensorCm(SENSOR_RIGHT) < DIST_NEAR;
}

// Send one newline-terminated line to the phone/remote.
static void btSendLine(const char* line) {
  if (!BT) return;
  BT.print(line);
  BT.print('\n');
}

static const char* manualDirection() {
  switch (lastMove) {
    case 'F': return "Forward";
    case 'B': return "Backward";
    case 'L': return "Left";
    case 'R': return "Right";
    default:  return "Stop";
  }
}

void sendStateLine() {
  char out[208];
  lastStateSentAt = millis();
  bool stub = modeManager.isStubMode();
  bool isObs = (!stub && modeManager.getActiveMode() == MODE_OBSUS);
  const char* status;
  const char* dir;
  if (stub) {
    status = "Coming soon";
    dir = "Stop";
  } else if (isObs) {
    status = modeManager.isObsPaused() ? "Paused" : "Avoiding";
    dir = modeManager.obsDirection();
  } else {
    dir = manualDirection();
    status = dir;
  }

  int n = snprintf(out, sizeof(out),
           "STATE;MODE=%s;SPD=%d;STATUS=%s;DIR=%s;ID=%s;RAMP=%s;MAXSPD=%d;DIST=%ld",
           modeManager.activeToken(), SPEED, status, dir, deviceId(),
           isRampEnabled() ? "ON" : "OFF", maxSpeedCap, DIST_NEAR);
  if (stub && n > 0 && n < (int)sizeof(out)) {
    n += snprintf(out + n, sizeof(out) - n, ";CAP=STUB");
  }
  // Live modes report the filtered L/C/R distances so the app can show the
  // forward guard and the OBS_US telemetry. Stub modes stay stopped.
  if (!stub && n > 0 && n < (int)sizeof(out)) {
    n += snprintf(out + n, sizeof(out) - n, ";L=%ld;C=%ld;R=%ld;GUARD=%s",
                  sensorCm(SENSOR_LEFT), sensorCm(SENSOR_CENTER),
                  sensorCm(SENSOR_RIGHT), guardEnabled ? "ON" : "OFF");
  }
  if (pendingReply[0] != '\0' && n > 0 && n < (int)sizeof(out)) {
    snprintf(out + n, sizeof(out) - n, ";REPLY=%s", pendingReply);
    pendingReply[0] = '\0';
  }
  btSendLine(out);
}

void sendCapsLine() {
  char out[200];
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
  size_t start = 0;
  while (str[start] == ' ' || str[start] == '\t') start++;
  if (start > 0) memmove(str, str + start, strlen(str + start) + 1);
}

// Parse SPDnnn / SPD:nnn / SPD=nnn / #nnn. Returns true when the line is a
// speed-set command (including stop-like speed 0).
static bool parseSpeedCommand(const char* cmd, int* outVal) {
  const char* p = NULL;
  if (cmd[0] == '#') {
    p = cmd + 1;
  } else if (strncasecmp(cmd, "SPD", 3) == 0) {
    p = cmd + 3;
    while (*p == ':' || *p == '=' || *p == ' ') p++;
  } else {
    return false;
  }
  if (*p == '\0') return false;
  char* end = NULL;
  long v = strtol(p, &end, 10);
  if (end == p) return false;
  *outVal = (int)constrain(v, 0, 255);
  return true;
}

static void applySpeedValue(int val) {
  // Never store 0: 0 is the neutral stop line (SPD0), not a speed. A 0 in
  // SPEED would freeze OBS_US forward and the next manual drive.
  val = constrain(val, 1, maxSpeedCap);
  SPEED = val;
  // Commit to EEPROM right away so the remembered speed cannot be lost by a
  // quick restart or power cut after the slider release.
  EEPROM.update(EEPROM_ADDR_SPEED, (uint8_t)SPEED);
  if (!modeManager.isStubMode() && modeManager.getActiveMode() == MODE_BLUETOOTH) {
    if (lastMove != 'S' && SPEED > 0) {
      applyImmediateSpeed(lastMove);
    } else if (SPEED == 0) {
      stopCar();
    }
  }
  Serial.print("Speed updated: ");
  Serial.println(SPEED);
}

static void softReset() {
  wdt_enable(WDTO_15MS);
  while (1) {}
}

static void factoryResetSettings() {
  SPEED = DEFAULT_SPEED;
  maxSpeedCap = DEFAULT_MAX_SPD;
  lastMove = 'S';
  EEPROM.update(EEPROM_ADDR_SPEED, (uint8_t)SPEED);
  EEPROM.update(EEPROM_ADDR_MAXSPD, (uint8_t)maxSpeedCap);
  EEPROM.update(EEPROM_ADDR_RAMP, 1);
  DIST_NEAR = DIST_NEAR_DEFAULT;
  EEPROM.update(EEPROM_ADDR_DIST, (uint8_t)DIST_NEAR_DEFAULT);
  guardEnabled = true;
  EEPROM.update(EEPROM_ADDR_GUARD, 1);
  setRampEnabled(true);
  manualMode = true;
  modeManager.setActiveMode(MODE_BLUETOOTH);
  stopCar();
  resetPWM();
  EEPROM.update(EEPROM_ADDR_MODE, 0);
}

// Returns true when the command was handled (mode/telemetry/setting).
static bool handleFleetAndModeCommand(const char* cmd) {
  if (strcasecmp(cmd, "CAPS") == 0) {
    sendCapsLine();
    return true;
  }
  if (strcasecmp(cmd, "REQ_STATE") == 0) {
    // CAPS is sent once on connect. The app polls REQ_STATE every 2 s; reply
    // with STATE only, and skip it when a STATE went out < 700 ms ago or while
    // a manual drive command is streaming (do not block the drive link).
    if (!manualDriving() && millis() - lastStateSentAt > 700UL) {
      sendStateLine();
    }
    return true;
  }
  if (strcasecmp(cmd, "BT") == 0 || strcasecmp(cmd, "4WD4M") == 0) {
    manualMode = true;
    stopCar(); resetPWM();
    lastMove = 'S';
    buzzerNotify(1, 80, BUZZER);
    modeManager.setActiveMode(MODE_BLUETOOTH);
    sendStateLine();
    return true;
  }
  if (strcasecmp(cmd, "OBS_US") == 0) {
    manualMode = false;
    stopCar(); resetPWM();
    lastMove = 'S';
    buzzerNotify(2, 80, BUZZER);
    modeManager.setActiveMode(MODE_OBSUS);
    modeManager.setObsPaused(false);
    sendStateLine();
    return true;
  }
  if (strncasecmp(cmd, "RAMP", 4) == 0) {
    bool on = true;
    const char* p = cmd + 4;
    while (*p == ';' || *p == ' ' || *p == ':' || *p == '=') p++;
    if (*p) {
      if (strcasecmp(p, "OFF") == 0 || strcmp(p, "0") == 0) on = false;
      else if (strcasecmp(p, "ON") == 0 || strcmp(p, "1") == 0) on = true;
    }
    setRampEnabled(on);
    EEPROM.update(EEPROM_ADDR_RAMP, on ? 1 : 0);
    snprintf(pendingReply, sizeof(pendingReply), "RAMP;OK;%d", on ? 1 : 0);
    sendStateLine();
    return true;
  }
  if (strncasecmp(cmd, "MAXSPD", 6) == 0) {
    const char* p = cmd + 6;
    while (*p == ';' || *p == ':' || *p == '=' || *p == ' ') p++;
    if (*p) {
      long v = atol(p);
      int cap = (int)constrain(v, MIN_SPEED_CAP, MAX_SPEED_CAP);
      maxSpeedCap = cap;
      EEPROM.update(EEPROM_ADDR_MAXSPD, (uint8_t)cap);
      if (SPEED > cap) {
        SPEED = cap;
        EEPROM.update(EEPROM_ADDR_SPEED, (uint8_t)SPEED);
        if (modeManager.getActiveMode() == MODE_BLUETOOTH && lastMove != 'S') {
          applyImmediateSpeed(lastMove);
        }
      }
      sendStateLine();
    }
    return true;
  }
  if (strcasecmp(cmd, "RESTART") == 0 || strcasecmp(cmd, "REBOOT") == 0) {
    stopCar();
    resetPWM();
    snprintf(pendingReply, sizeof(pendingReply), "RESTART;OK");
    sendStateLine();
    delay(250); // let the HC-06 send the ack at 9600 baud before the reset
    softReset();
    return true;
  }
  if (strncasecmp(cmd, "FACTORY;RESET", 14) == 0) {
    factoryResetSettings();
    snprintf(pendingReply, sizeof(pendingReply), "FACTORY;CLEARED");
    sendStateLine();
    delay(250); // let the HC-06 send the ack at 9600 baud before the reset
    softReset();
    return true;
  }
  if (strncasecmp(cmd, "DIST", 4) == 0) {
    const char* p = cmd + 4;
    while (*p == ';' || *p == ':' || *p == '=' || *p == ' ') p++;
    if (*p) {
      long v = atol(p);
      if (v < DIST_NEAR_MIN) v = DIST_NEAR_MIN;
      if (v > DIST_NEAR_MAX) v = DIST_NEAR_MAX;
      DIST_NEAR = (long)v;
      EEPROM.update(EEPROM_ADDR_DIST, (uint8_t)DIST_NEAR);
      snprintf(pendingReply, sizeof(pendingReply), "DIST;OK;%ld", DIST_NEAR);
    }
    sendStateLine();
    return true;
  }
  if (strncasecmp(cmd, "GUARD", 5) == 0) {
    const char* p = cmd + 5;
    while (*p == ';' || *p == ':' || *p == '=' || *p == ' ') p++;
    bool on = !guardEnabled;
    if (*p) {
      if (strcasecmp(p, "OFF") == 0 || strcmp(p, "0") == 0) on = false;
      else if (strcasecmp(p, "ON") == 0 || strcmp(p, "1") == 0) on = true;
    }
    guardEnabled = on;
    EEPROM.update(EEPROM_ADDR_GUARD, guardEnabled ? 1 : 0);
    // Turning the guard ON while already driving forward at an obstacle: stop.
    if (guardEnabled && lastMove == 'F' && frontBlocked()) {
      stopCar();
      lastMove = 'S';
      lastCmdTime = millis();
    }
    snprintf(pendingReply, sizeof(pendingReply), "GUARD;OK;%d", guardEnabled ? 1 : 0);
    sendStateLine();
    return true;
  }
  if (strcasecmp(cmd, "ESTOP") == 0) {
    stopCar(); resetPWM();
    lastMove = 'S';
    if (modeManager.getActiveMode() == MODE_OBSUS) {
      modeManager.setObsPaused(true);
    }
    sendStateLine();
    return true;
  }
  if (strcasecmp(cmd, "GSTR_CNTRL") == 0 || strcasecmp(cmd, "PATH") == 0 ||
      strcasecmp(cmd, "OBS_IR") == 0 || strcasecmp(cmd, "MAN") == 0 ||
      strcasecmp(cmd, "AUTO") == 0 || strcasecmp(cmd, "2WD1M") == 0) {
    // Coming-soon fleet mode: accept the toggle, stop the car and report a
    // STOPPED stub state (CAP=STUB) so the app/remote can cycle through every
    // mode and never get stuck. Not saved; 4WD4M/OBS_US leave the stub.
    lastMove = 'S';
    modeManager.setStubMode(cmd);
    manualMode = false;
    buzzerNotify(2, 60, BUZZER);
    sendStateLine();
    return true;
  }
  return false;
}

void checkBluetoothCommands() {
  while (BT.available()) {
    char c = BT.read();

    if (!btConnected) {
      btConnected = true;
      buzzerNotify(1, 60, BUZZER);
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

      // Speed update: SPDnnn or #nnn; accepted in all modes (speed applies to
      // OBS_US forward speed too).
      int speedVal = 0;
      if (parseSpeedCommand(buffer, &speedVal)) {
        if (speedVal <= 0) {
          // SPD0 / #0 is the fleet's neutral stop line (the app sends it on
          // E-stop, disconnect and restart). Stop the motors but keep the
          // remembered SPEED so the next drive and OBS_US forward still move.
          stopCar();
          if (modeManager.getActiveMode() == MODE_BLUETOOTH) lastMove = 'S';
          lastCmdTime = millis();
          sendStateLine();
          continue;
        }
        applySpeedValue(speedVal);
        lastCmdTime = millis();
        sendStateLine();
        continue;
      }

      // Mode / telemetry / setting commands are accepted in every mode.
      if (handleFleetAndModeCommand(buffer)) continue;

      // Movement commands only in 4WD4M. In OBS_US only S is accepted and it
      // pauses the autonomous routine; F/B/L/R never move the car there.
      if (buffer[1] == '\0') {
        char cmd = buffer[0];
        bool stub = modeManager.isStubMode();
        if (!stub && modeManager.getActiveMode() == MODE_BLUETOOTH) {
          if (cmd == 'F' || cmd == 'B' || cmd == 'L' || cmd == 'R' || cmd == 'S') {
            char prev = lastMove;
            if (cmd == 'F' && frontBlocked()) {
              // Forward guard: stop before hitting the obstacle. Announce the
              // stop once (on the transition) so the app shows the truth.
              stopCar();
              lastMove = 'S';
              lastCmdTime = millis();
              if (prev != 'S') sendStateLine();
            } else {
              handleMovement(buffer);
              lastMove = cmd;
              lastCmdTime = millis();
              updateMotorRamps();
              // STATE is deferred until the drive stream is quiet. Sending a
              // ~120 ms line while the phone streams held-direction bytes
              // blocked SoftwareSerial RX and dropped commands.
              if (cmd != prev) statePending = true;
            }
          }
        } else if (!stub && modeManager.getActiveMode() == MODE_OBSUS) {
          if (cmd == 'S') {
            modeManager.setObsPaused(true);
            lastMove = 'S';
            sendStateLine();
          }
        }
      }
    } else {
      buffer[bufIndex++] = c;
    }
  }

  // Timeout stop ONLY in manual 4WD4M mode (never in stub).
  if (!modeManager.isStubMode() && modeManager.getActiveMode() == MODE_BLUETOOTH) {
    if (millis() - lastCmdTime > MANUAL_TIMEOUT_MS) {
      if (lastMove != 'S') {
        stopCar();
        lastMove = 'S';
        statePending = true;
      }
    }
  }
}

void serviceStateBroadcast() {
  if (!btConnected) return;
  bool activeDrive = manualDriving();
  if (statePending && !activeDrive) {
    statePending = false;
    sendStateLine();
    return;
  }
  if (!activeDrive && millis() - lastStateSentAt >= STATE_INTERVAL_MS) {
    sendStateLine();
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
