#include "picross_game.h"
#include "picross_butano.h"
#include "picross_game_style.h"

namespace bt = picross::butano;
namespace core = picross::core;
namespace ui = picross::ui;
using namespace picross::style;

namespace {

constexpr int CENTER = HUD_WIDTH / 2;
constexpr int VALUE_RIGHT = 51;

const char* const DIFFICULTY_NAMES[3] = {"EASY", "MEDIUM", "HARD"};
constexpr uint16_t DIFFICULTY_COLORS[3] = {GREEN, GOLD, RED};

void value_right(int y, uint32_t value, uint16_t color)
{
    char text[8];
    ui::format_uint(text, value);
    ui::big_text(VALUE_RIGHT - ui::big_width(text, 1), y, text, color, color, 1);
}

}

void PicrossGame::draw_hud()
{
    ui::wood_panel(0, 0, HUD_WIDTH, bt::SCREEN_HEIGHT);

    bool boss = mode == RUN && puzzle_index % 5 == 0;
    ui::label_center(CENTER, 4, mode == FREE ? "PUZZLE" : boss ? "BOSS" : "FLOOR", boss ? RED : MUTED);

    char text[12];
    ui::format_uint(text, mode == FREE ? puzzle_index + 1u : puzzle_index);
    ui::big_center(CENTER, 14, text, GOLD, SHADOW, 2);

    char* end = ui::format_uint(text, grid_size);
    *end++ = 'x';
    ui::format_uint(end, grid_size);
    ui::label_center(CENTER, 32, text, TEXT);

    int level = static_cast<int>(difficulty);
    ui::label_center(CENTER, 42, DIFFICULTY_NAMES[level], DIFFICULTY_COLORS[level]);

    ui::separator(4, 53, 48, PANEL_DARK);
    ui::label_center(CENTER, 57, "TIME", MUTED);
    ui::separator(4, 80, 48, PANEL_DARK);

    if(mode == FREE)
    {
        ui::label(5, 85, "MISS", MUTED);
        ui::label(5, 97, "HINT", MUTED);
    }
    else
    {
        ui::label(15, 97, "WARD", MUTED);
        ui::label(15, 109, "RUNE", MUTED);
    }

    ui::big_center(CENTER, 146, mode == FREE ? "SEL:HINT" : "SEL:RUNE", MUTED, MUTED, 1);

    drawn_seconds = 0xFFFF;
    draw_timer();
    draw_hud_values();
}

void PicrossGame::draw_hud_values()
{
    bt::rect(4, 84, 48, 36, PANEL);
    if(mode == FREE)
    {
        value_right(85, mistakes, mistakes ? RED : TEXT);
        value_right(97, hints, TEXT);
    }
    else
    {
        int count = expedition.max_hearts;
        int left = CENTER - (count * 9 - 2) / 2;
        for(int index = 0; index < count; ++index)
        {
            ui::icon(left + index * 9, 86, index < expedition.hearts ? ui::ICON_HEART : ui::ICON_HEART_EMPTY, RED);
        }

        ui::icon(5, 97, ui::ICON_SHIELD, STEEL);
        value_right(97, expedition.ward_charges, TEXT);
        ui::icon(6, 109, ui::ICON_RUNE, GOLD);
        value_right(109, expedition.free_hints, expedition.free_hints ? TEXT : RED);
    }

    // Marks are always correct, so marked / filled is the true progress.
    int filled = 0;
    int marked = 0;
    for(int row = 0; row < grid_size; ++row)
    {
        for(int col = 0; col < grid_size; ++col)
        {
            filled += core::picross_solution_cell(solution[row], grid_size, col);
            marked += board[row][col] == MARKED;
        }
    }

    int percent = filled ? marked * 100 / filled : 100;
    bt::rect(4, 124, 48, 7, PANEL_DARK);
    bt::rect(5, 125, 46 * percent / 100, 5, GOLD);

    char text[8];
    char* end = ui::format_uint(text, percent);
    end[0] = '%';
    end[1] = 0;
    bt::rect(4, 134, 48, 5, PANEL);
    ui::small_text(CENTER - ui::small_width(text, 1) / 2, 134, text, MUTED, 1);
}

void PicrossGame::draw_timer()
{
    uint32_t seconds = elapsed_seconds();
    if(seconds == drawn_seconds)
    {
        return;
    }

    drawn_seconds = static_cast<uint16_t>(seconds);
    char text[8];
    ui::format_time(text, seconds);
    bt::rect(4, 67, 48, 10, PANEL);
    ui::small_text(CENTER - ui::small_width(text, 2) / 2, 67, text, TEXT, 2);
}
