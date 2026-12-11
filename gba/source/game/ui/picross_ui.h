#ifndef PICROSS_UI_H
#define PICROSS_UI_H

#include <stdint.h>

// Drawing helpers shared by every screen. Bitmap fonts and icons are painted
// into the background; label* functions create sprite text.
namespace picross::ui {

// 5x7 capitals, digits and ! ? : - + . / % (lowercase is drawn uppercase).
int big_width(const char* text, int scale);
void big_text(int x, int y, const char* text, uint16_t color, uint16_t shadow, int scale);
void big_center(int center_x, int y, const char* text, uint16_t color, uint16_t shadow, int scale);

// 3x5 digits with : - / % and space.
int small_width(const char* text, int scale);
void small_text(int x, int y, const char* text, uint16_t color, int scale);

// Clue numbers: SMALL uses 3x5 digits with a narrow tens "1",
// BIG the 5x7 digits and LARGE the 5x7 digits at twice the size.
enum NumberFont : uint8_t { NUMBER_SMALL, NUMBER_BIG, NUMBER_LARGE };
int number_width(uint8_t value, NumberFont font);
int number_height(NumberFont font);
void number(int x, int y, uint8_t value, NumberFont font, uint16_t color);

enum Icon : uint8_t { ICON_HEART, ICON_SHIELD, ICON_COIN, ICON_ARROW, ICON_RUNE, ICON_HEART_EMPTY };
// Sheet icons are 9x9 drawn one pixel up and left of (x, y); color only
// applies to the arrow glyph.
void icon(int x, int y, Icon value, uint16_t color);

// Sheet frames (navy panel with gold border, parchment).
void wood_panel(int x, int y, int width, int height);
void parchment_panel(int x, int y, int width, int height);
// Menu button plate (bitmap only, labels are drawn separately).
void button(int x, int y, int width, int height, bool selected);
// Selectable row on parchment (yellow plate when selected).
void row(int x, int y, int width, int height, bool selected);
void separator(int x, int y, int width, uint16_t color);

void label(int x, int y, const char* text, uint16_t color);
void label_center(int center_x, int y, const char* text, uint16_t color);
void label_right(int right_x, int y, const char* text, uint16_t color);

// Writes the decimal value and returns a pointer to the terminating zero.
char* format_uint(char* out, uint32_t value);
// "MM:SS", capped at 99:59.
void format_time(char* out, uint32_t seconds);
// Concatenates two strings into out (size bytes) and returns out.
char* join(char* out, int size, const char* first, const char* second);

} // namespace picross::ui

#endif
