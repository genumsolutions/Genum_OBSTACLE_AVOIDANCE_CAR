// Feedback.h
#ifndef FEEDBACK_H
#define FEEDBACK_H

#include <Arduino.h>

// Trigger buzzer pattern: count = number of beeps, duration = ms per beep
void buzzerNotify(int count, int duration, int buzzerPin);

// Call this frequently from loop() to update buzzer state
void updateBuzzer(int buzzerPin);

#endif