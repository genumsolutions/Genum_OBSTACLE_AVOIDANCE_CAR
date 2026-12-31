/*
  Feedback.cpp
  Non-blocking buzzer feedback for events (connection, mode switch, startup).

  Round 4 (owner request 2027-01-01): lower the buzzer volume.
  The buzzer output is driven with a quiet soft-PWM: ~1 kHz pulses at ~10%
  duty instead of a solid HIGH. That lowers the average drive voltage and
  makes the beeps much quieter without changing the wiring. If the owner
  wants even lower volume, add a series resistor (about 220 ohm) on the
  buzzer or replace it with a passive buzzer.

  Serial prints were removed from the buzzer path: they blocked the loop at
  9600 baud during every beep.
*/

#include "Feedback.h"
#include <Arduino.h>

static unsigned long buzzerStart = 0;   // Timestamp for current beep phase
static int buzzerCount = 0;             // Completed beeps
static int buzzerTarget = 0;            // Total beeps requested
static int buzzerDuration = 0;          // Duration per beep (ms)
static bool buzzerOn = false;           // Current buzzer state

static const unsigned long BUZZER_PERIOD_US = 1000UL; // ~1 kHz soft PWM
static const unsigned long BUZZER_ON_US = 100UL;      // ~10% duty = quieter

// Trigger buzzer pattern: count = number of beeps, duration = ms per beep
void buzzerNotify(int count, int duration, int buzzerPin) {
  buzzerTarget = count;
  buzzerDuration = duration;
  buzzerCount = 0;
  buzzerOn = false;
  buzzerStart = millis();
  digitalWrite(buzzerPin, LOW); // Ensure buzzer is off initially
}

// Call this frequently from loop() to update buzzer state
void updateBuzzer(int buzzerPin) {
  if (buzzerTarget == 0) return; // No active pattern

  unsigned long now = millis();

  if (!buzzerOn && buzzerCount < buzzerTarget) {
    // Start a new beep.
    buzzerOn = true;
    buzzerStart = now;
  }

  if (!buzzerOn) return;

  if (now - buzzerStart >= (unsigned long)buzzerDuration) {
    // End current beep.
    digitalWrite(buzzerPin, LOW);
    buzzerOn = false;
    buzzerCount++;
    if (buzzerCount >= buzzerTarget) {
      buzzerTarget = 0;
    }
    return;
  }

  // Soft PWM while the beep is active.
  unsigned long phase = micros() % BUZZER_PERIOD_US;
  digitalWrite(buzzerPin, phase < BUZZER_ON_US ? HIGH : LOW);
}
