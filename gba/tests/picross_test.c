#include "picross.h"

#include <assert.h>
#include <stdio.h>

static void test_compute_clues(void) {
    uint8_t clues[PICROSS_MAX_SIZE];
    const uint8_t count = picross_compute_clues(0x319u, 10, clues);
    assert(count == 3 && clues[0] == 2 && clues[1] == 2 && clues[2] == 1);
}

static void test_line_matches(void) {
    const uint8_t clues[] = {2, 2, 1};
    assert(picross_line_matches(0x319u, 10, clues, 3));
    assert(!picross_line_matches(0x31Du, 10, clues, 3));
}

static void test_forced_middle_cell(void) {
    const int8_t line[] = {0, 0, 0, 0, 0};
    const uint8_t clues[] = {3};
    int8_t next[PICROSS_MAX_SIZE]; bool changed = false;
    assert(picross_solve_line(line, clues, 1, 5, next, &changed));
    assert(changed && next[2] == 1);
    assert(next[0] == 0 && next[1] == 0 && next[3] == 0 && next[4] == 0);
}

static void test_propagate_known_cell(void) {
    const int8_t line[] = {1, 0, 0, 0, 0};
    const uint8_t clues[] = {3};
    const int8_t expected[] = {1, 1, 1, -1, -1};
    int8_t next[PICROSS_MAX_SIZE]; bool changed = false;
    assert(picross_solve_line(line, clues, 1, 5, next, &changed));
    assert(changed);
    for (int i = 0; i < 5; i++) assert(next[i] == expected[i]);
}

static void test_empty_line(void) {
    const int8_t line[] = {0, 0, 0, 0, 0};
    const uint8_t clues[] = {0};
    int8_t next[PICROSS_MAX_SIZE]; bool changed = false;
    assert(picross_solve_line(line, clues, 1, 5, next, &changed));
    assert(changed);
    for (int i = 0; i < 5; i++) assert(next[i] == -1);
}

static void test_invalid_line(void) {
    const int8_t line[] = {1, 0, 0, 0, 0};
    const uint8_t clues[] = {0};
    int8_t next[PICROSS_MAX_SIZE]; bool changed = false;
    assert(!picross_solve_line(line, clues, 1, 5, next, &changed));
}


static void test_reject_invalid_solver_inputs(void) {
    const int8_t line[] = {0, 0, 0, 0, 0};
    const uint8_t too_many_clues[PICROSS_MAX_SIZE + 1] = {1};
    const uint8_t zero_in_sequence[] = {2, 0};
    int8_t next[PICROSS_MAX_SIZE];
    uint8_t computed[PICROSS_MAX_SIZE];
    bool changed = false;

    assert(!picross_solve_line(line, too_many_clues, PICROSS_MAX_SIZE + 1,
                               5, next, &changed));
    assert(!picross_solve_line(line, zero_in_sequence, 2, 5, next, &changed));
    assert(picross_compute_clues(0, 0, computed) == 0);
    assert(!picross_line_matches(0, 0, zero_in_sequence, 1));
    assert(picross_compute_clues(0, 5, NULL) == 0);
    assert(!picross_line_matches(0, 5, NULL, 1));
    assert(!picross_solve_line(NULL, zero_in_sequence, 2, 5, next, &changed));
    assert(!picross_solve_line(line, NULL, 2, 5, next, &changed));
    assert(!picross_solve_line(line, zero_in_sequence, 2, 5, NULL, &changed));
    assert(!picross_solve_line(line, zero_in_sequence, 2, 5, next, NULL));
}

static bool brute_line_matches(uint32_t filled, uint8_t size,
                                const uint8_t *clues, uint8_t clue_count) {
    uint8_t actual[PICROSS_MAX_SIZE];
    uint8_t count = picross_compute_clues(filled, size, actual);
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
            uint8_t clue_count = picross_compute_clues(target, size, clues);

            for (uint32_t state = 0; state < line_states; state++) {
                int8_t line[PICROSS_MAX_SIZE], next[PICROSS_MAX_SIZE];
                int8_t expected[PICROSS_MAX_SIZE];
                uint32_t encoded = state;
                bool changed = false, expected_changed = false;
                bool has_solution = false;
                uint32_t possible_fill[PICROSS_MAX_SIZE] = {0};

                for (uint8_t i = 0; i < size; i++) {
                    uint8_t cell = encoded % 3;
                    encoded /= 3;
                    line[i] = cell == 0 ? 0 : (cell == 1 ? -1 : 1);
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
                    has_solution = true;
                    for (uint8_t i = 0; i < size; i++)
                        if (candidate & (1u << (size - 1u - i))) possible_fill[i]++;
                }

                assert(picross_solve_line(line, clues, clue_count, size, next, &changed)
                       == has_solution);
                if (!has_solution) continue;

                for (uint8_t i = 0; i < size; i++) {
                    expected[i] = line[i];
                    if (line[i] != 0) continue;
                    if (possible_fill[i] == 0) expected[i] = -1;
                    else if (possible_fill[i] == (uint32_t)0 + 1) {
                        /* Recount below: one solution does not imply a forced cell. */
                    }
                }

                for (uint8_t i = 0; i < size; i++) {
                    if (line[i] != 0) continue;
                    uint32_t solution_count = 0, filled_count = 0;
                    for (uint32_t candidate = 0; candidate < patterns; candidate++) {
                        bool compatible = true;
                        for (uint8_t j = 0; j < size; j++) {
                            bool filled = (candidate & (1u << (size - 1u - j))) != 0;
                            if ((line[j] == 1 && !filled) || (line[j] == -1 && filled)) {
                                compatible = false;
                                break;
                            }
                        }
                        if (compatible && brute_line_matches(candidate, size, clues, clue_count)) {
                            solution_count++;
                            if (candidate & (1u << (size - 1u - i))) filled_count++;
                        }
                    }
                    if (filled_count == solution_count) expected[i] = 1;
                    else if (filled_count == 0) expected[i] = -1;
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
    picross_extract_clues(rows, 5, row_counts, row_clues, col_counts, col_clues);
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
    assert(picross_solve_grid(5, row_counts, row_clues, col_counts,
                              col_clues, grid, &passes, &first_pass_percent, &solved));
    assert(solved && passes > 0);
    for (int col = 0; col < 5; col++) assert(grid[0][col] == 1);
    for (int row = 1; row < 5; row++)
        for (int col = 0; col < 5; col++) assert(grid[row][col] == -1);
}

static void test_generate_solvable_sizes(void) {
    const uint8_t sizes[] = {5, 10, 15, 20};
    for (uint8_t s = 0; s < 4; s++) {
        for (uint8_t d = PICROSS_EASY; d <= PICROSS_HARD; d++) {
            uint32_t rows[PICROSS_MAX_SIZE] = {0};
            uint32_t repeated[PICROSS_MAX_SIZE] = {0};
            uint8_t row_counts[PICROSS_MAX_SIZE], col_counts[PICROSS_MAX_SIZE];
            uint8_t row_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE];
            uint8_t col_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE];
            int8_t grid[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE];
            uint8_t passes, first_pass_percent;
            bool solved;

            assert(picross_generate_puzzle(sizes[s], 1234u + s, (PicrossDifficulty)d, rows));
            assert(picross_generate_puzzle(sizes[s], 1234u + s, (PicrossDifficulty)d, repeated));
            for (uint8_t row = 0; row < sizes[s]; row++)
                assert(rows[row] == repeated[row]);

            picross_extract_clues(rows, sizes[s], row_counts, row_clues, col_counts, col_clues);
            assert(picross_solve_grid(sizes[s], row_counts, row_clues, col_counts,
                                      col_clues, grid, &passes, &first_pass_percent, &solved));
            assert(solved && passes > 0);
        }
    }
}

int main(void) {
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
    test_generate_solvable_sizes();
    puts("Picross core tests passed.");
    return 0;
}
