#ifndef PICROSS_TEST_COMMON_H
#define PICROSS_TEST_COMMON_H

#include "picross.h"

#include <assert.h>
#include <stdio.h>

void test_apply_cell_action(void);
void test_history_clear(void);
void test_history(void);
void test_board_reset(void);
void test_move_cursor(void);
void test_solution_cell(void);
void test_board_line_bits(void);
void test_board_progress_percent(void);
void test_board_complete(void);
void test_mark_completed_lines(void);
void test_mark_completed_lines_rejects_invalid_input(void);

void test_save_round_trip(void);
void test_save_rejects_invalid_data(void);

void test_line_clue_status(void);
void test_compute_clues(void);
void test_line_matches(void);
void test_forced_middle_cell(void);
void test_propagate_known_cell(void);
void test_empty_line(void);
void test_invalid_line(void);
void test_reject_invalid_solver_inputs(void);
void test_exhaustive_line_solver(void);

void test_extract_clues(void);
void test_solve_grid(void);
void test_exhaustive_grid_solver(void);
void test_reject_contradictory_grid(void);

void test_prepare_puzzle(void);
void test_smart_hint(void);
void test_puzzle_seed(void);

void test_campaign(void);
void test_campaign_floor_config(void);
void test_player_stats(void);

#endif
