#include "picross_game.h"
#include "picross_butano.h"
#include "picross_skin.h"
#include "picross_game_style.h"

namespace bt = picross::butano;
namespace core = picross::core;
namespace skin = picross::skin;
namespace ui = picross::ui;
using namespace picross::style;

namespace {

enum HubAction : uint8_t { HUB_START, HUB_CLAN, HUB_SHOP, HUB_BACK, HUB_DESCEND, HUB_CONTINUE, HUB_ABANDON };

const char* const ACTION_NAMES[] = {"START RUN", "CLAN", "SHOP", "BACK", "DESCEND", "CONTINUE", "ABANDON"};
const char* const CLASS_NAMES[3] = {"PROSPECTOR", "WARDEN", "RUNECASTER"};
const char* const CLASS_BONUS[3] = {"+20% gold per floor", "+1 max heart", "Free rune each floor"};
const char* const RELIC_NAMES[4] = {"NONE", "MITHRIL PICK", "RUNE COMPASS", "EMBER HEART"};

constexpr int INFO_X = 14;
constexpr int INFO_RIGHT = 128;
constexpr int CAMP_CENTER = 189;
constexpr int BUTTON_X = 146;
constexpr int BUTTON_W = 86;
constexpr int BUTTON_H = 17;

int button_y(int index)
{
    return 30 + index * 21;
}

void info_row(int y, const char* name, const char* value)
{
    ui::label(INFO_X, y, name, INK_MUTED);
    ui::label_right(INFO_RIGHT, y, value, INK);
}

void info_number(int y, const char* name, uint32_t value)
{
    char text[8];
    ui::format_uint(text, value);
    info_row(y, name, text);
}

}

int PicrossGame::hub_actions(uint8_t* actions) const
{
    int count = 0;
    if(expedition_active)
    {
        actions[count++] = expedition.between_floors ? HUB_DESCEND : HUB_CONTINUE;
        actions[count++] = HUB_SHOP;
        actions[count++] = HUB_ABANDON;
    }
    else
    {
        actions[count++] = HUB_START;
        actions[count++] = HUB_CLAN;
        actions[count++] = HUB_SHOP;
    }

    actions[count++] = HUB_BACK;
    return count;
}

void PicrossGame::draw_hub()
{
    skin::backdrop();
    ui::parchment_panel(4, 4, 134, 152);
    ui::big_center(71, 10, "EXPEDITION", PANEL, PARCH_DARK, 2);
    draw_hub_info();

    ui::wood_panel(142, 4, 94, 152);
    ui::big_center(CAMP_CENTER, 10, "CAMP", GOLD, SHADOW, 2);
    uint8_t actions[4];
    int count = hub_actions(actions);
    for(int index = 0; index < count; ++index)
    {
        draw_hub_button(index);
        uint16_t color = actions[index] == HUB_ABANDON ? RED : TEXT;
        ui::label(BUTTON_X + 11, button_y(index) + 5, ACTION_NAMES[actions[index]], color);
    }

    if(message)
    {
        ui::label_center(CAMP_CENTER, 122, message, GOLD);
    }

    ui::label_center(CAMP_CENTER, 142, "B: BACK", MUTED);
}

void PicrossGame::draw_hub_info()
{
    info_number(30, "GOLD", profile.gold);
    info_number(41, "BEST FLOOR", profile.best_floor);
    info_number(52, "SIGILS", profile.boss_sigils);
    int clan = static_cast<int>(profile.selected_class);
    info_row(63, "CLAN", CLASS_NAMES[clan]);
    ui::label(INFO_X + 6, 74, CLASS_BONUS[clan], INK_MUTED);
    info_row(85, "RELIC", RELIC_NAMES[static_cast<int>(profile.equipped_relic)]);
    ui::separator(12, 97, 118, PARCH_EDGE);

    if(! expedition_active)
    {
        ui::label(INFO_X, 102, "NO ACTIVE RUN", INK);
        ui::label(INFO_X, 114, "Start a run and dig", INK_MUTED);
        ui::label(INFO_X, 125, "as deep as you can!", INK_MUTED);
        return;
    }

    info_number(102, "RUN FLOOR", expedition.floor);
    ui::label(INFO_X, 113, expedition.between_floors ? "Ready to descend" : "Floor in progress", INK_MUTED);
    for(int index = 0; index < expedition.max_hearts; ++index)
    {
        ui::icon(INFO_X + index * 10, 126, index < expedition.hearts ? ui::ICON_HEART : ui::ICON_HEART_EMPTY, RED);
    }

    char text[8];
    ui::icon(INFO_X, 137, ui::ICON_SHIELD, STEEL);
    ui::format_uint(text, expedition.ward_charges);
    ui::label(INFO_X + 10, 137, text, INK);
    ui::icon(INFO_X + 30, 137, ui::ICON_RUNE, GOLD_DARK);
    ui::format_uint(text, expedition.free_hints);
    ui::label(INFO_X + 38, 137, text, INK);
    if(expedition.reward_multiplier_halves > 2)
    {
        ui::label(INFO_X + 58, 137, "LUCKY", ORANGE);
    }
}

void PicrossGame::draw_hub_button(int index)
{
    ui::button(BUTTON_X, button_y(index), BUTTON_W, BUTTON_H, index == selection);
}

void PicrossGame::input_hub()
{
    if(pressed & KEY_B)
    {
        show(TITLE);
        return;
    }

    uint8_t actions[4];
    int count = hub_actions(actions);
    int previous = navigate(count);
    if(previous >= 0)
    {
        if(confirm || message)
        {
            confirm = false;
            message = nullptr;
            redraw();
        }
        else
        {
            draw_hub_button(previous);
            draw_hub_button(selection);
        }

        return;
    }

    if(! (pressed & KEY_A))
    {
        return;
    }

    switch(actions[selection])
    {

    case HUB_START:
        core::picross_campaign_start(&profile, &expedition);
        expedition_active = true;
        nonce = nonce * 1664525u + 1013904223u + ticks;
        clear_slot(RUN);
        start_floor(false);
        break;

    case HUB_CLAN:
        core::picross_campaign_select_class(&profile, expedition_active,
                static_cast<core::CampaignClass>((static_cast<int>(profile.selected_class) + 1) % 3));
        save();
        redraw();
        break;

    case HUB_SHOP:
        show(SHOP);
        break;

    case HUB_DESCEND:
    case HUB_CONTINUE:
        start_floor(true);
        break;

    case HUB_ABANDON:
        if(confirm)
        {
            expedition_active = false;
            clear_slot(RUN);
            if(mode == RUN)
            {
                puzzle_active = false;
            }

            save();
            selection = 0;
            confirm = false;
            message = "RUN ABANDONED";
        }
        else
        {
            confirm = true;
            message = "SURE? PRESS A";
        }

        redraw();
        break;

    default:
        show(TITLE);
        break;
    }
}
