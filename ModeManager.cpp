#include "ModeManager.h"
#include "Bluetooth.h"
#include "ObsUSMode.h"
#include "MotorControl.h"
#include "Config.h"
#include <Arduino.h>
#include <EEPROM.h>
#include <string.h>

// Static instance of obstacle avoidance mode
static ObsUSMode obsMode;

extern bool manualMode;

void ModeManager::init() {
    // Remember the last used mode (0 = 4WD4M, 1 = OBS_US). Blank or
    // uninitialized EEPROM falls back to 4WD4M. A coming-soon stub is never
    // saved, so boot always returns to a live mode.
    uint8_t savedMode = 0;
    if (EEPROM.read(EEPROM_ADDR_SETTINGS_MAGIC) == EEPROM_SETTINGS_MAGIC) {
        savedMode = EEPROM.read(EEPROM_ADDR_MODE);
    }
    activeMode = (savedMode == 1) ? MODE_OBSUS : MODE_BLUETOOTH;
    stubActive = false;
    stubToken[0] = '\0';
    manualMode = (activeMode == MODE_BLUETOOTH);
    obsMode.init();
    if (activeMode == MODE_OBSUS) {
        obsMode.reset();
    }
    Serial.print("ModeManager initialized. Mode: ");
    Serial.println(activeToken());
}

void ModeManager::setActiveMode(ModeType mode) {
    activeMode = mode;
    stubActive = false;
    stubToken[0] = '\0';
    manualMode = (mode == MODE_BLUETOOTH);
    EEPROM.update(EEPROM_ADDR_MODE, mode == MODE_OBSUS ? 1 : 0);
    stopCar();
    resetPWM();
    obsMode.reset();
    Serial.print("Active mode set to: ");
    Serial.println(activeToken());
}

void ModeManager::setStubMode(const char* token) {
    if (!token) return;
    uint8_t n = 0;
    while (token[n] && n < sizeof(stubToken) - 1) {
        char c = token[n];
        if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
        stubToken[n] = c;
        n++;
    }
    stubToken[n] = '\0';
    stubActive = true;
    manualMode = false;
    stopCar();
    resetPWM();
    obsMode.reset();
    Serial.print("Stub mode set to: ");
    Serial.println(stubToken);
}

bool ModeManager::isStubMode() const {
    return stubActive;
}

const char* ModeManager::activeToken() const {
    if (stubActive) return stubToken;
    return (activeMode == MODE_OBSUS) ? "OBS_US" : "4WD4M";
}

void ModeManager::setObsPaused(bool paused) {
    obsMode.setPaused(paused);
}

bool ModeManager::isObsPaused() {
    return obsMode.isPaused();
}

long ModeManager::obsLeftCm() { return obsMode.leftCm(); }
long ModeManager::obsCenterCm() { return obsMode.centerCm(); }
long ModeManager::obsRightCm() { return obsMode.rightCm(); }
const char* ModeManager::obsDirection() { return obsMode.direction(); }

const char* buildCapsMap() {
    // Only 4WD4M and OBS_US are live on this car. Every other planned fleet
    // token is announced as CS (coming soon). Retired tokens (ESP_SER,
    // ESP_CLI) are omitted, so the app marks them GONE and the mode cycle
    // skips them instead of stopping on them.
    return "4WD4M:LIVE;PATH:CS;OBS_US:LIVE;OBS_IR:CS;MAN:CS;AUTO:CS;2WD1M:CS;GSTR_CNTRL:CS";
}

void ModeManager::update() {
    if (stubActive) return; // Coming-soon stub: motors stay stopped.
    switch (activeMode) {
        case MODE_BLUETOOTH:
            // Bluetooth movement handled via checkBluetoothCommands() in main loop
            break;
        case MODE_OBSUS:
            obsMode.update(); // run obstacle avoidance logic
            break;
    }
}
