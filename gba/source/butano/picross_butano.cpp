#include "bn_core.h"
#include "bn_keypad.h"
#include "bn_color.h"
#include "bn_memory.h"
#include "bn_optional.h"
#include "bn_vector.h"
#include "bn_sprite_ptr.h"
#include "bn_sprite_text_generator.h"
#include "bn_sprite_palette_item.h"
#include "bn_sp_direct_bitmap_bg_ptr.h"
#include "bn_sprite_items_picross_banner.h"
#include "common_variable_8x8_sprite_font.h"
#include "picross_audio.h"
#include "picross_bitmap.h"
#include "picross_butano.h"

namespace {

constexpr int MAX_TEXT_PALETTES = 15;
constexpr int GLYPH_INDEX = 14;
constexpr int SHADOW_INDEX = 12;

// Dark text (on parchment) gets a light shadow, light text (on wood) a dark one.
constexpr uint16_t LIGHT_SHADOW = (214 >> 3) | ((188 >> 3) << 5) | ((140 >> 3) << 10);
constexpr uint16_t DARK_SHADOW = (24 >> 3) | ((14 >> 3) << 5) | ((8 >> 3) << 10);

bn::optional<bn::sp_direct_bitmap_bg_ptr> bitmap_layer;
bn::optional<bn::sprite_text_generator> generator;
bn::vector<bn::sprite_ptr, 125> text_sprites;
bn::vector<bn::sprite_ptr, 3> banner_sprites;

// Palette storage must outlive the sprites that reference it.
bn::color palette_colors[MAX_TEXT_PALETTES][16];
uint16_t palette_keys[MAX_TEXT_PALETTES];
int palette_count = 0;

uint16_t shadow_color(uint16_t color)
{
    int sum = (color & 31) + ((color >> 5) & 31) + ((color >> 10) & 31);
    return sum < 40 ? LIGHT_SHADOW : DARK_SHADOW;
}

bn::sprite_palette_item text_palette(uint16_t color)
{
    int index = 0;
    while(index < palette_count && palette_keys[index] != color)
    {
        ++index;
    }

    if(index == palette_count)
    {
        if(palette_count == MAX_TEXT_PALETTES)
        {
            index = MAX_TEXT_PALETTES - 1;
        }
        else
        {
            ++palette_count;
        }

        palette_keys[index] = color;
        palette_colors[index][0] = bn::color(0);
        for(int entry = 1; entry < 16; ++entry)
        {
            palette_colors[index][entry] = bn::color(color);
        }

        palette_colors[index][GLYPH_INDEX] = bn::color(color);
        palette_colors[index][SHADOW_INDEX] = bn::color(shadow_color(color));
    }

    return bn::sprite_palette_item(bn::span<const bn::color>(palette_colors[index]), bn::bpp_mode::BPP_4);
}

}

namespace picross::butano {

void init(void)
{
    bn::core::init();

    // The bitmap must stay behind sprites (same priority as their default).
    bitmap_layer = bn::sp_direct_bitmap_bg_ptr::create();
    bitmap_layer->set_priority(3);
    picross::bitmap::init();
    generator.emplace(common::variable_8x8_sprite_font, text_palette(0x7FFF));
}

void update(void)
{
    picross::audio::tick();
    bn::core::update();
    // Right after VBlank, together with the sprites committed by update().
    picross::bitmap::present();
}

uint16_t keys_held(void)
{
    uint16_t keys = 0;
    if(bn::keypad::a_held()) keys |= KEY_A;
    if(bn::keypad::b_held()) keys |= KEY_B;
    if(bn::keypad::select_held()) keys |= KEY_SELECT;
    if(bn::keypad::start_held()) keys |= KEY_START;
    if(bn::keypad::right_held()) keys |= KEY_RIGHT;
    if(bn::keypad::left_held()) keys |= KEY_LEFT;
    if(bn::keypad::up_held()) keys |= KEY_UP;
    if(bn::keypad::down_held()) keys |= KEY_DOWN;
    if(bn::keypad::r_held()) keys |= KEY_R;
    if(bn::keypad::l_held()) keys |= KEY_L;
    return keys;
}

void sprites_clear(void)
{
    text_sprites.clear();
    banner_sprites.clear();
}

void text(int x, int y, const char* value, uint16_t color)
{
    if(! value || ! *value)
    {
        return;
    }

    // Running out of sprites or tiles drops the text instead of halting the game.
    // The top-left variant takes screen coordinates (it recenters the sprites itself).
    int old_size = text_sprites.size();
    generator->set_palette_item(text_palette(color));
    if(! generator->generate_top_left_optional(x, y, value, text_sprites))
    {
        while(text_sprites.size() > old_size)
        {
            text_sprites.pop_back();
        }
    }
}

int text_width(const char* value)
{
    return value ? generator->width(value) : 0;
}

void banner(int x, int y)
{
    // Each 64x64 frame holds a 48 px wide slice at offset (8, 5).
    banner_sprites.clear();
    for(int index = 0; index < 3; ++index)
    {
        int center_x = x + 24 + index * 48 - SCREEN_WIDTH / 2;
        int center_y = y + 27 - SCREEN_HEIGHT / 2;
        banner_sprites.push_back(bn::sprite_items::picross_banner.create_sprite(center_x, center_y, index));
    }
}

} // namespace picross::butano
