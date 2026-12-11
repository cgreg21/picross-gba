#include "picross_game.h"
#include "picross_butano.h"
#include "picross_skin.h"
#include "picross_game_style.h"

namespace bt = picross::butano;
namespace skin = picross::skin;
namespace ui = picross::ui;
using namespace picross::style;

namespace {

constexpr int CENTER = BOARD_LEFT + BOARD_WIDTH / 2;
constexpr int PAUSE_COUNT = 3;
constexpr int PAUSE_X = 98;
constexpr int PAUSE_W = 100;
constexpr int PAUSE_H = 16;
constexpr int RESULT_LEFT = 85;
constexpr int RESULT_RIGHT = 211;
// Results ignore input briefly so a held or mashed button cannot skip them.
constexpr uint16_t RESULT_DELAY = 30;

int pause_y(int index)
{
    return 60 + index * 20;
}

char rank(uint8_t mistakes, uint8_t hints)
{
    if(! mistakes && ! hints)
    {
        return 'S';
    }

    return mistakes <= 2 && hints <= 1 ? 'A' : 'B';
}

void result_row(int y, const char* name, const char* value, uint16_t color)
{
    ui::label(RESULT_LEFT, y, name, MUTED);
    ui::label_right(RESULT_RIGHT, y, value, color);
}

void result_number(int y, const char* name, uint32_t value, uint16_t color)
{
    char text[8];
    ui::format_uint(text, value);
    result_row(y, name, text, color);
}

void result_time(int y, uint32_t seconds)
{
    char text[8];
    ui::format_time(text, seconds);
    result_row(y, "TIME", text, TEXT);
}

// Checkered shade over the board area so the modal panel stands out.
void veil()
{
    static constexpr uint8_t CHECKER[8] = {0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55};
    for(int y = 0; y < 160; y += 8)
    {
        for(int x = BOARD_LEFT; x < 240; x += 8)
        {
            bt::glyph(x, y, CHECKER, 8, 8, SHADOW, 1);
        }
    }
}

}

void PicrossGame::draw_pause()
{
    veil();
    ui::wood_panel(88, 34, 120, 92);
    ui::big_center(CENTER, 40, "PAUSED", GOLD, SHADOW, 2);
    const char* names[PAUSE_COUNT] = {"RESUME", "RESTART", mode == FREE ? "MAIN MENU" : "CAMP"};
    for(int index = 0; index < PAUSE_COUNT; ++index)
    {
        draw_pause_button(index);
        ui::label(PAUSE_X + 11, pause_y(index) + 4, names[index], TEXT);
    }
}

void PicrossGame::draw_pause_button(int index)
{
    ui::button(PAUSE_X, pause_y(index), PAUSE_W, PAUSE_H, index == selection);
}

void PicrossGame::input_pause()
{
    if(pressed & (KEY_B | KEY_START))
    {
        show(PLAY);
        return;
    }

    int previous = navigate(PAUSE_COUNT);
    if(previous >= 0)
    {
        draw_pause_button(previous);
        draw_pause_button(selection);
        return;
    }

    if(! (pressed & KEY_A))
    {
        return;
    }

    if(selection == 0)
    {
        show(PLAY);
    }
    else if(selection == 1)
    {
        restart_puzzle();
    }
    else
    {
        save();
        show(mode == FREE ? TITLE : HUB);
    }
}

void PicrossGame::draw_result()
{
    veil();
    ui::wood_panel(73, 22, 150, 116);
    if(screen == WIN)
    {
        ui::big_center(CENTER, 30, "SOLVED!", GOLD, SHADOW, 2);
        result_time(54, result_seconds);
        result_number(66, "MISTAKES", mistakes, mistakes ? RED : TEXT);
        result_number(78, "HINTS", hints, TEXT);
    }
    else if(screen == CLEARED)
    {
        ui::big_center(CENTER, 30, reward.boss ? "BOSS DOWN!" : "CLEARED!", GOLD, SHADOW, 2);
        result_number(54, "FLOOR", reward.floor, TEXT);
        result_time(66, result_seconds);
        char text[8] = "+";
        ui::format_uint(text + 1, reward.gold);
        result_row(78, "GOLD", text, GOLD);
    }
    else
    {
        ui::big_center(CENTER, 30, "OH NO!", RED, SHADOW, 2);
        result_number(54, "FLOOR", reward.floor, TEXT);
        result_time(66, result_seconds);
        result_number(78, "BEST FLOOR", profile.best_floor, TEXT);
    }

    if(screen == DEFEAT)
    {
        skin::draw_center(CENTER, 88, skin::FACE_HURT);
        ui::label_center(CENTER, 113, "Out of hearts...", MUTED);
    }
    else
    {
        char letter[2] = {rank(mistakes, hints), 0};
        ui::label(RESULT_LEFT, 95, "RANK", MUTED);
        ui::big_text(RESULT_RIGHT - ui::big_width(letter, 2), 90, letter, GOLD, SHADOW, 2);
        skin::draw_center(CENTER, 88, screen == WIN ? skin::TROPHY : skin::CHEST);
    }

    if(screen == WIN && result_best)
    {
        ui::big_center(CENTER, 110, "NEW BEST TIME!", GREEN, SHADOW, 1);
    }
    else if(screen == CLEARED && reward.boss)
    {
        ui::big_center(CENTER, 110, "+1 BOSS SIGIL", GOLD, SHADOW, 1);
    }

    ui::label_center(CENTER, 124, screen == WIN ? "A: NEXT   B: MENU" : "A: CAMP", MUTED);
}

void PicrossGame::input_result()
{
    if(screen_ticks < RESULT_DELAY)
    {
        return;
    }

    if(screen != WIN)
    {
        if(pressed & (KEY_A | KEY_B))
        {
            show(HUB);
        }
    }
    else if(pressed & KEY_A)
    {
        start_free(true);
    }
    else if(pressed & KEY_B)
    {
        show(TITLE);
    }
}
