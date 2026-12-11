"""Composition of picross_theme.mod, an original looping dwarven-mine tune.

D dorian, 100 BPM (speed 6), 16 rows per 4/4 bar, 4 bars per pattern.
Channels: ocarina lead, harp arpeggios, bass, drum/shaker. Sections: intro,
A, A2, B, B2, A', coda; the coda resolves on D and the song loops to the intro.
"""
from audio_mod import (EFFECT_JUMP, EFFECT_SPEED, EFFECT_VIBRATO, EFFECT_VOLUME,
                       bass, drum, empty_grid, flute, harp, pack_module, period, shaker)

TEMPO = 100
SPEED = 6
LEAD, ARP, LOW, PERC = range(4)
S_FLUTE, S_HARP, S_BASS, S_DRUM, S_SHAKER = range(1, 6)
VIBRATO = 0x23

# Triads (root, third, fifth) as MIDI notes around octave 3.
CHORDS = {
    "Dm": (50, 53, 57), "G": (55, 59, 62), "C": (48, 52, 55),
    "F": (53, 57, 60), "Am": (57, 60, 64),
}
NOTE_INDEX = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}

# chords per bar, melody "note:rows" (r = rest), lead volume, percussion energy
SECTIONS = (
    ("Dm C Dm Am", "r:16 r:16 r:16 r:8 A4:2 B4:2 C5:4", 0x1C, 0),
    ("Dm G Dm C", "D5:6 C5:2 A4:4 F4:4 G4:4 B4:4 D5:6 C5:2 "
                  "A4:6 G4:2 F4:4 E4:4 E4:2 F4:2 G4:4 E4:8", 0x26, 1),
    ("F C G Dm", "A4:6 C5:2 F5:4 E5:4 E5:6 D5:2 C5:4 G4:4 "
                 "B4:4 D5:4 G5:4 F5:2 E5:2 D5:12 r:4", 0x26, 1),
    ("F C G Am", "C5:4 F5:4 A5:6 G5:2 G5:4 E5:4 C5:4 E5:4 "
                 "D5:4 G5:4 B4:6 C5:2 A4:8 C5:4 E5:4", 0x2A, 2),
    ("F G Am Am", "F5:6 E5:2 D5:4 C5:4 B4:4 D5:4 G5:8 "
                  "E5:4 C5:4 A4:4 C5:4 A4:8 B4:4 C5:4", 0x2A, 2),
    ("Dm G Dm C", "F5:6 E5:2 D5:4 A4:4 B4:4 D5:4 G5:6 F5:2 "
                  "E5:4 D5:4 C5:4 A4:4 G4:4 C5:4 E5:8", 0x28, 1),
    ("F C G Dm", "A5:6 G5:2 F5:4 C5:4 E5:4 D5:2 C5:2 G4:8 "
                 "B4:6 A4:2 G4:4 F4:4 E4:4 D4:12", 0x24, 1),
)


def midi(name):
    """'C#5' -> 73."""
    semitone = NOTE_INDEX[name[0]] + name.count("#")
    return 12 * (int(name[-1]) + 1) + semitone


def put(grid, row, channel, sample, note_period, effect=0, param=0):
    grid[row][channel][:] = [sample, note_period, effect, param]


def write_lead(grid, melody, volume):
    row = 0
    for token in melody.split():
        name, rows = token.split(":")
        rows = int(rows)
        if name == "r":
            put(grid, row, LEAD, 0, 0, EFFECT_VOLUME, 0)
        else:
            put(grid, row, LEAD, S_FLUTE, period(midi(name)), EFFECT_VOLUME, volume)
            if rows >= 8:
                for held in range(row + 4, row + rows):
                    grid[held][LEAD][2:] = [EFFECT_VIBRATO, VIBRATO]
        row += rows
    if row != 64:
        raise ValueError(f"melody fills {row} rows instead of 64: {melody}")


def write_harp(grid, bar, chord, energy):
    root, third, fifth = CHORDS[chord]
    notes = (root, fifth, root + 12, third + 12, fifth + 12, third + 12, root + 12, fifth)
    accent, soft = (0x26, 0x1A) if energy == 2 else (0x22, 0x16)
    for step, note in enumerate(notes):
        put(grid, bar * 16 + step * 2, ARP, S_HARP, period(note), EFFECT_VOLUME, accent if step == 0 else soft)


def write_bass(grid, bar, chord):
    root = CHORDS[chord][0] - 12
    for offset, note in ((0, root), (8, root + 7), (12, root)):
        put(grid, bar * 16 + offset, LOW, S_BASS, period(note, 64), EFFECT_VOLUME, 0x2C if offset == 0 else 0x24)


def write_percussion(grid, bar, energy):
    base = bar * 16
    put(grid, base, PERC, S_DRUM, period(48), EFFECT_VOLUME, 0x1C if energy == 0 else 0x24)
    if energy == 0:
        return
    put(grid, base + 8, PERC, S_DRUM, period(48), EFFECT_VOLUME, 0x1A)
    for offset in (4, 12) + ((6, 14) if energy == 2 else ()):
        put(grid, base + offset, PERC, S_SHAKER, period(60), EFFECT_VOLUME, 0x12 if offset in (4, 12) else 0x0C)


def build_pattern(chords, melody, volume, energy):
    grid = empty_grid()
    write_lead(grid, melody, volume)
    for bar, chord in enumerate(chords.split()):
        write_harp(grid, bar, chord, energy)
        write_bass(grid, bar, chord)
        write_percussion(grid, bar, energy)
    return grid


def build_mod():
    """Return the bytes of picross_theme.mod."""
    patterns = [build_pattern(*section) for section in SECTIONS]
    patterns[0][0][ARP][2:] = [EFFECT_SPEED, SPEED]
    patterns[0][0][PERC][2:] = [EFFECT_SPEED, TEMPO]
    patterns[-1][63][PERC][2:] = [EFFECT_JUMP, 0]
    samples = [flute(), harp(), bass(), drum(), shaker()]
    return pack_module("Dwarf Picross Mine", samples, patterns, list(range(len(patterns))))
