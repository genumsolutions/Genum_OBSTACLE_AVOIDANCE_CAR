#ifndef MOTORCONTROL_H
#define MOTORCONTROL_H

#include <Arduino.h>

extern int SPEED;

// Motor control API
void setMotors(int in1, int in2, int in3, int in4, int spdA, int spdB);
void forward();
void backward();
void slightLeft();
void slightRight();
void strongLeft();
void strongRight();
void stopCar();

// Non-blocking ramp updater
void updateMotorRamps();
// Move ENA/ENB PWM from ~490 Hz to ~31 kHz (audio-quiet motors)
void setQuietPwm();
void setRampEnabled(bool enabled);
bool isRampEnabled();

// Immediate helpers
void applyImmediateSpeed(char lastMove);
void applyDirectionFor(char lastMove);
void resetPWM();

// NEW: force immediate speed update (used in obstacle mode)
void forceSpeedUpdate();

#endif
