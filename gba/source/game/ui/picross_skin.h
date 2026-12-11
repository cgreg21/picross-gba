#ifndef PICROSS_SKIN_H
#define PICROSS_SKIN_H

#include <stdint.h>

// Artwork cut from assets/dwarf-picross-sheet.png by tools/generate_skin.py
// and painted into the bitmap layer.
namespace picross::skin {

struct Picture
{
    int16_t width;
    int16_t height;
    const uint16_t* pixels;
};

// 9-slice frame: the picture holds the borders around a single repeated
// row and column.
struct Frame
{
    Picture picture;
    uint8_t left;
    uint8_t top;
    uint8_t right;
    uint8_t bottom;
};

// Same order as IMAGES in tools/generate_skin.py.
enum Image : uint8_t
{
    LOGO, FACE_HURT,
    HEART, HEART_EMPTY, COIN, WARD, RUNE,
    PICK, COMPASS, HEART_BIG, RUNE_BIG, WARD_BIG, ORE,
    TROPHY, CHEST
};

// Same order as KITS in tools/generate_skin.py.
enum FrameKind : uint8_t { FRAME_PARCHMENT, FRAME_PANEL, FRAME_BUTTON, FRAME_BUTTON_ON };

int width(Image value);
int height(Image value);
void draw(int x, int y, Image value);
void draw_center(int center_x, int y, Image value);
void frame(int x, int y, int width, int height, FrameKind kind);
// Full screen stone wall behind every screen.
void backdrop();

} // namespace picross::skin

#endif
