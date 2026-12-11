#include "picross_game.h"
#include "picross_butano.h"
#include "picross_game_style.h"

namespace bt = picross::butano;
namespace ui = picross::ui;
using namespace picross::style;

namespace {

constexpr int ROW_COUNT = 4;
constexpr int ROW_X = 28;
constexpr int ROW_W = 184;
constexpr int ROW_H = 18;
constexpr int VALUE_CENTER = 170;
constexpr int ERASE_ROW = 2;

const char* const ROW_NAMES[ROW_COUNT] = {"GRID SIZE", "DIFFICULTY", "ERASE DATA", "BACK"};
const char* const SIZE_NAMES[4] = {"< 5 x 5 >", "< 10 x 10 >", "< 15 x 15 >", "< 20 x 20 >"};
const char* const DIFFICULTY_NAMES[3] = {"< EASY >", "< MEDIUM >", "< HARD >"};

int row_y(int index)
{
    return 38 + index * 22;
}

}

void PicrossGame::draw_options()
{
    draw_frame("OPTIONS");
    ui::parchment_panel(20, 28, 200, 104);
    for(int index = 0; index < ROW_COUNT; ++index)
    {
        draw_option_row(index);
        ui::label(ROW_X + 12, row_y(index) + 5, ROW_NAMES[index], index == ERASE_ROW ? RED : INK);
    }

    ui::label_center(VALUE_CENTER, row_y(0) + 5, SIZE_NAMES[option_size], INK);
    ui::label_center(VALUE_CENTER, row_y(1) + 5, DIFFICULTY_NAMES[option_difficulty], INK);
    if(message)
    {
        ui::label_center(bt::SCREEN_WIDTH / 2, 136, message, GOLD);
    }

    ui::label_center(bt::SCREEN_WIDTH / 2, 148, "A: CHANGE   B: BACK", MUTED);
}

void PicrossGame::draw_option_row(int index)
{
    ui::row(ROW_X, row_y(index), ROW_W, ROW_H, index == selection);
}

void PicrossGame::input_options()
{
    if(pressed & KEY_B)
    {
        show(TITLE);
        return;
    }

    int previous = navigate(ROW_COUNT);
    if(previous >= 0)
    {
        if(confirm || message)
        {
            // Messages are sprites: repaint everything to remove them.
            confirm = false;
            message = nullptr;
            redraw();
        }
        else
        {
            draw_option_row(previous);
            draw_option_row(selection);
        }

        return;
    }

    bool accept = pressed & KEY_A;
    int step = moves & KEY_RIGHT ? 1 : moves & KEY_LEFT ? -1 : accept ? 1 : 0;
    if(! step)
    {
        return;
    }

    switch(selection)
    {

    case 0:
        option_size = static_cast<uint8_t>((option_size + 4 + step) % 4);
        break;

    case 1:
        option_difficulty = static_cast<uint8_t>((option_difficulty + 3 + step) % 3);
        break;

    case ERASE_ROW:
        if(accept)
        {
            if(confirm)
            {
                erase_all();
                confirm = false;
                message = "ALL DATA ERASED";
            }
            else
            {
                confirm = true;
                message = "PRESS A AGAIN TO ERASE";
            }

            redraw();
        }
        return;

    default:
        if(accept)
        {
            show(TITLE);
        }
        return;
    }

    confirm = false;
    message = nullptr;
    save();
    redraw();
}
