#include "picross.h"

namespace picross::core {

static uint32_t random_next(uint32_t *state) {
    *state = *state * 1664525u + 1013904223u;
    return *state;
}

static uint32_t random_below(uint32_t *state, uint32_t limit) {
    return (random_next(state) >> 8) % limit;
}

static void generate_candidate(uint8_t size, Difficulty difficulty,
                               uint32_t *state, uint32_t *rows) {
    for (uint8_t row = 0; row < size; row++) {
        uint32_t bits = 0;
        if (difficulty == Difficulty::easy || difficulty == Difficulty::medium) {
            uint8_t chance = difficulty == Difficulty::easy ? 47 : 40;
            uint8_t max_run = difficulty == Difficulty::easy
                ? (size * 55u / 100u) : (size * 35u / 100u);
            if (max_run < 2) max_run = 2;
            uint8_t col = 0;
            while (col < size) {
                if (random_below(state, 100) < chance) {
                    uint8_t run = (uint8_t)(random_below(state, max_run) + 1);
                    if (difficulty == Difficulty::easy && run < 2) run = 2;
                    if (run > size - col) run = size - col;
                    for (uint8_t i = 0; i < run; i++)
                        bits |= 1u << (size - 1u - (col + i));
                    col = (uint8_t)(col + run + 1u);
                } else col++;
            }
        } else {
            for (uint8_t col = 0; col < size; col++) {
                uint8_t chance = 37;
                if (col > 0 && (bits & (1u << (size - col)))) chance += 12;
                if (row > 0 && (rows[row - 1] & (1u << (size - 1u - col)))) chance += 12;
                if (random_below(state, 100) < chance)
                    bits |= 1u << (size - 1u - col);
            }
        }
        rows[row] = bits;
    }
}

bool picross_generate_puzzle(uint8_t size, uint32_t seed,
                             Difficulty difficulty,
                             uint32_t rows[PICROSS_MAX_SIZE]) {
    uint8_t row_counts[PICROSS_MAX_SIZE], col_counts[PICROSS_MAX_SIZE];
    uint8_t row_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE];
    uint8_t col_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE];
    int8_t solved_grid[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE];
    uint8_t passes, first_pass_percent;
    bool solved;
    if (!rows || size == 0 || size > PICROSS_MAX_SIZE || difficulty > Difficulty::hard) return false;

    uint32_t state = seed ? seed : 1;
    uint32_t mask = (1u << size) - 1u;
    int32_t best_score = -32768;
    uint32_t best_rows[PICROSS_MAX_SIZE] = {0};
    bool found = false;
    uint8_t max_attempts = size == 20 ? 110 : 85;

    for (uint8_t attempt = 0; attempt < max_attempts; attempt++) {
        uint16_t filled = 0;
        generate_candidate(size, difficulty, &state, rows);
        for (uint8_t row = 0; row < size; row++) {
            rows[row] &= mask;
            for (uint8_t col = 0; col < size; col++)
                if (rows[row] & (1u << (size - 1u - col))) filled++;
        }
        uint16_t total = size * size;
        if (filled * 100u < total * 24u || filled * 100u > total * 84u) continue;

        picross_extract_clues(rows, size, row_counts, row_clues, col_counts, col_clues);
        if (!picross_solve_grid(size, row_counts, row_clues, col_counts, col_clues,
                                solved_grid, &passes, &first_pass_percent, &solved) || !solved)
            continue;

        int32_t score;
        bool exact = false;
        if (difficulty == Difficulty::easy) {
            score = first_pass_percent * 10 - passes * 60;
            exact = passes <= 3 && first_pass_percent >= 48;
        } else if (difficulty == Difficulty::medium) {
            int32_t delta = (int32_t)first_pass_percent - 35;
            if (delta < 0) delta = -delta;
            score = 1000 - delta * 14 + (passes < 6 ? passes : 6) * 40;
            exact = passes >= 2 && first_pass_percent >= 16 && first_pass_percent <= 56;
        } else {
            score = (100 - first_pass_percent) * 10 + (passes < 12 ? passes : 12) * 90;
            exact = passes >= (size == 5 ? 2 : 4) && first_pass_percent <= 32;
        }

        if (!found || score > best_score) {
            for (uint8_t row = 0; row < size; row++) best_rows[row] = rows[row];
            best_score = score;
            found = true;
        }
        if (exact) return true;
    }

    if (found) {
        for (uint8_t row = 0; row < size; row++) rows[row] = best_rows[row];
        return true;
    }

    for (uint8_t row = 0; row < size; row++)
        rows[row] = (row % 2 == 0) ? mask : 0;
    return true;
}

uint32_t picross_puzzle_seed(uint32_t completed, uint8_t size, Difficulty difficulty) {
    return 0x50494352u + completed * 7919u + size * 31u +
           (uint32_t)difficulty * 997u;
}

bool picross_prepare_puzzle(uint8_t size, uint32_t seed, Difficulty difficulty,
                            uint32_t rows[PICROSS_MAX_SIZE],
                            uint8_t row_counts[PICROSS_MAX_SIZE],
                            uint8_t row_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE],
                            uint8_t col_counts[PICROSS_MAX_SIZE],
                            uint8_t col_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE]) {
    if (!rows || !row_counts || !row_clues || !col_counts || !col_clues) return false;
    if (!picross_generate_puzzle(size, seed, difficulty, rows)) return false;
    picross_extract_clues(rows, size, row_counts, row_clues, col_counts, col_clues);
    return true;
}

} // namespace picross::core
