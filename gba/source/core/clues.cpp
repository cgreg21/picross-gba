#include "picross.h"

namespace picross::core {

bool picross_line_clue_status(const uint8_t *line, uint8_t size,
                               const uint8_t *clues, uint8_t clue_count,
                               uint8_t marked_value, uint8_t unknown_value,
                               uint8_t empty_value, uint8_t *completed_clues, bool *line_complete) {
    if (!line || !clues || !completed_clues || !line_complete ||
        size == 0 || size > PICROSS_MAX_SIZE || clue_count == 0 ||
        clue_count > PICROSS_MAX_SIZE) return false;

    *line_complete = false;
    for (uint8_t i = 0; i < clue_count; i++) completed_clues[i] = 0;

    if (clue_count == 1 && clues[0] == 0) {
        bool all_crossed = true;
        for (uint8_t i = 0; i < size; i++)
            if (line[i] != empty_value) all_crossed = false;
        completed_clues[0] = all_crossed ? 1 : 0;
        *line_complete = all_crossed;
        return true;
    }

    uint8_t actual[PICROSS_MAX_SIZE];
    uint32_t bits = 0;
    for (uint8_t i = 0; i < size; i++)
        if (line[i] == marked_value) bits |= 1u << (size - 1u - i);
    uint8_t actual_count = picross_compute_clues(bits, size, actual);
    if (actual_count == clue_count) {
        bool matches = true;
        for (uint8_t i = 0; i < clue_count; i++)
            if (actual[i] != clues[i]) matches = false;
        if (matches) {
            for (uint8_t i = 0; i < clue_count; i++) completed_clues[i] = 1;
            *line_complete = true;
            return true;
        }
    }

    uint8_t clue_index = 0;
    uint8_t i = 0;
    while (i < size && clue_index < clue_count) {
        if (line[i] == unknown_value) break;
        if (line[i] != marked_value) {
            i++;
            continue;
        }
        uint8_t run = 0;
        while (i < size && line[i] == marked_value) { run++; i++; }
        if (i < size && line[i] == unknown_value) break;
        if (run == clues[clue_index]) {
            completed_clues[clue_index]++;
            clue_index++;
        } else break;
    }

    int back_clue_index = (int)clue_count - 1;
    int j = (int)size - 1;
    while (j >= 0 && back_clue_index >= clue_index) {
        if (line[j] == unknown_value) break;
        if (line[j] != marked_value) { j--; continue; }
        uint8_t run = 0;
        while (j >= 0 && line[j] == marked_value) { run++; j--; }
        if (j >= 0 && line[j] == unknown_value) break;
        if (run == clues[back_clue_index]) {
            completed_clues[back_clue_index] = 1;
            back_clue_index--;
        } else break;
    }
    return true;
}

uint8_t picross_compute_clues(uint32_t filled, uint8_t size,
                              uint8_t clues[PICROSS_MAX_SIZE]) {
    uint8_t count = 0;
    uint8_t run = 0;
    if (!clues || size == 0 || size > PICROSS_MAX_SIZE) return 0;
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
    if (!clues || size == 0 || size > PICROSS_MAX_SIZE ||
        clue_count == 0 || clue_count > size) return false;
    uint8_t count = picross_compute_clues(filled, size, expected);
    if (count != clue_count) return false;
    for (uint8_t i = 0; i < count; i++)
        if (expected[i] != clues[i]) return false;
    return true;
}

void picross_extract_clues(const uint32_t *rows, uint8_t size,
                           uint8_t row_counts[PICROSS_MAX_SIZE],
                           uint8_t row_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE],
                           uint8_t col_counts[PICROSS_MAX_SIZE],
                           uint8_t col_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE]) {
    uint32_t columns[PICROSS_MAX_SIZE] = {0};
    if (!rows || !row_counts || !row_clues || !col_counts || !col_clues ||
        size == 0 || size > PICROSS_MAX_SIZE) return;
    for (uint8_t row = 0; row < size; row++) {
        row_counts[row] = picross_compute_clues(rows[row], size, row_clues[row]);
        for (uint8_t col = 0; col < size; col++)
            if (rows[row] & (1u << (size - 1u - col)))
                columns[col] |= 1u << (size - 1u - row);
    }
    for (uint8_t col = 0; col < size; col++)
        col_counts[col] = picross_compute_clues(columns[col], size, col_clues[col]);
}

} // namespace picross::core
