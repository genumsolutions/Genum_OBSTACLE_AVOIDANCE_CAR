#ifndef SENSOR_H
#define SENSOR_H

#include <Arduino.h>

#define SENSOR_COUNT 3
#define SENSOR_LEFT 0
#define SENSOR_CENTER 1
#define SENSOR_RIGHT 2

// Reset the filter history. Call once from setup().
void sensorInit();

// Call every loop(). Reads ONE sensor per interval (50 ms), round-robin, so
// the three HC-SR04 sensors never fire together (less crosstalk) and the
// blocking pulseIn is spread over time. Each sensor keeps the median of its
// last three readings.
void sensorUpdate();

// Nearest of the last three readings in cm (200 = clear / no echo).
long sensorCm(int index);

// Latest raw reading in cm (200 = clear / no echo). Used where a fast
// reaction matters, for example leaving a turn when the path is clear.
long sensorLatestCm(int index);

// Force a fresh reliable read of one sensor now and return its filtered
// distance. Used before committing to a turn direction.
long sensorProbeCm(int index);

// Single HC-SR04 read helper (same timing as the reference sketch).
long readDistanceCm(int trigPin, int echoPin);

#endif
