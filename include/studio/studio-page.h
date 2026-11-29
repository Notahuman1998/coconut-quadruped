#ifndef SESAME_STUDIO_PAGE_H
#define SESAME_STUDIO_PAGE_H

// The beginner page served at http://192.168.4.1/studio (see studio-api.h).
// Plain HTML + JavaScript, no internet needed. The guards are NOT here: the robot
// checks everything again (studio/move-studio.h). The page only explains them.

const char studio_html[] PROGMEM = R"studio(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
<meta name="theme-color" content="#12100e">
<title>Coconut Studio</title>
<style>
:root{
  --bg:#12100e;
  --panel:#1c1815;
  --panel2:#25201c;
  --ink:#faf7f2;
  --muted:#a89f95;
  --line:#362f29;
  --border:rgba(255,235,215,.09);
  --border-hi:rgba(255,235,215,.18);
  --acc:#f59e0b;
  --acc-hi:#fbbf24;
  --acc-lo:#d97706;
  --acc2:#2f2313;
  --acc-glow:rgba(245,158,11,.26);
  --ok:#34d399;
  --ok2:#112b22;
  --warn:#fbbf24;
  --warn2:#332610;
  --bad:#fb7185;
  --bad2:#36161f;
  --floor:#34d399;
  --mono:ui-monospace,SFMono-Regular,Menlo,Monaco,Consolas,monospace;
}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html{color-scheme:dark}
body{
  margin:0;
  min-height:100vh;
  background:radial-gradient(ellipse 85% 45% at 50% 0%,#2d2217 0%,#161311 48%,#100e0d 100%);
  background-attachment:fixed;
  color:var(--ink);
  font:14.5px/1.55 -apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,"Helvetica Neue",sans-serif;
  -webkit-font-smoothing:antialiased;
}
.wrap{max-width:1120px;margin:0 auto;padding:18px 18px 72px}

/* Top Bar */
header{
  display:flex;flex-wrap:wrap;align-items:center;justify-content:space-between;gap:14px;
  padding:14px 18px;
  background:rgba(28,24,21,.82);
  backdrop-filter:blur(14px);-webkit-backdrop-filter:blur(14px);
  border:1px solid var(--border);
  border-radius:20px;
  box-shadow:0 10px 30px rgba(0,0,0,.35),inset 0 1px 0 rgba(255,255,255,.04);
}
.brand{display:flex;align-items:center;gap:12px}
.logo{
  width:44px;height:44px;border-radius:14px;flex:0 0 auto;
  display:grid;place-items:center;font-size:24px;
  background:linear-gradient(145deg,rgba(245,158,11,.22),rgba(217,119,6,.08));
  border:1px solid rgba(245,158,11,.35);
  box-shadow:0 4px 16px var(--acc-glow);
}
h1{font-size:20px;font-weight:750;letter-spacing:-.02em;margin:0;line-height:1.2}
h2{
  font-size:16px;font-weight:700;letter-spacing:-.01em;margin:0 0 10px;
  display:flex;align-items:center;gap:9px;color:var(--ink);
}
h3{
  font-size:13.5px;font-weight:700;letter-spacing:.01em;margin:16px 0 8px;
  color:#e7dfd5;
}
.step{
  display:inline-grid;place-items:center;width:24px;height:24px;border-radius:8px;
  background:linear-gradient(135deg,var(--acc),var(--acc-lo));
  color:#1a1207;font-size:12.5px;font-weight:800;flex:0 0 auto;
  box-shadow:0 2px 10px var(--acc-glow);
}
a{color:var(--acc);text-decoration:none}
a:hover{color:var(--acc-hi)}
.backlink{
  display:inline-flex;align-items:center;gap:5px;
  padding:6px 12px;border-radius:999px;
  background:var(--panel2);border:1px solid var(--border);
  color:var(--ink);font-size:12.5px;font-weight:600;
  transition:border-color .15s,background .15s,transform .12s;
}
.backlink:hover{border-color:var(--acc);background:var(--acc2);color:var(--acc-hi);transform:translateY(-1px)}
.muted{color:var(--muted)}
.small{font-size:12.5px}
p{margin:0 0 10px}
code{
  font-family:var(--mono);font-size:12px;
  background:var(--panel2);border:1px solid var(--border);
  color:var(--acc-hi);padding:1px 6px;border-radius:6px;
}

.status{
  display:inline-flex;align-items:center;gap:6px;
  font-size:12.5px;font-weight:600;padding:6px 12px;border-radius:999px;
  background:var(--panel2);border:1px solid var(--border);color:#e7dfd5;
}

/* Segmented Tabs */
.tabs{
  display:flex;gap:6px;flex-wrap:wrap;margin:16px 0;padding:5px;
  background:rgba(28,24,21,.75);
  border:1px solid var(--border);border-radius:16px;
  box-shadow:inset 0 1px 2px rgba(0,0,0,.35);
}
.tab{
  flex:1 1 auto;min-width:120px;
  border:1px solid transparent;background:transparent;color:var(--muted);
  padding:9px 15px;border-radius:12px;
  font:inherit;font-size:13.5px;font-weight:650;cursor:pointer;
  transition:all .16s ease;text-align:center;
}
.tab:hover{color:var(--ink);background:rgba(255,255,255,.04)}
.tab[aria-selected=true]{
  background:linear-gradient(135deg,var(--acc),var(--acc-lo));
  color:#1a1207;font-weight:750;
  box-shadow:0 4px 16px var(--acc-glow);
}

/* Cards & Layout */
.card{
  background:rgba(28,24,21,.86);
  backdrop-filter:blur(10px);-webkit-backdrop-filter:blur(10px);
  border:1px solid var(--border);
  border-radius:18px;padding:18px;margin-bottom:14px;
  box-shadow:0 8px 26px rgba(0,0,0,.28),inset 0 1px 0 rgba(255,255,255,.035);
}
.grid{display:grid;grid-template-columns:minmax(0,1.04fr) minmax(0,1fr);gap:14px;align-items:start}
@media (max-width:860px){.grid{grid-template-columns:minmax(0,1fr)}}

/* Blueprint SVG Stage */
.stage{
  position:relative;
  background:
    radial-gradient(rgba(255,232,205,.09) 1px,transparent 1px),
    linear-gradient(180deg,#151210 0%,#110f0d 100%);
  background-size:18px 18px,100% 100%;
  border:1px solid var(--border);
  border-radius:14px;padding:12px;margin:10px 0;
  box-shadow:inset 0 2px 14px rgba(0,0,0,.45);
}
.stage-foot{
  margin-top:8px;padding:7px 11px;border-radius:10px;
  background:rgba(255,255,255,.03);border:1px solid var(--border);
  font-size:12.5px;color:var(--muted);text-align:center;
}

/* Buttons */
.btn{
  display:inline-flex;align-items:center;justify-content:center;gap:5px;
  border:1px solid var(--border-hi);
  background:var(--panel2);color:var(--ink);
  padding:8px 13px;border-radius:10px;
  font:inherit;font-size:13px;font-weight:650;cursor:pointer;
  transition:transform .1s ease,background .15s,border-color .15s,box-shadow .15s;
}
.btn:hover:not(:disabled){
  border-color:var(--acc);background:#2e261f;transform:translateY(-1px);
}
.btn:active:not(:disabled){transform:translateY(0)}
.btn.main{
  background:linear-gradient(135deg,var(--acc),var(--acc-lo));
  border-color:transparent;color:#1a1207;font-weight:750;
  box-shadow:0 4px 14px var(--acc-glow);
}
.btn.main:hover:not(:disabled){
  background:linear-gradient(135deg,var(--acc-hi),var(--acc));
  box-shadow:0 6px 20px rgba(245,158,11,.38);
}
.btn.red{
  border-color:rgba(251,113,133,.35);background:rgba(251,113,133,.1);color:var(--bad);
}
.btn.red:hover:not(:disabled){
  border-color:var(--bad);background:rgba(251,113,133,.2);
}
.btn:disabled{opacity:.42;cursor:default}

.row{display:flex;flex-wrap:wrap;align-items:center;gap:8px}
.livebar{
  display:flex;flex-wrap:wrap;align-items:center;justify-content:space-between;gap:10px;
  padding:10px 12px;margin:10px 0 12px;border-radius:12px;
  background:var(--panel2);border:1px solid var(--border);
}
.livebar label{display:inline-flex;align-items:center;gap:8px;cursor:pointer;font-size:13px;color:#e7dfd5}

/* Custom Toggle Checkbox & Radio */
input[type=checkbox]{
  appearance:none;-webkit-appearance:none;
  width:38px;height:22px;border-radius:999px;position:relative;flex:0 0 auto;
  background:#362f29;border:1px solid var(--border-hi);cursor:pointer;
  transition:background .18s,border-color .18s;margin:0;
}
input[type=checkbox]::after{
  content:"";position:absolute;top:2px;left:2px;width:16px;height:16px;border-radius:50%;
  background:#d6cfc7;transition:transform .18s ease,background .18s;
}
input[type=checkbox]:checked{background:var(--ok);border-color:var(--ok)}
input[type=checkbox]:checked::after{transform:translateX(16px);background:#0c221a}

input[type=radio]{accent-color:var(--acc);cursor:pointer;margin:0 4px 0 0}
.mode-pill{
  display:inline-flex;align-items:center;gap:5px;
  padding:6px 11px;border-radius:999px;cursor:pointer;
  background:var(--panel2);border:1px solid var(--border);
  font-size:12.5px;color:#e7dfd5;transition:border-color .15s,background .15s;
}
.mode-pill:has(input:checked){border-color:var(--acc);background:var(--acc2);color:var(--acc-hi);font-weight:650}

/* Leg Slider Cards */
.legs{display:grid;grid-template-columns:1fr 1fr;gap:10px}
@media (max-width:520px){.legs{grid-template-columns:1fr}}
.leg{
  background:var(--panel2);border:1px solid var(--border);
  border-radius:14px;padding:11px 13px;
  transition:border-color .15s;
}
.leg:hover{border-color:var(--border-hi)}
.leg b{
  display:flex;align-items:center;gap:6px;
  font-size:13.5px;color:var(--ink);margin-bottom:4px;
}
.leg b::before{
  content:"";width:7px;height:7px;border-radius:50%;background:var(--acc);
}
label.sl{
  display:flex;align-items:center;justify-content:space-between;gap:8px;
  font-size:12px;color:var(--muted);margin:8px 0 4px;
}
label.sl span,label.sl b{
  font-family:var(--mono);font-variant-numeric:tabular-nums;
  font-size:11.5px;font-weight:700;color:var(--acc-hi);
  background:var(--acc2);border:1px solid rgba(245,158,11,.28);
  padding:1px 8px;border-radius:999px;white-space:nowrap;
}

/* Custom Range Sliders */
input[type=range]{
  -webkit-appearance:none;appearance:none;width:100%;height:6px;
  border-radius:999px;background:#342d27;outline:none;margin:4px 0 2px;cursor:pointer;
}
input[type=range]::-webkit-slider-thumb{
  -webkit-appearance:none;appearance:none;width:18px;height:18px;border-radius:50%;
  background:linear-gradient(135deg,var(--acc-hi),var(--acc));
  border:2px solid #1a1207;box-shadow:0 0 0 2px rgba(245,158,11,.35),0 2px 6px rgba(0,0,0,.45);
  cursor:pointer;transition:transform .1s ease;
}
input[type=range]::-webkit-slider-thumb:hover{transform:scale(1.12)}
input[type=range]::-moz-range-thumb{
  width:18px;height:18px;border-radius:50%;
  background:linear-gradient(135deg,var(--acc-hi),var(--acc));
  border:2px solid #1a1207;box-shadow:0 0 0 2px rgba(245,158,11,.35);cursor:pointer;
}

/* Inputs & Selects */
input[type=number],input[type=text],select{
  background:#151210;color:var(--ink);
  border:1px solid var(--border-hi);border-radius:9px;
  padding:7px 10px;font:inherit;font-size:13px;max-width:100%;
  outline:none;transition:border-color .15s,box-shadow .15s;
}
input[type=number]:focus,input[type=text]:focus,select:focus{
  border-color:var(--acc);box-shadow:0 0 0 3px var(--acc-glow);
}
input[type=number]{width:78px;font-family:var(--mono);font-variant-numeric:tabular-nums}
.field{
  display:inline-flex;align-items:center;gap:6px;
  font-size:12.5px;color:var(--muted);
}

/* Frame Timeline */
#frames{margin-top:10px}
.frame{
  display:flex;flex-wrap:wrap;align-items:center;gap:8px;
  background:var(--panel2);border:1px solid var(--border);
  border-radius:12px;padding:9px 11px;margin:7px 0;
  transition:border-color .15s,background .15s;
}
.frame.cur{border-color:var(--acc);background:var(--acc2);box-shadow:0 0 0 1px rgba(245,158,11,.25)}
.frame label.small{display:inline-flex;align-items:center;gap:5px;color:var(--muted)}
.frame>span:last-child{display:inline-flex;gap:4px;margin-left:auto}
.frame .btn{padding:5px 8px;font-size:12.5px;border-radius:8px;min-width:30px}
.frame input[type=number]{width:68px;padding:4px 7px;font-size:12.5px}
.num{
  display:inline-grid;place-items:center;min-width:24px;height:24px;padding:0 6px;
  border-radius:7px;background:#151210;border:1px solid var(--border);
  font-family:var(--mono);font-size:12px;font-weight:750;color:var(--acc-hi);
}
.badge{font-size:11.5px;font-weight:650;padding:3px 9px;border-radius:999px;white-space:nowrap}
.b-ok{background:var(--ok2);color:var(--ok);border:1px solid rgba(52,211,153,.28)}
.b-warn{background:var(--warn2);color:var(--warn);border:1px solid rgba(251,191,36,.3)}
.b-bad{background:var(--bad2);color:var(--bad);border:1px solid rgba(251,113,133,.3)}

/* Notes / Alerts */
.note{
  border-radius:11px;padding:10px 12px;margin:10px 0 4px;
  font-size:13px;line-height:1.45;border:1px solid transparent;
}
.n-ok{background:var(--ok2);border-color:rgba(52,211,153,.3);color:#c7f9e5}
.n-warn{background:var(--warn2);border-color:rgba(251,191,36,.32);color:#fde68a}
.n-bad{background:var(--bad2);border-color:rgba(251,113,133,.32);color:#fecdd3}

/* SVGs */
svg{max-width:100%;height:auto;display:block}
#robot{max-width:310px;margin:0 auto}
svg text{fill:var(--ink);font:12px -apple-system,BlinkMacSystemFont,"Segoe UI",sans-serif}
svg text.small{font-size:11px}
svg text.muted{fill:var(--muted)}

/* Saved Move Slots */
.slot{
  display:flex;flex-wrap:wrap;align-items:center;gap:8px;
  background:var(--panel2);border:1px solid var(--border);
  border-radius:11px;padding:8px 11px;margin:6px 0;
  transition:border-color .15s;
}
.slot:hover{border-color:var(--border-hi)}
.slot b{
  font-family:var(--mono);font-size:12px;
  color:var(--acc-hi);background:var(--acc2);
  border:1px solid rgba(245,158,11,.28);padding:2px 7px;border-radius:6px;
}
.slot .btn{padding:5px 10px;font-size:12.5px}

/* Controller Palette & Mapping */
.chips{display:flex;flex-wrap:wrap;gap:7px}
.chip{
  border:1px solid var(--border-hi);background:var(--panel2);color:var(--ink);
  border-radius:999px;padding:6px 12px;font:inherit;font-size:13px;font-weight:550;
  cursor:grab;user-select:none;transition:all .14s ease;
}
.chip:hover{border-color:var(--acc);background:#2e251d;transform:translateY(-1px)}
.chip:active{cursor:grabbing}
.chip.sel{
  background:linear-gradient(135deg,var(--acc),var(--acc-lo));
  border-color:transparent;color:#1a1207;font-weight:750;
  box-shadow:0 3px 12px var(--acc-glow);
}
.chip.custom{border-color:rgba(245,158,11,.55);color:var(--acc-hi);background:var(--acc2)}
.chip.custom.sel{color:#1a1207}

.map{display:grid;grid-template-columns:repeat(auto-fill,minmax(148px,1fr));gap:8px;margin-top:6px}
.slotbtn{
  background:var(--panel2);border:1px dashed var(--border-hi);
  border-radius:12px;padding:9px 11px;cursor:pointer;min-height:54px;
  transition:all .14s ease;
}
.slotbtn:hover{border-style:solid;border-color:rgba(245,158,11,.5);background:#2a231d}
.slotbtn .bn{font-weight:750;font-size:13.5px;color:var(--ink)}
.slotbtn .bc{font-size:12.5px;color:var(--muted);margin-top:2px}
.slotbtn.sel,.slotbtn.over{border-style:solid;border-color:var(--acc);background:var(--acc2);box-shadow:0 0 0 2px var(--acc-glow)}
.slotbtn.changed .bc{color:var(--acc-hi);font-weight:650}
.slotbtn.flash{border-style:solid;border-color:var(--ok);background:var(--ok2);box-shadow:0 0 14px rgba(52,211,153,.35)}

.pb{cursor:pointer;transition:opacity .12s}
.pb rect,.pb circle{fill:var(--panel2);stroke:var(--line);stroke-width:2;transition:fill .12s,stroke .12s}
.pb:hover rect,.pb:hover circle{stroke:var(--acc);fill:#2c241c}
.pb.sel rect,.pb.sel circle,.pb.over rect,.pb.over circle{stroke:var(--acc);fill:var(--acc2);stroke-width:2.5}
.pb.flash rect,.pb.flash circle{stroke:var(--ok);fill:var(--ok2);stroke-width:2.5}
.fixed rect,.fixed circle{fill:#181512;stroke:var(--line);stroke-dasharray:4 3}

/* Guards Grid */
#guardList{display:grid;grid-template-columns:repeat(auto-fill,minmax(300px,1fr));gap:10px;margin-top:12px}
.guard{
  display:flex;gap:12px;align-items:flex-start;
  background:var(--panel2);border:1px solid var(--border);
  border-radius:14px;padding:13px 14px;
}
.guard .gi{
  width:40px;height:40px;border-radius:11px;flex:0 0 auto;
  display:grid;place-items:center;font-size:20px;
  background:var(--acc2);border:1px solid rgba(245,158,11,.25);
}
.guard b{display:block;font-size:14px;margin-bottom:3px;color:var(--ink)}
.guard .small{color:var(--muted);line-height:1.5}

/* Tables, Code, Details, Matrices */
details{
  margin-top:12px;background:var(--panel2);border:1px solid var(--border);
  border-radius:12px;padding:10px 13px;
}
summary{cursor:pointer;font-weight:650;color:#e7dfd5;list-style:none;display:flex;align-items:center;gap:6px}
summary::-webkit-details-marker{display:none}
summary::before{content:"▸";color:var(--acc);font-size:12px;transition:transform .15s}
details[open] summary::before{transform:rotate(90deg)}
details[open] summary{margin-bottom:10px}

.tablewrap{overflow-x:auto;border:1px solid var(--border);border-radius:11px;margin:8px 0;background:#151210}
table{border-collapse:collapse;width:100%}
th,td{text-align:left;padding:7px 10px;border-bottom:1px solid var(--border);vertical-align:top}
tr:last-child td{border-bottom:0}
th{color:var(--muted);font-weight:650;font-size:12px;background:rgba(255,255,255,.025)}
td b{color:var(--acc-hi);font-family:var(--mono);font-variant-numeric:tabular-nums}

pre{
  background:#14110f;border:1px solid var(--border);border-left:3px solid var(--acc);
  border-radius:10px;padding:10px 13px;overflow-x:auto;margin:8px 0;
  font:12.5px/1.6 var(--mono);color:#f3ece4;
}
.mats{display:flex;flex-wrap:wrap;align-items:center;gap:8px;margin:8px 0}
.dot{font-size:20px;color:var(--acc);font-weight:700}
.mat{background:#151210;border:1px solid var(--border);border-radius:10px;padding:7px 9px}
.mat table{width:auto;font:11.5px var(--mono);border-left:2px solid var(--muted);border-right:2px solid var(--muted);margin-top:4px}
.mat td{border:0;padding:2px 6px;text-align:right;font-variant-numeric:tabular-nums}
.mat td.hi{background:var(--acc2);color:var(--acc-hi);font-weight:700;border-radius:4px}
ul.small{margin:6px 0 10px;padding-left:20px;color:#d8d0c7}
ul.small li{margin:3px 0}
.kin-divider{border:0;border-top:1px solid var(--border);margin:18px 0}

@media (max-width:600px){
  .wrap{padding:12px 12px 60px}
  header{padding:12px 14px}
  .card{padding:14px}
  .tab{min-width:calc(50% - 6px);padding:8px 10px;font-size:13px}
}
</style>
</head>
<body>
<div class="wrap">
<header>
  <div class="brand">
    <div class="logo" aria-hidden="true">🥥</div>
    <div>
      <h1>Coconut Studio</h1>
      <div class="muted small">Make your own moves &amp; set up the controller &middot; No code needed &middot; Servo guards active</div>
    </div>
  </div>
  <div class="row">
    <span class="status" id="conn">connecting…</span>
    <a class="backlink" href="/">← Main app</a>
  </div>
</header>

<div class="tabs" role="tablist">
  <button class="tab" role="tab" aria-selected="true" data-tab="maker">🎬 Move Maker</button>
  <button class="tab" role="tab" aria-selected="false" data-tab="pad">🎮 Controller</button>
  <button class="tab" role="tab" aria-selected="false" data-tab="kin">📐 Kinematics</button>
  <button class="tab" role="tab" aria-selected="false" data-tab="guards">🛡️ Guards</button>
</div>

<!-- =============================== MOVE MAKER =============================== -->
<section id="tab-maker">
<div class="grid">
  <div>
    <div class="card">
      <h2><span class="step">1</span> Make a pose</h2>
      <p class="small muted">Move the sliders. The drawing is the robot seen from above (nose at the top). A filled green dot = foot on the floor.</p>
      <div class="stage">
        <svg id="robot" viewBox="0 0 300 300" aria-label="Robot seen from above"></svg>
      </div>
      <div id="tipWarn"></div>
      <div class="row" style="margin:10px 0 4px">
        <button class="btn" id="bStand">🧍 Stand pose</button>
        <button class="btn" id="bLie">🛌 Lie down</button>
        <button class="btn" id="bCopy">📋 Copy robot's pose</button>
        <!-- Your part (middle mode): a "Mirror" button. See the hint in the CHANGELOG / chat. -->
      </div>
      <div class="livebar">
        <label><input type="checkbox" id="live"> <span><b>Live sync:</b> robot copies sliders</span></label>
        <button class="btn" id="bSend">⚡ Send pose now</button>
      </div>
      <div class="legs" id="legs"></div>
    </div>
  </div>

  <div>
    <div class="card">
      <h2><span class="step">2</span> Add it as a frame</h2>
      <p class="small muted">A move is a list of poses ("frames"). The robot glides to each one, waits, then moves to the next.</p>
      <div class="row">
        <label class="field">Glide time <input type="number" id="fMs" value="600" min="0" step="50"> ms</label>
        <label class="field">Then wait <input type="number" id="fHold" value="300" min="0" step="50"> ms</label>
      </div>
      <div class="row" style="margin-top:10px">
        <button class="btn main" id="bAdd" style="width:100%">➕ Add this pose as a frame</button>
      </div>
      <div id="frames"></div>
    </div>

    <div class="card">
      <h2><span class="step">3</span> Save and play</h2>
      <div class="row">
        <label class="field">Name <input type="text" id="mName" maxlength="16" value="My move" style="width:140px"></label>
        <label class="field">Repeat <input type="number" id="mLoops" value="1" min="1" style="width:66px"> ×</label>
        <label class="field">Slot <select id="mSlot"></select></label>
      </div>
      <div class="row" style="margin-top:12px">
        <button class="btn main" id="bSave">💾 Save to robot</button>
        <button class="btn" id="bSavePlay">💾 Save &amp; ▶ play</button>
        <button class="btn red" id="bStop">■ Stop</button>
        <button class="btn" id="bNew">✨ New move</button>
      </div>
      <div id="saveNote"></div>
      <h3>Saved on the robot</h3>
      <div id="slots"></div>
      <p class="small muted" style="margin-top:10px;margin-bottom:0">Saved moves are called <code>my1</code>…<code>my8</code>. Put them on a controller button in the 🎮 tab.</p>
    </div>
  </div>
</div>
</section>

<!-- =============================== CONTROLLER =============================== -->
<section id="tab-pad" hidden>
<div class="card">
  <h2>🎮 Give each button a job</h2>
  <p class="small muted"><b>Computer:</b> drag a command onto a button. <b>Phone:</b> tap a command, then tap a button. Then press <b>Apply to robot</b>. Sticks and D-pad always walk and lean (dashed).</p>
  <div class="grid">
    <div>
      <div class="stage">
        <svg id="padSvg" viewBox="0 0 600 340" aria-label="Controller"></svg>
        <div class="stage-foot" id="padLive">Press a button on the controller: it lights up here.</div>
      </div>
    </div>
    <div>
      <h3 style="margin-top:2px">Commands</h3>
      <div class="chips" id="palette"></div>
    </div>
  </div>
  <h3>Buttons</h3>
  <div class="map" id="map"></div>
  <div class="row" style="margin-top:14px">
    <button class="btn main" id="bApply">✅ Apply to robot</button>
    <button class="btn" id="bUndo">↩ Undo changes</button>
    <button class="btn" id="bDefaults">🔄 Reset to defaults</button>
    <span id="padNote" class="small" style="color:var(--acc-hi);font-weight:600"></span>
  </div>
</div>
</section>

<!-- =============================== KINEMATICS =============================== -->
<section id="tab-kin" hidden>
<div class="card">
  <h2>📐 Frames, joints and kinematics, on Coconut's own leg</h2>
  <p class="small" style="margin-bottom:0;color:#d8d0c7"><b>Do you need this for Coconut?</b> To make moves, no: the Move Maker works directly with joint angles, and so do all built-in moves. Kinematics is how you place a <b>foot</b> at a point in millimetres instead of picking servo angles: walking a straight line of a set length, keeping the body level, stepping onto something. Every bigger robot (12 joints and up) is controlled this way. Coconut's simple legs are a good place to learn it.</p>
</div>

<div class="grid">
  <div class="card">
    <div class="row" style="margin-bottom:8px">
      <label class="field">Leg <select id="kLeg"><option value="FL">Front left</option><option value="FR">Front right</option><option value="BL">Back left</option><option value="BR">Back right</option></select></label>
      <label class="mode-pill"><input type="radio" name="kMode" value="fk" checked> Forward (set joints)</label>
      <label class="mode-pill"><input type="radio" name="kMode" value="ik"> Inverse (set foot)</label>
    </div>
    <h3>Top view <span class="small muted" style="font-weight:400">(x forward = up, y left = left)</span></h3>
    <div class="stage">
      <svg id="kTop" viewBox="0 0 360 360" style="max-width:360px;margin:0 auto;touch-action:none"></svg>
    </div>
    <h3>Side view of this leg <span class="small muted" style="font-weight:400">(in the leg's own vertical plane)</span></h3>
    <div class="stage" style="margin-bottom:0">
      <svg id="kSide" viewBox="0 0 300 200" style="max-width:340px;margin:0 auto"></svg>
    </div>
  </div>
  <div class="card">
    <div id="kFk">
      <label class="sl">θ1 hip yaw (turns about vertical z axis) <b id="kT1v"></b></label><input type="range" id="kT1">
      <label class="sl">θ2 foot pitch (turns about horizontal axis) <b id="kT2v"></b></label><input type="range" id="kT2">
    </div>
    <div id="kIk" hidden>
      <p class="small muted">Click or drag in the top view to choose where the foot goes. Height:</p>
      <label class="sl">target z (mm, 0 = hip height, negative = below) <b id="kZv"></b></label><input type="range" id="kZ" min="-40" max="40" step="1">
    </div>
    <div id="kOut" style="margin-top:10px"></div>
    <div class="row" style="margin-top:12px">
      <button class="btn main" id="kSend">⚡ Send this leg to the robot</button>
      <button class="btn" id="kToMaker">🎬 Use in Move Maker</button>
    </div>
    <p class="small muted" style="margin-top:8px">Sending goes through the same guards as everything else (limits, slow glide). The other three legs stand.</p>
    <details><summary class="small">Leg sizes (approximate, measure yours)</summary>
      <div class="row small">
        <label class="field">hip x <input type="number" id="kHx" step="1"> mm</label>
        <label class="field">hip y <input type="number" id="kHy" step="1"> mm</label>
        <label class="field">L1 coxa <input type="number" id="kL1" step="1"> mm</label>
        <label class="field">L2 foot <input type="number" id="kL2" step="1"> mm</label>
      </div>
      <p class="small muted" style="margin-top:8px;margin-bottom:0">hip x/y: from the body centre to the hip axis. L1: hip axis to the foot-servo axis. L2: foot-servo axis to the tip of the foot.</p>
    </details>
  </div>
</div>

<div class="card">
  <h3 style="margin-top:0">① Frames, links and joints</h3>
  <p class="small">A <b>frame</b> is a little coordinate system (x, y, z arrows) glued to a part. A <b>link</b> is a rigid part. A <b>joint</b> connects two links and lets them turn (a revolute joint, like every servo here). On Coconut's leg:</p>
  <div class="tablewrap"><table class="small">
    <tr><th>Frame</th><th>Glued to</th><th>Where</th></tr>
    <tr><td><b>{B}</b> body</td><td>the body</td><td>centre of the body. x forward, y left, z up</td></tr>
    <tr><td><b>{H}</b> hip</td><td>the hip servo</td><td>at the hip axis, (±hip x, ±hip y, 0) in {B}</td></tr>
    <tr><td><b>{K}</b> knee</td><td>the foot servo</td><td>end of link <b>L1</b> (the coxa). Turns with θ1</td></tr>
    <tr><td><b>{F}</b> foot</td><td>the foot tip</td><td>end of link <b>L2</b>. Turns with θ1 and θ2</td></tr>
  </table></div>
  <p class="small">Two joints → this leg has <b>2 degrees of freedom (DOF)</b>. θ1 turns the whole leg around a vertical axis. θ2 turns the lower leg up and down around a horizontal axis, and that axis <i>turns with θ1</i>.</p>

  <hr class="kin-divider">
  <h3>② Translation and rotation</h3>
  <p class="small">To get from one frame to the next you <b>move</b> (translation) and/or <b>turn</b> (rotation). Both fit in one 4×4 matrix (a homogeneous transform): the top-left 3×3 is the rotation, the last column is the translation. Chaining frames = multiplying matrices, read left to right:</p>
  <pre class="small">T(body→foot) = Trans(hip) · Rz(θ1) · Trans(L1,0,0) · Rx(90°) · Rz(θ2) · Trans(L2,0,0)</pre>
  <ul class="small">
    <li><b>Trans(hip)</b>: move from the body centre to this hip.</li>
    <li><b>Rz(θ1)</b>: turn about z by θ1 (the hip servo).</li>
    <li><b>Trans(L1)</b>: move along the coxa to the foot servo.</li>
    <li><b>Rx(90°)</b>: tip the frame so the next turn happens up/down instead of sideways (this is the "link twist").</li>
    <li><b>Rz(θ2)</b>: turn by θ2 (the foot servo).</li>
    <li><b>Trans(L2)</b>: move along the foot to its tip.</li>
  </ul>
  <details><summary class="small">Show the matrices with the current numbers</summary><div id="kMats"></div></details>

  <hr class="kin-divider">
  <h3>③ Forward kinematics: joints → foot position</h3>
  <p class="small">Multiply it all out and the foot position (last column) is:</p>
  <pre class="small">r = L1 + L2·cos θ2      ← how far the foot reaches, seen from above
x = hip x + r·cos θ1
y = hip y + r·sin θ1
z = L2·sin θ2           ← negative = below the hip</pre>
  <div id="kFkNums"></div>

  <hr class="kin-divider">
  <h3>④ Inverse kinematics: foot position → joints</h3>
  <p class="small">Go backwards: given where the foot should be, which angles?</p>
  <pre class="small">θ1 = atan2(y − hip y, x − hip x)    ← point the leg at the target
r  = √((x − hip x)² + (y − hip y)²)
θ2 = atan2(z, r − L1)               ← point the foot at the target, seen from the side</pre>
  <p class="small"><b>The catch with 2 joints:</b> the foot can only be on a circle of radius L2 around the knee (the dashed circle in the side view). You can choose the <i>direction</i> and the <i>height</i>, but then the reach is fixed, or the reach and then the height is fixed. Try the inverse mode: most points are "not exactly reachable", and the robot goes to the closest point. A third joint per leg removes this limit. That is the real reason Coconut feels limited.</p>
  <div id="kIkNums"></div>

  <hr class="kin-divider">
  <h3>⑤ Joint angles vs servo angles</h3>
  <p class="small">The maths uses joint angles θ1, θ2. The servos want 0–180°. Because the left and right servos are mounted as mirror images, each one has its own <b>offset</b> and <b>direction</b>:</p>
  <div class="tablewrap"><table class="small">
    <tr><th>Leg</th><th>Hip servo</th><th>Foot servo</th></tr>
    <tr><td>Front left</td><td>L1 = θ1</td><td>L3 = θ2 + 90</td></tr>
    <tr><td>Front right</td><td>R1 = θ1 + 180</td><td>R3 = 90 − θ2</td></tr>
    <tr><td>Back left</td><td>L2 = θ1</td><td>L4 = 90 − θ2</td></tr>
    <tr><td>Back right</td><td>R2 = θ1 + 180</td><td>R4 = θ2 + 90</td></tr>
  </table></div>
  <p class="small">That is why R4/L3 stand at 0° and R3/L4 at 180°: the same joint angle (θ2 = −90°, foot straight down) becomes different servo numbers.</p>

  <hr class="kin-divider">
  <h3>⑥ The DH table</h3>
  <p class="small">Robotics courses write the same chain as a <b>Denavit–Hartenberg table</b>: one row per joint, four numbers per row. Each row means Rz(θ) · move d along z · move a along x · Rx(α), exactly the pieces in ②.</p>
  <div class="tablewrap" id="kDh"></div>
  <p class="small muted" style="margin-bottom:0">θ = the joint angle (changes), d = offset along the old z axis, a = link length, α = twist between the two joint axes. The body→hip step (Trans(hip)) is a fixed "base transform" before the table.</p>
</div>
</section>

<!-- =============================== GUARDS =============================== -->
<section id="tab-guards" hidden>
<div class="card">
  <h2>🛡️ How the robot protects its servos</h2>
  <p class="small muted">You can try anything here. The robot checks every pose and every move itself, so a mistake makes it slower or smaller, never broken. These limits come from the robot (<code>include/studio/move-studio.h</code>).</p>
  <div id="guardList"></div>
</div>
</section>
</div>

<script>
// ------------------------------------------------------------------ helpers
const $ = id => document.getElementById(id);
const post = (url, data) => fetch(url, {method: 'POST', body: new URLSearchParams(data)}).then(r => r.json());
const clamp = (v, a, b) => Math.max(a, Math.min(b, v));
let INFO = null;

// Channels: 0 R1, 1 R2, 2 L1, 3 L2, 4 R4, 5 R3, 6 L3, 7 L4.
// Friendly values: hip "swing" 0 = leg straight out to the side .. 85 = along the body
// (front legs forward, back legs back). Foot "lift" 0 = on the floor .. 165 = up high.
const LEGS = [
  {name: 'Front left',  hip: 2, hs: -1, foot: 6, down0: true,  x: -1, y: -1},
  {name: 'Front right', hip: 0, hs: +1, foot: 5, down0: false, x: +1, y: -1},
  {name: 'Back left',   hip: 3, hs: +1, foot: 7, down0: false, x: -1, y: +1},
  {name: 'Back right',  hip: 1, hs: -1, foot: 4, down0: true,  x: +1, y: +1},
];
const swingOf = (leg, raw) => leg.hs > 0 ? raw - 90 : 90 - raw;
const hipRaw  = (leg, s)   => leg.hs > 0 ? 90 + s : 90 - s;
const liftOf  = (leg, raw) => leg.down0 ? raw : 180 - raw;
const footRaw = (leg, l)   => leg.down0 ? l : 180 - l;

// The SAME speed rule as the robot (studioMinGlideMs), so the page can warn early
function needMs(from, to) {
  let d = 0; for (let i = 0; i < 8; i++) d = Math.max(d, Math.abs(to[i] - from[i]));
  return Math.max(INFO.limits.minGlideMs, d * INFO.limits.msPerDeg);
}
function clampPose(p) { return p.map((v, ch) => clamp(Math.round(v), INFO.limits.min[ch], INFO.limits.max[ch])); }

// ------------------------------------------------------------------ state
let pose = [135, 45, 45, 135, 0, 180, 0, 180];
let frames = [];          // {a:[8], ms, hold}
let curFrame = -1;
let padMap = [], padSaved = [], selChip = null, selBtn = null;

// ------------------------------------------------------------------ tabs
document.querySelectorAll('.tab').forEach(t => t.onclick = () => {
  document.querySelectorAll('.tab').forEach(x => x.setAttribute('aria-selected', x === t));
  ['maker', 'pad', 'kin', 'guards'].forEach(n => $('tab-' + n).hidden = n !== t.dataset.tab);
});

// ------------------------------------------------------------------ robot drawing (top view)
function drawRobot() {
  const s = $('robot'), cx = 150, cy = 150, L = 78;
  let h = '<rect x="105" y="85" width="90" height="130" rx="18" fill="var(--acc2)" stroke="var(--acc)" stroke-width="2"/>' +
          '<text x="150" y="78" text-anchor="middle">▲ nose</text>';
  let down = 0;
  LEGS.forEach(leg => {
    const hx = cx + leg.x * 45, hy = cy + leg.y * 58;
    const sw = swingOf(leg, pose[leg.hip]) * Math.PI / 180;
    const ex = hx + leg.x * Math.cos(sw) * L, ey = hy + leg.y * Math.sin(sw) * L;
    const lift = liftOf(leg, pose[leg.foot]);
    const onFloor = lift < 20;
    if (onFloor) down++;
    h += `<line x1="${hx}" y1="${hy}" x2="${ex}" y2="${ey}" stroke="var(--ink)" stroke-width="6" stroke-linecap="round" opacity="${onFloor ? 1 : .45}"/>`;
    h += `<circle cx="${hx}" cy="${hy}" r="6" fill="var(--ink)"/>`;
    h += onFloor ? `<circle cx="${ex}" cy="${ey}" r="10" fill="var(--floor)"/>`
                 : `<circle cx="${ex}" cy="${ey}" r="${8 + lift / 20}" fill="none" stroke="var(--floor)" stroke-width="2" stroke-dasharray="4 3"/>`;
    h += `<text x="${ex}" y="${ey + (leg.y < 0 ? -16 : 26)}" text-anchor="middle" class="small">${onFloor ? 'on floor' : 'up ' + lift + '°'}</text>`;
  });
  s.innerHTML = h;
  $('tipWarn').innerHTML = down >= 3 ? '' :
    `<div class="note n-warn">⚠️ Only ${down} foot${down === 1 ? '' : 'feet'} on the floor: the robot will probably tip over. Keep at least 3 down, or lean the body first (lift the other legs a little).</div>`;
}

// ------------------------------------------------------------------ sliders
function buildSliders() {
  const box = $('legs'); box.innerHTML = '';
  LEGS.forEach((leg, i) => {
    const hmin = Math.min(swingOf(leg, INFO.limits.min[leg.hip]), swingOf(leg, INFO.limits.max[leg.hip]));
    const hmax = Math.max(swingOf(leg, INFO.limits.min[leg.hip]), swingOf(leg, INFO.limits.max[leg.hip]));
    const fmax = INFO.limits.footLiftMax;
    const d = document.createElement('div'); d.className = 'leg';
    d.innerHTML = `<b>${leg.name}</b>
      <label class="sl">Hip: out to the side ↔ along the body <span id="hv${i}"></span></label>
      <input type="range" id="hs${i}" min="${hmin}" max="${hmax}">
      <label class="sl">Foot: on the floor ↔ up high <span id="fv${i}"></span></label>
      <input type="range" id="fs${i}" min="0" max="${fmax}">`;
    box.appendChild(d);
    $('hs' + i).oninput = e => { pose[leg.hip] = hipRaw(leg, +e.target.value); poseChanged(); };
    $('fs' + i).oninput = e => { pose[leg.foot] = footRaw(leg, +e.target.value); poseChanged(); };
  });
}
function syncSliders() {
  LEGS.forEach((leg, i) => {
    const s = swingOf(leg, pose[leg.hip]), l = liftOf(leg, pose[leg.foot]);
    $('hs' + i).value = s; $('hv' + i).textContent = s + '°';
    $('fs' + i).value = l; $('fv' + i).textContent = l + '°';
  });
  drawRobot();
}
let liveTimer = null;
function poseChanged() {
  syncSliders();
  if ($('live').checked) { clearTimeout(liveTimer); liveTimer = setTimeout(sendPose, 350); }
}
function setPose(p) { pose = clampPose(p.slice()); poseChanged(); }
const sendPose = () => post('/api/studio/pose', {a: pose.join(',')}).catch(() => {});

$('bStand').onclick = () => setPose(INFO.stand);
$('bLie').onclick = () => setPose([90, 90, 90, 90, 90, 90, 90, 90]);
$('bCopy').onclick = () => fetch('/api/studio/live').then(r => r.json()).then(j => setPose(j.pose));
$('bSend').onclick = sendPose;

// ------------------------------------------------------------------ frames
function frameBadge(i) {
  const prev = i === 0 ? INFO.stand : frames[i - 1].a, need = needMs(prev, frames[i].a), ms = frames[i].ms;
  return ms >= need ? `<span class="badge b-ok">✓ safe glide</span>`
                    : `<span class="badge b-warn">too fast: robot will use ${need} ms</span>`;
}
function renderFrames() {
  const box = $('frames');
  if (!frames.length) { box.innerHTML = '<p class="small muted">No frames yet. Make a pose, then press ➕.</p>'; return; }
  box.innerHTML = frames.map((f, i) => `
    <div class="frame ${i === curFrame ? 'cur' : ''}">
      <span class="num">${i + 1}</span>
      <label class="small">glide <input type="number" value="${f.ms}" min="0" step="50" data-i="${i}" data-k="ms"> ms</label>
      <label class="small">wait <input type="number" value="${f.hold}" min="0" step="50" data-i="${i}" data-k="hold"> ms</label>
      ${frameBadge(i)}
      <span>
        <button class="btn" data-act="show" data-i="${i}" title="Show this pose (sliders + live robot)">👁</button>
        <button class="btn" data-act="set" data-i="${i}" title="Replace with the sliders">⟳</button>
        <button class="btn" data-act="up" data-i="${i}" title="Move up">↑</button>
        <button class="btn" data-act="down" data-i="${i}" title="Move down">↓</button>
        <button class="btn red" data-act="del" data-i="${i}" title="Delete">✕</button>
      </span>
    </div>`).join('') +
    `<p class="small muted">${frames.length}/${INFO.limits.maxFrames} frames · about ${(totalMs() / 1000).toFixed(1)} s per repeat</p>`;
  box.querySelectorAll('input').forEach(inp => inp.onchange = e => {
    const f = frames[+e.target.dataset.i], k = e.target.dataset.k;
    f[k] = clamp(+e.target.value || 0, 0, k === 'ms' ? INFO.limits.maxGlideMs : INFO.limits.maxHoldMs);
    renderFrames();
  });
  box.querySelectorAll('button').forEach(b => b.onclick = () => {
    const i = +b.dataset.i, act = b.dataset.act;
    if (act === 'show') { curFrame = i; setPose(frames[i].a); }
    if (act === 'set') frames[i].a = pose.slice();
    if (act === 'up' && i > 0) [frames[i - 1], frames[i]] = [frames[i], frames[i - 1]];
    if (act === 'down' && i < frames.length - 1) [frames[i + 1], frames[i]] = [frames[i], frames[i + 1]];
    if (act === 'del') frames.splice(i, 1);
    renderFrames();
  });
}
function totalMs() {
  let t = 0;
  frames.forEach((f, i) => t += Math.max(f.ms, needMs(i ? frames[i - 1].a : INFO.stand, f.a)) + f.hold);
  return t;
}
$('bAdd').onclick = () => {
  if (frames.length >= INFO.limits.maxFrames) { alert('A move can have at most ' + INFO.limits.maxFrames + ' frames.'); return; }
  frames.push({a: pose.slice(), ms: clamp(+$('fMs').value || 0, 0, INFO.limits.maxGlideMs), hold: clamp(+$('fHold').value || 0, 0, INFO.limits.maxHoldMs)});
  curFrame = frames.length - 1;
  renderFrames();
};

// ------------------------------------------------------------------ save / play / slots
const moveData = () => $('mName').value + '|' + $('mLoops').value + '|' + frames.map(f => f.a.concat([f.ms, f.hold]).join(',')).join(';');
function note(id, kind, text) { $(id).innerHTML = `<div class="note n-${kind}">${text}</div>`; }
function save(thenPlay) {
  if (!frames.length) { note('saveNote', 'bad', 'Add at least one frame first.'); return; }
  const slot = $('mSlot').value;
  post('/api/studio/save', {slot, data: moveData()}).then(j => {
    if (!j.ok) { note('saveNote', 'bad', '✗ Not saved: ' + j.notes); return; }
    INFO.moves[slot - 1] = j.move;
    note('saveNote', j.notes ? 'warn' : 'ok', j.notes ? '✓ Saved. 🛡️ The robot adjusted: ' + j.notes : '✓ Saved as my' + slot + '. Everything was already safe.');
    renderSlots(); buildPalette(); renderMap();
    if (thenPlay) post('/api/studio/play', {slot});
  }).catch(() => note('saveNote', 'bad', 'No answer from the robot. Are you on its Wi-Fi?'));
}
$('bSave').onclick = () => save(false);
$('bSavePlay').onclick = () => save(true);
$('bStop').onclick = () => post('/api/studio/stop', {});
$('bNew').onclick = () => { frames = []; curFrame = -1; $('mName').value = 'My move'; $('mLoops').value = 1; renderFrames(); };

function renderSlots() {
  $('mSlot').innerHTML = INFO.moves.map((m, i) => `<option value="${i + 1}">${i + 1} · ${m ? m.name : '(empty)'}</option>`).join('');
  $('slots').innerHTML = INFO.moves.map((m, i) => m ? `
    <div class="slot"><b>my${i + 1}</b> ${m.name} <span class="small muted">${m.frames.length} frames × ${m.loops}</span>
      <span style="margin-left:auto">
        <button class="btn" data-s="${i}" data-a="load">Edit</button>
        <button class="btn" data-s="${i}" data-a="play">▶</button>
        <button class="btn red" data-s="${i}" data-a="del">🗑</button></span></div>` : '').join('') ||
    '<p class="small muted">Nothing saved yet.</p>';
  $('slots').querySelectorAll('button').forEach(b => b.onclick = () => {
    const s = +b.dataset.s, m = INFO.moves[s];
    if (b.dataset.a === 'load') {
      frames = m.frames.map(f => ({a: f.slice(0, 8), ms: f[8], hold: f[9]}));
      $('mName').value = m.name; $('mLoops').value = m.loops; $('mSlot').value = s + 1;
      curFrame = 0; setPose(frames[0].a); renderFrames();
    }
    if (b.dataset.a === 'play') post('/api/studio/play', {slot: s + 1});
    if (b.dataset.a === 'del' && confirm('Delete "' + m.name + '"?'))
      post('/api/studio/delete', {slot: s + 1}).then(() => { INFO.moves[s] = null; renderSlots(); buildPalette(); renderMap(); });
  });
}

// ------------------------------------------------------------------ controller mapping
const PAD_POS = {  // where each button sits on the drawing
  L2: [70, 22, 'r'], L1: [70, 58, 'r'], R2: [470, 22, 'r'], R1: [470, 58, 'r'],
  Y: [450, 118], X: [412, 152], B: [488, 152], A: [450, 186],
  L3: [160, 150], R3: [390, 236], Options: [252, 118], Menu: [348, 118], Stadia: [300, 150],
  Assistant: [268, 196], Capture: [332, 196]};
function labelOf(cmd) {
  if (/^my[1-8]$/.test(cmd)) { const m = INFO.moves[+cmd[2] - 1]; return m ? '★ ' + m.name : '(empty slot ' + cmd[2] + ')'; }
  const c = INFO.commands.find(c => c.cmd === cmd); return c ? c.label : cmd;
}
function drawPad() {
  let h = '<path d="M150 70 Q300 40 450 70 Q560 90 575 220 Q585 330 500 330 Q440 330 400 270 L200 270 Q160 330 100 330 Q15 330 25 220 Q40 90 150 70 Z" fill="var(--bg)" stroke="var(--line)" stroke-width="3"/>';
  h += '<g class="fixed"><circle cx="210" cy="236" r="30"/></g><text x="210" y="240" text-anchor="middle" class="small">D-pad: walk</text>';
  h += '<text x="160" y="196" text-anchor="middle" class="small muted">stick: walk</text><text x="390" y="282" text-anchor="middle" class="small muted">stick: lean</text>';
  INFO.pad.buttons.forEach((b, i) => {
    const p = PAD_POS[b]; if (!p) return;
    const shape = p[2] === 'r' ? `<rect x="${p[0]}" y="${p[1]}" width="60" height="26" rx="8"/>`
                               : `<circle cx="${p[0]}" cy="${p[1]}" r="${b === 'L3' || b === 'R3' ? 30 : 17}"/>`;
    const tx = p[2] === 'r' ? p[0] + 30 : p[0], ty = p[2] === 'r' ? p[1] + 17 : p[1] + 4;
    h += `<g class="pb ${selBtn === i ? 'sel' : ''}" data-i="${i}">${shape}<text x="${tx}" y="${ty}" text-anchor="middle" style="font-weight:700">${b}</text></g>`;
  });
  $('padSvg').innerHTML = h;
  $('padSvg').querySelectorAll('.pb').forEach(g => hookTarget(g, +g.dataset.i));
}
function renderMap() {
  $('map').innerHTML = INFO.pad.buttons.map((b, i) => `
    <div class="slotbtn ${selBtn === i ? 'sel' : ''} ${padMap[i] !== padSaved[i] ? 'changed' : ''}" data-i="${i}">
      <div class="bn">${b}</div><div class="bc">${labelOf(padMap[i])}</div></div>`).join('');
  $('map').querySelectorAll('.slotbtn').forEach(d => hookTarget(d, +d.dataset.i));
  drawPad();
  const dirty = padMap.some((c, i) => c !== padSaved[i]);
  $('padNote').textContent = dirty ? 'Not applied yet: press Apply to robot.' : '';
}
function buildPalette() {
  const cmds = INFO.commands.map(c => ({cmd: c.cmd, label: c.label, custom: false}));
  INFO.moves.forEach((m, i) => { if (m) cmds.push({cmd: 'my' + (i + 1), label: '★ ' + m.name, custom: true}); });
  $('palette').innerHTML = cmds.map(c => `<span class="chip ${c.custom ? 'custom' : ''} ${selChip === c.cmd ? 'sel' : ''}" draggable="true" data-cmd="${c.cmd}">${c.label}</span>`).join('');
  $('palette').querySelectorAll('.chip').forEach(ch => {
    ch.ondragstart = e => e.dataTransfer.setData('text/plain', ch.dataset.cmd);
    ch.onclick = () => { selChip = selChip === ch.dataset.cmd ? null : ch.dataset.cmd; tryAssign(); buildPalette(); };
  });
}
function hookTarget(el, i) {
  el.ondragover = e => { e.preventDefault(); el.classList.add('over'); };
  el.ondragleave = () => el.classList.remove('over');
  el.ondrop = e => { e.preventDefault(); padMap[i] = e.dataTransfer.getData('text/plain'); selBtn = null; renderMap(); };
  el.onclick = () => { selBtn = selBtn === i ? null : i; tryAssign(); renderMap(); };
}
function tryAssign() {
  if (selChip !== null && selBtn !== null) { padMap[selBtn] = selChip; selChip = null; selBtn = null; buildPalette(); }
  renderMap();
}
$('bApply').onclick = () => post('/api/studio/padmap', {map: INFO.pad.buttons.map((b, i) => b + '=' + padMap[i]).join(';')})
  .then(j => { padSaved = padMap.slice(); renderMap(); $('padNote').textContent = '✓ Applied. Try it on the controller.'; })
  .catch(() => $('padNote').textContent = 'No answer from the robot.');
$('bUndo').onclick = () => { padMap = padSaved.slice(); renderMap(); };
$('bDefaults').onclick = () => { padMap = INFO.pad.defaults.slice(); renderMap(); };

// live: controller connected? which button was just pressed?
function poll() {
  fetch('/api/studio/live').then(r => r.json()).then(j => {
    $('conn').textContent = (j.padConnected ? '🎮 controller connected' : '🎮 no controller') + (j.cmd ? ' · doing: ' + j.cmd : '');
    const i = INFO.pad.buttons.indexOf(j.lastButton);
    document.querySelectorAll('.flash').forEach(e => e.classList.remove('flash'));
    if (i >= 0 && j.lastAgoMs < 1500) {
      document.querySelectorAll(`[data-i="${i}"]`).forEach(e => e.closest('#map, #padSvg') && e.classList.add('flash'));
      $('padLive').textContent = 'You pressed ' + j.lastButton + ' → ' + labelOf(padSaved[i]);
    }
  }).catch(() => $('conn').textContent = '⚠️ robot not reachable');
}

// ------------------------------------------------------------------ guards tab
function renderGuards() {
  const L = INFO.limits, g = [
    ['🐢', 'Never faster than a safe glide', `Every move takes at least ${L.minGlideMs} ms, and at least ${L.msPerDeg} ms for each degree the biggest joint turns. That is about a third slower than the servo's top speed, so the gears never get a hit. Ask for faster and the robot simply uses this time instead.`],
    ['📏', 'Joints stay in their safe range', 'Hips cannot swing into the body. Feet can stand fully on the floor but never fold all the way up to the servo\'s internal end-stop (max lift ' + L.footLiftMax + '°). Angles outside are moved inside.'],
    ['🎞️', 'Size limits', `At most ${L.maxFrames} frames, ${L.maxLoops} repeats, ${L.maxGlideMs / 1000} s per glide, ${L.maxHoldMs / 1000} s per wait, and ${L.maxTotalMs / 1000} s for a whole move.`],
    ['🛬', 'Always lands safely', 'A move starts with a glide from wherever the robot is, and ends with a glide back to standing. Stop works at any moment.'],
    ['🎮', 'Only safe commands on buttons', 'The controller list leaves out the hard step-by-step gaits and the test modes, which slam the servos.'],
    ['🧠', 'The robot checks, not this page', 'This page only warns you. The real checks run inside the robot every time, so even a broken page cannot hurt the servos.'],
  ];
  $('guardList').innerHTML = g.map(x => `<div class="guard"><div class="gi">${x[0]}</div><div><b>${x[1]}</b><div class="small">${x[2]}</div></div></div>`).join('');
}

// ------------------------------------------------------------------ kinematics tab
// Body frame {B}: x forward, y left, z up (mm). θ1 = hip yaw from +x toward +y, θ2 = foot pitch (+ = up).
const KDIM = {hx: 25, hy: 27, L1: 22, L2: 34};      // approximate Sesame sizes (editable, remembered)
try { Object.assign(KDIM, JSON.parse(localStorage.getItem('coco_kdim') || '{}')); } catch (e) {}
const KLEGS = {   // sx/sy: which corner; hip/foot: servo channel; L: left side; down0: foot servo is 0 when down
  FL: {sx: +1, sy: +1, hip: 2, foot: 6, L: true,  down0: true,  hn: 'L1', fn: 'L3'},
  FR: {sx: +1, sy: -1, hip: 0, foot: 5, L: false, down0: false, hn: 'R1', fn: 'R3'},
  BL: {sx: -1, sy: +1, hip: 3, foot: 7, L: true,  down0: false, hn: 'L2', fn: 'L4'},
  BR: {sx: -1, sy: -1, hip: 1, foot: 4, L: false, down0: true,  hn: 'R2', fn: 'R4'},
};
const D2R = Math.PI / 180, R2D = 180 / Math.PI;
const t1FromServo = (lg, s) => lg.L ? s : s - 180;      // ⑤ in the page
const servoFromT1 = (lg, t) => lg.L ? t : t + 180;
const t2FromServo = (lg, s) => lg.down0 ? s - 90 : 90 - s;
const servoFromT2 = (lg, t) => lg.down0 ? t + 90 : 90 - t;
let kin = {leg: 'FL', mode: 'fk', t1: 45, t2: -90, tx: 0, ty: 0, tz: -34};
const KS = 2, KC = 180;      // top view: pixels per mm, centre

function kLimits(lg) {
  const a = t1FromServo(lg, INFO.limits.min[lg.hip]), b = t1FromServo(lg, INFO.limits.max[lg.hip]);
  return {t1min: Math.min(a, b), t1max: Math.max(a, b), t2min: -90, t2max: INFO.limits.footLiftMax - 90};
}
const hipPos = lg => [lg.sx * KDIM.hx, lg.sy * KDIM.hy, 0];
function fk(lg, t1, t2) {
  const h = hipPos(lg), r = KDIM.L1 + KDIM.L2 * Math.cos(t2 * D2R);
  return {r, knee: [h[0] + KDIM.L1 * Math.cos(t1 * D2R), h[1] + KDIM.L1 * Math.sin(t1 * D2R), 0],
          foot: [h[0] + r * Math.cos(t1 * D2R), h[1] + r * Math.sin(t1 * D2R), KDIM.L2 * Math.sin(t2 * D2R)]};
}
function ik(lg, x, y, z) {
  const h = hipPos(lg), dx = x - h[0], dy = y - h[1], r = Math.hypot(dx, dy);
  const t1 = Math.atan2(dy, dx) * R2D, t2 = Math.atan2(z, r - KDIM.L1) * R2D;
  const miss = Math.abs(Math.hypot(r - KDIM.L1, z) - KDIM.L2);    // distance from the reachable circle
  return {t1, t2, r, miss};
}
// 4x4 matrices
const mmul = (A, B) => A.map((row, i) => B[0].map((_, j) => row.reduce((s, _, k) => s + A[i][k] * B[k][j], 0)));
const TR = (x, y, z) => [[1, 0, 0, x], [0, 1, 0, y], [0, 0, 1, z], [0, 0, 0, 1]];
const RZ = t => { const c = Math.cos(t * D2R), s = Math.sin(t * D2R); return [[c, -s, 0, 0], [s, c, 0, 0], [0, 0, 1, 0], [0, 0, 0, 1]]; };
const RX = t => { const c = Math.cos(t * D2R), s = Math.sin(t * D2R); return [[1, 0, 0, 0], [0, c, -s, 0], [0, s, c, 0], [0, 0, 0, 1]]; };
const fmt = v => (Math.abs(v) < 0.005 ? 0 : v).toFixed(Math.abs(v) >= 10 ? 1 : 2);
const matHtml = (name, M, hiCol) => `<div class="mat"><div class="small muted">${name}</div><table>${M.map(r => '<tr>' + r.map((v, j) => `<td${hiCol && j === 3 ? ' class="hi"' : ''}>${fmt(v)}</td>`).join('') + '</tr>').join('')}</table></div>`;

function kinSolve() {
  const lg = KLEGS[kin.leg], lim = kLimits(lg);
  let note = '';
  if (kin.mode === 'ik') {
    const s = ik(lg, kin.tx, kin.ty, kin.tz);
    let t1 = s.t1, t2 = s.t2;
    const c1 = Math.max(lim.t1min, Math.min(lim.t1max, t1)), c2 = Math.max(lim.t2min, Math.min(lim.t2max, t2));
    if (c1 !== t1 || c2 !== t2) note = '⚠️ Outside what this servo may do: the angles were limited.';
    kin.t1 = c1; kin.t2 = c2; kin.miss = s.miss; kin.limited = note;
  } else { kin.miss = null; kin.limited = ''; }
  return fk(lg, kin.t1, kin.t2);
}

function kinDraw() {
  const lg = KLEGS[kin.leg], res = kinSolve(), S = KS, cx = KC, cy = KC;
  const P = p => [cx - p[1] * S, cy - p[0] * S];                       // body (x,y) -> screen
  let h = '';
  h += `<rect x="${cx - KDIM.hy * S}" y="${cy - KDIM.hx * S}" width="${2 * KDIM.hy * S}" height="${2 * KDIM.hx * S}" rx="10" fill="var(--acc2)" stroke="var(--acc)"/>`;
  // other legs at stand (faint)
  Object.keys(KLEGS).forEach(k => {
    if (k === kin.leg) return;
    const o = KLEGS[k], f = fk(o, t1FromServo(o, INFO.stand[o.hip]), t2FromServo(o, INFO.stand[o.foot])), a = P(hipPos(o)), b = P(f.foot);
    h += `<line x1="${a[0]}" y1="${a[1]}" x2="${b[0]}" y2="${b[1]}" stroke="var(--muted)" stroke-width="4" opacity=".35" stroke-linecap="round"/>`;
  });
  // body frame {B}
  h += `<line x1="${cx}" y1="${cy}" x2="${cx}" y2="${cy - 30}" stroke="#d9534f" stroke-width="2.5" marker-end="url(#kAh)"/><text x="${cx + 4}" y="${cy - 32}" style="fill:#d9534f">x</text>`;
  h += `<line x1="${cx}" y1="${cy}" x2="${cx - 30}" y2="${cy}" stroke="#2e9e5b" stroke-width="2.5" marker-end="url(#kAh)"/><text x="${cx - 40}" y="${cy - 4}" style="fill:#2e9e5b">y</text>`;
  h += `<text x="${cx + 5}" y="${cy + 14}" class="small">{B}</text>`;
  const H = P(hipPos(lg)), K = P(res.knee), F = P(res.foot);
  h += `<line x1="${H[0]}" y1="${H[1]}" x2="${K[0]}" y2="${K[1]}" stroke="var(--acc)" stroke-width="6" stroke-linecap="round"/>`;
  h += `<line x1="${K[0]}" y1="${K[1]}" x2="${F[0]}" y2="${F[1]}" stroke="var(--ink)" stroke-width="4" stroke-linecap="round"/>`;
  h += `<circle cx="${H[0]}" cy="${H[1]}" r="5" fill="var(--ink)"/><text x="${H[0] + 8}" y="${H[1] + 16}" class="small">{H}</text>`;
  h += `<circle cx="${K[0]}" cy="${K[1]}" r="4" fill="var(--acc)"/><text x="${K[0] + 8}" y="${K[1] + 16}" class="small">{K}</text>`;
  h += `<circle cx="${F[0]}" cy="${F[1]}" r="6" fill="var(--floor)"/><text x="${F[0] + 8}" y="${F[1] + 4}">{F}</text>`;
  if (kin.mode === 'ik') { const T = P([kin.tx, kin.ty]); h += `<circle cx="${T[0]}" cy="${T[1]}" r="9" fill="none" stroke="var(--bad)" stroke-width="2"/><text x="${T[0] + 11}" y="${T[1] - 6}" style="fill:var(--bad)">target</text>`; }
  $('kTop').innerHTML = '<defs><marker id="kAh" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="6" markerHeight="6" orient="auto"><path d="M0,0 L10,5 L0,10 z" fill="var(--muted)"/></marker></defs>' + h;

  // side view: horizontal = reach r outward along the coxa, vertical = z
  const S2 = 2.6, ox = 105, oy = 100, Q = (r, z) => [ox + r * S2, oy - z * S2];
  const k2 = Q(KDIM.L1, 0), f2 = Q(res.r, res.foot[2]);
  let s = `<line x1="0" y1="${oy}" x2="300" y2="${oy}" stroke="var(--line)"/><text x="4" y="${oy - 4}" class="small">z = 0 (hip)</text>`;
  s += `<line x1="0" y1="${Q(0, -KDIM.L2)[1]}" x2="300" y2="${Q(0, -KDIM.L2)[1]}" stroke="var(--muted)" stroke-dasharray="6 4"/><text x="4" y="${Q(0, -KDIM.L2)[1] - 4}" class="small">floor (standing)</text>`;
  s += `<circle cx="${k2[0]}" cy="${k2[1]}" r="${KDIM.L2 * S2}" fill="none" stroke="var(--acc)" stroke-dasharray="3 4" opacity=".7"/>`;
  s += `<line x1="${ox}" y1="${oy}" x2="${k2[0]}" y2="${k2[1]}" stroke="var(--acc)" stroke-width="6" stroke-linecap="round"/>`;
  s += `<line x1="${k2[0]}" y1="${k2[1]}" x2="${f2[0]}" y2="${f2[1]}" stroke="var(--ink)" stroke-width="4" stroke-linecap="round"/>`;
  s += `<circle cx="${ox}" cy="${oy}" r="5" fill="var(--ink)"/><circle cx="${f2[0]}" cy="${f2[1]}" r="6" fill="var(--floor)"/>`;
  s += `<text x="${(ox + k2[0]) / 2 - 6}" y="${oy - 8}">L1</text><text x="${(k2[0] + f2[0]) / 2 + 6}" y="${(k2[1] + f2[1]) / 2}">L2</text>`;
  s += `<text x="${k2[0] + 8}" y="${k2[1] + 16}" class="small">θ2 = ${kin.t2.toFixed(0)}°</text>`;
  if (kin.mode === 'ik') {
    const hp = hipPos(lg), rt = Math.hypot(kin.tx - hp[0], kin.ty - hp[1]), T2 = Q(rt, kin.tz);
    s += `<circle cx="${T2[0]}" cy="${T2[1]}" r="7" fill="none" stroke="var(--bad)" stroke-width="2"/>`;
  }
  s += `<text x="296" y="12" text-anchor="end" class="small muted">dashed circle = all places the foot can be</text>`;
  $('kSide').innerHTML = s;
  kinText(lg, res);
}

function kinText(lg, res) {
  const h = hipPos(lg), f = res.foot, sh = servoFromT1(lg, kin.t1), sf = servoFromT2(lg, kin.t2);
  $('kT1v').textContent = kin.t1.toFixed(0) + '°'; $('kT2v').textContent = kin.t2.toFixed(0) + '°';
  let out = `<div class="tablewrap"><table class="small"><tr><th></th><th>value</th></tr>
    <tr><td>joint angles</td><td>θ1 = <b>${kin.t1.toFixed(1)}°</b>, θ2 = <b>${kin.t2.toFixed(1)}°</b></td></tr>
    <tr><td>servo angles (what the robot gets)</td><td>${lg.hn} = <b>${Math.round(sh)}°</b>, ${lg.fn} = <b>${Math.round(sf)}°</b></td></tr>
    <tr><td>foot position in {B}</td><td>x = <b>${f[0].toFixed(1)}</b>, y = <b>${f[1].toFixed(1)}</b>, z = <b>${f[2].toFixed(1)}</b> mm</td></tr></table></div>`;
  if (kin.mode === 'ik') {
    out += kin.miss < 1 ? `<div class="note n-ok">✓ The target is exactly reachable.</div>`
                        : `<div class="note n-warn">The target is ${kin.miss.toFixed(1)} mm away from anywhere this foot can reach. The foot goes to the closest point (2 joints can't do better).</div>`;
    if (kin.limited) out += `<div class="note n-bad">${kin.limited}</div>`;
  }
  $('kOut').innerHTML = out;
  // ② matrices
  const steps = [['Trans(hip)', TR(h[0], h[1], 0)], ['Rz(θ1)', RZ(kin.t1)], ['Trans(L1)', TR(KDIM.L1, 0, 0)], ['Rx(90°)', RX(90)], ['Rz(θ2)', RZ(kin.t2)], ['Trans(L2)', TR(KDIM.L2, 0, 0)]];
  let T = steps[0][1]; steps.slice(1).forEach(s => T = mmul(T, s[1]));
  $('kMats').innerHTML = '<div class="mats">' + steps.map(s => matHtml(s[0], s[1])).join('<span class="dot">·</span>') + '</div>' +
    '<div class="mats">' + matHtml('= T(body→foot). Last column = the foot position', T, true) + '</div>';
  // ③ ④ with numbers
  $('kFkNums').innerHTML = `<pre class="small">r = ${KDIM.L1} + ${KDIM.L2}·cos(${kin.t2.toFixed(0)}°) = ${res.r.toFixed(1)}
x = ${h[0]} + ${res.r.toFixed(1)}·cos(${kin.t1.toFixed(0)}°) = ${f[0].toFixed(1)}
y = ${h[1]} + ${res.r.toFixed(1)}·sin(${kin.t1.toFixed(0)}°) = ${f[1].toFixed(1)}
z = ${KDIM.L2}·sin(${kin.t2.toFixed(0)}°) = ${f[2].toFixed(1)}</pre>`;
  const tx = kin.mode === 'ik' ? kin.tx : f[0], ty = kin.mode === 'ik' ? kin.ty : f[1], tz = kin.mode === 'ik' ? kin.tz : f[2], s = ik(lg, tx, ty, tz);
  $('kIkNums').innerHTML = `<pre class="small">target (${tx.toFixed(1)}, ${ty.toFixed(1)}, ${tz.toFixed(1)})
θ1 = atan2(${(ty - h[1]).toFixed(1)}, ${(tx - h[0]).toFixed(1)}) = ${s.t1.toFixed(1)}°
r  = ${s.r.toFixed(1)}
θ2 = atan2(${tz.toFixed(1)}, ${s.r.toFixed(1)} − ${KDIM.L1}) = ${s.t2.toFixed(1)}°</pre>`;
  // ⑥ DH table
  $('kDh').innerHTML = `<table class="small"><tr><th>Joint</th><th>θ (joint angle)</th><th>d</th><th>a (length)</th><th>α (twist)</th></tr>
    <tr><td>1 hip</td><td><b>θ1 = ${kin.t1.toFixed(0)}°</b></td><td>0</td><td>L1 = ${KDIM.L1} mm</td><td>90°</td></tr>
    <tr><td>2 foot</td><td><b>θ2 = ${kin.t2.toFixed(0)}°</b></td><td>0</td><td>L2 = ${KDIM.L2} mm</td><td>0°</td></tr></table>`;
}

function kinSetup() {
  const lg = KLEGS[kin.leg], lim = kLimits(lg);
  $('kT1').min = lim.t1min; $('kT1').max = lim.t1max; $('kT2').min = lim.t2min; $('kT2').max = lim.t2max;
  $('kT1').value = kin.t1; $('kT2').value = kin.t2; $('kZ').value = kin.tz; $('kZv').textContent = kin.tz + ' mm';
  $('kFk').hidden = kin.mode !== 'fk'; $('kIk').hidden = kin.mode !== 'ik';
  kinDraw();
}
function kinFromStand() {
  const lg = KLEGS[kin.leg];
  kin.t1 = t1FromServo(lg, INFO.stand[lg.hip]); kin.t2 = t2FromServo(lg, INFO.stand[lg.foot]);
  const f = fk(lg, kin.t1, kin.t2).foot; kin.tx = f[0]; kin.ty = f[1]; kin.tz = Math.round(f[2]);
}
function kinPose() {      // full 8-servo pose: stand + this leg
  const lg = KLEGS[kin.leg], p = INFO.stand.slice();
  p[lg.hip] = Math.round(servoFromT1(lg, kin.t1)); p[lg.foot] = Math.round(servoFromT2(lg, kin.t2));
  return clampPose(p);
}
function kinInit() {
  ['kHx', 'kHy', 'kL1', 'kL2'].forEach(id => {
    const key = {kHx: 'hx', kHy: 'hy', kL1: 'L1', kL2: 'L2'}[id];
    $(id).value = KDIM[key];
    $(id).onchange = e => { KDIM[key] = Math.max(1, +e.target.value || 1); try { localStorage.setItem('coco_kdim', JSON.stringify(KDIM)); } catch (err) {} kinSetup(); };
  });
  $('kLeg').onchange = e => { kin.leg = e.target.value; kinFromStand(); kinSetup(); };
  document.querySelectorAll('input[name=kMode]').forEach(r => r.onchange = e => { kin.mode = e.target.value; kinSetup(); });
  $('kT1').oninput = e => { kin.t1 = +e.target.value; kinDraw(); };
  $('kT2').oninput = e => { kin.t2 = +e.target.value; kinDraw(); };
  $('kZ').oninput = e => { kin.tz = +e.target.value; $('kZv').textContent = kin.tz + ' mm'; kinDraw(); };
  const svg = $('kTop');
  const pick = ev => {
    if (kin.mode !== 'ik') return;
    const pt = svg.createSVGPoint(); pt.x = ev.clientX; pt.y = ev.clientY;
    const p = pt.matrixTransform(svg.getScreenCTM().inverse());
    kin.tx = (KC - p.y) / KS; kin.ty = (KC - p.x) / KS; kinDraw();
  };
  let dragging = false;
  svg.onpointerdown = e => { dragging = true; pick(e); };
  svg.onpointermove = e => { if (dragging) pick(e); };
  window.addEventListener('pointerup', () => dragging = false);
  $('kSend').onclick = () => post('/api/studio/pose', {a: kinPose().join(',')}).catch(() => {});
  $('kToMaker').onclick = () => { setPose(kinPose()); document.querySelector('.tab[data-tab=maker]').click(); };
  kinFromStand(); kinSetup();
}

// ------------------------------------------------------------------ start
fetch('/api/studio/info').then(r => r.json()).then(j => {
  INFO = j;
  pose = clampPose(j.pose);
  padMap = j.pad.map.slice(); padSaved = j.pad.map.slice();
  buildSliders(); syncSliders(); renderFrames(); renderSlots(); buildPalette(); renderMap(); renderGuards(); kinInit();
  poll(); setInterval(poll, 700);
}).catch(() => { $('conn').textContent = '⚠️ robot not reachable'; document.body.insertAdjacentHTML('beforeend', '<p class="wrap">Could not reach the robot. Join its Wi-Fi (Coconut_Controller) and reload.</p>'); });
</script>
</body>
</html>
)studio";

#endif // SESAME_STUDIO_PAGE_H
