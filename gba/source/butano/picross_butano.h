#ifndef PICROSS_BUTANO_H
#define PICROSS_BUTANO_H

#include <stdbool.h>
#include <stdint.h>

// GBA KEYINPUT bit layout (also used by mGBA's setKeys).
enum {
    KEY_A = 0x0001, KEY_B = 0x0002, KEY_SELECT = 0x0004,
    KEY_START = 0x0008, KEY_RIGHT = 0x0010, KEY_LEFT = 0x0020,
    KEY_UP = 0x0040, KEY_DOWN = 0x0080, KEY_R = 0x0100, KEY_L = 0x0200,
    KEY_DPAD = KEY_RIGHT | KEY_LEFT | KEY_UP | KEY_DOWN
};

// Platform layer used by the game code. The ROM implements it with Butano
// (picross_butano.cpp); the host simulator in gba/tests/sim implements the
// same functions with a software frame buffer.
//
// Screen: 240x160 RGB555 bitmap (colors built with RGB() in the game style).
// Text and the title banner are sprites drawn above the bitmap.
namespace picross::butano {

constexpr int SCREEN_WIDTH = 240;
constexpr int SCREEN_HEIGHT = 160;

void init(void);
// Ends the current frame and waits for the next one (60 per second).
void update(void);
// Currently held keys (KEY_* mask), sampled once per frame.
uint16_t keys_held(void);

// Removes every text sprite and the banner.
void sprites_clear(void);
// 8x8 variable width font; (x, y) is the top-left corner in screen pixels.
void text(int x, int y, const char* value, uint16_t color);
int text_width(const char* value);
// Title artwork sprite, 144x54 pixels, top-left corner at (x, y).
void banner(int x, int y);

void clear(uint16_t color);
// Full screen darkened forge artwork.
void background(void);
void rect(int x, int y, int width, int height, uint16_t color);
// Lights every other pixel of the area (checkerboard, top-left pixel lit).
void checker(int x, int y, int width, int height, uint16_t color);
// 1bpp pattern: bit (width - 1 - column) of rows[row] lights a pixel.
// width <= 8; every pattern pixel becomes a scale x scale block.
void glyph(int x, int y, const uint8_t* rows, int width, int height,
           uint16_t color, int scale);
// Copies a width x height block of an image `stride` pixels wide (pass an
// offset pointer for sub-blocks). Only pixels with bit 15 set are drawn.
void image(int x, int y, const uint16_t* pixels, int stride, int width, int height);
// Fast copy of a full screen (240x160) opaque image; bit 15 is ignored.
void screen_image(const uint16_t* pixels);

} // namespace picross::butano

#endif
