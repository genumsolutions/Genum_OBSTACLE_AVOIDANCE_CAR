#ifndef MODEMANAGER_H
#define MODEMANAGER_H

enum ModeType { MODE_BLUETOOTH, MODE_OBSUS };

class ModeManager {
public:
    void init();
    void setActiveMode(ModeType mode);
    void update();

    // Getter for current active mode (needed for button cycling logic)
    ModeType getActiveMode() { return activeMode; }

    // Wire token for the active mode: 4WD4M (manual) or OBS_US (autonomous).
    const char* activeToken() const;

private:
    ModeType activeMode;
};

// Full fleet availability map announced on CAPS;...
const char* buildCapsMap();

#endif
