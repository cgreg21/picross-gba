#include "picross_ui.h"
#include "picross_ui_font.h"
#include "picross_butano.h"
#include "picross_game_style.h"

namespace picross::ui {

namespace bt = picross::butano;
using namespace picross::style;

int big_width(const char* text, int scale)
{
    int count = 0;
    while(text[count])
    {
        ++count;
    }

    return count ? count * 6 * scale - scale : 0;
}

void big_text(int x, int y, const char* text, uint16_t color, uint16_t shadow, int scale)
{
    // Passing the same color twice draws the text without a drop shadow.
    int offset = scale > 2 ? scale - 1 : 1;
    for(int pass = shadow == color ? 1 : 0; pass < 2; ++pass)
    {
        int shift = pass == 0 ? offset : 0;
        uint16_t pass_color = pass == 0 ? shadow : color;
        int left = x + shift;
        for(const char* character = text; *character; ++character)
        {
            if(const uint8_t* rows = big_glyph(*character))
            {
                bt::glyph(left, y + shift, rows, 5, 7, pass_color, scale);
            }

            left += 6 * scale;
        }
    }
}

void big_center(int center_x, int y, const char* text, uint16_t color, uint16_t shadow, int scale)
{
    big_text(center_x - big_width(text, scale) / 2, y, text, color, shadow, scale);
}

int small_width(const char* text, int scale)
{
    int width = 0;
    for(const char* character = text; *character; ++character)
    {
        int glyph_width;
        small_glyph(*character, &glyph_width);
        width += (glyph_width + 1) * scale;
    }

    return width ? width - scale : 0;
}

void small_text(int x, int y, const char* text, uint16_t color, int scale)
{
    for(const char* character = text; *character; ++character)
    {
        int glyph_width;
        if(const uint8_t* rows = small_glyph(*character, &glyph_width))
        {
            bt::glyph(x, y, rows, glyph_width, 5, color, scale);
        }

        x += (glyph_width + 1) * scale;
    }
}

int number_width(uint8_t value, NumberFont font)
{
    int digit_width = font == NUMBER_SMALL ? 3 : font == NUMBER_BIG ? 5 : 10;
    if(value < 10)
    {
        return digit_width;
    }

    int spacing = font == NUMBER_LARGE ? 2 : 1;
    int tens_width = font == NUMBER_SMALL && value / 10 == 1 ? 1 : digit_width;
    return tens_width + spacing + digit_width;
}

int number_height(NumberFont font)
{
    return font == NUMBER_SMALL ? 5 : font == NUMBER_BIG ? 7 : 14;
}

void number(int x, int y, uint8_t value, NumberFont font, uint16_t color)
{
    char digits[4];
    format_uint(digits, value);
    int scale = font == NUMBER_LARGE ? 2 : 1;
    int spacing = font == NUMBER_LARGE ? 2 : 1;
    for(int index = 0; digits[index]; ++index)
    {
        if(font == NUMBER_SMALL)
        {
            int width = 1;
            const uint8_t* rows;
            if(index == 0 && digits[1] && digits[0] == '1')
            {
                rows = small_narrow_one();
            }
            else
            {
                rows = small_glyph(digits[index], &width);
            }

            bt::glyph(x, y, rows, width, 5, color, 1);
            x += width + spacing;
        }
        else
        {
            bt::glyph(x, y, big_glyph(digits[index]), 5, 7, color, scale);
            x += 5 * scale + spacing;
        }
    }
}

void icon(int x, int y, Icon value, uint16_t color)
{
    int width;
    int height;
    if(const uint8_t* rows = icon_glyph(value, &width, &height))
    {
        bt::glyph(x, y, rows, width, height, color, 1);
    }
}

void wood_panel(int x, int y, int width, int height)
{
    bt::rect(x, y, width, height, WOOD_DARK);
    bt::rect(x + 1, y + 1, width - 2, height - 2, WOOD);
    bt::rect(x + 2, y + 1, width - 4, 1, WOOD_LIGHT);
}

void parchment_panel(int x, int y, int width, int height)
{
    bt::rect(x, y, width, height, WOOD_DARK);
    bt::rect(x + 1, y + 1, width - 2, height - 2, WOOD);
    bt::rect(x + 3, y + 3, width - 6, height - 6, PARCH_EDGE);
    bt::rect(x + 4, y + 4, width - 8, height - 8, PARCHMENT);
}

void button(int x, int y, int width, int height, bool selected)
{
    if(selected)
    {
        bt::rect(x, y, width, height, GOLD);
        bt::rect(x + 1, y + 1, width - 2, height - 2, GOLD_DARK);
        bt::rect(x + 2, y + 2, width - 4, height - 4, WOOD_LIGHT);
        icon(x + 3, y + (height - 7) / 2, ICON_ARROW, GOLD);
    }
    else
    {
        bt::rect(x, y, width, height, WOOD_DARK);
        bt::rect(x + 1, y + 1, width - 2, height - 2, WOOD_MID);
        bt::rect(x + 1, y + 1, width - 2, 1, WOOD_LIGHT);
    }
}

void row(int x, int y, int width, int height, bool selected)
{
    if(selected)
    {
        bt::rect(x, y, width, height, GOLD_DARK);
        bt::rect(x + 1, y + 1, width - 2, height - 2, HILITE);
        icon(x + 3, y + (height - 7) / 2, ICON_ARROW, GOLD_DARK);
    }
    else
    {
        bt::rect(x, y, width, height, PARCHMENT);
    }
}

void separator(int x, int y, int width, uint16_t color)
{
    bt::rect(x, y, width, 1, color);
}

void label(int x, int y, const char* text, uint16_t color)
{
    bt::text(x, y, text, color);
}

void label_center(int center_x, int y, const char* text, uint16_t color)
{
    bt::text(center_x - bt::text_width(text) / 2, y, text, color);
}

void label_right(int right_x, int y, const char* text, uint16_t color)
{
    bt::text(right_x - bt::text_width(text), y, text, color);
}

char* format_uint(char* out, uint32_t value)
{
    char digits[10];
    int count = 0;
    do
    {
        digits[count++] = static_cast<char>('0' + value % 10);
        value /= 10;
    }
    while(value);

    while(count)
    {
        *out++ = digits[--count];
    }

    *out = 0;
    return out;
}

void format_time(char* out, uint32_t seconds)
{
    if(seconds > 99 * 60 + 59)
    {
        seconds = 99 * 60 + 59;
    }

    uint32_t minutes = seconds / 60;
    seconds %= 60;
    out[0] = static_cast<char>('0' + minutes / 10);
    out[1] = static_cast<char>('0' + minutes % 10);
    out[2] = ':';
    out[3] = static_cast<char>('0' + seconds / 10);
    out[4] = static_cast<char>('0' + seconds % 10);
    out[5] = 0;
}

char* join(char* out, int size, const char* first, const char* second)
{
    int length = 0;
    const char* parts[2] = {first, second};
    for(const char* part : parts)
    {
        while(part && *part && length < size - 1)
        {
            out[length++] = *part++;
        }
    }

    out[length] = 0;
    return out;
}

} // namespace picross::ui
