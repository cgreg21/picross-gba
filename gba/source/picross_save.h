#ifndef PICROSS_SAVE_H
#define PICROSS_SAVE_H

#include <stdint.h>
#include "picross.h"

struct PicrossSaveData {
    uint8_t bytes[5 + (PICROSS_MAX_SIZE * PICROSS_MAX_SIZE + 3) / 4];
};

void picross_save_read(PicrossSaveData& data);
void picross_save_write(const PicrossSaveData& data);

#endif
