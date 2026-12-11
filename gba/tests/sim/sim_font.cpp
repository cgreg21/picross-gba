#include "sim_font.h"

#include <cstdint>

namespace picross::sim {
namespace {

constexpr int SPRITE_COLUMNS = 32;
constexpr int GLYPH_SIZE = 8;
constexpr int ASCII_TILES = '~' - '!' + 1;
constexpr int UTF8_TILES = 16;
constexpr int FONT_TILES = ASCII_TILES + UTF8_TILES;

// Character widths of Butano common_variable_8x8_sprite_font.h: space, then
// '!'..'~', then the UTF-8 characters below.
// Copyright (c) 2020-2026 Gustavo Valiente, zlib License.
constexpr int8_t WIDTHS[1 + FONT_TILES] = {
    6, 3, 6, 7, 8, 8, 8, 3, 4, 4, 6, 7, 3, 7, 3, 8, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 3, 3, 7, 7, 7, 7,
    8, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 8, 7, 7, 7, 8, 7, 7, 7, 7, 8, 8, 7, 7, 7, 4, 8, 4, 7, 7,
    3, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 6, 5, 5, 5, 5, 5, 5, 5, 6, 5, 6, 5, 5, 5, 5, 3, 5, 8, 7,
    6, 7, 7, 7, 7, 7, 5, 5, 5, 5, 6, 6, 5, 3, 7};

// Code points of the font's UTF-8 characters, in tile order.
constexpr uint16_t UTF8_CODES[UTF8_TILES] = {0xC1, 0xC9, 0xCD, 0xD3, 0xDA, 0xDC, 0xD1, 0xE1,
                                             0xE9, 0xED, 0xF3, 0xFA, 0xFC, 0xF1, 0xA1, 0xBF};

int sequence_length(unsigned char lead) {
    if (lead >= 0xF0 && lead <= 0xF7) return 4;
    if (lead >= 0xE0) return lead <= 0xEF ? 3 : 1;
    if (lead >= 0xC0) return 2;
    return 1;
}

// Returns the tile of the character at `text` (-1 when unsupported) and
// advances `text` past it.
int next_tile(const unsigned char*& text) {
    unsigned char lead = *text;
    if (lead >= '!' && lead <= '~') {
        ++text;
        return lead - '!';
    }
    int length = sequence_length(lead);
    uint32_t code = lead & (0x7F >> length);
    int read = 1;
    while (read < length && (text[read] & 0xC0) == 0x80) code = code << 6 | (text[read++] & 0x3F);
    text += read;
    if (read != length || length != 2) return -1;
    for (int index = 0; index < UTF8_TILES; ++index) {
        if (UTF8_CODES[index] == code) return ASCII_TILES + index;
    }
    return -1;
}

} // namespace

TextLayout layout_text(const char* value) {
    TextLayout layout;
    int column = SPRITE_COLUMNS; // the first glyph always starts a sprite
    const unsigned char* text = reinterpret_cast<const unsigned char*>(value ? value : "");
    while (*text) {
        int advance;
        if (*text == ' ' || *text == '\t') {
            advance = *text == ' ' ? WIDTHS[0] : WIDTHS[0] * 4;
            ++text;
        } else {
            int tile = next_tile(text);
            if (tile < 0) {
                ++layout.unsupported;
                advance = WIDTHS['?' - ' '];
            } else {
                advance = WIDTHS[tile + 1];
                if (column + advance > SPRITE_COLUMNS) {
                    ++layout.sprites;
                    column = 0;
                }
                layout.glyphs.push_back({tile, layout.width, advance});
            }
        }
        layout.width += advance;
        column += advance;
    }
    return layout;
}

std::string Font::load(const std::string& path) {
    std::string error = load_indexed_bmp(path, image_);
    if (!error.empty()) return error;
    if (image_.width < GLYPH_SIZE || image_.height < GLYPH_SIZE * FONT_TILES) {
        return path + ": expected an 8 px wide sheet of " + std::to_string(FONT_TILES) + " 8x8 glyphs";
    }
    return "";
}

int Font::index(int tile, int x, int y) const {
    if (tile < 0 || tile >= FONT_TILES || x < 0 || x >= GLYPH_SIZE || y < 0 || y >= GLYPH_SIZE) return 0;
    return image_.indexes[(tile * GLYPH_SIZE + y) * image_.width + x];
}

// Same rule as shadow_color() in picross_butano.cpp: dark labels get a light
// shadow, light labels a dark one.
uint16_t text_shadow_color(uint16_t color) {
    constexpr uint16_t LIGHT_SHADOW = (214 >> 3) | ((188 >> 3) << 5) | ((140 >> 3) << 10);
    constexpr uint16_t DARK_SHADOW = (24 >> 3) | ((14 >> 3) << 5) | ((8 >> 3) << 10);
    int sum = (color & 31) + ((color >> 5) & 31) + ((color >> 10) & 31);
    return sum < 40 ? LIGHT_SHADOW : DARK_SHADOW;
}

} // namespace picross::sim
