#pragma once
#include <EEPROM.h>
#include <FastLED.h>

struct Preset { uint8_t r,g,b,brightness,animation; };
#define MAX_PRESETS 3
#define EEPROM_SIZE 64

void initPresets(){ EEPROM.begin(EEPROM_SIZE); }

void savePreset(uint8_t index, CRGB color, uint8_t brightness, uint8_t animation){
  int addr = index * sizeof(Preset);
  Preset p = {color.r, color.g, color.b, brightness, animation};
  EEPROM.put(addr,p);
  EEPROM.commit();
}

Preset loadPreset(uint8_t index){
  Preset p;
  int addr = index * sizeof(Preset);
  EEPROM.get(addr,p);
  return p;
}

