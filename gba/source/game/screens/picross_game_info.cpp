#include <string.h>
#include "picross_game.h"
#include "picross_butano.h"
#include "picross_game_style.h"

namespace bt = picross::butano;
namespace core = picross::core;
namespace ui = picross::ui;
using namespace picross::style;

namespace {

constexpr int CENTER = bt::SCREEN_WIDTH / 2;
constexpr int FOOTER_Y = 148;
constexpr int LINE_COUNT = 8;

const char* const SIZE_LABELS[4] = {"5x5", "10x10", "15x15", "20x20"};
const char* const LEVEL_LABELS[3] = {"EASY", "MED", "HARD"};
constexpr int TIME_COLUMNS[3] = {112, 156, 200};

const char* const RULE_TEXT[2][LINE_COUNT] = {
    {
        "HOW TO PLAY",
        "Fill cells to reveal the picture.",
        "Clues give the runs of filled",
        "cells in each row and column.",
        "A: fill   B: cross   START: pause",
        "Hold A or B and move to paint.",
        "L/R: undo/redo   SELECT: hint",
        "Wrong fills count as mistakes.",
    },
    {
        "EXPEDITION",
        "Descend floor after floor.",
        "Each mistake costs one heart.",
        "Iron wards absorb a mistake,",
        "runes pay for hints.",
        "Every 5th floor is a boss.",
        "Spend gold on relics and boosts",
        "at camp between floors.",
    }
};

const char* const CREDIT_TEXT[LINE_COUNT] = {
    "DWARF PICROSS",
    "Game Boy Advance edition",
    "",
    "Engine: Butano",
    "by Gustavo Valiente",
    "",
    "Puzzles are forged on the fly.",
    "Thanks for playing!",
};

void stat_row(int x, int right, int y, const char* name, uint32_t value)
{
    char text[8];
    ui::format_uint(text, value);
    ui::label(x, y, name, INK_MUTED);
    ui::big_text(right - ui::big_width(text, 1), y, text, INK, INK, 1);
}

}

void PicrossGame::draw_stats()
{
    draw_frame("STATS");
    ui::parchment_panel(12, 28, 216, 116);
    stat_row(22, 108, 37, "SOLVED", stats.total_solved);
    stat_row(22, 108, 49, "STREAK", stats.current_streak);
    stat_row(122, 216, 37, "BEST FLOOR", profile.best_floor);
    stat_row(122, 216, 49, "SIGILS", profile.boss_sigils);
    ui::separator(20, 61, 200, PARCH_EDGE);

    ui::label(22, 66, "BEST TIMES", RED);
    for(int level = 0; level < 3; ++level)
    {
        ui::label_center(TIME_COLUMNS[level], 66, LEVEL_LABELS[level], INK_MUTED);
    }

    for(int size = 0; size < 4; ++size)
    {
        int y = 80 + size * 13;
        ui::label(22, y, SIZE_LABELS[size], INK);
        for(int level = 0; level < 3; ++level)
        {
            uint16_t seconds = stats.best_seconds[size][level];
            bool empty = seconds == core::PICROSS_NO_TIME;
            char text[8];
            if(empty)
            {
                strcpy(text, "--:--");
            }
            else
            {
                ui::format_time(text, seconds);
            }

            uint16_t color = empty ? INK_MUTED : INK;
            ui::big_center(TIME_COLUMNS[level], y, text, color, color, 1);
        }
    }

    ui::label_center(CENTER, FOOTER_Y, "B: BACK", MUTED);
}

void PicrossGame::draw_rules()
{
    draw_frame("RULES");
    ui::parchment_panel(8, 28, 224, 116);
    for(int line = 0; line < LINE_COUNT; ++line)
    {
        ui::label(18, 36 + line * 12, RULE_TEXT[page][line], line ? INK : RED);
    }

    ui::label_center(CENTER, FOOTER_Y, page ? "A/B: BACK" : "A: NEXT   B: BACK", MUTED);
    ui::label_right(226, FOOTER_Y, page ? "2/2" : "1/2", GOLD);
}

void PicrossGame::draw_credits()
{
    draw_frame("CREDITS");
    ui::parchment_panel(8, 28, 224, 116);
    for(int line = 0; line < LINE_COUNT; ++line)
    {
        bool accent = line == 0 || line == LINE_COUNT - 1;
        ui::label_center(CENTER, 36 + line * 12, CREDIT_TEXT[line], accent ? RED : line == 4 ? INK_MUTED : INK);
    }

    ui::label_center(CENTER, FOOTER_Y, "B: BACK", MUTED);
}

void PicrossGame::input_info()
{
    if(screen == RULES)
    {
        bool turn = (pressed & (KEY_LEFT | KEY_RIGHT)) || ((pressed & KEY_A) && ! page);
        if(turn)
        {
            page ^= 1;
            redraw();
            return;
        }
    }

    if(pressed & (KEY_A | KEY_B))
    {
        show(TITLE);
    }
}
