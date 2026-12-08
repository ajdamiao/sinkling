#pragma once
// Pixel-art sprites: the mascot (12 body styles, 8 moods) and the egg.
#include <Arduino.h>
#include "pet/pet.h"

namespace UI {
// mascot on a 20x16 grid of px-sized pixels at (ox, oy); reveal < 1 grows the body from the center (boot animation)
void drawPet(int ox, int oy, int px, Pet::Mood m, bool blink, uint32_t frame, float reveal = 1.0f);
// egg on a 12x14 grid; cracks = how many crack pixels, split = how far the halves are apart
void drawEgg(int ox, int oy, int px, int cracks, int split);
}  // namespace UI
