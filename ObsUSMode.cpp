/*
  ObsUSMode.cpp
  Obstacle avoidance mode using three filtered ultrasonic sensors.

  Round 4 (owner bench test 2027-01-01):
    - sensors are read one at a time and median-filtered (Sensor.cpp);
    - the car no longer turns for a blind fixed time and then stops;
    - it turns until the blocked path clears (or a timeout), then re-checks;
    - if all three front sensors are blocked it backs up first;
    - decisions use a clear margin (hysteresis) so the car does not jitter
      between "forward" and "turn" at the threshold edge.
*/

#include "ObsUSMode.h"
#include "Sensor.h"
#include "MotorControl.h"
#include "Config.h"
#include <Arduino.h>

static bool paused = false;
static uint8_t state = 0;        // 0 = evaluate/forward, 1 = turning, 2 = backing, 3 = settle
static uint8_t turnDir = 0;      // 1 = left, 2 = right
static uint8_t turnTrigger = SENSOR_CENTER;
static unsigned long stateStart = 0;

static long lastLeft = 200;
static long lastCenter = 200;
static long lastRight = 200;
static const char* lastDirection = "Stop";

static const unsigned long TURN_MIN_MS = 220;
static const unsigned long TURN_MAX_MS = 950;
static const unsigned long BACK_MS = 380;
static const unsigned long SETTLE_MS = 120;
static const long CLEAR_HYST_CM = 8;

static void startTurn(uint8_t dir, uint8_t trigger) {
  turnDir = dir;
  turnTrigger = trigger;
  state = 1;
  stateStart = millis();
  if (dir == 1) {
    lastDirection = "Left";
    strongLeft();
  } else {
    lastDirection = "Right";
    strongRight();
  }
}

void ObsUSMode::init() {
  stopCar();
  resetPWM();
  paused = false;
  state = 0;
  turnDir = 0;
  stateStart = 0;
  lastDirection = "Stop";
  Serial.println("ObsUSMode initialized.");
}

void ObsUSMode::reset() {
  paused = false;
  state = 0;
  turnDir = 0;
  stateStart = 0;
  lastDirection = "Stop";
  stopCar();
  resetPWM();
}

void ObsUSMode::setPaused(bool p) {
  paused = p;
  if (paused) {
    state = 0;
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

  // Sensor values are updated by sensorUpdate() in the main loop.
  lastLeft = sensorCm(SENSOR_LEFT);
  lastCenter = sensorCm(SENSOR_CENTER);
  lastRight = sensorCm(SENSOR_RIGHT);

  long clearCm = DIST_NEAR + CLEAR_HYST_CM;
  bool lNear = lastLeft < DIST_NEAR;
  bool cNear = lastCenter < DIST_NEAR;
  bool rNear = lastRight < DIST_NEAR;

  if (state == 0) {
    // Evaluate and drive.
    if (!cNear && !lNear && !rNear) {
      lastDirection = "Forward";
      forward();
      return;
    }

    if (cNear) {
      // Probe both sides fresh before choosing a turn. A side sensor can
      // miss one reading; never turn into a side that is actually blocked.
      lastLeft = sensorProbeCm(SENSOR_LEFT);
      lastRight = sensorProbeCm(SENSOR_RIGHT);
      bool lClear = lastLeft >= clearCm;
      bool rClear = lastRight >= clearCm;
      if (lClear && !rClear) {
        startTurn(1, SENSOR_CENTER);
      } else if (rClear && !lClear) {
        startTurn(2, SENSOR_CENTER);
      } else if (lClear && rClear) {
        startTurn(lastLeft >= lastRight ? 1 : 2, SENSOR_CENTER);
      } else {
        // All three blocked: back up first, then turn toward the more open side.
        lastDirection = "Backward";
        backward();
        state = 2;
        stateStart = millis();
        turnDir = (lastLeft >= lastRight) ? 1 : 2;
      }
      return;
    }

    // Center clear, a side sees something close: pivot away from it.
    if (lNear && !rNear) {
      startTurn(2, SENSOR_LEFT);
    } else if (rNear && !lNear) {
      startTurn(1, SENSOR_RIGHT);
    } else {
      // Both sides blocked while center is clear: stop, do not squeeze through.
      lastDirection = "Stop";
      stopCar();
    }
    return;
  }

  if (state == 1) {
    // Turning: keep pivoting until the path is clear or the timeout ends.
    if (millis() - stateStart >= TURN_MIN_MS) {
      // Use the latest raw reading for a fast exit from the turn.
      bool triggerClear =
          turnTrigger == SENSOR_CENTER
              ? (sensorLatestCm(SENSOR_CENTER) >= clearCm)
              : (sensorLatestCm(turnTrigger) >= clearCm);
      bool centerClear = sensorLatestCm(SENSOR_CENTER) >= clearCm;
      if ((triggerClear && centerClear) ||
          (millis() - stateStart >= TURN_MAX_MS)) {
        stopCar();
        state = 3;
        stateStart = millis();
        lastDirection = "Stop";
      }
    }
    return;
  }

  if (state == 2) {
    // Backing up: keep the reverse direction for a short fixed time.
    if (millis() - stateStart >= BACK_MS) {
      stopCar();
      state = 3;
      stateStart = millis();
      lastDirection = "Stop";
      // Turn toward the more open side after the back-up.
      // startTurn sets state 1, so set it after the brief settle.
      turnTrigger = SENSOR_CENTER;
      // Stash the direction; state 4 will start the turn.
      state = 4;
    }
    return;
  }

  if (state == 4) {
    // Settle after back-up, then pivot toward the open side.
    if (millis() - stateStart >= SETTLE_MS) {
      startTurn(turnDir == 1 ? 1 : 2, SENSOR_CENTER);
    }
    return;
  }

  // state == 3: short settle so the next decision uses fresh readings.
  if (millis() - stateStart >= SETTLE_MS) {
    state = 0;
  }
}
