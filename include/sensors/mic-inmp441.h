#ifndef SESAME_MIC_INMP441_H
#define SESAME_MIC_INMP441_H

// ============================================================================
// --- INMP441 DIGITAL I2S MICROPHONE DRIVER + LOUDNESS / BURST DETECTOR ---
// ============================================================================
// Wiring (XIAO ESP32-S3, see config.h section 3d):
//   VDD -> 3V3, GND -> GND, L/R -> GND, SCK -> D0, WS -> D1, SD -> D3
//
// A small background task on CPU core 0 reads the microphone continuously and
// turns the samples into three simple numbers the rest of the robot can use:
//   micLevelDb  : how loud it is right now           (dBFS, -90 quiet ... 0 max)
//   micFloorDb  : the room's background noise level   (slow-moving average)
//   bursts      : timestamps of sudden loud sounds (clap, shouted syllable)
// sound-commands.h turns groups of bursts into robot commands.
// ============================================================================

#include <Arduino.h>
#include "../config.h"

volatile float micLevelDb = -90.0f;
volatile float micFloorDb = -60.0f;
// Burst thresholds, live-adjustable over serial ("mic jump <dB>", "mic gate <dB>")
volatile float micBurstDb = MIC_BURST_DB;
volatile float micBurstMinLevelDb = MIC_BURST_MIN_LEVEL_DB;
volatile bool  micRunning = false;      // driver started
volatile bool  micHasSignal = false;    // we are receiving non-zero samples
volatile unsigned long micLastBurstMs = 0;
volatile int   micBurstCount = 0;       // bursts since last micClearBursts()
volatile unsigned long micLastSampleMs = 0;

inline void micClearBursts() { micBurstCount = 0; }

// Times of the most recent bursts (for the rhythm-echo game). micBurstSeq counts every burst ever.
#define MIC_BURST_RING 16
volatile unsigned long micBurstTimes[MIC_BURST_RING];
volatile uint32_t micBurstSeq = 0;

// Loudness history, one value per 16 ms block (~4 s), newest at micLevelHistHead - 1 (for beat detection)
#define MIC_LEVEL_HIST 256
volatile float micLevelHist[MIC_LEVEL_HIST];
volatile int micLevelHistHead = 0;

// Optional listener that receives every block of raw 24-bit samples (the word recognizer plugs in here)
void (*micSampleHook)(const int32_t* samples24, int count) = nullptr;

#if defined(SESAME_SIMULATION) || !MIC_ENABLED

inline void initMic() { Serial.println(F("[Mic] Disabled (MIC_ENABLED = 0 or simulation).")); }

#else

#include <driver/i2s.h>

static const i2s_port_t MIC_I2S_PORT = I2S_NUM_0;   // I2S_NUM_1 stays free for the speaker
static const int MIC_BLOCK_SAMPLES = 256;           // 256 samples @ 16 kHz = 16 ms per level reading

// Runs forever on core 0. Never touches the servos or the display.
static void micTask(void* arg) {
  static int32_t block[MIC_BLOCK_SAMPLES];
  bool aboveThreshold = false;
  int silentBlocks = 0;

  for (;;) {
    size_t bytesRead = 0;
    esp_err_t err = i2s_read(MIC_I2S_PORT, block, sizeof(block), &bytesRead, pdMS_TO_TICKS(100));
    if (err != ESP_OK || bytesRead == 0) continue;
    int n = bytesRead / sizeof(int32_t);

    // The INMP441 delivers 24-bit audio in the top bits of each 32-bit word.
    double sumSq = 0.0;
    int32_t peak = 0;
    for (int i = 0; i < n; i++) {
      int32_t s = block[i] >> 8;               // -> signed 24-bit
      block[i] = s;
      if (abs(s) > peak) peak = abs(s);
      sumSq += (double)s * (double)s;
    }
    micLastSampleMs = millis();
    if (micSampleHook) micSampleHook(block, n);

    if (peak < 64) {                           // essentially digital silence
      if (++silentBlocks > 60) micHasSignal = false;   // ~1 s of exact zeros = wiring/channel problem
    } else {
      silentBlocks = 0;
      micHasSignal = true;
    }

    float rms = sqrtf((float)(sumSq / n));
    float db = (rms > 1.0f) ? 20.0f * log10f(rms / 8388608.0f) : -90.0f;
    micLevelDb = db;
    micLevelHist[micLevelHistHead] = db;
    micLevelHistHead = (micLevelHistHead + 1) % MIC_LEVEL_HIST;

    // Noise floor: follows quiet quickly, rises very slowly so speech never becomes "the floor"
    float floor = micFloorDb;
    if (db < floor) floor += 0.05f * (db - floor);
    else            floor += 0.003f * (db - floor);
    micFloorDb = floor;

    // Burst = level jumps above floor + micBurstDb (with hysteresis and a minimum gap)
    unsigned long now = millis();
    if (!aboveThreshold && db > floor + micBurstDb && db > micBurstMinLevelDb) {
      aboveThreshold = true;
      if (now - micLastBurstMs >= MIC_BURST_MIN_GAP_MS) {
        micLastBurstMs = now;
        micBurstCount = micBurstCount + 1;
        micBurstTimes[micBurstSeq % MIC_BURST_RING] = now;
        micBurstSeq = micBurstSeq + 1;
      }
    } else if (aboveThreshold && db < floor + micBurstDb - 5.0f) {
      aboveThreshold = false;
    }
  }
}

inline void initMic() {
  i2s_config_t cfg = {};
  cfg.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX);
  cfg.sample_rate = MIC_SAMPLE_RATE;
  cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT;
  cfg.channel_format = MIC_USE_LEFT_CHANNEL ? I2S_CHANNEL_FMT_ONLY_LEFT : I2S_CHANNEL_FMT_ONLY_RIGHT;
  cfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  cfg.intr_alloc_flags = ESP_INTR_FLAG_LEVEL1;
  cfg.dma_buf_count = 6;
  cfg.dma_buf_len = MIC_BLOCK_SAMPLES;
  cfg.use_apll = false;

  i2s_pin_config_t pins = {};
  pins.mck_io_num = I2S_PIN_NO_CHANGE;
  pins.bck_io_num = MIC_PIN_SCK;
  pins.ws_io_num = MIC_PIN_WS;
  pins.data_out_num = I2S_PIN_NO_CHANGE;
  pins.data_in_num = MIC_PIN_SD;

  if (i2s_driver_install(MIC_I2S_PORT, &cfg, 0, NULL) != ESP_OK ||
      i2s_set_pin(MIC_I2S_PORT, &pins) != ESP_OK) {
    Serial.println(F("[Mic] I2S driver failed to start."));
    return;
  }
  i2s_zero_dma_buffer(MIC_I2S_PORT);

  xTaskCreatePinnedToCore(micTask, "mic", 8192, NULL, 1, NULL, 0);
  micRunning = true;
  Serial.printf("[Mic] INMP441 started: SCK=GPIO%d WS=GPIO%d SD=GPIO%d, %d Hz, %s channel\n",
                MIC_PIN_SCK, MIC_PIN_WS, MIC_PIN_SD, MIC_SAMPLE_RATE,
                MIC_USE_LEFT_CHANNEL ? "left" : "right");
}

#endif // SESAME_SIMULATION / MIC_ENABLED

// One-line status for the serial "mic" command
inline void printMicStatus() {
  if (!micRunning) { Serial.println(F("[Mic] Not running.")); return; }
  Serial.printf("[Mic] level %.1f dB | room noise %.1f dB | %s | bursts pending %d\n",
                micLevelDb, micFloorDb,
                micHasSignal ? "signal OK" : "SILENCE -> check SD wire or flip MIC_USE_LEFT_CHANNEL",
                micBurstCount);
}

#endif // SESAME_MIC_INMP441_H
