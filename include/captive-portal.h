#pragma once

#include <Arduino.h>

// ======================================================================
// --- WARM COZY STUDIO WEB INTERFACE ---
// ======================================================================

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE HTML>
<html lang="en">
<head>
  <title>Sesame Studio</title>
  <meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no, viewport-fit=cover">
  <meta name="apple-mobile-web-app-capable" content="yes">
  <meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">
  <meta name="theme-color" content="#141312">
  <meta charset="UTF-8">
  <link rel="icon" href="data:,">
  <style>
    :root {
      --bg-base: #141312;
      --bg-card: rgba(30, 26, 23, 0.85);
      --bg-card-subtle: rgba(44, 38, 33, 0.65);
      --bg-surface: #1e1a17;
      --border-card: rgba(255, 235, 215, 0.08);
      --border-card-hover: rgba(255, 235, 215, 0.16);
      --text-main: #fafaf9;
      --text-soft: #d6d3d1;
      --text-muted: #a8a29e;
      --content-color: #f59e0b;
      --content-color-dark: #d97706;
      --content-color-darker: #b45309;
      --content-color-glow: rgba(245, 158, 11, 0.28);
      --content-color-subtle: rgba(245, 158, 11, 0.14);
      --danger-color: #f43f5e;
      --danger-glow: rgba(244, 63, 94, 0.35);
      --success-color: #10b981;
      --success-subtle: rgba(16, 185, 129, 0.15);
      --radius-xl: 24px;
      --radius-lg: 18px;
      --radius-md: 14px;
      --radius-sm: 10px;
      --font-stack: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, "Helvetica Neue", sans-serif;
    }

    * {
      box-sizing: border-box;
      user-select: none;
      -webkit-user-select: none;
      -webkit-touch-callout: none;
      -webkit-tap-highlight-color: transparent;
      margin: 0;
      padding: 0;
    }

    body {
      font-family: var(--font-stack);
      text-align: center;
      background: radial-gradient(circle at 50% 0%, #2b221a 0%, #171513 50%, #100f0e 100%);
      color: var(--text-soft);
      min-height: 100vh;
      padding: 14px 12px 90px 12px;
      touch-action: manipulation;
      overflow-x: hidden;
    }

    /* Studio Header */
    .studio-header {
      max-width: 480px;
      margin: 4px auto 14px auto;
      display: flex;
      align-items: center;
      justify-content: space-between;
      padding: 8px 12px;
      background: var(--bg-card);
      backdrop-filter: blur(12px);
      -webkit-backdrop-filter: blur(12px);
      border: 1px solid var(--border-card);
      border-radius: var(--radius-lg);
      box-shadow: 0 8px 24px rgba(0, 0, 0, 0.3);
    }

    .brand-wrap {
      display: flex;
      align-items: center;
      gap: 10px;
      text-align: left;
    }

    .sesame-avatar {
      width: 40px;
      height: 40px;
      filter: drop-shadow(0 2px 8px var(--content-color-glow));
    }

    .brand-title {
      font-size: 19px;
      font-weight: 700;
      color: var(--text-main);
      letter-spacing: -0.3px;
      display: flex;
      align-items: center;
      gap: 6px;
    }

    .brand-subtitle {
      font-size: 11px;
      color: var(--text-muted);
      font-weight: 500;
    }

    .header-chips {
      display: flex;
      flex-direction: column;
      align-items: flex-end;
      gap: 4px;
    }

    .status-badge {
      display: inline-flex;
      align-items: center;
      gap: 6px;
      padding: 4px 10px;
      background: var(--content-color-subtle);
      border: 1px solid var(--content-color-glow);
      border-radius: 999px;
      font-size: 11px;
      font-weight: 600;
      color: var(--content-color);
      letter-spacing: 0.2px;
    }

    .status-dot {
      width: 7px;
      height: 7px;
      border-radius: 50%;
      background: var(--content-color);
      box-shadow: 0 0 8px var(--content-color);
      animation: warmPulse 2.4s infinite ease-in-out;
    }

    @keyframes warmPulse {
      0%, 100% { opacity: 1; transform: scale(1); }
      50% { opacity: 0.45; transform: scale(0.85); }
    }

    .command-queue {
      font-size: 10px;
      font-weight: 500;
      color: var(--text-muted);
      letter-spacing: 0.3px;
    }
    .command-queue.full {
      color: var(--danger-color);
      font-weight: 700;
    }

    /* Mood Banner */
    .mood-banner {
      max-width: 480px;
      margin: 0 auto 14px auto;
      font-size: 12px;
      color: var(--text-muted);
      display: flex;
      align-items: center;
      justify-content: center;
      gap: 6px;
      min-height: 20px;
    }
    .mood-banner b {
      color: var(--text-soft);
      font-weight: 600;
    }

    /* Tabbed Navigation Bar */
    .tab-bar-wrap {
      max-width: 480px;
      margin: 0 auto 16px auto;
      background: rgba(26, 22, 19, 0.7);
      backdrop-filter: blur(16px);
      -webkit-backdrop-filter: blur(16px);
      border: 1px solid var(--border-card);
      border-radius: var(--radius-lg);
      padding: 4px;
      display: flex;
      box-shadow: 0 6px 20px rgba(0, 0, 0, 0.25);
    }

    .tab-btn {
      flex: 1;
      background: transparent;
      border: none;
      color: var(--text-muted);
      padding: 10px 4px;
      font-size: 13px;
      font-weight: 600;
      border-radius: var(--radius-md);
      cursor: pointer;
      transition: all 0.2s cubic-bezier(0.16, 1, 0.3, 1);
      display: flex;
      align-items: center;
      justify-content: center;
      gap: 5px;
      box-shadow: none;
    }

    .tab-btn.active {
      background: var(--bg-surface);
      color: var(--content-color);
      box-shadow: 0 4px 12px rgba(0, 0, 0, 0.35), 0 0 0 1px var(--border-card-hover);
    }

    /* App Views / Containers */
    .tab-content {
      display: none;
      max-width: 480px;
      margin: 0 auto;
      animation: tabFade 0.25s ease-out;
    }
    .tab-content.active {
      display: block;
    }

    @keyframes tabFade {
      from { opacity: 0; transform: translateY(6px); }
      to { opacity: 1; transform: translateY(0); }
    }

    /* Cozy Card Section */
    .cozy-card {
      background: var(--bg-card);
      backdrop-filter: blur(12px);
      -webkit-backdrop-filter: blur(12px);
      border: 1px solid var(--border-card);
      border-radius: var(--radius-xl);
      padding: 18px 16px;
      margin-bottom: 14px;
      box-shadow: 0 8px 24px rgba(0, 0, 0, 0.3);
      text-align: left;
    }

    .card-header {
      display: flex;
      align-items: center;
      justify-content: space-between;
      margin-bottom: 14px;
    }

    .card-title {
      font-size: 14px;
      font-weight: 700;
      color: var(--content-color);
      text-transform: uppercase;
      letter-spacing: 0.9px;
      display: flex;
      align-items: center;
      gap: 6px;
    }

    .card-subtitle {
      font-size: 11px;
      color: var(--text-muted);
    }

    /* Tactile Controller (D-Pad) */
    .dpad-container {
      display: flex;
      flex-direction: column;
      align-items: center;
      gap: 16px;
      padding: 8px 0;
    }

    .dpad-grid {
      display: grid;
      grid-template-columns: repeat(3, 76px);
      grid-template-rows: repeat(3, 76px);
      gap: 10px;
      justify-content: center;
      align-items: center;
      position: relative;
    }

    @media (max-width: 360px) {
      .dpad-grid {
        grid-template-columns: repeat(3, 68px);
        grid-template-rows: repeat(3, 68px);
        gap: 8px;
      }
    }

    .dpad-btn {
      width: 100%;
      height: 100%;
      background: linear-gradient(145deg, #2c2520, #1e1a17);
      border: 1px solid rgba(255, 235, 215, 0.12);
      border-radius: 18px;
      color: var(--text-main);
      cursor: pointer;
      display: flex;
      flex-direction: column;
      align-items: center;
      justify-content: center;
      gap: 3px;
      font-size: 11px;
      font-weight: 700;
      letter-spacing: 0.5px;
      box-shadow: 0 6px 14px rgba(0, 0, 0, 0.4), inset 0 1px 0 rgba(255, 255, 255, 0.08);
      transition: all 0.08s ease;
      touch-action: none;
    }

    .dpad-btn svg {
      width: 24px;
      height: 24px;
      stroke: var(--text-soft);
      transition: all 0.1s;
    }

    .dpad-btn:active {
      transform: scale(0.92);
      background: linear-gradient(145deg, #221c18, #181412);
      border-color: var(--content-color);
      box-shadow: 0 2px 6px rgba(0, 0, 0, 0.4), 0 0 16px var(--content-color-glow);
    }
    .dpad-btn:active svg {
      stroke: var(--content-color);
      transform: scale(1.1);
    }

    .btn-center-stop {
      background: linear-gradient(145deg, #3d1a20, #281115);
      border: 1.5px solid rgba(244, 63, 94, 0.4);
      color: #fff;
      box-shadow: 0 6px 16px rgba(244, 63, 94, 0.25), inset 0 1px 0 rgba(255, 255, 255, 0.15);
    }
    .btn-center-stop .stop-inner {
      font-size: 13px;
      font-weight: 800;
      color: #fff;
      letter-spacing: 0.8px;
    }
    .btn-center-stop:active {
      background: linear-gradient(145deg, #4f1e26, #37141a);
      border-color: var(--danger-color);
      box-shadow: 0 0 20px var(--danger-glow);
    }

    .dpad-cell-empty {
      visibility: hidden;
    }

    /* Wide Emergency Stop Button */
    .btn-stop-all {
      width: 100%;
      background: linear-gradient(145deg, #e11d48, #be123c);
      border: 1px solid rgba(255, 255, 255, 0.2);
      border-radius: var(--radius-md);
      color: #fff;
      font-size: 15px;
      font-weight: 700;
      letter-spacing: 1.2px;
      padding: 14px;
      cursor: pointer;
      box-shadow: 0 6px 18px rgba(225, 29, 72, 0.35);
      transition: all 0.1s ease;
      display: flex;
      align-items: center;
      justify-content: center;
      gap: 8px;
    }
    .btn-stop-all:active {
      transform: scale(0.97);
      background: linear-gradient(145deg, #be123c, #9f1239);
      box-shadow: 0 2px 8px rgba(225, 29, 72, 0.3);
    }

    /* Quick Actions Row */
    .quick-actions-grid {
      display: grid;
      grid-template-columns: repeat(4, 1fr);
      gap: 8px;
      margin-top: 14px;
    }

    .btn-quick {
      background: var(--bg-card-subtle);
      border: 1px solid var(--border-card);
      border-radius: var(--radius-md);
      color: var(--text-soft);
      padding: 10px 4px;
      font-size: 12px;
      font-weight: 600;
      cursor: pointer;
      display: flex;
      flex-direction: column;
      align-items: center;
      gap: 4px;
      transition: all 0.12s ease;
      box-shadow: 0 3px 8px rgba(0, 0, 0, 0.2);
    }
    .btn-quick .emoji {
      font-size: 18px;
    }
    .btn-quick:active {
      transform: scale(0.93);
      border-color: var(--content-color);
      color: var(--content-color);
      box-shadow: 0 0 12px var(--content-color-glow);
    }

    /* Poses Catalog Grids */
    .pose-section-label {
      font-size: 11px;
      font-weight: 700;
      color: var(--text-muted);
      text-transform: uppercase;
      letter-spacing: 0.8px;
      margin: 12px 0 8px 2px;
    }

    .pose-grid {
      display: grid;
      grid-template-columns: repeat(3, 1fr);
      gap: 8px;
    }

    @media (max-width: 340px) {
      .pose-grid {
        grid-template-columns: repeat(2, 1fr);
      }
    }

    .btn-pose-card {
      background: var(--bg-card-subtle);
      border: 1px solid var(--border-card);
      border-radius: var(--radius-md);
      color: var(--text-main);
      padding: 12px 6px;
      font-size: 12px;
      font-weight: 600;
      cursor: pointer;
      display: flex;
      flex-direction: column;
      align-items: center;
      gap: 5px;
      box-shadow: 0 4px 10px rgba(0, 0, 0, 0.2);
      transition: all 0.12s ease;
      text-align: center;
    }
    .btn-pose-card .pose-icon {
      font-size: 20px;
    }
    .btn-pose-card:active {
      transform: scale(0.94);
      background: var(--content-color-subtle);
      border-color: var(--content-color);
      color: var(--content-color);
      box-shadow: 0 0 14px var(--content-color-glow);
    }

    /* Face Expressions Grid */
    .face-grid {
      display: grid;
      grid-template-columns: repeat(3, 1fr);
      gap: 8px;
    }
    .btn-face-card {
      background: var(--bg-card-subtle);
      border: 1px solid var(--border-card);
      border-radius: var(--radius-md);
      color: var(--text-main);
      padding: 14px 6px;
      font-size: 12px;
      font-weight: 600;
      cursor: pointer;
      display: flex;
      flex-direction: column;
      align-items: center;
      gap: 6px;
      box-shadow: 0 4px 10px rgba(0, 0, 0, 0.2);
      transition: all 0.12s ease;
    }
    .btn-face-card .face-icon {
      font-size: 24px;
    }
    .btn-face-card:active {
      transform: scale(0.93);
      border-color: var(--content-color);
      color: var(--content-color);
      box-shadow: 0 0 16px var(--content-color-glow);
    }

    /* Studio / Settings Form Elements */
    .form-group {
      margin-bottom: 14px;
    }
    .form-group:last-child {
      margin-bottom: 0;
    }

    label {
      display: block;
      font-size: 12px;
      font-weight: 600;
      color: var(--text-muted);
      margin-bottom: 6px;
      letter-spacing: 0.2px;
    }

    input[type="text"],
    input[type="number"],
    input[type="password"],
    select {
      width: 100%;
      background: #25201c;
      border: 1px solid rgba(255, 235, 215, 0.12);
      border-radius: var(--radius-sm);
      color: var(--text-main);
      padding: 10px 12px;
      font-size: 13px;
      font-family: inherit;
      outline: none;
      transition: border-color 0.2s;
    }
    input:focus, select:focus {
      border-color: var(--content-color);
      box-shadow: 0 0 0 2px var(--content-color-glow);
    }

    .form-row {
      display: grid;
      grid-template-columns: 1fr 1fr;
      gap: 10px;
    }

    .btn-warm {
      background: linear-gradient(145deg, var(--content-color), var(--content-color-dark));
      border: 1px solid rgba(255, 255, 255, 0.15);
      border-radius: var(--radius-md);
      color: #141312;
      font-size: 14px;
      font-weight: 700;
      padding: 12px;
      cursor: pointer;
      box-shadow: 0 4px 14px var(--content-color-glow);
      transition: all 0.12s ease;
      width: 100%;
      margin-top: 6px;
    }
    .btn-warm:active {
      transform: scale(0.96);
      background: linear-gradient(145deg, var(--content-color-dark), var(--content-color-darker));
    }

    .btn-secondary {
      background: var(--bg-card-subtle);
      border: 1px solid var(--border-card);
      border-radius: var(--radius-md);
      color: var(--text-soft);
      font-size: 13px;
      font-weight: 600;
      padding: 10px;
      cursor: pointer;
      width: 100%;
      transition: all 0.12s ease;
    }
    .btn-secondary:active {
      transform: scale(0.97);
      background: rgba(255, 235, 215, 0.08);
    }

    /* Motor Sliders */
    .lock-indicator {
      font-size: 11px;
      color: var(--danger-color);
      background: rgba(244, 63, 94, 0.12);
      border: 1px solid rgba(244, 63, 94, 0.3);
      padding: 6px 10px;
      border-radius: var(--radius-sm);
      margin-bottom: 12px;
      display: none;
      font-weight: 600;
    }
    .lock-indicator.active {
      display: block;
    }

    .motor-slider-item {
      background: var(--bg-card-subtle);
      border: 1px solid var(--border-card);
      border-radius: var(--radius-md);
      padding: 10px 12px;
      margin-bottom: 8px;
    }

    .motor-slider-header {
      display: flex;
      justify-content: space-between;
      align-items: center;
      font-size: 12px;
      font-weight: 600;
      margin-bottom: 6px;
    }
    .motor-slider-header .motor-name {
      color: var(--text-main);
    }
    .motor-slider-header .motor-val {
      color: var(--content-color);
      font-family: monospace;
      font-size: 13px;
    }

    input[type="range"] {
      width: 100%;
      height: 6px;
      background: #2b2520;
      border-radius: 999px;
      outline: none;
      -webkit-appearance: none;
    }
    input[type="range"]::-webkit-slider-thumb {
      -webkit-appearance: none;
      width: 18px;
      height: 18px;
      background: var(--content-color);
      border-radius: 50%;
      cursor: pointer;
      box-shadow: 0 2px 6px var(--content-color-glow);
      border: 2px solid #fff;
    }
    input[type="range"]::-moz-range-thumb {
      width: 18px;
      height: 18px;
      background: var(--content-color);
      border-radius: 50%;
      cursor: pointer;
      border: 2px solid #fff;
      box-shadow: 0 2px 6px var(--content-color-glow);
    }
    input[type="range"]:disabled {
      opacity: 0.45;
    }

    /* Gamepad Status Badge */
    .gamepad-status-wrap {
      display: flex;
      align-items: center;
      justify-content: space-between;
      padding: 10px 14px;
      background: var(--bg-card-subtle);
      border: 1px solid var(--border-card);
      border-radius: var(--radius-md);
      margin-top: 10px;
    }
    .gamepad-status {
      font-size: 12px;
      font-weight: 600;
      color: var(--text-muted);
    }
    .gamepad-status.connected {
      color: var(--success-color);
    }

    /* Floating Toast */
    .studio-toast {
      position: fixed;
      bottom: 24px;
      left: 50%;
      transform: translateX(-50%) translateY(40px);
      background: rgba(36, 30, 26, 0.95);
      border: 1px solid var(--content-color-glow);
      backdrop-filter: blur(16px);
      -webkit-backdrop-filter: blur(16px);
      padding: 10px 20px;
      border-radius: 999px;
      color: var(--text-main);
      font-size: 12px;
      font-weight: 600;
      box-shadow: 0 10px 28px rgba(0, 0, 0, 0.5);
      pointer-events: none;
      opacity: 0;
      transition: all 0.25s cubic-bezier(0.16, 1, 0.3, 1);
      z-index: 999;
      display: flex;
      align-items: center;
      gap: 6px;
    }
    .studio-toast.show {
      transform: translateX(-50%) translateY(0);
      opacity: 1;
    }

    /* Legacy Hidden Container for ID compatibility */
    .legacy-compat {
      display: none !important;
    }
  </style>
</head>
<body>

  <!-- Studio Header -->
  <header class="studio-header">
    <div class="brand-wrap">
      <!-- Cute Sesame Robot Icon -->
      <svg class="sesame-avatar" viewBox="0 0 48 48" fill="none" xmlns="http://www.w3.org/2000/svg">
        <rect x="8" y="12" width="32" height="26" rx="8" fill="url(#avatar-grad)" stroke="var(--content-color)" stroke-width="2"/>
        <path d="M14 12L10 6" stroke="var(--content-color)" stroke-width="2.5" stroke-linecap="round"/>
        <circle cx="9" cy="5" r="2.5" fill="var(--content-color)"/>
        <path d="M34 12L38 6" stroke="var(--content-color)" stroke-width="2.5" stroke-linecap="round"/>
        <circle cx="39" cy="5" r="2.5" fill="var(--content-color)"/>
        <rect x="13" y="17" width="22" height="15" rx="5" fill="#141312"/>
        <path d="M17 25C17 23.5 18.5 22 20 22C21.5 22 23 23.5 23 25" stroke="var(--content-color)" stroke-width="2" stroke-linecap="round"/>
        <path d="M25 25C25 23.5 26.5 22 28 22C29.5 22 31 23.5 31 25" stroke="var(--content-color)" stroke-width="2" stroke-linecap="round"/>
        <defs>
          <linearGradient id="avatar-grad" x1="8" y1="12" x2="40" y2="38" gradientUnits="userSpaceOnUse">
            <stop stop-color="#2a2420"/>
            <stop offset="1" stop-color="#1c1815"/>
          </linearGradient>
        </defs>
      </svg>
      <div>
        <div class="brand-title">Sesame Robot</div>
        <div class="brand-subtitle" style="color:#10b981; font-weight:700;">📡 OTA v2.1 &bull; Terrain Climber</div>
      </div>
    </div>

    <div class="header-chips">
      <div class="status-badge">
        <span class="status-dot"></span>
        <span id="headerStatusText">Ready</span>
      </div>
      <div class="command-queue" id="queueStatus">Queue: 0/3</div>
      <a class="status-badge" href="/studio" style="text-decoration:none;color:inherit" title="Make your own moves and set up the controller">🛠️ Beginner Studio</a>
    </div>
  </header>

  <!-- Live Mood / Action Banner -->
  <div class="mood-banner">
    <span>Mood:</span>
    <b id="liveMoodText">Resting comfortably</b>
  </div>

  <!-- Segmented Tab Navigation -->
  <nav class="tab-bar-wrap">
    <button class="tab-btn active" onclick="switchTab('control')" id="tabBtnControl">🕹️ Steer</button>
    <button class="tab-btn" onclick="switchTab('poses')" id="tabBtnPoses">🐾 Poses</button>
    <button class="tab-btn" onclick="switchTab('brain')" id="tabBtnBrain">🧠 Brain</button>
    <!-- Commented out for now (no OLED screen / Fun tab not needed right now):
    <button class="tab-btn" onclick="switchTab('faces')" id="tabBtnFaces">🎭 Faces</button>
    -->
    <button class="tab-btn" onclick="switchTab('pid')" id="tabBtnPid">⚖️ PID &amp; IMU</button>
    <!-- Commented out for now:
    <button class="tab-btn" onclick="switchTab('fun')" id="tabBtnFun">🎬 Fun</button>
    -->
    <button class="tab-btn" onclick="switchTab('test')" id="tabBtnTest">🧪 Test</button>
    <button class="tab-btn" onclick="switchTab('studio')" id="tabBtnStudio">⚙️ Studio</button>
  </nav>

  <!-- ================= TAB 1: STEER / CONTROL ================= -->
  <main id="tab-control" class="tab-content active">
    <div class="cozy-card">
      <div class="card-header">
        <div class="card-title">Movement Pad</div>
        <div class="card-subtitle" id="steerModeSubtitle">🔒 Cruise Lock: Tap once to walk hands-free!</div>
      </div>

      <!-- Cruise-Lock (Latching Hands-Free) vs. Hold-to-Walk + Gait Engine Selector -->
      <div style="display:grid; grid-template-columns: 1fr 1fr; gap:8px; margin-bottom:10px;">
        <button class="btn-warm" id="cruiseLockBtn" onclick="toggleCruiseLockMode()" style="margin:0; font-size:11.5px; padding:9px 8px;">
          🔒 Cruise Lock: ON (Tap)
        </button>
        <select id="steerGaitSelect" onchange="onSteerGaitChange()" style="font-size:11.5px; padding:8px; border-radius:10px; background:#191614; color:var(--text-primary); border:1px solid var(--content-color);">
          <option value="standard">🐢 Standard Walk</option>
          <option value="cpg" selected>🌊 50Hz Smooth CPG</option>
          <option value="imu_straight">🧭 IMU Straight Lock</option>
        </select>
      </div>

      <div class="dpad-container">
        <div class="dpad-grid">
          <div class="dpad-cell-empty"></div>
          <button class="dpad-btn" id="dpadBtn_forward"
            onmousedown="handleDpadPress('forward', event)" onmouseup="handleDpadRelease('forward', event)" 
            ontouchstart="handleDpadPress('forward', event)" ontouchend="handleDpadRelease('forward', event)" aria-label="Forward">
            <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linecap="round" stroke-linejoin="round"><path d="M18 15l-6-6-6 6"/></svg>
            <span>FWD</span>
          </button>
          <div class="dpad-cell-empty"></div>

          <button class="dpad-btn" id="dpadBtn_left"
            onmousedown="handleDpadPress('left', event)" onmouseup="handleDpadRelease('left', event)" 
            ontouchstart="handleDpadPress('left', event)" ontouchend="handleDpadRelease('left', event)" aria-label="Turn Left">
            <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linecap="round" stroke-linejoin="round"><path d="M15 18l-6-6 6-6"/></svg>
            <span>LEFT</span>
          </button>

          <button class="dpad-btn btn-center-stop" onclick="stopAllSteer()" aria-label="Stop Movement">
            <div class="stop-inner">STOP</div>
          </button>

          <button class="dpad-btn" id="dpadBtn_right"
            onmousedown="handleDpadPress('right', event)" onmouseup="handleDpadRelease('right', event)" 
            ontouchstart="handleDpadPress('right', event)" ontouchend="handleDpadRelease('right', event)" aria-label="Turn Right">
            <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linecap="round" stroke-linejoin="round"><path d="M9 18l6-6-6-6"/></svg>
            <span>RIGHT</span>
          </button>

          <div class="dpad-cell-empty"></div>
          <button class="dpad-btn" id="dpadBtn_backward"
            onmousedown="handleDpadPress('backward', event)" onmouseup="handleDpadRelease('backward', event)" 
            ontouchstart="handleDpadPress('backward', event)" ontouchend="handleDpadRelease('backward', event)" aria-label="Backward">
            <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linecap="round" stroke-linejoin="round"><path d="M6 9l6 6 6-6"/></svg>
            <span>REV</span>
          </button>
          <div class="dpad-cell-empty"></div>
        </div>

        <button class="btn-stop-all" onclick="stopAllSteer()">
          <span>&#9632;</span> EMERGENCY STOP
        </button>
      </div>

      <!-- Hands-Free Autonomous Patrol & Timed Drive Presets -->
      <div class="card-header" style="margin-top:16px; margin-bottom:6px;">
        <div class="card-title">🤖 Autonomous Patrol &amp; Timed Runs</div>
        <div class="card-subtitle" id="autoPatrolStatus">Hands-free routines</div>
      </div>
      <div style="display:grid; grid-template-columns: repeat(3, 1fr); gap:8px; margin-bottom:6px;">
        <button class="btn-secondary" onclick="startAutonomousRoutine('straight_5s')" style="font-size:11px; padding:9px 4px;">
          🧭 Straight 5s
        </button>
        <button class="btn-secondary" onclick="startAutonomousRoutine('square_patrol')" style="font-size:11px; padding:9px 4px;">
          🔲 Square Patrol
        </button>
        <button class="btn-secondary" onclick="startAutonomousRoutine('figure8_auto')" style="font-size:11px; padding:9px 4px;">
          ♾️ Figure-8 Cruise
        </button>
      </div>

      <!-- Quick Action Shortcuts -->
      <div class="card-header" style="margin-top:14px;">
        <div class="card-title">Quick Actions &amp; Travel Fold</div>
      </div>
      <div class="quick-actions-grid" style="grid-template-columns: repeat(3, 1fr);">
        <button class="btn-quick" onclick="pose('stand')">
          <span class="emoji">🧍</span>
          <span>Stand</span>
        </button>
        <button class="btn-quick" onclick="pose('rest')">
          <span class="emoji">💤</span>
          <span>Rest</span>
        </button>
        <button class="btn-quick" onclick="pose('pack')" style="border-color:rgba(167,139,250,0.45);" title="Hips 90° to side + Legs folded straight upward + Auto-Relax (0mA) for Backpack/Case!">
          <span class="emoji">🎒</span>
          <span>Pack / Sleep</span>
        </button>
        <button class="btn-quick" onclick="pose('wave_left')" title="Stands on 3 legs first, then waves the LEFT front leg">
          <span class="emoji">👋</span>
          <span>Wave Left</span>
        </button>
        <button class="btn-quick" onclick="pose('wave_right')" title="Stands on 3 legs first, then waves the RIGHT front leg">
          <span class="emoji">🤚</span>
          <span>Wave Right</span>
        </button>
        <button class="btn-quick" onclick="pose('cpg_trot')">
          <span class="emoji">🌊</span>
          <span>CPG Trot</span>
        </button>
        <button class="btn-quick" onclick="pose('drunk')" style="border-color:rgba(251,146,60,0.45);">
          <span class="emoji">🥴</span>
          <span>Drunk Walk</span>
        </button>
        <button class="btn-quick" onclick="pose('party')" style="border-color:rgba(236,72,153,0.5);" title="Coconut Party: bounce, spins, shimmy, butt wiggle and a bow!">
          <span class="emoji">🥥</span>
          <span>Coconut Party</span>
        </button>
        <button class="btn-quick" onclick="pose('army_crawl')" style="border-color:rgba(132,204,22,0.45);">
          <span class="emoji">🪖</span>
          <span>Army Crawl</span>
        </button>
        <button class="btn-quick" onclick="pose('sprinkler')" style="border-color:rgba(56,189,248,0.45);">
          <span class="emoji">🚿</span>
          <span>Sprinkler</span>
        </button>
      </div>
    </div>

    <!-- Come Here (Wi-Fi signal homing) Card -->
    <div class="cozy-card" style="border-color:rgba(56,189,248,0.45);">
      <div class="card-header">
        <div class="card-title">📍 Come Here (Wi-Fi Homing)</div>
        <div class="card-subtitle" id="homingStateText">Idle</div>
      </div>
      <div style="font-size:11.5px; color:var(--text-soft); margin-bottom:10px; line-height:1.45;">
        Coconut measures how strongly it hears <b>this phone</b>, turns on the spot to find the strongest direction, walks a few seconds, and repeats until the signal reaches the target. Keep this page open while it runs.
      </div>
      <div style="display:grid; grid-template-columns: 1fr 1fr; gap:8px; margin-bottom:8px; align-items:center;">
        <button class="btn-warm" id="comeHereBtn" onclick="toggleComeHere()" style="margin:0; font-size:12.5px; padding:12px 8px; background:linear-gradient(135deg, #38bdf8, #0284c7); color:#fff;">
          📍 Come Here
        </button>
        <div style="text-align:center; font-family:monospace;">
          <div id="homingRssiText" style="font-size:22px; font-weight:700;">-- dBm</div>
          <div id="homingSourceText" style="font-size:10.5px; color:var(--text-muted);">waiting for signal</div>
        </div>
      </div>
      <div style="font-size:11px; color:var(--text-soft); margin-bottom:4px;">
        Arrive when signal &ge; <b><span id="homingTargetVal">-45</span> dBm</b> &nbsp;<span style="color:var(--text-muted);">(hold the phone 30 cm from the robot, then set this a little weaker than the live number)</span>
      </div>
      <input type="range" id="homingTargetSlider" min="-80" max="-25" value="-45" style="width:100%; margin-bottom:8px;"
             oninput="document.getElementById('homingTargetVal').textContent=this.value" onchange="setHomingTarget(this.value)">
      <div id="homingScanBox" style="background:#191614; border:1px dashed rgba(255,235,215,0.18); border-radius:8px; padding:8px; font-size:10.5px; font-family:monospace; color:var(--text-soft); min-height:28px; word-break:break-word;">
        Last scan: &mdash;
      </div>
    </div>

    <!-- Sound Commands (INMP441 microphone) Card -->
    <div class="cozy-card" style="border-color:rgba(168,85,247,0.45);">
      <div class="card-header">
        <div class="card-title">🎤 Sound Commands</div>
        <div class="card-subtitle" id="micStateText">Checking mic&hellip;</div>
      </div>
      <div style="font-size:11.5px; color:var(--text-soft); margin-bottom:8px; line-height:1.45;">
        Coconut counts <b>loud bursts</b> while standing still. Clap, or shout each syllable with a short pause:
        <b>BACK-PACK</b> (2) &rarr; <span id="micMap2">pack</span>, &nbsp;<b>WALK-WALK-WALK</b> (3) &rarr; <span id="micMap3">walk</span>, &nbsp;<b>HEY-CO-CO-NUT</b> (4) &rarr; <span id="micMap4">party</span>.
        Then stay quiet for a moment.
      </div>
      <div style="display:flex; align-items:center; gap:8px; margin-bottom:6px;">
        <span style="font-size:10.5px; color:var(--text-muted); width:40px;">Level</span>
        <div style="flex:1; background:#191614; border-radius:999px; height:12px; overflow:hidden; position:relative; border:1px solid rgba(255,235,215,0.15);">
          <div id="micLevelBar" style="width:0%; height:100%; background:linear-gradient(90deg, #a855f7, #f472b6); transition:width 0.1s;"></div>
          <div id="micThreshMark" title="burst threshold" style="position:absolute; top:0; bottom:0; width:2px; background:#fbbf24; left:60%;"></div>
        </div>
        <span id="micLevelText" style="font-size:10.5px; font-family:monospace; width:60px; text-align:right;">-- dB</span>
      </div>
      <div style="display:grid; grid-template-columns: 1fr 1fr; gap:8px; align-items:center;">
        <button class="btn-secondary" id="micToggleBtn" onclick="toggleSoundCommands()" style="font-size:11px; padding:8px 4px;">🎤 Sound commands: &hellip;</button>
        <div id="micBurstText" style="font-size:11.5px; font-family:monospace; text-align:center; color:var(--text-soft);">bursts: 0</div>
      </div>
      <div id="micLastText" style="font-size:10.5px; color:var(--text-muted); margin-top:6px; text-align:center;">No sound command yet</div>
    </div>

    <!-- Behavior Macro Recorder & Replay Card -->
    <div class="cozy-card" style="border-color:rgba(244,63,94,0.4);">
      <div class="card-header">
        <div class="card-title">🔴 Record &amp; Mimic Behavior</div>
        <div class="card-subtitle" id="recStatusBadge">0 steps saved</div>
      </div>
      <div style="font-size:11.5px; color:var(--text-soft); margin-bottom:10px; line-height:1.45;">
        Tap <b>🔴 Record</b>, then drive <b>Left / Right / Fwd / Rest / Wave</b> (with exact timing!) or pose legs in Studio &amp; tap <b>📸 Snapshot Pose</b>. Tap <b>▶️ Replay</b> and the robot mimics your exact sequence!
      </div>
      <div style="display:grid; grid-template-columns: 1fr 1fr; gap:8px; margin-bottom:8px;">
        <button class="btn-warm" id="recToggleBtn" onclick="toggleBehaviorRecord()" style="margin:0; font-size:12px; padding:10px 8px; background:linear-gradient(135deg, #f43f5e, #e11d48); color:#fff;">
          🔴 Start Recording
        </button>
        <button class="btn-warm" id="recPlayBtn" onclick="toggleBehaviorPlay()" style="margin:0; font-size:12px; padding:10px 8px; background:linear-gradient(135deg, #10b981, #059669); color:#fff;">
          ▶️ Replay Macro
        </button>
      </div>
      <div style="display:grid; grid-template-columns: 2fr 1fr 1fr; gap:6px; margin-bottom:8px;">
        <button class="btn-secondary" onclick="captureLegKeyframe()" style="font-size:11px; padding:7px 4px;" title="Saves current 8 joint angles as a smooth 50Hz cosine-eased keyframe!">
          📸 Snapshot Leg Pose
        </button>
        <button class="btn-secondary" onclick="undoBehaviorStep()" style="font-size:11px; padding:7px 4px;">
          ↩️ Undo
        </button>
        <button class="btn-secondary" onclick="clearBehaviorSteps()" style="font-size:11px; padding:7px 4px;">
          🗑️ Clear
        </button>
      </div>
      <div id="recTimelineBox" style="background:#191614; border:1px dashed rgba(255,235,215,0.18); border-radius:8px; padding:8px; font-size:11px; font-family:monospace; color:var(--text-soft); min-height:32px;">
        Tap 🔴 Start Recording, then drive or trigger any pose!
      </div>
    </div>
  </main>

  <!-- ================= TAB 2: POSES CATALOG ================= -->
  <main id="tab-poses" class="tab-content">
    <div class="cozy-card">
      <div class="card-header">
        <div class="card-title">Poses &amp; Gaits</div>
        <div class="card-subtitle">Curated favorite moves + 3 new dynamic gaits</div>
      </div>

      <div class="pose-section-label">🌟 Core Poses &amp; Classics</div>
      <div class="pose-grid">
        <button class="btn-pose-card" onclick="pose('stand')">
          <span class="pose-icon">🧍</span>
          <span>Stand Up</span>
        </button>
        <button class="btn-pose-card" onclick="pose('rest')">
          <span class="pose-icon">💤</span>
          <span>Rest</span>
        </button>
        <button class="btn-pose-card" onclick="pose('pack')" style="border-color:rgba(167,139,250,0.45);">
          <span class="pose-icon">🎒</span>
          <span>Pack / Sleep</span>
        </button>
        <button class="btn-pose-card" onclick="pose('wave_left')">
          <span class="pose-icon">👋</span>
          <span>Wave Left</span>
        </button>
        <button class="btn-pose-card" onclick="pose('wave_right')">
          <span class="pose-icon">🤚</span>
          <span>Wave Right</span>
        </button>
        <button class="btn-pose-card" onclick="pose('swim')">
          <span class="pose-icon">🏊</span>
          <span>Swim</span>
        </button>
        <button class="btn-pose-card" onclick="pose('crab')">
          <span class="pose-icon">🦀</span>
          <span>Crab Walk</span>
        </button>
        <!-- Commented out to keep UI clean (can re-enable anytime):
        <button class="btn-pose-card" onclick="pose('dance')">
          <span class="pose-icon">💃</span>
          <span>Dance</span>
        </button>
        <button class="btn-pose-card" onclick="pose('cute')">
          <span class="pose-icon">🧸</span>
          <span>Cute</span>
        </button>
        <button class="btn-pose-card" onclick="pose('bow')">
          <span class="pose-icon">🐾</span>
          <span>Bow</span>
        </button>
        <button class="btn-pose-card" onclick="pose('point')">
          <span class="pose-icon">👉</span>
          <span>Point</span>
        </button>
        <button class="btn-pose-card" onclick="pose('pushup')">
          <span class="pose-icon">💪</span>
          <span>Pushup</span>
        </button>
        <button class="btn-pose-card" onclick="pose('worm')">
          <span class="pose-icon">🌀</span>
          <span>Worm</span>
        </button>
        <button class="btn-pose-card" onclick="pose('shake')">
          <span class="pose-icon">📳</span>
          <span>Shake</span>
        </button>
        <button class="btn-pose-card" onclick="pose('shrug')">
          <span class="pose-icon">🤷</span>
          <span>Shrug</span>
        </button>
        <button class="btn-pose-card" onclick="pose('freaky')">
          <span class="pose-icon">⚡</span>
          <span>Freaky</span>
        </button>
        <button class="btn-pose-card" onclick="pose('dead')">
          <span class="pose-icon">💀</span>
          <span>Play Dead</span>
        </button>
        -->
      </div>

      <div class="pose-section-label" style="margin-top:16px;">🌊 50Hz Sinusoidal CPG &amp; Center Spins</div>
      <div class="pose-grid">
        <!-- Commented out:
        <button class="btn-pose-card" onclick="pose('lion')">
          <span class="pose-icon">🦁</span>
          <span>Lion Hunt Sprint</span>
        </button>
        -->
        <button class="btn-pose-card" onclick="pose('cpg_trot')">
          <span class="pose-icon">🌊</span>
          <span>Smooth CPG Trot</span>
        </button>
        <button class="btn-pose-card" onclick="pose('spin_left')">
          <span class="pose-icon">🔄</span>
          <span>Center Spin L</span>
        </button>
        <button class="btn-pose-card" onclick="pose('spin_right')">
          <span class="pose-icon">🔃</span>
          <span>Center Spin R</span>
        </button>
        <button class="btn-pose-card" onclick="pose('vortex')">
          <span class="pose-icon">🌪️</span>
          <span>Vortex Spin</span>
        </button>
        <button class="btn-pose-card" onclick="pose('imu_balance')">
          <span class="pose-icon">⚖️</span>
          <span>MPU6050 Balance</span>
        </button>
      </div>

      <div class="pose-section-label" style="margin-top:16px;">🔥 NEW: Ultra-Dynamic 50Hz Fun Gaits</div>
      <div class="pose-grid">
        <button class="btn-pose-card" onclick="pose('figure8')" style="border-color:rgba(56,189,248,0.45);">
          <span class="pose-icon">♾️</span>
          <span>Figure-8 Drift</span>
        </button>
        <button class="btn-pose-card" onclick="pose('boxing')" style="border-color:rgba(244,63,94,0.45);">
          <span class="pose-icon">🥊</span>
          <span>Shadow Boxer</span>
        </button>
        <button class="btn-pose-card" onclick="pose('stomp')" style="border-color:rgba(16,185,129,0.45);">
          <span class="pose-icon">🦖</span>
          <span>Dino Stomp</span>
        </button>
        <button class="btn-pose-card" onclick="pose('drunk')" style="border-color:rgba(251,146,60,0.45);">
          <span class="pose-icon">🥴</span>
          <span>Drunk Walk</span>
        </button>
      </div>

      <div class="pose-section-label" style="margin-top:16px;">🎉 Coconut Party &amp; New Grooves</div>
      <div class="pose-grid">
        <button class="btn-pose-card" onclick="pose('party')" style="border-color:rgba(236,72,153,0.5);">
          <span class="pose-icon">🥥</span>
          <span>Coconut Party</span>
        </button>
        <button class="btn-pose-card" onclick="pose('sprinkler')" style="border-color:rgba(56,189,248,0.45);">
          <span class="pose-icon">🚿</span>
          <span>Sprinkler</span>
        </button>
        <button class="btn-pose-card" onclick="pose('salsa')" style="border-color:rgba(244,63,94,0.45);">
          <span class="pose-icon">💃</span>
          <span>Salsa</span>
        </button>
        <button class="btn-pose-card" onclick="pose('army_crawl')" style="border-color:rgba(132,204,22,0.45);">
          <span class="pose-icon">🪖</span>
          <span>Army Crawl</span>
        </button>
        <button class="btn-pose-card" onclick="pose('ripple')" style="border-color:rgba(14,165,233,0.45);">
          <span class="pose-icon">🐛</span>
          <span>Ripple Wave</span>
        </button>
        <button class="btn-pose-card" onclick="pose('tiptoe')" style="border-color:rgba(251,191,36,0.45);">
          <span class="pose-icon">🩰</span>
          <span>Tiptoe Sneak</span>
        </button>
        <button class="btn-pose-card" onclick="pose('limp')" style="border-color:rgba(167,139,250,0.45);">
          <span class="pose-icon">🩹</span>
          <span>Puppy Limp</span>
        </button>
        <button class="btn-pose-card" onclick="pose('zombie')" style="border-color:rgba(34,197,94,0.45);">
          <span class="pose-icon">🧟</span>
          <span>Zombie Lurch</span>
        </button>
      </div>

      <div class="pose-section-label" style="margin-top:16px;">🤖 Quadruped Gaits &amp; Dynamic Moves</div>
      <div class="pose-grid">
        <button class="btn-pose-card" onclick="pose('bound')">
          <span class="pose-icon">🦌</span>
          <span>Bound Gallop</span>
        </button>
        <button class="btn-pose-card" onclick="pose('pace')">
          <span class="pose-icon">🐪</span>
          <span>Pace Walk</span>
        </button>
        <button class="btn-pose-card" onclick="pose('balance')">
          <span class="pose-icon">🧭</span>
          <span>3D Gimbal Roll</span>
        </button>
        <button class="btn-pose-card" onclick="pose('bounce')">
          <span class="pose-icon">🦘</span>
          <span>Pronk Hop</span>
        </button>
        <button class="btn-pose-card" onclick="pose('twist')">
          <span class="pose-icon">🌀</span>
          <span>Body Twist</span>
        </button>
        <!-- Commented out to keep UI focused:
        <button class="btn-pose-card" onclick="pose('trot')">
          <span class="pose-icon">🐎</span>
          <span>Diagonal Trot</span>
        </button>
        <button class="btn-pose-card" onclick="pose('crawl')">
          <span class="pose-icon">🦎</span>
          <span>Terrain Crawl</span>
        </button>
        <button class="btn-pose-card" onclick="pose('strafe_left')">
          <span class="pose-icon">⬅️</span>
          <span>Strafe Left</span>
        </button>
        <button class="btn-pose-card" onclick="pose('strafe_right')">
          <span class="pose-icon">➡️</span>
          <span>Strafe Right</span>
        </button>
        <button class="btn-pose-card" onclick="pose('moonwalk')">
          <span class="pose-icon">🕺</span>
          <span>Moonwalk</span>
        </button>
        <button class="btn-pose-card" onclick="pose('prowl')">
          <span class="pose-icon">🐆</span>
          <span>Prowl Sneak</span>
        </button>
        <button class="btn-pose-card" onclick="pose('wiggle')">
          <span class="pose-icon">🐕</span>
          <span>Tail Wiggle</span>
        </button>
        <button class="btn-pose-card" onclick="pose('jump')">
          <span class="pose-icon">🚀</span>
          <span>Explosive Jump!</span>
        </button>
        -->
      </div>
    </div>
  </main>

  <!-- ================= TAB 3: FACIAL EXPRESSIONS (Commented out for now - no OLED screen) =================
  <main id="tab-faces" class="tab-content">
    <div class="cozy-card">
      <div class="card-header">
        <div class="card-title">OLED Expressions</div>
        <div class="card-subtitle">Live screen emotions</div>
      </div>

      <div class="face-grid">
        <button class="btn-face-card" onclick="setRobotFace('happy')">
          <span class="face-icon">😊</span>
          <span>Happy</span>
        </button>
        <button class="btn-face-card" onclick="setRobotFace('love')">
          <span class="face-icon">❤️</span>
          <span>In Love</span>
        </button>
        <button class="btn-face-card" onclick="setRobotFace('sleepy')">
          <span class="face-icon">😴</span>
          <span>Sleepy</span>
        </button>
        <button class="btn-face-card" onclick="setRobotFace('cute')">
          <span class="face-icon">🥺</span>
          <span>Pleading</span>
        </button>
        <button class="btn-face-card" onclick="setRobotFace('surprised')">
          <span class="face-icon">😲</span>
          <span>Surprised</span>
        </button>
        <button class="btn-face-card" onclick="setRobotFace('thinking')">
          <span class="face-icon">🤔</span>
          <span>Thinking</span>
        </button>
        <button class="btn-face-card" onclick="setRobotFace('excited')">
          <span class="face-icon">🤩</span>
          <span>Excited</span>
        </button>
        <button class="btn-face-card" onclick="setRobotFace('confused')">
          <span class="face-icon">🧐</span>
          <span>Confused</span>
        </button>
        <button class="btn-face-card" onclick="setRobotFace('angry')">
          <span class="face-icon">😤</span>
          <span>Feisty</span>
        </button>
        <button class="btn-face-card" onclick="setRobotFace('talk_happy')">
          <span class="face-icon">💬</span>
          <span>Chatty</span>
        </button>
        <button class="btn-face-card" onclick="setRobotFace('idle_blink')">
          <span class="face-icon">😉</span>
          <span>Blink</span>
        </button>
        <button class="btn-face-card" onclick="setRobotFace('default')">
          <span class="face-icon">🤖</span>
          <span>Default</span>
        </button>
      </div>
    </div>
  </main>
  -->

  <!-- ================= TAB 3.2: PID & IMU NOISE FILTER LAB ================= -->
  <main id="tab-brain" class="tab-content">

    <!-- Talk to the robot with the PHONE's microphone (keyboard dictation) or by typing -->
    <div class="cozy-card" style="border-color:rgba(52,211,153,0.5);">
      <div class="card-header">
        <div class="card-title">🗣️ Talk to Coconut (phone mic)</div>
        <div class="card-subtitle">works without the robot's mic</div>
      </div>
      <div style="font-size:11.5px; color:var(--text-soft); margin-bottom:8px; line-height:1.45;">
        Tap the box, then tap the <b>🎤 microphone key on your phone's keyboard</b> and speak:
        <i>"hey coconut"</i>, <i>"walk"</i>, <i>"backpack"</i>, <i>"come here"</i>, <i>"stop"</i>&hellip; You can also just type. Words are sent about a second after you stop talking.
      </div>
      <div style="display:flex; gap:6px; margin-bottom:8px;">
        <input type="text" id="sayInput" placeholder="Tap here, then 🎤 on the keyboard…" autocomplete="off" autocapitalize="off" autocorrect="off" spellcheck="false" enterkeyhint="send"
               oninput="onSayInput()" onkeydown="onSayKey(event)"
               style="flex:1; font-size:15px; padding:11px 10px; border-radius:10px; background:#191614; color:var(--text-primary); border:1px solid var(--content-color); min-width:0;">
        <button class="btn-warm" onclick="saySendNow()" style="margin:0; width:auto; padding:10px 14px; font-size:13px;">Send</button>
      </div>
      <button class="btn-secondary" id="handsFreeBtn" onclick="toggleHandsFree()" style="display:none; font-size:11.5px; padding:8px 4px; margin-bottom:8px; width:100%;">🎙️ Hands-free listening: OFF</button>
      <div style="display:flex; flex-wrap:wrap; gap:6px; margin-bottom:8px;">
        <button class="btn-secondary" onclick="sendSay('hey coconut')" style="font-size:11px; padding:6px 9px; width:auto;">hey coconut</button>
        <button class="btn-secondary" onclick="sendSay('walk')" style="font-size:11px; padding:6px 9px; width:auto;">walk</button>
        <button class="btn-secondary" onclick="sendSay('backpack')" style="font-size:11px; padding:6px 9px; width:auto;">backpack</button>
        <button class="btn-secondary" onclick="sendSay('come here')" style="font-size:11px; padding:6px 9px; width:auto;">come here</button>
        <button class="btn-secondary" onclick="sendSay('dance to the music')" style="font-size:11px; padding:6px 9px; width:auto;">dance to the music</button>
        <button class="btn-secondary" onclick="sendSay('stop')" style="font-size:11px; padding:6px 9px; width:auto; border-color:rgba(244,63,94,0.6);">stop</button>
      </div>
      <div id="sayLog" style="background:#191614; border:1px dashed rgba(255,235,215,0.18); border-radius:8px; padding:8px; font-size:11.5px; font-family:monospace; color:var(--text-soft); min-height:54px; max-height:130px; overflow-y:auto;">
        Say or type something&hellip;
      </div>
    </div>

    <!-- Teach words to the ROBOT's own microphone -->
    <div class="cozy-card" style="border-color:rgba(168,85,247,0.5);">
      <div class="card-header">
        <div class="card-title">🎓 Teach Words (robot mic)</div>
        <div class="card-subtitle" id="voiceStateText">Checking&hellip;</div>
      </div>
      <div style="font-size:11.5px; color:var(--text-soft); margin-bottom:8px; line-height:1.45;">
        Coconut learns <b>your voice</b>. Tap <b>Teach</b>, wait for the thinking face, say the word once from about half a metre. Do it <b>3 times</b> per word. After that just say the word while the robot stands still.
      </div>
      <div id="voiceSlots" style="display:flex; flex-direction:column; gap:6px; margin-bottom:8px;"></div>
      <div style="font-size:11px; color:var(--text-soft); margin-bottom:2px;">
        Match limit: <b><span id="voiceStrictVal">46</span></b> &nbsp;<span style="color:var(--text-muted);">(lower = stricter. Raise it if correct words get rejected, lower it if wrong sounds trigger commands.)</span>
      </div>
      <input type="range" id="voiceStrictSlider" min="25" max="80" value="46" style="width:100%; margin-bottom:8px;"
             oninput="document.getElementById('voiceStrictVal').textContent=this.value" onchange="fetch('/api/voice?strict=' + this.value).catch(() => {})">
      <div id="voiceEventBox" style="background:#191614; border:1px dashed rgba(255,235,215,0.18); border-radius:8px; padding:8px; font-size:11px; font-family:monospace; color:var(--text-soft); min-height:28px;">
        Nothing heard yet
      </div>
    </div>

    <!-- Crazy modes -->
    <div class="cozy-card" style="border-color:rgba(251,146,60,0.5);">
      <div class="card-header">
        <div class="card-title">🤪 Crazy Modes</div>
        <div class="card-subtitle" id="brainStateText">&nbsp;</div>
      </div>
      <div style="display:grid; grid-template-columns: 1fr 1fr; gap:8px; margin-bottom:8px;">
        <button class="btn-warm" id="aliveBtn" onclick="toggleAlive()" style="margin:0; font-size:12px; padding:11px 6px; grid-column: span 2;">🐶 Alive Mode: OFF</button>
        <button class="btn-quick" onclick="pose('beat')" style="border-color:rgba(236,72,153,0.5);">
          <span class="emoji">🎵</span><span>Beat Dance</span>
        </button>
        <button class="btn-quick" onclick="pose('echo')" style="border-color:rgba(56,189,248,0.5);">
          <span class="emoji">👏</span><span>Rhythm Echo</span>
        </button>
      </div>
      <button class="btn-secondary" onclick="stop()" style="font-size:11.5px; padding:8px 4px; width:100%; margin-bottom:8px; border-color:rgba(244,63,94,0.6);">🛑 Stop</button>
      <div style="font-size:11px; color:var(--text-soft); line-height:1.5;">
        <b>🐶 Alive:</b> reacts on its own. Pick it up, spin it, clap, or leave it alone and watch.<br>
        <b>🎵 Beat Dance:</b> play music with a clear beat nearby. It listens 4 s, then dances on the beat. <span id="beatText" style="color:var(--text-muted);"></span><br>
        <b>👏 Rhythm Echo:</b> clap a rhythm, stay quiet a second, and it stomps the rhythm back. <span id="echoText" style="color:var(--text-muted);"></span>
      </div>
    </div>
  </main>

  <main id="tab-pid" class="tab-content">
    <!-- 1. Control & Zero Calibration Card -->
    <div class="cozy-card">
      <div class="card-header">
        <div class="card-title">⚖️ Self-Balancing &amp; Calibration</div>
        <div class="card-subtitle" id="imuConnBadge">MPU6050: Checking&hellip;</div>
      </div>

      <div style="display:grid; grid-template-columns: 1fr 1fr; gap:10px; margin-bottom:8px;">
        <button class="btn-warm" id="pidStartStopBtn" onclick="togglePidBalance()" style="margin:0; font-size:12px;">
          ▶️ 4-Leg PID Balance
        </button>
        <button class="btn-warm" id="threeLegBtn" onclick="toggleAdvImuMode('imu_3leg','🦿 3-Leg Tripod Balance (L3 Off)')" style="margin:0; font-size:12px; background:linear-gradient(135deg, #38bdf8, #0284c7); color:#fff;">
          🦿 3-Leg Balance (L3 Off)
        </button>
      </div>
      <div style="display:grid; grid-template-columns: 1fr 1fr; gap:8px; margin-bottom:8px;">
        <button class="btn-secondary" onclick="calibrateImuNow()" style="border-color:var(--content-color); color:var(--content-color); font-weight:700; font-size:11.5px; padding:8px;">
          🎯 Calibrate Zero (0&deg;)
        </button>
        <button class="btn-secondary" onclick="resetPidIntegral()" style="width:100%; font-size:11.5px; padding:8px;">
          🧹 Reset I-Term (0)
        </button>
      </div>
      <div style="display:grid; grid-template-columns: 1fr 1fr; gap:8px; margin-bottom:8px;">
        <button class="btn-warm" id="climbModeBtn" onclick="toggleClimbMode()" style="margin:0; font-size:11.5px; padding:9px 8px; background:linear-gradient(135deg, #10b981, #059669); color:#fff;">
          ⛰️ IMU Slope Climber
        </button>
        <button class="btn-secondary" id="rlModeBtn" onclick="toggleAdvImuMode('imu_rl','🧠 RL Auto-Gait Trainer')" style="font-size:11.5px; padding:9px 6px; border-color:#a78bfa; color:#a78bfa; font-weight:700;">
          🧠 RL Auto-Gait Trainer
        </button>
      </div>
      <div id="rlStatusBanner" style="font-size:11px; color:#a78bfa; margin-top:8px; font-family:monospace; text-align:center;">
        RL Q-Learning: Ep #0 &bull; Try Action #1 &bull; Best: #1
      </div>
      <!-- Closed-Loop Self-Righting Diagnostic & 4-Primitive Tester -->
      <div style="margin-top:10px; padding:9px; background:#191614; border-radius:10px; border:1px solid rgba(251,146,60,0.3);">
        <div style="display:flex; justify-content:space-between; align-items:center; margin-bottom:6px;">
          <span style="font-size:11.5px; font-weight:700; color:#fb923c;">🔬 Closed-Loop Self-Righting Tester</span>
          <span id="srTiltBadge" style="font-family:monospace; font-size:11px; color:#38bdf8;">Tilt: 0.0&deg; (0&deg;=Up, 90&deg;=Side, 180&deg;=Inv)</span>
        </div>
        <div id="srReportBanner" style="font-family:monospace; font-size:10.5px; color:var(--text-soft); background:#12100e; padding:6px 8px; border-radius:6px; margin-bottom:7px;">
          Ready &bull; Lay Sesame on its side &amp; test P1&ndash;P4 or Auto-Probe!
        </div>
        <div style="display:grid; grid-template-columns: repeat(4, 1fr); gap:5px;">
          <button class="btn-secondary" onclick="pose('sr_1')" style="font-size:10.5px; padding:6px 2px;" title="Locks Left Hips parallel to spine (0/180), sweeps Left Feet">P1: L-Foot</button>
          <button class="btn-secondary" onclick="pose('sr_2')" style="font-size:10.5px; padding:6px 2px;" title="Folds Left Feet over roof, snaps Left Hips (0/180 -> 90)">P2: L-Hip</button>
          <button class="btn-secondary" onclick="pose('sr_3')" style="font-size:10.5px; padding:6px 2px;" title="Locks Right Hips parallel to spine (180/0), sweeps Right Feet">P3: R-Foot</button>
          <button class="btn-secondary" onclick="pose('sr_4')" style="font-size:10.5px; padding:6px 2px;" title="Folds Right Feet over roof, snaps Right Hips (180/0 -> 90)">P4: R-Hip</button>
        </div>
      </div>
    </div>

    <!-- 1.5 NEW: Live IMU Noise Reduction & Sensor-Fusion Oscilloscope Lab -->
    <div class="cozy-card" style="border-color:rgba(56,189,248,0.45);">
      <div class="card-header">
        <div class="card-title">🔬 Live IMU Noise &amp; Sensor-Fusion Lab</div>
        <div class="card-subtitle">Raw Accel vs. Gyro+Accel Fusion</div>
      </div>

      <div style="font-size:11.5px; color:var(--text-soft); margin-bottom:10px; line-height:1.45;">
        Watch why raw accelerometer angles (<b style="color:#f43f5e;">Red</b>) spike wildly from footstep vibrations while the <b>Complementary Filter + Hardware DLPF</b> (<b style="color:#10b981;">Green Pitch</b> / <b style="color:#38bdf8;">Blue Roll</b>) stays rock-steady!
      </div>

      <div style="display:grid; grid-template-columns: repeat(3, 1fr); gap:6px; margin-bottom:8px; font-family:monospace; font-size:11px; text-align:center;">
        <div style="background:#191614; padding:7px 4px; border-radius:8px; border:1px solid rgba(244,63,94,0.3);">
          <div style="color:var(--text-muted); font-size:9.5px;">RAW ACCEL PITCH</div>
          <div id="valRawPitch" style="font-size:13.5px; font-weight:700; color:#f43f5e;">0.0&deg;</div>
        </div>
        <div style="background:#191614; padding:7px 4px; border-radius:8px; border:1px solid rgba(16,185,129,0.3);">
          <div style="color:var(--text-muted); font-size:9.5px;">FUSED PITCH</div>
          <div id="valFusedPitch" style="font-size:13.5px; font-weight:700; color:#10b981;">0.0&deg;</div>
        </div>
        <div style="background:#191614; padding:7px 4px; border-radius:8px; border:1px solid rgba(56,189,248,0.3);">
          <div style="color:var(--text-muted); font-size:9.5px;">FUSED ROLL</div>
          <div id="valFusedRoll" style="font-size:13.5px; font-weight:700; color:#38bdf8;">0.0&deg;</div>
        </div>
      </div>

      <canvas id="imuNoiseChart" width="320" height="105" style="width:100%; height:105px; background:#141210; border-radius:8px; border:1px solid rgba(255,235,215,0.12); display:block;"></canvas>
      <div style="display:flex; justify-content:space-between; font-size:10px; color:var(--text-muted); margin-top:4px; margin-bottom:10px;">
        <span style="color:#f43f5e;">&#9632; Raw Accel Pitch (Noisy)</span>
        <span style="color:#10b981;">&#9632; Fused Pitch (&alpha;)</span>
        <span style="color:#38bdf8;">&#9632; Fused Roll (&alpha;)</span>
      </div>

      <div class="motor-slider-item">
        <div class="motor-slider-header">
          <span class="motor-name">1. MPU6050 Hardware Low-Pass Filter (Reg 0x1A)</span>
          <span class="motor-val" id="dlpfLabel">10 Hz (Walk)</span>
        </div>
        <select id="dlpfSelect" onchange="updateImuFilterSettings()" style="font-size:11.5px; padding:7px; border-radius:8px; background:#191614; color:var(--text-primary); border:1px solid rgba(255,235,215,0.2); width:100%;">
          <option value="0">0 &bull; 260 Hz (Raw Silicon &mdash; Very Noisy!)</option>
          <option value="2">2 &bull; 94 Hz (Light Filtering)</option>
          <option value="3">3 &bull; 44 Hz (Medium Filtering)</option>
          <option value="4">4 &bull; 21 Hz (Balanced)</option>
          <option value="5" selected>5 &bull; 10 Hz (Recommended for Walking!)</option>
          <option value="6">6 &bull; 5 Hz (Maximum Hardware Smoothing)</option>
        </select>
      </div>

      <div class="motor-slider-item" style="margin-top:8px;">
        <div class="motor-slider-header">
          <span class="motor-name">2. Complementary Filter Gyro Weight (&alpha;)</span>
          <span class="motor-val" id="alphaVal">0.92</span>
        </div>
        <input type="range" id="alphaSlider" min="0.00" max="0.98" step="0.02" value="0.92" oninput="updateImuFilterSettings()">
      </div>
      <div style="font-size:10.5px; color:var(--text-muted); margin-top:4px; line-height:1.4;">
        💡 <b>Try this:</b> Slide <b>&alpha; = 0.00</b> &amp; <b>DLPF = 260 Hz</b> and tap the robot&mdash;watch the green line shake like the red line! Then set <b>&alpha; = 0.92</b> &amp; <b>DLPF = 10 Hz</b> to see Gyro+Accel fusion kill the noise!
      </div>
    </div>

    <!-- 1.8 PID Straight-Line Walking (Gyro Yaw Heading Lock + Left/Right Stride Diff) -->
    <div class="cozy-card" style="border-color:rgba(16,185,129,0.4);">
      <div class="card-header">
        <div class="card-title">🧭 PID Straight-Line Walk (Yaw Lock)</div>
        <div class="card-subtitle" id="walkPidBadge">Target Heading: 0.0&deg;</div>
      </div>

      <div style="font-size:11.5px; color:var(--text-soft); margin-bottom:10px; line-height:1.45;">
        Auto-tares gyro thermal drift on start, keeps both sides walking forward (<b>68%&ndash;130%</b> stride clamp so it never pivots in a circle), and auto-corrects steering sign!
      </div>

      <div style="display:grid; grid-template-columns: repeat(3, 1fr); gap:6px; margin-bottom:10px; font-family:monospace; font-size:11px; text-align:center;">
        <div style="background:#191614; padding:7px 4px; border-radius:8px; border:1px solid rgba(255,235,215,0.1);">
          <div style="color:var(--text-muted); font-size:9.5px;">HEADING &psi;</div>
          <div id="valYaw" style="font-size:13.5px; font-weight:700; color:#f59e0b;">0.0&deg;</div>
        </div>
        <div style="background:#191614; padding:7px 4px; border-radius:8px; border:1px solid rgba(255,235,215,0.1);">
          <div style="color:var(--text-muted); font-size:9.5px;">LEFT STRIDE</div>
          <div id="valLeftScale" style="font-size:13.5px; font-weight:700; color:#38bdf8;">100%</div>
        </div>
        <div style="background:#191614; padding:7px 4px; border-radius:8px; border:1px solid rgba(255,235,215,0.1);">
          <div style="color:var(--text-muted); font-size:9.5px;">RIGHT STRIDE</div>
          <div id="valRightScale" style="font-size:13.5px; font-weight:700; color:#10b981;">100%</div>
        </div>
      </div>

      <div style="display:grid; grid-template-columns: 1fr 1fr; gap:8px; margin-bottom:10px;">
        <button class="btn-warm" id="walkRefBtn" onclick="toggleWalkPid(false)" style="margin:0; font-size:12px; padding:11px 8px;">
          ✨ 1. Reference Walk
        </button>
        <button class="btn-secondary" id="walkDiyBtn" onclick="toggleWalkPid(true)" style="margin:0; font-size:12px; padding:11px 8px; border-color:#10b981; color:#10b981; font-weight:700;">
          🛠️ 2. My DIY Walk
        </button>
      </div>

      <div class="pose-section-label" style="margin-top:2px;">🛠️ Your DIY Straight-Walk Yaw PID Sliders</div>

      <div class="motor-slider-item" style="margin-top:8px;">
        <div class="motor-slider-header">
          <span class="motor-name">Step 1: L/R Stride Trim (Manual Drift Bias)</span>
          <span class="motor-val" id="walkTrimVal">0.00</span>
        </div>
        <input type="range" id="walkTrimSlider" min="-0.40" max="0.40" step="0.02" value="0.00" oninput="updateWalkSliders()">
      </div>

      <div class="motor-slider-item">
        <div class="motor-slider-header">
          <span class="motor-name">Step 2: My Walk Kp &bull; Heading Correction</span>
          <span class="motor-val" id="walkKpVal">0.000</span>
        </div>
        <input type="range" id="walkKpSlider" min="0" max="0.150" step="0.005" value="0.000" oninput="updateWalkSliders()">
      </div>

      <div class="motor-slider-item">
        <div class="motor-slider-header">
          <span class="motor-name">Step 3: My Walk Kd &bull; Anti-Snaking Damper</span>
          <span class="motor-val" id="walkKdVal">0.000</span>
        </div>
        <input type="range" id="walkKdSlider" min="0" max="0.080" step="0.002" value="0.000" oninput="updateWalkSliders()">
      </div>

      <div class="motor-slider-item">
        <div class="motor-slider-header">
          <span class="motor-name">Step 4: My Walk Ki &bull; Long-Term Drift Memory</span>
          <span class="motor-val" id="walkKiVal">0.000</span>
        </div>
        <input type="range" id="walkKiSlider" min="0" max="0.025" step="0.001" value="0.000" oninput="updateWalkSliders()">
      </div>

      <div style="display:grid; grid-template-columns: 1fr 1fr 1fr; gap:6px; margin-top:8px;">
        <button class="btn-secondary" onclick="applyWalkPreset(0.000, 0.000, 0.000, 'Walk DIY Zeroed')" style="font-size:10.5px; padding:7px 4px;">
          🔄 Zero (0,0,0)
        </button>
        <button class="btn-secondary" onclick="applyWalkPreset(0.025, 0.002, 0.012, 'Loaded Walk Reference')" style="font-size:10.5px; padding:7px 4px;">
          💡 Peek Hint
        </button>
        <button class="btn-secondary" id="flipSteerBtn" onclick="flipWalkSteerSign()" style="font-size:10.5px; padding:7px 4px;">
          🔁 Dir: +1
        </button>
      </div>
    </div>

    <!-- 2. Live Telemetry & PID Oscilloscope Card -->
    <div class="cozy-card">
      <div class="card-header">
        <div class="card-title">📈 Live PID Telemetry</div>
        <div class="card-subtitle">u(t) = P + I + D</div>
      </div>

      <div style="display:grid; grid-template-columns: repeat(3, 1fr); gap:6px; margin-bottom:10px; font-family:monospace; font-size:11.5px; text-align:center;">
        <div style="background:#191614; padding:8px 4px; border-radius:8px; border:1px solid rgba(255,235,215,0.1);">
          <div style="color:var(--text-muted); font-size:10px;">PITCH e(t)</div>
          <div id="valPitch" style="font-size:14px; font-weight:700; color:#f59e0b;">0.0&deg;</div>
        </div>
        <div style="background:#191614; padding:8px 4px; border-radius:8px; border:1px solid rgba(255,235,215,0.1);">
          <div style="color:var(--text-muted); font-size:10px;">ROLL e(t)</div>
          <div id="valRoll" style="font-size:14px; font-weight:700; color:#38bdf8;">0.0&deg;</div>
        </div>
        <div style="background:#191614; padding:8px 4px; border-radius:8px; border:1px solid rgba(255,235,215,0.1);">
          <div style="color:var(--text-muted); font-size:10px;">OUTPUT u(t)</div>
          <div id="valPidOut" style="font-size:14px; font-weight:700; color:#10b981;">0.0&deg;</div>
        </div>
      </div>

      <div style="display:grid; grid-template-columns: repeat(3, 1fr); gap:6px; margin-bottom:10px; font-family:monospace; font-size:11px; text-align:center;">
        <div style="background:#191614; padding:6px 4px; border-radius:8px;">
          <span style="color:var(--text-muted);">P:</span> <b id="valPTerm" style="color:#fb923c;">0.0</b>
        </div>
        <div style="background:#191614; padding:6px 4px; border-radius:8px;">
          <span style="color:var(--text-muted);">I:</span> <b id="valITerm" style="color:#a78bfa;">0.0</b>
        </div>
        <div style="background:#191614; padding:6px 4px; border-radius:8px;">
          <span style="color:var(--text-muted);">D:</span> <b id="valDTerm" style="color:#38bdf8;">0.0</b>
        </div>
      </div>

      <canvas id="pidChart" width="320" height="90" style="width:100%; height:90px; background:#141210; border-radius:8px; border:1px solid rgba(255,235,215,0.12); display:block;"></canvas>
      <div style="display:flex; justify-content:space-between; font-size:10px; color:var(--text-muted); margin-top:4px;">
        <span style="color:#f59e0b;">&#9632; Pitch Error e(t)</span>
        <span style="color:#10b981;">&#9632; PID Servo Correction u(t)</span>
      </div>
    </div>

    <!-- 3. Interactive PID Gain Tuner & Learning Presets -->
    <div class="cozy-card">
      <div class="card-header">
        <div class="card-title">🎛️ Live PID Gain Tuner</div>
        <div class="card-subtitle">Slide to feel each term!</div>
      </div>

      <div class="pose-section-label" style="margin-top:0;">1-Tap Learning Experiments</div>
      <div class="quick-actions-grid" style="margin-top:6px; margin-bottom:14px;">
        <button class="btn-quick" onclick="applyPidPreset(1.10, 0.00, 0.00, 2.5, 'Pure P (Oscillates!)')">
          <span>⚡ Pure P</span>
        </button>
        <button class="btn-quick" onclick="applyPidPreset(0.00, 0.10, 0.00, 2.5, 'Pure I (Smooth Memory)')">
          <span>🧠 Pure I</span>
        </button>
        <button class="btn-quick" onclick="applyPidPreset(0.65, 0.00, 0.35, 2.5, 'PD Damper')">
          <span>🛑 P + D</span>
        </button>
        <button class="btn-quick" onclick="applyPidPreset(0.35, 0.08, 0.12, 2.5, 'Tuned Full PID')">
          <span>✅ Full PID</span>
        </button>
      </div>

      <div class="motor-slider-item">
        <div class="motor-slider-header">
          <span class="motor-name">Kp &bull; Proportional (Spring Stiffness)</span>
          <span class="motor-val" id="kpVal">0.35</span>
        </div>
        <input type="range" id="kpSlider" min="0" max="2.0" step="0.05" value="0.35" oninput="updatePidSliders()">
      </div>

      <div class="motor-slider-item">
        <div class="motor-slider-header">
          <span class="motor-name">Ki &bull; Integral (Slope Memory)</span>
          <span class="motor-val" id="kiVal">0.08</span>
        </div>
        <input type="range" id="kiSlider" min="0" max="0.40" step="0.01" value="0.08" oninput="updatePidSliders()">
      </div>

      <div class="motor-slider-item">
        <div class="motor-slider-header">
          <span class="motor-name">Kd &bull; Derivative (Shock Absorber)</span>
          <span class="motor-val" id="kdVal">0.12</span>
        </div>
        <input type="range" id="kdSlider" min="0" max="1.0" step="0.02" value="0.12" oninput="updatePidSliders()">
      </div>

      <div class="motor-slider-item">
        <div class="motor-slider-header">
          <span class="motor-name">Deadband &bull; Flat Table Ignore Zone</span>
          <span class="motor-val" id="dbVal">2.5&deg;</span>
        </div>
        <input type="range" id="dbSlider" min="0.5" max="10.0" step="0.5" value="2.5" oninput="updatePidSliders()">
      </div>
    </div>

    <!-- 4. PID Interactive Study Guide -->
    <div class="cozy-card">
      <div class="card-header">
        <div class="card-title">📚 How PID Works on Sesame</div>
      </div>
      <div style="font-size:12px; color:var(--text-soft); line-height:1.55;">
        <p style="margin-bottom:8px;"><b style="color:#fb923c;">1. Proportional (P = Kp &times; e):</b> Reacts <i>immediately</i> to current tilt error. If <b>Kp</b> is too high alone, as soon as the legs level the body (e = 0&deg;), P drops to 0 and the legs bounce up and down!</p>
        <p style="margin-bottom:8px;"><b style="color:#a78bfa;">2. Integral (I = &Sigma; Ki &times; e):</b> Accumulates past error over time. When standing on a tilted ramp, <b>I</b> remembers how far the legs extended even after the body reaches 0&deg; level!</p>
        <p style="margin-bottom:8px;"><b style="color:#38bdf8;">3. Derivative (D = Kd &times; &Delta;e):</b> Measures how <i>fast</i> the tilt is changing and acts like a car shock absorber to stop overshoot and shaking.</p>
        <p style="margin-bottom:0;"><b style="color:#10b981;">4. Deadband (&plusmn;2.5&deg;):</b> Ignores tiny sensor noise when sitting on a flat table so servos stay completely quiet and cool.</p>
      </div>
    </div>
  </main>

  <!-- ================= TAB 3.5: FUN LAB (Commented out for now) =================
  <main id="tab-fun" class="tab-content">
    <div class="cozy-card">
      <div class="card-header">
        <div class="card-title">🕹️ 360&deg; Analog Thumbstick</div>
        <div class="card-subtitle">Push to outer edge for Turbo CPG!</div>
      </div>
      <div style="display:flex; flex-direction:column; align-items:center; gap:10px;">
        <div id="joyZone" style="width:190px; height:190px; border-radius:50%; background:radial-gradient(circle, #2a231e 45%, rgba(245,158,11,0.18) 100%); border:2px solid var(--content-color); position:relative; touch-action:none; box-shadow:inset 0 0 24px rgba(0,0,0,0.6), 0 0 16px var(--content-color-glow);">
          <div style="position:absolute; inset:28px; border-radius:50%; border:1px dashed rgba(255,235,215,0.22); pointer-events:none;"></div>
          <div id="joyKnob" style="width:58px; height:58px; border-radius:50%; background:linear-gradient(145deg, var(--content-color), var(--content-color-dark)); position:absolute; top:64px; left:64px; box-shadow:0 6px 16px rgba(0,0,0,0.5); display:flex; align-items:center; justify-content:center; font-size:20px; color:#111; font-weight:800; pointer-events:none;">🐾</div>
        </div>
        <div id="joyReadout" style="font-size:12px; font-weight:700; color:var(--content-color); font-family:monospace;">
          CENTER (STOP) &bull; Inner = Walk | Outer = Turbo Lion/Spin!
        </div>
      </div>
    </div>
  </main>
  -->

  <!-- ================= TAB 3.8: 50Hz ENDURANCE & CRASH-COUNTER TEST LAB ================= -->
  <main id="tab-test" class="tab-content">
    <!-- Card 1: Post-Reset Black-Box Report (Survives Brownout, WDT, & Reboot!) -->
    <div class="cozy-card" style="border-color:rgba(244,63,94,0.45);">
      <div class="card-header">
        <div class="card-title">📦 Last Boot / Reset Counter</div>
        <div class="card-subtitle" id="testResetReasonBadge">Reason: Checking&hellip;</div>
      </div>

      <div style="font-size:11.5px; color:var(--text-soft); margin-bottom:10px; line-height:1.45;">
        Saved in <b>__NOINIT_ATTR SRAM</b> (every 20ms step) + <b>NVS Flash</b> (every 1s). If the ESP32 resets during the 50Hz gait, reconnect and check the exact move count below!
      </div>

      <div style="background:#191614; border:1px solid rgba(244,63,94,0.35); border-radius:12px; padding:12px; text-align:center; margin-bottom:10px;">
        <div style="font-size:10.5px; color:var(--text-muted); letter-spacing:0.6px; font-weight:700;">MOVES / STEPS BEFORE LAST RESET</div>
        <div id="testLastBootSteps" style="font-size:32px; font-weight:800; color:#f43f5e; font-family:monospace; line-height:1.2; margin:4px 0;">0</div>
        <div id="testLastBootSub" style="font-size:11.5px; color:var(--text-soft); font-family:monospace;">
          0 Gait Cycles &bull; 0s Walk Duration
        </div>
      </div>

      <div style="display:grid; grid-template-columns: 1fr 1fr; gap:8px; margin-bottom:10px; font-family:monospace; text-align:center;">
        <div style="background:#191614; padding:8px 6px; border-radius:8px; border:1px solid rgba(255,235,215,0.1);">
          <div style="color:var(--text-muted); font-size:10px;">ALL-TIME BEST STEPS</div>
          <div id="testBestSteps" style="font-size:15px; font-weight:700; color:#10b981;">0</div>
        </div>
        <div style="background:#191614; padding:8px 6px; border-radius:8px; border:1px solid rgba(255,235,215,0.1);">
          <div style="color:var(--text-muted); font-size:10px;">UNEXPECTED RESETS</div>
          <div id="testCrashCount" style="font-size:15px; font-weight:700; color:#f59e0b;">0</div>
        </div>
      </div>

      <button class="btn-secondary" onclick="clearStressCounter()" style="width:100%; font-size:11.5px; padding:8px;">
        🧹 Reset Saved Crash Counter to 0
      </button>
    </div>

    <!-- Card 2: Infinite 50Hz Smooth CPG Gait Runner -->
    <div class="cozy-card" style="border-color:rgba(16,185,129,0.45);">
      <div class="card-header">
        <div class="card-title">🏃‍♂️ 50Hz Smooth Gait Endurance Test</div>
        <div class="card-subtitle" id="testRunStateBadge">Status: IDLE</div>
      </div>

      <div style="font-size:11.5px; color:var(--text-soft); margin-bottom:12px; line-height:1.45;">
        Runs the <b>50Hz Sinusoidal CPG Trot</b> (20ms frame period + PCA9685 phase-staggered pulses) non-stop until you press Stop or the board resets.
      </div>

      <button class="btn-warm" id="stressStartStopBtn" onclick="toggleStressTest()" style="margin-bottom:12px; font-size:13px; padding:13px;">
        ▶️ Run 50Hz Smooth Gait Until Reset
      </button>

      <div style="display:grid; grid-template-columns: repeat(3, 1fr); gap:6px; margin-bottom:8px; font-family:monospace; text-align:center;">
        <div style="background:#191614; padding:9px 4px; border-radius:8px; border:1px solid rgba(255,235,215,0.1);">
          <div style="color:var(--text-muted); font-size:9.5px;">LIVE STEPS (50Hz)</div>
          <div id="testLiveSteps" style="font-size:16px; font-weight:800; color:#38bdf8;">0</div>
        </div>
        <div style="background:#191614; padding:9px 4px; border-radius:8px; border:1px solid rgba(255,235,215,0.1);">
          <div style="color:var(--text-muted); font-size:9.5px;">GAIT CYCLES</div>
          <div id="testLiveCycles" style="font-size:16px; font-weight:800; color:#10b981;">0</div>
        </div>
        <div style="background:#191614; padding:9px 4px; border-radius:8px; border:1px solid rgba(255,235,215,0.1);">
          <div style="color:var(--text-muted); font-size:9.5px;">ELAPSED TIME</div>
          <div id="testLiveSec" style="font-size:16px; font-weight:800; color:#f59e0b;">0s</div>
        </div>
      </div>

      <div style="display:grid; grid-template-columns: 1fr 1fr; gap:6px; font-family:monospace; text-align:center;">
        <div style="background:#191614; padding:7px 4px; border-radius:8px; border:1px solid rgba(255,235,215,0.08);">
          <div style="color:var(--text-muted); font-size:9.5px;">CPU + I2C FRAME TIME</div>
          <div id="testFrameUs" style="font-size:12.5px; font-weight:700; color:#a78bfa;">0 &mu;s / 20000 &mu;s</div>
        </div>
        <div style="background:#191614; padding:7px 4px; border-radius:8px; border:1px solid rgba(255,235,215,0.08);">
          <div style="color:var(--text-muted); font-size:9.5px;">MPU6050 BOARD TEMP</div>
          <div id="testTempC" style="font-size:12.5px; font-weight:700; color:#fb923c;">0.0 &deg;C</div>
        </div>
      </div>
    </div>
  </main>

  <!-- ================= TAB 4: STUDIO & SETTINGS ================= -->
  <main id="tab-studio" class="tab-content">
    
    <!-- Wireless OTA Firmware Update Card -->
    <div class="cozy-card" style="border-color:rgba(245,158,11,0.4);">
      <div class="card-header">
        <div class="card-title">📡 Wireless OTA Firmware Update</div>
        <div class="card-subtitle">No USB cable needed!</div>
      </div>
      <div style="font-size:11.5px; color:var(--text-soft); margin-bottom:10px; line-height:1.45;">
        Select <code>.pio/build/esp32dev/firmware.bin</code> (or use <code>pio run -e esp32dev_ota -t upload</code> from VS Code) to flash over Wi-Fi!
      </div>
      <input type="file" id="otaFileInput" accept=".bin" style="margin-bottom:10px; font-size:12px;">
      <button class="btn-warm" id="otaUploadBtn" onclick="uploadOtaBin()" style="margin:0;">
        🚀 Upload &amp; Flash Firmware (.bin)
      </button>
      <div id="otaProgressWrap" style="display:none; margin-top:10px; background:#191614; border-radius:999px; height:10px; overflow:hidden; border:1px solid rgba(255,235,215,0.15);">
        <div id="otaProgressBar" style="width:0%; height:100%; background:linear-gradient(90deg, var(--content-color), #10b981); transition:width 0.15s;"></div>
      </div>
      <div id="otaStatusText" style="font-size:11.5px; color:var(--text-muted); margin-top:6px; text-align:center;"></div>
    </div>

    <!-- Wi-Fi Management Card -->
    <div class="cozy-card">
      <div class="card-header">
        <div class="card-title">📶 Wi-Fi Connection</div>
      </div>
      <div id="wifiStatus" style="font-size:12px; color:var(--text-soft); margin-bottom:12px;">Checking status&hellip;</div>
      
      <div class="form-group">
        <label>Available Network:</label>
        <select id="wifiSsid">
          <option value="">&mdash; tap scan for networks &mdash;</option>
        </select>
      </div>

      <div class="form-group">
        <label style="display:flex; align-items:center; gap:8px; cursor:pointer;">
          <input type="checkbox" id="wifiManual" style="width:auto;" onchange="toggleManualSsid()">
          <span>Enter hidden network manually</span>
        </label>
        <input type="text" id="wifiSsidManual" placeholder="Network SSID" style="display:none; margin-top:6px;">
      </div>

      <div class="form-group">
        <label>Wi-Fi Password:</label>
        <input type="password" id="wifiPass" placeholder="Network password">
      </div>

      <div style="display:grid; grid-template-columns: 1fr 1fr; gap:8px; margin-top:8px;">
        <button class="btn-secondary" onclick="scanWifi()">Scan Networks</button>
        <button class="btn-secondary" onclick="connectWifi()" style="border-color:var(--content-color); color:var(--content-color);">Connect</button>
      </div>
      <div id="wifiResult" style="font-size:11px; margin-top:10px; min-height:16px; color:var(--text-muted);"></div>
    </div>

    <!-- Manual Motor Calibration Card -->
    <div class="cozy-card">
      <div class="card-header">
        <div class="card-title">🎛️ Joint Trims (8 Servos)</div>
        <div class="card-subtitle">Real-time angles</div>
      </div>
      <div class="lock-indicator" id="lockIndicator">Motors locked during active animations</div>

      <div class="motor-slider-item">
        <div class="motor-slider-header">
          <span class="motor-name">S0 &bull; Front Right Hip (R1)</span>
          <span class="motor-val" id="m1val">90&deg;</span>
        </div>
        <input type="range" id="motor1" min="0" max="180" value="90" oninput="updateMotor(1, this.value)">
      </div>

      <div class="motor-slider-item">
        <div class="motor-slider-header">
          <span class="motor-name">S1 &bull; Rear Right Hip (R2)</span>
          <span class="motor-val" id="m2val">90&deg;</span>
        </div>
        <input type="range" id="motor2" min="0" max="180" value="90" oninput="updateMotor(2, this.value)">
      </div>

      <div class="motor-slider-item">
        <div class="motor-slider-header">
          <span class="motor-name">S2 &bull; Front Left Hip (L1)</span>
          <span class="motor-val" id="m3val">90&deg;</span>
        </div>
        <input type="range" id="motor3" min="0" max="180" value="90" oninput="updateMotor(3, this.value)">
      </div>

      <div class="motor-slider-item">
        <div class="motor-slider-header">
          <span class="motor-name">S3 &bull; Rear Left Hip (L2)</span>
          <span class="motor-val" id="m4val">90&deg;</span>
        </div>
        <input type="range" id="motor4" min="0" max="180" value="90" oninput="updateMotor(4, this.value)">
      </div>

      <div class="motor-slider-item">
        <div class="motor-slider-header">
          <span class="motor-name">S4 &bull; Rear Right Foot (R4)</span>
          <span class="motor-val" id="m5val">90&deg;</span>
        </div>
        <input type="range" id="motor5" min="0" max="180" value="90" oninput="updateMotor(5, this.value)">
      </div>

      <div class="motor-slider-item">
        <div class="motor-slider-header">
          <span class="motor-name">S5 &bull; Front Right Foot (R3)</span>
          <span class="motor-val" id="m6val">90&deg;</span>
        </div>
        <input type="range" id="motor6" min="0" max="180" value="90" oninput="updateMotor(6, this.value)">
      </div>

      <div class="motor-slider-item">
        <div class="motor-slider-header">
          <span class="motor-name">S6 &bull; Front Left Foot (L3)</span>
          <span class="motor-val" id="m7val">90&deg;</span>
        </div>
        <input type="range" id="motor7" min="0" max="180" value="90" oninput="updateMotor(7, this.value)">
      </div>

      <div class="motor-slider-item">
        <div class="motor-slider-header">
          <span class="motor-name">S7 &bull; Rear Left Foot (L4)</span>
          <span class="motor-val" id="m8val">90&deg;</span>
        </div>
        <input type="range" id="motor8" min="0" max="180" value="90" oninput="updateMotor(8, this.value)">
      </div>
    </div>

    <!-- Motion Parameters Card -->
    <div class="cozy-card">
      <div class="card-header">
        <div class="card-title">⏱️ Motion Parameters</div>
      </div>
      <div class="form-row">
        <div class="form-group">
          <label>Frame Delay (ms):</label>
          <input type="number" id="frameDelay" min="1" max="1000" step="1" value="100">
        </div>
        <div class="form-group">
          <label>Walk Cycles:</label>
          <input type="number" id="walkCycles" min="1" max="50" step="1" value="10">
        </div>
      </div>

      <div class="form-row">
        <div class="form-group">
          <label>Current Delay (ms):</label>
          <input type="number" id="motorCurrentDelay" min="0" max="500" step="1" value="20">
        </div>
        <div class="form-group">
          <label>Motor Speed:</label>
          <select id="motorSpeed">
            <option value="slow">Slow</option>
            <option value="medium" selected>Medium</option>
            <option value="fast">Fast</option>
          </select>
        </div>
      </div>

      <button class="btn-warm" onclick="saveSettings()">Save Parameters</button>
    </div>

    <!-- Theme & Colors Card -->
    <div class="cozy-card">
      <div class="card-header">
        <div class="card-title">🎨 Theme Palette</div>
      </div>
      <div class="form-group">
        <label>Warm Cozy Accents:</label>
        <select id="themeColor">
          <option value="#f59e0b" selected>Honey Amber (Cozy Default)</option>
          <option value="#fb923c">Sunset Terracotta</option>
          <option value="#10b981">Matcha Sage Green</option>
          <option value="#a78bfa">Warm Lavender</option>
          <option value="#f43f5e">Cherry Rose</option>
          <option value="#eab308">Golden Sand</option>
          <option value="#38bdf8">Sky Blue</option>
          <option value="custom">Custom Color&hellip;</option>
        </select>
        <input type="color" id="customColor" value="#f59e0b" style="margin-top: 8px; display: none; height: 40px; padding: 2px;">
      </div>

      <!-- Gamepad Status -->
      <div class="gamepad-status-wrap">
        <span style="font-size:12px; font-weight:600; color:var(--text-soft);">🎮 Gamepad:</span>
        <div id="gamepadStatus" class="gamepad-status">Disconnected</div>
      </div>
    </div>
  </main>

  <!-- Floating Toast Notification -->
  <div id="studioToast" class="studio-toast">
    <span id="toastIcon">✨</span>
    <span id="toastMsg">Ready</span>
  </div>

  <!-- Legacy panels kept in DOM for backward-compatibility -->
  <div id="settingsPanel" class="legacy-compat"></div>
  <div id="motorControlPanel" class="legacy-compat"></div>

<script>
// Command queue management - max 3 commands
let commandQueue = 0;
const MAX_COMMANDS = 3;
let motorsLocked = false;

// Haptic feedback helper
function haptic(ms = 12) {
  if (navigator.vibrate) {
    try { navigator.vibrate(ms); } catch (e) {}
  }
}

// Toast notification
let toastTimer = null;
function showToast(msg, icon = '✨') {
  const toast = document.getElementById('studioToast');
  document.getElementById('toastIcon').textContent = icon;
  document.getElementById('toastMsg').textContent = msg;
  toast.classList.add('show');
  if (toastTimer) clearTimeout(toastTimer);
  toastTimer = setTimeout(() => {
    toast.classList.remove('show');
  }, 2200);
}

// Tab Switching
function switchTab(tabName) {
  haptic(10);
  const tabs = ['control', 'poses', 'brain', 'faces', 'pid', 'fun', 'test', 'studio'];
  tabs.forEach(t => {
    const content = document.getElementById('tab-' + t);
    const btn = document.getElementById('tabBtn' + t.charAt(0).toUpperCase() + t.slice(1));
    if (content) content.classList.toggle('active', t === tabName);
    if (btn) btn.classList.toggle('active', t === tabName);
  });
  if (tabName === 'studio') {
    loadWifiStatus();
    loadSettingsData();
  }
  if (tabName === 'brain') {
    pollVoice();
    pollBrain();
  }
  if (tabName === 'pid') {
    startPidTelemetryPoll();
  } else {
    stopPidTelemetryPoll();
  }
  if (tabName === 'test') {
    startTestTabPoll();
  } else {
    stopTestTabPoll();
  }
}

// Load theme on page load
document.addEventListener('DOMContentLoaded', () => {
  loadTheme();
  loadWifiStatus();
  loadSettingsData();
  setupThemeListeners();
});

function loadTheme() {
  const savedColor = localStorage.getItem('themeColor') || '#f59e0b';
  applyTheme(savedColor);
}

function applyTheme(color) {
  const root = document.documentElement;
  root.style.setProperty('--content-color', color);
  
  const rgb = hexToRgb(color);
  if (rgb) {
    const dark = `rgb(${Math.max(0, rgb.r - 28)}, ${Math.max(0, rgb.g - 28)}, ${Math.max(0, rgb.b - 28)})`;
    const darker = `rgb(${Math.max(0, rgb.r - 50)}, ${Math.max(0, rgb.g - 50)}, ${Math.max(0, rgb.b - 50)})`;
    const glow = `rgba(${rgb.r}, ${rgb.g}, ${rgb.b}, 0.32)`;
    const subtle = `rgba(${rgb.r}, ${rgb.g}, ${rgb.b}, 0.14)`;
    
    root.style.setProperty('--content-color-dark', dark);
    root.style.setProperty('--content-color-darker', darker);
    root.style.setProperty('--content-color-glow', glow);
    root.style.setProperty('--content-color-subtle', subtle);
  }
}

function hexToRgb(hex) {
  const result = /^#?([a-f\d]{2})([a-f\d]{2})([a-f\d]{2})$/i.exec(hex);
  return result ? {
    r: parseInt(result[1], 16),
    g: parseInt(result[2], 16),
    b: parseInt(result[3], 16)
  } : null;
}

function setupThemeListeners() {
  const colorSelect = document.getElementById('themeColor');
  const customColorInput = document.getElementById('customColor');
  if (!colorSelect || !customColorInput) return;

  const savedColor = localStorage.getItem('themeColor') || '#f59e0b';
  let match = false;
  for (let opt of colorSelect.options) {
    if (opt.value === savedColor) {
      colorSelect.value = savedColor;
      match = true;
      break;
    }
  }
  if (!match) {
    colorSelect.value = 'custom';
    customColorInput.value = savedColor;
    customColorInput.style.display = 'block';
  }

  colorSelect.addEventListener('change', function() {
    if (this.value === 'custom') {
      customColorInput.style.display = 'block';
      applyTheme(customColorInput.value);
    } else {
      customColorInput.style.display = 'none';
      applyTheme(this.value);
      localStorage.setItem('themeColor', this.value);
      showToast('Theme updated!', '🎨');
    }
  });

  customColorInput.addEventListener('input', function() {
    applyTheme(this.value);
    localStorage.setItem('themeColor', this.value);
  });
}

function updateQueueStatus() {
  const queueEl = document.getElementById('queueStatus');
  if (!queueEl) return;
  queueEl.textContent = `Queue: ${commandQueue}/${MAX_COMMANDS}`;
  if (commandQueue >= MAX_COMMANDS) {
    queueEl.classList.add('full');
  } else {
    queueEl.classList.remove('full');
  }
}

function canSendCommand() {
  return commandQueue < MAX_COMMANDS;
}

function incrementQueue() {
  commandQueue++;
  updateQueueStatus();
  setTimeout(() => {
    if (commandQueue > 0) commandQueue--;
    updateQueueStatus();
  }, 1000);
}

function setMood(text) {
  const moodEl = document.getElementById('liveMoodText');
  const statusEl = document.getElementById('headerStatusText');
  if (moodEl) moodEl.textContent = text;
  if (statusEl) statusEl.textContent = text.split(' ')[0] || 'Active';
}

function lockMotors(duration = 3000) {
  motorsLocked = true;
  const lock = document.getElementById('lockIndicator');
  if (lock) lock.classList.add('active');
  for (let i = 1; i <= 8; i++) {
    const slider = document.getElementById('motor' + i);
    if (slider) slider.disabled = true;
  }
  setTimeout(() => {
    motorsLocked = false;
    if (lock) lock.classList.remove('active');
    for (let i = 1; i <= 8; i++) {
      const slider = document.getElementById('motor' + i);
      if (slider) slider.disabled = false;
    }
  }, duration);
}

// Commands & Cruise-Lock (Hands-Free Toggle vs. Hold-to-Walk)
let cruiseLockEnabled = true; // Default ON so user can tap once to walk hands-free!
let latchedDir = '';
let autoRoutineTimer = null;

function highlightActiveDpad(dir) {
  ['forward', 'backward', 'left', 'right'].forEach(d => {
    const el = document.getElementById('dpadBtn_' + d);
    if (!el) return;
    if (d === dir) {
      el.style.borderColor = '#10b981';
      el.style.boxShadow = '0 0 14px rgba(16,185,129,0.5)';
    } else {
      el.style.borderColor = '';
      el.style.boxShadow = '';
    }
  });
}

function toggleCruiseLockMode() {
  haptic(16);
  cruiseLockEnabled = !cruiseLockEnabled;
  const btn = document.getElementById('cruiseLockBtn');
  const sub = document.getElementById('steerModeSubtitle');
  if (cruiseLockEnabled) {
    if (btn) {
      btn.textContent = '🔒 Cruise Lock: ON (Tap)';
      btn.style.background = '';
    }
    if (sub) sub.textContent = '🔒 Cruise Lock: Tap once to walk hands-free!';
    showToast('Cruise Lock ON: Tap direction once to walk hands-free!', '🔒');
  } else {
    stopAllSteer();
    if (btn) {
      btn.textContent = '👆 Mode: Hold-to-Walk';
      btn.style.background = 'linear-gradient(135deg, #38bdf8, #0284c7)';
    }
    if (sub) sub.textContent = '👆 Hold-to-Walk: Hold button to move, release to stop';
    showToast('Hold-to-Walk Mode Active', '👆');
  }
}

function getMappedSteerCommand(dir) {
  const sel = document.getElementById('steerGaitSelect');
  const mode = sel ? sel.value : 'cpg';
  if (mode === 'imu_straight') {
    if (dir === 'forward')  return { type: 'pose', cmd: 'imu_walk',  label: '🧭 IMU Straight Walk' };
    if (dir === 'backward') return { type: 'pose', cmd: 'cpg_rev',   label: '🌊 50Hz Smooth CPG Reverse' };
    if (dir === 'left')     return { type: 'pose', cmd: 'spin_left', label: '🔄 Smooth Spin Left' };
    if (dir === 'right')    return { type: 'pose', cmd: 'spin_right',label: '🔃 Smooth Spin Right' };
  } else if (mode === 'cpg') {
    if (dir === 'forward')  return { type: 'pose', cmd: 'stress_test', label: '🌊 50Hz Smooth CPG Cruise' };
    if (dir === 'backward') return { type: 'pose', cmd: 'cpg_rev',     label: '🌊 50Hz Smooth CPG Reverse' };
    if (dir === 'left')     return { type: 'pose', cmd: 'spin_left',   label: '🔄 Smooth Spin Left' };
    if (dir === 'right')    return { type: 'pose', cmd: 'spin_right',  label: '🔃 Smooth Spin Right' };
  }
  const dirNames = { forward: 'Walking forward', backward: '50Hz Smooth Reverse', left: 'Turning left', right: 'Turning right' };
  return { type: 'go', cmd: dir, label: dirNames[dir] || dir };
}

function onSteerGaitChange() {
  if (latchedDir) {
    const prev = latchedDir;
    latchedDir = '';
    startDirectionDrive(prev);
  }
}

function startDirectionDrive(dir) {
  const mapped = getMappedSteerCommand(dir);
  latchedDir = dir;
  highlightActiveDpad(dir);
  setMood(mapped.label);
  if (mapped.type === 'pose') {
    fetch('/cmd?pose=' + mapped.cmd).catch(console.log);
  } else {
    fetch('/cmd?go=' + mapped.cmd).catch(console.log);
  }
}

function handleDpadPress(dir, ev) {
  if (ev && ev.type === 'touchstart') ev.preventDefault();
  haptic(15);
  clearAutonomousRoutine();
  if (cruiseLockEnabled) {
    if (latchedDir === dir) {
      stopAllSteer();
    } else {
      startDirectionDrive(dir);
    }
  } else {
    startDirectionDrive(dir);
  }
}

function handleDpadRelease(dir, ev) {
  if (ev && ev.type === 'touchend') ev.preventDefault();
  if (!cruiseLockEnabled) {
    stopAllSteer();
  }
}

function clearAutonomousRoutine() {
  if (autoRoutineTimer) {
    clearTimeout(autoRoutineTimer);
    autoRoutineTimer = null;
  }
  const st = document.getElementById('autoPatrolStatus');
  if (st) st.textContent = 'Hands-free routines';
}

function stopAllSteer() {
  clearAutonomousRoutine();
  latchedDir = '';
  highlightActiveDpad('');
  stop();
}

function startAutonomousRoutine(routine) {
  haptic(20);
  clearAutonomousRoutine();
  const st = document.getElementById('autoPatrolStatus');
  if (routine === 'straight_5s') {
    if (st) st.textContent = '🧭 Walking Straight for 5.0s...';
    showToast('Autonomous: IMU Straight Walk (5s)', '🧭');
    fetch('/cmd?pose=imu_walk').catch(() => {});
    autoRoutineTimer = setTimeout(() => {
      stopAllSteer();
      showToast('Finished 5s Straight Run!', '✅');
    }, 5000);
  } else if (routine === 'figure8_auto') {
    if (st) st.textContent = '♾️ Running Figure-8 Drift Cruise...';
    showToast('Autonomous: Figure-8 Drift Weave', '♾️');
    fetch('/cmd?pose=figure8').catch(() => {});
  } else if (routine === 'square_patrol') {
    let side = 0;
    function runNextSquareSide() {
      if (side >= 4) {
        stopAllSteer();
        showToast('Square Patrol Complete!', '✅');
        return;
      }
      side++;
      if (st) st.textContent = `🔲 Square Patrol: Side ${side}/4 (Walk)...`;
      fetch('/cmd?pose=imu_walk').catch(() => {});
      autoRoutineTimer = setTimeout(() => {
        if (st) st.textContent = `🔲 Square Patrol: Corner ${side}/4 (90° Turn)...`;
        fetch('/cmd?pose=spin_left').catch(() => {});
        autoRoutineTimer = setTimeout(runNextSquareSide, 1250);
      }, 2800);
    }
    showToast('Starting 4-Side Autonomous Square Patrol!', '🔲');
    runNextSquareSide();
  }
}

function move(dir) {
  haptic(15);
  if (!canSendCommand()) return;
  incrementQueue();
  const dirNames = { forward: 'Walking forward', backward: 'Walking backward', left: 'Turning left', right: 'Turning right' };
  setMood(dirNames[dir] || dir);
  fetch('/cmd?go=' + dir).catch(console.log);
}

function stop() {
  haptic(20);
  commandQueue = 0;
  latchedDir = '';
  highlightActiveDpad('');
  updateQueueStatus();
  setMood('Stopped & resting');
  fetch('/cmd?stop=1').catch(console.log);
}

function pose(name) {
  haptic(16);
  if (!canSendCommand()) return;
  incrementQueue();
  lockMotors(3000);
  setMood('Performing ' + name);
  showToast('Pose: ' + name.charAt(0).toUpperCase() + name.slice(1), '🐾');
  fetch('/cmd?pose=' + name).catch(console.log);
}

function setRobotFace(faceName) {
  haptic(14);
  setMood('Feeling ' + faceName);
  showToast('Expression: ' + faceName, '😊');
  // Send via both /cmd and /api/command for maximum reliability
  fetch('/cmd?face=' + faceName).catch(() => {});
  fetch('/api/command', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ face: faceName })
  }).catch(console.log);
}

function updateMotor(motorNum, value) {
  if (motorsLocked) return;
  const valEl = document.getElementById('m' + motorNum + 'val');
  if (valEl) valEl.textContent = value + '\u00B0';
  if (!canSendCommand()) return;
  incrementQueue();
  fetch('/cmd?motor=' + motorNum + '&value=' + value).catch(console.log);
}

// Settings
function loadSettingsData() {
  fetch('/getSettings').then(r => r.json()).then(data => {
    if (data.frameDelay) document.getElementById('frameDelay').value = data.frameDelay;
    if (data.walkCycles) document.getElementById('walkCycles').value = data.walkCycles;
    if (data.motorCurrentDelay) document.getElementById('motorCurrentDelay').value = data.motorCurrentDelay;
    if (data.motorSpeed) document.getElementById('motorSpeed').value = data.motorSpeed;
  }).catch(() => {});
}

function openSettings() { switchTab('studio'); }
function closeSettings() { switchTab('control'); }
function openMotorControl() { switchTab('studio'); }
function closeMotorControl() { switchTab('control'); }

function saveSettings() {
  haptic(15);
  const fd = document.getElementById('frameDelay').value;
  const wc = document.getElementById('walkCycles').value;
  const mcd = document.getElementById('motorCurrentDelay').value;
  const ms = document.getElementById('motorSpeed').value;
  
  fetch(`/setSettings?frameDelay=${fd}&walkCycles=${wc}&motorCurrentDelay=${mcd}&motorSpeed=${ms}`)
    .then(() => showToast('Motion settings saved!', '💾'))
    .catch(() => showToast('Saved locally', '💾'));
}

// Wi-Fi
function toggleManualSsid() {
  const manual = document.getElementById('wifiManual').checked;
  document.getElementById('wifiSsidManual').style.display = manual ? 'block' : 'none';
  document.getElementById('wifiSsid').style.display = manual ? 'none' : 'block';
}

function appendRobotLink(parent, host, ip) {
  const a = document.createElement('a');
  a.href = 'http://' + host;
  a.textContent = 'http://' + host;
  a.style.color = 'var(--content-color)';
  a.style.fontWeight = '600';
  parent.appendChild(a);
  parent.appendChild(document.createTextNode(' (' + ip + ')'));
}

function appendRobotAddress(parent, d) {
  if (d.mdns) appendRobotLink(parent, d.host, d.ip);
  else parent.appendChild(document.createTextNode('http://' + d.ip));
}

function loadWifiStatus() {
  fetch('/api/wifi/status').then(r => r.json()).then(d => {
    const el = document.getElementById('wifiStatus');
    el.textContent = '';
    if (d.connected) {
      el.appendChild(document.createTextNode('🟢 Connected to '));
      const b = document.createElement('b');
      b.textContent = d.ssid;
      el.appendChild(b);
      el.appendChild(document.createTextNode(' &bull; Reach at '));
      appendRobotAddress(el, d);
    } else if (d.connecting) {
      el.textContent = '🟡 Connecting to network&hellip;';
    } else {
      el.textContent = '🔵 Access Point Mode only (Coconut_Controller)';
    }
  }).catch(() => {
    document.getElementById('wifiStatus').textContent = 'Access Point Mode active.';
  });
}

function scanWifi() {
  haptic(10);
  document.getElementById('wifiResult').textContent = 'Scanning 2.4GHz networks&hellip;';
  pollWifiScan(0);
}

function pollWifiScan(attempt) {
  const sel = document.getElementById('wifiSsid');
  const result = document.getElementById('wifiResult');
  fetch('/api/wifi/scan').then(r => r.json()).then(data => {
    if (!Array.isArray(data)) {
      if (attempt < 20) setTimeout(() => pollWifiScan(attempt + 1), 1000);
      else result.textContent = 'Scan timed out.';
      return;
    }
    const best = new Map();
    data.forEach(n => {
      if (!n.ssid) return;
      if (!best.has(n.ssid) || n.rssi > best.get(n.ssid).rssi) best.set(n.ssid, n);
    });
    const nets = Array.from(best.values()).sort((a, b) => b.rssi - a.rssi);
    sel.textContent = '';
    const ph = document.createElement('option');
    ph.value = '';
    ph.textContent = '— select network —';
    sel.appendChild(ph);
    nets.forEach(n => {
      const pct = Math.min(100, Math.max(0, 2 * (n.rssi + 100)));
      const opt = document.createElement('option');
      opt.value = n.ssid;
      opt.textContent = n.ssid + ' (' + pct + '%' + (n.secure ? ' 🔒' : '') + ')';
      sel.appendChild(opt);
    });
    result.textContent = nets.length ? (nets.length + ' networks found.') : 'No networks found.';
  }).catch(() => {
    if (attempt < 20) setTimeout(() => pollWifiScan(attempt + 1), 1000);
    else result.textContent = 'Scan failed.';
  });
}

function connectWifi() {
  haptic(12);
  const manual = document.getElementById('wifiManual').checked;
  const ssid = manual ? document.getElementById('wifiSsidManual').value.trim() : document.getElementById('wifiSsid').value;
  const pass = document.getElementById('wifiPass').value;
  const result = document.getElementById('wifiResult');
  if (!ssid) { result.textContent = 'Please select or enter an SSID.'; return; }
  result.textContent = 'Connecting to ' + ssid + '… (~15s)';
  const body = 'ssid=' + encodeURIComponent(ssid) + '&password=' + encodeURIComponent(pass);
  fetch('/api/wifi/connect', {
    method: 'POST',
    headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
    body: body
  }).then(r => r.json()).then(d => {
    if (d.success) setTimeout(() => pollWifiConnect(0), 1500);
    else result.textContent = 'Failed: ' + (d.error || 'could not start connection');
  }).catch(() => {
    setTimeout(() => pollWifiConnect(0), 1500);
  });
}

function pollWifiConnect(attempt) {
  const result = document.getElementById('wifiResult');
  fetch('/api/wifi/status').then(r => r.json()).then(d => {
    if (d.connected) {
      result.textContent = 'Connected! Reach Sesame at ';
      appendRobotAddress(result, d);
      loadWifiStatus();
      showToast('Wi-Fi Connected!', '📶');
      return;
    }
    if (d.connecting) {
      if (attempt < 30) setTimeout(() => pollWifiConnect(attempt + 1), 1000);
      else result.textContent = 'Still trying… check Settings later.';
      return;
    }
    result.textContent = 'Failed: ' + (d.lastError || 'could not connect') + '. Ensure 2.4GHz network.';
  }).catch(() => {
    if (attempt < 30) setTimeout(() => pollWifiConnect(attempt + 1), 1000);
    else result.textContent = 'Rejoin Coconut_Controller AP to check status.';
  });
}

// Gamepad Integration
let activeGamepadIndex = null;
let gamepadPollId = null;
let lastButtonStates = [];
let lastAxisDir = { x: 0, y: 0 };
const axisThreshold = 0.5;
const pollIntervalMs = 80;

const buttonBindings = {
  0: () => pose('stand'),
  1: () => pose('wave'),
  2: () => pose('dance'),
  3: () => pose('swim'),
  4: () => pose('point'),
  5: () => pose('pushup'),
  6: () => pose('bow'),
  7: () => pose('shake'),
  8: () => stop(),
  9: () => pose('rest'),
  10: () => pose('cute'),
  11: () => pose('freaky'),
  12: () => move('forward'),
  13: () => move('backward'),
  14: () => move('left'),
  15: () => move('right'),
  16: () => stop(),
  17: () => pose('worm')
};

const buttonReleaseStop = new Set([12, 13, 14, 15]);

function updateGamepadStatus(connected) {
  const status = document.getElementById('gamepadStatus');
  if (!status) return;
  if (connected) {
    status.textContent = 'Connected 🎮';
    status.classList.add('connected');
  } else {
    status.textContent = 'Disconnected';
    status.classList.remove('connected');
  }
}

function handleButtonChange(index, pressed) {
  if (pressed) {
    const action = buttonBindings[index];
    if (action) action();
  } else if (buttonReleaseStop.has(index)) {
    stop();
  }
}

function getAxisDirection(x, y) {
  if (Math.abs(x) < axisThreshold && Math.abs(y) < axisThreshold) return { x: 0, y: 0 };
  if (Math.abs(x) > Math.abs(y)) return { x: x > 0 ? 1 : -1, y: 0 };
  return { x: 0, y: y > 0 ? 1 : -1 };
}

function applyAxisDirection(dir) {
  if (dir.x === 1) move('right');
  else if (dir.x === -1) move('left');
  else if (dir.y === 1) move('backward');
  else if (dir.y === -1) move('forward');
  else stop();
}

function pollGamepad() {
  const pads = navigator.getGamepads ? navigator.getGamepads() : [];
  const pad = pads && activeGamepadIndex !== null ? pads[activeGamepadIndex] : null;
  if (!pad) {
    updateGamepadStatus(false);
    return;
  }
  updateGamepadStatus(true);

  if (!lastButtonStates.length) {
    lastButtonStates = pad.buttons.map(b => !!b.pressed);
  }
  pad.buttons.forEach((btn, i) => {
    const pressed = !!btn.pressed;
    if (pressed !== lastButtonStates[i]) {
      handleButtonChange(i, pressed);
      lastButtonStates[i] = pressed;
    }
  });

  const x = pad.axes[0] || 0;
  const y = pad.axes[1] || 0;
  const dir = getAxisDirection(x, y);
  if (dir.x !== lastAxisDir.x || dir.y !== lastAxisDir.y) {
    applyAxisDirection(dir);
    lastAxisDir = dir;
  }
}

window.addEventListener('gamepadconnected', (e) => {
  activeGamepadIndex = e.gamepad.index;
  lastButtonStates = [];
  lastAxisDir = { x: 0, y: 0 };
  updateGamepadStatus(true);
  showToast('Gamepad connected!', '🎮');
  if (!gamepadPollId) gamepadPollId = setInterval(pollGamepad, pollIntervalMs);
});

window.addEventListener('gamepaddisconnected', (e) => {
  if (activeGamepadIndex === e.gamepad.index) {
    activeGamepadIndex = null;
    lastButtonStates = [];
    lastAxisDir = { x: 0, y: 0 };
    updateGamepadStatus(false);
    showToast('Gamepad disconnected', '🎮');
  }
});

if (navigator.getGamepads) {
  setInterval(() => {
    if (activeGamepadIndex !== null) return;
    const pads = navigator.getGamepads();
    if (!pads) return;
    for (let i = 0; i < pads.length; i++) {
      if (pads[i]) {
        activeGamepadIndex = pads[i].index;
        updateGamepadStatus(true);
        if (!gamepadPollId) gamepadPollId = setInterval(pollGamepad, pollIntervalMs);
        break;
      }
    }
  }, 1000);
}

// =====================================================================
// FUN LAB: IPHONE 360 JOYSTICK, DICTATION VOICE, CHOREOGRAPHER & TILT
// =====================================================================
const SURPRISE_POOL = [
  { cmd: 'lion', face: 'angry', label: '🦁 Lion Hunt Sprint!' },
  { cmd: 'vortex', face: 'excited', label: '🌪️ Cyclone Vortex Spin!' },
  { cmd: 'moonwalk', face: 'love', label: '🕺 Smooth Moonwalk!' },
  { cmd: 'cpg_trot', face: 'happy', label: '🌊 50Hz CPG Trot!' },
  { cmd: 'dance', face: 'excited', label: '💃 Party Dance!' },
  { cmd: 'wiggle', face: 'cute', label: '🐕 Happy Puppy Wiggle!' },
  { cmd: 'bounce', face: 'excited', label: '🦘 Pronk Hop!' },
  { cmd: 'balance', face: 'thinking', label: '🧭 3D Gimbal Balance!' },
  { cmd: 'dead', face: 'surprised', label: '💀 Dramatic Play Dead!' },
  { cmd: 'pushup', face: 'angry', label: '💪 Workout Pushups!' }
];

function sendComboStep(cmd, face) {
  fetch('/api/command', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ command: cmd, face: face })
  }).catch(() => {
    fetch('/cmd?pose=' + cmd).catch(() => {});
  });
}

// 1. iPhone 360° Touch Analog Joystick (Inner Ring = Walk/Turn, Outer Ring = Turbo Lion/Spin!)
(function initAnalogJoystick() {
  document.addEventListener('DOMContentLoaded', () => {
    const zone = document.getElementById('joyZone');
    const knob = document.getElementById('joyKnob');
    const readout = document.getElementById('joyReadout');
    if (!zone || !knob) return;

    let dragging = false;
    let lastJoyCmd = 'stop';
    const maxR = 64;

    function updateJoy(clientX, clientY) {
      const rect = zone.getBoundingClientRect();
      const cx = rect.left + rect.width / 2;
      const cy = rect.top + rect.height / 2;
      let dx = clientX - cx;
      let dy = clientY - cy;
      const dist = Math.hypot(dx, dy);
      if (dist > maxR) {
        dx = (dx / dist) * maxR;
        dy = (dy / dist) * maxR;
      }
      knob.style.left = (64 + dx) + 'px';
      knob.style.top = (64 + dy) + 'px';

      const norm = dist / maxR;
      let cmd = 'stop';
      let label = 'CENTER (STOP)';
      if (norm > 0.25) {
        const turbo = norm > 0.78;
        if (Math.abs(dy) >= Math.abs(dx)) {
          if (dy < 0) {
            cmd = turbo ? 'lion' : 'forward';
            label = turbo ? '🦁 TURBO: LION SPRINT!' : '⬆️ WALK FORWARD';
          } else {
            cmd = turbo ? 'moonwalk' : 'backward';
            label = turbo ? '🕺 TURBO: MOONWALK!' : '⬇️ WALK BACKWARD';
          }
        } else {
          if (dx < 0) {
            cmd = turbo ? 'spin_left' : 'left';
            label = turbo ? '🔄 TURBO: CENTER SPIN LEFT!' : '⬅️ TURN LEFT';
          } else {
            cmd = turbo ? 'spin_right' : 'right';
            label = turbo ? '🔃 TURBO: CENTER SPIN RIGHT!' : '➡️ TURN RIGHT';
          }
        }
      }
      if (readout) readout.textContent = label;
      if (cmd !== lastJoyCmd) {
        lastJoyCmd = cmd;
        haptic(10);
        if (cmd === 'stop') stop();
        else pose(cmd);
      }
    }

    function resetJoy() {
      dragging = false;
      knob.style.left = '64px';
      knob.style.top = '64px';
      if (readout) readout.textContent = 'CENTER (STOP) • Inner = Walk | Outer = Turbo!';
      if (lastJoyCmd !== 'stop') {
        lastJoyCmd = 'stop';
        stop();
      }
    }

    zone.addEventListener('touchstart', (e) => { dragging = true; updateJoy(e.touches[0].clientX, e.touches[0].clientY); e.preventDefault(); }, { passive: false });
    zone.addEventListener('touchmove', (e) => { if (dragging) updateJoy(e.touches[0].clientX, e.touches[0].clientY); e.preventDefault(); }, { passive: false });
    zone.addEventListener('touchend', resetJoy);
    zone.addEventListener('touchcancel', resetJoy);
    zone.addEventListener('mousedown', (e) => { dragging = true; updateJoy(e.clientX, e.clientY); });
    window.addEventListener('mousemove', (e) => { if (dragging) updateJoy(e.clientX, e.clientY); });
    window.addEventListener('mouseup', () => { if (dragging) resetJoy(); });
  });
})();

// 2. iPhone Keyboard Dictation Instant Matcher (Works on http://192.168.4.1!)
const VOICE_CMD_MAP = [
  ['lion', 'lion', 'angry'], ['sprint', 'lion', 'angry'], ['vortex', 'vortex', 'excited'],
  ['spin left', 'spin_left', 'excited'], ['spin right', 'spin_right', 'excited'], ['spin', 'spin_left', 'excited'],
  ['trot', 'cpg_trot', 'happy'], ['smooth', 'cpg_trot', 'happy'], ['moonwalk', 'moonwalk', 'love'],
  ['strafe left', 'strafe_left', 'happy'], ['strafe right', 'strafe_right', 'happy'],
  ['bound', 'bound', 'excited'], ['pace', 'pace', 'happy'], ['crawl', 'crawl', 'thinking'],
  ['balance', 'balance', 'thinking'], ['prowl', 'prowl', 'angry'], ['wiggle', 'wiggle', 'cute'],
  ['twist', 'twist', 'excited'], ['bounce', 'bounce', 'excited'], ['hop', 'bounce', 'excited'],
  ['dance', 'dance', 'excited'], ['wave', 'wave', 'happy'], ['hello', 'wave', 'happy'],
  ['pushup', 'pushup', 'angry'], ['push up', 'pushup', 'angry'], ['bow', 'bow', 'cute'],
  ['cute', 'cute', 'cute'], ['worm', 'worm', 'excited'], ['shake', 'shake', 'happy'],
  ['shrug', 'shrug', 'confused'], ['crab', 'crab', 'excited'],
  ['dead', 'dead', 'surprised'], ['sleep', 'rest', 'sleepy'], ['rest', 'rest', 'sleepy'],
  ['stand', 'stand', 'happy'], ['stop', 'stand', 'happy'],
  ['back', 'backward', 'happy'], ['left', 'left', 'happy'], ['right', 'right', 'happy'],
  ['walk', 'forward', 'happy'], ['forward', 'forward', 'happy']
];

function handleIphoneVoiceText(inputEl) {
  const t = inputEl.value.toLowerCase().trim();
  if (!t) return;
  const status = document.getElementById('portalVoiceStatus');
  for (const [kw, c, f] of VOICE_CMD_MAP) {
    if (t.includes(kw)) {
      status.textContent = `🎙️ Matched "${kw}" -> Running ${c.toUpperCase()}!`;
      sendComboStep(c, f);
      inputEl.value = '';
      return;
    }
  }
}

function triggerSurpriseTrick() {
  haptic(25);
  const pick = SURPRISE_POOL[Math.floor(Math.random() * SURPRISE_POOL.length)];
  setMood(pick.label);
  showToast(pick.label, '🎲');
  sendComboStep(pick.cmd, pick.face);
}

let customCombo = [];
let comboTimer = null;

function renderComboTimeline() {
  const box = document.getElementById('comboTimeline');
  if (!box) return;
  if (!customCombo.length) {
    box.innerHTML = '<span style="color:var(--text-muted);">Tap moves above to build your sequence&hellip;</span>';
    return;
  }
  box.innerHTML = customCombo.map((s, idx) =>
    `<span style="background:var(--content-color-subtle); border:1px solid var(--content-color); color:var(--content-color); padding:4px 8px; border-radius:999px; font-weight:600; font-size:11px;">${idx + 1}. ${s.label}</span>`
  ).join(' <span style="color:var(--text-muted);">&rarr;</span> ');
}

function addComboStep(cmd, face, label) {
  haptic(10);
  if (customCombo.length >= 8) {
    showToast('Max 8 steps per routine!', '🎬');
    return;
  }
  customCombo.push({ cmd, face, label });
  renderComboTimeline();
}

function clearCustomCombo() {
  haptic(12);
  if (comboTimer) { clearTimeout(comboTimer); comboTimer = null; }
  customCombo = [];
  renderComboTimeline();
  stop();
}

function executeRoutineSequence(steps, title) {
  if (!steps.length) {
    showToast('Add some moves first!', '🎬');
    return;
  }
  if (comboTimer) clearTimeout(comboTimer);
  let i = 0;
  showToast('Starting: ' + title, '🎬');
  function nextStep() {
    if (i >= steps.length) {
      sendComboStep('stand', 'happy');
      setMood('Finished ' + title + '!');
      showToast('Routine Complete! 🎉', '✨');
      return;
    }
    const step = steps[i++];
    setMood(`Step ${i}/${steps.length}: ${step.label}`);
    sendComboStep(step.cmd, step.face);
    comboTimer = setTimeout(nextStep, 4200);
  }
  nextStep();
}

function playCustomCombo() {
  haptic(18);
  executeRoutineSequence(customCombo, 'Custom Show');
}

function runPresetShow(showId) {
  haptic(18);
  const presets = {
    lion_hunt: [
      { cmd: 'prowl', face: 'thinking', label: '🐆 Stealth Prowl' },
      { cmd: 'lion', face: 'angry', label: '🦁 Lion Sprint' },
      { cmd: 'bounce', face: 'excited', label: '🦘 Victory Hop' },
      { cmd: 'bow', face: 'happy', label: '🐾 Royal Bow' }
    ],
    disco_party: [
      { cmd: 'wave', face: 'happy', label: '👋 Hello Wave' },
      { cmd: 'moonwalk', face: 'excited', label: '🕺 Moonwalk' },
      { cmd: 'twist', face: 'love', label: '🌀 Body Twist' },
      { cmd: 'dance', face: 'talk_excited', label: '💃 Finale Dance' }
    ],
    ninja_bot: [
      { cmd: 'balance', face: 'thinking', label: '🧭 3D Gimbal Focus' },
      { cmd: 'spin_left', face: 'surprised', label: '🔄 Center Spin L' },
      { cmd: 'vortex', face: 'angry', label: '🌪️ Vortex Cyclone' },
      { cmd: 'bow', face: 'happy', label: '🐾 Ninja Bow' }
    ]
  };
  const seq = presets[showId] || [];
  customCombo = seq.slice();
  renderComboTimeline();
  executeRoutineSequence(seq, showId.replace('_', ' ').toUpperCase());
}

// Phone Gyroscope Tilt-to-Steer
let tiltActive = false;
let lastTiltCmd = 'stop';

function handleOrientation(e) {
  if (!tiltActive) return;
  const pitch = Math.round(e.beta || 0);
  const roll = Math.round(e.gamma || 0);
  let cmd = 'stop';
  if (pitch < -18) cmd = 'forward';
  else if (pitch > 28) cmd = 'backward';
  else if (roll < -18) cmd = 'left';
  else if (roll > 18) cmd = 'right';

  const readout = document.getElementById('tiltReadout');
  if (readout) readout.textContent = `Pitch: ${pitch}\u00B0 | Roll: ${roll}\u00B0 | Cmd: ${cmd.toUpperCase()}`;

  if (cmd !== lastTiltCmd) {
    lastTiltCmd = cmd;
    if (cmd === 'stop') stop();
    else move(cmd);
  }
}

function toggleTiltDrive() {
  haptic(15);
  const btn = document.getElementById('tiltDriveBtn');
  if (!tiltActive) {
    if (typeof DeviceOrientationEvent !== 'undefined' && typeof DeviceOrientationEvent.requestPermission === 'function') {
      DeviceOrientationEvent.requestPermission().then(state => {
        if (state === 'granted') {
          tiltActive = true;
          window.addEventListener('deviceorientation', handleOrientation);
          btn.textContent = '🧭 Tilt Steering: ACTIVE (Tap to Stop)';
          btn.style.borderColor = 'var(--content-color)';
          btn.style.color = 'var(--content-color)';
        }
      }).catch(() => showToast('Use the 360° Touch Thumbstick above on iPhone HTTP!', '🕹️'));
    } else {
      tiltActive = true;
      window.addEventListener('deviceorientation', handleOrientation);
      btn.textContent = '🧭 Tilt Steering: ACTIVE (Tap to Stop)';
      btn.style.borderColor = 'var(--content-color)';
      btn.style.color = 'var(--content-color)';
    }
  } else {
    tiltActive = false;
    window.removeEventListener('deviceorientation', handleOrientation);
    btn.textContent = '🧭 Enable Tilt Steering: OFF';
    btn.style.borderColor = '';
    btn.style.color = '';
    stop();
  }
}

// Portal Browser Voice Control
let portalVoiceActive = false;
let portalRec = null;

function togglePortalVoice() {
  const btn = document.getElementById('portalVoiceBtn');
  const status = document.getElementById('portalVoiceStatus');
  const SpeechRec = window.SpeechRecognition || window.webkitSpeechRecognition;
  if (!SpeechRec) {
    status.textContent = 'Tip: Tap the box above & use your iPhone keyboard 🎙️ microphone!';
    return;
  }
  if (!portalRec) {
    portalRec = new SpeechRec();
    portalRec.continuous = true;
    portalRec.interimResults = false;
    portalRec.lang = 'en-US';
    portalRec.onresult = (ev) => {
      const t = ev.results[ev.results.length - 1][0].transcript.toLowerCase().trim();
      for (const [kw, c, f] of VOICE_CMD_MAP) {
        if (t.includes(kw)) {
          status.textContent = `Heard "${t}" -> ${c.toUpperCase()}`;
          sendComboStep(c, f);
          return;
        }
      }
      status.textContent = `Heard "${t}" (try 'lion', 'dance', 'wave', 'spin left')`;
    };
    portalRec.onend = () => { if (portalVoiceActive) { try { portalRec.start(); } catch (e) {} } };
  }
  portalVoiceActive = !portalVoiceActive;
  if (portalVoiceActive) {
    try {
      portalRec.start();
      btn.textContent = '🎙️ Browser Mic: ON';
      status.textContent = 'Listening! Or use iPhone keyboard 🎙️ above.';
    } catch (e) { portalVoiceActive = false; }
  } else {
    portalRec.stop();
    btn.textContent = '🎙️ Browser Mic';
    status.textContent = 'Voice paused.';
  }
}

// =====================================================================
// PID SELF-BALANCING LEARNING LAB (CALIBRATION, LIVE GAIN TUNER & GRAPH)
// =====================================================================
let pidPollTimer = null;
let pidBalanceRunning = false;
let activePidMode = '';
const pidHistPitch = [];
const pidHistOut = [];
const imuHistRawPitch = [];
const imuHistFusedPitch = [];
const imuHistFusedRoll = [];
const MAX_PID_PTS = 60;

function updatePidUiFromData(d) {
  const badge = document.getElementById('imuConnBadge');
  if (badge) {
    badge.textContent = d.connected
      ? `🟢 MPU6050 Online (${d.tempC}\u00B0C)`
      : '🔴 MPU6050 Not Found (Check 0x68)';
    badge.style.color = d.connected ? '#10b981' : '#f43f5e';
  }
  pidBalanceRunning = !!d.active;
  activePidMode = d.mode || '';

  const startBtn = document.getElementById('pidStartStopBtn');
  if (startBtn) {
    startBtn.textContent = (activePidMode === 'imu_balance') ? '⏹️ Stop 4-Leg PID' : '▶️ 4-Leg PID Balance';
  }
  const threeBtn = document.getElementById('threeLegBtn');
  if (threeBtn) {
    threeBtn.textContent = (activePidMode === 'imu_3leg') ? '⏹️ Stop 3-Leg PID' : '🦿 3-Leg Balance (L3 Off)';
  }
  const walkRefBtn = document.getElementById('walkRefBtn');
  if (walkRefBtn) {
    walkRefBtn.textContent = (activePidMode === 'imu_walk') ? '⏹️ Stop Ref Walk' : '✨ 1. Reference Walk';
  }
  const walkDiyBtn = document.getElementById('walkDiyBtn');
  if (walkDiyBtn) {
    walkDiyBtn.textContent = (activePidMode === 'imu_walk_diy') ? '⏹️ Stop DIY Walk' : '🛠️ 2. My DIY Walk';
  }
  const walkBadge = document.getElementById('walkPidBadge');
  if (walkBadge) {
    if (activePidMode === 'imu_walk') walkBadge.textContent = '🟢 ACTIVE: Reference Yaw Lock (Kp=0.025, Kd=0.012)';
    else if (activePidMode === 'imu_walk_diy') walkBadge.textContent = '🛠️ ACTIVE: Your DIY Yaw Walk (Live Sliders!)';
    else walkBadge.textContent = 'Target Heading: 0.0\u00B0';
  }
  const yawEl = document.getElementById('valYaw');
  if (yawEl) yawEl.textContent = (d.yaw || 0).toFixed(1) + '\u00B0';
  const lScaleEl = document.getElementById('valLeftScale');
  if (lScaleEl) lScaleEl.textContent = Math.round((d.leftScale !== undefined ? d.leftScale : 1.0) * 100) + '%';
  const rScaleEl = document.getElementById('valRightScale');
  if (rScaleEl) rScaleEl.textContent = Math.round((d.rightScale !== undefined ? d.rightScale : 1.0) * 100) + '%';
  const flipBtn = document.getElementById('flipSteerBtn');
  if (flipBtn && d.steerSign !== undefined) {
    flipBtn.textContent = '🔁 Dir: ' + (d.steerSign >= 0 ? '+1' : '-1');
  }
  const climbBtn = document.getElementById('climbModeBtn');
  if (climbBtn) climbBtn.textContent = (activePidMode === 'imu_climb') ? '⏹️ Stop Climber' : '⛰️ IMU Slope Climber';
  const rlBtn = document.getElementById('rlModeBtn');
  if (rlBtn) rlBtn.textContent = (activePidMode === 'imu_rl') ? '⏹️ Stop RL Trainer' : '🧠 RL Auto-Gait Trainer';
  const rlBanner = document.getElementById('rlStatusBanner');
  if (rlBanner && d.rlEp !== undefined) {
    rlBanner.textContent = `🧠 RL Q-Learner: Ep #${d.rlEp} | Action #${d.rlAct} (Reward: ${(d.rlRew || 0).toFixed(0)}/100) | Best: #${d.rlBest}`;
  }
  const srTiltEl = document.getElementById('srTiltBadge');
  if (srTiltEl && d.tiltDeg !== undefined) {
    srTiltEl.textContent = `Tilt: ${d.tiltDeg.toFixed(1)}\u00B0 (0\u00B0=Up, 90\u00B0=Side, 180\u00B0=Inv)`;
  }
  const srRepEl = document.getElementById('srReportBanner');
  if (srRepEl && d.srReport) {
    srRepEl.textContent = d.srReport;
  }

  const rawPitchVal = (d.rawPitch !== undefined) ? d.rawPitch : (d.pitch || 0);
  const fusedPitchVal = d.pitch || 0;
  const fusedRollVal = d.roll || 0;

  const rpEl = document.getElementById('valRawPitch');
  if (rpEl) rpEl.textContent = rawPitchVal.toFixed(1) + '\u00B0';
  const fpEl = document.getElementById('valFusedPitch');
  if (fpEl) fpEl.textContent = fusedPitchVal.toFixed(1) + '\u00B0';
  const frEl = document.getElementById('valFusedRoll');
  if (frEl) frEl.textContent = fusedRollVal.toFixed(1) + '\u00B0';

  document.getElementById('valPitch').textContent = fusedPitchVal.toFixed(1) + '\u00B0';
  document.getElementById('valRoll').textContent  = fusedRollVal.toFixed(1) + '\u00B0';
  document.getElementById('valPidOut').textContent = (d.pidOut || 0).toFixed(1) + '\u00B0';
  document.getElementById('valPTerm').textContent = (d.pTerm || 0).toFixed(1);
  document.getElementById('valITerm').textContent = (d.iTerm || 0).toFixed(1);
  document.getElementById('valDTerm').textContent = (d.dTerm || 0).toFixed(1);

  imuHistRawPitch.push(rawPitchVal);
  imuHistFusedPitch.push(fusedPitchVal);
  imuHistFusedRoll.push(fusedRollVal);
  if (imuHistRawPitch.length > MAX_PID_PTS) imuHistRawPitch.shift();
  if (imuHistFusedPitch.length > MAX_PID_PTS) imuHistFusedPitch.shift();
  if (imuHistFusedRoll.length > MAX_PID_PTS) imuHistFusedRoll.shift();
  drawImuNoiseChart();

  pidHistPitch.push(fusedPitchVal);
  pidHistOut.push(d.pidOut || 0);
  if (pidHistPitch.length > MAX_PID_PTS) pidHistPitch.shift();
  if (pidHistOut.length > MAX_PID_PTS) pidHistOut.shift();
  drawPidChart();
}

function drawImuNoiseChart() {
  const canvas = document.getElementById('imuNoiseChart');
  if (!canvas) return;
  const ctx = canvas.getContext('2d');
  const w = canvas.width, h = canvas.height;
  ctx.clearRect(0, 0, w, h);

  ctx.strokeStyle = 'rgba(255,255,255,0.12)';
  ctx.beginPath();
  ctx.moveTo(0, h / 2);
  ctx.lineTo(w, h / 2);
  ctx.stroke();

  function plotSeries(arr, color, width = 2) {
    if (arr.length < 2) return;
    ctx.strokeStyle = color;
    ctx.lineWidth = width;
    ctx.beginPath();
    for (let i = 0; i < arr.length; i++) {
      const x = (i / (MAX_PID_PTS - 1)) * w;
      const y = (h / 2) - (arr[i] / 35.0) * (h * 0.45);
      if (i === 0) ctx.moveTo(x, y);
      else ctx.lineTo(x, y);
    }
    ctx.stroke();
  }

  plotSeries(imuHistRawPitch, 'rgba(244,63,94,0.85)', 1.5);
  plotSeries(imuHistFusedRoll, '#38bdf8', 1.8);
  plotSeries(imuHistFusedPitch, '#10b981', 2.4);
}

let imuFilterDebounce = null;
function updateImuFilterSettings() {
  const alphaEl = document.getElementById('alphaSlider');
  const dlpfEl = document.getElementById('dlpfSelect');
  if (!alphaEl || !dlpfEl) return;
  const alpha = parseFloat(alphaEl.value);
  const dlpf = parseInt(dlpfEl.value, 10);
  const alphaValEl = document.getElementById('alphaVal');
  if (alphaValEl) alphaValEl.textContent = alpha.toFixed(2);
  const dlpfMap = { 0: '260 Hz (Raw)', 2: '94 Hz', 3: '44 Hz', 4: '21 Hz', 5: '10 Hz (Walk)', 6: '5 Hz (Smooth)' };
  const dlpfLbl = document.getElementById('dlpfLabel');
  if (dlpfLbl) dlpfLbl.textContent = dlpfMap[dlpf] || (dlpf + '');

  if (imuFilterDebounce) clearTimeout(imuFilterDebounce);
  imuFilterDebounce = setTimeout(() => {
    fetch(`/api/pid?alpha=${alpha}&dlpf=${dlpf}`).catch(() => {});
  }, 100);
}

function drawPidChart() {
  const canvas = document.getElementById('pidChart');
  if (!canvas) return;
  const ctx = canvas.getContext('2d');
  const w = canvas.width, h = canvas.height;
  ctx.clearRect(0, 0, w, h);

  // Zero reference line
  ctx.strokeStyle = 'rgba(255,255,255,0.12)';
  ctx.beginPath();
  ctx.moveTo(0, h / 2);
  ctx.lineTo(w, h / 2);
  ctx.stroke();

  function plotSeries(arr, color) {
    if (arr.length < 2) return;
    ctx.strokeStyle = color;
    ctx.lineWidth = 2;
    ctx.beginPath();
    for (let i = 0; i < arr.length; i++) {
      const x = (i / (MAX_PID_PTS - 1)) * w;
      const y = (h / 2) - (arr[i] / 40.0) * (h * 0.45);
      if (i === 0) ctx.moveTo(x, y);
      else ctx.lineTo(x, y);
    }
    ctx.stroke();
  }

  plotSeries(pidHistPitch, '#f59e0b');
  plotSeries(pidHistOut, '#10b981');
}

function startPidTelemetryPoll() {
  if (pidPollTimer) clearInterval(pidPollTimer);
  fetch('/api/imu').then(r => r.json()).then(d => {
    updatePidUiFromData(d);
    if (typeof d.kp === 'number') {
      document.getElementById('kpSlider').value = d.kp;
      document.getElementById('kpVal').textContent = d.kp.toFixed(2);
      document.getElementById('kiSlider').value = d.ki;
      document.getElementById('kiVal').textContent = d.ki.toFixed(2);
      document.getElementById('kdSlider').value = d.kd;
      document.getElementById('kdVal').textContent = d.kd.toFixed(2);
      document.getElementById('dbSlider').value = d.deadband;
      document.getElementById('dbVal').textContent = d.deadband.toFixed(1) + '\u00B0';
    }
    if (typeof d.alpha === 'number') {
      const aEl = document.getElementById('alphaSlider');
      const aVal = document.getElementById('alphaVal');
      if (aEl) aEl.value = d.alpha;
      if (aVal) aVal.textContent = d.alpha.toFixed(2);
    }
    if (typeof d.dlpf === 'number') {
      const dlpfEl = document.getElementById('dlpfSelect');
      if (dlpfEl) dlpfEl.value = String(d.dlpf);
      const dlpfMap = { 0: '260 Hz (Raw)', 2: '94 Hz', 3: '44 Hz', 4: '21 Hz', 5: '10 Hz (Walk)', 6: '5 Hz (Smooth)' };
      const dlpfLbl = document.getElementById('dlpfLabel');
      if (dlpfLbl) dlpfLbl.textContent = dlpfMap[d.dlpf] || (d.dlpf + '');
    }
    if (typeof d.walkKp === 'number') {
      document.getElementById('walkKpSlider').value = d.walkKp;
      document.getElementById('walkKpVal').textContent = d.walkKp.toFixed(3);
      document.getElementById('walkKiSlider').value = d.walkKi;
      document.getElementById('walkKiVal').textContent = d.walkKi.toFixed(3);
      document.getElementById('walkKdSlider').value = d.walkKd;
      document.getElementById('walkKdVal').textContent = d.walkKd.toFixed(3);
      document.getElementById('walkTrimSlider').value = d.walkTrim;
      document.getElementById('walkTrimVal').textContent = d.walkTrim.toFixed(2);
    }
  }).catch(() => {});

  let imuPollBusy = false;
  pidPollTimer = setInterval(() => {
    if (imuPollBusy) return;
    imuPollBusy = true;
    fetch('/api/imu')
      .then(r => r.json())
      .then(updatePidUiFromData)
      .catch(() => {})
      .finally(() => { imuPollBusy = false; });
  }, 450);
}

function stopPidTelemetryPoll() {
  if (pidPollTimer) {
    clearInterval(pidPollTimer);
    pidPollTimer = null;
  }
}

function togglePidBalance() {
  haptic(18);
  if (activePidMode === 'imu_balance') {
    stop();
    activePidMode = '';
    document.getElementById('pidStartStopBtn').textContent = '▶️ 4-Leg PID Balance';
    showToast('4-Leg PID Balancing Stopped', '⏹️');
  } else {
    pose('imu_balance');
    activePidMode = 'imu_balance';
    document.getElementById('pidStartStopBtn').textContent = '⏹️ Stop 4-Leg PID';
    showToast('4-Leg PID Self-Balancing Active!', '⚖️');
  }
}

function toggleClimbMode() {
  haptic(20);
  const btn = document.getElementById('climbModeBtn');
  if (activePidMode === 'imu_climb') {
    stop();
    activePidMode = '';
    if (btn) btn.textContent = '⛰️ IMU Slope Climber';
    showToast('Slope Climber Stopped', '⏹️');
  } else {
    pose('imu_climb');
    activePidMode = 'imu_climb';
    if (btn) btn.textContent = '⏹️ Stop Climber';
    showToast('⛰️ IMU Slope & Obstacle Climber Active!', '⛰️');
  }
}

function toggleAdvImuMode(cmd, label) {
  haptic(20);
  if (activePidMode === cmd) {
    stop();
    activePidMode = '';
    showToast(label + ' Stopped', '⏹️');
  } else {
    pose(cmd);
    activePidMode = cmd;
    showToast(label + ' Active!', '🚀');
  }
}

function toggleTwoLegBalance(isDiy) {
  haptic(20);
  const targetCmd = isDiy ? 'imu_2leg_diy' : 'imu_2leg';
  if (activePidMode === targetCmd) {
    stop();
    activePidMode = '';
    showToast('2-Leg Tightrope Stopped', '⏹️');
  } else {
    pose(targetCmd);
    activePidMode = targetCmd;
    showToast(isDiy
      ? '🛠️ DIY 2-Leg Challenge Active! Slide Trim & Kp/Kd/Ki!'
      : '✨ Reference 2-Leg Tightrope Active!', '🦿');
  }
}

let diyTuneDebounce = null;
function updateDiySliders() {
  const kp = parseFloat(document.getElementById('diyKpSlider').value);
  const ki = parseFloat(document.getElementById('diyKiSlider').value);
  const kd = parseFloat(document.getElementById('diyKdSlider').value);
  const trim = parseFloat(document.getElementById('diyTrimSlider').value);

  document.getElementById('diyKpVal').textContent = kp.toFixed(2);
  document.getElementById('diyKiVal').textContent = ki.toFixed(2);
  document.getElementById('diyKdVal').textContent = kd.toFixed(2);
  document.getElementById('diyTrimVal').textContent = trim.toFixed(1) + '\u00B0';

  if (diyTuneDebounce) clearTimeout(diyTuneDebounce);
  diyTuneDebounce = setTimeout(() => {
    fetch(`/api/pid?diy_kp=${kp}&diy_ki=${ki}&diy_kd=${kd}&diy_trim=${trim}`).catch(() => {});
  }, 100);
}

function applyDiyPreset(kp, ki, kd, label) {
  haptic(16);
  document.getElementById('diyKpSlider').value = kp;
  document.getElementById('diyKiSlider').value = ki;
  document.getElementById('diyKdSlider').value = kd;
  updateDiySliders();
  const trim = parseFloat(document.getElementById('diyTrimSlider').value);
  fetch(`/api/pid?diy_kp=${kp}&diy_ki=${ki}&diy_kd=${kd}&diy_trim=${trim}&reset_i=1`)
    .then(r => r.json()).then(updatePidUiFromData).catch(() => {});
  showToast(label, '🛠️');
}

function toggleWalkPid(isDiy) {
  haptic(20);
  const targetCmd = isDiy ? 'imu_walk_diy' : 'imu_walk';
  if (activePidMode === targetCmd) {
    stop();
    activePidMode = '';
    showToast('Straight-Line Walk Stopped', '⏹️');
  } else {
    pose(targetCmd);
    activePidMode = targetCmd;
    showToast(isDiy
      ? '🛠️ DIY Straight Walk Active! Tune Kp/Kd/Ki & Stride Trim!'
      : '✨ Reference Straight Walk (Yaw Heading Lock) Active!', '🧭');
  }
}

let walkTuneDebounce = null;
function updateWalkSliders() {
  const kp = parseFloat(document.getElementById('walkKpSlider').value);
  const ki = parseFloat(document.getElementById('walkKiSlider').value);
  const kd = parseFloat(document.getElementById('walkKdSlider').value);
  const trim = parseFloat(document.getElementById('walkTrimSlider').value);

  document.getElementById('walkKpVal').textContent = kp.toFixed(3);
  document.getElementById('walkKiVal').textContent = ki.toFixed(3);
  document.getElementById('walkKdVal').textContent = kd.toFixed(3);
  document.getElementById('walkTrimVal').textContent = trim.toFixed(2);

  if (walkTuneDebounce) clearTimeout(walkTuneDebounce);
  walkTuneDebounce = setTimeout(() => {
    fetch(`/api/pid?walk_kp=${kp}&walk_ki=${ki}&walk_kd=${kd}&walk_trim=${trim}`).catch(() => {});
  }, 100);
}

function applyWalkPreset(kp, ki, kd, label) {
  haptic(16);
  document.getElementById('walkKpSlider').value = kp;
  document.getElementById('walkKiSlider').value = ki;
  document.getElementById('walkKdSlider').value = kd;
  updateWalkSliders();
  const trim = parseFloat(document.getElementById('walkTrimSlider').value);
  fetch(`/api/pid?walk_kp=${kp}&walk_ki=${ki}&walk_kd=${kd}&walk_trim=${trim}&reset_i=1`)
    .then(r => r.json()).then(updatePidUiFromData).catch(() => {});
  showToast(label, '🧭');
}

function flipWalkSteerSign() {
  haptic(15);
  fetch('/api/pid?flip_steer=1')
    .then(r => r.json()).then(d => {
      updatePidUiFromData(d);
      showToast('Steering Polarity Flipped (' + (d.steerSign >= 0 ? '+1' : '-1') + ')!', '🔁');
    }).catch(() => {});
}

function calibrateImuNow() {
  haptic(25);
  showToast('Calibrating Zero (0°, 0°)... keep robot still!', '🎯');
  fetch('/api/pid?cal=1').then(r => r.json()).then(d => {
    updatePidUiFromData(d);
    showToast('Zero Calibrated! Pitch=0.0°, Roll=0.0°', '✅');
  }).catch(() => {});
}

function resetPidIntegral() {
  haptic(15);
  fetch('/api/pid?reset_i=1').then(r => r.json()).then(d => {
    updatePidUiFromData(d);
    showToast('Integral Memory (I-Term) Reset to 0!', '🧹');
  }).catch(() => {});
}

let pidTuneDebounce = null;
function updatePidSliders() {
  const kp = parseFloat(document.getElementById('kpSlider').value);
  const ki = parseFloat(document.getElementById('kiSlider').value);
  const kd = parseFloat(document.getElementById('kdSlider').value);
  const db = parseFloat(document.getElementById('dbSlider').value);

  document.getElementById('kpVal').textContent = kp.toFixed(2);
  document.getElementById('kiVal').textContent = ki.toFixed(2);
  document.getElementById('kdVal').textContent = kd.toFixed(2);
  document.getElementById('dbVal').textContent = db.toFixed(1) + '\u00B0';

  if (pidTuneDebounce) clearTimeout(pidTuneDebounce);
  pidTuneDebounce = setTimeout(() => {
    fetch(`/api/pid?kp=${kp}&ki=${ki}&kd=${kd}&db=${db}`).catch(() => {});
  }, 120);
}

function applyPidPreset(kp, ki, kd, db, label) {
  haptic(16);
  document.getElementById('kpSlider').value = kp;
  document.getElementById('kiSlider').value = ki;
  document.getElementById('kdSlider').value = kd;
  document.getElementById('dbSlider').value = db;
  updatePidSliders();
  fetch(`/api/pid?kp=${kp}&ki=${ki}&kd=${kd}&db=${db}&reset_i=1`)
    .then(r => r.json()).then(updatePidUiFromData).catch(() => {});
  showToast('Preset: ' + label, '🎛️');
}

function uploadOtaBin() {
  const fileEl = document.getElementById('otaFileInput');
  const statusEl = document.getElementById('otaStatusText');
  const wrapEl = document.getElementById('otaProgressWrap');
  const barEl = document.getElementById('otaProgressBar');
  const btnEl = document.getElementById('otaUploadBtn');

  if (!fileEl || !fileEl.files || !fileEl.files.length) {
    showToast('Select a firmware.bin file first!', '📡');
    return;
  }
  const file = fileEl.files[0];
  const formData = new FormData();
  formData.append('update', file, file.name);

  wrapEl.style.display = 'block';
  barEl.style.width = '0%';
  btnEl.disabled = true;
  statusEl.textContent = 'Uploading firmware (0%)... Servos relaxed.';

  const xhr = new XMLHttpRequest();
  xhr.open('POST', '/api/ota', true);
  xhr.upload.onprogress = (ev) => {
    if (ev.lengthComputable) {
      const pct = Math.round((ev.loaded / ev.total) * 100);
      barEl.style.width = pct + '%';
      statusEl.textContent = `Flashing over Wi-Fi: ${pct}% (${Math.round(ev.loaded / 1024)} KB)`;
    }
  };
  xhr.onload = () => {
    btnEl.disabled = false;
    if (xhr.status === 200) {
      barEl.style.width = '100%';
      statusEl.textContent = '✅ Flash complete! Robot is rebooting (wait 5s)...';
      showToast('OTA Success! Rebooting...', '🚀');
      setTimeout(() => location.reload(), 5500);
    } else {
      statusEl.textContent = '❌ OTA failed: ' + xhr.responseText;
      showToast('OTA Upload Failed', '⚠️');
    }
  };
  xhr.onerror = () => {
    btnEl.disabled = false;
    statusEl.textContent = '✅ Uploaded! Robot is rebooting...';
    setTimeout(() => location.reload(), 5500);
  };
  xhr.send(formData);
}

// ================================================================
// 50Hz Endurance Stress-Test & Crash Counter Tab
// ================================================================
let testPollTimer = null;
let testPollBusy = false;
let stressTestRunning = false;

function startTestTabPoll() {
  fetchStressTestStatus();
  if (!testPollTimer) {
    testPollTimer = setInterval(fetchStressTestStatus, 500);
  }
}

function stopTestTabPoll() {
  if (testPollTimer) {
    clearInterval(testPollTimer);
    testPollTimer = null;
  }
  testPollBusy = false;
}

function updateStressUiFromData(d) {
  if (!d) return;
  stressTestRunning = !!d.active;

  const reasonEl = document.getElementById('testResetReasonBadge');
  if (reasonEl && d.resetReason) {
    reasonEl.textContent = d.resetReason;
  }

  const lastStepsEl = document.getElementById('testLastBootSteps');
  if (lastStepsEl) {
    lastStepsEl.textContent = Number(d.lastBootSteps || 0).toLocaleString() + ' steps';
  }
  const lastSubEl = document.getElementById('testLastBootSub');
  if (lastSubEl) {
    lastSubEl.textContent = `${Number(d.lastBootCycles || 0).toLocaleString()} Gait Cycles \u2022 ${d.lastBootSec || 0}s Walk Duration`;
  }
  const bestEl = document.getElementById('testBestSteps');
  if (bestEl) {
    bestEl.textContent = Number(d.bestSteps || 0).toLocaleString() + ' steps';
  }
  const crashEl = document.getElementById('testCrashCount');
  if (crashEl) {
    crashEl.textContent = Number(d.crashes || 0).toLocaleString();
  }

  const liveStepsEl = document.getElementById('testLiveSteps');
  if (liveStepsEl) liveStepsEl.textContent = Number(d.liveSteps || 0).toLocaleString();
  const liveCyclesEl = document.getElementById('testLiveCycles');
  if (liveCyclesEl) liveCyclesEl.textContent = Number(d.liveCycles || 0).toLocaleString();
  const liveSecEl = document.getElementById('testLiveSec');
  if (liveSecEl) liveSecEl.textContent = (d.liveSec || 0) + 's';

  const frameEl = document.getElementById('testFrameUs');
  if (frameEl) frameEl.textContent = `${d.frameUs || 0} \u00b5s / 20000 \u00b5s`;
  const tempEl = document.getElementById('testTempC');
  if (tempEl && d.tempC !== undefined) tempEl.textContent = `${Number(d.tempC).toFixed(1)} \u00b0C`;

  const stateBadge = document.getElementById('testRunStateBadge');
  const btn = document.getElementById('stressStartStopBtn');
  if (stressTestRunning) {
    if (stateBadge) {
      stateBadge.textContent = 'RUNNING 50Hz CPG';
      stateBadge.style.color = '#10b981';
    }
    if (btn) {
      btn.textContent = '⏹️ Stop 50Hz Stress Test';
      btn.style.background = 'linear-gradient(135deg, #f43f5e, #e11d48)';
    }
  } else {
    if (stateBadge) {
      stateBadge.textContent = 'Status: IDLE';
      stateBadge.style.color = 'var(--text-muted)';
    }
    if (btn) {
      btn.textContent = '▶️ Run 50Hz Smooth Gait Until Reset';
      btn.style.background = '';
    }
  }
}

function fetchStressTestStatus() {
  if (testPollBusy) return;
  testPollBusy = true;
  fetch('/api/stresstest')
    .then(r => r.json())
    .then(updateStressUiFromData)
    .catch(() => {})
    .finally(() => { testPollBusy = false; });
}

function toggleStressTest() {
  haptic(20);
  if (stressTestRunning) {
    fetch('/api/stresstest?stop=1')
      .then(r => r.json())
      .then(d => {
        updateStressUiFromData(d);
        setMood('Stopped & resting');
        showToast('Stopped 50Hz Stress Test', '⏹️');
      })
      .catch(() => {});
  } else {
    fetch('/api/stresstest?start=1')
      .then(r => r.json())
      .then(d => {
        updateStressUiFromData(d);
        setMood('50Hz Endurance Stress Test');
        showToast('50Hz Smooth Gait Running Until Reset!', '🏃‍♂️');
      })
      .catch(() => {});
  }
}

function clearStressCounter() {
  haptic(15);
  fetch('/api/stresstest?clear=1')
    .then(r => r.json())
    .then(d => {
      updateStressUiFromData(d);
      showToast('Reset Saved Crash Counter to 0', '🧹');
    })
    .catch(() => {});
}

// ================================================================
// Behavior Macro & Safe Leg-Keyframe Recorder
// ================================================================
let recIsRecording = false;
let recIsPlaying = false;

function updateRecorderUi(d) {
  if (!d) return;
  recIsRecording = !!d.recording;
  recIsPlaying = !!d.playing;

  const badge = document.getElementById('recStatusBadge');
  if (badge) {
    const sec = ((d.totalMs || 0) / 1000).toFixed(1);
    badge.textContent = recIsRecording
      ? `🔴 REC (${d.count} steps)`
      : (recIsPlaying ? `▶️ Playing #${(d.playIdx || 0) + 1}/${d.count}` : `${d.count || 0} steps (${sec}s)`);
    badge.style.color = recIsRecording ? '#f43f5e' : (recIsPlaying ? '#10b981' : '');
  }

  const recBtn = document.getElementById('recToggleBtn');
  if (recBtn) {
    recBtn.textContent = recIsRecording ? '⏹️ Stop Recording' : '🔴 Start Recording';
  }
  const playBtn = document.getElementById('recPlayBtn');
  if (playBtn) {
    playBtn.textContent = recIsPlaying ? '⏹️ Stop Replay' : '▶️ Replay Macro';
  }

  const box = document.getElementById('recTimelineBox');
  if (box) {
    if (!d.steps || !d.steps.length) {
      box.textContent = recIsRecording
        ? '🔴 Recording live... Drive Left/Right/Fwd/Rest/Wave now!'
        : 'Tap 🔴 Start Recording, then drive or trigger any pose!';
    } else {
      box.textContent = d.steps.map((s, idx) => {
        if (s.t === 1) return `${idx + 1}. 📸Pose(${(s.tr / 1000).toFixed(1)}s)`;
        const name = s.c || 'stop';
        return `${idx + 1}. ${name}(${(s.d / 1000).toFixed(1)}s)`;
      }).join(' → ');
    }
  }
}

function refreshRecorderStatus() {
  fetch('/api/recorder').then(r => r.json()).then(updateRecorderUi).catch(() => {});
}

function toggleBehaviorRecord() {
  haptic(20);
  const act = recIsRecording ? 'stop_rec' : 'start';
  fetch('/api/recorder?action=' + act)
    .then(r => r.json())
    .then(d => {
      updateRecorderUi(d);
      showToast(d.recording ? '🔴 Recording! Drive or tap poses now!' : `Saved ${d.count} steps to Flash!`, '🔴');
    })
    .catch(() => {});
}

function toggleBehaviorPlay() {
  haptic(20);
  const act = recIsPlaying ? 'stop_play' : 'play';
  fetch('/api/recorder?action=' + act)
    .then(r => r.json())
    .then(d => {
      updateRecorderUi(d);
      showToast(act === 'play' ? '▶️ Replaying Recorded Macro!' : 'Stopped Replay', '▶️');
    })
    .catch(() => {});
}

function captureLegKeyframe() {
  haptic(15);
  fetch('/api/recorder?action=keyframe&trans=650&hold=350')
    .then(r => r.json())
    .then(d => {
      updateRecorderUi(d);
      showToast('📸 Captured 8-Joint Leg Pose Keyframe!', '📸');
    })
    .catch(() => {});
}

function undoBehaviorStep() {
  haptic(12);
  fetch('/api/recorder?action=undo').then(r => r.json()).then(updateRecorderUi).catch(() => {});
}

function clearBehaviorSteps() {
  haptic(15);
  fetch('/api/recorder?action=clear')
    .then(r => r.json())
    .then(d => {
      updateRecorderUi(d);
      showToast('Cleared Recorded Macro', '🗑️');
    })
    .catch(() => {});
}

// ===================== Come Here (Wi-Fi signal homing) =====================
let homingRunning = false;
const HOMING_STATE_NAMES = { 0: 'Idle', 1: 'Walking toward you', 2: 'Arrived! 🎉', 3: 'Stopped (cancelled, signal lost or timed out)', 4: 'Looking around (scanning)' };

function steerTabVisible() {
  const t = document.getElementById('tab-control');
  return !!(t && t.classList.contains('active'));
}

function applyHomingUi(d) {
  homingRunning = !!d.running;
  const btn = document.getElementById('comeHereBtn');
  if (btn) {
    btn.textContent = homingRunning ? '🛑 Stop Coming' : '📍 Come Here';
    btn.style.background = homingRunning ? 'linear-gradient(135deg, #f43f5e, #e11d48)' : 'linear-gradient(135deg, #38bdf8, #0284c7)';
  }
  const st = document.getElementById('homingStateText');
  if (st) st.textContent = HOMING_STATE_NAMES[d.state] || 'Idle';
  const r = document.getElementById('homingRssiText');
  if (r) r.textContent = d.fresh ? (d.rssi + ' dBm') : '-- dBm';
  const src = document.getElementById('homingSourceText');
  if (src) {
    if (d.fresh) src.textContent = 'signal from ' + d.source + (d.source === 'phone' ? ' (' + d.stations + ' device' + (d.stations === 1 ? '' : 's') + ' on robot Wi-Fi)' : '');
    else src.textContent = d.stations > 0 ? 'waiting for a reading…' : 'no phone / controller connected';
  }
  const sl = document.getElementById('homingTargetSlider');
  if (sl && document.activeElement !== sl) {
    sl.value = d.target;
    document.getElementById('homingTargetVal').textContent = d.target;
  }
  const box = document.getElementById('homingScanBox');
  if (box) box.textContent = d.scan ? ('Last scan: ' + d.scan) : ('Last scan: —' + (d.imu ? '' : '   (no IMU found: turns are timed)'));
}

function pollHoming() {
  if (!steerTabVisible()) return;
  fetch('/api/homing').then(r => r.json()).then(applyHomingUi).catch(() => {});
}

function toggleComeHere() {
  haptic(20);
  const act = homingRunning ? 'stop=1' : 'start=1';
  setMood(homingRunning ? 'Stopped coming' : 'Coming to you!');
  showToast(homingRunning ? 'Stopped' : '📍 Coconut is coming to you!', '📍');
  fetch('/api/homing?' + act).then(r => r.json()).then(applyHomingUi).catch(() => {});
}

function setHomingTarget(v) {
  fetch('/api/homing?arrive=' + v).then(r => r.json()).then(applyHomingUi).catch(() => {});
}

// ===================== Sound commands (INMP441 microphone) =====================
let soundEnabled = true;

function applyMicUi(d) {
  soundEnabled = !!d.enabled;
  const st = document.getElementById('micStateText');
  if (st) {
    if (!d.running) st.textContent = 'Mic not running';
    else if (!d.signal) st.textContent = '⚠️ Mic gives silence - check SD wire';
    else if (!d.enabled) st.textContent = 'Mic OK - commands off';
    else st.textContent = d.listening ? '👂 Listening' : '🙉 Paused (robot moving)';
  }
  const pct = Math.max(0, Math.min(100, (d.level + 90) / 90 * 100));
  const bar = document.getElementById('micLevelBar');
  if (bar) bar.style.width = pct.toFixed(0) + '%';
  const thr = Math.max(0, Math.min(100, (d.floor + d.threshold + 90) / 90 * 100));
  const mark = document.getElementById('micThreshMark');
  if (mark) mark.style.left = thr.toFixed(0) + '%';
  const lv = document.getElementById('micLevelText');
  if (lv) lv.textContent = d.running ? (d.level.toFixed(0) + ' dB') : '-- dB';
  const tb = document.getElementById('micToggleBtn');
  if (tb) tb.textContent = d.enabled ? '🎤 Sound commands: ON' : '🔇 Sound commands: OFF';
  const bt = document.getElementById('micBurstText');
  if (bt) bt.textContent = 'bursts: ' + d.bursts + (d.bursts > 0 ? ' ' + '●'.repeat(Math.min(d.bursts, 6)) : '');
  const last = document.getElementById('micLastText');
  if (last) {
    if (d.lastCount > 0) last.textContent = 'Last: ' + d.lastCount + ' burst' + (d.lastCount === 1 ? '' : 's') + ' → ' + d.lastCommand + '  (' + Math.round(d.lastAgoMs / 1000) + ' s ago)';
    else last.textContent = 'No sound command yet';
  }
  if (d.map) {
    const m2 = document.getElementById('micMap2'); if (m2) m2.textContent = d.map['2'];
    const m3 = document.getElementById('micMap3'); if (m3) m3.textContent = d.map['3'];
    const m4 = document.getElementById('micMap4'); if (m4) m4.textContent = d.map['4'];
  }
}

function pollMic() {
  if (!steerTabVisible()) return;
  fetch('/api/mic').then(r => r.json()).then(applyMicUi).catch(() => {});
}

function toggleSoundCommands() {
  haptic(15);
  fetch('/api/mic?enable=' + (soundEnabled ? '0' : '1')).then(r => r.json()).then(d => {
    applyMicUi(d);
    showToast(d.enabled ? '🎤 Sound commands ON' : '🔇 Sound commands OFF', '🎤');
  }).catch(() => {});
}

// ===================== Brain tab: phone voice, taught words, crazy modes =====================
function brainTabVisible() {
  const t = document.getElementById('tab-brain');
  return !!(t && t.classList.contains('active'));
}

// ---- Talk to Coconut (keyboard dictation / typing) ----
let sayConsumed = 0;
let sayTimer = null;

function sayLogLine(who, text) {
  const box = document.getElementById('sayLog');
  if (!box) return;
  if (!box.dataset.started) { box.textContent = ''; box.dataset.started = '1'; }
  const line = document.createElement('div');
  line.textContent = (who === 'you' ? '🧑 ' : '🥥 ') + text;
  if (who !== 'you') line.style.color = 'var(--text-primary)';
  box.appendChild(line);
  while (box.childNodes.length > 14) box.removeChild(box.firstChild);
  box.scrollTop = box.scrollHeight;
}

function sendSay(text) {
  text = (text || '').trim();
  if (!text) return;
  haptic(12);
  sayLogLine('you', text);
  fetch('/api/say?text=' + encodeURIComponent(text)).then(r => r.json()).then(d => {
    sayLogLine('robot', d.ok ? ('OK → ' + d.command) : "🤔 I don't know that one");
  }).catch(() => sayLogLine('robot', '(no answer from robot)'));
}

function flushSay() {
  const el = document.getElementById('sayInput');
  if (!el) return;
  if (el.value.length < sayConsumed) sayConsumed = 0;         // text was edited / replaced
  const fresh = el.value.slice(sayConsumed);
  sayConsumed = el.value.length;
  if (fresh.trim()) sendSay(fresh);
  if (el.value.length > 120) { el.value = ''; sayConsumed = 0; }
}

function onSayInput() {
  clearTimeout(sayTimer);
  sayTimer = setTimeout(flushSay, 900);                        // send ~1 s after the words stop arriving
}

function saySendNow() {
  clearTimeout(sayTimer);
  flushSay();
  const el = document.getElementById('sayInput');
  if (el) { el.value = ''; sayConsumed = 0; }
}

function onSayKey(e) {
  if (e.key === 'Enter') { e.preventDefault(); saySendNow(); }
}

// Hands-free speech recognition: only offered when the browser allows it on this page
// (needs a secure page; on plain http://192.168.4.1 most phones only allow the keyboard mic).
const SpeechRec = window.SpeechRecognition || window.webkitSpeechRecognition;
let handsFree = null;
let handsFreeOn = false;

function toggleHandsFree() {
  const btn = document.getElementById('handsFreeBtn');
  if (handsFreeOn) {
    handsFreeOn = false;
    try { handsFree.stop(); } catch (e) {}
    btn.textContent = '🎙️ Hands-free listening: OFF';
    return;
  }
  handsFree = new SpeechRec();
  handsFree.continuous = true;
  handsFree.interimResults = false;
  handsFree.lang = 'en-US';
  handsFree.onresult = (ev) => {
    for (let i = ev.resultIndex; i < ev.results.length; i++) if (ev.results[i].isFinal) sendSay(ev.results[i][0].transcript);
  };
  handsFree.onerror = (ev) => { sayLogLine('robot', 'hands-free: ' + ev.error + ' (use the keyboard mic instead)'); };
  handsFree.onend = () => { if (handsFreeOn) { try { handsFree.start(); } catch (e) {} } };
  try {
    handsFree.start();
    handsFreeOn = true;
    btn.textContent = '🎙️ Hands-free listening: ON';
  } catch (e) {
    sayLogLine('robot', 'hands-free is not available here (use the keyboard mic)');
  }
}

// ---- Taught words (robot mic) ----
const VOICE_CMDS = ['party', 'forward', 'backward', 'left', 'right', 'stop', 'stand', 'rest', 'pack', 'come', 'dance', 'wave', 'bow', 'jump',
  'wiggle', 'spin_left', 'cpg_trot', 'army_crawl', 'tiptoe', 'zombie', 'salsa', 'sprinkler', 'moonwalk', 'dead', 'beat', 'echo', 'alive_on', 'alive_off'];
let voiceRowsBuilt = false;
let voiceSeenSeq = -1;

function voiceSetSlot(i) {
  const n = document.getElementById('vsName' + i).value;
  const c = document.getElementById('vsCmd' + i).value;
  fetch('/api/voice?set=' + i + '&name=' + encodeURIComponent(n) + '&cmd=' + encodeURIComponent(c)).catch(() => {});
}

function voiceTeach(i) {
  haptic(18);
  const n = document.getElementById('vsName' + i).value.trim();
  if (!n) { showToast('Give the word a name first', '🎓'); return; }
  showToast('Say "' + n + '" now!', '🎓');
  fetch('/api/voice?teach=' + i).then(r => r.json()).then(applyVoiceUi).catch(() => {});
}

function voiceForget(i) {
  haptic(12);
  fetch('/api/voice?clear=' + i).then(r => r.json()).then(applyVoiceUi).catch(() => {});
}

function buildVoiceRows(d) {
  const wrap = document.getElementById('voiceSlots');
  if (!wrap) return;
  wrap.innerHTML = '';
  d.slots.forEach((sl, i) => {
    const row = document.createElement('div');
    row.style.cssText = 'display:grid; grid-template-columns: 1.3fr 1fr auto auto; gap:5px; align-items:center;';
    const opts = VOICE_CMDS.map(c => '<option value="' + c + '">' + c + '</option>').join('');
    row.innerHTML =
      '<input type="text" id="vsName' + i + '" placeholder="word ' + (i + 1) + '" maxlength="22" style="font-size:12px; padding:7px 6px; border-radius:8px; background:#191614; color:var(--text-primary); border:1px solid rgba(255,235,215,0.2); min-width:0;">' +
      '<select id="vsCmd' + i + '" style="font-size:11.5px; padding:7px 2px; border-radius:8px; background:#191614; color:var(--text-primary); border:1px solid rgba(255,235,215,0.2); min-width:0;"><option value="">(none)</option>' + opts + '</select>' +
      '<button class="btn-secondary" id="vsTeach' + i + '" style="font-size:11px; padding:7px 8px; width:auto; white-space:nowrap;">🎓 0/3</button>' +
      '<button class="btn-secondary" id="vsForget' + i + '" style="font-size:11px; padding:7px 8px; width:auto;">🗑️</button>';
    wrap.appendChild(row);
    const nameEl = document.getElementById('vsName' + i), cmdEl = document.getElementById('vsCmd' + i);
    nameEl.value = sl.name;
    cmdEl.value = sl.cmd;
    nameEl.onchange = () => voiceSetSlot(i);
    cmdEl.onchange = () => voiceSetSlot(i);
    document.getElementById('vsTeach' + i).onclick = () => voiceTeach(i);
    document.getElementById('vsForget' + i).onclick = () => voiceForget(i);
  });
  voiceRowsBuilt = true;
}

function applyVoiceUi(d) {
  if (!d || !d.slots) return;
  if (!voiceRowsBuilt) buildVoiceRows(d);
  d.slots.forEach((sl, i) => {
    const b = document.getElementById('vsTeach' + i);
    if (!b) return;
    const teachingThis = (d.teach === i);
    b.textContent = teachingThis ? '👂 say it!' : ('🎓 ' + sl.n + '/3');
    b.style.borderColor = teachingThis ? '#fbbf24' : (sl.n >= 3 ? 'rgba(52,211,153,0.7)' : '');
  });
  const st = document.getElementById('voiceStateText');
  if (st) {
    if (!d.ready) st.textContent = 'Robot mic not available';
    else if (!d.mic) st.textContent = '⚠️ mic gives silence';
    else if (d.teach >= 0) st.textContent = '🎓 Say "' + d.slots[d.teach].name + '" now';
    else if (d.inSpeech) st.textContent = '🗣️ hearing speech…';
    else st.textContent = d.listening ? '👂 Listening' : '🙉 Paused (robot moving)';
  }
  const sl = document.getElementById('voiceStrictSlider');
  if (sl && document.activeElement !== sl) { sl.value = d.strict; document.getElementById('voiceStrictVal').textContent = d.strict; }
  const box = document.getElementById('voiceEventBox');
  if (box && d.evt && d.evt.seq !== voiceSeenSeq) {
    voiceSeenSeq = d.evt.seq;
    const nm = (d.evt.slot >= 0 && d.slots[d.evt.slot]) ? d.slots[d.evt.slot].name : '?';
    if (d.evt.seq === 0) box.textContent = 'Nothing heard yet';
    else if (d.evt.type === 2) box.textContent = '🎓 Learned an example of "' + nm + '"';
    else if (d.evt.type === 3) box.textContent = 'Too short to be a word (a clap or click)';
    else if (d.evt.type === 4) box.textContent = 'Too long to be one word (talking or music)';
    else if (d.evt.type === 1 && d.evt.slot < 0) box.textContent = 'Heard speech, but no words are taught yet';
    else if (d.evt.type === 1) box.textContent = (d.evt.ok ? '✅ Heard "' : '❌ Not sure. Closest: "') + nm + '"  distance ' + d.evt.dist + ' (limit ' + d.strict + ')' + (d.evt.second > 0 ? ', runner-up ' + d.evt.second : '');
  }
}

function pollVoice() {
  if (!brainTabVisible()) return;
  fetch('/api/voice').then(r => r.json()).then(applyVoiceUi).catch(() => {});
}

// ---- Crazy modes ----
let aliveOn = false;

function applyBrainUi(d) {
  aliveOn = !!d.alive;
  const b = document.getElementById('aliveBtn');
  if (b) {
    b.textContent = aliveOn ? ('🐶 Alive Mode: ON  (' + d.mood + ')') : '🐶 Alive Mode: OFF';
    b.style.background = aliveOn ? 'linear-gradient(135deg, #f59e0b, #ea580c)' : '';
  }
  const st = document.getElementById('brainStateText');
  if (st) st.textContent = d.command ? ('running: ' + d.command) : 'idle';
  const bt = document.getElementById('beatText');
  if (bt) bt.textContent = (d.beat.status !== 'idle' || d.beat.bpm > 0) ? ('[' + d.beat.status + (d.beat.bpm > 0 ? ', ' + d.beat.bpm + ' BPM' : '') + ']') : '';
  const et = document.getElementById('echoText');
  if (et) et.textContent = d.echo.status !== 'idle' ? ('[' + d.echo.status + ']') : '';
}

function pollBrain() {
  if (!brainTabVisible()) return;
  fetch('/api/brain').then(r => r.json()).then(applyBrainUi).catch(() => {});
}

function toggleAlive() {
  haptic(18);
  fetch('/api/brain?alive=' + (aliveOn ? '0' : '1')).then(r => r.json()).then(d => {
    applyBrainUi(d);
    showToast(d.alive ? '🐶 Coconut is alive!' : 'Alive mode off', '🐶');
  }).catch(() => {});
}

document.addEventListener('DOMContentLoaded', () => {
  if (SpeechRec && window.isSecureContext) {
    const hb = document.getElementById('handsFreeBtn');
    if (hb) hb.style.display = '';
  }
  setInterval(pollVoice, 500);
  setInterval(pollBrain, 900);
  setTimeout(refreshRecorderStatus, 400);
  setTimeout(pollHoming, 600);
  setTimeout(pollMic, 800);
  setInterval(pollHoming, 400);
  setInterval(pollMic, 300);
});
</script>
</body>
</html>
)rawliteral";