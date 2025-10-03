#pragma once
const char MAIN_page[] PROGMEM = R"=====(
<!DOCTYPE html>
<html>
<head>
<title>ESP32 Smart Light Pro</title>
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<style>
body { font-family: Arial; text-align:center; background:#111; color:white; }
input, select, button { padding:10px; margin:10px; width:80%; max-width:300px; }
h2 { color:#0f0; }
</style>
</head>
<body>
<h2>Smart Light Pro</h2>
<input type="color" id="colorPicker" value="#ff0000"><br>
<label>Brightness:</label>
<input type="range" id="brightness" min="0" max="255" value="128"><br>
<label>Animation:</label>
<select id="animation">
<option value="0">Static</option>
<option value="1">Blink</option>
<option value="2">Rainbow</option>
<option value="3">Color Wipe</option>
<option value="4">Fade</option>
<option value="5">Chase</option>
<option value="6">Theater Chase</option>
</select><br>
<label>Preset:</label>
<select id="presetSelect">
<option value="0">Preset 1</option>
<option value="1">Preset 2</option>
<option value="2">Preset 3</option>
</select><br>
<button onclick="sendUpdate()">Update</button>
<button onclick="savePreset()">Save Preset</button>

<script>
var gateway = `ws://${window.location.hostname}:81/`; // WebSocket port
var websocket;

function initWebSocket() {
  websocket = new WebSocket(gateway);
  websocket.onopen = function(evt) { console.log('Connected'); };
  websocket.onclose = function(evt) { console.log('Disconnected, retrying'); setTimeout(initWebSocket,2000); };
  websocket.onmessage = function(evt) {
    var data = JSON.parse(evt.data);
    if(data.color) document.getElementById("colorPicker").value = "#" + data.color;
    if(data.brightness) document.getElementById("brightness").value = data.brightness;
    if(data.animation) document.getElementById("animation").value = data.animation;
  };
}

function sendUpdate() {
  var color = document.getElementById("colorPicker").value.substring(1);
  var brightness = document.getElementById("brightness").value;
  var animation = document.getElementById("animation").value;
  websocket.send(JSON.stringify({color: color, brightness: brightness, animation: animation}));
}

function savePreset() {
  var preset = document.getElementById("presetSelect").value;
  var color = document.getElementById("colorPicker").value.substring(1);
  var brightness = document.getElementById("brightness").value;
  var animation = document.getElementById("animation").value;
  websocket.send(JSON.stringify({savePreset: preset, color: color, brightness: brightness, animation: animation}));
}

window.addEventListener('load', initWebSocket);
</script>
</body>
</html>
)=====";

