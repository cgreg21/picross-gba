#include "picross.h"

#include <assert.h>
#include <stdio.h>


static void test_apply_cell_action(void) {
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
           == picross::core::CellActionResult::changed);
    assert(cell == 2);
    assert(picross::core::picross_apply_cell_action(&cell, false, true, 0, 1, 2)
           == picross::core::CellActionResult::unchanged);
    assert(picross::core::picross_apply_cell_action(NULL, true, true, 0, 1, 2)
           == picross::core::CellActionResult::unchanged);
}

static void test_save_round_trip(void) {
    uint8_t data[PICROSS_SAVE_DATA_SIZE] = {0};
    uint8_t board[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE] = {{0}};
    uint8_t restored[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE] = {{0}};
    uint8_t completed = 0, mistakes = 0, size = 0, difficulty = 0;

    board[0][0] = 1;
    board[0][1] = 2;
    board[4][4] = 1;
    assert(picross::core::picross_save_encode(data, sizeof(data), 7, 3, 5, 2,
        &board[0][0], PICROSS_MAX_SIZE));
    assert(data[0] == PICROSS_SAVE_MAGIC);
    assert(picross::core::picross_save_decode(data, sizeof(data), &completed,
        &mistakes, &size, &difficulty, &restored[0][0], PICROSS_MAX_SIZE));
    assert(completed == 7 && mistakes == 3 && size == 5 && difficulty == 2);
    for (uint8_t row = 0; row < size; row++)
        for (uint8_t col = 0; col < size; col++)
            assert(board[row][col] == restored[row][col]);
}

static void test_save_rejects_invalid_data(void) {
    uint8_t data[PICROSS_SAVE_DATA_SIZE] = {0};
    uint8_t board[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE] = {{0}};
    uint8_t completed = 0, mistakes = 0, size = 0, difficulty = 0;
    assert(!picross::core::picross_save_encode(data, sizeof(data), 0, 0, 7, 0,
        &board[0][0], PICROSS_MAX_SIZE));
    assert(!picross::core::picross_save_encode(data, sizeof(data) - 1, 0, 0, 5, 0,
        &board[0][0], PICROSS_MAX_SIZE));
    assert(!picross::core::picross_save_decode(data, sizeof(data), &completed,
        &mistakes, &size, &difficulty, &board[0][0], PICROSS_MAX_SIZE));
    data[0] = PICROSS_SAVE_MAGIC;
    data[3] = 7;
    assert(!picross::core::picross_save_decode(data, sizeof(data), &completed,
        &mistakes, &size, &difficulty, &board[0][0], PICROSS_MAX_SIZE));
    data[3] = 5;
    data[4] = 3;
    assert(!picross::core::picross_save_decode(data, sizeof(data), &completed,
        &mistakes, &size, &difficulty, &board[0][0], PICROSS_MAX_SIZE));
}

static void test_board_reset(void) {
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

static void test_history_clear(void) {
    uint8_t undo_count = 4, redo_count = 7;
    picross::core::picross_history_clear(&undo_count, &redo_count);
    assert(undo_count == 0 && redo_count == 0);
    picross::core::picross_history_clear(NULL, &redo_count);
    assert(redo_count == 0);
}

static void test_history(void) {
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

static void test_line_clue_status(void) {
    const uint8_t clues[] = {2, 1};
    uint8_t completed[3] = {0};
    bool line_complete = false;
    const uint8_t front[] = {1, 1, 2, 0, 0};
    assert(picross::core::picross_line_clue_status(front, 5, clues, 2, 1, 0,
        2, completed, &line_complete));
    assert(completed[0] == 1 && completed[1] == 0 && !line_complete);

    const uint8_t back[] = {0, 0, 2, 1, 1};
    const uint8_t back_clues[] = {1, 2};
    assert(picross::core::picross_line_clue_status(back, 5, back_clues, 2, 1, 0, 2,
        completed, &line_complete));
    assert(completed[0] == 0 && completed[1] == 1 && !line_complete);

    const uint8_t solved[] = {1, 1, 2, 1, 2};
    assert(picross::core::picross_line_clue_status(solved, 5, clues, 2, 1, 0, 2,
        completed, &line_complete));
    assert(completed[0] == 1 && completed[1] == 1 && line_complete);

    const uint8_t empty_clue[] = {0};
    const uint8_t crossed[] = {2, 2, 2};
    assert(picross::core::picross_line_clue_status(crossed, 3, empty_clue, 1, 1, 0, 2,
        completed, &line_complete));
    assert(completed[0] == 1 && line_complete);
    assert(!picross::core::picross_line_clue_status(NULL, 5, clues, 2, 1, 0, 2,
        completed, &line_complete));
}

static void test_move_cursor(void) {
    using picross::core::picross_move_cursor;
    assert(picross_move_cursor(0, 5, -1) == 4);
    assert(picross_move_cursor(4, 5, 1) == 0);
    assert(picross_move_cursor(2, 5, -1) == 1);
    assert(picross_move_cursor(2, 5, 1) == 3);
    assert(picross_move_cursor(0, 1, -1) == 0);
    assert(picross_move_cursor(0, 0, 1) == 0);
    assert(picross_move_cursor(5, 5, 1) == 0);
}

static void test_solution_cell(void) {
    const uint32_t row = 0x11u;
    assert(picross::core::picross_solution_cell(row, 5, 0));
    assert(!picross::core::picross_solution_cell(row, 5, 1));
    assert(!picross::core::picross_solution_cell(row, 5, 3));
    assert(picross::core::picross_solution_cell(row, 5, 4));
    assert(!picross::core::picross_solution_cell(row, 0, 0));
    assert(!picross::core::picross_solution_cell(row, 5, 5));
    assert(!picross::core::picross_solution_cell(row, 21, 0));
}

static void test_board_line_bits(void) {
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


static void test_board_progress_percent(void) {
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

static void test_board_complete(void) {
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

static void test_mark_completed_lines(void) {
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

static void test_mark_completed_lines_rejects_invalid_input(void) {
    picross::core::picross_mark_completed_lines(NULL, 3, PICROSS_MAX_SIZE,
        0, 1, 2, NULL, NULL, NULL, NULL);
}

static void test_compute_clues(void) {
    uint8_t clues[PICROSS_MAX_SIZE];
    const uint8_t count = picross::core::picross_compute_clues(0x319u, 10, clues);
    assert(count == 3 && clues[0] == 2 && clues[1] == 2 && clues[2] == 1);
}

static void test_line_matches(void) {
    const uint8_t clues[] = {2, 2, 1};
    assert(picross::core::picross_line_matches(0x319u, 10, clues, 3));
    assert(!picross::core::picross_line_matches(0x31Du, 10, clues, 3));
}

static void test_forced_middle_cell(void) {
    const int8_t line[] = {0, 0, 0, 0, 0};
    const uint8_t clues[] = {3};
    int8_t next[PICROSS_MAX_SIZE]; bool changed = false;
    assert(picross::core::picross_solve_line(line, clues, 1, 5, next, &changed));
    assert(changed && next[2] == 1);
    assert(next[0] == 0 && next[1] == 0 && next[3] == 0 && next[4] == 0);
}

static void test_propagate_known_cell(void) {
    const int8_t line[] = {1, 0, 0, 0, 0};
    const uint8_t clues[] = {3};
    const int8_t expected[] = {1, 1, 1, -1, -1};
    int8_t next[PICROSS_MAX_SIZE]; bool changed = false;
    assert(picross::core::picross_solve_line(line, clues, 1, 5, next, &changed));
    assert(changed);
    for (int i = 0; i < 5; i++) assert(next[i] == expected[i]);
}

static void test_empty_line(void) {
    const int8_t line[] = {0, 0, 0, 0, 0};
    const uint8_t clues[] = {0};
    int8_t next[PICROSS_MAX_SIZE]; bool changed = false;
    assert(picross::core::picross_solve_line(line, clues, 1, 5, next, &changed));
    assert(changed);
    for (int i = 0; i < 5; i++) assert(next[i] == -1);
}

static void test_invalid_line(void) {
    const int8_t line[] = {1, 0, 0, 0, 0};
    const uint8_t clues[] = {0};
    int8_t next[PICROSS_MAX_SIZE]; bool changed = false;
    assert(!picross::core::picross_solve_line(line, clues, 1, 5, next, &changed));
}


static void test_reject_invalid_solver_inputs(void) {
    const int8_t line[] = {0, 0, 0, 0, 0};
    const uint8_t too_many_clues[PICROSS_MAX_SIZE + 1] = {1};
    const uint8_t zero_in_sequence[] = {2, 0};
    int8_t next[PICROSS_MAX_SIZE];
    uint8_t computed[PICROSS_MAX_SIZE];
    bool changed = false;

    assert(!picross::core::picross_solve_line(line, too_many_clues, PICROSS_MAX_SIZE + 1,
                               5, next, &changed));
    assert(!picross::core::picross_solve_line(line, zero_in_sequence, 2, 5, next, &changed));
    assert(picross::core::picross_compute_clues(0, 0, computed) == 0);
    assert(!picross::core::picross_line_matches(0, 0, zero_in_sequence, 1));
    assert(picross::core::picross_compute_clues(0, 5, NULL) == 0);
    assert(!picross::core::picross_line_matches(0, 5, NULL, 1));
    assert(!picross::core::picross_solve_line(NULL, zero_in_sequence, 2, 5, next, &changed));
    assert(!picross::core::picross_solve_line(line, NULL, 2, 5, next, &changed));
    assert(!picross::core::picross_solve_line(line, zero_in_sequence, 2, 5, NULL, &changed));
    assert(!picross::core::picross_solve_line(line, zero_in_sequence, 2, 5, next, NULL));
}

static bool brute_line_matches(uint32_t filled, uint8_t size,
                                const uint8_t *clues, uint8_t clue_count) {
    uint8_t actual[PICROSS_MAX_SIZE];
    uint8_t count = picross::core::picross_compute_clues(filled, size, actual);
    if (count != clue_count) return false;
    for (uint8_t i = 0; i < count; i++)
        if (actual[i] != clues[i]) return false;
    return true;
}

static void test_exhaustive_line_solver(void) {
    for (uint8_t size = 1; size <= 6; size++) {
        uint32_t line_states = 1;
        for (uint8_t i = 0; i < size; i++) line_states *= 3;
        uint32_t patterns = 1u << size;

        for (uint32_t target = 0; target < patterns; target++) {
            uint8_t clues[PICROSS_MAX_SIZE];
            uint8_t clue_count = picross::core::picross_compute_clues(target, size, clues);

            for (uint32_t state = 0; state < line_states; state++) {
                int8_t line[PICROSS_MAX_SIZE], next[PICROSS_MAX_SIZE];
                int8_t expected[PICROSS_MAX_SIZE];
                uint32_t encoded = state, solution_count = 0;
                uint32_t filled_count[PICROSS_MAX_SIZE] = {0};
                bool changed = false, expected_changed = false;

                for (uint8_t i = 0; i < size; i++) {
                    uint8_t cell = encoded % 3;
                    encoded /= 3;
                    line[i] = cell == 0 ? 0 : (cell == 1 ? -1 : 1);
                    expected[i] = line[i];
                }

                for (uint32_t candidate = 0; candidate < patterns; candidate++) {
                    bool compatible = true;
                    for (uint8_t i = 0; i < size; i++) {
                        bool filled = (candidate & (1u << (size - 1u - i))) != 0;
                        if ((line[i] == 1 && !filled) || (line[i] == -1 && filled)) {
                            compatible = false;
                            break;
                        }
                    }
                    if (!compatible || !brute_line_matches(candidate, size, clues, clue_count))
                        continue;
                    solution_count++;
                    for (uint8_t i = 0; i < size; i++)
                        if (candidate & (1u << (size - 1u - i))) filled_count[i]++;
                }

                bool solver_ok = picross::core::picross_solve_line(line, clues, clue_count, size, next, &changed);
                if (solver_ok != (solution_count != 0)) {
                    fprintf(stderr, "solver mismatch: size=%u target=%lu state=%lu solutions=%lu clues=",
                            size, (unsigned long)target, (unsigned long)state,
                            (unsigned long)solution_count);
                    for (uint8_t i = 0; i < clue_count; i++) fprintf(stderr, "%u,", clues[i]);
                    fputc('\n', stderr);
                }
                assert(solver_ok == (solution_count != 0));
                if (solution_count == 0) continue;

                for (uint8_t i = 0; i < size; i++) {
                    if (line[i] != 0) continue;
                    if (filled_count[i] == solution_count) expected[i] = 1;
                    else if (filled_count[i] == 0) expected[i] = -1;
                    if (expected[i] != 0) expected_changed = true;
                }
                assert(changed == expected_changed);
                for (uint8_t i = 0; i < size; i++) assert(next[i] == expected[i]);
            }
        }
    }
}

static void test_extract_clues(void) {
    const uint32_t rows[] = {0x1Fu, 0u, 0u, 0u, 0u};
    uint8_t row_counts[PICROSS_MAX_SIZE] = {0}, col_counts[PICROSS_MAX_SIZE] = {0};
    uint8_t row_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE] = {{0}};
    uint8_t col_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE] = {{0}};
    picross::core::picross_extract_clues(rows, 5, row_counts, row_clues, col_counts, col_clues);
    assert(row_counts[0] == 1 && row_clues[0][0] == 5);
    for (int i = 1; i < 5; i++) assert(row_clues[i][0] == 0);
    for (int i = 0; i < 5; i++) assert(col_counts[i] == 1 && col_clues[i][0] == 1);
}

static void test_solve_grid(void) {
    uint8_t row_counts[PICROSS_MAX_SIZE] = {1, 1, 1, 1, 1};
    uint8_t col_counts[PICROSS_MAX_SIZE] = {1, 1, 1, 1, 1};
    uint8_t row_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE] = {{0}};
    uint8_t col_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE] = {{0}};
    int8_t grid[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE];
    uint8_t passes, first_pass_percent; bool solved;
    row_clues[0][0] = 5;
    for (int i = 1; i < 5; i++) row_clues[i][0] = 0;
    for (int i = 0; i < 5; i++) col_clues[i][0] = 1;
    assert(picross::core::picross_solve_grid(5, row_counts, row_clues, col_counts,
                              col_clues, grid, &passes, &first_pass_percent, &solved));
    assert(solved && passes > 0);
    for (int col = 0; col < 5; col++) assert(grid[0][col] == 1);
    for (int row = 1; row < 5; row++)
        for (int col = 0; col < 5; col++) assert(grid[row][col] == -1);
}

static bool brute_grid_matches(uint32_t candidate, uint8_t size,
                                const uint8_t row_counts[PICROSS_MAX_SIZE],
                                const uint8_t row_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE],
                                const uint8_t col_counts[PICROSS_MAX_SIZE],
                                const uint8_t col_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE]) {
    uint32_t rows[PICROSS_MAX_SIZE] = {0};
    for (uint8_t row = 0; row < size; row++) {
        for (uint8_t col = 0; col < size; col++) {
            uint8_t bit = row * size + col;
            if (candidate & (1u << bit))
                rows[row] |= 1u << (size - 1u - col);
        }
        if (!picross::core::picross_line_matches(rows[row], size, row_clues[row], row_counts[row]))
            return false;
    }
    for (uint8_t col = 0; col < size; col++) {
        uint32_t bits = 0;
        for (uint8_t row = 0; row < size; row++)
            if (rows[row] & (1u << (size - 1u - col)))
                bits |= 1u << (size - 1u - row);
        if (!picross::core::picross_line_matches(bits, size, col_clues[col], col_counts[col]))
            return false;
    }
    return true;
}

static void test_exhaustive_grid_solver(void) {
    const uint8_t size = 3;
    const uint32_t patterns = 1u << (size * size);

    for (uint32_t target = 0; target < patterns; target++) {
        uint32_t rows[PICROSS_MAX_SIZE] = {0};
        uint8_t row_counts[PICROSS_MAX_SIZE], col_counts[PICROSS_MAX_SIZE];
        uint8_t row_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE] = {{0}};
        uint8_t col_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE] = {{0}};
        int8_t grid[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE];
        uint8_t passes, first_pass_percent;
        bool solved;
        uint32_t solution_count = 0, first_solution = 0;

        for (uint8_t row = 0; row < size; row++)
            for (uint8_t col = 0; col < size; col++)
                if (target & (1u << (row * size + col)))
                    rows[row] |= 1u << (size - 1u - col);

        picross::core::picross_extract_clues(rows, size, row_counts, row_clues, col_counts, col_clues);
        for (uint32_t candidate = 0; candidate < patterns; candidate++) {
            if (!brute_grid_matches(candidate, size, row_counts, row_clues,
                                    col_counts, col_clues)) continue;
            if (solution_count == 0) first_solution = candidate;
            solution_count++;
        }

        assert(solution_count > 0);
        assert(picross::core::picross_solve_grid(size, row_counts, row_clues, col_counts,
                                  col_clues, grid, &passes, &first_pass_percent, &solved));
        assert(passes > 0);

        for (uint8_t row = 0; row < size; row++) {
            for (uint8_t col = 0; col < size; col++) {
                int8_t value = grid[row][col];
                uint32_t bit = 1u << (row * size + col);
                if (value == 0) {
                    assert(!solved);
                    continue;
                }
                for (uint32_t candidate = 0; candidate < patterns; candidate++) {
                    if (!brute_grid_matches(candidate, size, row_counts, row_clues,
                                            col_counts, col_clues)) continue;
                    bool filled = (candidate & bit) != 0;
                    assert((value == 1) == filled);
                }
            }
        }

        if (solved) {
            assert(solution_count == 1);
            for (uint8_t row = 0; row < size; row++)
                for (uint8_t col = 0; col < size; col++)
                    assert((grid[row][col] == 1) ==
                           ((first_solution & (1u << (row * size + col))) != 0));
        }
    }
}

static void test_reject_contradictory_grid(void) {
    uint8_t row_counts[PICROSS_MAX_SIZE] = {1, 1, 1};
    uint8_t col_counts[PICROSS_MAX_SIZE] = {1, 1, 1};
    uint8_t row_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE] = {{0}};
    uint8_t col_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE] = {{0}};
    int8_t grid[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE];
    uint8_t passes, first_pass_percent;
    bool solved;

    for (uint8_t i = 0; i < 3; i++) {
        row_clues[i][0] = 3;
        col_clues[i][0] = 0;
    }
    assert(!picross::core::picross_solve_grid(3, row_counts, row_clues, col_counts,
                               col_clues, grid, &passes, &first_pass_percent, &solved));
}

static void test_prepare_puzzle(void) {
    const uint8_t sizes[] = {5, 10, 15, 20};
    for (uint8_t s = 0; s < 4; s++) {
        for (uint8_t d = 0; d <= 2; d++) {
            uint32_t rows[PICROSS_MAX_SIZE] = {0};
            uint32_t repeated[PICROSS_MAX_SIZE] = {0};
            uint8_t row_counts[PICROSS_MAX_SIZE], col_counts[PICROSS_MAX_SIZE];
            uint8_t row_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE];
            uint8_t col_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE];
            int8_t grid[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE];
            uint8_t passes, first_pass_percent;
            bool solved;

            assert(picross::core::picross_prepare_puzzle(sizes[s], 1234u + s,
                (picross::core::Difficulty)d, rows, row_counts, row_clues,
                col_counts, col_clues));
            assert(picross::core::picross_prepare_puzzle(sizes[s], 1234u + s,
                (picross::core::Difficulty)d, repeated, row_counts, row_clues,
                col_counts, col_clues));
            for (uint8_t row = 0; row < sizes[s]; row++)
                assert(rows[row] == repeated[row]);

            assert(picross::core::picross_solve_grid(sizes[s], row_counts, row_clues, col_counts,
                col_clues, grid, &passes, &first_pass_percent, &solved));
            assert(solved && passes > 0);
        }
    }

    uint32_t rows[PICROSS_MAX_SIZE];
    uint8_t counts[PICROSS_MAX_SIZE], clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE];
    assert(!picross::core::picross_prepare_puzzle(5, 1, picross::core::Difficulty::easy,
        NULL, counts, clues, counts, clues));
    assert(!picross::core::picross_prepare_puzzle(5, 1, picross::core::Difficulty::easy,
        rows, NULL, clues, counts, clues));
}


static void test_smart_hint(void) {
    uint8_t board[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE] = {{0}};
    uint32_t solution[PICROSS_MAX_SIZE] = {0};
    uint8_t row_counts[PICROSS_MAX_SIZE] = {1, 1, 1};
    uint8_t col_counts[PICROSS_MAX_SIZE] = {1, 1, 1};
    uint8_t row_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE] = {{0}};
    uint8_t col_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE] = {{0}};
    picross::core::HintResult hint{};

    solution[0] = 0x4u;
    solution[1] = 0x2u;
    solution[2] = 0x1u;
    for (uint8_t i = 0; i < 3; i++) {
        row_clues[i][0] = 1;
        col_clues[i][0] = 1;
    }

    assert(picross::core::picross_find_smart_hint(&board[0][0], solution, 3,
        PICROSS_MAX_SIZE, row_counts, row_clues, col_counts, col_clues,
        0, 1, 2, 0, &hint));
    assert(hint.row == 0 && hint.col == 0 && hint.target == 1 && !hint.is_correction);

    board[0][1] = 1;
    assert(picross::core::picross_find_smart_hint(&board[0][0], solution, 3,
        PICROSS_MAX_SIZE, row_counts, row_clues, col_counts, col_clues,
        0, 1, 2, 0, &hint));
    assert(hint.row == 0 && hint.col == 1 && hint.target == 2 && hint.is_correction);

    assert(!picross::core::picross_find_smart_hint(NULL, solution, 3,
        PICROSS_MAX_SIZE, row_counts, row_clues, col_counts, col_clues,
        0, 1, 2, 0, &hint));
}


static void test_campaign(void) {
    using namespace picross::core;
    CampaignProfile profile{};
    CampaignRun run{};
    CampaignReward reward{};
    bool defeated = false;

    picross_campaign_profile_reset(&profile);
    assert(profile.gold == 80 && profile.best_floor == 1);
    assert(profile.selected_class == CampaignClass::prospector);
    assert(!picross_campaign_select_class(&profile, true, CampaignClass::warden));
    assert(picross_campaign_select_class(&profile, false, CampaignClass::warden));
    assert(picross_campaign_select_class(&profile, false, CampaignClass::prospector));
    assert(picross_campaign_start(&profile, &run));
    assert(run.floor == 1 && run.hearts == 3 && run.max_hearts == 3);
    assert(!run.between_floors);

    profile.gold = 120;
    assert(picross_campaign_buy_relic(&profile, NULL, CampaignRelic::mithril_pickaxe));
    assert(profile.gold == 0 && profile.equipped_relic == CampaignRelic::mithril_pickaxe);
    assert(!picross_campaign_buy_relic(&profile, NULL, CampaignRelic::mithril_pickaxe));
    assert(!picross_campaign_buy_boost(&profile, &run, CampaignBoost::rune_hint));

    profile.gold = 200;
    profile.equipped_relic = CampaignRelic::none;
    assert(picross_campaign_complete_floor(&profile, &run, 10, Difficulty::hard, &reward));
    assert(reward.floor == 1 && !reward.boss);
    assert(reward.gold == 36); // (10 + 10 + 2 + 8) * 1.2, rounded
    assert(profile.gold == 236 && run.floor == 2 && run.between_floors);
    assert(run.hearts == 3);

    assert(picross_campaign_buy_boost(&profile, &run, CampaignBoost::rune_hint));
    assert(run.free_hints == 1 && profile.gold == 211);
    assert(picross_campaign_buy_boost(&profile, &run, CampaignBoost::iron_ward));
    assert(run.ward_charges == 1 && profile.gold == 176);
    assert(picross_campaign_apply_mistakes(&run, 2, &defeated));
    assert(run.ward_charges == 0 && run.hearts == 2 && !defeated);

    profile.selected_class = CampaignClass::warden;
    profile.equipped_relic = CampaignRelic::ember_heart;
    profile.owned_relics |= 1u << static_cast<uint8_t>(CampaignRelic::ember_heart);
    assert(picross_campaign_start(&profile, &run));
    assert(run.hearts == 5 && run.max_hearts == 5);

    profile.selected_class = CampaignClass::runecaster;
    assert(picross_campaign_start(&profile, &run));
    assert(run.free_hints == 1);
    assert(picross_campaign_apply_mistakes(&run, 5, &defeated));
    assert(run.hearts == 0 && defeated);
    assert(!picross_campaign_apply_mistakes(&run, 1, &defeated));

    profile.selected_class = CampaignClass::prospector;
    profile.equipped_relic = CampaignRelic::none;
    profile.gold = 1000;
    run = {5, 2, 3, 0, 0, 2, false};
    assert(picross_campaign_complete_floor(&profile, &run, 15, Difficulty::easy, &reward));
    assert(reward.boss && reward.boss_sigils == 1 && reward.floor == 5);
    assert(profile.boss_sigils == 1 && profile.best_floor == 6);
    assert(run.floor == 6 && run.hearts == 3 && run.reward_multiplier_halves == 2);
    assert(picross_campaign_buy_relic(&profile, &run, CampaignRelic::rune_compass));
    assert(profile.equipped_relic == CampaignRelic::rune_compass);
    assert(picross_campaign_equip_relic(&profile, &run, CampaignRelic::mithril_pickaxe));
    assert(profile.equipped_relic == CampaignRelic::mithril_pickaxe);
    assert(picross_campaign_buy_boost(&profile, &run, CampaignBoost::lucky_ore));
}

static void test_puzzle_seed(void) {
    using picross::core::Difficulty;
    assert(picross::core::picross_puzzle_seed(0, 5, Difficulty::easy) == 0x50494352u + 5u * 31u);
    assert(picross::core::picross_puzzle_seed(1, 10, Difficulty::medium) ==
           0x50494352u + 7919u + 10u * 31u + 997u);
    assert(picross::core::picross_puzzle_seed(42, 20, Difficulty::hard) ==
           0x50494352u + 42u * 7919u + 20u * 31u + 2u * 997u);
}

static void test_player_stats(void) {
    using picross::core::Difficulty;
    picross::core::PlayerStats stats;
    uint8_t data[picross::core::PICROSS_STATS_BYTES];
    picross::core::picross_stats_reset(&stats);
    assert(stats.total_solved == 0);
    assert(stats.best_seconds[0][0] == picross::core::PICROSS_NO_TIME);

    picross::core::picross_stats_record_win(&stats, 5, Difficulty::easy, 30, 0);
    picross::core::picross_stats_record_win(&stats, 5, Difficulty::easy, 20, 0);
    picross::core::picross_stats_record_win(&stats, 5, Difficulty::easy, 40, 1);
    assert(stats.total_solved == 3);
    assert(stats.current_streak == 0);
    assert(stats.best_seconds[0][0] == 20);

    picross::core::picross_stats_record_win(&stats, 20, Difficulty::hard, 500, 0);
    assert(stats.best_seconds[3][2] == 500);
    assert(stats.current_streak == 1);

    picross::core::picross_stats_record_win(&stats, 7, Difficulty::easy, 1, 0);
    assert(stats.total_solved == 4);
    assert(stats.best_seconds[0][0] == 20);

    assert(picross::core::picross_stats_encode(&stats, data, sizeof(data)));
    assert(data[0] == 0xA5);
    picross::core::PlayerStats decoded;
    assert(picross::core::picross_stats_decode(data, sizeof(data), &decoded));
    assert(decoded.total_solved == 4);
    assert(decoded.current_streak == 1);
    assert(decoded.best_seconds[3][2] == 500);

    data[0] = 0;
    assert(!picross::core::picross_stats_decode(data, sizeof(data), &decoded));
    assert(!picross::core::picross_stats_decode(data, 3, &decoded));
}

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
    puts("Picross core tests passed.");
    return 0;
}
