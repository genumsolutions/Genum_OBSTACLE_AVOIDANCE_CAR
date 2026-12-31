/*
  MotorControl.cpp
  Non-blocking motor ramping implementation with immediate apply/reset helpers.
*/

#include <Arduino.h>
#include "MotorControl.h"
#include "Config.h"

// Ramping configuration: gentle start/stop (0->109 in ~180 ms, 0->250 in ~420 ms).
const int RAMP_STEP = 6;
const unsigned long RAMP_INTERVAL = 10;

static int currentPWM_A = 0, currentPWM_B = 0;
static int targetPWM_A = 0, targetPWM_B = 0;
static unsigned long lastRampMillis = 0;
static bool rampEnabled = true;

static void rampStep(int &current, int target) {
  if (current < target) current = min(current + RAMP_STEP, target);
  else if (current > target) current = max(current - RAMP_STEP, target);
}

void setRampEnabled(bool enabled) {
  rampEnabled = enabled;
  if (!enabled) {
    // Apply the latest target at once so Ramp OFF feels immediate.
    currentPWM_A = targetPWM_A;
    currentPWM_B = targetPWM_B;
    analogWrite(ENA, currentPWM_A);
    analogWrite(ENB, currentPWM_B);
  }
}

bool isRampEnabled() {
  return rampEnabled;
}

void updateMotorRamps() {
  unsigned long now = millis();
  if (now - lastRampMillis < RAMP_INTERVAL) return;
  lastRampMillis = now;

  if (rampEnabled) {
    rampStep(currentPWM_A, targetPWM_A);
    rampStep(currentPWM_B, targetPWM_B);
  } else {
    currentPWM_A = targetPWM_A;
    currentPWM_B = targetPWM_B;
  }

  analogWrite(ENA, currentPWM_A);
  analogWrite(ENB, currentPWM_B);
}

void setMotors(int in1, int in2, int in3, int in4, int spdA, int spdB) {
  digitalWrite(IN1, in1);
  digitalWrite(IN2, in2);
  digitalWrite(IN3, in3);
  digitalWrite(IN4, in4);

  targetPWM_A = constrain(spdA, 0, 255);
  targetPWM_B = constrain(spdB, 0, 255);
  if (!rampEnabled) {
    currentPWM_A = targetPWM_A;
    currentPWM_B = targetPWM_B;
    analogWrite(ENA, currentPWM_A);
    analogWrite(ENB, currentPWM_B);
  }
}

void forward()    { setMotors(LOW, HIGH, HIGH, LOW, SPEED, SPEED); }
void backward()   { setMotors(HIGH, LOW, LOW, HIGH, SPEED, SPEED); }
void slightLeft() { setMotors(LOW, HIGH, HIGH, LOW, SPEED, SPEED/2); }
void slightRight(){ setMotors(LOW, HIGH, HIGH, LOW, SPEED/2, SPEED); }
void strongLeft() { setMotors(LOW, HIGH, LOW, HIGH, SPEED, SPEED); }
void strongRight(){ setMotors(HIGH, LOW, HIGH, LOW, SPEED, SPEED); }

void stopCar() {
  // Immediate hard stop
  targetPWM_A = 0;
  targetPWM_B = 0;
  currentPWM_A = currentPWM_B = 0;
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
}

// Map a lastMove char to motor direction functions
void applyDirectionFor(char lastMove) {
  switch (lastMove) {
    case 'F': forward(); break;
    case 'B': backward(); break;
    case 'L': strongLeft(); break;
    case 'R': strongRight(); break;
    case 'S': stopCar(); break;
    default: stopCar(); break;
  }
}

// Apply speed immediately, respecting lastMove state. With Ramp ON only the
// TARGET changes and updateMotorRamps() moves the PWM smoothly (no hard jump
// while driving). With Ramp OFF the new speed is applied at once.
void applyImmediateSpeed(char lastMove) {
  if (lastMove == 'S') {
    stopCar();
    return;
  }
  applyDirectionFor(lastMove);
  if (!rampEnabled) {
    currentPWM_A = targetPWM_A;
    currentPWM_B = targetPWM_B;
    analogWrite(ENA, currentPWM_A);
    analogWrite(ENB, currentPWM_B);
  }
  lastRampMillis = millis();
}

// Quiet PWM: move Timer1 (ENA pin 10) and Timer2 (ENB pin 11) from the default
// ~490 Hz audio-range whine to ~31 kHz (prescaler /1, phase-correct 8-bit).
// Called once from setup(). If the L298N ever runs hot, use prescaler /8
// (0x02 -> ~3.9 kHz) instead of /1.
void setQuietPwm() {
  TCCR1B = (TCCR1B & 0xF8) | 0x01;
  TCCR2B = (TCCR2B & 0xF8) | 0x01;
}

// NEW helper: force immediate speed update for obstacle mode
void forceSpeedUpdate() {
  int spd = constrain(SPEED, 0, 255);
  targetPWM_A = spd;
  targetPWM_B = spd;
  currentPWM_A = spd;
  currentPWM_B = spd;
  analogWrite(ENA, spd);
  analogWrite(ENB, spd);
}

// Reset PWM and direction pins immediately
void resetPWM() {
  targetPWM_A = targetPWM_B = 0;
  currentPWM_A = currentPWM_B = 0;
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
}