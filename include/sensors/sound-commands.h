#ifndef SESAME_SOUND_COMMANDS_H
#define SESAME_SOUND_COMMANDS_H

// ============================================================================
// --- SOUND COMMANDS: COUNT LOUD BURSTS -> RUN A ROBOT COMMAND ---
// ============================================================================
// The robot cannot recognise words (that needs a bigger speech library or a
// computer). Instead it counts loud bursts while it is standing still:
//
//     "BACK - PACK"          -> 2 bursts -> SOUND_CMD_2_BURSTS (pack)
//     "WALK - WALK - WALK"   -> 3 bursts -> SOUND_CMD_3_BURSTS (forward)
//     "HEY - CO - CO - NUT"  -> 4 bursts -> SOUND_CMD_4_BURSTS (party)
//
// Claps work too. Leave a short pause between syllables / claps, then be quiet
// for SOUND_GROUP_GAP_MS and the command runs. The table is in config.h (8).
//
// The mic is ignored while the servos move and for a short time afterwards,
// because the servos themselves are loud.
// ============================================================================

#include <Arduino.h>
#include "../config.h"
#include "mic-inmp441.h"
#include "../voice/voice-control.h"

bool soundCommandsEnabled = SOUND_COMMANDS_ENABLED;
String soundLastCommand = "";        // last command triggered by sound
int soundLastBurstCount = 0;         // how many bursts were counted for it
unsigned long soundLastTriggerMs = 0;
inline const char* soundCommandForBursts(int n) {
  switch (n) {
    case 1: return SOUND_CMD_1_BURST;
    case 2: return SOUND_CMD_2_BURSTS;
    case 3: return SOUND_CMD_3_BURSTS;
    case 4: return SOUND_CMD_4_BURSTS;
    case 5: return SOUND_CMD_5_BURSTS;
    default: return "";
  }
}

inline void updateSoundCommands() {
  unsigned long now = millis();

  if (!soundCommandsEnabled || !micRunning) { micClearBursts(); return; }

  // Servos moving (or just stopped) -> their noise would count as bursts
  if (currentCommand != "" || (now - lastActivityMs) < SOUND_SETTLE_AFTER_MOVE_MS) {
    micClearBursts();
    return;
  }

  int n = micBurstCount;
  if (n == 0) return;
  if (now - micLastBurstMs < SOUND_GROUP_GAP_MS) return;   // still inside the group, wait for silence

  micClearBursts();
  const char* cmd = soundCommandForBursts(n);
  soundLastBurstCount = n;
  soundLastTriggerMs = now;

  if (n == 1 || cmd[0] == '\0') {
    // Single sound: just react with the face, no movement
    soundLastCommand = (n == 1) ? "(surprised)" : "(no command for " + String(n) + " bursts)";
    Serial.printf("[Sound] %d burst(s) -> %s\n", n, soundLastCommand.c_str());
    if (n == 1) setFaceWithMode("surprised", FACE_ANIM_ONCE);
    return;
  }

  soundLastCommand = cmd;
  Serial.printf("[Sound] %d bursts -> command '%s'\n", n, cmd);
  runVoiceCommand(String(cmd), "sound", String(n) + " bursts");
}

#endif // SESAME_SOUND_COMMANDS_H
