#include "bn_core.h"
#include "bn_music.h"
#include "bn_sound.h"
#include "bn_music_items.h"
#include "bn_sound_items.h"
#include "picross_audio.h"

namespace picross::audio {

namespace {

constexpr bn::fixed MUSIC_VOLUME = 0.5;
constexpr bn::fixed DUCKED_VOLUME = 0.15;
// Jingles lower the music for about their length.
constexpr int DUCK_FRAMES = 100;

const bn::sound_item SOUNDS[SOUND_COUNT] = {
    bn::sound_items::sfx_move, bn::sound_items::sfx_select, bn::sound_items::sfx_back,
    bn::sound_items::sfx_fill, bn::sound_items::sfx_cross, bn::sound_items::sfx_error,
    bn::sound_items::sfx_hint, bn::sound_items::sfx_coin, bn::sound_items::sfx_win,
    bn::sound_items::sfx_lose
};

bool music_enabled = false;
bool sounds_enabled = false;
int duck_frames = 0;

}

void configure(bool music, bool sounds)
{
    sounds_enabled = sounds;
    if(! sounds)
    {
        bn::sound::stop_all();
    }

    music_enabled = music;
    if(! music && bn::music::playing())
    {
        bn::music::stop();
    }
    else if(music && ! bn::music::playing())
    {
        bn::music_items::picross_theme.play(duck_frames ? DUCKED_VOLUME : MUSIC_VOLUME);
    }
}

void play(Sound sound)
{
    if(! sounds_enabled || sound >= SOUND_COUNT)
    {
        return;
    }

    if(sound == SOUND_WIN || sound == SOUND_LOSE)
    {
        duck_frames = DUCK_FRAMES;
        if(bn::music::playing())
        {
            bn::music::set_volume(DUCKED_VOLUME);
        }
    }

    // A full channel list drops the sound instead of halting the game.
    (void) SOUNDS[sound].play_optional();
}

void hush(void)
{
    if(bn::music::playing() && ! bn::music::paused())
    {
        bn::music::pause();
    }

    bn::sound::stop_all();
    bn::core::update();
    bn::core::update();
}

void tick(void)
{
    bool playing = bn::music::playing();
    if(music_enabled && playing && bn::music::paused())
    {
        bn::music::resume();
    }

    if(duck_frames && ! --duck_frames && playing)
    {
        bn::music::set_volume(MUSIC_VOLUME);
    }
}

} // namespace picross::audio
