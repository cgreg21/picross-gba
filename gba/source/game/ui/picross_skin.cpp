#include "picross_skin.h"
#include "picross_butano.h"
#include "picross_skin_data.h"

namespace picross::skin {

namespace bt = picross::butano;

int width(Image value)
{
    return SKIN_IMAGES[value].width;
}

int height(Image value)
{
    return SKIN_IMAGES[value].height;
}

void draw(int x, int y, Image value)
{
    const Picture& picture = SKIN_IMAGES[value];
    bt::image(x, y, picture.pixels, picture.width, picture.width, picture.height);
}

void draw_center(int center_x, int y, Image value)
{
    draw(center_x - width(value) / 2, y, value);
}

void frame(int x, int y, int width, int height, FrameKind kind)
{
    const Frame& kit = SKIN_KITS[kind];
    const int stride = kit.picture.width;
    const int left = kit.left;
    const int top = kit.top;
    const int right = kit.right;
    const int bottom = kit.bottom;
    if(width < left + right || height < top + bottom)
    {
        return;
    }

    // Pointers to the four blocks of the picture: borders and repeated line.
    const uint16_t* top_row = kit.picture.pixels;
    const uint16_t* middle_row = top_row + top * stride;
    const uint16_t* bottom_row = middle_row + stride;
    const int right_x = x + width - right;
    const int bottom_y = y + height - bottom;

    bt::image(x, y, top_row, stride, left, top);
    bt::image(right_x, y, top_row + left + 1, stride, right, top);
    bt::image(x, bottom_y, bottom_row, stride, left, bottom);
    bt::image(right_x, bottom_y, bottom_row + left + 1, stride, right, bottom);
    for(int column = x + left; column < right_x; ++column)
    {
        bt::image(column, y, top_row + left, stride, 1, top);
        bt::image(column, bottom_y, bottom_row + left, stride, 1, bottom);
    }

    for(int row = y + top; row < bottom_y; ++row)
    {
        bt::image(x, row, middle_row, stride, left, 1);
        bt::image(right_x, row, middle_row + left + 1, stride, right, 1);
    }

    uint16_t center = middle_row[left];
    if(center & 0x8000)
    {
        bt::rect(x + left, y + top, width - left - right, height - top - bottom,
                 static_cast<uint16_t>(center & 0x7FFF));
    }
}

void backdrop()
{
    bt::image(0, 0, skin_backdrop, bt::SCREEN_WIDTH, bt::SCREEN_WIDTH, bt::SCREEN_HEIGHT);
}

} // namespace picross::skin
