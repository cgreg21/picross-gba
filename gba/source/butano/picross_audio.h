#ifndef PICROSS_AUDIO_H
#define PICROSS_AUDIO_H

#include <stdint.h>

// Music and sound effects. The ROM plays the Maxmod items generated from
// gba/audio by gba/tools/generate_audio.py (picross_audio.cpp); the host
// simulator only counts the sounds.
namespace picross::audio {

enum Sound : uint8_t {
    SOUND_MOVE, SOUND_SELECT, SOUND_BACK, SOUND_FILL, SOUND_CROSS,
    SOUND_ERROR, SOUND_HINT, SOUND_COIN, SOUND_WIN, SOUND_LOSE, SOUND_COUNT
};

// The background theme loops while music is enabled; sounds are dropped
// while sound effects are disabled.
void configure(bool music, bool sounds);
void play(Sound sound);
// Silences everything before the game loop blocks (puzzle generation) so the
// mixing buffer does not repeat; takes two frames. Music resumes at tick().
void hush(void);
// Called once per frame by picross::butano::update().
void tick(void);

} // namespace picross::audio

#endif
