#ifndef SIM_FONT_H
#define SIM_FONT_H

#include <cstdint>
#include <string>
#include <vector>

#include "sim_bmp.h"

namespace picross::sim {

// Layout of one text() call with Butano's common::variable_8x8_sprite_font,
// as built by bn::sprite_text_generator (one 32x8 sprite per started block).
struct TextLayout {
    struct Glyph {
        int tile;
        int x; // relative to the text origin
        int width;
    };
    std::vector<Glyph> glyphs;
    int sprites = 0;
    int width = 0;       // equals sprite_text_generator::width()
    int unsupported = 0; // characters the ROM would reject with BN_ERROR
};

TextLayout layout_text(const char* value);

// 8x8 glyph tiles of common_variable_8x8_font.bmp, starting at '!'.
class Font {
public:
    std::string load(const std::string& path);
    // Palette index of a glyph pixel (0: transparent, 14: glyph, 12: shadow).
    int index(int tile, int x, int y) const;

private:
    IndexedImage image_;
};

// Text palette of the ROM (text_palette() in picross_butano.cpp): font index 12
// gets text_shadow_color(color), every other non-zero index the label colour.
constexpr int FONT_SHADOW_INDEX = 12;
uint16_t text_shadow_color(uint16_t color);

} // namespace picross::sim

#endif
