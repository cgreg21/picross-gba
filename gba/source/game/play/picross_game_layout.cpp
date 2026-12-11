#include "picross_game.h"
#include "picross_butano.h"
#include "picross_game_style.h"

namespace bt = picross::butano;
namespace core = picross::core;
namespace ui = picross::ui;
using namespace picross::style;

namespace {

// Largest cell pitch per grid size (5, 10, 15, 20).
constexpr uint8_t CELL_CAPS[4] = {16, 12, 9, 7};
// 5 pixel clue digits need a free line between two rows.
constexpr int MIN_CELL = 6;

int smallest(int a, int b, int c)
{
    int value = a < b ? a : b;
    return value < c ? value : c;
}

uint16_t band_color(int index, int cursor)
{
    if(index == cursor)
    {
        return HILITE;
    }

    return index & 1 ? PARCH_ALT : PARCHMENT;
}

}

void PicrossGame::compute_layout()
{
    Layout& l = layout;
    int n = grid_size;
    if(n <= 5)
    {
        l.font = ui::NUMBER_LARGE;
        l.gap = 4;
        l.step = 16;
        l.margin = 3;
    }
    else if(n <= 10)
    {
        l.font = ui::NUMBER_BIG;
        l.gap = 3;
        l.step = 9;
        l.margin = 3;
    }
    else
    {
        l.font = ui::NUMBER_SMALL;
        l.gap = 2;
        l.step = 6;
        l.margin = 2;
    }

    int clue_w = 0;
    int clue_h = 0;
    for(int index = 0; index < n; ++index)
    {
        int width = row_clue_width(index);
        int height = col_clue_height(index);
        clue_w = width > clue_w ? width : clue_w;
        clue_h = height > clue_h ? height : clue_h;
    }

    l.clue_w = static_cast<int16_t>(clue_w + l.margin + 2);
    l.clue_h = static_cast<int16_t>(clue_h + l.margin + 2);

    int avail_w = BOARD_WIDTH - 4;
    int avail_h = bt::SCREEN_HEIGHT - 2;
    int cell = smallest(CELL_CAPS[n / 5 - 1], (avail_w - l.clue_w - 1) / n, (avail_h - l.clue_h - 1) / n);
    l.cell = static_cast<uint8_t>(cell < MIN_CELL ? MIN_CELL : cell);

    int block_w = l.clue_w + n * l.cell + 1;
    int block_h = l.clue_h + n * l.cell + 1;
    int block_x = BOARD_LEFT + (BOARD_WIDTH - block_w) / 2;
    int block_y = (bt::SCREEN_HEIGHT - block_h) / 2;
    l.overflow = 0;
    l.scrolled = false;
    if(block_y < 0)
    {
        // Too tall: show every clue while the cursor is in the top half,
        // then shift up so the last rows are visible.
        l.overflow = static_cast<int16_t>(block_h - bt::SCREEN_HEIGHT);
        l.scrolled = scroll_wanted();
        block_y = l.scrolled ? -l.overflow : 0;
    }

    l.grid_x = static_cast<int16_t>(block_x + l.clue_w);
    l.grid_y = static_cast<int16_t>(block_y + l.clue_h);

    int frame = smallest(3, block_x - BOARD_LEFT, block_y < bt::SCREEN_HEIGHT - block_y - block_h ?
            block_y : bt::SCREEN_HEIGHT - block_y - block_h);
    l.frame = static_cast<uint8_t>(frame > 0 ? frame : 0);

    int preview = smallest(4, (l.clue_w - 4) / n, (l.clue_h - 4) / n);
    l.preview = static_cast<uint8_t>(preview > 0 ? preview : 0);
}

bool PicrossGame::scroll_wanted() const
{
    return cursor_y >= grid_size / 2;
}

int PicrossGame::row_clue_width(int row) const
{
    int width = 0;
    for(int index = 0; index < row_counts[row]; ++index)
    {
        width += ui::number_width(row_clues[row][index], layout.font) + (index ? layout.gap : 0);
    }

    return width;
}

int PicrossGame::col_clue_height(int col) const
{
    return (col_counts[col] - 1) * layout.step + ui::number_height(layout.font);
}

void PicrossGame::draw_clues()
{
    // Column numbers may overflow into their neighbours on 20x20 grids:
    // paint every column band before any column number.
    const Layout& l = layout;
    for(int col = 0; col < grid_size; ++col)
    {
        bt::rect(l.grid_x + col * l.cell + 1, l.grid_y - l.clue_h, l.cell, l.clue_h, band_color(col, cursor_x));
    }

    for(int col = 0; col < grid_size; ++col)
    {
        draw_col_clues(col);
    }

    for(int row = 0; row < grid_size; ++row)
    {
        draw_row_clues(row);
    }
}

void PicrossGame::draw_row_clues(int row)
{
    const Layout& l = layout;
    int top = l.grid_y + row * l.cell + 1;
    bt::rect(l.grid_x - l.clue_w, top, l.clue_w, l.cell, band_color(row, cursor_y));

    uint8_t completed[MAX];
    bool complete = false;
    core::picross_line_clue_status(board[row], grid_size, row_clues[row], row_counts[row], MARKED, UNKNOWN, EMPTY,
            completed, &complete);

    int height = ui::number_height(l.font);
    int y = top + (l.cell - height) / 2;
    int right = l.grid_x - l.margin;
    for(int index = row_counts[row] - 1; index >= 0; --index)
    {
        uint8_t value = row_clues[row][index];
        right -= ui::number_width(value, l.font);
        ui::number(right, y, value, l.font, completed[index] ? INK_MUTED : INK);
        right -= l.gap;
    }
}

void PicrossGame::draw_col_clues(int col)
{
    const Layout& l = layout;
    uint8_t line[MAX];
    for(int row = 0; row < grid_size; ++row)
    {
        line[row] = board[row][col];
    }

    uint8_t completed[MAX];
    bool complete = false;
    core::picross_line_clue_status(line, grid_size, col_clues[col], col_counts[col], MARKED, UNKNOWN, EMPTY,
            completed, &complete);

    int left = l.grid_x + col * l.cell + 1;
    int y = l.grid_y - l.margin - ui::number_height(l.font);
    for(int index = col_counts[col] - 1; index >= 0; --index)
    {
        uint8_t value = col_clues[col][index];
        int x = left + (l.cell - ui::number_width(value, l.font)) / 2;
        ui::number(x, y, value, l.font, completed[index] ? INK_MUTED : INK);
        y -= l.step;
    }
}
