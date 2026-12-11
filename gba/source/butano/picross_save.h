#ifndef PICROSS_SAVE_H
#define PICROSS_SAVE_H

#include <stdint.h>
#include "picross.h"

namespace picross::save {

// SRAM image written at offset 0. Fields are appended only, so older saves
// keep loading. Board slots use the core save codec (magic 0x53, index,
// mistakes, size, difficulty, 2 bits per cell row-major).
struct Data {
    uint8_t bytes[PICROSS_SAVE_DATA_SIZE];      // free play board slot
    uint8_t campaign[17];                       // expedition profile and run
    uint8_t stats[picross::core::PICROSS_STATS_BYTES];
    uint8_t run_board[PICROSS_SAVE_DATA_SIZE];  // expedition board slot
    uint8_t extra[24];                          // see ExtraField
};

enum Offset : int {
    FREE_BOARD_OFFSET = 0,
    CAMPAIGN_OFFSET = 105,
    STATS_OFFSET = 122,
    RUN_BOARD_OFFSET = 151,
    EXTRA_OFFSET = 256,
    DATA_SIZE = 280
};

// Byte indexes inside Data::extra. Two-byte values are little endian.
// Per-mode fields store free play first, then expedition.
enum ExtraField : int {
    EXTRA_MAGIC = 0,             // EXTRA_MAGIC_VALUE when valid
    EXTRA_VERSION = 1,
    EXTRA_NONCE = 2,             // uint32 expedition run nonce
    EXTRA_SECONDS = 6,           // uint16 free, uint16 expedition
    EXTRA_HINTS = 10,            // uint8 free, uint8 expedition (hints used)
    EXTRA_CURSOR = 12,           // x, y free, x, y expedition
    EXTRA_OPTION_SIZE = 16,      // free play grid size index 0..3
    EXTRA_OPTION_DIFFICULTY = 17,// free play difficulty 0..2
    EXTRA_OPTION_AUDIO = 18      // AUDIO_MUTE_* bits (0: music and sounds on)
};

enum AudioMute : uint8_t {
    AUDIO_MUTE_MUSIC = 1,
    AUDIO_MUTE_SOUNDS = 2
};

constexpr uint8_t EXTRA_MAGIC_VALUE = 0xE1;
constexpr uint8_t EXTRA_VERSION_VALUE = 1;

static_assert(sizeof(Data) == DATA_SIZE, "SRAM layout changed");

void read(Data& data);
void write(const Data& data);

} // namespace picross::save

#endif
