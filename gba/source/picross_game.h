#ifndef PICROSS_GAME_H
#define PICROSS_GAME_H

#include <stdint.h>
#include "picross_save.h"
#include "picross.h"
#include "picross_butano.h"

#define MAX_GRID PICROSS_MAX_SIZE
#define HISTORY_LIMIT 16

class PicrossGame {
public:
    void run();

private:
    typedef uint8_t Cell;
    enum { UNKNOWN, MARKED, EMPTY };
    enum Screen { SCREEN_TITLE, SCREEN_PLAY, SCREEN_PAUSE, SCREEN_WIN, SCREEN_OPTIONS, SCREEN_CREDITS, SCREEN_CAMPAIGN, SCREEN_STATS, SCREEN_RULES };

    picross::save::Data save_data{};
    const uint8_t grid_sizes[4] = {5, 10, 15, 20};
    uint8_t size_index = 1;
    uint8_t menu_index = 0;
    uint8_t grid_size = 10;
    picross::core::Difficulty difficulty = picross::core::Difficulty::medium;
    uint32_t puzzle[MAX_GRID]{};
    Cell board[MAX_GRID][MAX_GRID]{};
    uint8_t row_counts[PICROSS_MAX_SIZE]{};
    uint8_t col_counts[PICROSS_MAX_SIZE]{};
    uint8_t row_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE]{};
    uint8_t col_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE]{};
    Screen screen = SCREEN_TITLE;
    int cx = 0, cy = 0, mistakes = 0, completed = 0;
    uint32_t elapsed_frames = 0;
    bool saved = false;
    picross::core::CampaignProfile campaign_profile{};
    picross::core::CampaignRun campaign_run{};
    picross::core::CampaignReward campaign_reward{};
    picross::core::PlayerStats player_stats{};
    bool campaign_active = false;
    bool board_dirty = false;
    bool cursor_dirty = false;
    int error_x = -1, error_y = -1;
    uint8_t undo_history[HISTORY_LIMIT][MAX_GRID][MAX_GRID]{};
    uint8_t redo_history[HISTORY_LIMIT][MAX_GRID][MAX_GRID]{};
    uint8_t undo_count = 0, redo_count = 0;

    void clear_history();
    void undo_move();
    void redo_move();
    void clear(uint16_t color);
    void rect(int x, int y, int w, int h, uint16_t color);
    void frame(int x, int y, int w, int h, uint16_t color);
    void text(int x, int y, const char *value, uint16_t color, int scale);
    void number(int x, int y, int value, uint16_t color);
    uint32_t player_row(int row);
    uint32_t player_column(int col);
    int progress_percent();
    int cell_size();
    void draw_clues();
    void draw_panel(int x, int y, int width, int height,
                    picross::butano::PanelStyle style, int border);
    void draw_banner(int x, int y);
    void draw_board();
    void draw_game();
    void draw_title();
    void draw_options();
    void draw_credits();
    void draw_campaign();
    void draw_stats();
    void draw_rules();
    void use_hint();
    void record_win();
    void draw_overlay(const char *heading, const char *hint);
    bool complete();
    void save();
    void load();
    void save_campaign();
    void load_campaign();
    void reset_board();
    void prepare_puzzle();
    void next_puzzle();
    void start_campaign_floor();
    void mark_completed_lines();
    void input_game(uint16_t keys);
    void draw_game_updates();
};

#endif
