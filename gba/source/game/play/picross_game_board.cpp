#include <stdint.h>
#include <stdbool.h>
#include "picross_game.h"
#include "picross_butano.h"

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
bool PicrossGame::complete(void) {
    return picross::core::picross_board_complete(
        (const uint8_t *)board, grid_size, MAX_GRID, MARKED,
        row_counts, row_clues, col_counts, col_clues);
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
