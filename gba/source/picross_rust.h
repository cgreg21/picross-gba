#ifndef PICROSS_RUST_H
#define PICROSS_RUST_H

#include <stdbool.h>
#include <stdint.h>

bool picross_rs_line_matches(uint32_t bits, uint8_t size,
                             const uint8_t *clues, uint8_t clue_count);
bool picross_rs_prepare_puzzle(
    uint8_t size, uint32_t seed, uint8_t difficulty,
    uint32_t rows[20], uint8_t row_counts[20], uint8_t row_clues[20][20],
    uint8_t col_counts[20], uint8_t col_clues[20][20]);

#endif
