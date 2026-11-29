#ifndef SESAME_WORD_RECOGNIZER_H
#define SESAME_WORD_RECOGNIZER_H

// ============================================================================
// --- TAUGHT WORDS ON THE ROBOT'S OWN MICROPHONE (robot-side glue) ---
// ============================================================================
// word-recognizer-core.h does the listening and matching. This file:
//   - keeps the list of word slots (name + command), e.g. "hey coconut" -> party
//   - plugs the recognizer into the INMP441 audio stream
//   - saves / loads the taught examples in flash (LittleFS file /voice.bin)
//   - turns a recognised word into a command (through voice-control.h)
//
// Teach a word from the web page (Brain tab) or serial: "teach 0", then say it.
// Do it 3 times per word for best results. Robot must be standing still.
// ============================================================================

#include <Arduino.h>
#include "../config.h"
#include "../sensors/mic-inmp441.h"
#include "voice-control.h"
#include "word-recognizer-core.h"

struct WordSlot { char name[24]; char cmd[20]; };

WordSlot wordSlots[WR_SLOTS] = {
  {"hey coconut", "party"}, {"walk", "forward"}, {"backpack", "pack"}, {"stop", "stop"},
  {"come here", "come"}, {"dance", "dance"}, {"", ""}, {"", ""}
};

bool wordRecognizerReady = false;
bool wordRecognizerEnabled = WORD_RECOGNIZER_ENABLED;
// Last thing the recognizer reported (written by the audio task, read by the main loop / web page)
volatile uint32_t wordEventSeq = 0;
volatile uint8_t  wordEventType = WR_EVT_NONE;
volatile int      wordEventSlot = -1;
volatile float    wordEventDist = 0, wordEventSecond = -1;
volatile bool     wordEventAccepted = false;
volatile unsigned long wordEventMs = 0;
volatile int      wordReqClearSlot = -1;     // main loop asks the audio task to erase a slot
unsigned long wordTeachStartMs = 0;
bool wordStoreDirty = false;

#if defined(SESAME_SIMULATION) || !MIC_ENABLED

inline void initWordRecognizer() {}
inline void updateWordRecognizer() {}
inline void wordTeach(int slot) { (void)slot; }
inline void wordClear(int slot) { (void)slot; }
inline int  wordTemplateCount(int slot) { (void)slot; return 0; }
inline int  wordTeachSlot() { return -1; }
inline float wordAcceptDistance() { return WORD_ACCEPT_DISTANCE; }
inline void setWordAcceptDistance(float d) { (void)d; }
inline bool wordInSpeech() { return false; }
inline void wordSaveSlotsSoon() {}

#else

#include <LittleFS.h>

WordRecognizerCore* wordCore = nullptr;
WrTemplate* wordStore = nullptr;
static const uint32_t WORD_FILE_MAGIC = 0xC0C0A001;

inline int  wordTemplateCount(int slot) { return (wordCore && slot >= 0 && slot < WR_SLOTS) ? wordCore->templateCount(slot) : 0; }
inline int  wordTeachSlot() { return wordCore ? wordCore->teachSlot : -1; }
inline float wordAcceptDistance() { return wordCore ? wordCore->acceptDist : WORD_ACCEPT_DISTANCE; }
inline void setWordAcceptDistance(float d) { if (wordCore) wordCore->acceptDist = constrain(d, 20.0f, 90.0f); }
inline bool wordInSpeech() { return wordCore && wordCore->inSpeech; }
inline void wordSaveSlotsSoon() { wordStoreDirty = true; }

// Runs inside the microphone task (core 0) for every 16 ms block of audio
static void wordMicHook(const int32_t* s24, int n) {
  static float f[256];
  if (!wordCore || n > 256) return;
  if (wordReqClearSlot >= 0) { wordCore->clearSlot(wordReqClearSlot); wordReqClearSlot = -1; wordStoreDirty = true; }
  if (!wordRecognizerEnabled && wordCore->teachSlot < 0) return;

  const float scale = WORD_MIC_GAIN / 8388608.0f;
  for (int i = 0; i < n; i++) f[i] = s24[i] * scale;
  // The servos are loud: only listen when nothing has moved for a moment
  bool quiet = (millis() - lastActivityMs) >= SOUND_SETTLE_AFTER_MOVE_MS;

  WrEvent e = wordCore->feed(f, n, quiet);
  if (e == WR_EVT_NONE) return;
  wordEventType = e;
  wordEventSlot = wordCore->lastResult.slot;
  wordEventDist = wordCore->lastResult.dist;
  wordEventSecond = wordCore->lastResult.secondDist;
  wordEventAccepted = wordCore->lastResult.accepted;
  wordEventMs = millis();
  if (e == WR_EVT_TAUGHT) wordStoreDirty = true;
  wordEventSeq = wordEventSeq + 1;
}

inline void wordSaveStore() {
  File f = LittleFS.open("/voice.bin", "w");
  if (!f) { Serial.println(F("[Words] Could not open /voice.bin for writing.")); return; }
  f.write((const uint8_t*)&WORD_FILE_MAGIC, sizeof(WORD_FILE_MAGIC));
  f.write((const uint8_t*)wordSlots, sizeof(wordSlots));
  f.write((const uint8_t*)wordStore, sizeof(WrTemplate) * WR_SLOTS * WR_TEMPLATES);
  f.close();
  Serial.println(F("[Words] Saved taught words to flash."));
}

inline void wordLoadStore() {
  File f = LittleFS.open("/voice.bin", "r");
  if (!f) return;
  uint32_t magic = 0;
  size_t expected = sizeof(magic) + sizeof(wordSlots) + sizeof(WrTemplate) * WR_SLOTS * WR_TEMPLATES;
  if (f.size() == expected && f.read((uint8_t*)&magic, sizeof(magic)) == sizeof(magic) && magic == WORD_FILE_MAGIC) {
    f.read((uint8_t*)wordSlots, sizeof(wordSlots));
    f.read((uint8_t*)wordStore, sizeof(WrTemplate) * WR_SLOTS * WR_TEMPLATES);
    for (int s = 0; s < WR_SLOTS; s++) { wordSlots[s].name[sizeof(wordSlots[s].name) - 1] = 0; wordSlots[s].cmd[sizeof(wordSlots[s].cmd) - 1] = 0; }
  }
  f.close();
}

inline void initWordRecognizer() {
  if (!micRunning) { Serial.println(F("[Words] Microphone not running -> word recognizer off.")); return; }
  size_t bytes = sizeof(WrTemplate) * WR_SLOTS * WR_TEMPLATES;
  wordStore = (WrTemplate*)(psramFound() ? ps_calloc(1, bytes) : calloc(1, bytes));
  wordCore = new WordRecognizerCore();
  if (!wordStore || !wordCore) { Serial.println(F("[Words] Not enough memory.")); return; }
  wordCore->begin(wordStore);
  wordCore->acceptDist = WORD_ACCEPT_DISTANCE;

  if (LittleFS.begin(true)) wordLoadStore();
  else Serial.println(F("[Words] Flash file system failed to start (taught words will not survive a reboot)."));

  int taught = 0;
  for (int s = 0; s < WR_SLOTS; s++) if (wordCore->templateCount(s) > 0) taught++;
  micSampleHook = wordMicHook;
  wordRecognizerReady = true;
  Serial.printf("[Words] Recognizer ready: %d word(s) taught, %u KB store in %s\n",
                taught, (unsigned)(bytes / 1024), psramFound() ? "PSRAM" : "heap");
}

inline void wordTeach(int slot) {
  if (!wordRecognizerReady || slot < 0 || slot >= WR_SLOTS) return;
  if (currentCommand != "") currentCommand = "";     // must stand still to listen
  wordCore->teachSlot = slot;
  wordTeachStartMs = millis();
  setFaceWithMode("thinking", FACE_ANIM_LOOP);
  Serial.printf("[Words] Teaching slot %d (\"%s\"): say it now...\n", slot, wordSlots[slot].name);
}

inline void wordClear(int slot) {
  if (!wordRecognizerReady || slot < 0 || slot >= WR_SLOTS) return;
  wordReqClearSlot = slot;
}

// Main loop: react to what the audio task heard
inline void updateWordRecognizer() {
  if (!wordRecognizerReady) return;
  static uint32_t seenSeq = 0;

  if (wordCore->teachSlot >= 0 && millis() - wordTeachStartMs > WORD_TEACH_TIMEOUT_MS) {
    Serial.println(F("[Words] Teach timed out (heard nothing)."));
    wordCore->teachSlot = -1;
    setFaceWithMode("confused", FACE_ANIM_ONCE);
  }

  if (wordEventSeq != seenSeq) {
    seenSeq = wordEventSeq;
    uint8_t type = wordEventType;
    int slot = wordEventSlot;
    if (type == WR_EVT_TAUGHT && slot >= 0) {
      Serial.printf("[Words] Learned an example of \"%s\" (%d/%d)\n", wordSlots[slot].name, wordTemplateCount(slot), WR_TEMPLATES);
      setFaceWithMode("happy", FACE_ANIM_ONCE);
      micClearBursts();
    } else if (type == WR_EVT_RESULT && slot >= 0) {
      Serial.printf("[Words] Heard something like \"%s\": distance %.1f (limit %.1f), runner-up %.1f -> %s\n",
                    wordSlots[slot].name, (float)wordEventDist, wordAcceptDistance(), (float)wordEventSecond,
                    wordEventAccepted ? "ACCEPTED" : "rejected");
      micClearBursts();                     // it was speech, not claps
      if (wordEventAccepted && wordSlots[slot].cmd[0]) {
        runVoiceCommand(String(wordSlots[slot].cmd), "robot mic", String(wordSlots[slot].name));
      } else if (currentCommand == "") {
        setFaceWithMode("confused", FACE_ANIM_ONCE);
      }
    }
  }

  if (wordStoreDirty && wordCore->teachSlot < 0 && !wordCore->inSpeech) {
    wordStoreDirty = false;
    wordSaveStore();
  }
}

#endif // SESAME_SIMULATION / MIC_ENABLED

#endif // SESAME_WORD_RECOGNIZER_H
