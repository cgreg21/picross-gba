#include "picross.h"

namespace picross::core {

bool picross_history_push(uint8_t *history, uint8_t *count, uint8_t capacity,
                          const uint8_t *board, uint8_t size, uint8_t stride) {
    if (!history || !count || !board || capacity == 0 || *count > capacity ||
        size == 0 || size > PICROSS_MAX_SIZE || stride < size) return false;

    if (*count == capacity) {
        for (uint8_t i = 1; i < capacity; i++)
            for (uint8_t row = 0; row < size; row++)
                for (uint8_t col = 0; col < size; col++)
                    history[(i - 1) * PICROSS_MAX_SIZE * PICROSS_MAX_SIZE +
                            row * PICROSS_MAX_SIZE + col] =
                        history[i * PICROSS_MAX_SIZE * PICROSS_MAX_SIZE +
                                row * PICROSS_MAX_SIZE + col];
        (*count)--;
    }

    uint8_t *snapshot = history + *count * PICROSS_MAX_SIZE * PICROSS_MAX_SIZE;
    for (uint8_t row = 0; row < size; row++)
        for (uint8_t col = 0; col < size; col++)
            snapshot[row * PICROSS_MAX_SIZE + col] = board[row * stride + col];
    (*count)++;
    return true;
}

bool picross_history_pop(uint8_t *history, uint8_t *count, uint8_t capacity,
                         uint8_t *board, uint8_t size, uint8_t stride) {
    if (!history || !count || !board || *count == 0 || *count > capacity ||
        size == 0 || size > PICROSS_MAX_SIZE || stride < size) return false;

    const uint8_t *snapshot = history + (--(*count)) * PICROSS_MAX_SIZE * PICROSS_MAX_SIZE;
    for (uint8_t row = 0; row < size; row++)
        for (uint8_t col = 0; col < size; col++)
            board[row * stride + col] = snapshot[row * PICROSS_MAX_SIZE + col];
    return true;
}

void picross_history_clear(uint8_t *undo_count, uint8_t *redo_count) {
    if (!undo_count || !redo_count) return;
    *undo_count = 0;
    *redo_count = 0;
}

void picross_board_reset(uint8_t *cells, uint8_t size, uint8_t stride,
                         uint8_t unknown_value) {
    if (!cells || size == 0 || size > PICROSS_MAX_SIZE || stride < size) return;
    for (uint8_t row = 0; row < size; row++)
        for (uint8_t col = 0; col < size; col++)
            cells[row * stride + col] = unknown_value;
}

uint8_t picross_move_cursor(uint8_t position, uint8_t size, int8_t delta) {
    if (size == 0 || size > PICROSS_MAX_SIZE || position >= size) return 0;
    int next = (int)position + delta;
    if (next < 0) next += size;
    else if (next >= size) next -= size;
    return (uint8_t)next;
}

bool picross_solution_cell(uint32_t solution_row, uint8_t size, uint8_t col) {
    if (size == 0 || size > PICROSS_MAX_SIZE || col >= size) return false;
    return (solution_row & (1u << (size - 1u - col))) != 0;
}

CellActionResult picross_apply_cell_action(uint8_t *cell, bool fill_action,
                                           bool solution_filled, uint8_t unknown_value,
                                           uint8_t marked_value, uint8_t empty_value) {
    if (!cell) return CellActionResult::unchanged;
    if (fill_action) {
        if (*cell != unknown_value) return CellActionResult::unchanged;
        if (!solution_filled) {
            *cell = empty_value;
            return CellActionResult::mistake;
        }
        *cell = marked_value;
        return CellActionResult::changed;
    }
    // Marks are always correct (wrong fills become mistakes), so a cross never
    // erases them; crossing a crossed cell clears it again.
    if (*cell == marked_value) return CellActionResult::unchanged;
    *cell = *cell == empty_value ? unknown_value : empty_value;
    return CellActionResult::changed;
}

uint32_t picross_board_row_bits(const uint8_t *cells, uint8_t size,
                                uint8_t stride, uint8_t row, uint8_t marked_value) {
    if (!cells || size == 0 || size > PICROSS_MAX_SIZE ||
        stride < size || row >= size) return 0;
    uint32_t bits = 0;
    for (uint8_t col = 0; col < size; col++)
        if (cells[row * stride + col] == marked_value)
            bits |= 1u << (size - 1u - col);
    return bits;
}

uint32_t picross_board_column_bits(const uint8_t *cells, uint8_t size,
                                   uint8_t stride, uint8_t col, uint8_t marked_value) {
    if (!cells || size == 0 || size > PICROSS_MAX_SIZE ||
        stride < size || col >= size) return 0;
    uint32_t bits = 0;
    for (uint8_t row = 0; row < size; row++)
        if (cells[row * stride + col] == marked_value)
            bits |= 1u << (size - 1u - row);
    return bits;
}

uint8_t picross_board_progress_percent(const uint8_t *cells, uint8_t size,
                                            uint8_t stride, uint8_t unknown_value) {
    if (!cells || size == 0 || size > PICROSS_MAX_SIZE || stride < size) return 0;
    uint16_t resolved = 0;
    for (uint8_t row = 0; row < size; row++)
        for (uint8_t col = 0; col < size; col++)
            if (cells[row * stride + col] != unknown_value) resolved++;
    return static_cast<uint8_t>(resolved * 100u / (size * size));
}

bool picross_board_complete(const uint8_t *cells, uint8_t size, uint8_t stride,
                           uint8_t marked_value,
                           const uint8_t row_counts[PICROSS_MAX_SIZE],
                           const uint8_t row_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE],
                           const uint8_t col_counts[PICROSS_MAX_SIZE],
                           const uint8_t col_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE]) {
    if (!cells || !row_counts || !row_clues || !col_counts || !col_clues ||
        size == 0 || size > PICROSS_MAX_SIZE || stride < size) return false;

    for (uint8_t row = 0; row < size; row++) {
        uint32_t bits = picross_board_row_bits(cells, size, stride, row, marked_value);
        if (!picross_line_matches(bits, size, row_clues[row], row_counts[row])) return false;
    }
    for (uint8_t col = 0; col < size; col++) {
        uint32_t bits = picross_board_column_bits(cells, size, stride, col, marked_value);
        if (!picross_line_matches(bits, size, col_clues[col], col_counts[col])) return false;
    }
    return true;
}

void picross_mark_completed_lines(uint8_t *cells, uint8_t size, uint8_t stride,
                                  uint8_t unknown_value, uint8_t marked_value,
                                  uint8_t empty_value,
                                  const uint8_t row_counts[PICROSS_MAX_SIZE],
                                  const uint8_t row_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE],
                                  const uint8_t col_counts[PICROSS_MAX_SIZE],
                                  const uint8_t col_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE]) {
    if (!cells || !row_counts || !row_clues || !col_counts || !col_clues ||
        size == 0 || size > PICROSS_MAX_SIZE || stride < size) return;

    for (uint8_t row = 0; row < size; row++) {
        uint32_t bits = picross_board_row_bits(cells, size, stride, row, marked_value);
        if (!picross_line_matches(bits, size, row_clues[row], row_counts[row])) continue;
        for (uint8_t col = 0; col < size; col++) {
            uint8_t *cell = &cells[row * stride + col];
            if (*cell == unknown_value) *cell = empty_value;
        }
    }

    for (uint8_t col = 0; col < size; col++) {
        uint32_t bits = picross_board_column_bits(cells, size, stride, col, marked_value);
        if (!picross_line_matches(bits, size, col_clues[col], col_counts[col])) continue;
        for (uint8_t row = 0; row < size; row++) {
            uint8_t *cell = &cells[row * stride + col];
            if (*cell == unknown_value) *cell = empty_value;
        }
    }
}

} // namespace picross::core
