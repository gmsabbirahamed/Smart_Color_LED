#pragma once
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <FastLED.h>

// data model
struct Preset {
  uint8_t r,g,b;
  uint8_t brightness;
  uint8_t animation;
};

const char *PRESET_FILE = "/presets.json";
const uint8_t MAX_PRESETS = 6; // configurable

void initStorage(){
  if(!LittleFS.begin(true)){
    Serial.println("LittleFS mount failed");
  }
}
void savePresetsToFS(JsonArray &arr){
  File f = LittleFS.open(PRESET_FILE, "w");
  if(!f){ Serial.println("Failed to open preset file for writing"); return; }
  serializeJson(arr, f);
  f.close();
}
JsonArray loadPresetsFromFS(DynamicJsonDocument &docOut){
  // docOut must be large enough
  if(LittleFS.exists(PRESET_FILE)){
    File f = LittleFS.open(PRESET_FILE, "r");
    if(f){
      DeserializationError err = deserializeJson(docOut, f);
      f.close();
      if(!err && docOut.is<JsonArray>()){
        return docOut.as<JsonArray>();
      }
    }
  }
  // create default
  JsonArray arr = docOut.to<JsonArray>();
  for(uint8_t i=0;i<MAX_PRESETS;i++){
    JsonObject p = arr.createNestedObject();
    p["r"] = 255; p["g"] = 0; p["b"] = 0; p["brightness"] = 128; p["animation"] = 0;
  }
  savePresetsToFS(arr);
  return arr;
}

