#ifndef SESAME_VOICE_PHRASES_H
#define SESAME_VOICE_PHRASES_H

// ============================================================================
// --- SPOKEN / TYPED PHRASE  ->  ROBOT COMMAND ---
// ============================================================================
// Used for text that arrives from the phone (keyboard dictation or typing),
// the serial "say ..." command, or any other client of /api/say.
// A phrase matches when it appears as whole words in the text; when several
// match, the LONGEST phrase wins ("backpack" beats "back").
// Add your own lines freely. Special commands: "stop", "alive_on", "alive_off".
// ============================================================================

struct VoicePhrase { const char* phrase; const char* command; };

static const VoicePhrase VOICE_PHRASES[] = {
  // --- name / fun ---
  {"hey coconut", "party"}, {"hi coconut", "party"}, {"coconut", "party"}, {"party", "party"},
  // --- moving ---
  {"walk", "forward"}, {"forward", "forward"}, {"go", "forward"}, {"go forward", "forward"}, {"come on", "forward"},
  {"back", "backward"}, {"backward", "backward"}, {"backwards", "backward"}, {"reverse", "backward"}, {"go back", "backward"},
  {"left", "left"}, {"turn left", "left"}, {"right", "right"}, {"turn right", "right"},
  {"spin", "spin_left"}, {"spin around", "spin_left"}, {"turn around", "spin_left"}, {"vortex", "vortex"},
  {"trot", "cpg_trot"}, {"run", "lion"}, {"sprint", "lion"}, {"crawl", "army_crawl"}, {"army crawl", "army_crawl"},
  {"tiptoe", "tiptoe"}, {"sneak", "tiptoe"}, {"limp", "limp"}, {"zombie", "zombie"}, {"moonwalk", "moonwalk"},
  {"ripple", "ripple"}, {"drunk", "drunk"},
  // --- stopping / resting ---
  {"stop", "stop"}, {"halt", "stop"}, {"freeze", "stop"}, {"stay", "stop"}, {"enough", "stop"}, {"no", "stop"},
  {"stand", "stand"}, {"stand up", "stand"}, {"get up", "stand"}, {"wake up", "stand"},
  {"sit", "rest"}, {"sit down", "rest"}, {"rest", "rest"}, {"lie down", "rest"}, {"sleep", "rest"}, {"down", "rest"},
  {"backpack", "pack"}, {"back pack", "pack"}, {"pack", "pack"}, {"fold", "pack"}, {"legs up", "pack"},
  // --- tricks ---
  {"come", "come"}, {"come here", "come"}, {"come to me", "come"}, {"find me", "come"},
  {"dance", "dance"}, {"salsa", "salsa"}, {"sprinkler", "sprinkler"}, {"wave", "wave"}, {"hello", "wave"}, {"say hi", "wave"},
  {"wave left", "wave_left"}, {"left paw", "wave_left"}, {"wave right", "wave_right"}, {"right paw", "wave_right"}, {"paw", "wave_right"},
  {"bow", "bow"}, {"jump", "jump"}, {"push up", "pushup"}, {"pushup", "pushup"}, {"push ups", "pushup"},
  {"shake", "shake"}, {"wiggle", "wiggle"}, {"twist", "twist"}, {"bounce", "bounce"}, {"cute", "cute"},
  {"play dead", "dead"}, {"dead", "dead"}, {"bang", "dead"}, {"swim", "swim"}, {"point", "point"},
  {"balance", "imu_balance"}, {"shrug", "shrug"},
  // --- emotions (movements/emotions.h) ---
  {"be happy", "happy"}, {"happy", "happy"}, {"good boy", "happy"}, {"be sad", "sad"}, {"sad", "sad"},
  {"be angry", "angry"}, {"angry", "angry"}, {"be scared", "scared"}, {"scared", "scared"},
  {"i love you", "love"}, {"love", "love"}, {"be curious", "curious"}, {"curious", "curious"},
  {"sleepy", "sleepy"}, {"surprise", "surprised"}, {"surprised", "surprised"}, {"shy", "shy"},
  // --- crazy modes ---
  {"beat", "beat"}, {"music", "beat"}, {"dance to the music", "beat"}, {"feel the beat", "beat"},
  {"echo", "echo"}, {"copy me", "echo"}, {"repeat after me", "echo"},
  {"be alive", "alive_on"}, {"alive", "alive_on"}, {"pet mode", "alive_on"}, {"wake", "alive_on"},
  {"be a robot", "alive_off"}, {"calm down", "alive_off"}, {"robot mode", "alive_off"},
};
static const int VOICE_PHRASE_COUNT = sizeof(VOICE_PHRASES) / sizeof(VOICE_PHRASES[0]);

#endif // SESAME_VOICE_PHRASES_H
