#ifndef PICROSS_H
#define PICROSS_H

#include <stdbool.h>
#include <stdint.h>

#define PICROSS_MAX_SIZE 20

uint8_t picross_compute_clues(uint32_t filled, uint8_t size,
                              uint8_t clues[PICROSS_MAX_SIZE]);
bool picross_line_matches(uint32_t filled, uint8_t size,
                          const uint8_t *clues, uint8_t clue_count);
bool picross_solve_line(const int8_t *line, const uint8_t *clues,
                        uint8_t clue_count, uint8_t size,
                        int8_t *next_line, bool *changed);

void picross_extract_clues(const uint32_t *rows, uint8_t size,
                           uint8_t row_counts[PICROSS_MAX_SIZE],
                           uint8_t row_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE],
                           uint8_t col_counts[PICROSS_MAX_SIZE],
                           uint8_t col_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE]);
bool picross_solve_grid(uint8_t size,
                        const uint8_t row_counts[PICROSS_MAX_SIZE],
                        const uint8_t row_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE],
                        const uint8_t col_counts[PICROSS_MAX_SIZE],
                        const uint8_t col_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE],
                        int8_t grid[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE],
                        uint8_t *passes, uint8_t *first_pass_percent,
                        bool *solved);
typedef enum { PICROSS_EASY, PICROSS_MEDIUM, PICROSS_HARD } PicrossDifficulty;

bool picross_generate_puzzle(uint8_t size, uint32_t seed,
                             PicrossDifficulty difficulty,
                             uint32_t rows[PICROSS_MAX_SIZE]);

#endif
