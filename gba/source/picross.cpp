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


void picross_campaign_profile_reset(CampaignProfile *profile) {
    if (!profile) return;
    *profile = {80, 1, 0, CampaignClass::prospector, 0, CampaignRelic::none};
}

bool picross_campaign_start(const CampaignProfile *profile, CampaignRun *run) {
    if (!profile || !run) return false;
    uint8_t max_hearts = 3;
    if (profile->selected_class == CampaignClass::warden) max_hearts++;
    if (profile->equipped_relic == CampaignRelic::ember_heart) max_hearts++;
    *run = {1, max_hearts, max_hearts,
            static_cast<uint8_t>(profile->selected_class == CampaignClass::runecaster),
            0, 2, false};
    return true;
}

bool picross_campaign_buy_boost(CampaignProfile *profile, CampaignRun *run,
                                CampaignBoost boost) {
    if (!profile || !run || !run->between_floors) return false;
    static const uint8_t costs[] = {25, 35, 30};
    uint8_t index = static_cast<uint8_t>(boost);
    if (index >= sizeof(costs)) return false;
    uint8_t cost = costs[index];
    if (profile->equipped_relic == CampaignRelic::rune_compass)
        cost = static_cast<uint8_t>((cost * 4 + 4) / 5);
    if (profile->gold < cost) return false;
    profile->gold -= cost;
    if (boost == CampaignBoost::rune_hint) run->free_hints++;
    else if (boost == CampaignBoost::iron_ward) run->ward_charges++;
    else run->reward_multiplier_halves++;
    return true;
}

bool picross_campaign_buy_relic(CampaignProfile *profile, CampaignRun *run,
                                CampaignRelic relic) {
    if (!profile || relic < CampaignRelic::mithril_pickaxe ||
        relic > CampaignRelic::ember_heart ||
        (run && !run->between_floors)) return false;
    uint8_t index = static_cast<uint8_t>(relic) - 1;
    static const uint16_t costs[] = {120, 150, 180};
    uint8_t bit = 1u << static_cast<uint8_t>(relic);
    if (profile->owned_relics & bit || profile->gold < costs[index]) return false;
    profile->gold -= costs[index];
    profile->owned_relics |= bit;
    profile->equipped_relic = relic;
    return true;
}

bool picross_campaign_select_class(CampaignProfile *profile, bool run_active, CampaignClass selected_class) {
    if (!profile || run_active || selected_class > CampaignClass::runecaster) return false;
    profile->selected_class = selected_class;
    return true;
}

bool picross_campaign_equip_relic(CampaignProfile *profile, const CampaignRun *run,
                                  CampaignRelic relic) {
    if (!profile || relic < CampaignRelic::mithril_pickaxe ||
        relic > CampaignRelic::ember_heart ||
        (run && !run->between_floors)) return false;
    if (!(profile->owned_relics & (1u << static_cast<uint8_t>(relic)))) return false;
    profile->equipped_relic = relic;
    return true;
}

bool picross_campaign_apply_mistakes(CampaignRun *run, uint8_t mistakes, bool *defeated) {
    if (!run || !defeated || run->hearts == 0) return false;
    uint8_t absorbed = run->ward_charges < mistakes ? run->ward_charges : mistakes;
    run->ward_charges -= absorbed;
    uint8_t lost = mistakes - absorbed;
    run->hearts = lost >= run->hearts ? 0 : run->hearts - lost;
    *defeated = run->hearts == 0;
    return true;
}

bool picross_campaign_complete_floor(CampaignProfile *profile, CampaignRun *run,
                                     uint8_t size, Difficulty difficulty,
                                     CampaignReward *reward) {
    if (!profile || !run || !reward || run->between_floors ||
        (size != 5 && size != 10 && size != 15 && size != 20) ||
        difficulty > Difficulty::hard || run->floor == 0) return false;
    bool boss = run->floor % 5 == 0;
    uint16_t base = 10 + size + run->floor * 2 +
                    (difficulty == Difficulty::hard ? 8 : 0) + (boss ? 25 : 0);
    uint32_t class_bonus = profile->selected_class == CampaignClass::prospector ? 1200 : 1000;
    uint32_t relic_bonus = profile->equipped_relic == CampaignRelic::mithril_pickaxe ? 1200 : 1000;
    uint32_t gold = (base * class_bonus * relic_bonus * run->reward_multiplier_halves + 1000000u) / 2000000u;
    uint8_t cleared_floor = run->floor;
    reward->gold = gold;
    reward->boss_sigils = boss ? 1 : 0;
    reward->floor = cleared_floor;
    reward->boss = boss;
    profile->gold += gold;
    if (boss) profile->boss_sigils++;
    if (profile->best_floor < cleared_floor + 1) profile->best_floor = cleared_floor + 1;
    run->floor++;
    if (run->hearts < run->max_hearts) run->hearts++;
    if (profile->selected_class == CampaignClass::runecaster && run->free_hints == 0)
        run->free_hints = 1;
    run->reward_multiplier_halves = 2;
    run->between_floors = true;
    return true;
}

static bool valid_save_size(uint8_t size) {
    return size == 5 || size == 10 || size == 15 || size == 20;
}

bool picross_save_encode(uint8_t *data, uint16_t data_size, uint8_t completed,
                         uint8_t mistakes, uint8_t grid_size, uint8_t difficulty,
                         const uint8_t *board, uint8_t stride) {
    if (!data || !board || data_size < PICROSS_SAVE_DATA_SIZE ||
        !valid_save_size(grid_size) || stride < grid_size ||
        difficulty > static_cast<uint8_t>(Difficulty::hard)) return false;

    data[0] = PICROSS_SAVE_MAGIC;
    data[1] = completed;
    data[2] = mistakes;
    data[3] = grid_size;
    data[4] = difficulty;
    for (uint16_t i = PICROSS_SAVE_HEADER_SIZE; i < data_size; i++) data[i] = 0;

    for (uint8_t row = 0; row < grid_size; row++) {
        for (uint8_t col = 0; col < grid_size; col++) {
            uint16_t index = row * grid_size + col;
            uint16_t offset = PICROSS_SAVE_HEADER_SIZE + index / 4;
            uint8_t shift = (index % 4) * 2;
            data[offset] |= (board[row * stride + col] & 3u) << shift;
        }
    }
    return true;
}

bool picross_save_decode(const uint8_t *data, uint16_t data_size,
                         uint8_t *completed, uint8_t *mistakes,
                         uint8_t *grid_size, uint8_t *difficulty,
                         uint8_t *board, uint8_t stride) {
    if (!data || !completed || !mistakes || !grid_size || !difficulty || !board ||
        data_size < PICROSS_SAVE_DATA_SIZE || data[0] != PICROSS_SAVE_MAGIC)
        return false;

    const uint8_t size = data[3];
    const uint8_t stored_difficulty = data[4];
    if (!valid_save_size(size) || stride < size ||
        stored_difficulty > static_cast<uint8_t>(Difficulty::hard)) return false;

    *completed = data[1];
    *mistakes = data[2];
    *grid_size = size;
    *difficulty = stored_difficulty;
    for (uint8_t row = 0; row < size; row++) {
        for (uint8_t col = 0; col < size; col++) {
            uint16_t index = row * size + col;
            uint16_t offset = PICROSS_SAVE_HEADER_SIZE + index / 4;
            uint8_t shift = (index % 4) * 2;
            uint8_t value = (data[offset] >> shift) & 3u;
            board[row * stride + col] = value <= 2 ? value : 0;
        }
    }
    return true;
}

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
    if (*cell == empty_value) return CellActionResult::unchanged;
    *cell = empty_value;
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

static bool block_is_clear(const int8_t *line, uint8_t start, uint8_t length) {
    for (uint8_t i = start; i < start + length; i++) {
        if (line[i] == -1) return false;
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

static uint32_t random_next(uint32_t *state) {
    *state = *state * 1664525u + 1013904223u;
    return *state;
}

static uint32_t random_below(uint32_t *state, uint32_t limit) {
    return (random_next(state) >> 8) % limit;
}

static void generate_candidate(uint8_t size, Difficulty difficulty,
                               uint32_t *state, uint32_t *rows) {
    for (uint8_t row = 0; row < size; row++) {
        uint32_t bits = 0;
        if (difficulty == Difficulty::easy || difficulty == Difficulty::medium) {
            uint8_t chance = difficulty == Difficulty::easy ? 47 : 40;
            uint8_t max_run = difficulty == Difficulty::easy
                ? (size * 55u / 100u) : (size * 35u / 100u);
            if (max_run < 2) max_run = 2;
            uint8_t col = 0;
            while (col < size) {
                if (random_below(state, 100) < chance) {
                    uint8_t run = (uint8_t)(random_below(state, max_run) + 1);
                    if (difficulty == Difficulty::easy && run < 2) run = 2;
                    if (run > size - col) run = size - col;
                    for (uint8_t i = 0; i < run; i++)
                        bits |= 1u << (size - 1u - (col + i));
                    col = (uint8_t)(col + run + 1u);
                } else col++;
            }
        } else {
            for (uint8_t col = 0; col < size; col++) {
                uint8_t chance = 37;
                if (col > 0 && (bits & (1u << (size - col)))) chance += 12;
                if (row > 0 && (rows[row - 1] & (1u << (size - 1u - col)))) chance += 12;
                if (random_below(state, 100) < chance)
                    bits |= 1u << (size - 1u - col);
            }
        }
        rows[row] = bits;
    }
}

bool picross_generate_puzzle(uint8_t size, uint32_t seed,
                             Difficulty difficulty,
                             uint32_t rows[PICROSS_MAX_SIZE]) {
    uint8_t row_counts[PICROSS_MAX_SIZE], col_counts[PICROSS_MAX_SIZE];
    uint8_t row_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE];
    uint8_t col_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE];
    int8_t solved_grid[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE];
    uint8_t passes, first_pass_percent;
    bool solved;
    if (!rows || size == 0 || size > PICROSS_MAX_SIZE || difficulty > Difficulty::hard) return false;

    uint32_t state = seed ? seed : 1;
    uint32_t mask = (1u << size) - 1u;
    int32_t best_score = -32768;
    uint32_t best_rows[PICROSS_MAX_SIZE] = {0};
    bool found = false;
    uint8_t max_attempts = size == 20 ? 110 : 85;

    for (uint8_t attempt = 0; attempt < max_attempts; attempt++) {
        uint16_t filled = 0;
        generate_candidate(size, difficulty, &state, rows);
        for (uint8_t row = 0; row < size; row++) {
            rows[row] &= mask;
            for (uint8_t col = 0; col < size; col++)
                if (rows[row] & (1u << (size - 1u - col))) filled++;
        }
        uint16_t total = size * size;
        if (filled * 100u < total * 24u || filled * 100u > total * 84u) continue;

        picross_extract_clues(rows, size, row_counts, row_clues, col_counts, col_clues);
        if (!picross_solve_grid(size, row_counts, row_clues, col_counts, col_clues,
                                solved_grid, &passes, &first_pass_percent, &solved) || !solved)
            continue;

        int32_t score;
        bool exact = false;
        if (difficulty == Difficulty::easy) {
            score = first_pass_percent * 10 - passes * 60;
            exact = passes <= 3 && first_pass_percent >= 48;
        } else if (difficulty == Difficulty::medium) {
            int32_t delta = (int32_t)first_pass_percent - 35;
            if (delta < 0) delta = -delta;
            score = 1000 - delta * 14 + (passes < 6 ? passes : 6) * 40;
            exact = passes >= 2 && first_pass_percent >= 16 && first_pass_percent <= 56;
        } else {
            score = (100 - first_pass_percent) * 10 + (passes < 12 ? passes : 12) * 90;
            exact = passes >= (size == 5 ? 2 : 4) && first_pass_percent <= 32;
        }

        if (!found || score > best_score) {
            for (uint8_t row = 0; row < size; row++) best_rows[row] = rows[row];
            best_score = score;
            found = true;
        }
        if (exact) return true;
    }

    if (found) {
        for (uint8_t row = 0; row < size; row++) rows[row] = best_rows[row];
        return true;
    }

    for (uint8_t row = 0; row < size; row++)
        rows[row] = (row % 2 == 0) ? mask : 0;
    return true;
}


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

uint32_t picross_puzzle_seed(uint32_t completed, uint8_t size, Difficulty difficulty) {
    return 0x50494352u + completed * 7919u + size * 31u +
           (uint32_t)difficulty * 997u;
}

bool picross_prepare_puzzle(uint8_t size, uint32_t seed, Difficulty difficulty,
                            uint32_t rows[PICROSS_MAX_SIZE],
                            uint8_t row_counts[PICROSS_MAX_SIZE],
                            uint8_t row_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE],
                            uint8_t col_counts[PICROSS_MAX_SIZE],
                            uint8_t col_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE]) {
    if (!rows || !row_counts || !row_clues || !col_counts || !col_clues) return false;
    if (!picross_generate_puzzle(size, seed, difficulty, rows)) return false;
    picross_extract_clues(rows, size, row_counts, row_clues, col_counts, col_clues);
    return true;
}

void picross_stats_reset(PlayerStats *stats) {
    stats->total_solved = 0;
    stats->current_streak = 0;
    for(int size = 0; size < 4; ++size)
        for(int difficulty = 0; difficulty < 3; ++difficulty)
            stats->best_seconds[size][difficulty] = PICROSS_NO_TIME;
}

bool picross_stats_decode(const uint8_t *data, uint8_t length, PlayerStats *stats) {
    if(length < PICROSS_STATS_BYTES || data[0] != 0xA5 || data[1] != 1) return false;
    stats->total_solved = static_cast<uint16_t>(data[2] | (data[3] << 8));
    stats->current_streak = data[4];
    for(int size = 0; size < 4; ++size)
        for(int difficulty = 0; difficulty < 3; ++difficulty) {
            int offset = 5 + (size * 3 + difficulty) * 2;
            stats->best_seconds[size][difficulty] =
                static_cast<uint16_t>(data[offset] | (data[offset + 1] << 8));
        }
    return true;
}

bool picross_stats_encode(const PlayerStats *stats, uint8_t *data, uint8_t length) {
    if(length < PICROSS_STATS_BYTES) return false;
    data[0] = 0xA5;
    data[1] = 1;
    data[2] = stats->total_solved & 0xFF;
    data[3] = stats->total_solved >> 8;
    data[4] = stats->current_streak;
    for(int size = 0; size < 4; ++size)
        for(int difficulty = 0; difficulty < 3; ++difficulty) {
            int offset = 5 + (size * 3 + difficulty) * 2;
            data[offset] = stats->best_seconds[size][difficulty] & 0xFF;
            data[offset + 1] = stats->best_seconds[size][difficulty] >> 8;
        }
    return true;
}

void picross_stats_record_win(PlayerStats *stats, uint8_t size, Difficulty difficulty,
                              uint32_t seconds, uint8_t mistakes) {
    int size_index = size == 5 ? 0 : size == 10 ? 1 : size == 15 ? 2 : size == 20 ? 3 : -1;
    if(size_index < 0) return;
    if(stats->total_solved < 0xFFFF) ++stats->total_solved;
    if(mistakes != 0) stats->current_streak = 0;
    else if(stats->current_streak < 0xFF) ++stats->current_streak;
    uint16_t &best = stats->best_seconds[size_index][static_cast<uint8_t>(difficulty)];
    uint16_t capped = seconds < PICROSS_NO_TIME ? static_cast<uint16_t>(seconds) : PICROSS_NO_TIME - 1;
    if(best == PICROSS_NO_TIME || capped < best) best = capped;
}

} // namespace picross::core
