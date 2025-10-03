#pragma once
const char MAIN_page[] PROGMEM = R"=====(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Smart Light Pro v2</title>
<style>
:root{--bg:#0b0b10;--card:#111;--accent:#3bd671;--muted:#9aa0a6}
body{margin:0;font-family:Inter,Arial;background:var(--bg);color:#fff}
.container{padding:16px;max-width:520px;margin:0 auto}
.card{background:var(--card);padding:12px;border-radius:12px;margin-bottom:12px;box-shadow:0 6px 18px rgba(0,0,0,0.6)}
h1{margin:6px 0 12px;font-size:20px;color:var(--accent)}
.row{display:flex;gap:8px;align-items:center}
input[type=color]{width:64px;height:48px;border-radius:8px;border:0;padding:0}
.range{width:100%}
select,button,input[type=number],input[type=time]{width:100%;padding:8px;border-radius:8px;border:0;background:#222;color:#fff}
.controls{display:grid;grid-template-columns:1fr 1fr;gap:8px}
.small{font-size:13px;color:var(--muted)}
.btn{background:var(--accent);border:0;padding:10px;border-radius:8px;color:#022;cursor:pointer}
.btn.secondary{background:#333;color:#fff}
.footer{font-size:12px;color:var(--muted);text-align:center;margin-top:12px}
</style>
</head>
<body>
<div class="container">
  <div class="card"><h1>Smart Light Pro v2</h1>
    <div class="row"><label>Strip:</label><select id="stripSelect"><option value="0">Strip 1</option><option value="1">Strip 2</option></select></div>
    <div class="row" style="margin-top:8px;">
      <input type="color" id="color" value="#ff4000">
      <div style="flex:1;margin-left:8px">
        <div class="small">Brightness</div>
        <input id="brightness" type="range" min="0" max="255" class="range" value="128">
      </div>
    </div>

    <div style="margin-top:8px">
      <div class="small">Animation</div>
      <select id="animation">
        <option value="0">Static</option>
        <option value="1">Blink</option>
        <option value="2">Rainbow</option>
        <option value="3">Color Wipe</option>
        <option value="4">Fade</option>
        <option value="5">Chase</option>
        <option value="6">Theater Chase</option>
      </select>
    </div>

    <div style="margin-top:12px" class="controls">
      <button class="btn" id="applyBtn">Apply</button>
      <button class="btn secondary" id="savePresetBtn">Save Preset</button>
    </div>

    <div style="margin-top:12px">
      <div class="small">Presets</div>
      <select id="presetList"></select>
      <div style="display:flex;gap:8px;margin-top:8px">
        <button class="btn" id="loadPresetBtn">Load</button>
        <button class="btn secondary" id="deletePresetBtn">Delete</button>
      </div>
    </div>
  </div>

  <div class="card">
    <div class="small">Scheduler (local time)</div>
    <div style="display:grid;grid-template-columns:1fr 1fr;gap:8px;margin-top:8px">
      <input type="time" id="onTime" value="19:00">
      <input type="time" id="offTime" value="23:00">
    </div>
    <div style="margin-top:8px;display:flex;gap:8px">
      <select id="scheduleEnable"><option value="0">Disabled</option><option value="1">Enabled</option></select>
      <button class="btn" id="saveScheduleBtn">Save Schedule</button>
    </div>
    <div class="small" style="margin-top:8px">Schedule will be evaluated on the device. Make sure device time is correct (NTP).</div>
  </div>

  <div class="card">
    <div class="small">OTA & Device</div>
    <div style="display:flex;gap:8px;margin-top:8px">
      <button class="btn" id="otaBtn">Trigger OTA</button>
      <button class="btn secondary" id="rebootBtn">Reboot</button>
    </div>
    <div id="status" class="small" style="margin-top:8px"></div>
  </div>

  <div class="footer">Connected via WebSocket. Local only.</div>
</div>

<script>
const ws = new WebSocket(`ws://${window.location.hostname}:81/`);
const status = document.getElementById('status');

ws.onopen = () => status.innerText = "Connected";
ws.onclose = () => status.innerText = "Disconnected, retrying...";
ws.onmessage = (evt) => {
  try{
    const msg = JSON.parse(evt.data);
    if(msg.type === 'status') {
      status.innerText = msg.text;
    }
    if(msg.type === 'presets') {
      const sel = document.getElementById('presetList'); sel.innerHTML = '';
      msg.presets.forEach((p,i)=> sel.add(new Option('Preset '+(i+1), i)));
    }
  }catch(e){ console.log('WS parse', e) }
};

function send(obj){ if(ws.readyState === WebSocket.OPEN) ws.send(JSON.stringify(obj)); else alert('WS not open'); }

document.getElementById('applyBtn').onclick = () => {
  const color = document.getElementById('color').value.substring(1);
  const brightness = Number(document.getElementById('brightness').value);
  const anim = Number(document.getElementById('animation').value);
  const strip = Number(document.getElementById('stripSelect').value);
  send({cmd:'apply', strip, color, brightness, animation: anim});
};

document.getElementById('savePresetBtn').onclick = () => {
  const color = document.getElementById('color').value.substring(1);
  const brightness = Number(document.getElementById('brightness').value);
  const anim = Number(document.getElementById('animation').value);
  send({cmd:'savePreset', color, brightness, animation: anim});
};

document.getElementById('loadPresetBtn').onclick = () => {
  const idx = Number(document.getElementById('presetList').value);
  send({cmd:'loadPreset', index: idx});
};

document.getElementById('deletePresetBtn').onclick = () => {
  const idx = Number(document.getElementById('presetList').value);
  send({cmd:'deletePreset', index: idx});
};

document.getElementById('saveScheduleBtn').onclick = () => {
  const onT = document.getElementById('onTime').value;
  const offT = document.getElementById('offTime').value;
  const en = Number(document.getElementById('scheduleEnable').value);
  send({cmd:'saveSchedule', on: onT, off: offT, enabled: en});
};

document.getElementById('otaBtn').onclick = () => { if(confirm('Trigger OTA mode? Then upload via Arduino IDE/PlatformIO OTA')) send({cmd:'ota'}); };
document.getElementById('rebootBtn').onclick = () => { if(confirm('Reboot device?')) send({cmd:'reboot'}); };

setInterval(()=>{ send({cmd:'ping'}); },5000);
</script>
</body>
</html>
)=====";

