#include "bn_core.h"
#include "picross_butano.h"

extern "C" void picross_butano_init(void)
{
    bn::core::init();
}

extern "C" void picross_butano_update(void)
{
    bn::core::update();
}
