#pragma once
#include <Arduino.h>

// The Sinkling mascot: name, level and mood.
namespace Pet {

enum Mood : uint8_t { FELIZ, COMENDO, RAJADA, TEDIO, DORMINDO, PAUSADO, SEMWIFI, RECORDE };

void   begin();
bool   needsBirth();                 // first launch: not hatched yet
void   reset();                      // clears name and "born": the egg hatches again on next boot
void   wipe();                       // reset + default style + level and count from zero
uint32_t eaten();                    // ads eaten since this mascot was born
String hatch();                      // picks a random name, saves it and marks as born
const String& name();
bool   setName(const String& n);     // false if the name is empty after cleanup
String randomName();                 // a random name (one word, no numbers)
uint32_t combos();

// mascot style (body): 12 models, drawn in ui.cpp
static const uint8_t MODELS = 12;
uint8_t model();
void    setModel(uint8_t m);

// accessory: 0 follows the level, 1..6 the look of that level (only if unlocked), 7 none
static const uint8_t ACC_AUTO = 0, ACC_NONE = 7;
uint8_t accessory();
void    setAccessory(uint8_t a);
int     look();                      // what to draw: 0 nothing, 1..6 a level's accessory

// level from total blocked
int         level(uint32_t total, float* frac = nullptr);
const char* levelName(int lv);

// current mood (call on every draw)
void   update();
Mood   mood();
const char* moodId(Mood m);
String line();                       // speech bubble text
}  // namespace Pet
