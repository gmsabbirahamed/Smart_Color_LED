#pragma once
#include <FastLED.h>

#define NUM_LEDS 8
extern CRGB leds[NUM_LEDS];
extern uint8_t brightness;

void animateStatic(CRGB color){ FastLED.showColor(color); }
void animateBlink(CRGB color){ static bool state=false; FastLED.showColor(state?color:CRGB::Black); state=!state; }
void animateRainbow(){ static uint8_t hue=0; for(int i=0;i<NUM_LEDS;i++) leds[i]=CHSV(hue+i*32,255,brightness); FastLED.show(); hue++; }
void animateColorWipe(CRGB color){ static uint8_t i=0; leds[i]=color; FastLED.show(); i=(i+1)%NUM_LEDS; }
void animateFade(CRGB color){ static bool up=true; static uint8_t b=0; FastLED.setBrightness(b); FastLED.showColor(color); if(up){b++; if(b>=brightness)up=false;}else{b--; if(b<=0)up=true;} }
void animateChase(CRGB color){ static uint8_t pos=0; fill_solid(leds, NUM_LEDS, CRGB::Black); leds[pos]=color; FastLED.show(); pos=(pos+1)%NUM_LEDS; }
void animateTheaterChase(CRGB color){ static uint8_t offset=0; for(int i=0;i<NUM_LEDS;i++){ if((i+offset)%3==0)leds[i]=color; else leds[i]=CRGB::Black;} FastLED.show(); offset=(offset+1)%3; }

