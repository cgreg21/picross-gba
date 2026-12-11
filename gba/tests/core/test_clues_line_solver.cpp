#include "test_common.h"

void test_line_clue_status(void) {
    const uint8_t clues[] = {2, 1};
    uint8_t completed[3] = {0};
    bool line_complete = false;
    const uint8_t front[] = {1, 1, 2, 0, 0};
    assert(picross::core::picross_line_clue_status(front, 5, clues, 2, 1, 0,
        2, completed, &line_complete));
    assert(completed[0] == 1 && completed[1] == 0 && !line_complete);

    const uint8_t back[] = {0, 0, 2, 1, 1};
    const uint8_t back_clues[] = {1, 2};
    assert(picross::core::picross_line_clue_status(back, 5, back_clues, 2, 1, 0, 2,
        completed, &line_complete));
    assert(completed[0] == 0 && completed[1] == 1 && !line_complete);

    const uint8_t solved[] = {1, 1, 2, 1, 2};
    assert(picross::core::picross_line_clue_status(solved, 5, clues, 2, 1, 0, 2,
        completed, &line_complete));
    assert(completed[0] == 1 && completed[1] == 1 && line_complete);

    const uint8_t empty_clue[] = {0};
    const uint8_t crossed[] = {2, 2, 2};
    assert(picross::core::picross_line_clue_status(crossed, 3, empty_clue, 1, 1, 0, 2,
        completed, &line_complete));
    assert(completed[0] == 1 && line_complete);
    assert(!picross::core::picross_line_clue_status(NULL, 5, clues, 2, 1, 0, 2,
        completed, &line_complete));
}

void test_compute_clues(void) {
    uint8_t clues[PICROSS_MAX_SIZE];
    const uint8_t count = picross::core::picross_compute_clues(0x319u, 10, clues);
    assert(count == 3 && clues[0] == 2 && clues[1] == 2 && clues[2] == 1);
}

void test_line_matches(void) {
    const uint8_t clues[] = {2, 2, 1};
    assert(picross::core::picross_line_matches(0x319u, 10, clues, 3));
    assert(!picross::core::picross_line_matches(0x31Du, 10, clues, 3));
}

void test_forced_middle_cell(void) {
    const int8_t line[] = {0, 0, 0, 0, 0};
    const uint8_t clues[] = {3};
    int8_t next[PICROSS_MAX_SIZE]; bool changed = false;
    assert(picross::core::picross_solve_line(line, clues, 1, 5, next, &changed));
    assert(changed && next[2] == 1);
    assert(next[0] == 0 && next[1] == 0 && next[3] == 0 && next[4] == 0);
}

void test_propagate_known_cell(void) {
    const int8_t line[] = {1, 0, 0, 0, 0};
    const uint8_t clues[] = {3};
    const int8_t expected[] = {1, 1, 1, -1, -1};
    int8_t next[PICROSS_MAX_SIZE]; bool changed = false;
    assert(picross::core::picross_solve_line(line, clues, 1, 5, next, &changed));
    assert(changed);
    for (int i = 0; i < 5; i++) assert(next[i] == expected[i]);
}

void test_empty_line(void) {
    const int8_t line[] = {0, 0, 0, 0, 0};
    const uint8_t clues[] = {0};
    int8_t next[PICROSS_MAX_SIZE]; bool changed = false;
    assert(picross::core::picross_solve_line(line, clues, 1, 5, next, &changed));
    assert(changed);
    for (int i = 0; i < 5; i++) assert(next[i] == -1);
}

void test_invalid_line(void) {
    const int8_t line[] = {1, 0, 0, 0, 0};
    const uint8_t clues[] = {0};
    int8_t next[PICROSS_MAX_SIZE]; bool changed = false;
    assert(!picross::core::picross_solve_line(line, clues, 1, 5, next, &changed));
}

void test_reject_invalid_solver_inputs(void) {
    const int8_t line[] = {0, 0, 0, 0, 0};
    const uint8_t too_many_clues[PICROSS_MAX_SIZE + 1] = {1};
    const uint8_t zero_in_sequence[] = {2, 0};
    int8_t next[PICROSS_MAX_SIZE];
    uint8_t computed[PICROSS_MAX_SIZE];
    bool changed = false;

    assert(!picross::core::picross_solve_line(line, too_many_clues, PICROSS_MAX_SIZE + 1,
                               5, next, &changed));
    assert(!picross::core::picross_solve_line(line, zero_in_sequence, 2, 5, next, &changed));
    assert(picross::core::picross_compute_clues(0, 0, computed) == 0);
    assert(!picross::core::picross_line_matches(0, 0, zero_in_sequence, 1));
    assert(picross::core::picross_compute_clues(0, 5, NULL) == 0);
    assert(!picross::core::picross_line_matches(0, 5, NULL, 1));
    assert(!picross::core::picross_solve_line(NULL, zero_in_sequence, 2, 5, next, &changed));
    assert(!picross::core::picross_solve_line(line, NULL, 2, 5, next, &changed));
    assert(!picross::core::picross_solve_line(line, zero_in_sequence, 2, 5, NULL, &changed));
    assert(!picross::core::picross_solve_line(line, zero_in_sequence, 2, 5, next, NULL));
}

static bool brute_line_matches(uint32_t filled, uint8_t size,
                                const uint8_t *clues, uint8_t clue_count) {
    uint8_t actual[PICROSS_MAX_SIZE];
    uint8_t count = picross::core::picross_compute_clues(filled, size, actual);
    if (count != clue_count) return false;
    for (uint8_t i = 0; i < count; i++)
        if (actual[i] != clues[i]) return false;
    return true;
}

void test_exhaustive_line_solver(void) {
    for (uint8_t size = 1; size <= 6; size++) {
        uint32_t line_states = 1;
        for (uint8_t i = 0; i < size; i++) line_states *= 3;
        uint32_t patterns = 1u << size;

        for (uint32_t target = 0; target < patterns; target++) {
            uint8_t clues[PICROSS_MAX_SIZE];
            uint8_t clue_count = picross::core::picross_compute_clues(target, size, clues);

            for (uint32_t state = 0; state < line_states; state++) {
                int8_t line[PICROSS_MAX_SIZE], next[PICROSS_MAX_SIZE];
                int8_t expected[PICROSS_MAX_SIZE];
                uint32_t encoded = state, solution_count = 0;
                uint32_t filled_count[PICROSS_MAX_SIZE] = {0};
                bool changed = false, expected_changed = false;

                for (uint8_t i = 0; i < size; i++) {
                    uint8_t cell = encoded % 3;
                    encoded /= 3;
                    line[i] = cell == 0 ? 0 : (cell == 1 ? -1 : 1);
                    expected[i] = line[i];
                }

                for (uint32_t candidate = 0; candidate < patterns; candidate++) {
                    bool compatible = true;
                    for (uint8_t i = 0; i < size; i++) {
                        bool filled = (candidate & (1u << (size - 1u - i))) != 0;
                        if ((line[i] == 1 && !filled) || (line[i] == -1 && filled)) {
                            compatible = false;
                            break;
                        }
                    }
                    if (!compatible || !brute_line_matches(candidate, size, clues, clue_count))
                        continue;
                    solution_count++;
                    for (uint8_t i = 0; i < size; i++)
                        if (candidate & (1u << (size - 1u - i))) filled_count[i]++;
                }

                bool solver_ok = picross::core::picross_solve_line(line, clues, clue_count, size, next, &changed);
                if (solver_ok != (solution_count != 0)) {
                    fprintf(stderr, "solver mismatch: size=%u target=%lu state=%lu solutions=%lu clues=",
                            size, (unsigned long)target, (unsigned long)state,
                            (unsigned long)solution_count);
                    for (uint8_t i = 0; i < clue_count; i++) fprintf(stderr, "%u,", clues[i]);
                    fputc('\n', stderr);
                }
                assert(solver_ok == (solution_count != 0));
                if (solution_count == 0) continue;

                for (uint8_t i = 0; i < size; i++) {
                    if (line[i] != 0) continue;
                    if (filled_count[i] == solution_count) expected[i] = 1;
                    else if (filled_count[i] == 0) expected[i] = -1;
                    if (expected[i] != 0) expected_changed = true;
                }
                assert(changed == expected_changed);
                for (uint8_t i = 0; i < size; i++) assert(next[i] == expected[i]);
            }
        }
    }
}
