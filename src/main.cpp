#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <FastLED.h>
#include <ArduinoJson.h>
#include "webpage.h"
#include "animations.h"
#include "presets.h"

// ---------------- CONFIG ----------------
#define DATA_PIN 15
CRGB leds[NUM_LEDS];

const char* ssid = "Settings";
const char* password = "procariota156";

WebServer server(80);
WebSocketsServer webSocket(81);

// ---------------- STATE ----------------
CRGB currentColor = CRGB::Red;
uint8_t brightness = 128;
uint8_t animation = 0;

// ---------------- FUNCTIONS ----------------
void handleWebSocket(uint8_t num, WStype_t type, uint8_t * payload, size_t length){
  if(type==WStype_TEXT){
    String msg = String((char*)payload);
    DynamicJsonDocument doc(256);
    deserializeJson(doc,msg);

    if(doc.containsKey("savePreset")){
      uint8_t idx = doc["savePreset"];
      savePreset(idx,currentColor,brightness,animation);
    }else{
      String c = doc["color"];
      if(c.length()==6){
        long val = strtol(c.c_str(),NULL,16);
        currentColor = CRGB((val>>16)&0xFF,(val>>8)&0xFF,val&0xFF);
      }
      brightness = doc["brightness"];
      animation = doc["animation"];
      FastLED.setBrightness(brightness);
    }
  }
}

// ---------------- SETUP ----------------
void setup(){
  Serial.begin(115200);
  FastLED.addLeds<WS2812B,DATA_PIN,GRB>(leds,NUM_LEDS);
  FastLED.setBrightness(brightness);

  initPresets(); // EEPROM init

  WiFi.begin(ssid,password);
  Serial.print("Connecting to WiFi");
  while(WiFi.status()!=WL_CONNECTED){ delay(500); Serial.print("."); }
  Serial.println("\nConnected! IP: " + WiFi.localIP().toString());

  // Web page
  server.on("/", [](){ server.send_P(200,"text/html",MAIN_page); });

  // Catch-all to prevent errors
  server.onNotFound([](){ server.send(200,"text/plain","OK"); });

  server.begin();

  // WebSocket
  webSocket.begin();
  webSocket.onEvent(handleWebSocket);
}

// ---------------- LOOP ----------------
void loop(){
  server.handleClient();
  webSocket.loop();

  switch(animation){
    case 0: animateStatic(currentColor); break;
    case 1: animateBlink(currentColor); break;
    case 2: animateRainbow(); break;
    case 3: animateColorWipe(currentColor); break;
    case 4: animateFade(currentColor); break;
    case 5: animateChase(currentColor); break;
    case 6: animateTheaterChase(currentColor); break;
  }
  delay(50); // Adjust for smoothness
}

