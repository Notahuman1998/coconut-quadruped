#ifndef COCONUT_REMOTE_VOICE_H
#define COCONUT_REMOTE_VOICE_H

// ============================================================================
// --- VOICE COMMANDS ON THE CONTROLLER (Atech microphone, ports 13+14) ---
// ============================================================================
// Uses the same teach-by-example recognizer as the robot
// (include/voice/word-recognizer-core.h): you say each word a few times, it
// remembers how it sounds, and later compares what it hears with the examples.
// It only knows the words YOU taught it, in YOUR voice - no internet needed.
//
// The word list is below. To change a word, edit its name / command here.
// Taught examples are saved in the controller's flash (/cvoice.bin).
// ============================================================================

#include <Arduino.h>
#include <LittleFS.h>
#include "config.h"
#include "microphone.h"
#include "voice/word-recognizer-core.h"

struct VoiceWord { const char* name; const char* cmd; };

// What you say            -> command sent to the robot ("come" = come-here homing)
static const VoiceWord VOICE_WORDS[WR_SLOTS] = {
  {"hey coconut", "party"}, {"walk", "forward"}, {"stop", "stop"}, {"come here", "come"},
  {"dance", "dance"},       {"backpack", "pack"}, {"sleep", "rest"}, {"wave", "wave"},
};

enum VoiceEvent : uint8_t { VOICE_NONE = 0, VOICE_HEARD = 1, VOICE_UNSURE = 2, VOICE_TAUGHT = 3, VOICE_TEACH_TIMEOUT = 4 };

static WordRecognizerCore* vCore = nullptr;
static WrTemplate* vStore = nullptr;
static volatile bool vGate = false;             // recognizer listens only while this is true
static volatile int vReqClear = -1;
static volatile uint32_t vEvtSeq = 0;
static volatile uint8_t vEvtType = WR_EVT_NONE;
static volatile int vEvtSlot = -1;
static volatile float vEvtDist = 0;
static volatile bool vEvtAccepted = false;
static volatile float vLevelDb = -90.0f;        // mic loudness, always updated (also used by the LED eyes)
static volatile bool vPitchOn = false;          // SHOUT mode: also measure the note (pitch) of the voice
static volatile float vPitchHz = 0.0f;          // 0 = no clear note right now
static volatile uint32_t vPitchSeq = 0;         // goes up with every measurement
static bool vDirty = false;
static unsigned long vTeachStartMs = 0;
static const uint32_t VOICE_FILE_MAGIC = 0xC0C0A002;

// Which note is being sung? Looks for the delay at which the sound repeats itself
// (autocorrelation), between 90 Hz (low hum) and 520 Hz (high voice).
static void voicePitch(const int16_t* s, int n, float rms) {
  static float x[Microphone::BUFFER_SAMPLES], r[180];
  const int LMIN = Microphone::SAMPLE_RATE / 520, LMAX = Microphone::SAMPLE_RATE / 90;   // 30 .. 177 samples
  float hz = 0.0f;
  if (rms > 200.0f && n > LMAX + 200) {
    float mean = 0; for (int i = 0; i < n; i++) mean += s[i];
    mean /= n;
    const int m = n - LMAX;
    float e0 = 0; for (int i = 0; i < n; i++) { x[i] = s[i] - mean; if (i < m) e0 += x[i] * x[i]; }
    if (e0 > 1.0f) {
      float best = 0;
      for (int lag = LMIN; lag <= LMAX; lag++) {
        float a = 0; for (int i = 0; i < m; i++) a += x[i] * x[i + lag];
        r[lag] = a / e0; if (r[lag] > best) best = r[lag];
      }
      if (best > 0.55f) {                                   // clearly repeating = a sung or hummed note
        for (int lag = LMIN + 1; lag < LMAX; lag++)         // the FIRST strong peak, so a low echo of the note is not picked
          if (r[lag] >= 0.88f * best && r[lag] >= r[lag - 1] && r[lag] >= r[lag + 1]) { hz = (float)Microphone::SAMPLE_RATE / lag; break; }
      }
    }
  }
  vPitchHz = hz; vPitchSeq = vPitchSeq + 1;
}

// Runs on the microphone task (core 0) for every chunk of audio
static void voiceAudioTap(const int16_t* s, int n, void*) {
  static float f[Microphone::BUFFER_SAMPLES];
  if (n <= 0 || n > Microphone::BUFFER_SAMPLES) return;
  double sum = 0;
  const float scale = ATECH_VOICE_MIC_GAIN / 32768.0f;
  for (int i = 0; i < n; i++) { f[i] = s[i] * scale; sum += (double)s[i] * s[i]; }
  float rms = sqrtf((float)(sum / n));
  vLevelDb = (rms > 1.0f) ? 20.0f * log10f(rms / 32768.0f) : -90.0f;
  if (vPitchOn) voicePitch(s, n, rms);

  if (!vCore) return;
  if (vReqClear >= 0) { vCore->clearSlot(vReqClear); vReqClear = -1; }
  WrEvent e = vCore->feed(f, n, vGate);
  if (e != WR_EVT_RESULT && e != WR_EVT_TAUGHT) return;
  vEvtType = e;
  vEvtSlot = vCore->lastResult.slot;
  vEvtDist = vCore->lastResult.dist;
  vEvtAccepted = vCore->lastResult.accepted;
  vEvtSeq = vEvtSeq + 1;
}

inline bool voiceReady() { return vCore != nullptr; }
inline float voiceLevelDb() { return vLevelDb; }
inline void voicePitchEnable(bool on) { vPitchOn = on; if (!on) vPitchHz = 0.0f; }
inline float voicePitchHz() { return vPitchHz; }
inline uint32_t voicePitchSeq() { return vPitchSeq; }
inline bool voiceInSpeech() { return vCore && vCore->inSpeech; }
inline int voiceExamples(int slot) { return vCore ? vCore->templateCount(slot) : 0; }
inline int voiceTeachSlot() { return vCore ? vCore->teachSlot : -1; }
inline void voiceListen(bool on) { vGate = on; }
inline float voiceLastDistance() { return vEvtDist; }

inline void voiceSave() {
  File f = LittleFS.open("/cvoice.bin", "w");
  if (!f) { Serial.println("[Voice] could not save taught words"); return; }
  f.write((const uint8_t*)&VOICE_FILE_MAGIC, sizeof(VOICE_FILE_MAGIC));
  f.write((const uint8_t*)vStore, sizeof(WrTemplate) * WR_SLOTS * WR_TEMPLATES);
  f.close();
  Serial.println("[Voice] taught words saved");
}

inline void voiceBegin(Microphone& mic) {
  size_t bytes = sizeof(WrTemplate) * WR_SLOTS * WR_TEMPLATES;
  vStore = (WrTemplate*)calloc(1, bytes);
  WordRecognizerCore* core = new WordRecognizerCore();
  if (!vStore || !core) { Serial.println("[Voice] not enough memory - voice commands off"); return; }
  core->begin(vStore);
  core->acceptDist = ATECH_VOICE_ACCEPT_DISTANCE;

  if (LittleFS.begin(true)) {
    File f = LittleFS.open("/cvoice.bin", "r");
    uint32_t magic = 0;
    if (f && f.size() == sizeof(magic) + bytes && f.read((uint8_t*)&magic, sizeof(magic)) == sizeof(magic) && magic == VOICE_FILE_MAGIC)
      f.read((uint8_t*)vStore, bytes);
    if (f) f.close();
  } else {
    Serial.println("[Voice] flash storage failed (taught words will not survive a restart)");
  }
  vCore = core;
  mic.onAudio(voiceAudioTap, nullptr);
  int taught = 0;
  for (int s = 0; s < WR_SLOTS; s++) if (voiceExamples(s) > 0) taught++;
  Serial.printf("[Voice] ready: %d of %d words taught\n", taught, WR_SLOTS);
}

inline void voiceTeach(int slot) {
  if (!vCore || slot < 0 || slot >= WR_SLOTS) return;
  vCore->teachSlot = slot;
  vTeachStartMs = millis();
  Serial.printf("[Voice] teaching \"%s\": say it now\n", VOICE_WORDS[slot].name);
}

inline void voiceCancelTeach() { if (vCore) vCore->teachSlot = -1; }

inline void voiceForget(int slot) {
  if (!vCore || slot < 0 || slot >= WR_SLOTS) return;
  vReqClear = slot;
  vDirty = true;
  Serial.printf("[Voice] forgot \"%s\"\n", VOICE_WORDS[slot].name);
}

// Call every loop. Returns what just happened; slot = which word.
inline VoiceEvent voicePoll(int& slot) {
  if (!vCore) return VOICE_NONE;
  static uint32_t seen = 0;
  VoiceEvent out = VOICE_NONE;

  if (vCore->teachSlot >= 0 && millis() - vTeachStartMs > 10000UL) {
    slot = vCore->teachSlot;
    vCore->teachSlot = -1;
    return VOICE_TEACH_TIMEOUT;
  }
  if (vEvtSeq != seen) {
    seen = vEvtSeq;
    slot = vEvtSlot;
    if (vEvtType == WR_EVT_TAUGHT && slot >= 0) {
      vDirty = true;
      out = VOICE_TAUGHT;
      Serial.printf("[Voice] learned \"%s\" (%d/%d examples)\n", VOICE_WORDS[slot].name, voiceExamples(slot), WR_TEMPLATES);
    } else if (vEvtType == WR_EVT_RESULT && slot >= 0) {
      out = vEvtAccepted ? VOICE_HEARD : VOICE_UNSURE;
      Serial.printf("[Voice] sounded like \"%s\": distance %.1f (limit %.1f) -> %s\n", VOICE_WORDS[slot].name,
                    (float)vEvtDist, vCore->acceptDist, vEvtAccepted ? "ACCEPTED" : "not sure");
    }
  }
  if (vDirty && vCore->teachSlot < 0 && !vCore->inSpeech && vReqClear < 0) { vDirty = false; voiceSave(); }
  return out;
}

#endif // COCONUT_REMOTE_VOICE_H
