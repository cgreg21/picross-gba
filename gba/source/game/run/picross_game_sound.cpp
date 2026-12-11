#include "picross_game.h"
#include "picross_butano.h"

namespace audio = picross::audio;
namespace save = picross::save;

void PicrossGame::sfx(audio::Sound sound)
{
    audio::play(sound);
    sounded = true;
}

// Generic menu feedback, after the screen handled its input: screen changes
// confirm (or cancel with B), cursor and page changes tick. Screens that
// already played a more specific sound this frame are left alone.
void PicrossGame::menu_sound(Screen before, uint8_t old_selection, uint8_t old_page)
{
    if(sounded)
    {
        return;
    }

    if(screen != before)
    {
        sfx(pressed & KEY_B ? audio::SOUND_BACK : audio::SOUND_SELECT);
    }
    else if(selection != old_selection || page != old_page)
    {
        sfx(audio::SOUND_MOVE);
    }
}

void PicrossGame::apply_audio()
{
    audio::configure(! (audio_mute & save::AUDIO_MUTE_MUSIC), ! (audio_mute & save::AUDIO_MUTE_SOUNDS));
}
