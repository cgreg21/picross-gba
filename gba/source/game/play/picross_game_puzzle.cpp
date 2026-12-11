#include <string.h>
#include "picross_game.h"

namespace core = picross::core;

namespace {

constexpr uint8_t GRID_SIZES[4] = {5, 10, 15, 20};
constexpr uint32_t MAX_SECONDS = 99 * 60 + 59;

}

uint32_t PicrossGame::elapsed_seconds() const
{
    uint32_t seconds = frames / 60;
    return seconds < MAX_SECONDS ? seconds : MAX_SECONDS;
}

void PicrossGame::start_free(bool resume)
{
    mode = FREE;
    uint8_t index = 0;
    bool valid = slot_valid(FREE, &index);
    bool resumed = resume && valid && load_slot();
    if(! resumed)
    {
        puzzle_index = valid ? static_cast<uint8_t>(index + 1) : 0;
        grid_size = GRID_SIZES[option_size];
        difficulty = static_cast<core::Difficulty>(option_difficulty);
        reset_board(true);
    }

    begin_puzzle(core::picross_puzzle_seed(puzzle_index, grid_size, difficulty), ! resumed);
}

void PicrossGame::start_floor(bool resume)
{
    mode = RUN;
    expedition.between_floors = false;

    uint8_t floor_size = 5;
    core::Difficulty floor_difficulty = core::Difficulty::easy;
    core::picross_campaign_floor_config(expedition.floor, &floor_size, &floor_difficulty);

    uint8_t index = 0;
    bool resumed = resume && slot_valid(RUN, &index) && index == expedition.floor && load_slot() &&
            grid_size == floor_size && difficulty == floor_difficulty;
    if(! resumed)
    {
        puzzle_index = expedition.floor;
        grid_size = floor_size;
        difficulty = floor_difficulty;
        reset_board(true);
    }

    begin_puzzle(core::picross_campaign_seed(nonce, expedition.floor, grid_size, difficulty), ! resumed);
}

void PicrossGame::begin_puzzle(uint32_t seed, bool fresh)
{
    if(grid_size >= 15)
    {
        forging_notice();
    }
    else
    {
        picross::audio::hush();
    }

    core::picross_prepare_puzzle(grid_size, seed, difficulty, solution, row_counts, row_clues, col_counts,
            col_clues);
    memset(errors, 0, sizeof(errors));
    core::picross_history_clear(&undo_count, &redo_count);
    stroke = STROKE_NONE;
    defeated = false;
    puzzle_active = true;

    // Lines without any filled cell ("0" clues) start crossed out.
    core::picross_mark_completed_lines(&board[0][0], grid_size, MAX, UNKNOWN, MARKED, EMPTY, row_counts,
            row_clues, col_counts, col_clues);
    prestart = fresh ? PRESTART_CHOICE : PRESTART_NONE;
    save();
    show(PLAY);
}

void PicrossGame::reset_board(bool counters)
{
    memset(board, UNKNOWN, sizeof(board));
    memset(errors, 0, sizeof(errors));
    core::picross_history_clear(&undo_count, &redo_count);
    stroke = STROKE_NONE;

    if(counters)
    {
        mistakes = 0;
        hints = 0;
        frames = 0;
        cursor_x = 0;
        cursor_y = 0;
    }
}

void PicrossGame::restart_puzzle()
{
    // Mistakes, hints and the timer are kept: restarting is not a free pass.
    reset_board(false);
    core::picross_mark_completed_lines(&board[0][0], grid_size, MAX, UNKNOWN, MARKED, EMPTY, row_counts,
            row_clues, col_counts, col_clues);
    prestart = PRESTART_CHOICE;
    save();
    show(PLAY);
}
