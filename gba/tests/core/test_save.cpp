#include "test_common.h"

void test_save_round_trip(void) {
    uint8_t data[PICROSS_SAVE_DATA_SIZE] = {0};
    uint8_t board[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE] = {{0}};
    uint8_t restored[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE] = {{0}};
    uint8_t completed = 0, mistakes = 0, size = 0, difficulty = 0;

    board[0][0] = 1;
    board[0][1] = 2;
    board[4][4] = 1;
    assert(picross::core::picross_save_encode(data, sizeof(data), 7, 3, 5, 2,
        &board[0][0], PICROSS_MAX_SIZE));
    assert(data[0] == PICROSS_SAVE_MAGIC);
    assert(picross::core::picross_save_decode(data, sizeof(data), &completed,
        &mistakes, &size, &difficulty, &restored[0][0], PICROSS_MAX_SIZE));
    assert(completed == 7 && mistakes == 3 && size == 5 && difficulty == 2);
    for (uint8_t row = 0; row < size; row++)
        for (uint8_t col = 0; col < size; col++)
            assert(board[row][col] == restored[row][col]);
}

void test_save_rejects_invalid_data(void) {
    uint8_t data[PICROSS_SAVE_DATA_SIZE] = {0};
    uint8_t board[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE] = {{0}};
    uint8_t completed = 0, mistakes = 0, size = 0, difficulty = 0;
    assert(!picross::core::picross_save_encode(data, sizeof(data), 0, 0, 7, 0,
        &board[0][0], PICROSS_MAX_SIZE));
    assert(!picross::core::picross_save_encode(data, sizeof(data) - 1, 0, 0, 5, 0,
        &board[0][0], PICROSS_MAX_SIZE));
    assert(!picross::core::picross_save_decode(data, sizeof(data), &completed,
        &mistakes, &size, &difficulty, &board[0][0], PICROSS_MAX_SIZE));
    data[0] = PICROSS_SAVE_MAGIC;
    data[3] = 7;
    assert(!picross::core::picross_save_decode(data, sizeof(data), &completed,
        &mistakes, &size, &difficulty, &board[0][0], PICROSS_MAX_SIZE));
    data[3] = 5;
    data[4] = 3;
    assert(!picross::core::picross_save_decode(data, sizeof(data), &completed,
        &mistakes, &size, &difficulty, &board[0][0], PICROSS_MAX_SIZE));
}
