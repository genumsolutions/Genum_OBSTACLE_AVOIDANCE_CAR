#ifndef DEVICEID_H
#define DEVICEID_H

// Stable per-board ID stored in EEPROM (OBS-XXXXXX).
void initDeviceId();
const char* deviceId();

#endif
