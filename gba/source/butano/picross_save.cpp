#include "bn_sram.h"
#include "picross_save.h"

namespace picross::save {

void read(Data& data)
{
    bn::sram::read(data);
}

void write(const Data& data)
{
    bn::sram::write(data);
}

} // namespace picross::save
