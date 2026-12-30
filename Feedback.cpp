/*
  Feedback.cpp
  Provides non-blocking buzzer feedback for events (connection, mode switch, startup).
  Parameterized with buzzerPin to avoid global externs.
  Updated to reset buzzerTarget after completing all beeps.
*/

#include "Feedback.h"

static unsigned long buzzerStart = 0;   // Timestamp for current beep phase
static int buzzerCount = 0;             // Completed beeps
static int buzzerTarget = 0;            // Total beeps requested
static int buzzerDuration = 0;          // Duration per beep (ms)
static bool buzzerOn = false;           // Current buzzer state

// Trigger buzzer pattern: count = number of beeps, duration = ms per beep
void buzzerNotify(int count, int duration, int buzzerPin) {
  buzzerTarget = count;
  buzzerDuration = duration;
  buzzerCount = 0;
  buzzerOn = false;
  buzzerStart = millis();
  digitalWrite(buzzerPin, LOW); // Ensure buzzer is off initially

  Serial.print("Buzzer notify: ");
  Serial.print(count);
  Serial.print(" beeps, ");
  Serial.print(duration);
  Serial.println(" ms each.");
}

// Call this frequently from loop() to update buzzer state
void updateBuzzer(int buzzerPin) {
  if (buzzerTarget == 0) return; // No active pattern

  unsigned long now = millis();

  if (!buzzerOn && buzzerCount < buzzerTarget) {
    // Start a new beep
    digitalWrite(buzzerPin, HIGH);
    buzzerOn = true;
    buzzerStart = now;
    Serial.print("Buzzer ON (beep ");
    Serial.print(buzzerCount + 1);
    Serial.println(")");
  }
  else if (buzzerOn && now - buzzerStart >= (unsigned long)buzzerDuration) {
    // End current beep
    digitalWrite(buzzerPin, LOW);
    buzzerOn = false;
    buzzerCount++;
    buzzerStart = now;
    Serial.print("Buzzer OFF (completed ");
    Serial.print(buzzerCount);
    Serial.println(" beeps)");

    // Reset target after finishing all beeps
    if (buzzerCount >= buzzerTarget) {
      buzzerTarget = 0;
      Serial.println("Buzzer pattern complete.");
    }
  }
}