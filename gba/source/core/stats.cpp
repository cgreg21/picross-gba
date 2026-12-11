#include "picross.h"

namespace picross::core {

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
