#ifndef PICROSS_GAME_H
#define PICROSS_GAME_H

#include <stdint.h>
#include "picross.h"
#include "picross_audio.h"
#include "picross_save.h"
#include "picross_ui.h"

// Whole game state. One instance lives in EWRAM (see main.cpp); the member
// functions are split by topic under game/run, game/persist, game/play and
// game/screens.
class PicrossGame
{
public:
    void run();

private:
    static constexpr int MAX = PICROSS_MAX_SIZE;
    static constexpr int HISTORY = 16;

    enum Cell : uint8_t { UNKNOWN, MARKED, EMPTY };
    enum Screen : uint8_t { TITLE, OPTIONS, STATS, RULES, CREDITS, HUB, SHOP, PLAY, PAUSE, WIN, CLEARED, DEFEAT };
    enum Mode : uint8_t { FREE, RUN };
    enum Stroke : uint8_t { STROKE_NONE, STROKE_FILL, STROKE_CROSS, STROKE_UNCROSS };
    enum Prestart : uint8_t { PRESTART_NONE, PRESTART_CHOICE, PRESTART_REVEAL };

    struct Layout
    {
        int16_t grid_x;     // left grid line
        int16_t grid_y;     // top grid line
        int16_t clue_w;     // row clue area, left of the grid
        int16_t clue_h;     // column clue area, above the grid
        uint8_t cell;       // cell pitch (interior + one line)
        uint8_t frame;      // wooden frame thickness around the block
        uint8_t preview;    // preview pixel size, 0 when hidden
        uint8_t gap;        // space between row clue numbers
        uint8_t step;       // vertical step between column clue numbers
        uint8_t margin;     // space between the clues and the grid
        bool scrolled;      // tall block shifted up to show the last rows
        int16_t overflow;   // block height beyond the screen, 0 when it fits
        picross::ui::NumberFont font;
    };

    // Saved profile
    picross::save::Data save_data{};
    picross::core::PlayerStats stats{};
    picross::core::CampaignProfile profile{};
    picross::core::CampaignRun expedition{};
    bool expedition_active = false;
    uint32_t nonce = 0;
    uint8_t option_size = 0;
    uint8_t option_difficulty = 0;
    uint8_t audio_mute = 0;     // AUDIO_MUTE_* bits

    // Current puzzle
    Mode mode = FREE;
    bool puzzle_active = false;
    uint8_t grid_size = 5;
    picross::core::Difficulty difficulty = picross::core::Difficulty::easy;
    uint8_t puzzle_index = 0;   // free play puzzle index or expedition floor
    uint32_t solution[MAX]{};
    uint8_t row_counts[MAX]{};
    uint8_t col_counts[MAX]{};
    uint8_t row_clues[MAX][MAX]{};
    uint8_t col_clues[MAX][MAX]{};
    uint8_t board[MAX][MAX]{};
    uint32_t errors[MAX]{};     // wrong fills, one bit per column
    uint8_t mistakes = 0;
    uint8_t hints = 0;
    uint32_t frames = 0;
    uint8_t cursor_x = 0;
    uint8_t cursor_y = 0;
    uint8_t undo_stack[HISTORY][MAX][MAX]{};
    uint8_t redo_stack[HISTORY][MAX][MAX]{};
    uint8_t undo_count = 0;
    uint8_t redo_count = 0;
    Stroke stroke = STROKE_NONE;
    uint16_t stroke_key = 0;
    bool stroke_pushed = false;
    bool defeated = false;

    // Start help (play/picross_game_prestart.cpp): one row and one column
    // revealed before a fresh puzzle, as in the web version.
    Prestart prestart = PRESTART_NONE;
    uint8_t reveal_row = 0;
    uint8_t reveal_col = 0;
    uint8_t reveal_index = 0;

    // Board view cache
    Layout layout{};
    uint8_t drawn[MAX][MAX]{};
    uint8_t drawn_x = 0;
    uint8_t drawn_y = 0;
    uint16_t drawn_seconds = 0;

    // Results shown by the overlays
    uint16_t result_seconds = 0;
    bool result_best = false;
    picross::core::CampaignReward reward{};

    // Screens and input
    Screen screen = TITLE;
    uint8_t selection = 0;
    uint8_t page = 0;
    bool confirm = false;
    const char* message = nullptr;
    uint16_t held = 0;
    uint16_t pressed = 0;
    uint16_t moves = 0;
    uint16_t repeat = 0;
    uint16_t screen_ticks = 0;  // frames since the current screen was shown
    uint32_t ticks = 0;
    bool sounded = false;       // a sound effect was played this frame

    // run/picross_game_run.cpp
    void read_input();
    void show(Screen next);
    void redraw();
    int navigate(int count);
    void forging_notice();

    // run/picross_game_sound.cpp
    void sfx(picross::audio::Sound sound);
    void menu_sound(Screen before, uint8_t old_selection, uint8_t old_page);
    void apply_audio();

    // persist/picross_game_persist.cpp
    void load_all();
    void save();
    bool slot_valid(Mode slot_mode, uint8_t* index) const;
    void clear_slot(Mode slot_mode);
    void queue_next_free();
    void erase_all();
    void load_campaign();
    void store_campaign();
    void load_extra();
    void store_extra();
    bool load_slot();
    void store_slot();

    // play/picross_game_puzzle.cpp
    void start_free(bool resume);
    void start_floor(bool resume);
    void begin_puzzle(uint32_t seed, bool fresh);
    void reset_board(bool counters);
    void restart_puzzle();
    uint32_t elapsed_seconds() const;

    // play/picross_game_actions.cpp
    void begin_stroke(uint16_t key);
    void apply_stroke();
    void push_undo();
    void step_history(bool forward);
    void use_hint();
    void after_change();
    void finish_free();
    void finish_floor();
    void lose_expedition();

    // play/picross_game_layout.cpp
    void compute_layout();
    bool scroll_wanted() const;
    int row_clue_width(int row) const;
    int col_clue_height(int col) const;
    void draw_clues();
    void draw_row_clues(int row);
    void draw_col_clues(int col);

    // play/picross_game_board_view.cpp
    void draw_board();
    void refresh_board(bool changed);
    uint8_t cell_key(int row, int col) const;
    void draw_cell(int row, int col, uint8_t key);
    void draw_cursor(int row, int col, bool visible);
    void draw_preview();

    // play/picross_game_hud.cpp
    void draw_hud();
    void draw_hud_values();
    void draw_timer();

    // play/picross_game_play_screen.cpp
    void draw_play();
    void input_play();
    void move_cursor();

    // play/picross_game_prestart.cpp
    void draw_prestart();
    void draw_prestart_button(int index);
    void input_prestart();
    void start_reveal();
    void reveal_next();

    // screens/*.cpp
    void draw_frame(const char* title);
    void draw_title();
    void draw_title_button(int index);
    void input_title();
    void draw_options();
    void draw_option_row(int index);
    void input_options();
    void draw_stats();
    void draw_rules();
    void draw_credits();
    void input_info();
    int hub_actions(uint8_t* actions) const;
    void draw_hub();
    void draw_hub_info();
    void draw_hub_button(int index);
    void input_hub();
    void draw_shop();
    void draw_shop_row(int index);
    void draw_shop_details();
    void input_shop();
    void shop_buy();
    void draw_pause();
    void draw_pause_button(int index);
    void input_pause();
    void draw_result();
    void input_result();
};

#endif
