#!/usr/bin/env python3
"""Generate the Dwarf Picross music and sound effects into audio/.

Butano turns audio/picross_theme.mod into bn::music_items::picross_theme
(through Maxmod) and every audio/sfx_*.wav into bn::sound_items::sfx_*.
The music is composed in audio_music.py, the sound effects are synthesized in
audio_sfx.py; output is deterministic. Run from anywhere: python tools/generate_audio.py
"""
import sys
import wave
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from audio_music import build_mod  # noqa: E402
from audio_sfx import EFFECTS, RATE  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
OUTPUT = ROOT / "audio"
MUSIC = "picross_theme.mod"


def write_wav(path, samples):
    """Write floats in [-1, 1] as mono 8-bit unsigned PCM."""
    data = bytes(max(1, min(255, 128 + round(v * 127))) for v in samples)
    with wave.open(str(path), "wb") as out:
        out.setnchannels(1)
        out.setsampwidth(1)
        out.setframerate(RATE)
        out.writeframes(data)
    return len(data) / RATE


def main():
    OUTPUT.mkdir(exist_ok=True)
    music = build_mod()
    (OUTPUT / MUSIC).write_bytes(music)
    print(f"{MUSIC}: {len(music)} bytes")
    for name, effect in EFFECTS.items():
        path = OUTPUT / f"{name}.wav"
        seconds = write_wav(path, effect())
        print(f"{path.name}: {seconds * 1000:.0f} ms, {path.stat().st_size} bytes")


if __name__ == "__main__":
    main()
