#include <stdint.h>
#include <stdbool.h>
#include "picross_game.h"
#include "picross_butano.h"
#include "picross_cell_filled.h"
#include "picross_cell_filled_solved.h"
#include "picross_cell_cross.h"
#include "picross_cell_cross_error.h"
#include "picross_title_background.h"

#define WIDTH 240
#define HEIGHT 160
#define GRID_X 80
#define GRID_Y 56
#define BOARD_PIXELS 80
#define RGB(r,g,b) ((uint16_t)(((r)>>3) | (((g)>>3)<<5) | (((b)>>3)<<10)))
#define BG RGB(19,17,26)
#define PANEL RGB(48,39,43)
#define STONE RGB(91,77,70)
#define LINE RGB(145,122,91)
#define GOLD RGB(240,190,83)
#define TEXT RGB(242,226,190)
#define MUTED RGB(155,143,126)
#define FILLED RGB(191,123,53)
#define CROSSED RGB(95,76,69)
#define GREEN RGB(103,169,105)

void PicrossGame::clear_history(void) {
    picross::core::picross_history_clear(&undo_count, &redo_count);
}
void PicrossGame::undo_move(void) {
    if(!undo_count)return;
    if(!picross::core::picross_history_push((uint8_t *)redo_history, &redo_count,
            HISTORY_LIMIT, (const uint8_t *)board, grid_size, MAX_GRID)) return;
    if(picross::core::picross_history_pop((uint8_t *)undo_history, &undo_count,
            HISTORY_LIMIT, (uint8_t *)board, grid_size, MAX_GRID)) { save(); board_dirty = true; }
}
void PicrossGame::redo_move(void) {
    if(!redo_count)return;
    if(!picross::core::picross_history_push((uint8_t *)undo_history, &undo_count,
            HISTORY_LIMIT, (const uint8_t *)board, grid_size, MAX_GRID)) return;
    if(picross::core::picross_history_pop((uint8_t *)redo_history, &redo_count,
            HISTORY_LIMIT, (uint8_t *)board, grid_size, MAX_GRID)) { save(); board_dirty = true; }
}

void PicrossGame::clear(uint16_t color) {
    picross::butano::clear(color);
}
void PicrossGame::rect(int x,int y,int w,int h,uint16_t color) {
    picross::butano::rect(x,y,w,h,color);
}
void PicrossGame::frame(int x,int y,int w,int h,uint16_t c) {
    rect(x,y,w,1,c); rect(x,y+h-1,w,1,c);
    rect(x,y,1,h,c); rect(x+w-1,y,1,h,c);
}
void PicrossGame::text(int x,int y,const char *value,uint16_t color,int scale) {
    (void)scale;
    picross::butano::text(x,y,value,color);
}
void PicrossGame::number(int x,int y,int value,uint16_t color) {
    picross::butano::number(x,y,value,color);
}
int PicrossGame::progress_percent(void) {
    return picross::core::picross_board_progress_percent(
        (const uint8_t *)board, grid_size, MAX_GRID, UNKNOWN);
}
int PicrossGame::cell_size(void) {
    return BOARD_PIXELS / grid_size;
}
void PicrossGame::draw_clues(void) {
    int cell = cell_size();
    for(int row=0;row<grid_size;row++){
        int x=GRID_X-4-row_counts[row]*4;
        int y=GRID_Y+row*cell+(cell-5)/2;
        uint8_t line[MAX_GRID], completed_clues[MAX_GRID] = {0};
        for(int col=0;col<grid_size;col++) line[col]=(uint8_t)board[row][col];
        bool solved=false;
        picross::core::picross_line_clue_status(line,grid_size,row_clues[row],row_counts[row],
            MARKED,UNKNOWN,EMPTY,completed_clues,&solved);
        for(int i=0;i<row_counts[row];i++){
            uint16_t color=row==cy?GOLD:(completed_clues[i]?GREEN:TEXT);
            number(x,y,row_clues[row][i],color);
            x+=4;
        }
    }
    for(int col=0;col<grid_size;col++){
        int count=col_counts[col];
        int y=GRID_Y-count*4-2;
        uint8_t line[MAX_GRID], completed_clues[MAX_GRID] = {0};
        for(int row=0;row<grid_size;row++) line[row]=(uint8_t)board[row][col];
        bool solved=false;
        picross::core::picross_line_clue_status(line,grid_size,col_clues[col],count,
            MARKED,UNKNOWN,EMPTY,completed_clues,&solved);
        for(int i=0;i<count;i++) {
            uint16_t color=col==cx?GOLD:(completed_clues[i]?GREEN:TEXT);
            number(GRID_X+col*cell+(cell-3)/2,y+i*4,col_clues[col][i],color);
        }
    }
}
void PicrossGame::draw_panel(int x, int y, int width, int height, picross::butano::PanelStyle style, int border) {
    picross::butano::panel(x, y, width, height, style, border);
}
void PicrossGame::draw_banner(int x,int y) {
    picross::butano::banner(x,y);
}
void PicrossGame::draw_board(void) {
    bool row_solved[MAX_GRID], col_solved[MAX_GRID];
    for(int i=0;i<grid_size;i++) {
        row_solved[i]=picross::core::picross_line_matches(picross::core::picross_board_row_bits((const uint8_t *)board, grid_size, MAX_GRID, i, MARKED),grid_size,row_clues[i],row_counts[i]);
        col_solved[i]=picross::core::picross_line_matches(picross::core::picross_board_column_bits((const uint8_t *)board, grid_size, MAX_GRID, i, MARKED),grid_size,col_clues[i],col_counts[i]);
    }
    picross::butano::draw_board(GRID_X, GRID_Y, BOARD_PIXELS, grid_size, MAX_GRID, cx, cy,
                              (const uint8_t *)board, row_solved, col_solved,
                              error_x, error_y, picross_cell_filledBitmap,
                              picross_cell_filled_solvedBitmap, picross_cell_crossBitmap,
                              picross_cell_cross_errorBitmap, LINE, STONE, PANEL,
                              RGB(255,0,255));
}
void PicrossGame::draw_game(void) {
    picross::butano::text_begin();
    clear(BG);
    picross::butano::blit_scaled(0, 0, WIDTH, HEIGHT, picross_title_background, WIDTH, HEIGHT, 0xFFFF);

    rect(0,0,WIDTH,12,PANEL);
    frame(0,0,WIDTH,12,LINE);
    text(7,3,"DWARF PICROSS",GOLD,1);
    text(164,3,"FLOOR",MUTED,1);
    number(202,3,completed+1,GOLD);

    draw_panel(4,20,31,119,picross::butano::PanelStyle::stone,6);
    text(8,27,"THE",TEXT,1);
    text(8,36,"FORGE",GOLD,1);
    text(8,91,"GRID",MUTED,1);
    number(8,102,grid_size,TEXT);
    text(8,119,"PROG",MUTED,1);
    number(8,129,progress_percent(),GREEN);

    draw_panel(74,47,92,92,picross::butano::PanelStyle::stone,23);
    draw_clues();
    draw_board();

    draw_panel(187,24,49,48,picross::butano::PanelStyle::iron,6);
    text(196,32,"TIME",MUTED,1);
    number(193,48,(int)(elapsed_frames / 3600),GOLD);
    text(203,48,":",GOLD,1);
    int seconds = (int)((elapsed_frames / 60) % 60);
    if(seconds < 10) number(206,48,0,GOLD);
    number(210,48,seconds,GOLD);
    draw_panel(187,80,49,48,picross::butano::PanelStyle::bronze,6);
    text(191,89,"ERRORS",MUTED,1);
    number(202,106,mistakes,GOLD);

    rect(4,145,232,13,PANEL);
    frame(4,145,232,13,LINE);
    text(8,149,"L UNDO  R REDO",TEXT,1);
    text(113,149,"A FILL  B CROSS",TEXT,1);
}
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
void PicrossGame::draw_overlay(const char *heading,const char *hint) {
    draw_game();
    draw_panel(43,58,154,46,picross::butano::PanelStyle::gold,14);
    frame(43,58,154,46,GOLD);
    text(81,67,heading,GREEN,2);text(64,88,hint,TEXT,1);
}
bool PicrossGame::complete(void) {
    return picross::core::picross_board_complete(
        (const uint8_t *)board, grid_size, MAX_GRID, MARKED,
        row_counts, row_clues, col_counts, col_clues);
}
void PicrossGame::save(void) {
    if(!picross::core::picross_save_encode(save_data.bytes, sizeof(save_data.bytes),
        (uint8_t)completed, (uint8_t)mistakes, grid_size, (uint8_t)difficulty,
        (const uint8_t *)board, MAX_GRID)) return;
    saved=true;
    save_campaign();
    picross::core::picross_stats_encode(&player_stats, save_data.stats, sizeof(save_data.stats));
    picross::save::write(save_data);
}
void PicrossGame::load(void) {
    uint8_t stored_size, stored_difficulty, stored_completed, stored_mistakes;
    if(!picross::core::picross_save_decode(save_data.bytes, sizeof(save_data.bytes),
        &stored_completed, &stored_mistakes, &stored_size, &stored_difficulty,
        (uint8_t *)board, MAX_GRID)) return;

    for(size_index=0;size_index<sizeof(grid_sizes);size_index++)
        if(grid_sizes[size_index]==stored_size)break;
    grid_size=stored_size;
    difficulty=(picross::core::Difficulty)stored_difficulty;
    saved=true;
    completed=stored_completed;
    mistakes=stored_mistakes;
    load_campaign();
}
void PicrossGame::save_campaign(void) {
    uint8_t *data = save_data.campaign;
    data[0] = 0xC7; data[1] = 1;
    data[2] = campaign_profile.gold & 0xFF;
    data[3] = campaign_profile.gold >> 8;
    data[4] = campaign_profile.best_floor;
    data[5] = campaign_profile.boss_sigils;
    data[6] = static_cast<uint8_t>(campaign_profile.selected_class);
    data[7] = campaign_profile.owned_relics;
    data[8] = static_cast<uint8_t>(campaign_profile.equipped_relic);
    data[9] = campaign_active ? 1 : 0;
    data[10] = campaign_run.floor; data[11] = campaign_run.hearts;
    data[12] = campaign_run.max_hearts; data[13] = campaign_run.free_hints;
    data[14] = campaign_run.ward_charges;
    data[15] = campaign_run.reward_multiplier_halves;
    data[16] = campaign_run.between_floors ? 1 : 0;
}

void PicrossGame::load_campaign(void) {
    const uint8_t *data = save_data.campaign;
    if(data[0] != 0xC7 || data[1] != 1 ||
       data[6] > static_cast<uint8_t>(picross::core::CampaignClass::runecaster) ||
       data[8] > static_cast<uint8_t>(picross::core::CampaignRelic::ember_heart) ||
       (data[7] & 0xF1) != 0 || data[9] > 1 || data[16] > 1) return;
    campaign_profile.gold = data[2] | (static_cast<uint16_t>(data[3]) << 8);
    campaign_profile.best_floor = data[4] ? data[4] : 1;
    campaign_profile.boss_sigils = data[5];
    campaign_profile.selected_class = static_cast<picross::core::CampaignClass>(data[6]);
    campaign_profile.owned_relics = data[7];
    campaign_profile.equipped_relic = static_cast<picross::core::CampaignRelic>(data[8]);
    if(campaign_profile.equipped_relic != picross::core::CampaignRelic::none &&
       !(campaign_profile.owned_relics & (1u << static_cast<uint8_t>(campaign_profile.equipped_relic))))
        campaign_profile.equipped_relic = picross::core::CampaignRelic::none;
    campaign_active = data[9] != 0;
    campaign_run.floor = data[10] ? data[10] : 1;
    campaign_run.hearts = data[11]; campaign_run.max_hearts = data[12];
    campaign_run.free_hints = data[13]; campaign_run.ward_charges = data[14];
    campaign_run.reward_multiplier_halves = data[15] ? data[15] : 2;
    campaign_run.between_floors = data[16] != 0;
    if(campaign_run.max_hearts == 0 || campaign_run.hearts > campaign_run.max_hearts ||
       campaign_run.max_hearts > 5) {
        campaign_active = false;
        campaign_run = {};
    }
}

void PicrossGame::reset_board(void) {
    picross::core::picross_board_reset((uint8_t *)board, grid_size, MAX_GRID, UNKNOWN);
    cx=cy=mistakes=0;board_dirty=true;save();
}
void PicrossGame::prepare_puzzle(void) {
    uint32_t seed = picross::core::picross_puzzle_seed((uint32_t)completed, grid_size, difficulty);
    picross::core::picross_prepare_puzzle(grid_size, seed, difficulty, puzzle,
        row_counts, row_clues, col_counts, col_clues);
}
void PicrossGame::start_campaign_floor(void) {
    uint8_t floor = campaign_run.floor;
    grid_size = floor < 5 ? 5 : floor < 10 ? 10 : floor < 15 ? 15 : 20;
    difficulty = floor % 5 == 0 ? picross::core::Difficulty::hard
        : floor < 4 ? picross::core::Difficulty::easy
        : picross::core::Difficulty::medium;
    prepare_puzzle();
    clear_history();
    elapsed_frames = 0;
    reset_board();
    campaign_run.between_floors = false;
    screen = SCREEN_PLAY;
}
void PicrossGame::next_puzzle(void) {
    if(campaign_active && campaign_run.between_floors) {
        start_campaign_floor();
        return;
    }
    clear_history();
    elapsed_frames=0;
    completed++;
    prepare_puzzle();
    reset_board();
    screen=SCREEN_PLAY;
}
void PicrossGame::mark_completed_lines(void) {
    picross::core::picross_mark_completed_lines(
        (uint8_t *)board, grid_size, MAX_GRID, UNKNOWN, MARKED, EMPTY,
        row_counts, row_clues, col_counts, col_clues);
}
void PicrossGame::use_hint(void) {
    if(campaign_active && campaign_run.free_hints == 0) return;
    picross::core::HintResult hint{};
    if(!picross::core::picross_find_smart_hint((const uint8_t *)board, puzzle, grid_size, MAX_GRID,
        row_counts, row_clues, col_counts, col_clues, UNKNOWN, MARKED, EMPTY,
        (uint8_t)(elapsed_frames % grid_size), &hint)) return;

    uint8_t before[MAX_GRID][MAX_GRID]={{0}};
    for(int row=0;row<grid_size;row++)
        for(int col=0;col<grid_size;col++)
            before[row][col]=(uint8_t)board[row][col];
    board[hint.row][hint.col]=hint.target;
    if(campaign_active) campaign_run.free_hints--;
    cx=hint.col; cy=hint.row;
    error_x=error_y=-1;
    picross::core::picross_history_push((uint8_t *)undo_history, &undo_count,
        HISTORY_LIMIT, (const uint8_t *)before, grid_size, MAX_GRID);
    redo_count=0;
    board_dirty=true;
}
void PicrossGame::record_win(void) {
    picross::core::picross_stats_record_win(&player_stats, grid_size, difficulty,
        elapsed_frames / 60, (uint8_t)(mistakes > 255 ? 255 : mistakes));
}
void PicrossGame::input_game(uint16_t keys) {
    if(keys&KEY_UP){cy=picross::core::picross_move_cursor(cy,grid_size,-1);error_x=error_y=-1;cursor_dirty=true;}
    if(keys&KEY_DOWN){cy=picross::core::picross_move_cursor(cy,grid_size,1);error_x=error_y=-1;cursor_dirty=true;}
    if(keys&KEY_LEFT){cx=picross::core::picross_move_cursor(cx,grid_size,-1);error_x=error_y=-1;cursor_dirty=true;}
    if(keys&KEY_RIGHT){cx=picross::core::picross_move_cursor(cx,grid_size,1);error_x=error_y=-1;cursor_dirty=true;}
    if(keys&KEY_L)undo_move();
    if(keys&KEY_R)redo_move();
    if((keys&(KEY_A|KEY_B)) && !(keys&KEY_SELECT)) {
        uint8_t before[MAX_GRID][MAX_GRID]={{0}};
        for(int row=0;row<grid_size;row++)
            for(int col=0;col<grid_size;col++)
                before[row][col]=(uint8_t)board[row][col];
        picross::core::CellActionResult result = picross::core::picross_apply_cell_action(
            &board[cy][cx], (keys & KEY_A) != 0,
            picross::core::picross_solution_cell(puzzle[cy], grid_size, cx),
            UNKNOWN, MARKED, EMPTY);
        if(result == picross::core::CellActionResult::mistake) {
            mistakes++;
            board_dirty = true;
            error_x=cx;error_y=cy;
            if(campaign_active) {
                bool defeated = false;
                picross::core::picross_campaign_apply_mistakes(&campaign_run, 1, &defeated);
                if(defeated) {
                    campaign_active = false;
                    screen = SCREEN_CAMPAIGN;
                }
            }
        }
        if(result != picross::core::CellActionResult::unchanged) {
            board_dirty = true;
            picross::core::picross_history_push((uint8_t *)undo_history, &undo_count,
                HISTORY_LIMIT, (const uint8_t *)before, grid_size, MAX_GRID);
            redo_count=0;
        }
    }
    if(keys&KEY_START)screen=SCREEN_PAUSE;
    if((keys&KEY_SELECT) && (keys&KEY_B)) {clear_history();reset_board();}
    else if(keys&KEY_SELECT) use_hint();
    mark_completed_lines();
    if(complete()) {
        if(campaign_active) {
            if(picross::core::picross_campaign_complete_floor(&campaign_profile, &campaign_run,
                grid_size, difficulty, &campaign_reward)) {
                record_win();
                screen = SCREEN_WIN;
            }
        } else {
            record_win();
            screen=SCREEN_WIN;
        }
    }
    if(board_dirty) { cursor_dirty = true; }
    save();
}
void PicrossGame::draw_game_updates(void) {
    if(board_dirty) {
        draw_clues();
        draw_board();
        rect(7, 128, 26, 7, 0x4A52);
        number(8, 129, progress_percent(), GREEN);
        rect(200, 105, 24, 7, 0x2D2A);
        number(202, 106, mistakes, GOLD);
    } else if(cursor_dirty) {
        draw_clues();
        picross::butano::move_cursor(GRID_X, GRID_Y, BOARD_PIXELS, grid_size, cx, cy);
    }
    board_dirty = false;
    cursor_dirty = false;
}
void PicrossGame::run() {
    bool redraw = true;
    bool update_game = false;
    picross::butano::init();
    picross::core::picross_campaign_profile_reset(&campaign_profile);
    picross::save::read(save_data);
    load();
    load_campaign();
    if(!picross::core::picross_stats_decode(save_data.stats, sizeof(save_data.stats), &player_stats))
        picross::core::picross_stats_reset(&player_stats);
    prepare_puzzle();

    while(1) {
        if(screen==SCREEN_PLAY) ++elapsed_frames;
        uint16_t keys=picross::butano::keys_down();
        Screen previous_screen=screen;
        update_game = false;

        switch(screen) {
        case SCREEN_TITLE:
            if(keys&KEY_UP)menu_index=(menu_index+6)%7;
            if(keys&KEY_DOWN)menu_index=(menu_index+1)%7;
            if(keys&KEY_A) {
                switch(menu_index) {
                case 0:
                    elapsed_frames=0;
                    clear_history();
                    grid_size=grid_sizes[size_index];
                    prepare_puzzle();
                    reset_board();
                    screen=SCREEN_PLAY;
                    break;
                case 1:
                    if(saved) {
                        elapsed_frames=0;
                        clear_history();
                        load();
                        prepare_puzzle();
                        screen=SCREEN_PLAY;
                    }
                    break;
                case 2: screen=SCREEN_CAMPAIGN; break;
                case 3: screen=SCREEN_STATS; break;
                case 4: screen=SCREEN_RULES; break;
                case 5: screen=SCREEN_OPTIONS; break;
                case 6: screen=SCREEN_CREDITS; break;
                default: break;
                }
            }
            if(keys&KEY_START) {
                elapsed_frames=0;
                menu_index=0;
                clear_history();
                grid_size=grid_sizes[size_index];
                prepare_puzzle();
                reset_board();
                screen=SCREEN_PLAY;
            }
            if(keys)redraw=true;
            break;
        case SCREEN_PLAY:
            if(keys) {
                input_game(keys);
                update_game = true;
            }
            break;
        case SCREEN_OPTIONS:
            if(keys&KEY_LEFT)size_index=(size_index+3)%4;
            if(keys&KEY_RIGHT)size_index=(size_index+1)%4;
            if(keys&KEY_UP) difficulty=static_cast<picross::core::Difficulty>((static_cast<uint8_t>(difficulty)+2)%3);
            if(keys&KEY_DOWN) difficulty=static_cast<picross::core::Difficulty>((static_cast<uint8_t>(difficulty)+1)%3);
            if(keys&(KEY_LEFT|KEY_RIGHT|KEY_UP|KEY_DOWN)) {
                grid_size=grid_sizes[size_index];
                prepare_puzzle();
            }
            if(keys&KEY_B)screen=SCREEN_TITLE;
            if(keys)redraw=true;
            break;
        case SCREEN_CREDITS:
            if(keys&KEY_B)screen=SCREEN_TITLE;
            if(keys)redraw=true;
            break;
        case SCREEN_STATS:
        case SCREEN_RULES:
            if(keys&KEY_B)screen=SCREEN_TITLE;
            if(keys)redraw=true;
            break;
        case SCREEN_CAMPAIGN:
            if(keys&KEY_LEFT || keys&KEY_RIGHT) {
                int selected = static_cast<int>(campaign_profile.selected_class);
                selected = (selected + ((keys&KEY_RIGHT) ? 1 : 2)) % 3;
                if(picross::core::picross_campaign_select_class(&campaign_profile, campaign_active,
                    static_cast<picross::core::CampaignClass>(selected))) save();
                redraw = true;
            }
            if(keys&KEY_A) {
                if(campaign_active) {
                    if(campaign_run.between_floors) start_campaign_floor();
                    else screen = SCREEN_PLAY;
                } else if(picross::core::picross_campaign_start(&campaign_profile, &campaign_run)) {
                    campaign_active = true;
                    start_campaign_floor();
                    save();
                }
                redraw = true;
            }
            if(keys&KEY_B) { screen=SCREEN_TITLE; save(); }
            if(keys)redraw=true;
            break;
        case SCREEN_PAUSE:
            if(keys&KEY_START)screen=SCREEN_PLAY;
            if(keys&KEY_B)screen=SCREEN_TITLE;
            break;
        case SCREEN_WIN:
            if(keys&(KEY_START|KEY_A))next_puzzle();
            if(keys&KEY_B)screen=SCREEN_TITLE;
            break;
        }

        if(screen!=previous_screen)redraw=true;
        if(update_game && screen==SCREEN_PLAY && !redraw) draw_game_updates();
        if(redraw) {
            switch(screen) {
            case SCREEN_TITLE: draw_title(); break;
            case SCREEN_OPTIONS: draw_options(); break;
            case SCREEN_CREDITS: draw_credits(); break;
            case SCREEN_CAMPAIGN: draw_campaign(); break;
            case SCREEN_STATS: draw_stats(); break;
            case SCREEN_RULES: draw_rules(); break;
            case SCREEN_PLAY:
                if(previous_screen==SCREEN_TITLE)clear(BG);
                draw_game();
                break;
            case SCREEN_PAUSE: draw_overlay("PAUSED","START RESUME"); break;
            case SCREEN_WIN:
                draw_overlay(campaign_active ? "FLOOR CLEARED" : "WELL DONE",
                    campaign_active ? "A DESCEND  B MENU" : "START NEXT FLOOR");
                if(campaign_active) {
                    number(105, 100, campaign_reward.gold, GOLD);
                    text(132, 100, "GOLD", TEXT, 1);
                }
                break;
            default: break;
            }
            redraw=false;
        }
        picross::butano::update();
    }
}
