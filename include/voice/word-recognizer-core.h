#ifndef SESAME_WORD_RECOGNIZER_CORE_H
#define SESAME_WORD_RECOGNIZER_CORE_H

// ============================================================================
// --- TEACH-BY-EXAMPLE WORD RECOGNIZER (MFCC + DYNAMIC TIME WARPING) ---
// ============================================================================
// Pure C++ (no Arduino calls) so the same code can be tested on a computer.
//
// How it works, in plain words:
//   1. LISTEN  : audio is cut into 25 ms slices, one every 10 ms.
//   2. DESCRIBE: each slice becomes 12 numbers (MFCCs) that describe the SHAPE
//                of the sound (which vowel / consonant), not how loud it is.
//   3. SEGMENT : when the sound rises clearly above the room noise an
//                "utterance" starts; ~0.3 s of quiet ends it.
//   4. TEACH   : in teach mode the utterance is stored as an example
//                ("template") for one word slot. Up to 3 examples per word.
//   5. MATCH   : otherwise the utterance is compared with every stored example
//                using Dynamic Time Warping (DTW), which stretches/squeezes time
//                so "waaalk" and "walk" still line up. Smallest distance wins,
//                if it is small enough and clearly better than the runner-up.
//
// It is speaker-dependent: it knows the voice that taught it.
// ============================================================================

#include <math.h>
#include <stdint.h>
#include <string.h>

#define WR_SAMPLE_RATE   16000
#define WR_FRAME_LEN     400     // 25 ms analysis window
#define WR_HOP           160     // 10 ms step
#define WR_FFT           512
#define WR_MEL           24      // mel filter bands
#define WR_CEP           12      // MFCC coefficients c1..c12 (c0 = loudness is dropped)
#define WR_MAX_RAW       170     // max utterance length in 10 ms frames (1.7 s)
#define WR_MAX_FRAMES    85      // after averaging pairs of frames (20 ms each)
#define WR_MIN_RAW       18      // utterances shorter than 180 ms (claps, clicks) are ignored
#define WR_SLOTS         8       // how many different words can be taught
#define WR_TEMPLATES     3       // examples kept per word
#define WR_PREROLL       8       // frames kept from just before the sound started

struct WrTemplate {
  uint8_t frames;                          // 0 = empty
  float feat[WR_MAX_FRAMES][WR_CEP];
};

struct WrResult {
  int   slot;          // best matching word slot (-1 = nothing taught)
  float dist;          // its distance (smaller = more similar)
  float secondDist;    // best distance among the OTHER words (-1 = none)
  bool  accepted;      // passed the thresholds
  int   frames;        // utterance length (20 ms frames)
};

enum WrEvent : uint8_t { WR_EVT_NONE = 0, WR_EVT_RESULT = 1, WR_EVT_TAUGHT = 2, WR_EVT_TOO_SHORT = 3, WR_EVT_TOO_LONG = 4 };

class WordRecognizerCore {
public:
  // ---- tunables (can be changed at runtime) ----
  float startDb = 10.0f;        // sound must be this far above room noise to start an utterance
  float endDb = 6.0f;           // ...and drop below this to count as quiet again
  int   endSilenceFrames = 28;  // 280 ms of quiet ends the utterance
  float acceptDist = 46.0f;     // max DTW distance to accept a match (tuned with test voices)
  float acceptRatio = 1.12f;    // runner-up word must be at least this much worse

  // ---- state readable from outside ----
  float floorDb = -70.0f;       // tracked room noise (dB)
  float levelDb = -90.0f;       // level of the latest frame
  bool  inSpeech = false;
  int   teachSlot = -1;         // >= 0: next utterance is stored as an example for this slot
  WrResult lastResult = {-1, 0, -1, false, 0};
  WrTemplate* store = nullptr;  // WR_SLOTS * WR_TEMPLATES templates, provided by the caller
  uint8_t nextIdx[WR_SLOTS];    // round-robin write position per slot

  void begin(WrTemplate* storage) {
    store = storage;
    memset(nextIdx, 0, sizeof(nextIdx));
    for (int i = 0; i < WR_FRAME_LEN; i++)
      window[i] = 0.54f - 0.46f * cosf(2.0f * (float)M_PI * i / (WR_FRAME_LEN - 1));
    for (int i = 0; i < WR_FFT / 2; i++) {
      twCos[i] = cosf(2.0f * (float)M_PI * i / WR_FFT);
      twSin[i] = -sinf(2.0f * (float)M_PI * i / WR_FFT);
    }
    // Mel filter edges between 200 Hz and 6500 Hz
    const float melLo = hzToMel(200.0f), melHi = hzToMel(6500.0f);
    for (int m = 0; m < WR_MEL + 2; m++) {
      float hz = melToHz(melLo + (melHi - melLo) * m / (WR_MEL + 1));
      melBin[m] = hz * WR_FFT / WR_SAMPLE_RATE;
    }
    for (int k = 0; k < WR_CEP; k++) {
      lifter[k] = 1.0f + 11.0f * sinf((float)M_PI * (k + 1) / 22.0f);
      for (int m = 0; m < WR_MEL; m++)
        dct[k][m] = cosf((float)M_PI * (k + 1) * (m + 0.5f) / WR_MEL);
    }
    reset();
  }

  void reset() {
    fill = 0; prevSample = 0.0f; inSpeech = false; aboveCount = 0; rawCount = 0;
    silenceCount = 0; lastVoiced = 0; overflow = false; preCount = 0; preHead = 0;
  }

  int templateCount(int slot) const {
    int c = 0;
    for (int t = 0; t < WR_TEMPLATES; t++) if (store[slot * WR_TEMPLATES + t].frames > 0) c++;
    return c;
  }
  void clearSlot(int slot) {
    for (int t = 0; t < WR_TEMPLATES; t++) store[slot * WR_TEMPLATES + t].frames = 0;
    nextIdx[slot] = 0;
  }
  bool anyTaught() const {
    for (int s = 0; s < WR_SLOTS; s++) if (templateCount(s) > 0) return true;
    return false;
  }

  // Feed audio (floats in -1..1). gateOpen = false while the robot's own motors are noisy.
  // Returns an event when an utterance was just finished.
  WrEvent feed(const float* samples, int n, bool gateOpen) {
    WrEvent evt = WR_EVT_NONE;
    if (!gateOpen) {
      if (inSpeech || fill > 0) reset();
      return evt;
    }
    for (int i = 0; i < n; i++) {
      float x = samples[i];
      rawBuf[fill] = x;                        // un-filtered copy: used to measure loudness
      buf[fill++] = x - 0.97f * prevSample;   // pre-emphasis: boosts the consonant detail
      prevSample = x;
      if (fill == WR_FRAME_LEN) {
        WrEvent e = processFrame();
        if (e != WR_EVT_NONE) evt = e;
        memmove(buf, buf + WR_HOP, sizeof(float) * (WR_FRAME_LEN - WR_HOP));
        memmove(rawBuf, rawBuf + WR_HOP, sizeof(float) * (WR_FRAME_LEN - WR_HOP));
        fill = WR_FRAME_LEN - WR_HOP;
      }
    }
    return evt;
  }

  // Compare an utterance (already normalised) with every stored example
  WrResult match(const float utt[][WR_CEP], int n) {
    WrResult r = {-1, 1e9f, -1.0f, false, n};
    float bestPerSlot[WR_SLOTS];
    for (int s = 0; s < WR_SLOTS; s++) {
      bestPerSlot[s] = -1.0f;
      for (int t = 0; t < WR_TEMPLATES; t++) {
        const WrTemplate& tp = store[s * WR_TEMPLATES + t];
        if (tp.frames == 0) continue;
        float d = dtw(utt, n, tp.feat, tp.frames);
        if (d < 0) continue;
        if (bestPerSlot[s] < 0 || d < bestPerSlot[s]) bestPerSlot[s] = d;
      }
    }
    for (int s = 0; s < WR_SLOTS; s++) {
      if (bestPerSlot[s] < 0) continue;
      if (bestPerSlot[s] < r.dist) { r.dist = bestPerSlot[s]; r.slot = s; }
    }
    if (r.slot < 0) { r.dist = 0; return r; }
    for (int s = 0; s < WR_SLOTS; s++) {
      if (s == r.slot || bestPerSlot[s] < 0) continue;
      if (r.secondDist < 0 || bestPerSlot[s] < r.secondDist) r.secondDist = bestPerSlot[s];
    }
    r.accepted = (r.dist <= acceptDist) && (r.secondDist < 0 || r.secondDist >= r.dist * acceptRatio);
    return r;
  }

private:
  float window[WR_FRAME_LEN];
  float twCos[WR_FFT / 2], twSin[WR_FFT / 2];
  float melBin[WR_MEL + 2];
  float dct[WR_CEP][WR_MEL];
  float lifter[WR_CEP];
  float buf[WR_FRAME_LEN];
  float rawBuf[WR_FRAME_LEN];
  float re[WR_FFT], im[WR_FFT];
  int fill = 0;
  float prevSample = 0.0f;

  float raw[WR_MAX_RAW][WR_CEP];           // utterance being recorded (10 ms frames)
  float pre[WR_PREROLL][WR_CEP];           // ring of the most recent frames while idle
  float utt[WR_MAX_FRAMES][WR_CEP];        // finished utterance (20 ms frames)
  int rawCount = 0, preCount = 0, preHead = 0;
  int aboveCount = 0, silenceCount = 0, lastVoiced = 0;
  bool overflow = false;
  float dtwPrev[WR_MAX_FRAMES + 1], dtwCur[WR_MAX_FRAMES + 1];

  static float hzToMel(float hz) { return 2595.0f * log10f(1.0f + hz / 700.0f); }
  static float melToHz(float mel) { return 700.0f * (powf(10.0f, mel / 2595.0f) - 1.0f); }

  void fft() {
    // bit reversal
    for (int i = 1, j = 0; i < WR_FFT; i++) {
      int bit = WR_FFT >> 1;
      for (; j & bit; bit >>= 1) j ^= bit;
      j ^= bit;
      if (i < j) { float t = re[i]; re[i] = re[j]; re[j] = t; t = im[i]; im[i] = im[j]; im[j] = t; }
    }
    for (int len = 2; len <= WR_FFT; len <<= 1) {
      int step = WR_FFT / len;
      for (int i = 0; i < WR_FFT; i += len) {
        for (int k = 0; k < len / 2; k++) {
          float c = twCos[k * step], s = twSin[k * step];
          int a = i + k, b = i + k + len / 2;
          float tr = re[b] * c - im[b] * s, ti = re[b] * s + im[b] * c;
          re[b] = re[a] - tr; im[b] = im[a] - ti;
          re[a] += tr; im[a] += ti;
        }
      }
    }
  }

  // Turn the current 25 ms window into 12 MFCCs. Returns the frame energy in dB.
  float analyse(float cep[WR_CEP]) {
    float energy = 1e-10f;
    for (int i = 0; i < WR_FRAME_LEN; i++) {
      energy += rawBuf[i] * rawBuf[i];       // loudness from the un-filtered sound (hiss is not boosted)
      re[i] = buf[i] * window[i];
      im[i] = 0.0f;
    }
    for (int i = WR_FRAME_LEN; i < WR_FFT; i++) { re[i] = 0.0f; im[i] = 0.0f; }
    fft();
    float melE[WR_MEL];
    for (int m = 0; m < WR_MEL; m++) {
      float lo = melBin[m], mid = melBin[m + 1], hi = melBin[m + 2];
      float sum = 0.0f;
      for (int b = (int)ceilf(lo); b <= (int)floorf(hi) && b < WR_FFT / 2; b++) {
        float w = (b <= mid) ? (b - lo) / (mid - lo) : (hi - b) / (hi - mid);
        if (w > 0.0f) sum += w * (re[b] * re[b] + im[b] * im[b]);
      }
      melE[m] = logf(sum + 1e-9f);
    }
    for (int k = 0; k < WR_CEP; k++) {
      float c = 0.0f;
      for (int m = 0; m < WR_MEL; m++) c += dct[k][m] * melE[m];
      cep[k] = c * lifter[k];
    }
    return 10.0f * log10f(energy / WR_FRAME_LEN);
  }

  WrEvent processFrame() {
    float cep[WR_CEP];
    float e = analyse(cep);
    levelDb = e;

    if (!inSpeech) {
      // room-noise tracker: drops fast, rises slowly
      if (e < floorDb) floorDb += 0.10f * (e - floorDb);
      else             floorDb += 0.004f * (e - floorDb);

      memcpy(pre[preHead], cep, sizeof(cep));
      preHead = (preHead + 1) % WR_PREROLL;
      if (preCount < WR_PREROLL) preCount++;

      aboveCount = (e > floorDb + startDb) ? aboveCount + 1 : 0;
      if (aboveCount >= 3) {
        inSpeech = true;
        rawCount = 0; overflow = false; silenceCount = 0;
        // start the utterance with the frames from just before the trigger
        for (int i = 0; i < preCount; i++) {
          int idx = (preHead - preCount + i + WR_PREROLL) % WR_PREROLL;
          memcpy(raw[rawCount++], pre[idx], sizeof(cep));
        }
        lastVoiced = rawCount;
        aboveCount = 0; preCount = 0;
      }
      return WR_EVT_NONE;
    }

    // inside an utterance
    if (rawCount < WR_MAX_RAW) memcpy(raw[rawCount++], cep, sizeof(cep));
    else overflow = true;

    if (e < floorDb + endDb) silenceCount++;
    else { silenceCount = 0; lastVoiced = rawCount; }

    if (silenceCount < endSilenceFrames && !overflow) return WR_EVT_NONE;

    // utterance finished
    inSpeech = false;
    int n = lastVoiced + 3;
    if (n > rawCount) n = rawCount;
    if (overflow) {
      // continuous noise / music / long sentence: not a command word. Treat the current
      // level as the new room noise so we stop triggering on it.
      floorDb = e;
      return WR_EVT_TOO_LONG;
    }
    if (n < WR_MIN_RAW) return WR_EVT_TOO_SHORT;
    return finish(n);
  }

  WrEvent finish(int n) {
    // 1. remove the average of each coefficient (cancels microphone / room colouring)
    float mean[WR_CEP] = {0};
    for (int i = 0; i < n; i++) for (int k = 0; k < WR_CEP; k++) mean[k] += raw[i][k];
    for (int k = 0; k < WR_CEP; k++) mean[k] /= n;
    // 2. average pairs of frames -> 20 ms frames (4x less matching work)
    int m = n / 2;
    if (m > WR_MAX_FRAMES) m = WR_MAX_FRAMES;
    for (int i = 0; i < m; i++)
      for (int k = 0; k < WR_CEP; k++)
        utt[i][k] = 0.5f * (raw[2 * i][k] + raw[2 * i + 1][k]) - mean[k];

    if (teachSlot >= 0 && teachSlot < WR_SLOTS && store) {
      int idx = nextIdx[teachSlot] % WR_TEMPLATES;
      // fill empty places first, then overwrite the oldest
      for (int t = 0; t < WR_TEMPLATES; t++) if (store[teachSlot * WR_TEMPLATES + t].frames == 0) { idx = t; break; }
      WrTemplate& tp = store[teachSlot * WR_TEMPLATES + idx];
      memcpy(tp.feat, utt, sizeof(float) * m * WR_CEP);
      tp.frames = (uint8_t)m;
      nextIdx[teachSlot] = (uint8_t)((idx + 1) % WR_TEMPLATES);
      lastResult = {teachSlot, 0.0f, -1.0f, true, m};
      teachSlot = -1;
      return WR_EVT_TAUGHT;
    }
    lastResult = store ? match(utt, m) : WrResult{-1, 0, -1, false, m};
    return WR_EVT_RESULT;
  }

  // Dynamic Time Warping distance between two sequences, normalised by their lengths.
  // Returns -1 if the lengths are too different to be the same word.
  float dtw(const float a[][WR_CEP], int n, const float b[][WR_CEP], int m) {
    if (n < 2 || m < 2) return -1.0f;
    if (n > 2 * m || m > 2 * n) return -1.0f;
    int band = (n > m ? n - m : m - n) + (n > m ? n : m) / 4 + 2;
    const float INF = 1e30f;
    for (int j = 0; j <= m; j++) dtwPrev[j] = INF;
    dtwPrev[0] = 0.0f;
    for (int i = 1; i <= n; i++) {
      for (int j = 0; j <= m; j++) dtwCur[j] = INF;
      int center = (int)((long)i * m / n);
      int jLo = center - band; if (jLo < 1) jLo = 1;
      int jHi = center + band; if (jHi > m) jHi = m;
      for (int j = jLo; j <= jHi; j++) {
        float d = 0.0f;
        const float* x = a[i - 1];
        const float* y = b[j - 1];
        for (int k = 0; k < WR_CEP; k++) { float t = x[k] - y[k]; d += t * t; }
        d = sqrtf(d);
        float best = dtwPrev[j - 1];
        if (dtwPrev[j] < best) best = dtwPrev[j];
        if (dtwCur[j - 1] < best) best = dtwCur[j - 1];
        dtwCur[j] = d + best;
      }
      memcpy(dtwPrev, dtwCur, sizeof(float) * (m + 1));
    }
    if (dtwPrev[m] >= INF) return -1.0f;
    return dtwPrev[m] / (n + m);
  }
};

#endif // SESAME_WORD_RECOGNIZER_CORE_H
