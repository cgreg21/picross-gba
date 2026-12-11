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

constexpr int ROW_COUNT = 7;
constexpr int RELIC_COUNT = 3;
constexpr int BACK_ROW = ROW_COUNT - 1;
constexpr int ROW_X = 10;
constexpr int ROW_W = 220;
constexpr int ROW_H = 14;
constexpr int PRICE_RIGHT = 224;
constexpr int DETAILS_Y = 138;

const char* const ITEM_NAMES[ROW_COUNT] = {
    "MITHRIL PICK", "RUNE COMPASS", "EMBER HEART", "RUNE HINT", "IRON WARD", "LUCKY ORE", "BACK"
};

const char* const ITEM_DETAILS[ROW_COUNT] = {
    "RELIC: +20% GOLD", "RELIC: -20% BOOST PRICES", "RELIC: +1 HEART ON NEW RUNS",
    "BOOST: +1 RUNE FOR HINTS", "BOOST: WARD BLOCKS A MISTAKE", "BOOST: +50% GOLD NEXT FLOOR", "RETURN TO CAMP"
};

// Sheet artwork shown in front of each item (BACK has none).
constexpr skin::Image ITEM_IMAGES[BACK_ROW] = {
    skin::PICK, skin::COMPASS, skin::HEART_BIG, skin::RUNE_BIG, skin::WARD_BIG, skin::ORE
};

constexpr uint16_t RELIC_COSTS[RELIC_COUNT] = {120, 150, 180};
constexpr uint16_t BOOST_COSTS[3] = {25, 35, 30};

int row_y(int index)
{
    return 30 + index * 15;
}

}

void PicrossGame::draw_shop()
{
    skin::backdrop();
    ui::parchment_panel(4, 4, 232, 152);
    ui::big_text(14, 10, "SHOP", PANEL, PARCH_DARK, 2);

    char text[8];
    ui::format_uint(text, profile.gold);
    ui::label_right(PRICE_RIGHT, 13, text, INK);
    ui::icon(PRICE_RIGHT - bt::text_width(text) - 9, 13, ui::ICON_COIN, GOLD_DARK);

    bool compass = profile.equipped_relic == core::CampaignRelic::rune_compass;
    for(int index = 0; index < ROW_COUNT; ++index)
    {
        draw_shop_row(index);
        int y = row_y(index) + 3;
        ui::label(ROW_X + (index == BACK_ROW ? 14 : 30), y, ITEM_NAMES[index], INK);
        if(index == BACK_ROW)
        {
            continue;
        }

        uint16_t cost = index < RELIC_COUNT ? RELIC_COSTS[index] : BOOST_COSTS[index - RELIC_COUNT];
        if(index >= RELIC_COUNT && compass)
        {
            cost = static_cast<uint16_t>((cost * 4 + 4) / 5);
        }

        bool owned = index < RELIC_COUNT && (profile.owned_relics & (1u << (index + 1)));
        if(owned)
        {
            bool equipped = static_cast<int>(profile.equipped_relic) == index + 1;
            ui::label_right(PRICE_RIGHT, y, equipped ? "EQUIPPED" : "OWNED", equipped ? GREEN : INK_MUTED);
        }
        else
        {
            ui::format_uint(text, cost);
            ui::label_right(PRICE_RIGHT, y, text, profile.gold < cost ? RED : INK);
        }
    }

    draw_shop_details();
}

void PicrossGame::draw_shop_row(int index)
{
    ui::row(ROW_X, row_y(index), ROW_W, ROW_H, index == selection);
    if(index != BACK_ROW)
    {
        skin::draw_center(ROW_X + 20, row_y(index) + 1, ITEM_IMAGES[index]);
    }
}

void PicrossGame::draw_shop_details()
{
    // Bitmap text: it changes with the selection without touching sprites.
    bt::rect(8, DETAILS_Y - 1, 224, 10, PARCHMENT);
    const char* text = message ? message : ITEM_DETAILS[selection];
    uint16_t color = message ? RED : INK_MUTED;
    ui::big_center(bt::SCREEN_WIDTH / 2, DETAILS_Y, text, color, color, 1);
}

void PicrossGame::input_shop()
{
    if(pressed & KEY_B)
    {
        show(HUB);
        return;
    }

    int previous = navigate(ROW_COUNT);
    if(previous >= 0)
    {
        message = nullptr;
        draw_shop_row(previous);
        draw_shop_row(selection);
        draw_shop_details();
        return;
    }

    if(pressed & KEY_A)
    {
        shop_buy();
    }
}

void PicrossGame::shop_buy()
{
    if(selection == BACK_ROW)
    {
        show(HUB);
        return;
    }

    core::CampaignRun* run = expedition_active ? &expedition : nullptr;
    bool locked = run && ! run->between_floors;
    bool done = false;
    if(selection < RELIC_COUNT)
    {
        auto relic = static_cast<core::CampaignRelic>(selection + 1);
        bool owned = profile.owned_relics & (1u << (selection + 1));
        if(locked)
        {
            message = "ONLY BETWEEN FLOORS";
        }
        else if(owned && profile.equipped_relic == relic)
        {
            message = "ALREADY EQUIPPED";
        }
        else if(owned)
        {
            done = core::picross_campaign_equip_relic(&profile, run, relic);
            message = "EQUIPPED!";
        }
        else if(profile.gold < RELIC_COSTS[selection])
        {
            message = "NOT ENOUGH GOLD";
        }
        else
        {
            done = core::picross_campaign_buy_relic(&profile, run, relic);
            message = "BOUGHT!";
        }
    }
    else if(! run)
    {
        message = "START A RUN FIRST";
    }
    else if(locked)
    {
        message = "ONLY BETWEEN FLOORS";
    }
    else
    {
        auto boost = static_cast<core::CampaignBoost>(selection - RELIC_COUNT);
        done = core::picross_campaign_buy_boost(&profile, run, boost);
        message = done ? "BOUGHT!" : "NOT ENOUGH GOLD";
    }

    if(done)
    {
        sfx(picross::audio::SOUND_COIN);
        // Prices, gold and owned flags are sprites: repaint the screen.
        save();
        redraw();
    }
    else
    {
        sfx(picross::audio::SOUND_ERROR);
        draw_shop_details();
    }
}
