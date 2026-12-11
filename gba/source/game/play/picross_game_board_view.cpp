#include <string.h>
#include "picross_game.h"
#include "picross_butano.h"
#include "picross_game_style.h"

namespace bt = picross::butano;
using namespace picross::style;

namespace {

constexpr uint8_t KEY_ERROR = 4;
constexpr uint8_t KEY_HIGHLIGHT = 8;
constexpr uint8_t KEY_CURSOR = 16;

void draw_cross(int x, int y, int size, uint16_t color)
{
    if(size < 6)
    {
        int dot = size >= 4 ? 2 : 1;
        bt::rect(x + (size - dot) / 2, y + (size - dot) / 2, dot, dot, color);
        return;
    }

    int margin = size / 5;
    int thick = size >= 11 ? 2 : 1;
    int length = size - margin * 2 - thick + 1;
    for(int index = 0; index < length; ++index)
    {
        bt::rect(x + margin + index, y + margin + index, thick, thick, color);
        bt::rect(x + size - margin - thick - index, y + margin + index, thick, thick, color);
    }
}

void outline(int x, int y, int width, int height, uint16_t color)
{
    bt::rect(x, y, width, 1, color);
    bt::rect(x, y + height - 1, width, 1, color);
    bt::rect(x, y, 1, height, color);
    bt::rect(x + width - 1, y, 1, height, color);
}

}

uint8_t PicrossGame::cell_key(int row, int col) const
{
    uint8_t key = board[row][col];
    if(errors[row] & (1u << col))
    {
        key |= KEY_ERROR;
    }

    if(row == cursor_y || col == cursor_x)
    {
        key |= KEY_HIGHLIGHT;
    }

    if(row == cursor_y && col == cursor_x)
    {
        key |= KEY_CURSOR;
    }

    return key;
}

void PicrossGame::draw_board()
{
    const Layout& l = layout;
    int n = grid_size;
    int grid_px = n * l.cell + 1;
    int block_x = l.grid_x - l.clue_w;
    int block_y = l.grid_y - l.clue_h;
    int block_w = l.clue_w + grid_px;
    int block_h = l.clue_h + grid_px;

    if(int f = l.frame)
    {
        bt::rect(block_x - f, block_y - f, block_w + f * 2, block_h + f * 2, PANEL_DARK);
        if(f >= 3)
        {
            bt::rect(block_x - 2, block_y - 2, block_w + 4, block_h + 4, PANEL_LIGHT);
        }

        if(f >= 2)
        {
            bt::rect(block_x - 1, block_y - 1, block_w + 2, block_h + 2, PANEL_DARK);
        }
    }

    // Thin lines everywhere, then a darker guide every five cells.
    bt::rect(l.grid_x, l.grid_y, grid_px, grid_px, LINE);
    for(int index = 0; index <= n; index += 5)
    {
        bt::rect(l.grid_x + index * l.cell, l.grid_y, 1, grid_px, GUIDE);
        bt::rect(l.grid_x, l.grid_y + index * l.cell, grid_px, 1, GUIDE);
    }

    // The outer grid lines continue between the clue areas and the corner.
    bt::rect(block_x, l.grid_y, l.clue_w, 1, GUIDE);
    bt::rect(l.grid_x, block_y, 1, l.clue_h, GUIDE);

    memset(drawn, 0xFF, sizeof(drawn));
    drawn_x = cursor_x;
    drawn_y = cursor_y;
    refresh_board(true);
}

void PicrossGame::refresh_board(bool changed)
{
    if(layout.overflow && layout.scrolled != scroll_wanted())
    {
        // The cursor crossed the middle of a grid taller than the screen.
        compute_layout();
        draw_board();
        return;
    }

    bool moved = drawn_x != cursor_x || drawn_y != cursor_y;
    for(int row = 0; row < grid_size; ++row)
    {
        for(int col = 0; col < grid_size; ++col)
        {
            uint8_t key = cell_key(row, col);
            if(drawn[row][col] != key)
            {
                draw_cell(row, col, key);
                drawn[row][col] = key;
            }
        }
    }

    draw_cursor(drawn_y, drawn_x, false);
    draw_cursor(cursor_y, cursor_x, true);
    drawn_x = cursor_x;
    drawn_y = cursor_y;

    if(changed || moved)
    {
        draw_clues();
    }

    if(changed)
    {
        draw_preview();
    }
}

void PicrossGame::draw_cell(int row, int col, uint8_t key)
{
    const Layout& l = layout;
    int x = l.grid_x + col * l.cell + 1;
    int y = l.grid_y + row * l.cell + 1;
    int size = l.cell - 1;
    uint8_t value = key & 3;
    bool error = key & KEY_ERROR;

    uint16_t background = PARCHMENT;
    if(error)
    {
        background = ERROR_BG;
    }
    else if(value == MARKED)
    {
        background = INK;
    }
    else if(key & KEY_HIGHLIGHT)
    {
        background = HILITE;
    }

    bt::rect(x, y, size, size, background);
    if(value == EMPTY)
    {
        draw_cross(x, y, size, error ? RED : INK_MUTED);
    }

    if((key & KEY_CURSOR) && size >= 9)
    {
        outline(x, y, size, size, ORANGE);
    }
}

void PicrossGame::draw_cursor(int row, int col, bool visible)
{
    const Layout& l = layout;
    int x = l.grid_x + col * l.cell;
    int y = l.grid_y + row * l.cell;
    int span = l.cell + 1;
    if(visible)
    {
        outline(x, y, span, span, ORANGE);
        return;
    }

    // Restore the four lines; guides go last so their crossings stay dark.
    for(int pass = 0; pass < 2; ++pass)
    {
        bool guide = pass == 1;
        uint16_t color = guide ? GUIDE : LINE;
        if((row % 5 == 0) == guide)
        {
            bt::rect(x, y, span, 1, color);
        }

        if(((row + 1) % 5 == 0) == guide)
        {
            bt::rect(x, y + l.cell, span, 1, color);
        }

        if((col % 5 == 0) == guide)
        {
            bt::rect(x, y, 1, span, color);
        }

        if(((col + 1) % 5 == 0) == guide)
        {
            bt::rect(x + l.cell, y, 1, span, color);
        }
    }
}

void PicrossGame::draw_preview()
{
    const Layout& l = layout;
    int x = l.grid_x - l.clue_w;
    int y = l.grid_y - l.clue_h;
    bt::rect(x, y, l.clue_w, l.clue_h, PARCH_DARK);
    if(! l.preview)
    {
        return;
    }

    int pixel = l.preview;
    int side = grid_size * pixel;
    int left = x + (l.clue_w - side) / 2;
    int top = y + (l.clue_h - side) / 2;
    bt::rect(left - 1, top - 1, side + 2, side + 2, PARCH_EDGE);
    bt::rect(left, top, side, side, PARCHMENT);
    for(int row = 0; row < grid_size; ++row)
    {
        for(int col = 0; col < grid_size; ++col)
        {
            if(board[row][col] == MARKED)
            {
                bt::rect(left + col * pixel, top + row * pixel, pixel, pixel, INK);
            }
        }
    }
}
