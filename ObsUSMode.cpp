/*
  ObsUSMode.cpp
  Obstacle avoidance mode using three ultrasonic sensors (left, center, right).
  Telemetry getters expose the latest distances and direction to Bluetooth.
*/

#include "ObsUSMode.h"
#include "Sensor.h"
#include "MotorControl.h"
#include "Config.h"
#include <Arduino.h>

// Internal state for non-blocking turn timing and telemetry
static bool turning = false;
static bool paused = false;
static unsigned long turnStart = 0;
static unsigned long turnDuration = 0;
static long lastLeft = 200;
static long lastCenter = 200;
static long lastRight = 200;
static const char* lastDirection = "Stop";

// Debug print limiter
static unsigned long lastPrint = 0;
const unsigned long PRINT_INTERVAL = 400; // ms

void ObsUSMode::init() {
  stopCar();
  resetPWM();
  turning = false;
  paused = false;
  lastDirection = "Stop";
  Serial.println("ObsUSMode initialized.");
}

void ObsUSMode::reset() {
  turning = false;
  paused = false;
  turnStart = 0;
  turnDuration = 0;
  lastDirection = "Stop";
  stopCar();
  resetPWM();
}

void ObsUSMode::setPaused(bool p) {
  paused = p;
  if (paused) {
    turning = false;
    lastDirection = "Stop";
    stopCar();
    resetPWM();
  }
}

bool ObsUSMode::isPaused() const {
  return paused;
}

long ObsUSMode::leftCm() const { return lastLeft; }
long ObsUSMode::centerCm() const { return lastCenter; }
long ObsUSMode::rightCm() const { return lastRight; }
const char* ObsUSMode::direction() const { return lastDirection; }

void ObsUSMode::update() {
  if (paused) {
    lastDirection = "Stop";
    stopCar();
    return;
  }

  // Handle ongoing turn
  if (turning) {
    if (millis() - turnStart >= turnDuration) {
      stopCar();
      turning = false;
    }
    return; // Skip sensor checks while turning
  }

  // Read distances
  long leftDist   = readDistanceCm(L_TRIG, L_ECHO);
  long centerDist = readDistanceCm(C_TRIG, C_ECHO);
  long rightDist  = readDistanceCm(R_TRIG, R_ECHO);
  lastLeft = leftDist;
  lastCenter = centerDist;
  lastRight = rightDist;

  // Rate-limited debug print
  if (millis() - lastPrint > PRINT_INTERVAL) {
    lastPrint = millis();
    Serial.print("Distances L/C/R: ");
    Serial.print(leftDist); Serial.print(" / ");
    Serial.print(centerDist); Serial.print(" / ");
    Serial.println(rightDist);
  }

  if (centerDist < DIST_NEAR) {
    stopCar();
    if (leftDist > rightDist) {
      lastDirection = "Left";
      strongLeft();
    } else {
      lastDirection = "Right";
      strongRight();
    }
    turning = true;
    turnStart = millis();
    turnDuration = 500;
  }
  else if (leftDist < DIST_NEAR) {
    lastDirection = "Right";
    strongRight();
    turning = true;
    turnStart = millis();
    turnDuration = 300;
  }
  else if (rightDist < DIST_NEAR) {
    lastDirection = "Left";
    strongLeft();
    turning = true;
    turnStart = millis();
    turnDuration = 300;
  }
  else {
    lastDirection = "Forward";
    forward();
  }
}
