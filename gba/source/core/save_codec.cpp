#include "picross.h"

namespace picross::core {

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

} // namespace picross::core
