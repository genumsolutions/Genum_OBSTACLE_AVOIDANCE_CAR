#include "ModeManager.h"
#include "Bluetooth.h"
#include "ObsUSMode.h"
#include "MotorControl.h"
#include "Config.h"
#include <Arduino.h>

// Static instance of obstacle avoidance mode
static ObsUSMode obsMode;

void ModeManager::init() {
    activeMode = MODE_BLUETOOTH; // default mode at startup (4WD4M manual)
    obsMode.init();
    Serial.println("ModeManager initialized. Default: 4WD4M (Bluetooth manual).");
}

void ModeManager::setActiveMode(ModeType mode) {
    activeMode = mode;
    stopCar();   // ensure motors are stopped when switching modes
    resetPWM();  // reset PWM outputs for clean transition
    Serial.print("Active mode set to: ");
    Serial.println(activeToken());
}

const char* ModeManager::activeToken() const {
    return (activeMode == MODE_OBSUS) ? "OBS_US" : "4WD4M";
}

const char* buildCapsMap() {
    // PATH, OBS_IR, MAN, AUTO and 2WD1M stay CS for fleet compatibility.
    // GSTR_CNTRL is the planned next mode for this car.
    return "4WD4M:LIVE;PATH:CS;OBS_US:LIVE;OBS_IR:CS;MAN:CS;AUTO:CS;2WD1M:CS;GSTR_CNTRL:CS";
}

void ModeManager::update() {
    switch (activeMode) {
        case MODE_BLUETOOTH:
            // Bluetooth movement handled via checkBluetoothCommands() in main loop
            break;
        case MODE_OBSUS:
            obsMode.update(); // run obstacle avoidance logic
            break;
    }
}
