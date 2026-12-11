#include "picross.h"

namespace picross::core {

bool picross_find_smart_hint(const uint8_t *cells, const uint32_t *solution_rows,
                             uint8_t size, uint8_t stride,
                             const uint8_t row_counts[PICROSS_MAX_SIZE],
                             const uint8_t row_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE],
                             const uint8_t col_counts[PICROSS_MAX_SIZE],
                             const uint8_t col_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE],
                             uint8_t unknown_value, uint8_t marked_value,
                             uint8_t empty_value, uint8_t random_index,
                             HintResult *hint) {
    if (!cells || !solution_rows || !row_counts || !row_clues || !col_counts ||
        !col_clues || !hint || size == 0 || size > PICROSS_MAX_SIZE || stride < size)
        return false;

    for (uint8_t row = 0; row < size; row++) {
        for (uint8_t col = 0; col < size; col++) {
            const uint8_t cell = cells[row * stride + col];
            const bool solution_filled = picross_solution_cell(solution_rows[row], size, col);
            if ((cell == marked_value && !solution_filled) ||
                (cell == empty_value && solution_filled)) {
                hint->row = row;
                hint->col = col;
                hint->target = solution_filled ? marked_value : empty_value;
                hint->is_correction = true;
                return true;
            }
        }
    }

    int8_t line[PICROSS_MAX_SIZE], next[PICROSS_MAX_SIZE];
    bool changed;
    for (uint8_t row = 0; row < size; row++) {
        for (uint8_t col = 0; col < size; col++) {
            const uint8_t cell = cells[row * stride + col];
            line[col] = cell == marked_value ? 1 : cell == empty_value ? -1 : 0;
        }
        if (!picross_solve_line(line, row_clues[row], row_counts[row], size, next, &changed) ||
            !changed) continue;
        for (uint8_t col = 0; col < size; col++) {
            if (line[col] == 0 && next[col] == 1) {
                hint->row = row;
                hint->col = col;
                hint->target = marked_value;
                hint->is_correction = false;
                return true;
            }
        }
    }

    for (uint8_t col = 0; col < size; col++) {
        for (uint8_t row = 0; row < size; row++) {
            const uint8_t cell = cells[row * stride + col];
            line[row] = cell == marked_value ? 1 : cell == empty_value ? -1 : 0;
        }
        if (!picross_solve_line(line, col_clues[col], col_counts[col], size, next, &changed) ||
            !changed) continue;
        for (uint8_t row = 0; row < size; row++) {
            if (line[row] == 0 && next[row] == 1) {
                hint->row = row;
                hint->col = col;
                hint->target = marked_value;
                hint->is_correction = false;
                return true;
            }
        }
    }

    uint8_t missing_filled = 0;
    for (uint8_t row = 0; row < size; row++)
        for (uint8_t col = 0; col < size; col++)
            if (cells[row * stride + col] == unknown_value &&
                picross_solution_cell(solution_rows[row], size, col))
                missing_filled++;

    if (missing_filled) {
        uint8_t pick = random_index % missing_filled;
        for (uint8_t row = 0; row < size; row++) {
            for (uint8_t col = 0; col < size; col++) {
                if (cells[row * stride + col] != unknown_value ||
                    !picross_solution_cell(solution_rows[row], size, col)) continue;
                if (pick-- == 0) {
                    hint->row = row;
                    hint->col = col;
                    hint->target = marked_value;
                    hint->is_correction = false;
                    return true;
                }
            }
        }
    }

    for (uint8_t row = 0; row < size; row++) {
        for (uint8_t col = 0; col < size; col++) {
            if (cells[row * stride + col] == unknown_value &&
                !picross_solution_cell(solution_rows[row], size, col)) {
                hint->row = row;
                hint->col = col;
                hint->target = empty_value;
                hint->is_correction = false;
                return true;
            }
        }
    }
    return false;
}

} // namespace picross::core
