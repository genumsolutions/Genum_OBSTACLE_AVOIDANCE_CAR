/*
  ObsUSMode.cpp
  Obstacle avoidance mode using ultrasonic sensors.
  Updated: stronger and longer pivots, detection distance increased by 7 cm.
*/

#include "ObsUSMode.h"
#include "Sensor.h"
#include "MotorControl.h"
#include "Config.h"
#include <Arduino.h>

// Internal state for non-blocking turn timing
static bool turning = false;
static unsigned long turnStart = 0;
static unsigned long turnDuration = 0;

// Debug print limiter
static unsigned long lastPrint = 0;
const unsigned long PRINT_INTERVAL = 400; // ms

void ObsUSMode::init() {
  stopCar();
  resetPWM();
  turning = false;
  Serial.println("ObsUSMode initialized.");
}

void ObsUSMode::update() {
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

  // Rate-limited debug print
  if (millis() - lastPrint > PRINT_INTERVAL) {
    lastPrint = millis();
    Serial.print("Distances L/C/R: ");
    Serial.print(leftDist); Serial.print(" / ");
    Serial.print(centerDist); Serial.print(" / ");
    Serial.println(rightDist);
  }

  // Decision logic (threshold increased by 7 cm via Config.h)
  if (centerDist < DIST_NEAR) {
    stopCar();
    if (leftDist > rightDist) {
      strongLeft();
      turning = true;
      turnStart = millis();
      turnDuration = 500; // longer pivot
    } else {
      strongRight();
      turning = true;
      turnStart = millis();
      turnDuration = 500;
    }
  }
  else if (leftDist < DIST_NEAR) {
    strongRight();
    turning = true;
    turnStart = millis();
    turnDuration = 300;
  }
  else if (rightDist < DIST_NEAR) {
    strongLeft();
    turning = true;
    turnStart = millis();
    turnDuration = 300;
  }
  else {
    forward();
  }
}