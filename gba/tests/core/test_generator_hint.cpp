#include "test_common.h"

void test_prepare_puzzle(void) {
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

void test_smart_hint(void) {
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

void test_puzzle_seed(void) {
    using picross::core::Difficulty;
    assert(picross::core::picross_puzzle_seed(0, 5, Difficulty::easy) == 0x50494352u + 5u * 31u);
    assert(picross::core::picross_puzzle_seed(1, 10, Difficulty::medium) ==
           0x50494352u + 7919u + 10u * 31u + 997u);
    assert(picross::core::picross_puzzle_seed(42, 20, Difficulty::hard) ==
           0x50494352u + 42u * 7919u + 20u * 31u + 2u * 997u);
}
