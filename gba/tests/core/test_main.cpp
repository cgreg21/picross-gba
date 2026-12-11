#include "test_common.h"

int main(void) {
    test_player_stats();
    test_save_round_trip();
    test_save_rejects_invalid_data();
    test_history();
    test_history_clear();
    test_board_reset();
    test_line_clue_status();
    test_move_cursor();
    test_solution_cell();
    test_apply_cell_action();
    test_board_line_bits();
    test_board_complete();
    test_board_progress_percent();
    test_mark_completed_lines();
    test_mark_completed_lines_rejects_invalid_input();
    test_compute_clues();
    test_line_matches();
    test_forced_middle_cell();
    test_propagate_known_cell();
    test_empty_line();
    test_invalid_line();
    test_reject_invalid_solver_inputs();
    test_exhaustive_line_solver();
    test_extract_clues();
    test_solve_grid();
    test_exhaustive_grid_solver();
    test_reject_contradictory_grid();
    test_prepare_puzzle();
    test_smart_hint();
    test_puzzle_seed();
    test_campaign();
    test_campaign_floor_config();
    puts("Picross core tests passed.");
    return 0;
}
