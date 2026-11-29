#ifndef SESAME_VOICE_CONTROL_H
#define SESAME_VOICE_CONTROL_H

// ============================================================================
// --- VOICE CONTROL HUB: ONE PLACE WHERE "SOMEONE SAID X" BECOMES AN ACTION ---
// ============================================================================
// Sources that end up here:
//   "phone"     text from the phone page (keyboard dictation or typing)  -> handleSpokenText()
//   "robot mic" a taught word recognised on the robot                    -> runVoiceCommand()
//   "sound"     clap / burst counting                                     -> runVoiceCommand()
//   "serial"    the "say ..." serial command                              -> handleSpokenText()
// ============================================================================

#include <Arduino.h>
#include "../config.h"
#include "../timed-command.h"
#include "phrases.h"

bool aliveModeEnabled = false;        // "alive" pet mode (behaviors/alive-mode.h)

String voiceLastHeard = "";           // what was heard (text or word name)
String voiceLastCommand = "";         // what the robot did about it ("" = nothing)
String voiceLastSource = "";
unsigned long voiceLastMs = 0;

// How long a voice-started command may run. 0 = no limit (it ends by itself or needs "stop").
inline unsigned long voiceCommandDurationMs(const String& cmd) {
  if (cmd == "forward" || cmd == "backward" || cmd == "left" || cmd == "right") return VOICE_MOVE_DURATION_MS;
  if (cmd == "come" || cmd == "beat" || cmd == "echo" || cmd == "puppet" || cmd.startsWith("imu_")) return 0;
  return VOICE_MAX_COMMAND_MS;
}

// Run one command name. Returns false for an empty command.
inline bool runVoiceCommand(const String& cmd, const char* source, const String& heard) {
  voiceLastHeard = heard;
  voiceLastSource = source;
  voiceLastMs = millis();
  voiceLastCommand = cmd;
  if (cmd.length() == 0) return false;

  Serial.printf("[Voice] %s heard \"%s\" -> %s\n", source, heard.c_str(), cmd.c_str());
  if (cmd == "stop") { currentCommand = ""; recordInput(); return true; }
  if (cmd == "alive_on")  { aliveModeEnabled = true;  setFaceWithMode("happy", FACE_ANIM_ONCE); recordInput(); return true; }
  if (cmd == "alive_off") { aliveModeEnabled = false; recordInput(); return true; }
  startCommand(cmd, voiceCommandDurationMs(cmd));
  return true;
}

// Find the command for a free-form sentence. Returns "" if nothing matches.
inline String matchPhrase(const String& textIn) {
  // lower-case, keep letters/digits, everything else becomes a space, pad with spaces
  String t = " ";
  for (unsigned int i = 0; i < textIn.length() && i < 200; i++) {
    char c = textIn[i];
    if (c >= 'A' && c <= 'Z') c = c - 'A' + 'a';
    bool keep = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
    if (keep) t += c;
    else if (t[t.length() - 1] != ' ') t += ' ';
  }
  if (t[t.length() - 1] != ' ') t += ' ';

  int bestLen = 0;
  const char* bestCmd = "";
  for (int i = 0; i < VOICE_PHRASE_COUNT; i++) {
    String needle = String(" ") + VOICE_PHRASES[i].phrase + " ";
    if (t.indexOf(needle) >= 0) {
      int len = strlen(VOICE_PHRASES[i].phrase);
      if (len > bestLen) { bestLen = len; bestCmd = VOICE_PHRASES[i].command; }
    }
  }
  return String(bestCmd);
}

// Text from the phone / serial. Returns the command that was run ("" = not understood).
inline String handleSpokenText(const String& text, const char* source) {
  String cmd = matchPhrase(text);
  runVoiceCommand(cmd, source, text);
  if (cmd.length() == 0) {
    Serial.printf("[Voice] %s said \"%s\" -> not understood\n", source, text.c_str());
    setFaceWithMode("confused", FACE_ANIM_ONCE);
  }
  return cmd;
}

#endif // SESAME_VOICE_CONTROL_H
