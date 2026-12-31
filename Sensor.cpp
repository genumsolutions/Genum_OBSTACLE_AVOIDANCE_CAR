/*
  Sensor.cpp
  Three HC-SR04 sensors on the Obstacle Avoidance Car.

  The reference sketch fired all three sensors back-to-back and used the
  first echo. Side-by-side HC-SR04 sensors hear each other's burst, so one
  false echo could make the car turn the wrong way. Now:
    - only ONE sensor is triggered at a time;
    - sensors rotate every 50 ms (150 ms for a full L/C/R update);
    - each read retries once when the first ping gets no echo, so a weak
      or narrow target is not missed;
    - each sensor reports the NEAREST of its last three readings (a thin
      object that only echoes once is still seen instead of being dropped
      by a median filter);
    - readings are clamped to 2..200 cm (200 = clear / no echo).

  Blocking time: one pulseIn per loop at most, timeout 10 ms (same as the
  reference V2.0.1_MOD).
*/

#include <Arduino.h>
#include "Sensor.h"
#include "Config.h"

#define SENSOR_INTERVAL_MS 50UL
#define CLEAR_CM 200L

static long history[SENSOR_COUNT][3];
static uint8_t histCount[SENSOR_COUNT];
static long filtered[SENSOR_COUNT];
static long latest[SENSOR_COUNT];
static uint8_t nextSensor = 0;
static unsigned long nextReadAt = 0;

static int trigPinFor(uint8_t index) {
  switch (index) {
    case SENSOR_LEFT:   return L_TRIG;
    case SENSOR_CENTER: return C_TRIG;
    default:            return R_TRIG;
  }
}

static int echoPinFor(uint8_t index) {
  switch (index) {
    case SENSOR_LEFT:   return L_ECHO;
    case SENSOR_CENTER: return C_ECHO;
    default:            return R_ECHO;
  }
}

static long nearestOf(uint8_t index) {
  uint8_t c = histCount[index];
  if (c == 0) return CLEAR_CM;
  long best = history[index][0];
  for (uint8_t i = 1; i < c; i++) {
    if (history[index][i] < best) best = history[index][i];
  }
  return best;
}

static void pushReading(uint8_t index, long cm) {
  history[index][2] = history[index][1];
  history[index][1] = history[index][0];
  history[index][0] = cm;
  if (histCount[index] < 3) histCount[index]++;
  latest[index] = cm;
  filtered[index] = nearestOf(index);
}

void sensorInit() {
  for (uint8_t i = 0; i < SENSOR_COUNT; i++) {
    history[i][0] = CLEAR_CM;
    history[i][1] = CLEAR_CM;
    history[i][2] = CLEAR_CM;
    histCount[i] = 0;
    filtered[i] = CLEAR_CM;
    latest[i] = CLEAR_CM;
  }
  nextSensor = 0;
  nextReadAt = 0;
}

long readDistanceCm(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  unsigned long duration = pulseIn(echoPin, HIGH, ECHO_TIMEOUT);

  // No echo: treat as clear (same safe fallback as the reference).
  if (duration == 0) {
    return CLEAR_CM;
  }

  // Speed of sound conversion used by the reference sketch.
  long cm = (long)(duration / 58UL);
  if (cm < 2) cm = 2;       // reject 0/1 cm crosstalk spikes
  if (cm > CLEAR_CM) cm = CLEAR_CM;
  return cm;
}

// One reliable read: retry a clear/no-echo result once after a short gap.
// This catches weak echoes from thin or angled objects and intermittent
// misses on a side sensor.
static long readReliableCm(int trigPin, int echoPin) {
  long first = readDistanceCm(trigPin, echoPin);
  if (first < CLEAR_CM) return first;
  delay(4);
  return readDistanceCm(trigPin, echoPin);
}

void sensorUpdate() {
  unsigned long now = millis();
  if (now < nextReadAt) return;

  unsigned long started = now;
  long cm = readReliableCm(trigPinFor(nextSensor), echoPinFor(nextSensor));
  pushReading(nextSensor, cm);

  nextSensor = (uint8_t)((nextSensor + 1) % SENSOR_COUNT);
  nextReadAt = started + SENSOR_INTERVAL_MS;
}

long sensorProbeCm(int index) {
  if (index < 0 || index >= SENSOR_COUNT) return CLEAR_CM;
  long cm = readReliableCm(trigPinFor(index), echoPinFor(index));
  pushReading(index, cm);
  return filtered[index];
}

long sensorCm(int index) {
  if (index < 0 || index >= SENSOR_COUNT) return CLEAR_CM;
  return filtered[index];
}

long sensorLatestCm(int index) {
  if (index < 0 || index >= SENSOR_COUNT) return CLEAR_CM;
  return latest[index];
}
