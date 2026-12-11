#include <stdint.h>
#include <stdbool.h>
#include "picross_game.h"
#include "picross_butano.h"
#include "picross_title_background.h"
#include "picross_game_style.h"

void PicrossGame::draw_title(void) {
    picross::butano::text_begin();
    clear(BG);
    picross::butano::blit_scaled(0, 0, WIDTH, HEIGHT, picross_title_background, WIDTH, HEIGHT, 0xFFFF);

    draw_panel(8, 12, 224, 136, picross::butano::PanelStyle::stone, 23);
    draw_banner(18, 24);
    text(18, 82, "DWARF", GOLD, 2);
    text(18, 98, "PICROSS GBA", TEXT, 1);
    text(18, 119, "A DIG, B MARK", MUTED, 1);

    draw_panel(112, 15, 108, 131, picross::butano::PanelStyle::iron, 18);
    text(132, 21, "MAIN MENU", GOLD, 1);
    const char *items[7] = {"NEW GAME", "CONTINUE", "EXPEDITION", "STATS", "RULES", "OPTIONS", "CREDITS"};
    for(int i = 0; i < 7; i++) {
        int y = 36 + i * 15;
        picross::butano::PanelStyle style = i == menu_index
            ? picross::butano::PanelStyle::gold
            : picross::butano::PanelStyle::bronze;
        draw_panel(120, y, 92, 14, style, 6);
        uint16_t color = i == menu_index ? RGB(69,26,3) : TEXT;
        if(i == 1 && !saved) color = MUTED;
        text(126, y + 4, items[i], color, 1);
    }
    text(18, 151, "UP DOWN SELECT", TEXT, 1);
}
void PicrossGame::draw_options(void) {
    picross::butano::text_begin();
    clear(BG);
    picross::butano::blit_scaled(0, 0, WIDTH, HEIGHT, picross_title_background, WIDTH, HEIGHT, 0xFFFF);
    draw_panel(20, 15, 200, 130, picross::butano::PanelStyle::stone, 23);
    text(88, 25, "OPTIONS", GOLD, 2);
    text(42, 59, "GRID SIZE", TEXT, 1);
    draw_panel(119, 53, 65, 20, picross::butano::PanelStyle::bronze, 6);
    number(144, 60, grid_size, GOLD);
    text(42, 88, "DIFFICULTY", TEXT, 1);
    draw_panel(119, 82, 75, 20, picross::butano::PanelStyle::iron, 6);
    if(difficulty == picross::core::Difficulty::easy) text(129, 89, "EASY", GREEN, 1);
    else if(difficulty == picross::core::Difficulty::medium) text(129, 89, "MEDIUM", GREEN, 1);
    else text(129, 89, "HARD", GREEN, 1);
    text(42, 119, "LEFT RIGHT / UP DOWN", MUTED, 1);
    text(85, 151, "B BACK", TEXT, 1);
}
void PicrossGame::draw_credits(void) {
    picross::butano::text_begin();
    clear(BG);
    picross::butano::blit_scaled(0, 0, WIDTH, HEIGHT, picross_title_background, WIDTH, HEIGHT, 0xFFFF);
    draw_panel(20, 15, 200, 130, picross::butano::PanelStyle::stone, 23);
    text(91, 28, "CREDITS", GOLD, 2);
    text(48, 62, "DWARF PICROSS GBA", TEXT, 1);
    text(63, 81, "BUILT WITH BUTANO", MUTED, 1);
    text(63, 99, "THANKS FOR PLAYING", GREEN, 1);
    text(85, 151, "B BACK", TEXT, 1);
}
void PicrossGame::draw_campaign(void) {
    picross::butano::text_begin();
    clear(BG);
    picross::butano::blit_scaled(0, 0, WIDTH, HEIGHT, picross_title_background, WIDTH, HEIGHT, 0xFFFF);
    draw_panel(16, 12, 208, 136, picross::butano::PanelStyle::stone, 23);
    text(72, 22, "EXPEDITION", GOLD, 2);
    text(32, 49, "MOUNTAIN FORGE", TEXT, 1);
    text(32, 66, "GOLD", MUTED, 1);
    number(68, 66, campaign_profile.gold, GOLD);
    text(130, 66, "BEST FLOOR", MUTED, 1);
    number(196, 66, campaign_profile.best_floor, GREEN);
    text(32, 88, "CHOOSE YOUR CLAN", TEXT, 1);
    const char *classes[3] = {"PROSPECTOR", "WARDEN", "RUNECASTER"};
    const char *bonuses[3] = {"GOLD +20%", "+1 HEART", "FREE HINT"};
    for(int i = 0; i < 3; ++i) {
        int x = 25 + i * 64;
        bool selected = static_cast<int>(campaign_profile.selected_class) == i;
        draw_panel(x, 101, 60, 25, selected
            ? picross::butano::PanelStyle::gold
            : picross::butano::PanelStyle::iron, 6);
        text(x + 4, 106, classes[i], selected ? RGB(69,26,3) : TEXT, 1);
        text(x + 5, 117, bonuses[i], selected ? RGB(69,26,3) : MUTED, 1);
    }
    text(30, 135, "LEFT RIGHT  A START  B BACK", TEXT, 1);
    if(campaign_active) {
        text(32, 31, "RUN ACTIVE", GREEN, 1);
        number(174, 31, campaign_run.floor, GOLD);
        text(188, 31, "F", GOLD, 1);
    }
}
void PicrossGame::draw_stats(void) {
    picross::butano::text_begin();
    clear(BG);
    picross::butano::blit_scaled(0, 0, WIDTH, HEIGHT, picross_title_background, WIDTH, HEIGHT, 0xFFFF);
    draw_panel(20, 15, 200, 130, picross::butano::PanelStyle::stone, 23);
    text(91, 25, "STATS", GOLD, 1);
    text(40, 44, "SOLVED", MUTED, 1);
    number(120, 44, player_stats.total_solved, GREEN);
    text(40, 58, "STREAK", MUTED, 1);
    number(120, 58, player_stats.current_streak, GREEN);
    text(86, 76, "EASY", MUTED, 1);
    text(124, 76, "MED", MUTED, 1);
    text(162, 76, "HARD", MUTED, 1);
    const char *sizes[4] = {"5X5", "10X10", "15X15", "20X20"};
    for(int size = 0; size < 4; ++size) {
        int y = 88 + size * 12;
        text(40, y, sizes[size], TEXT, 1);
        for(int difficulty = 0; difficulty < 3; ++difficulty) {
            int x = 86 + difficulty * 38;
            uint16_t seconds = player_stats.best_seconds[size][difficulty];
            if(seconds == picross::core::PICROSS_NO_TIME) {
                text(x, y, "--", MUTED, 1);
                continue;
            }
            int minutes = seconds / 60;
            if(minutes > 99) minutes = 99;
            char buffer[6] = {
                static_cast<char>('0' + minutes / 10), static_cast<char>('0' + minutes % 10), ':',
                static_cast<char>('0' + (seconds % 60) / 10), static_cast<char>('0' + seconds % 10), 0
            };
            text(x, y, buffer, TEXT, 1);
        }
    }
    text(85, 151, "B BACK", TEXT, 1);
}
void PicrossGame::draw_rules(void) {
    picross::butano::text_begin();
    clear(BG);
    picross::butano::blit_scaled(0, 0, WIDTH, HEIGHT, picross_title_background, WIDTH, HEIGHT, 0xFFFF);
    draw_panel(12, 10, 216, 140, picross::butano::PanelStyle::stone, 23);
    text(92, 18, "RULES", GOLD, 1);
    text(22, 36, "1 READ THE RUNES", GOLD, 1);
    text(22, 48, "NUMBERS ARE GOLD RUNS", TEXT, 1);
    text(22, 60, "2 A FILLS, B CROSSES", GOLD, 1);
    text(22, 72, "CROSS ROCK KNOWN EMPTY", TEXT, 1);
    text(22, 84, "3 NO GUESSING NEEDED", GOLD, 1);
    text(22, 96, "EVERY STONE IS SOLVABLE", TEXT, 1);
    text(22, 112, "SEL HINT L UNDO R REDO", MUTED, 1);
    text(22, 124, "SEL+B RESTART BOARD", MUTED, 1);
    text(85, 151, "B BACK", TEXT, 1);
}
