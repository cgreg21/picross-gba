#include "test_common.h"

void test_apply_cell_action(void) {
    uint8_t cell = 0;
    assert(picross::core::picross_apply_cell_action(&cell, true, true, 0, 1, 2)
           == picross::core::CellActionResult::changed);
    assert(cell == 1);
    assert(picross::core::picross_apply_cell_action(&cell, true, false, 0, 1, 2)
           == picross::core::CellActionResult::unchanged);
    assert(cell == 1);

    cell = 0;
    assert(picross::core::picross_apply_cell_action(&cell, true, false, 0, 1, 2)
           == picross::core::CellActionResult::mistake);
    assert(cell == 2);

    cell = 1;
    assert(picross::core::picross_apply_cell_action(&cell, false, true, 0, 1, 2)
           == picross::core::CellActionResult::unchanged);
    assert(cell == 1);
    cell = 0;
    assert(picross::core::picross_apply_cell_action(&cell, false, true, 0, 1, 2)
           == picross::core::CellActionResult::changed);
    assert(cell == 2);
    assert(picross::core::picross_apply_cell_action(&cell, false, true, 0, 1, 2)
           == picross::core::CellActionResult::changed);
    assert(cell == 0);
    assert(picross::core::picross_apply_cell_action(NULL, true, true, 0, 1, 2)
           == picross::core::CellActionResult::unchanged);
}

void test_board_reset(void) {
    uint8_t board[3][PICROSS_MAX_SIZE];
    for (uint8_t row = 0; row < 3; row++)
        for (uint8_t col = 0; col < PICROSS_MAX_SIZE; col++)
            board[row][col] = 9;

    picross::core::picross_board_reset(&board[0][0], 2, PICROSS_MAX_SIZE, 0);
    for (uint8_t row = 0; row < 2; row++) {
        for (uint8_t col = 0; col < 2; col++) assert(board[row][col] == 0);
        for (uint8_t col = 2; col < PICROSS_MAX_SIZE; col++) assert(board[row][col] == 9);
    }
    assert(board[2][0] == 9);
    picross::core::picross_board_reset(NULL, 2, PICROSS_MAX_SIZE, 0);
    picross::core::picross_board_reset(&board[0][0], 2, 1, 0);
}

void test_history_clear(void) {
    uint8_t undo_count = 4, redo_count = 7;
    picross::core::picross_history_clear(&undo_count, &redo_count);
    assert(undo_count == 0 && redo_count == 0);
    picross::core::picross_history_clear(NULL, &redo_count);
    assert(redo_count == 0);
}

void test_history(void) {
    uint8_t history[2][PICROSS_MAX_SIZE][PICROSS_MAX_SIZE] = {{{0}}};
    uint8_t count = 0;
    uint8_t board[2][PICROSS_MAX_SIZE] = {{1, 2}, {3, 4}};

    assert(picross::core::picross_history_push(&history[0][0][0], &count, 2,
        &board[0][0], 2, PICROSS_MAX_SIZE));
    board[0][0] = 9;
    assert(picross::core::picross_history_push(&history[0][0][0], &count, 2,
        &board[0][0], 2, PICROSS_MAX_SIZE));
    board[0][0] = 8;
    assert(picross::core::picross_history_push(&history[0][0][0], &count, 2,
        &board[0][0], 2, PICROSS_MAX_SIZE));
    assert(count == 2);
    assert(picross::core::picross_history_pop(&history[0][0][0], &count, 2,
        &board[0][0], 2, PICROSS_MAX_SIZE));
    assert(board[0][0] == 8);
    assert(picross::core::picross_history_pop(&history[0][0][0], &count, 2,
        &board[0][0], 2, PICROSS_MAX_SIZE));
    assert(board[0][0] == 9);
    assert(!picross::core::picross_history_pop(&history[0][0][0], &count, 2,
        &board[0][0], 2, PICROSS_MAX_SIZE));
    assert(!picross::core::picross_history_push(NULL, &count, 2,
        &board[0][0], 2, PICROSS_MAX_SIZE));
}

void test_move_cursor(void) {
    using picross::core::picross_move_cursor;
    assert(picross_move_cursor(0, 5, -1) == 4);
    assert(picross_move_cursor(4, 5, 1) == 0);
    assert(picross_move_cursor(2, 5, -1) == 1);
    assert(picross_move_cursor(2, 5, 1) == 3);
    assert(picross_move_cursor(0, 1, -1) == 0);
    assert(picross_move_cursor(0, 0, 1) == 0);
    assert(picross_move_cursor(5, 5, 1) == 0);
}

void test_solution_cell(void) {
    const uint32_t row = 0x11u;
    assert(picross::core::picross_solution_cell(row, 5, 0));
    assert(!picross::core::picross_solution_cell(row, 5, 1));
    assert(!picross::core::picross_solution_cell(row, 5, 3));
    assert(picross::core::picross_solution_cell(row, 5, 4));
    assert(!picross::core::picross_solution_cell(row, 0, 0));
    assert(!picross::core::picross_solution_cell(row, 5, 5));
    assert(!picross::core::picross_solution_cell(row, 21, 0));
}

void test_board_line_bits(void) {
    uint8_t board[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE] = {{0}};
    board[1][0] = 1;
    board[1][2] = 1;
    board[1][4] = 1;
    board[0][3] = 1;
    board[2][3] = 1;
    assert(picross::core::picross_board_row_bits(&board[0][0], 5, PICROSS_MAX_SIZE, 1, 1) == 0x15u);
    assert(picross::core::picross_board_column_bits(&board[0][0], 5, PICROSS_MAX_SIZE, 3, 1) == 0x14u);
    assert(picross::core::picross_board_row_bits(NULL, 5, PICROSS_MAX_SIZE, 0, 1) == 0);
    assert(picross::core::picross_board_column_bits(&board[0][0], 5, 4, 0, 1) == 0);
}

void test_board_progress_percent(void) {
    uint8_t board[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE] = {{0}};
    assert(picross::core::picross_board_progress_percent(&board[0][0], 2,
        PICROSS_MAX_SIZE, 0) == 0);
    board[0][0] = 1;
    board[0][1] = 2;
    assert(picross::core::picross_board_progress_percent(&board[0][0], 2,
        PICROSS_MAX_SIZE, 0) == 50);
    board[1][0] = 1;
    board[1][1] = 1;
    assert(picross::core::picross_board_progress_percent(&board[0][0], 2,
        PICROSS_MAX_SIZE, 0) == 100);
    assert(picross::core::picross_board_progress_percent(NULL, 2,
        PICROSS_MAX_SIZE, 0) == 0);
    assert(picross::core::picross_board_progress_percent(&board[0][0], 2, 1, 0) == 0);
}

void test_board_complete(void) {
    uint8_t board[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE] = {{0}};
    uint8_t row_counts[PICROSS_MAX_SIZE] = {1, 1, 1};
    uint8_t col_counts[PICROSS_MAX_SIZE] = {1, 1, 1};
    uint8_t row_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE] = {{0}};
    uint8_t col_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE] = {{0}};

    row_clues[0][0] = 3;
    for (int i = 0; i < 3; i++) {
        row_clues[i][0] = i == 0 ? 3 : 0;
        col_clues[i][0] = 1;
        board[0][i] = 1;
    }
    for (int row = 1; row < 3; row++)
        for (int col = 0; col < 3; col++) board[row][col] = 2;

    assert(picross::core::picross_board_complete(&board[0][0], 3, PICROSS_MAX_SIZE, 1,
        row_counts, row_clues, col_counts, col_clues));
    board[0][0] = 2;
    assert(!picross::core::picross_board_complete(&board[0][0], 3, PICROSS_MAX_SIZE, 1,
        row_counts, row_clues, col_counts, col_clues));
    assert(!picross::core::picross_board_complete(NULL, 3, PICROSS_MAX_SIZE, 1,
        row_counts, row_clues, col_counts, col_clues));
}

void test_mark_completed_lines(void) {
    uint8_t board[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE] = {{0}};
    uint8_t row_counts[PICROSS_MAX_SIZE] = {1, 1, 1};
    uint8_t col_counts[PICROSS_MAX_SIZE] = {1, 1, 1};
    uint8_t row_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE] = {{0}};
    uint8_t col_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE] = {{0}};

    row_clues[0][0] = 3;
    row_clues[1][0] = 0;
    row_clues[2][0] = 0;
    for (int col = 0; col < 3; col++) col_clues[col][0] = 1;
    for (int col = 0; col < 3; col++) board[0][col] = 1;

    picross::core::picross_mark_completed_lines(
        &board[0][0], 3, PICROSS_MAX_SIZE, 0, 1, 2,
        row_counts, row_clues, col_counts, col_clues);

    for (int col = 0; col < 3; col++) assert(board[0][col] == 1);
    for (int row = 1; row < 3; row++)
        for (int col = 0; col < 3; col++) assert(board[row][col] == 2);
}

void test_mark_completed_lines_rejects_invalid_input(void) {
    picross::core::picross_mark_completed_lines(NULL, 3, PICROSS_MAX_SIZE,
        0, 1, 2, NULL, NULL, NULL, NULL);
}
