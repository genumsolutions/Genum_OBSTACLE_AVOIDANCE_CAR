#ifndef BLUETOOTH_H
#define BLUETOOTH_H

// Main parser loop
void checkBluetoothCommands();

// Movement commands (F, B, L, R, S)
void handleMovement(const char* cmdStr);

// Fleet telemetry lines
void sendStateLine();
void sendCapsLine();

// Sends pending/periodic STATE when the link is quiet (never blocks the drive
// command stream in 4WD4M). Call every loop().
void serviceStateBroadcast();

#endif
