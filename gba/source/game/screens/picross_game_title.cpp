#include "picross_game.h"
#include "picross_butano.h"
#include "picross_game_style.h"

namespace bt = picross::butano;
namespace ui = picross::ui;
using namespace picross::style;

namespace {

constexpr int BUTTON_COUNT = 7;
constexpr int BUTTON_X = 154;
constexpr int BUTTON_W = 80;
constexpr int BUTTON_H = 17;
constexpr int ART_CENTER = 76;

const char* const BUTTONS[BUTTON_COUNT] = {
    "CONTINUE", "NEW GAME", "EXPEDITION", "OPTIONS", "STATS", "RULES", "CREDITS"
};

int button_y(int index)
{
    return 12 + index * 20;
}

}

void PicrossGame::draw_frame(const char* title)
{
    bt::background();
    ui::big_center(bt::SCREEN_WIDTH / 2, 6, title, GOLD, SHADOW, 2);
}

void PicrossGame::draw_title()
{
    bt::background();
    bt::banner(4, 6);
    ui::big_center(ART_CENTER, 66, "DWARF", GOLD, SHADOW, 3);
    ui::big_center(ART_CENTER, 92, "PICROSS", GOLD, SHADOW, 3);
    ui::label_center(ART_CENTER, 121, "Puzzles from the deep", TEXT);
    ui::label_center(ART_CENTER, 146, "A: SELECT", MUTED);

    ui::wood_panel(150, 4, 88, 152);
    bool can_continue = slot_valid(FREE, nullptr);
    for(int index = 0; index < BUTTON_COUNT; ++index)
    {
        draw_title_button(index);
        ui::label(BUTTON_X + 11, button_y(index) + 5, BUTTONS[index], index || can_continue ? TEXT : MUTED);
    }
}

void PicrossGame::draw_title_button(int index)
{
    ui::button(BUTTON_X, button_y(index), BUTTON_W, BUTTON_H, index == selection);
}

void PicrossGame::input_title()
{
    int previous = navigate(BUTTON_COUNT);
    if(previous >= 0)
    {
        // CONTINUE is skipped while there is no puzzle to resume.
        if(selection == 0 && ! slot_valid(FREE, nullptr))
        {
            selection = moves & KEY_UP ? BUTTON_COUNT - 1 : 1;
        }

        draw_title_button(previous);
        draw_title_button(selection);
    }

    if(! (pressed & KEY_A))
    {
        return;
    }

    switch(selection)
    {

    case 0:
        start_free(true);
        break;

    case 1:
        start_free(false);
        break;

    case 2:
        show(HUB);
        break;

    case 3:
        show(OPTIONS);
        break;

    case 4:
        show(STATS);
        break;

    case 5:
        show(RULES);
        break;

    default:
        show(CREDITS);
        break;
    }
}
