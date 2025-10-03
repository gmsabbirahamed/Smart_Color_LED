#pragma once
#include <FastLED.h>
#include <Arduino.h>

#define NUM_LEDS_PER_STRIP 8   // change if different length per strip
#define MAX_STRIPS 2           // supports up to 2 strips (change if you need more)
extern CRGB *allLeds;         // pointer to full LED array
extern uint16_t totalLeds;    // total leds = NUM_LEDS_PER_STRIP * numStrips
extern uint8_t brightnessGlobal;

struct AnimationState {
  uint8_t animId = 0;
  uint32_t lastMillis = 0;
  uint8_t step = 0;
  uint8_t hue = 0;
  uint8_t chasePos = 0;
  bool blinkState = false;
};

void animationStatic(CRGB color) {
  fill_solid(allLeds, totalLeds, color);
  FastLED.show();
}
void animationBlink(CRGB color, AnimationState &s, uint32_t interval=400) {
  uint32_t now = millis();
  if (now - s.lastMillis < interval) return;
  s.lastMillis = now;
  s.blinkState = !s.blinkState;
  fill_solid(allLeds, totalLeds, s.blinkState ? color : CRGB::Black);
  FastLED.show();
}
void animationRainbow(AnimationState &s, uint32_t interval=30) {
  uint32_t now = millis();
  if (now - s.lastMillis < interval) return;
  s.lastMillis = now;
  for (uint16_t i=0;i<totalLeds;i++) allLeds[i] = CHSV(s.hue + i*8, 255, brightnessGlobal);
  FastLED.show();
  s.hue++;
}
void animationColorWipe(CRGB color, AnimationState &s, uint32_t interval=80) {
  uint32_t now = millis();
  if (now - s.lastMillis < interval) return;
  s.lastMillis = now;
  allLeds[s.step] = color;
  FastLED.show();
  s.step = (s.step + 1) % totalLeds;
}
void animationFade(CRGB color, AnimationState &s, uint32_t interval=8) {
  // smooth brightness up/down between 0..brightnessGlobal
  static int cur = 0;
  static int dir = 1;
  uint32_t now = millis();
  if (now - s.lastMillis < interval) return;
  s.lastMillis = now;
  cur += dir;
  if (cur >= brightnessGlobal) dir = -1;
  if (cur <= 0) dir = 1;
  FastLED.setBrightness(constrain(cur, 0, brightnessGlobal));
  fill_solid(allLeds, totalLeds, color);
  FastLED.show();
}
void animationChase(CRGB color, AnimationState &s, uint32_t interval=80) {
  uint32_t now = millis();
  if (now - s.lastMillis < interval) return;
  s.lastMillis = now;
  fill_solid(allLeds, totalLeds, CRGB::Black);
  allLeds[s.chasePos % totalLeds] = color;
  FastLED.show();
  s.chasePos = (s.chasePos + 1) % totalLeds;
}
void animationTheaterChase(CRGB color, AnimationState &s, uint32_t interval=120) {
  uint32_t now = millis();
  if (now - s.lastMillis < interval) return;
  s.lastMillis = now;
  fill_solid(allLeds, totalLeds, CRGB::Black);
  for (uint16_t i=0;i<totalLeds;i++){
    if ((i + s.step) % 3 == 0) allLeds[i] = color;
  }
  FastLED.show();
  s.step = (s.step + 1) % 3;
}

