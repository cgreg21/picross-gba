#include "test_common.h"

void test_extract_clues(void) {
    const uint32_t rows[] = {0x1Fu, 0u, 0u, 0u, 0u};
    uint8_t row_counts[PICROSS_MAX_SIZE] = {0}, col_counts[PICROSS_MAX_SIZE] = {0};
    uint8_t row_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE] = {{0}};
    uint8_t col_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE] = {{0}};
    picross::core::picross_extract_clues(rows, 5, row_counts, row_clues, col_counts, col_clues);
    assert(row_counts[0] == 1 && row_clues[0][0] == 5);
    for (int i = 1; i < 5; i++) assert(row_clues[i][0] == 0);
    for (int i = 0; i < 5; i++) assert(col_counts[i] == 1 && col_clues[i][0] == 1);
}

void test_solve_grid(void) {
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

void test_exhaustive_grid_solver(void) {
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

void test_reject_contradictory_grid(void) {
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
