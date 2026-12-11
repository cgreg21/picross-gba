#include "bn_core.h"
#include "bn_keypad.h"
#include "bn_color.h"
#include "bn_sp_direct_bitmap_bg_ptr.h"
#include "bn_sp_direct_bitmap_bg_painter.h"
#include "bn_sprite_items_picross_banner.h"
#include "bn_sprite_items_picross_cursor.h"
#include "bn_sprite_item.h"
#include "bn_fixed.h"
#include "bn_sprite_ptr.h"
#include "bn_sprite_text_generator.h"
#include "bn_sprite_palette_item.h"
#include "bn_bpp_mode.h"
#include "bn_vector.h"
#include "common_variable_8x8_sprite_font.h"
#include "picross_butano.h"

namespace {
bn::optional<bn::sp_direct_bitmap_bg_ptr> background;
bn::optional<bn::sprite_ptr> banner_left;
bn::optional<bn::sprite_ptr> banner_middle;
bn::optional<bn::sprite_ptr> banner_right;
bn::optional<bn::sprite_ptr> cursor_sprite;
bn::vector<bn::sprite_ptr, 128> text_sprites;

void hide_banner()
{
    if(cursor_sprite) cursor_sprite->set_visible(false);
    if(banner_left) banner_left->set_visible(false);
    if(banner_middle) banner_middle->set_visible(false);
    if(banner_right) banner_right->set_visible(false);
}

void draw_text(int x, int y, const char* value, uint16_t color)
{
    bn::color colors[16];
    colors[0] = bn::color(0);
    for(int index = 1; index < 16; ++index)
    {
        colors[index] = bn::color(color);
    }

    bn::sprite_palette_item palette(bn::span<const bn::color>(colors), bn::bpp_mode::BPP_4);
    bn::sprite_text_generator generator(common::variable_8x8_sprite_font, palette);
    generator.generate_top_left(x - 120, y - 80, value, text_sprites);
}
}

namespace picross::butano {

void init(void)
{
    bn::core::init();
    background = bn::sp_direct_bitmap_bg_ptr::create();
    background->set_priority(0);
    background->set_visible(true);
    bn::sp_direct_bitmap_bg_painter painter(*background);
    painter.fill(bn::color(0));
}

void text_begin(void)
{
    text_sprites.clear();
}

void text(int x, int y, const char* value, uint16_t color)
{
    if(!value) return;
    draw_text(x, y, value, color);
}

void number(int x, int y, int value, uint16_t color)
{
    static constexpr uint8_t digits[10][5] = {
        {7, 5, 5, 5, 7}, {2, 6, 2, 2, 7}, {7, 1, 7, 4, 7},
        {7, 1, 7, 1, 7}, {5, 5, 7, 1, 1}, {7, 4, 7, 1, 7},
        {7, 4, 7, 5, 7}, {7, 1, 1, 1, 1}, {7, 5, 7, 5, 7},
        {7, 5, 7, 1, 7}
    };
    if(value < 0) return;

    int reversed[8];
    int count = 0;
    do
    {
        reversed[count++] = value % 10;
        value /= 10;
    } while(value > 0 && count < 8);

    bn::sp_direct_bitmap_bg_painter painter(*background);
    bn::span<bn::color> page = painter.page();
    for(int index = count - 1; index >= 0; --index)
    {
        const uint8_t* glyph = digits[reversed[index]];
        for(int row = 0; row < 5; ++row)
        {
            int py = y + row;
            if(py < 0 || py >= 160) continue;
            for(int col = 0; col < 3; ++col)
            {
                int px = x + col;
                if(px >= 0 && px < 240 && (glyph[row] & (1u << (2 - col))))
                {
                    page[py * 240 + px] = bn::color(color);
                }
            }
        }
        x += 4;
    }
}

void update(void)
{
    bn::core::update();
}

uint16_t keys_down(void)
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

void banner(int x, int y)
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


void hide_panels(void)
{
    if(cursor_sprite) cursor_sprite->set_visible(false);
}

void panel(int x, int y, int width, int height, PanelStyle style, int border)
{
    if(width <= 0 || height <= 0) return;

    uint16_t edge = 0x294A;
    uint16_t fill = 0x4A52;
    uint16_t highlight = 0x6318;
    uint16_t shadow = 0x2108;

    switch(style)
    {
    case PanelStyle::bronze:
        edge = 0x18C5; fill = 0x2D2A; highlight = 0x45B0; shadow = 0x1083;
        break;
    case PanelStyle::iron:
        edge = 0x318C; fill = 0x4A52; highlight = 0x6739; shadow = 0x2108;
        break;
    case PanelStyle::gold:
        edge = 0x10A3; fill = 0x2D08; highlight = 0x4E10; shadow = 0x0842;
        break;
    case PanelStyle::stone:
    default:
        break;
    }

    picross::butano::rect(x, y, width, height, edge);
    if(width > 2 && height > 2)
        picross::butano::rect(x + 1, y + 1, width - 2, height - 2, fill);
    if(width > 4 && height > 4)
    {
        picross::butano::rect(x + 2, y + 2, width - 4, 1, highlight);
        picross::butano::rect(x + 2, y + height - 3, width - 4, 1, shadow);
        picross::butano::rect(x + 2, y + 3, 1, height - 6, highlight);
        picross::butano::rect(x + width - 3, y + 3, 1, height - 6, shadow);
    }
    (void) border;
}

void move_cursor(int x, int y, int pixels, int grid_size, int cursor_x, int cursor_y)
{
    if(grid_size <= 0 || pixels <= 0) return;
    int cell = pixels / grid_size;
    if(! cursor_sprite) cursor_sprite = bn::sprite_items::picross_cursor.create_sprite(0, 0);
    cursor_sprite->set_position(bn::fixed(x + cursor_x * cell + cell / 2 - 120),
                                bn::fixed(y + cursor_y * cell + cell / 2 - 80));
    cursor_sprite->set_scale(bn::fixed(cell) / 8);
    cursor_sprite->set_visible(true);
}

void draw_board(int x, int y, int pixels, int grid_size,
                                           int cells_stride, int cursor_x, int cursor_y,
                                           const uint8_t *cells, const bool *row_solved,
                                           const bool *col_solved, int error_x, int error_y,
                                           const uint16_t *filled, const uint16_t *filled_solved,
                                           const uint16_t *cross, const uint16_t *cross_error,
                                           uint16_t line_color, uint16_t stone_color,
                                           uint16_t cell_color, uint16_t transparent)
{
    if(! cells || ! row_solved || ! col_solved || grid_size <= 0 ||
       grid_size > cells_stride || grid_size > 20 || pixels <= 0) return;

    int cell = pixels / grid_size;
    rect(x - 1, y - 1, pixels + 2, pixels + 2, line_color);
    rect(x, y, pixels, pixels, stone_color);

    for(int row = 0; row < grid_size; ++row)
    {
        for(int col = 0; col < grid_size; ++col)
        {
            int draw_x = x + col * cell + 1;
            int draw_y = y + row * cell + 1;
            int width = cell - 1;
            int height = cell - 1;
            int value = cells[row * cells_stride + col];

            rect(draw_x, draw_y, width, height, cell_color);

            const uint16_t *asset = nullptr;
            if(value == 1)
            {
                asset = row_solved[row] && col_solved[col] ? filled_solved : filled;
            }
            else if(value == 2)
            {
                asset = error_x == col && error_y == row ? cross_error : cross;
            }

            if(asset)
            {
                blit_scaled(draw_x, draw_y, width, height, asset,
                                            96, 96, transparent);
            }
        }
    }

    move_cursor(x, y, pixels, grid_size, cursor_x, cursor_y);
}

void clear(uint16_t color)
{
    hide_banner();
    bn::sp_direct_bitmap_bg_painter painter(*background);
    painter.fill(bn::color(color));
}

void rect(int x, int y, int width, int height, uint16_t color)
{
    if(width <= 0 || height <= 0) return;
    bn::sp_direct_bitmap_bg_painter painter(*background);
    painter.rectangle(x, y, x + width - 1, y + height - 1, bn::color(color));
}

void plot(int x, int y, uint16_t color)
{
    if(x < 0 || x >= 240 || y < 0 || y >= 160) return;
    bn::sp_direct_bitmap_bg_painter painter(*background);
    painter.plot(x, y, bn::color(color));
}

void blit_scaled(int x, int y, int width, int height,
                                            const uint16_t *pixels, int source_width,
                                            int source_height, uint16_t transparent)
{
    if(!pixels || width <= 0 || height <= 0 || source_width <= 0 || source_height <= 0) return;
    bn::sp_direct_bitmap_bg_painter painter(*background);
    bn::span<bn::color> page = painter.page();
    for(int dy = 0; dy < height; ++dy) {
        int py = y + dy;
        if(py < 0 || py >= 160) continue;
        int sy = dy * source_height / height;
        for(int dx = 0; dx < width; ++dx) {
            int px = x + dx;
            if(px < 0 || px >= 240) continue;
            uint16_t pixel = pixels[sy * source_width + dx * source_width / width] & 0x7FFF;
            if(pixel != transparent) page[py * 240 + px] = bn::color(pixel);
        }
    }
}

} // namespace picross::butano
