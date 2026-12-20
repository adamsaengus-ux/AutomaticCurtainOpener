// The phone app: one web page the ESP32 serves. Edit with care.
#pragma once

const char MANIFEST_JSON[] PROGMEM = R"json({
  "name": "Curtain",
  "short_name": "Curtain",
  "start_url": "/",
  "display": "standalone",
  "background_color": "#fbfaf7",
  "theme_color": "#fbfaf7",
  "icons": [{ "src": "/icon.png", "sizes": "192x192", "type": "image/png" }]
})json";

const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-title" content="Curtain">
<meta name="apple-mobile-web-app-status-bar-style" content="default">
<meta name="theme-color" content="#fbfaf7" media="(prefers-color-scheme: light)">
<meta name="theme-color" content="#12151b" media="(prefers-color-scheme: dark)">
<link rel="manifest" href="/manifest.json">
<link rel="apple-touch-icon" href="/icon.png">
<link rel="icon" type="image/png" href="/icon.png">
<title>Curtain</title>
<style>
:root{--bg:#fbfaf7;--card:#fff;--ink:#1a1d24;--mute:#6b707b;--line:#e7e3da;--soft:#f2efe8;--accent:#ef7a2c;--stop:#d83a3a;--drape:#34509a;--fold:#2a417f;--sky1:#ffe2a1;--sky2:#ffb26b;--sun:#fff6dc}
@media(prefers-color-scheme:dark){:root{--bg:#12151b;--card:#1c2029;--ink:#eef0f4;--mute:#9aa1ad;--line:#2b303b;--soft:#262b36;--accent:#ff8d42;--drape:#5774cf;--fold:#4762b6}}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
[hidden]{display:none!important}
html,body{margin:0;background:var(--bg)}
body{color:var(--ink);font:16px/1.45 -apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,sans-serif;max-width:520px;margin:0 auto;padding:calc(env(safe-area-inset-top) + 14px) 16px calc(env(safe-area-inset-bottom) + 36px);-webkit-user-select:none;user-select:none}
header{display:flex;justify-content:space-between;align-items:flex-end;margin-bottom:14px}
h1{font-size:30px;line-height:1.1;margin:0;font-weight:750}
h2{font-size:20px;margin:28px 0 10px;font-weight:700}
.muted{color:var(--mute)}
.small{font-size:13px}
#sub{margin:4px 0 0;font-size:15px}
.clock{font-size:26px;font-weight:650;font-variant-numeric:tabular-nums}
.card{background:var(--card);border:1px solid var(--line);border-radius:20px;padding:16px}
.banner{background:var(--stop);color:#fff;border-radius:14px;padding:12px 14px;margin-bottom:12px;font-weight:600}
.hint{display:flex;gap:12px;align-items:center;margin-bottom:12px;font-size:15px}
.hint img{width:44px;height:44px;border-radius:10px;flex:none}
.hint p{margin:0;flex:1}
.window{position:relative;height:180px;border-radius:14px;overflow:hidden;background:linear-gradient(var(--sky1),var(--sky2))}
.window.night{background:linear-gradient(#1b2547,#2f4479)}
.sun{position:absolute;left:50%;top:58%;width:56px;height:56px;margin:-28px;border-radius:50%;background:var(--sun);box-shadow:0 0 44px 14px rgba(255,240,200,.75)}
.night .sun{width:34px;height:34px;margin:-17px;background:#e7ebf6;box-shadow:0 0 24px 4px rgba(220,230,255,.35)}
.rod{position:absolute;left:0;right:0;top:0;height:9px;background:#6b4f3a;z-index:2}
.drape{position:absolute;top:5px;bottom:0;width:50%;background:repeating-linear-gradient(90deg,var(--drape) 0 14px,var(--fold) 14px 18px);transition:width .45s linear}
.drape.l{left:0;border-radius:0 0 18px 0}
.drape.r{right:0;border-radius:0 0 0 18px}
.status{margin:14px 2px 0}
#stateTxt{font-size:26px;font-weight:750;display:block}
#lastTxt{font-size:15px}
.btns{display:grid;grid-template-columns:2fr 1fr;gap:10px;margin-top:14px}
button{font:inherit;color:inherit;border:1px solid var(--line);background:var(--card);border-radius:14px;min-height:48px;padding:0 14px;cursor:pointer;touch-action:manipulation}
button:active{transform:scale(.97)}
button:focus-visible,input:focus-visible{outline:3px solid var(--accent);outline-offset:2px}
.big{min-height:72px;font-size:21px;font-weight:750;border-radius:20px}
.primary{background:var(--accent);border-color:var(--accent);color:#fff}
.primary.busy{opacity:.55}
.stop.live,.stopnow{background:var(--stop)!important;border-color:var(--stop)!important;color:#fff!important}
.nag{background:var(--soft);border-radius:14px;padding:12px 14px;margin-top:14px;display:flex;gap:10px;align-items:center;font-size:15px}
.nag p{margin:0;flex:1}
.nag button{flex:none;min-height:44px;font-weight:650}
.sechead{display:flex;justify-content:space-between;align-items:center;margin:28px 0 10px}
.sechead h2{margin:0}
.add{color:var(--accent);font-weight:700;border-color:var(--accent);background:none}
#alarms{display:grid;gap:10px}
.alarm{display:flex;align-items:center;gap:12px;padding:12px 16px}
.ab{flex:1;border:0;background:none;text-align:left;padding:4px 0;display:block}
.at{display:block;font-size:32px;font-weight:700;font-variant-numeric:tabular-nums;line-height:1.1}
.ad{display:block;font-size:14px;color:var(--mute);margin-top:4px}
.alarm.off .at{color:var(--mute)}
.empty{color:var(--mute);font-size:15px}
.switch{appearance:none;-webkit-appearance:none;width:52px;height:32px;border-radius:16px;background:var(--line);position:relative;flex:none;cursor:pointer;transition:background .2s;margin:0}
.switch::after{content:"";position:absolute;top:3px;left:3px;width:26px;height:26px;border-radius:50%;background:#fff;transition:transform .2s;box-shadow:0 1px 3px rgba(0,0,0,.3)}
.switch:checked{background:var(--accent)}
.switch:checked::after{transform:translateX(20px)}
.list{padding:0;overflow:hidden}
.row{display:flex;align-items:center;justify-content:space-between;gap:12px;padding:12px 16px;min-height:58px;border:0;border-top:1px solid var(--line);border-radius:0;width:100%;background:none;text-align:left}
.list>.row:first-child{border-top:0}
.row input[type=range]{flex:1;max-width:180px;accent-color:var(--accent);height:32px}
.pair{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-top:12px}
.sheet{position:fixed;inset:0;background:rgba(10,12,16,.5);display:flex;align-items:flex-end;justify-content:center;z-index:10}
.panel{background:var(--bg);width:100%;max-width:520px;border-radius:24px 24px 0 0;padding:22px 18px calc(env(safe-area-inset-bottom) + 22px);max-height:92vh;overflow:auto}
.panel h2{margin:0 0 8px}
.panel p{margin:6px 0}
.kicker{font-size:13px;font-weight:700;color:var(--accent);margin:0 0 4px}
input[type=time]{display:block;width:100%;font-family:inherit;font-size:46px;font-weight:700;text-align:center;border:1px solid var(--line);border-radius:18px;background:var(--card);color:var(--ink);padding:12px;margin:8px 0 6px;min-height:84px}
.days button{font-weight:650}
.days .on{background:var(--accent);border-color:var(--accent);color:#fff}
.lbl{font-weight:700;margin:16px 0 8px}
.days{display:grid;grid-template-columns:repeat(7,1fr);gap:6px}
.days button{padding:0;min-height:46px;border-radius:12px;font-size:14px}
.presets{display:flex;flex-wrap:wrap;gap:8px;margin-top:10px}
.presets button{min-height:40px;font-size:14px;border-radius:99px}
.err{color:var(--stop);min-height:1.3em;font-size:14px;font-weight:600}
.link{border:0;background:none;color:var(--mute);width:100%;margin-top:6px}
.danger{color:var(--stop)}
.wide{width:100%;margin-top:12px}
.timer{font-size:52px;font-weight:750;text-align:center;font-variant-numeric:tabular-nums;margin:18px 0 4px}
.inrow{padding:14px 0;border-top:0}
@media(prefers-reduced-motion:reduce){.drape,.switch,.switch::after{transition:none}button:active{transform:none}}
</style>
</head>
<body>

<div id="offline" class="banner" hidden>Can't reach the curtain. Make sure your phone is on your home Wi-Fi and the curtain is plugged in.</div>

<header>
  <div>
    <h1>Curtain</h1>
    <p id="sub" class="muted">Connecting...</p>
  </div>
  <div class="clock" id="clock">--:--</div>
</header>

<div id="hint" class="card hint" hidden>
  <img src="/icon.png" alt="">
  <p id="hintTxt"></p>
  <button id="hintX">Got it</button>
</div>

<section class="card">
  <div class="window" id="win" aria-hidden="true">
    <div class="sun"></div>
    <div class="rod"></div>
    <div class="drape l" id="dl"></div>
    <div class="drape r" id="dr"></div>
  </div>
  <div class="status">
    <span id="stateTxt">...</span>
    <span id="lastTxt" class="muted"></span>
  </div>
  <div class="btns">
    <button class="big primary" id="bOpen">Open</button>
    <button class="big stop" id="bStop">Stop</button>
  </div>
  <div class="nag" id="partial" hidden>
    <p>Stopped partway. Tap Open to finish, or Reset to spin the motor back now.</p>
    <button id="bReset">Reset</button>
  </div>
  <div class="nag" id="setupNag" hidden>
    <p>First time? Do the 1-minute setup so it stops when the curtain is fully open.</p>
    <button id="bNag">Set up</button>
  </div>
</section>

<div class="sechead"><h2>Alarms</h2><button class="add" id="bAdd">+ Add</button></div>
<div id="alarms"></div>

<h2>Settings</h2>
<div class="card list">
  <button class="row" id="bSetup"><span>Set up / calibrate</span><span class="muted" id="runTxt"></span></button>
  <div class="row"><span>Speed</span><input type="range" id="speed" min="40" max="100" step="10" aria-label="Motor speed"><span id="speedTxt" class="muted" style="min-width:3em;text-align:right"></span></div>
  <label class="row"><span>Swap motor direction<br><span class="small muted">Turn on if Open turns the wrong way</span></span><input type="checkbox" class="switch" id="rev"></label>
</div>
<p class="small muted" id="info"></p>
<p class="small muted" id="speedNote" hidden>Speed changed: the timing was adjusted to match. Run setup again if it stops too early or too late.</p>

<div class="sheet" id="ed" hidden>
  <div class="panel" role="dialog" aria-labelledby="edTitle">
    <h2 id="edTitle">New alarm</h2>
    <p class="muted">The curtain opens at this time.</p>
    <input type="time" id="edTime" value="07:00" aria-label="Alarm time">
    <p class="lbl">Repeat on</p>
    <div class="days" id="edDays">
      <button data-d="1">Mo</button><button data-d="2">Tu</button><button data-d="3">We</button><button data-d="4">Th</button><button data-d="5">Fr</button><button data-d="6">Sa</button><button data-d="0">Su</button>
    </div>
    <div class="presets" id="edPresets"><button data-m="127">Every day</button><button data-m="62">Weekdays</button><button data-m="65">Weekends</button></div>
    <p class="err" id="edErr"></p>
    <div class="pair"><button id="edCancel">Cancel</button><button class="primary" id="edSave">Save</button></div>
    <button class="link danger" id="edDel">Delete alarm</button>
  </div>
</div>

<div class="sheet" id="wiz" hidden>
  <div class="panel" role="dialog" aria-label="Setup">
    <div class="wstep" data-s="1">
      <p class="kicker">Step 1 of 2</p>
      <h2>Check the direction</h2>
      <p class="muted">Tap "Run a bit". The motor turns the opening way for a moment, then spins back. The curtain should start to open first.</p>
      <button class="big wide" id="nRun">Run a bit</button>
      <label class="row inrow"><span>Went the wrong way?<br><span class="small muted">Turn this on, then try again</span></span><input type="checkbox" class="switch" id="rev2"></label>
      <div class="pair"><button id="w1Cancel">Cancel</button><button class="primary" id="w1Next">It opened</button></div>
    </div>
    <div class="wstep" data-s="2" hidden>
      <p class="kicker">Step 2 of 2</p>
      <h2>Time a full open</h2>
      <p class="muted">Close the curtain by hand. Then tap Start, and tap again the moment it's fully open.</p>
      <div class="timer" id="wTimer">0.0 s</div>
      <button class="big primary wide" id="wGo">Start</button>
      <p class="err" id="wMsg"></p>
      <button class="link" id="w2Cancel">Cancel</button>
    </div>
    <div class="wstep" data-s="3" hidden>
      <p class="kicker">Done</p>
      <h2>All set</h2>
      <p id="wDone"></p>
      <button class="big primary wide" id="w3Done">Done</button>
    </div>
  </div>
</div>

<script>
{
const $ = id => document.getElementById(id);
const DAYN = ['Sun','Mon','Tue','Wed','Thu','Fri','Sat'];
const HINT_KEY = 'curtainHintHidden';
let S = null, timer = null;
let edId = -1, edDays = 62;
let calRunning = false, calStart = 0, calTick = null;

function buzz(){ try { if (navigator.vibrate) navigator.vibrate(12); } catch(e){} }
function fmt(h, m){ return new Date(2000, 0, 1, h, m).toLocaleTimeString([], {hour:'numeric', minute:'2-digit'}); }
function pad(n){ return String(n).padStart(2, '0'); }
function daysTxt(d){
  if (d === 127) return 'Every day';
  if (d === 62) return 'Weekdays';
  if (d === 65) return 'Weekends';
  return [1,2,3,4,5,6,0].filter(i => d >> i & 1).map(i => DAYN[i]).join(' ');
}
function setOnline(ok){ $('offline').hidden = ok; }
function schedule(){ clearTimeout(timer); timer = setTimeout(poll, S && S.mode !== 'idle' ? 400 : 3000); }

async function poll(){
  try {
    const r = await fetch('/api/state', {cache:'no-store'});
    S = await r.json(); setOnline(true); render();
  } catch(e) { setOnline(false); }
  schedule();
}

// Sends a command; returns '' on success or an error message.
async function call(path){
  buzz();
  try {
    const r = await fetch(path, {method:'POST', cache:'no-store'});
    setOnline(true);
    if (!r.ok) { schedule(); return await r.text(); }
    S = await r.json(); render(); schedule(); return '';
  } catch(e) { setOnline(false); schedule(); return "Can't reach the curtain."; }
}

function drawCurtain(p){
  const w = (8 + (100 - p) * 0.42) + '%';
  $('dl').style.width = w; $('dr').style.width = w;
}

function lastTxt(){
  if (!S.last) return 'Not opened yet';
  const d = new Date(S.last * 1000), now = new Date(S.now * 1000);
  const day = new Date(now.getFullYear(), now.getMonth(), now.getDate());
  const diff = Math.round((day - new Date(d.getFullYear(), d.getMonth(), d.getDate())) / 864e5);
  const when = diff === 0 ? 'today' : diff === 1 ? 'yesterday' : d.toLocaleDateString([], {weekday:'long'});
  return 'Last opened ' + when + ' at ' + fmt(d.getHours(), d.getMinutes());
}

function nextTxt(){
  if (!S.timeOk) return 'Getting the time...';
  const now = S.wd * 1440 + S.h * 60 + S.m;
  let best = null;
  for (const a of S.alarms) {
    if (!a.en) continue;
    for (let k = 0; k <= 7; k++) {
      const wd = (S.wd + k) % 7;
      if (!(a.days >> wd & 1)) continue;
      const t = (S.wd + k) * 1440 + a.h * 60 + a.m;
      if (t <= now) continue;
      if (!best || t < best.t) best = {t, a, k};
      break;
    }
  }
  if (!best) return S.alarms.length ? 'All alarms are off' : 'No alarms set';
  const when = best.k === 0 ? 'today' : best.k === 1 ? 'tomorrow' : DAYN[(S.wd + best.k) % 7];
  return 'Next: opens ' + when + ' at ' + fmt(best.a.h, best.a.m);
}

function renderAlarms(){
  const L = $('alarms');
  const sig = JSON.stringify(S.alarms);
  if (L.dataset.sig === sig) return;
  L.dataset.sig = sig;
  if (!S.alarms.length) {
    L.innerHTML = '<div class="card empty">No alarms yet. Tap <b>+ Add</b> to open the curtain automatically in the morning.</div>';
    return;
  }
  L.innerHTML = S.alarms.slice()
    .sort((a, b) => (a.h * 60 + a.m) - (b.h * 60 + b.m))
    .map(a => {
      const id = Number(a.id);
      return '<div class="card alarm' + (a.en ? '' : ' off') + '">' +
        '<button class="ab" data-id="' + id + '"><span class="at">' + fmt(Number(a.h), Number(a.m)) + '</span>' +
        '<span class="ad">' + daysTxt(Number(a.days)) + '</span></button>' +
        '<input type="checkbox" class="switch" data-t="' + id + '"' + (a.en ? ' checked' : '') + ' aria-label="Alarm on or off"></div>';
    }).join('');
}

function render(){
  if (!S) return;
  const opening = S.mode === 'opening';
  const busy = S.mode !== 'idle';
  const resetting = S.mode === 'pause' || S.mode === 'rewind';
  const partial = S.mode === 'idle' && S.wound > 0;
  // Shows open while opening, spinning back, and for 10 minutes after; otherwise closed and ready.
  const recent = S.last && S.now - S.last < 600;
  drawCurtain(opening ? S.prog : resetting ? 100 : S.mode === 'calib' ? 50 :
    partial ? Math.min(100, S.wound * 100 / S.run) : (S.mode === 'idle' && recent) ? 100 : 0);
  $('stateTxt').textContent = opening ? 'Opening... ' + S.prog + '%' :
    resetting ? 'Opened' : S.mode === 'calib' ? 'Setting up...' : S.mode === 'nudge' ? 'Testing...' :
    partial ? 'Stopped partway' : recent ? 'Opened' : 'Ready';
  $('lastTxt').textContent = resetting
    ? 'Spinning back so it can be closed by hand... ' + Math.ceil(S.left / 1000) + ' s'
    : lastTxt();
  $('bOpen').textContent = opening ? 'Opening...' : resetting ? 'Resetting...' : 'Open';
  $('partial').hidden = !partial;
  $('bOpen').classList.toggle('busy', busy);
  $('bStop').classList.toggle('live', busy);
  if (S.timeOk) {
    $('clock').textContent = fmt(S.h, S.m);
    $('win').classList.toggle('night', S.h < 6 || S.h >= 20);
  } else $('clock').textContent = '--:--';
  $('sub').textContent = nextTxt();
  renderAlarms();
  if (document.activeElement !== $('speed')) $('speed').value = S.speed;
  $('speedTxt').textContent = $('speed').value + '%';
  $('rev').checked = !!S.rev; $('rev2').checked = !!S.rev;
  $('runTxt').textContent = S.cal ? (S.run / 1000).toFixed(1) + ' s to open' : 'Not done yet';
  $('setupNag').hidden = !!S.cal;
  const q = S.rssi > -60 ? 'strong' : S.rssi > -72 ? 'good' : 'weak';
  $('info').textContent = 'Wi-Fi signal ' + q + '  -  ' + S.ip + '  -  wakecurtain.local';
  if (calRunning && S.mode !== 'calib') {
    calRunning = false; clearInterval(calTick);
    $('wGo').textContent = 'Start'; $('wGo').classList.remove('stopnow');
    $('wMsg').textContent = 'It stopped by itself after 2 minutes. Try again.';
  }
}

// Main controls
$('bOpen').addEventListener('click', () => { if (!S || S.mode === 'idle') call('/api/open'); });
$('bStop').addEventListener('click', () => call('/api/stop'));
$('bReset').addEventListener('click', () => call('/api/rewind'));

// Alarm list
$('alarms').addEventListener('click', e => {
  const b = e.target.closest('.ab');
  if (b) openEditor(Number(b.dataset.id));
});
$('alarms').addEventListener('change', e => {
  const a = S && S.alarms.find(x => x.id === Number(e.target.dataset.t));
  if (a) call('/api/alarm/save?id=' + a.id + '&en=' + (e.target.checked ? 1 : 0) + '&h=' + a.h + '&m=' + a.m + '&days=' + a.days);
});
$('bAdd').addEventListener('click', () => openEditor(-1));

// Alarm editor
function paintEditor(){
  [...$('edDays').children].forEach(b => b.classList.toggle('on', !!(edDays >> Number(b.dataset.d) & 1)));
}
function openEditor(id){
  const a = S && S.alarms.find(x => x.id === id);
  edId = a ? a.id : -1;
  $('edTitle').textContent = a ? 'Edit alarm' : 'New alarm';
  $('edTime').value = a ? pad(a.h) + ':' + pad(a.m) : '07:00';
  edDays = a ? a.days : 62;
  $('edDel').hidden = !a; $('edErr').textContent = '';
  paintEditor(); $('ed').hidden = false;
}
$('edDays').addEventListener('click', e => { const b = e.target.closest('button'); if (!b) return; edDays ^= 1 << Number(b.dataset.d); $('edErr').textContent = ''; paintEditor(); });
$('edPresets').addEventListener('click', e => { const b = e.target.closest('button'); if (!b) return; edDays = Number(b.dataset.m); $('edErr').textContent = ''; paintEditor(); });
$('edTime').addEventListener('input', () => { $('edErr').textContent = ''; });
$('edCancel').addEventListener('click', () => { $('ed').hidden = true; });
$('ed').addEventListener('click', e => { if (e.target === $('ed')) $('ed').hidden = true; });
$('edSave').addEventListener('click', async () => {
  const v = $('edTime').value;
  if (!/^\d{2}:\d{2}/.test(v)) { $('edErr').textContent = 'Pick a time first.'; return; }
  if (!edDays) { $('edErr').textContent = 'Pick at least one day.'; return; }
  const [h, m] = v.split(':').map(Number);
  const err = await call('/api/alarm/save?id=' + edId + '&en=1&h=' + h + '&m=' + m + '&days=' + edDays);
  if (err) { $('edErr').textContent = err; return; }
  $('ed').hidden = true;
});
$('edDel').addEventListener('click', async () => {
  const err = await call('/api/alarm/delete?id=' + edId);
  if (err) { $('edErr').textContent = err; return; }
  $('ed').hidden = true;
});

// Settings
$('speed').addEventListener('input', e => { $('speedTxt').textContent = e.target.value + '%'; });
$('speed').addEventListener('change', e => { call('/api/settings?speed=' + e.target.value); $('speedNote').hidden = false; });
$('rev').addEventListener('change', e => call('/api/settings?rev=' + (e.target.checked ? 1 : 0)));
$('rev2').addEventListener('change', e => call('/api/settings?rev=' + (e.target.checked ? 1 : 0)));

// Setup wizard
function wizStep(n){ document.querySelectorAll('.wstep').forEach(s => s.hidden = Number(s.dataset.s) !== n); }
function openWizard(){ wizStep(1); $('wiz').hidden = false; }
function closeWizard(){
  if (calRunning) { calRunning = false; clearInterval(calTick); call('/api/cal/cancel'); }
  $('wGo').classList.remove('stopnow'); $('wiz').hidden = true;
}
$('bSetup').addEventListener('click', openWizard);
$('bNag').addEventListener('click', openWizard);
$('nRun').addEventListener('click', () => call('/api/nudge'));
$('w1Cancel').addEventListener('click', closeWizard);
$('w2Cancel').addEventListener('click', closeWizard);
$('w1Next').addEventListener('click', () => {
  wizStep(2); $('wGo').textContent = 'Start'; $('wTimer').textContent = '0.0 s'; $('wMsg').textContent = '';
});
$('wGo').addEventListener('click', async () => {
  if (!calRunning) {
    $('wMsg').textContent = '';
    const err = await call('/api/cal/start');
    if (err) { $('wMsg').textContent = err; return; }
    calRunning = true; calStart = Date.now();
    $('wGo').textContent = "It's fully open - stop"; $('wGo').classList.add('stopnow');
    calTick = setInterval(() => { $('wTimer').textContent = ((Date.now() - calStart) / 1000).toFixed(1) + ' s'; }, 100);
  } else {
    calRunning = false; clearInterval(calTick); $('wGo').classList.remove('stopnow');
    const err = await call('/api/cal/done');
    if (err) { $('wMsg').textContent = err; $('wGo').textContent = 'Start'; return; }
    $('wDone').textContent = 'A full open takes ' + (S.run / 1000).toFixed(1) + ' seconds. It\'s spinning back now. From now on, every open stops right there and then spins back the same amount, so the curtain can be closed by hand.';
    wizStep(3);
  }
});
$('w3Done').addEventListener('click', () => { $('wiz').hidden = true; });

// "Add to Home Screen" tip, shown until dismissed or opened from the home screen
const standalone = navigator.standalone === true || matchMedia('(display-mode: standalone)').matches;
let hintHidden = false;
try { hintHidden = localStorage.getItem(HINT_KEY) === '1'; } catch(e) {}
if (!standalone && !hintHidden) {
  const ios = /iPhone|iPad|iPod/.test(navigator.userAgent);
  $('hintTxt').innerHTML = ios
    ? 'Make it an app: tap <b>Share</b>, then <b>Add to Home Screen</b>.'
    : 'Make it an app: tap the <b>menu</b> (three dots), then <b>Add to Home screen</b>.';
  $('hint').hidden = false;
}
$('hintX').addEventListener('click', () => { $('hint').hidden = true; try { localStorage.setItem(HINT_KEY, '1'); } catch(e) {} });

document.addEventListener('visibilitychange', () => { if (!document.hidden) poll(); });
poll();
}
</script>
</body>
</html>
)rawliteral";
