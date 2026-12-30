/*
  Sensor.cpp
  Ultrasonic distance reading helper (HC-SR04).
  Same pulse timing and 10 ms timeout as reference V2.0.1_MOD.
  Serial prints were removed from this hot path so a 9600-baud debug UART
  cannot stall the obstacle-avoidance loop.
*/

#include <Arduino.h>
#include "Sensor.h"
#include "Config.h"

long readDistanceCm(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  unsigned long duration = pulseIn(echoPin, HIGH, ECHO_TIMEOUT);

  // No echo: treat as clear (same safe fallback as the reference).
  if (duration == 0) {
    return 200;
  }

  // Speed of sound conversion used by the reference sketch.
  return (long)(duration / 58UL);
}
