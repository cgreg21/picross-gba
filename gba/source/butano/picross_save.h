#ifndef PICROSS_SAVE_H
#define PICROSS_SAVE_H

#include <stdint.h>
#include "picross.h"

namespace picross::save {

struct Data {
    uint8_t bytes[5 + (PICROSS_MAX_SIZE * PICROSS_MAX_SIZE + 3) / 4];
    uint8_t campaign[17];
    uint8_t stats[29];
};

void read(Data& data);
void write(const Data& data);

} // namespace picross::save

#endif
