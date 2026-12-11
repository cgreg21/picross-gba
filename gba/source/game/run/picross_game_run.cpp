#include "picross_game.h"
#include "picross_butano.h"
#include "picross_game_style.h"

namespace bt = picross::butano;
namespace ui = picross::ui;
using namespace picross::style;

namespace {

// D-pad auto repeat: first repeat after 14 frames, then every 4 frames.
constexpr uint16_t REPEAT_DELAY = 14;
constexpr uint16_t REPEAT_RATE = 4;

}

void PicrossGame::run()
{
    bt::init();
    load_all();
    show(TITLE);

    while(true)
    {
        read_input();
        ++ticks;
        if(screen_ticks < 0xFFFF)
        {
            ++screen_ticks;
        }

        Screen before = screen;
        uint8_t old_selection = selection;
        uint8_t old_page = page;
        sounded = false;
        switch(screen)
        {

        case TITLE:
            input_title();
            break;

        case OPTIONS:
            input_options();
            break;

        case STATS:
        case RULES:
        case CREDITS:
            input_info();
            break;

        case HUB:
            input_hub();
            break;

        case SHOP:
            input_shop();
            break;

        case PLAY:
            input_play();
            break;

        case PAUSE:
            input_pause();
            break;

        default:
            input_result();
            break;
        }

        menu_sound(before, old_selection, old_page);
        bt::update();
    }
}

void PicrossGame::read_input()
{
    uint16_t keys = bt::keys_held();
    pressed = keys & ~held;
    held = keys;

    uint16_t dpad = keys & KEY_DPAD;
    if(! dpad || (pressed & KEY_DPAD))
    {
        repeat = 0;
    }
    else if(repeat < 0xFFFF)
    {
        ++repeat;
    }

    moves = pressed & KEY_DPAD;
    if(repeat >= REPEAT_DELAY && (repeat - REPEAT_DELAY) % REPEAT_RATE == 0)
    {
        moves |= dpad;
    }
}

void PicrossGame::show(Screen next)
{
    screen = next;
    screen_ticks = 0;
    selection = 0;
    page = 0;
    confirm = false;
    message = nullptr;
    if(next == TITLE && ! slot_valid(FREE, nullptr))
    {
        selection = 1;
    }

    redraw();
}

void PicrossGame::redraw()
{
    bool overlay = screen == PAUSE || screen == WIN || screen == CLEARED || screen == DEFEAT;
    if(! overlay)
    {
        bt::sprites_clear();
    }

    switch(screen)
    {

    case TITLE:
        draw_title();
        break;

    case OPTIONS:
        draw_options();
        break;

    case STATS:
        draw_stats();
        break;

    case RULES:
        draw_rules();
        break;

    case CREDITS:
        draw_credits();
        break;

    case HUB:
        draw_hub();
        break;

    case SHOP:
        draw_shop();
        break;

    case PLAY:
        draw_play();
        break;

    case PAUSE:
        draw_pause();
        break;

    default:
        draw_result();
        break;
    }
}

int PicrossGame::navigate(int count)
{
    int previous = selection;
    if(moves & KEY_UP)
    {
        selection = static_cast<uint8_t>(selection ? selection - 1 : count - 1);
    }
    else if(moves & KEY_DOWN)
    {
        selection = static_cast<uint8_t>(selection + 1 < count ? selection + 1 : 0);
    }

    return selection != previous ? previous : -1;
}

void PicrossGame::forging_notice()
{
    // Large puzzles take a moment to generate: show a notice first.
    bt::sprites_clear();
    ui::parchment_panel(BOARD_LEFT + 22, 58, BOARD_WIDTH - 44, 44);
    ui::label_center(BOARD_LEFT + BOARD_WIDTH / 2, 70, "FORGING PUZZLE...", INK);
    ui::label_center(BOARD_LEFT + BOARD_WIDTH / 2, 82, "Please wait", INK_MUTED);
    bt::update();
    picross::audio::hush();
}
