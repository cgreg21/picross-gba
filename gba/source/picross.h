#ifndef PICROSS_H
#define PICROSS_H

#include <stdbool.h>
#include <stdint.h>

#define PICROSS_MAX_SIZE 20

namespace picross::core {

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

uint32_t picross_board_row_bits(const uint8_t *cells, uint8_t size,
                                uint8_t stride, uint8_t row, uint8_t marked_value);
uint32_t picross_board_column_bits(const uint8_t *cells, uint8_t size,
                                   uint8_t stride, uint8_t col, uint8_t marked_value);

bool picross_line_clue_status(const uint8_t *line, uint8_t size,
                               const uint8_t *clues, uint8_t clue_count,
                               uint8_t marked_value, uint8_t unknown_value,
                               uint8_t empty_value, uint8_t *completed_clues, bool *line_complete);

uint8_t picross_move_cursor(uint8_t position, uint8_t size, int8_t delta);

bool picross_solution_cell(uint32_t solution_row, uint8_t size, uint8_t col);
bool picross_history_push(uint8_t *history, uint8_t *count, uint8_t capacity,
                          const uint8_t *board, uint8_t size, uint8_t stride);
bool picross_history_pop(uint8_t *history, uint8_t *count, uint8_t capacity,
                         uint8_t *board, uint8_t size, uint8_t stride);
void picross_history_clear(uint8_t *undo_count, uint8_t *redo_count);
void picross_board_reset(uint8_t *cells, uint8_t size, uint8_t stride,
                         uint8_t unknown_value);
#define PICROSS_SAVE_MAGIC 0x53
#define PICROSS_SAVE_HEADER_SIZE 5
#define PICROSS_SAVE_DATA_SIZE (PICROSS_SAVE_HEADER_SIZE + (PICROSS_MAX_SIZE * PICROSS_MAX_SIZE + 3) / 4)

bool picross_save_encode(uint8_t *data, uint16_t data_size, uint8_t completed,
                         uint8_t mistakes, uint8_t grid_size, uint8_t difficulty,
                         const uint8_t *board, uint8_t stride);
bool picross_save_decode(const uint8_t *data, uint16_t data_size,
                         uint8_t *completed, uint8_t *mistakes,
                         uint8_t *grid_size, uint8_t *difficulty,
                         uint8_t *board, uint8_t stride);
enum class CellActionResult : uint8_t { unchanged, changed, mistake };
CellActionResult picross_apply_cell_action(uint8_t *cell, bool fill_action,
                                           bool solution_filled, uint8_t unknown_value,
                                           uint8_t marked_value, uint8_t empty_value);

uint8_t picross_board_progress_percent(const uint8_t *cells, uint8_t size,
                                            uint8_t stride, uint8_t unknown_value);

bool picross_board_complete(const uint8_t *cells, uint8_t size, uint8_t stride,
                           uint8_t marked_value,
                           const uint8_t row_counts[PICROSS_MAX_SIZE],
                           const uint8_t row_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE],
                           const uint8_t col_counts[PICROSS_MAX_SIZE],
                           const uint8_t col_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE]);

void picross_mark_completed_lines(uint8_t *cells, uint8_t size, uint8_t stride,
                                  uint8_t unknown_value, uint8_t marked_value,
                                  uint8_t empty_value,
                                  const uint8_t row_counts[PICROSS_MAX_SIZE],
                                  const uint8_t row_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE],
                                  const uint8_t col_counts[PICROSS_MAX_SIZE],
                                  const uint8_t col_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE]);

struct HintResult {
    uint8_t row;
    uint8_t col;
    uint8_t target;
    bool is_correction;
};

bool picross_find_smart_hint(const uint8_t *cells, const uint32_t *solution_rows,
                             uint8_t size, uint8_t stride,
                             const uint8_t row_counts[PICROSS_MAX_SIZE],
                             const uint8_t row_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE],
                             const uint8_t col_counts[PICROSS_MAX_SIZE],
                             const uint8_t col_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE],
                             uint8_t unknown_value, uint8_t marked_value,
                             uint8_t empty_value, uint8_t random_index,
                             HintResult *hint);

enum class Difficulty : uint8_t { easy, medium, hard };

enum class CampaignClass : uint8_t { prospector, warden, runecaster };
enum class CampaignRelic : uint8_t { none, mithril_pickaxe, rune_compass, ember_heart };
enum class CampaignBoost : uint8_t { rune_hint, iron_ward, lucky_ore };

struct CampaignProfile {
    uint16_t gold;
    uint8_t best_floor;
    uint8_t boss_sigils;
    CampaignClass selected_class;
    uint8_t owned_relics;
    CampaignRelic equipped_relic;
};

struct CampaignRun {
    uint8_t floor;
    uint8_t hearts;
    uint8_t max_hearts;
    uint8_t free_hints;
    uint8_t ward_charges;
    uint8_t reward_multiplier_halves;
    bool between_floors;
};

struct CampaignReward {
    uint16_t gold;
    uint8_t boss_sigils;
    uint8_t floor;
    bool boss;
};

enum class CampaignPurchaseResult : uint8_t { success, unavailable, insufficient_gold, already_owned };

void picross_campaign_profile_reset(CampaignProfile *profile);
bool picross_campaign_start(const CampaignProfile *profile, CampaignRun *run);
bool picross_campaign_buy_boost(CampaignProfile *profile, CampaignRun *run, CampaignBoost boost);
bool picross_campaign_buy_relic(CampaignProfile *profile, CampaignRun *run, CampaignRelic relic);
bool picross_campaign_select_class(CampaignProfile *profile, bool run_active, CampaignClass selected_class);
bool picross_campaign_equip_relic(CampaignProfile *profile, const CampaignRun *run,
                                  CampaignRelic relic);
bool picross_campaign_apply_mistakes(CampaignRun *run, uint8_t mistakes, bool *defeated);
bool picross_campaign_complete_floor(CampaignProfile *profile, CampaignRun *run,
                                     uint8_t size, Difficulty difficulty,
                                     CampaignReward *reward);
void picross_campaign_floor_config(uint8_t floor, uint8_t *size, Difficulty *difficulty);
uint32_t picross_campaign_seed(uint32_t nonce, uint8_t floor, uint8_t size,
                               Difficulty difficulty);



constexpr uint8_t PICROSS_STATS_BYTES = 29;
constexpr uint16_t PICROSS_NO_TIME = 0xFFFF;

struct PlayerStats {
    uint16_t total_solved;
    uint8_t current_streak;
    uint16_t best_seconds[4][3];
};

void picross_stats_reset(PlayerStats *stats);
bool picross_stats_decode(const uint8_t *data, uint8_t length, PlayerStats *stats);
bool picross_stats_encode(const PlayerStats *stats, uint8_t *data, uint8_t length);
void picross_stats_record_win(PlayerStats *stats, uint8_t size, Difficulty difficulty,
                              uint32_t seconds, uint8_t mistakes);

uint32_t picross_puzzle_seed(uint32_t completed, uint8_t size, Difficulty difficulty);

bool picross_generate_puzzle(uint8_t size, uint32_t seed,
                             Difficulty difficulty,
                             uint32_t rows[PICROSS_MAX_SIZE]);
bool picross_prepare_puzzle(uint8_t size, uint32_t seed,
                             Difficulty difficulty,
                             uint32_t rows[PICROSS_MAX_SIZE],
                             uint8_t row_counts[PICROSS_MAX_SIZE],
                             uint8_t row_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE],
                             uint8_t col_counts[PICROSS_MAX_SIZE],
                             uint8_t col_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE]);

} // namespace picross::core

#endif
