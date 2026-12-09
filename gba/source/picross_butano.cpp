#include "bn_core.h"
#include "bn_keypad.h"
#include "bn_color.h"
#include "bn_sp_direct_bitmap_bg_ptr.h"
#include "bn_sp_direct_bitmap_bg_painter.h"
#include "bn_sprite_items_picross_banner.h"
#include "bn_sprite_items_picross_panel_stone.h"
#include "bn_sprite_items_picross_panel_bronze.h"
#include "bn_sprite_items_picross_panel_iron.h"
#include "bn_sprite_items_picross_panel_gold.h"
#include "bn_sprite_item.h"
#include "bn_fixed.h"
#include "bn_sprite_ptr.h"
#include "picross_butano.h"

namespace {
bn::optional<bn::sp_direct_bitmap_bg_ptr> background;
bn::optional<bn::sprite_ptr> banner_left;
bn::optional<bn::sprite_ptr> banner_middle;
bn::optional<bn::sprite_ptr> banner_right;
bn::optional<bn::sprite_ptr> stone_panel[9];
bn::optional<bn::sprite_ptr> bronze_panel[9];
bn::optional<bn::sprite_ptr> iron_panel[9];
bn::optional<bn::sprite_ptr> gold_panel[9];

void hide_panel(bn::optional<bn::sprite_ptr>* sprites)
{
    for(int index = 0; index < 9; ++index)
    {
        if(sprites[index]) sprites[index]->set_visible(false);
    }
}

void show_panel(bn::optional<bn::sprite_ptr>* sprites, const bn::sprite_item& item,
                int x, int y, int width, int height, int border)
{
    int middle_width = width - border * 2;
    int middle_height = height - border * 2;
    int sizes_x[3] = { border, middle_width, border };
    int sizes_y[3] = { border, middle_height, border };
    int positions_x[3] = { x + border / 2, x + border + middle_width / 2, x + width - border / 2 };
    int positions_y[3] = { y + border / 2, y + border + middle_height / 2, y + height - border / 2 };

    for(int row = 0; row < 3; ++row)
    {
        for(int col = 0; col < 3; ++col)
        {
            int index = row * 3 + col;
            if(! sprites[index]) sprites[index] = item.create_sprite(0, 0, index);
            sprites[index]->set_position(bn::fixed(positions_x[col] - 120),
                                         bn::fixed(positions_y[row] - 80));
            sprites[index]->set_scale(bn::fixed(sizes_x[col]) / 32,
                                      bn::fixed(sizes_y[row]) / 32);
            sprites[index]->set_visible(true);
        }
    }
}

void hide_banner()
{
    if(banner_left) banner_left->set_visible(false);
    if(banner_middle) banner_middle->set_visible(false);
    if(banner_right) banner_right->set_visible(false);
    hide_panel(stone_panel);
    hide_panel(bronze_panel);
    hide_panel(iron_panel);
    hide_panel(gold_panel);
}
}

extern "C" void picross_butano_init(void)
{
    bn::core::init();
    background = bn::sp_direct_bitmap_bg_ptr::create();
    bn::sp_direct_bitmap_bg_painter painter(*background);
    painter.fill(bn::color(0));
}

extern "C" void picross_butano_update(void)
{
    bn::core::update();
}

extern "C" uint16_t picross_butano_keys_down(void)
{
    uint16_t keys = 0;
    if(bn::keypad::a_pressed()) keys |= KEY_A;
    if(bn::keypad::b_pressed()) keys |= KEY_B;
    if(bn::keypad::select_pressed()) keys |= KEY_SELECT;
    if(bn::keypad::start_pressed()) keys |= KEY_START;
    if(bn::keypad::right_pressed()) keys |= KEY_RIGHT;
    if(bn::keypad::left_pressed()) keys |= KEY_LEFT;
    if(bn::keypad::up_pressed()) keys |= KEY_UP;
    if(bn::keypad::down_pressed()) keys |= KEY_DOWN;
    if(bn::keypad::r_pressed()) keys |= KEY_R;
    if(bn::keypad::l_pressed()) keys |= KEY_L;
    return keys;
}

extern "C" void picross_butano_banner(int x, int y)
{
    if(! banner_left)
    {
        banner_left = bn::sprite_items::picross_banner.create_sprite(0, 0, 0);
        banner_middle = bn::sprite_items::picross_banner.create_sprite(0, 0, 1);
        banner_right = bn::sprite_items::picross_banner.create_sprite(0, 0, 2);
    }

    banner_left->set_position(x - 120 + 24, y - 80 + 27);
    banner_middle->set_position(x - 120 + 72, y - 80 + 27);
    banner_right->set_position(x - 120 + 120, y - 80 + 27);
    banner_left->set_visible(true);
    banner_middle->set_visible(true);
    banner_right->set_visible(true);
}


extern "C" void picross_butano_hide_panels(void)
{
    hide_panel(stone_panel);
    hide_panel(bronze_panel);
    hide_panel(iron_panel);
    hide_panel(gold_panel);
}

extern "C" void picross_butano_panel(int x, int y, int width, int height, int type, int border)
{
    if(border <= 0 || width <= border * 2 || height <= border * 2) return;

    switch(type)
    {
    case PANEL_STONE:
        show_panel(stone_panel, bn::sprite_items::picross_panel_stone, x, y, width, height, border);
        break;
    case PANEL_BRONZE:
        show_panel(bronze_panel, bn::sprite_items::picross_panel_bronze, x, y, width, height, border);
        break;
    case PANEL_IRON:
        show_panel(iron_panel, bn::sprite_items::picross_panel_iron, x, y, width, height, border);
        break;
    case PANEL_GOLD:
        show_panel(gold_panel, bn::sprite_items::picross_panel_gold, x, y, width, height, border);
        break;
    }
}

extern "C" void picross_butano_clear(uint16_t color)
{
    hide_banner();
    bn::sp_direct_bitmap_bg_painter painter(*background);
    painter.fill(bn::color(color));
}

extern "C" void picross_butano_rect(int x, int y, int width, int height, uint16_t color)
{
    if(width <= 0 || height <= 0) return;
    bn::sp_direct_bitmap_bg_painter painter(*background);
    painter.rectangle(x, y, x + width - 1, y + height - 1, bn::color(color));
}

extern "C" void picross_butano_plot(int x, int y, uint16_t color)
{
    if(x < 0 || x >= 240 || y < 0 || y >= 160) return;
    bn::sp_direct_bitmap_bg_painter painter(*background);
    painter.plot(x, y, bn::color(color));
}

extern "C" void picross_butano_blit_scaled(int x, int y, int width, int height,
                                            const uint16_t *pixels, int source_width,
                                            int source_height, uint16_t transparent)
{
    if(!pixels || width <= 0 || height <= 0 || source_width <= 0 || source_height <= 0) return;
    bn::sp_direct_bitmap_bg_painter painter(*background);
    for(int dy = 0; dy < height; ++dy) {
        int py = y + dy;
        if(py < 0 || py >= 160) continue;
        int sy = dy * source_height / height;
        for(int dx = 0; dx < width; ++dx) {
            int px = x + dx;
            if(px < 0 || px >= 240) continue;
            uint16_t pixel = pixels[sy * source_width + dx * source_width / width];
            if(pixel != transparent) painter.plot(px, py, bn::color(pixel));
        }
    }
}
