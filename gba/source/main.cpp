#include "bn_core.h"
#include "picross_game.h"

int main()
{
    bn::core::init();
    picross_game_run();
    return 0;
}
