#include "picross.h"

namespace picross::core {

static bool block_is_clear(const int8_t *line, uint8_t start, uint8_t length) {
    for (uint8_t i = start; i < start + length; i++) {
        if (line[i] == -1) return false;
    }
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
    if (!line || !raw_clues || !next_line || !changed ||
        size == 0 || size > PICROSS_MAX_SIZE || count == 0 || count > size)
        return false;
    if (count == 1 && raw_clues[0] == 0) count = 0;
    for (uint8_t i = 0; i < count; i++) {
        if (raw_clues[i] == 0 || raw_clues[i] > size) return false;
        clues[i] = raw_clues[i];
    }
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
            if (line[i] != 1 && backward[i + 1][j])
                backward[i][j] = 1;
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
        for (uint8_t j = 0; j + 1 < count; j++) {
            uint8_t end = start + clues[j];
            if (forward[start][j] && end < size && line[end] != 1 &&
                block_is_clear(line, start, clues[j]) &&
                backward[end + 1][j + 1])
                can_empty[end] = 1;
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

bool picross_solve_grid(uint8_t size,
                        const uint8_t row_counts[PICROSS_MAX_SIZE],
                        const uint8_t row_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE],
                        const uint8_t col_counts[PICROSS_MAX_SIZE],
                        const uint8_t col_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE],
                        int8_t grid[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE],
                        uint8_t *passes, uint8_t *first_pass_percent,
                        bool *solved) {
    if (!row_counts || !row_clues || !col_counts || !col_clues || !grid ||
        !passes || !first_pass_percent || !solved ||
        size == 0 || size > PICROSS_MAX_SIZE) return false;
    for (uint8_t row = 0; row < size; row++)
        for (uint8_t col = 0; col < size; col++) grid[row][col] = 0;
    *passes = 0;
    *first_pass_percent = 0;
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
        if (*passes == 1) {
            uint16_t determined = 0;
            for (uint8_t row = 0; row < size; row++)
                for (uint8_t col = 0; col < size; col++)
                    if (grid[row][col] != 0) determined++;
            *first_pass_percent = (uint8_t)(determined * 100u / (size * size));
        }
    }
    *solved = true;
    for (uint8_t row = 0; row < size; row++)
        for (uint8_t col = 0; col < size; col++)
            if (grid[row][col] == 0) *solved = false;
    return true;
}

} // namespace picross::core
