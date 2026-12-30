#ifndef BLUETOOTH_H
#define BLUETOOTH_H

// Main parser loop
void checkBluetoothCommands();

// Movement commands (F, B, L, R, S)
void handleMovement(const char* cmdStr);

// Fleet telemetry lines
void sendStateLine();
void sendCapsLine();

#endif
