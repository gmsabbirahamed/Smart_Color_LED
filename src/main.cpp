#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <FastLED.h>
#include <ArduinoOTA.h>
#include "animations.h"
#include "presets.h"
#include "webpage.h"
#include <time.h>

// ----------------- CONFIG (edit these) -----------------
const char* WIFI_SSID = "Settings";
const char* WIFI_PASS = "procariota156";

#define DATA_PIN_1 15     // data pin for strip 1
#define DATA_PIN_2 18    // data pin for strip 2 (if used)
#define NUM_STRIPS 1     // set 1 or 2
#define NUM_LEDS_PER_STRIP 8

// timezone offset in seconds (Dhaka = +6*3600). Adjust as needed.
const long GMT_OFFSET_SEC = 6 * 3600;
const int DAYLIGHT_OFFSET_SEC = 0;

// ----------------- Globals -----------------
uint8_t brightnessGlobal = 128;
uint16_t totalLeds = NUM_STRIPS * NUM_LEDS_PER_STRIP;
CRGB *ledsArray = nullptr; // allocate later
CRGB *allLeds = nullptr;   // alias used by animations
AnimationState animState;  // single shared state (can be expanded per-strip)
WebServer server(80);
WebSocketsServer webSocket(81);

// schedule model
struct Schedule { bool enabled=false; uint8_t onHour=19, onMin=0; uint8_t offHour=23, offMin=0; };
Schedule deviceSchedule;

// preset JSON doc
DynamicJsonDocument presetsDoc(2048);
JsonArray presetsArr;

// ----------------- Helper: time -----------------
void syncTime(){
  configTime(GMT_OFFSET_SEC, DAYLIGHT_OFFSET_SEC, "pool.ntp.org", "time.google.com");
  Serial.println("Syncing time...");
  for(int i=0;i<10 && time(nullptr) < 100000; ++i){
    delay(500);
  }
  time_t now = time(nullptr);
  Serial.println("Time: " + String(ctime(&now)));
}

// ----------------- WebSocket broadcaster -----------------
void broadcastStatus(const String &txt){
  StaticJsonDocument<256> d;
  d["type"] = "status";
  d["text"] = txt;
  String out; serializeJson(d, out);
  webSocket.broadcastTXT(out);
}

void broadcastPresets(){
  StaticJsonDocument<1024> d;
  d["type"] = "presets";
  JsonArray pa = d.createNestedArray("presets");
  for(auto p : presetsArr) {
    JsonObject obj = pa.createNestedObject();
    obj["r"]=p["r"]; obj["g"]=p["g"]; obj["b"]=p["b"]; obj["brightness"]=p["brightness"]; obj["animation"]=p["animation"];
  }
  String out; serializeJson(d, out);
  webSocket.broadcastTXT(out);
}

// ----------------- Apply a setting to a strip -----------------
void applyToStrip(uint8_t stripIndex, uint32_t colorHex, uint8_t brightness, uint8_t animationId){
  // compute pointer offset
  uint16_t base = stripIndex * NUM_LEDS_PER_STRIP;
  CRGB color((colorHex >> 16) & 0xFF, (colorHex >> 8) & 0xFF, colorHex & 0xFF);
  FastLED.setBrightness(brightness);
  // For simplicity apply same animation across entire combined array (multi-strip handling can be segment-specific)
  // But you may implement per-strip separate states.
  switch(animationId){
    case 0: animationStatic(color); break;
    case 1: animationBlink(color, animState); break;
    case 2: animationRainbow(animState); break;
    case 3: animationColorWipe(color, animState); break;
    case 4: animationFade(color, animState); break;
    case 5: animationChase(color, animState); break;
    case 6: animationTheaterChase(color, animState); break;
    default: animationStatic(color);
  }
}

// ----------------- Load/Save schedule to FS -----------------
const char *SCHED_FILE = "/schedule.json";
void loadScheduleFromFS(){
  if(LittleFS.exists(SCHED_FILE)){
    File f = LittleFS.open(SCHED_FILE,"r");
    DynamicJsonDocument d(256);
    if(deserializeJson(d, f) == DeserializationError::Ok){
      deviceSchedule.enabled = d["enabled"];
      String on = d["on"]; String off = d["off"];
      int oh = on.substring(0,2).toInt(); int om = on.substring(3,5).toInt();
      int fh = off.substring(0,2).toInt(); int fm = off.substring(3,5).toInt();
      deviceSchedule.onHour = oh; deviceSchedule.onMin = om;
      deviceSchedule.offHour = fh; deviceSchedule.offMin = fm;
    }
    f.close();
  }
}
void saveScheduleToFS(){
  DynamicJsonDocument d(256);
  d["enabled"] = deviceSchedule.enabled;
  char buf[6];
  sprintf(buf, "%02d:%02d", deviceSchedule.onHour, deviceSchedule.onMin);
  d["on"] = String(buf);
  sprintf(buf, "%02d:%02d", deviceSchedule.offHour, deviceSchedule.offMin);
  d["off"] = String(buf);
  File f = LittleFS.open(SCHED_FILE, "w");
  serializeJson(d, f);
  f.close();
}

// ----------------- WebSocket handling -----------------
void handleWebSocketEvent(uint8_t num, WStype_t type, uint8_t * payload, size_t length){
  if(type != WStype_TEXT) return;
  String s = String((char*)payload);
  DynamicJsonDocument doc(1024);
  auto err = deserializeJson(doc, s);
  if(err) { Serial.println("JSON decode error"); return; }
  if(doc.containsKey("cmd")){
    String cmd = doc["cmd"].as<String>();
    if(cmd == "apply"){
      String colorStr = doc["color"]; uint32_t colorVal = strtoul(colorStr.c_str(), nullptr, 16);
      uint8_t brightness = doc["brightness"];
      uint8_t anim = doc["animation"];
      uint8_t strip = doc["strip"];
      brightnessGlobal = brightness;
      applyToStrip(strip, colorVal, brightness, anim);
      broadcastStatus("Applied");
    } else if(cmd == "savePreset"){
      // append to presetsArr or replace first free
      JsonObject p = presetsArr.createNestedObject();
      String color = doc["color"]; uint32_t c = strtoul(color.c_str(), nullptr, 16);
      p["r"] = (c>>16)&0xFF; p["g"] = (c>>8)&0xFF; p["b"] = c & 0xFF;
      p["brightness"] = (uint8_t)doc["brightness"];
      p["animation"] = (uint8_t)doc["animation"];
      savePresetsToFS(presetsArr);
      broadcastPresets();
      broadcastStatus("Preset saved");
    } else if(cmd == "loadPreset"){
      int idx = doc["index"];
      if(idx >=0 && idx < (int)presetsArr.size()){
        JsonObject p = presetsArr[idx];
        uint32_t c = (p["r"].as<uint32_t>()<<16) | (p["g"].as<uint32_t>()<<8) | p["b"].as<uint32_t>();
        brightnessGlobal = p["brightness"];
        applyToStrip(0, c, p["brightness"], p["animation"]);
        broadcastStatus("Preset loaded");
      }
    } else if(cmd == "deletePreset"){
      int idx = doc["index"];
      // simple delete by rebuilding array
      DynamicJsonDocument newDoc(2048);
      JsonArray newArr = newDoc.to<JsonArray>();
      for(uint8_t i=0;i<presetsArr.size();++i){
        if(i==idx) continue;
        JsonObject cur = presetsArr[i];
        JsonObject n = newArr.createNestedObject();
        n["r"]=cur["r"]; n["g"]=cur["g"]; n["b"]=cur["b"]; n["brightness"]=cur["brightness"]; n["animation"]=cur["animation"];
      }
      savePresetsToFS(newArr);
      // reload into presetsArr
      presetsDoc.clear(); presetsArr = loadPresetsFromFS(presetsDoc);
      broadcastPresets();
      broadcastStatus("Preset deleted");
    } else if(cmd == "saveSchedule"){
      String on = doc["on"]; String off = doc["off"]; int en = doc["enabled"];
      deviceSchedule.enabled = en;
      deviceSchedule.onHour = on.substring(0,2).toInt(); deviceSchedule.onMin = on.substring(3,5).toInt();
      deviceSchedule.offHour = off.substring(0,2).toInt(); deviceSchedule.offMin = off.substring(3,5).toInt();
      saveScheduleToFS();
      broadcastStatus("Schedule saved");
    } else if(cmd == "ota"){
      broadcastStatus("OTA triggered: switch to OTA uploader");
      // device will stay running; user must initiate OTA uploader from IDE
      // optionally set a flag to accept OTA now for X seconds
    } else if(cmd == "reboot"){
      broadcastStatus("Rebooting...");
      delay(200);
      ESP.restart();
    } else if(cmd == "ping"){
      // client heartbeat
      // optionally reply with status
      broadcastStatus("OK");
    }
  }
}

// ----------------- Web server handlers -----------------
void handleRoot(){
  server.send_P(200, "text/html", MAIN_page);
}
void onNotFound(){
  // prevent debug spam
  server.send(200, "text/plain", "OK");
}

// ----------------- Scheduler check -----------------
bool timeInRange(int h, int m, int sh, int sm, int eh, int em){
  int nowMin = h*60 + m;
  int sMin = sh*60 + sm;
  int eMin = eh*60 + em;
  if(sMin <= eMin) return nowMin >= sMin && nowMin < eMin;
  // overnight
  return nowMin >= sMin || nowMin < eMin;
}
void checkSchedule(){
  if(!deviceSchedule.enabled) return;
  struct tm timeinfo;
  time_t now = time(nullptr);
  localtime_r(&now, &timeinfo);
  if(timeInRange(timeinfo.tm_hour, timeinfo.tm_min, deviceSchedule.onHour, deviceSchedule.onMin, deviceSchedule.offHour, deviceSchedule.offMin)){
    // turn on with last preset/last state (for demo we set warm white)
    applyToStrip(0, 0xFFAE5F, deviceSchedule.enabled ? 200 : 128, 0);
  } else {
    // turn off
    fill_solid(allLeds, totalLeds, CRGB::Black);
    FastLED.show();
  }
}

// ----------------- Setup -----------------
void setup(){
  Serial.begin(115200);
  delay(100);

  // prepare FS
  initStorage();
  // load presets
  presetsArr = loadPresetsFromFS(presetsDoc);

  // allocate LED arrays
  totalLeds = NUM_STRIPS * NUM_LEDS_PER_STRIP;
  ledsArray = (CRGB*)malloc(sizeof(CRGB) * totalLeds);
  allLeds = ledsArray;
  FastLED.addLeds<WS2812B, DATA_PIN_1, GRB>(ledsArray, NUM_LEDS_PER_STRIP);
  if(NUM_STRIPS >= 2){
    // attach second strip starting at offset
    FastLED.addLeds<WS2812B, DATA_PIN_2, GRB>(ledsArray + NUM_LEDS_PER_STRIP, NUM_LEDS_PER_STRIP);
  }
  FastLED.setBrightness(brightnessGlobal);
  FastLED.clear(); FastLED.show();

  // WiFi
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Connecting to WiFi");
  unsigned long start = millis();
  while(WiFi.status() != WL_CONNECTED && millis() - start < 20000){
    delay(300); Serial.print(".");
  }
  Serial.println();
  if(WiFi.status() == WL_CONNECTED){
    Serial.println("IP: " + WiFi.localIP().toString());
  } else {
    Serial.println("WiFi failed - continue as AP not implemented in this sketch");
  }

  // time
  syncTime();
  loadScheduleFromFS();

  // server
  server.on("/", handleRoot);
  server.onNotFound(onNotFound);
  server.begin();

  // WebSocket
  webSocket.begin();
  webSocket.onEvent(handleWebSocketEvent);

  // OTA
  ArduinoOTA.setHostname("ESP32-SmartLight");
  ArduinoOTA.onStart([](){ Serial.println("OTA Start"); });
  ArduinoOTA.onEnd([](){ Serial.println("\nOTA End"); });
  ArduinoOTA.onError([](ota_error_t err){ Serial.printf("OTA Error[%u]\n", err); });
  ArduinoOTA.begin();

  broadcastPresets();
  broadcastStatus("Ready");
}

// ----------------- Loop -----------------
void loop(){
  server.handleClient();
  webSocket.loop();
  // ArduinoOTA.poll();

  // Run scheduled check every 30s
  static uint32_t schedLast = 0;
  if(millis() - schedLast > 30000){
    schedLast = millis();
    checkSchedule();
  }

  // keep animation running if needed (we already do via animation functions called from applyToStrip)
  // small delay
  delay(20);
}

