/*
  DeviceId.cpp
  Stable unique identification for this Uno. The ID is generated once from
  boot noise and stored in EEPROM, then announced as ID=<value> in STATE.
  Factory reset keeps it (same behaviour as an ESP32 MAC-based board ID).
*/

#include <Arduino.h>
#include <EEPROM.h>
#include "DeviceId.h"

static char idBuf[11]; // "OBS-XXXXXX" + NUL

void initDeviceId() {
  uint8_t magic = EEPROM.read(8);
  uint8_t a = EEPROM.read(9);
  uint8_t b = EEPROM.read(10);
  uint8_t c = EEPROM.read(11);

  if (magic != 0xA5 || (a == 0 && b == 0 && c == 0)) {
    uint32_t seed = micros();
    seed ^= ((uint32_t)analogRead(A0) << 16);
    seed ^= ((uint32_t)analogRead(A3) << 8);
    seed ^= (uint32_t)analogRead(A5);
    seed ^= ((uint32_t)millis() << 24);
    // Mix so nearby boot times still spread across the bytes.
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    a = (uint8_t)(seed >> 16);
    b = (uint8_t)(seed >> 8);
    c = (uint8_t)seed;
    if ((a | b | c) == 0) c = 1;
    EEPROM.update(8, 0xA5);
    EEPROM.update(9, a);
    EEPROM.update(10, b);
    EEPROM.update(11, c);
  }

  snprintf(idBuf, sizeof(idBuf), "OBS-%02X%02X%02X", a, b, c);
}

const char* deviceId() {
  return idBuf;
}
