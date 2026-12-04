#pragma once

// ============================================================================
// --- SESAME ROBOT MOVEMENT ENGINE (MODULAR UMBRELLA HEADER) ---
// ============================================================================
// Movements are cleanly separated into 3 modular headers inside include/movements/:
//   1. movements/movement-common.h : Servo enum (R1..L4) + 50Hz Cosine Smooth Lowering
//   2. movements/static-poses.h    : In-place expressive poses (Rest, Stand, Wave, Dance, Jump...)
//   2b. movements/emotions.h       : Emotion moves (happy, sad, angry, scared, love, curious, sleepy...)
//   3. movements/dynamic-gaits.h   : Floor-traveling gaits & 50Hz Sinusoidal CPG Locomotion
// ============================================================================

#include "movements/movement-common.h"
#include "movements/static-poses.h"
#include "movements/emotions.h"
#include "movements/dynamic-gaits.h"
