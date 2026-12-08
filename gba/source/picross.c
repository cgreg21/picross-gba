#include "picross.h"

static bool block_is_clear(const int8_t *line, uint8_t start, uint8_t length) {
    for (uint8_t i = start; i < start + length; i++) {
        if (line[i] == -1) return false;
    }
    return true;
}

uint8_t picross_compute_clues(uint32_t filled, uint8_t size,
                              uint8_t clues[PICROSS_MAX_SIZE]) {
    uint8_t count = 0;
    uint8_t run = 0;
    for (uint8_t i = 0; i < size; i++) {
        if (filled & (1u << (size - 1u - i))) run++;
        else if (run > 0) { clues[count++] = run; run = 0; }
    }
    if (run > 0) clues[count++] = run;
    if (count == 0) clues[count++] = 0;
    return count;
}

bool picross_line_matches(uint32_t filled, uint8_t size,
                          const uint8_t *clues, uint8_t clue_count) {
    uint8_t expected[PICROSS_MAX_SIZE];
    uint8_t count = picross_compute_clues(filled, size, expected);
    if (count != clue_count) return false;
    for (uint8_t i = 0; i < count; i++)
        if (expected[i] != clues[i]) return false;
    return true;
}

bool picross_solve_line(const int8_t *line, const uint8_t *raw_clues,
                        uint8_t clue_count, uint8_t size,
                        int8_t *next_line, bool *changed) {
    uint8_t clues[PICROSS_MAX_SIZE];
    uint8_t count = clue_count;
    uint8_t forward[PICROSS_MAX_SIZE + 1][PICROSS_MAX_SIZE + 1] = {{0}};
    uint8_t backward[PICROSS_MAX_SIZE + 1][PICROSS_MAX_SIZE + 1] = {{0}};
    uint8_t can_fill[PICROSS_MAX_SIZE] = {0};
    uint8_t can_empty[PICROSS_MAX_SIZE] = {0};
    if (size == 0 || size > PICROSS_MAX_SIZE) return false;
    if (count == 1 && raw_clues[0] == 0) count = 0;
    for (uint8_t i = 0; i < count; i++) clues[i] = raw_clues[i];
    for (uint8_t i = 0; i < size; i++) next_line[i] = line[i];
    *changed = false;
    if (count == 0) {
        for (uint8_t i = 0; i < size; i++) {
            if (line[i] == 1) return false;
            if (line[i] == 0) { next_line[i] = -1; *changed = true; }
        }
        return true;
    }
    forward[0][0] = 1;
    for (uint8_t i = 0; i < size; i++) {
        for (uint8_t j = 0; j <= count; j++) {
            if (!forward[i][j]) continue;
            if (line[i] != 1) forward[i + 1][j] = 1;
            if (j < count) {
                uint8_t length = clues[j], end = i + length;
                if (end > size || !block_is_clear(line, i, length)) continue;
                if (j + 1 < count) {
                    if (end < size && line[end] != 1) forward[end + 1][j + 1] = 1;
                } else forward[end][count] = 1;
            }
        }
    }
    if (!forward[size][count]) return false;
    backward[size][count] = 1;
    for (int i = size - 1; i >= 0; i--) {
        for (int j = count; j >= 0; j--) {
            if (line[i] != 1 && backward[i + 1][j]) {
                backward[i][j] = 1;
                continue;
            }
            if (j < count) {
                uint8_t length = clues[j], end = (uint8_t)i + length;
                if (end > size || !block_is_clear(line, (uint8_t)i, length)) continue;
                if (j + 1 < count) {
                    if (end < size && line[end] != 1 && backward[end + 1][j + 1])
                        backward[i][j] = 1;
                } else if (backward[end][count]) backward[i][j] = 1;
            }
        }
    }
    for (uint8_t i = 0; i < size; i++) {
        if (line[i] != 1) {
            for (uint8_t j = 0; j <= count; j++)
                if (forward[i][j] && backward[i + 1][j]) { can_empty[i] = 1; break; }
        }
    }
    for (uint8_t start = 0; start < size; start++) {
        for (uint8_t j = 0; j < count; j++) {
            uint8_t end = start + clues[j];
            if (!forward[start][j] || end > size ||
                !block_is_clear(line, start, clues[j])) continue;
            if (j + 1 < count) {
                if (end >= size || line[end] == 1 || !backward[end + 1][j + 1]) continue;
            } else if (!backward[end][count]) continue;
            for (uint8_t cell = start; cell < end; cell++) can_fill[cell] = 1;
        }
    }
    for (uint8_t i = 0; i < size; i++) {
        if (line[i] != 0) continue;
        if (!can_fill[i] && !can_empty[i]) return false;
        if (can_fill[i] && !can_empty[i]) { next_line[i] = 1; *changed = true; }
        else if (can_empty[i] && !can_fill[i]) { next_line[i] = -1; *changed = true; }
    }
    return true;
}

void picross_extract_clues(const uint32_t *rows, uint8_t size,
                           uint8_t row_counts[PICROSS_MAX_SIZE],
                           uint8_t row_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE],
                           uint8_t col_counts[PICROSS_MAX_SIZE],
                           uint8_t col_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE]) {
    uint32_t columns[PICROSS_MAX_SIZE] = {0};
    for (uint8_t row = 0; row < size; row++) {
        row_counts[row] = picross_compute_clues(rows[row], size, row_clues[row]);
        for (uint8_t col = 0; col < size; col++)
            if (rows[row] & (1u << (size - 1u - col)))
                columns[col] |= 1u << (size - 1u - row);
    }
    for (uint8_t col = 0; col < size; col++)
        col_counts[col] = picross_compute_clues(columns[col], size, col_clues[col]);
}

bool picross_solve_grid(uint8_t size,
                        const uint8_t row_counts[PICROSS_MAX_SIZE],
                        const uint8_t row_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE],
                        const uint8_t col_counts[PICROSS_MAX_SIZE],
                        const uint8_t col_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE],
                        int8_t grid[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE],
                        uint8_t *passes, bool *solved) {
    if (size == 0 || size > PICROSS_MAX_SIZE) return false;
    for (uint8_t row = 0; row < size; row++)
        for (uint8_t col = 0; col < size; col++) grid[row][col] = 0;
    *passes = 0;
    *solved = false;
    bool progress = true;
    while (progress && *passes < size * 4u) {
        progress = false;
        (*passes)++;
        for (uint8_t row = 0; row < size; row++) {
            int8_t next[PICROSS_MAX_SIZE]; bool changed;
            if (!picross_solve_line(grid[row], row_clues[row], row_counts[row],
                                    size, next, &changed)) return false;
            if (changed) {
                for (uint8_t col = 0; col < size; col++) grid[row][col] = next[col];
                progress = true;
            }
        }
        for (uint8_t col = 0; col < size; col++) {
            int8_t line[PICROSS_MAX_SIZE], next[PICROSS_MAX_SIZE]; bool changed;
            for (uint8_t row = 0; row < size; row++) line[row] = grid[row][col];
            if (!picross_solve_line(line, col_clues[col], col_counts[col],
                                    size, next, &changed)) return false;
            if (changed) {
                for (uint8_t row = 0; row < size; row++) grid[row][col] = next[row];
                progress = true;
            }
        }
    }
    *solved = true;
    for (uint8_t row = 0; row < size; row++)
        for (uint8_t col = 0; col < size; col++)
            if (grid[row][col] == 0) *solved = false;
    return true;
}

static uint32_t random_next(uint32_t *state) {
    *state = *state * 1664525u + 1013904223u;
    return *state;
}

bool picross_generate_puzzle(uint8_t size, uint32_t seed,
                             uint32_t rows[PICROSS_MAX_SIZE]) {
    uint8_t row_counts[PICROSS_MAX_SIZE], col_counts[PICROSS_MAX_SIZE];
    uint8_t row_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE];
    uint8_t col_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE];
    int8_t solved_grid[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE];
    uint8_t passes;
    bool solved;
    if (size == 0 || size > PICROSS_MAX_SIZE) return false;
    uint32_t state = seed ? seed : 1;
    uint32_t mask = (1u << size) - 1u;

    for (uint8_t attempt = 0; attempt < 120; attempt++) {
        uint16_t filled = 0;
        for (uint8_t row = 0; row < size; row++) {
            uint32_t bits = 0;
            for (uint8_t col = 0; col < size; col++) {
                uint32_t roll = random_next(&state) >> 24;
                uint8_t chance = 112;
                if (col > 0 && (bits & (1u << (size - col)))) chance += 28;
                if (row > 0 && (rows[row - 1] & (1u << (size - 1u - col)))) chance += 20;
                if (roll < chance) bits |= 1u << (size - 1u - col);
            }
            rows[row] = bits & mask;
            for (uint8_t col = 0; col < size; col++)
                if (rows[row] & (1u << (size - 1u - col))) filled++;
        }
        if (filled < size * size / 4u || filled > size * size * 84u / 100u) continue;
        picross_extract_clues(rows, size, row_counts, row_clues, col_counts, col_clues);
        if (!picross_solve_grid(size, row_counts, row_clues, col_counts, col_clues,
                                solved_grid, &passes, &solved)) continue;
        if (solved) return true;
    }

    for (uint8_t row = 0; row < size; row++)
        rows[row] = (row % 2 == 0) ? mask : 0;
    return true;
}
