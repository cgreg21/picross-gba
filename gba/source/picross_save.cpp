#include "bn_sram.h"
#include "picross_save.h"

void picross_save_read(PicrossSaveData& data)
{
    bn::sram::read(data);
}

void picross_save_write(const PicrossSaveData& data)
{
    bn::sram::write(data);
}
