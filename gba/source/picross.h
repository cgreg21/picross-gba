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

#endif
