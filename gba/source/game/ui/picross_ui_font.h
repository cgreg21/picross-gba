#ifndef PICROSS_UI_FONT_H
#define PICROSS_UI_FONT_H

#include <stdint.h>

namespace picross::ui {

// 7 rows, 5 columns (bit 4 is the leftmost pixel). nullptr when blank.
const uint8_t* big_glyph(char character);
// 5 rows; *width receives the glyph width (1..3). nullptr when blank.
const uint8_t* small_glyph(char character, int* width);
// Narrow "1" used as the tens digit of small clue numbers.
const uint8_t* small_narrow_one();
const uint8_t* icon_glyph(uint8_t icon, int* width, int* height);

} // namespace picross::ui

#endif
