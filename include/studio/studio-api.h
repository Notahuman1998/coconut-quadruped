#ifndef SESAME_STUDIO_API_H
#define SESAME_STUDIO_API_H

// ============================================================================
// --- WEB API FOR THE /studio PAGE ---
// ============================================================================
// Included by network-manager.h after `server` exists. Every request goes through the
// guards in move-studio.h, so the page cannot ask for anything unsafe.
//
//   GET  /studio                     the beginner page (studio-page.h)
//   GET  /api/studio/info            limits, stand pose, current pose, saved moves, commands, button map
//   GET  /api/studio/live            controller connected?, last button pressed, what is running, pose
//   POST /api/studio/pose  a=8 angles             robot glides (guarded) to this pose and stays
//   POST /api/studio/save  slot=1..8 data=...     save a move (returns what the guards changed)
//   POST /api/studio/delete slot=1..8
//   POST /api/studio/play  slot=1..8              play "my<slot>"
//   POST /api/studio/stop
//   POST /api/studio/padmap map=A=stand;B=rest... | reset=1
// ============================================================================

#include "studio-page.h"

inline String studioJsonInts(const int* a, int n) {
  String o = "[";
  for (int i = 0; i < n; i++) { if (i) o += ','; o += String(a[i]); }
  return o + "]";
}

inline String studioLiveJson() {
  unsigned long ago = studioLastPadMs ? millis() - studioLastPadMs : 999999UL;
  String o = "\"padConnected\":" + String(stadiaPadConnected() ? "true" : "false");
  o += ",\"lastButton\":\"" + studioLastPadButton + "\",\"lastAgoMs\":" + String(ago);
  o += ",\"cmd\":\"" + currentCommand + "\",\"pose\":" + studioJsonInts(currentServoAngles, 8);
  return o;
}

inline void handleStudioPage() {
  size_t total = strlen_P(studio_html);
  server.setContentLength(total);
  server.send(200, "text/html", "");
  const char* p = studio_html;
  while (total > 0) {
    size_t chunk = total > 4096 ? 4096 : total;
    server.sendContent_P(p, chunk);
    p += chunk; total -= chunk;
    yield();
  }
}

inline void handleStudioInfo() {
  int mins[8], maxs[8];
  for (int ch = 0; ch < 8; ch++) { mins[ch] = studioMin(ch); maxs[ch] = studioMax(ch); }
  String o = "{\"limits\":{\"min\":" + studioJsonInts(mins, 8) + ",\"max\":" + studioJsonInts(maxs, 8);
  o += ",\"minGlideMs\":" + String(STUDIO_MIN_GLIDE_MS) + ",\"msPerDeg\":" + String(STUDIO_MS_PER_DEG);
  o += ",\"maxGlideMs\":" + String(STUDIO_MAX_GLIDE_MS) + ",\"maxHoldMs\":" + String(STUDIO_MAX_HOLD_MS);
  o += ",\"maxFrames\":" + String(STUDIO_MAX_FRAMES) + ",\"maxLoops\":" + String(STUDIO_MAX_LOOPS);
  o += ",\"maxTotalMs\":" + String(STUDIO_MAX_TOTAL_MS) + ",\"slots\":" + String(STUDIO_SLOTS);
  o += ",\"footLiftMax\":" + String(STUDIO_FOOT_LIFT_MAX) + "}";
  o += ",\"stand\":" + studioJsonInts(STAND_POSE, 8);
  o += ",\"moves\":[";
  for (int s = 0; s < STUDIO_SLOTS; s++) { if (s) o += ','; o += studioMoveJson(s); }
  o += "],\"commands\":[";
  for (int i = 0; i < STUDIO_COMMAND_COUNT; i++) {
    if (i) o += ',';
    o += "{\"cmd\":\"" + String(STUDIO_COMMANDS[i].cmd) + "\",\"label\":\"" + String(STUDIO_COMMANDS[i].label) + "\"}";
  }
  o += "],\"pad\":{\"buttons\":[";
  for (int i = 0; i < PAD_BUTTON_COUNT; i++) { if (i) o += ','; o += "\"" + String(PAD_BUTTON_NAMES[i]) + "\""; }
  o += "],\"map\":[";
  for (int i = 0; i < PAD_BUTTON_COUNT; i++) { if (i) o += ','; o += "\"" + String(padCmd[i]) + "\""; }
  o += "],\"defaults\":[";
  for (int i = 0; i < PAD_BUTTON_COUNT; i++) { if (i) o += ','; o += "\"" + String(PAD_DEFAULT_CMDS[i]) + "\""; }
  o += "]}," + studioLiveJson() + "}";
  server.send(200, "application/json", o);
}

inline void handleStudioLive() { server.send(200, "application/json", "{" + studioLiveJson() + "}"); }

inline void handleStudioPose() {
  String a = server.arg("a");
  int v[8], n = 0, s = 0;
  while (n < 8 && s <= (int)a.length()) {
    int c = a.indexOf(',', s); if (c < 0) c = a.length();
    v[n++] = a.substring(s, c).toInt(); s = c + 1;
  }
  if (n != 8) { server.send(400, "application/json", "{\"error\":\"need 8 angles\"}"); return; }
  for (int ch = 0; ch < 8; ch++) studioPoseTarget[ch] = studioClamp(ch, v[ch]);   // guard
  recordInput(); exitIdle();
  currentCommand = "studio_pose";
  server.send(200, "application/json", "{" + studioLiveJson() + "}");
}

inline int studioSlotArg() { return server.arg("slot").toInt() - 1; }   // page uses 1..8

inline void handleStudioSave() {
  int s = studioSlotArg();
  if (s < 0 || s >= STUDIO_SLOTS) { server.send(400, "application/json", "{\"ok\":false,\"notes\":\"Bad slot.\"}"); return; }
  StudioMove m; String notes;
  if (!studioParseMove(server.arg("data"), m, notes)) {
    server.send(200, "application/json", "{\"ok\":false,\"notes\":\"" + notes + "\"}");
    return;
  }
  studioMoves[s] = m;
  studioSaveSlot(s);
  Serial.printf("[Studio] Saved \"%s\" in slot %d (%d frames). %s\n", m.name, s + 1, m.n, notes.c_str());
  server.send(200, "application/json", "{\"ok\":true,\"notes\":\"" + notes + "\",\"move\":" + studioMoveJson(s) + "}");
}

inline void handleStudioDelete() {
  int s = studioSlotArg();
  if (s >= 0 && s < STUDIO_SLOTS) { studioMoves[s].used = 0; studioSaveSlot(s); }
  server.send(200, "application/json", "{\"ok\":true}");
}

inline void handleStudioPlay() {
  int s = studioSlotArg();
  if (s < 0 || s >= STUDIO_SLOTS || !studioMoves[s].used) { server.send(200, "application/json", "{\"ok\":false}"); return; }
  recordInput(); exitIdle();
  currentCommand = "my" + String(s + 1);
  server.send(200, "application/json", "{\"ok\":true}");
}

inline void handleStudioStop() { currentCommand = ""; server.send(200, "application/json", "{\"ok\":true}"); }

inline void handleStudioPadMap() {
  int set = 0;
  if (server.arg("reset") == "1") { padMapDefaults(); set = PAD_BUTTON_COUNT; }
  else set = padMapFromString(server.arg("map"));
  padMapSave();
  Serial.printf("[Studio] Controller map updated (%d buttons): %s\n", set, padMapToString().c_str());
  server.send(200, "application/json", "{\"ok\":true,\"set\":" + String(set) + "}");
}

inline void registerStudioRoutes() {
  server.on("/studio", handleStudioPage);
  server.on("/api/studio/info", handleStudioInfo);
  server.on("/api/studio/live", handleStudioLive);
  server.on("/api/studio/pose", handleStudioPose);
  server.on("/api/studio/save", handleStudioSave);
  server.on("/api/studio/delete", handleStudioDelete);
  server.on("/api/studio/play", handleStudioPlay);
  server.on("/api/studio/stop", handleStudioStop);
  server.on("/api/studio/padmap", handleStudioPadMap);
}

#endif // SESAME_STUDIO_API_H
