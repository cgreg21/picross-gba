#include <new>
#include "picross_game.h"

#ifdef PICROSS_HOST
    #define PICROSS_EWRAM_BSS
#else
    #include "bn_common.h"
    #define PICROSS_EWRAM_BSS BN_DATA_EWRAM_BSS
#endif

namespace
{
    // The game state (about 15 KB with the undo history) does not fit in IWRAM.
    alignas(PicrossGame) PICROSS_EWRAM_BSS char game_buffer[sizeof(PicrossGame)];
}

int main()
{
    PicrossGame* game = ::new(static_cast<void*>(game_buffer)) PicrossGame();
    game->run();
    return 0;
}
