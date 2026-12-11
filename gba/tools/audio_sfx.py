"""Procedural UI sound effects for Dwarf Picross.

Used by generate_audio.py. Every effect is a list of floats in [-1, 1] at RATE
Hz, synthesized deterministically (noise uses seeded generators).
"""
import math
import random

RATE = 16000


def buffer(seconds):
    return [0.0] * int(RATE * seconds)


def wave(shape, phase):
    x = 2 * math.pi * phase
    if shape == "tri":
        return 2 / math.pi * math.asin(math.sin(x))
    if shape == "square":
        return math.tanh(2.5 * math.sin(x)) / math.tanh(2.5)
    if shape == "bell":
        return (math.sin(x) + 0.35 * math.sin(2.76 * x)) / 1.35
    if shape == "flute":
        return (math.sin(x) + 0.2 * math.sin(2 * x)) / 1.2
    return math.sin(x)


def tone(buf, start, seconds, freq, amp=1.0, decay=0.0, shape="sine", glide=None, vibrato=0.0):
    """Add a note with a 2 ms attack, exponential decay and a 4 ms release."""
    first, count = int(start * RATE), int(seconds * RATE)
    count = min(count, len(buf) - first)
    phase = 0.0
    for i in range(count):
        t = i / RATE
        f = freq if glide is None else freq * (glide / freq) ** (i / count)
        phase += f * (1 + vibrato * math.sin(2 * math.pi * 5.5 * t)) / RATE
        env = amp * min(1.0, t / 0.002) * math.exp(-decay * t) * min(1.0, (count - i) / (0.004 * RATE))
        buf[first + i] += env * wave(shape, phase)


def noise(buf, start, seconds, amp, decay, seed, smooth=1.0, highpass=False):
    """Add a decaying noise burst; `smooth` < 1 low-passes it."""
    rng = random.Random(seed)
    first, count = int(start * RATE), int(seconds * RATE)
    low = 0.0
    for i in range(min(count, len(buf) - first)):
        raw = rng.random() * 2 - 1
        low += smooth * (raw - low)
        value = raw - low if highpass else low
        buf[first + i] += amp * math.exp(-decay * i / RATE) * value


def lowpass(buf, smooth):
    low = 0.0
    for i, value in enumerate(buf):
        low += smooth * (value - low)
        buf[i] = low
    return buf


def finish(buf, peak):
    """Short fades against clicks, then normalize to `peak`."""
    fade_in, fade_out = int(0.001 * RATE), int(0.006 * RATE)
    n = len(buf)
    for i in range(n):
        buf[i] *= min(1.0, i / fade_in, (n - 1 - i) / fade_out)
    top = max(abs(v) for v in buf) or 1.0
    return [v / top * peak for v in buf]


def sfx_move():
    buf = buffer(0.04)
    tone(buf, 0, 0.04, 1250, 1.0, decay=70)
    tone(buf, 0, 0.04, 2500, 0.2, decay=120)
    return finish(buf, 0.4)


def sfx_select():
    buf = buffer(0.12)
    tone(buf, 0, 0.055, 880, 1.0, decay=20, shape="tri")
    tone(buf, 0.05, 0.07, 1318.5, 1.0, decay=18, shape="tri")
    tone(buf, 0.05, 0.07, 2637, 0.2, decay=30)
    return finish(buf, 0.55)


def sfx_back():
    buf = buffer(0.1)
    tone(buf, 0, 0.1, 700, 1.0, decay=15, shape="tri", glide=440)
    return finish(buf, 0.5)


def sfx_fill():
    buf = buffer(0.07)
    noise(buf, 0, 0.012, 1.0, 300, seed=1, smooth=0.5, highpass=True)
    tone(buf, 0, 0.06, 2650, 0.5, decay=70)
    tone(buf, 0, 0.06, 3900, 0.3, decay=90)
    tone(buf, 0, 0.07, 190, 0.6, decay=60)
    return finish(buf, 0.7)


def sfx_cross():
    buf = buffer(0.06)
    noise(buf, 0, 0.03, 0.8, 120, seed=2, smooth=0.15)
    tone(buf, 0, 0.06, 330, 0.6, decay=70, shape="tri")
    return finish(buf, 0.45)


def sfx_error():
    buf = buffer(0.2)
    tone(buf, 0, 0.2, 110, 1.0, decay=8, shape="square", glide=85)
    tone(buf, 0, 0.2, 116.5, 0.8, decay=8, shape="square", glide=90)
    noise(buf, 0, 0.08, 0.5, 40, seed=3, smooth=0.05)
    return finish(lowpass(buf, 0.25), 0.6)


def sfx_hint():
    buf = buffer(0.3)
    for i, freq in enumerate((1174.7, 1480.0, 1760.0, 2349.3)):
        start = 0.05 * i
        tone(buf, start, 0.3 - start, freq, 0.7, decay=14, shape="bell", vibrato=0.004)
    return finish(buf, 0.5)


def sfx_coin():
    buf = buffer(0.2)
    tone(buf, 0, 0.06, 987.8, 1.0, decay=5, shape="square")
    tone(buf, 0.055, 0.145, 1318.5, 1.0, decay=16, shape="square")
    return finish(lowpass(buf, 0.5), 0.5)


def sfx_win():
    buf = buffer(1.5)
    for i, freq in enumerate((587.3, 740.0, 880.0)):
        tone(buf, 0.12 * i, 0.5, freq, 0.6, decay=5, shape="tri")
    tone(buf, 0.36, 1.14, 1174.7, 0.7, decay=2.2, shape="flute", vibrato=0.006)
    for freq in (293.7, 370.0, 440.0):
        tone(buf, 0.36, 1.14, freq, 0.25, decay=2.0, shape="tri")
    tone(buf, 0.36, 1.14, 146.8, 0.35, decay=3.0)
    tone(buf, 0.36, 0.6, 2349.3, 0.15, decay=8, shape="bell")
    return finish(buf, 0.7)


def sfx_lose():
    buf = buffer(1.2)
    for i, freq in enumerate((440.0, 349.2, 329.6)):
        tone(buf, 0.25 * i, 0.28, freq, 0.7, decay=4, shape="flute")
    tone(buf, 0.75, 0.45, 293.7, 0.8, decay=3, shape="flute", glide=290.0, vibrato=0.008)
    tone(buf, 0.75, 0.45, 146.8, 0.3, decay=3, shape="tri")
    return finish(buf, 0.6)


EFFECTS = {
    "sfx_move": sfx_move, "sfx_select": sfx_select, "sfx_back": sfx_back,
    "sfx_fill": sfx_fill, "sfx_cross": sfx_cross, "sfx_error": sfx_error,
    "sfx_hint": sfx_hint, "sfx_coin": sfx_coin, "sfx_win": sfx_win, "sfx_lose": sfx_lose,
}
