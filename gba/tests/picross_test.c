#include "picross.h"

#include <assert.h>
#include <stdio.h>

static void test_compute_clues(void) {
    uint8_t clues[PICROSS_MAX_SIZE];
    const uint8_t count = picross_compute_clues(0x319u, 10, clues);

    assert(count == 3);
    assert(clues[0] == 2);
    assert(clues[1] == 2);
    assert(clues[2] == 1);
}

static void test_line_matches(void) {
    const uint8_t clues[] = {2, 2, 1};

    assert(picross_line_matches(0x319u, 10, clues, 3));
    assert(!picross_line_matches(0x31Du, 10, clues, 3));
}

static void test_forced_middle_cell(void) {
    const int8_t line[] = {0, 0, 0, 0, 0};
    const uint8_t clues[] = {3};
    int8_t next[PICROSS_MAX_SIZE];
    bool changed = false;

    assert(picross_solve_line(line, clues, 1, 5, next, &changed));
    assert(changed);
    assert(next[0] == 0);
    assert(next[1] == 0);
    assert(next[2] == 1);
    assert(next[3] == 0);
    assert(next[4] == 0);
}

static void test_propagate_known_cell(void) {
    const int8_t line[] = {1, 0, 0, 0, 0};
    const uint8_t clues[] = {3};
    const int8_t expected[] = {1, 1, 1, -1, -1};
    int8_t next[PICROSS_MAX_SIZE];
    bool changed = false;

    assert(picross_solve_line(line, clues, 1, 5, next, &changed));
    assert(changed);
    for (int i = 0; i < 5; i++) assert(next[i] == expected[i]);
}

static void test_empty_line(void) {
    const int8_t line[] = {0, 0, 0, 0, 0};
    const uint8_t clues[] = {0};
    int8_t next[PICROSS_MAX_SIZE];
    bool changed = false;

    assert(picross_solve_line(line, clues, 1, 5, next, &changed));
    assert(changed);
    for (int i = 0; i < 5; i++) assert(next[i] == -1);
}

static void test_invalid_line(void) {
    const int8_t line[] = {1, 0, 0, 0, 0};
    const uint8_t clues[] = {0};
    int8_t next[PICROSS_MAX_SIZE];
    bool changed = false;

    assert(!picross_solve_line(line, clues, 1, 5, next, &changed));
}

int main(void) {
    test_compute_clues();
    test_line_matches();
    test_forced_middle_cell();
    test_propagate_known_cell();
    test_empty_line();
    test_invalid_line();
    puts("Picross core tests passed.");
    return 0;
}
