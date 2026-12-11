#include "picross_game.h"
#include "picross_butano.h"
#include "picross_game_style.h"

namespace bt = picross::butano;
namespace core = picross::core;
namespace ui = picross::ui;
using namespace picross::style;

namespace {

constexpr int CENTER = BOARD_LEFT + BOARD_WIDTH / 2;
constexpr int BUTTON_X = 98;
constexpr int BUTTON_W = 100;
constexpr int BUTTON_H = 16;
// One revealed cell every 5 frames (about 85 ms, like the web version).
constexpr uint16_t REVEAL_RATE = 5;

int button_y(int index)
{
    return 86 + index * 20;
}

}

void PicrossGame::draw_prestart()
{
    bt::checker(BOARD_LEFT, 0, BOARD_WIDTH, bt::SCREEN_HEIGHT, SHADOW);
    ui::wood_panel(78, 30, 140, 100);
    ui::big_center(CENTER, 36, "YOUR START", GOLD, SHADOW, 2);
    ui::label_center(CENTER, 58, "Help reveals one row", MUTED);
    ui::label_center(CENTER, 68, "and one column.", MUTED);
    const char* names[2] = {"WITH HELP", "NO HELP"};
    for(int index = 0; index < 2; ++index)
    {
        draw_prestart_button(index);
        ui::label(BUTTON_X + 11, button_y(index) + 4, names[index], TEXT);
    }
}

void PicrossGame::draw_prestart_button(int index)
{
    ui::button(BUTTON_X, button_y(index), BUTTON_W, BUTTON_H, index == selection);
}

void PicrossGame::input_prestart()
{
    if(prestart == PRESTART_REVEAL)
    {
        if(screen_ticks % REVEAL_RATE == 0)
        {
            reveal_next();
        }

        return;
    }

    int previous = navigate(2);
    if(previous >= 0)
    {
        draw_prestart_button(previous);
        draw_prestart_button(selection);
        return;
    }

    if((pressed & KEY_B) || ((pressed & KEY_A) && selection == 1))
    {
        sfx(picross::audio::SOUND_SELECT);
        prestart = PRESTART_NONE;
        redraw();
    }
    else if(pressed & KEY_A)
    {
        start_reveal();
    }
}

void PicrossGame::start_reveal()
{
    sfx(picross::audio::SOUND_HINT);
    uint32_t seed = (ticks + 1) * 2654435761u;
    reveal_row = static_cast<uint8_t>((seed >> 8) % grid_size);
    reveal_col = static_cast<uint8_t>(((seed >> 20) ^ (seed * 40503u >> 12)) % grid_size);
    reveal_index = 0;
    if(hints < 255)
    {
        ++hints;
    }

    prestart = PRESTART_REVEAL;
    screen_ticks = 0;
    redraw();
}

void PicrossGame::reveal_next()
{
    // The column top to bottom, then the rest of the row left to right.
    int count = grid_size * 2 - 1;
    if(reveal_index >= count)
    {
        prestart = PRESTART_NONE;
        after_change();
        return;
    }

    int row = reveal_row;
    int col = reveal_col;
    if(reveal_index < grid_size)
    {
        row = reveal_index;
    }
    else
    {
        col = reveal_index - grid_size;
        col += col >= reveal_col;
    }

    ++reveal_index;
    uint8_t& cell = board[row][col];
    if(cell == UNKNOWN)
    {
        bool filled = core::picross_solution_cell(solution[row], grid_size, col);
        cell = filled ? MARKED : EMPTY;
        if(filled)
        {
            sfx(picross::audio::SOUND_FILL);
        }
    }

    refresh_board(true);
    draw_hud_values();
}
