#include "test_common.h"

void test_player_stats(void) {
    using picross::core::Difficulty;
    picross::core::PlayerStats stats;
    uint8_t data[picross::core::PICROSS_STATS_BYTES];
    picross::core::picross_stats_reset(&stats);
    assert(stats.total_solved == 0);
    assert(stats.best_seconds[0][0] == picross::core::PICROSS_NO_TIME);

    picross::core::picross_stats_record_win(&stats, 5, Difficulty::easy, 30, 0);
    picross::core::picross_stats_record_win(&stats, 5, Difficulty::easy, 20, 0);
    picross::core::picross_stats_record_win(&stats, 5, Difficulty::easy, 40, 1);
    assert(stats.total_solved == 3);
    assert(stats.current_streak == 0);
    assert(stats.best_seconds[0][0] == 20);

    picross::core::picross_stats_record_win(&stats, 20, Difficulty::hard, 500, 0);
    assert(stats.best_seconds[3][2] == 500);
    assert(stats.current_streak == 1);

    picross::core::picross_stats_record_win(&stats, 7, Difficulty::easy, 1, 0);
    assert(stats.total_solved == 4);
    assert(stats.best_seconds[0][0] == 20);

    assert(picross::core::picross_stats_encode(&stats, data, sizeof(data)));
    assert(data[0] == 0xA5);
    picross::core::PlayerStats decoded;
    assert(picross::core::picross_stats_decode(data, sizeof(data), &decoded));
    assert(decoded.total_solved == 4);
    assert(decoded.current_streak == 1);
    assert(decoded.best_seconds[3][2] == 500);

    data[0] = 0;
    assert(!picross::core::picross_stats_decode(data, sizeof(data), &decoded));
    assert(!picross::core::picross_stats_decode(data, 3, &decoded));
}
