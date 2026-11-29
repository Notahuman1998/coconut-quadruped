#ifndef SESAME_TIMED_COMMAND_H
#define SESAME_TIMED_COMMAND_H

// ============================================================================
// --- START A COMMAND, OPTIONALLY WITH AN AUTO-STOP TIME ---
// ============================================================================
// Voice, sound and "alive" behaviours cannot hold a button down, so commands
// that would walk forever ("forward", "left"...) get a time limit here.
// checkTimedCommand() runs inside pressingCheck(), so the stop happens within
// one 20 ms gait frame.
// ============================================================================

#include <Arduino.h>
#include "config.h"

String timedCommand = "";
unsigned long timedCommandDeadlineMs = 0;

inline void startCommand(const String& cmd, unsigned long autoStopMs = 0) {
  recordInput();
  exitIdle();
  currentCommand = cmd;
  if (autoStopMs > 0) {
    timedCommand = cmd;
    timedCommandDeadlineMs = millis() + autoStopMs;
  } else {
    timedCommand = "";
  }
}

inline void checkTimedCommand() {
  if (timedCommand.length() == 0) return;
  if (currentCommand != timedCommand) { timedCommand = ""; return; }
  if ((long)(millis() - timedCommandDeadlineMs) >= 0) {
    Serial.printf("[Timed] Auto-stopping '%s'\n", timedCommand.c_str());
    currentCommand = "";
    timedCommand = "";
  }
}

// While a gait is running the normal serial menu is not read. This small reader still lets
// you type "stop" (or "s") to halt it.
inline void pollSerialStop() {
  static char line[12];
  static uint8_t len = 0;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      line[len] = '\0';
      if (len > 0) {
        if (strcmp(line, "stop") == 0 || strcmp(line, "s") == 0) {
          Serial.println(F("[Serial] STOP"));
          currentCommand = "";
        } else {
          Serial.println(F("[Serial] Busy moving: only 'stop' works right now."));
        }
      }
      len = 0;
    } else if (len < sizeof(line) - 1) {
      line[len++] = c;
    }
  }
}

#endif // SESAME_TIMED_COMMAND_H
