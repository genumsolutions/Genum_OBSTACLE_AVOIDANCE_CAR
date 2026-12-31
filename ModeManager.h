#ifndef MODEMANAGER_H
#define MODEMANAGER_H

enum ModeType { MODE_BLUETOOTH, MODE_OBSUS };

class ModeManager {
public:
    void init();
    void setActiveMode(ModeType mode);
    // Coming-soon mode token: car stops and reports MODE=<token>;CAP=STUB.
    // Not saved to EEPROM, so a reboot returns to the last live mode.
    void setStubMode(const char* token);
    bool isStubMode() const;
    void update();

    // Getter for current active mode (needed for button cycling logic)
    ModeType getActiveMode() { return activeMode; }

    // Wire token for the active mode: 4WD4M (manual) or OBS_US (autonomous).
    const char* activeToken() const;

    // OBS_US telemetry and pause control.
    void setObsPaused(bool paused);
    bool isObsPaused();
    long obsLeftCm();
    long obsCenterCm();
    long obsRightCm();
    const char* obsDirection();

private:
    ModeType activeMode;
    bool stubActive = false;
    char stubToken[13] = "";
};

// Full fleet availability map announced on CAPS; only 4WD4M and OBS_US are
// live on this car, all other modes are coming soon (CS).
const char* buildCapsMap();

#endif
