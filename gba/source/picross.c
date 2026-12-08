#include "picross.h"

uint8_t picross_compute_clues(uint32_t filled, uint8_t size,
                              uint8_t clues[PICROSS_MAX_SIZE]) {
    uint8_t count = 0;
    uint8_t run = 0;

    for (uint8_t i = 0; i < size; i++) {
        if (filled & (1u << (size - 1u - i))) {
            run++;
        } else if (run > 0) {
            clues[count++] = run;
            run = 0;
        }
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

    for (uint8_t i = 0; i < count; i++) {
        if (expected[i] != clues[i]) return false;
    }

    return true;
}
