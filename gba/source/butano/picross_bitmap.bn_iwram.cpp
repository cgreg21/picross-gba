#include "bn_common.h"
#include "bn_memory.h"
#include "bn_sp_direct_bitmap_bg_painter.h"
#include "picross_bitmap.h"
#include "picross_butano.h"
#include "picross_title_background.h"

namespace {

using picross::butano::SCREEN_WIDTH;
using picross::butano::SCREEN_HEIGHT;

// Word alignment matches VRAM rows, so copies take the fast 32-bit path.
alignas(4) BN_DATA_EWRAM_BSS uint16_t back[SCREEN_WIDTH * SCREEN_HEIGHT];

// Changed columns [dirty_left, dirty_right) of every line since the last present().
int16_t dirty_left[SCREEN_HEIGHT];
int16_t dirty_right[SCREEN_HEIGHT];

uint16_t* vram()
{
    // Not the painter's page(): Butano's page() casts the address of its static
    // _page() function instead of calling it, so it points into ROM.
    return reinterpret_cast<uint16_t*>(bn::hw::bitmap_bg::sp_direct_vram());
}

// Clips the area to the screen and marks it dirty; false when nothing is left.
BN_CODE_IWRAM bool touch(int& x, int& y, int& width, int& height)
{
    int left = x < 0 ? 0 : x;
    int top = y < 0 ? 0 : y;
    int right = x + width > SCREEN_WIDTH ? SCREEN_WIDTH : x + width;
    int bottom = y + height > SCREEN_HEIGHT ? SCREEN_HEIGHT : y + height;
    if(left >= right || top >= bottom)
    {
        return false;
    }

    for(int row = top; row < bottom; ++row)
    {
        if(left < dirty_left[row])
        {
            dirty_left[row] = static_cast<int16_t>(left);
        }

        if(right > dirty_right[row])
        {
            dirty_right[row] = static_cast<int16_t>(right);
        }
    }

    x = left;
    y = top;
    width = right - left;
    height = bottom - top;
    return true;
}

void reset_dirty()
{
    for(int row = 0; row < SCREEN_HEIGHT; ++row)
    {
        dirty_left[row] = SCREEN_WIDTH;
        dirty_right[row] = 0;
    }
}

BN_CODE_IWRAM void fill(int x, int y, int width, int height, uint16_t color)
{
    if(width > 0 && height > 0 && touch(x, y, width, height))
    {
        for(int row = y; row < y + height; ++row)
        {
            bn::memory::set_half_words(color, width, back + row * SCREEN_WIDTH + x);
        }
    }
}

void copy_screen(const uint16_t* pixels)
{
    int x = 0;
    int y = 0;
    int width = SCREEN_WIDTH;
    int height = SCREEN_HEIGHT;
    touch(x, y, width, height);
    bn::memory::copy(*pixels, SCREEN_WIDTH * SCREEN_HEIGHT, *back);
}

}

namespace picross::bitmap {

void init(void)
{
    reset_dirty();
    fill(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0);
    present();
}

BN_CODE_IWRAM void present(void)
{
    uint16_t* screen = vram();
    for(int row = 0; row < SCREEN_HEIGHT; ++row)
    {
        int left = dirty_left[row];
        int right = dirty_right[row];
        if(left < right)
        {
            int offset = row * SCREEN_WIDTH + left;
            bn::memory::copy(back[offset], right - left, screen[offset]);
        }
    }

    reset_dirty();
}

} // namespace picross::bitmap

namespace picross::butano {

void clear(uint16_t color)
{
    fill(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, color);
}

void background(void)
{
    copy_screen(picross_title_background);
}

void rect(int x, int y, int width, int height, uint16_t color)
{
    fill(x, y, width, height, color);
}

BN_CODE_IWRAM void checker(int x, int y, int width, int height, uint16_t color)
{
    int left = x;
    int top = y;
    if(width <= 0 || height <= 0 || ! touch(left, top, width, height))
    {
        return;
    }

    for(int row = top; row < top + height; ++row)
    {
        uint16_t* target = back + row * SCREEN_WIDTH;
        for(int col = left + ((left - x + row - y) & 1); col < left + width; col += 2)
        {
            target[col] = color;
        }
    }
}

BN_CODE_IWRAM void glyph(int x, int y, const uint8_t* rows, int width, int height, uint16_t color, int scale)
{
    if(! rows || width <= 0 || width > 8 || height <= 0 || scale <= 0)
    {
        return;
    }

    int left = x;
    int top = y;
    int box_width = width * scale;
    int box_height = height * scale;
    if(! touch(left, top, box_width, box_height))
    {
        return;
    }

    int right = left + box_width;
    int bottom = top + box_height;
    for(int row = 0; row < height; ++row)
    {
        unsigned bits = rows[row];
        int row_top = y + row * scale;
        for(int col = 0; bits && col < width; ++col)
        {
            if(! (bits & (1u << (width - 1 - col))))
            {
                continue;
            }

            int cell_left = x + col * scale;
            int from_x = cell_left < left ? left : cell_left;
            int to_x = cell_left + scale > right ? right : cell_left + scale;
            for(int py = row_top < top ? top : row_top; py < row_top + scale && py < bottom; ++py)
            {
                uint16_t* target = back + py * SCREEN_WIDTH;
                for(int px = from_x; px < to_x; ++px)
                {
                    target[px] = color;
                }
            }
        }
    }
}

BN_CODE_IWRAM void image(int x, int y, const uint16_t* pixels, int stride, int width, int height)
{
    if(! pixels || width <= 0 || height <= 0 || stride < width)
    {
        return;
    }

    int left = x;
    int top = y;
    int clipped_width = width;
    int clipped_height = height;
    if(! touch(left, top, clipped_width, clipped_height))
    {
        return;
    }

    // Bit 15 marks opaque pixels; mode 3 ignores it, so values are written as is.
    for(int row = top; row < top + clipped_height; ++row)
    {
        const uint16_t* source = pixels + (row - y) * stride + (left - x);
        uint16_t* target = back + row * SCREEN_WIDTH + left;
        for(int col = 0; col < clipped_width; ++col)
        {
            uint16_t value = source[col];
            if(value & 0x8000)
            {
                target[col] = value;
            }
        }
    }
}

void screen_image(const uint16_t* pixels)
{
    if(pixels)
    {
        copy_screen(pixels);
    }
}

} // namespace picross::butano
