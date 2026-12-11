"""ProTracker "M.K." module writer and procedural instrument samples.

Used by generate_audio.py. Samples are 8-bit signed PCM. A sample holding one
waveform cycle every 32 bytes sounds at scientific pitch C4 on note C-2
(period 428, about 8363 Hz playback); a 64-byte cycle sounds one octave lower.
"""
import math
import random
import struct

# Amiga periods for C-1..B-3, finetune 0.
PERIODS = (
    856, 808, 762, 720, 678, 640, 604, 570, 538, 508, 480, 453,
    428, 404, 381, 360, 339, 320, 302, 285, 269, 254, 240, 226,
    214, 202, 190, 180, 170, 160, 151, 143, 135, 127, 120, 113,
)
ROWS = 64
CHANNELS = 4
NOMINAL_RATE = 8363
EFFECT_VOLUME, EFFECT_VIBRATO, EFFECT_JUMP, EFFECT_SPEED = 0xC, 0x4, 0xB, 0xF


def period(midi, cycle=32):
    """Period playing MIDI note `midi` on a sample with a `cycle`-byte waveform."""
    index = midi - (48 if cycle == 32 else 36)
    if not 0 <= index < len(PERIODS):
        raise ValueError(f"note {midi} out of the ProTracker range")
    return PERIODS[index]


def to_s8(values, peak=110, looped=False):
    """Normalize floats to signed bytes; non-looped samples start with a silent word."""
    top = max(abs(v) for v in values) or 1.0
    data = [max(-127, min(127, round(v / top * peak))) for v in values]
    if len(data) % 2:
        data.append(0)
    if not looped:
        data[0] = data[1] = 0
    return data


def end_fade(values, length):
    """Fade the last `length` values to zero to avoid a click when the sample ends."""
    n = len(values)
    for i in range(max(0, n - length), n):
        values[i] *= (n - 1 - i) / length
    return values


def flute():
    """Soft ocarina: a breathy 7-cycle attack, then one looped sine-like cycle."""
    rng = random.Random(7)
    values = []
    for c in range(8):
        amp = min(1.0, (c + 1) / 7)
        breath = 0.12 * max(0.0, 1 - c / 6)
        for i in range(32):
            x = 2 * math.pi * i / 32
            tone = math.sin(x) + 0.22 * math.sin(2 * x) + 0.06 * math.sin(3 * x)
            values.append(amp * tone + breath * (rng.random() * 2 - 1))
    return {"name": "ocarina", "data": to_s8(values, looped=True), "volume": 40, "loop": (224, 32)}


def harp():
    """Harp/lute pluck: decaying harmonics on a 32-byte period, not looped."""
    partials = ((1, 1.0, 4.0), (2, 0.5, 7.0), (3, 0.3, 11.0), (4, 0.18, 15.0), (5, 0.1, 20.0), (6, 0.05, 26.0))
    values = []
    for n in range(4096):
        t = n / NOMINAL_RATE
        x = 2 * math.pi * n / 32
        v = sum(a * math.exp(-d * t) * math.sin(k * x) for k, a, d in partials)
        values.append(v * min(1.0, n / 6))
    return {"name": "harp", "data": to_s8(end_fade(values, 600)), "volume": 34, "loop": None}


def bass():
    """Warm bass: triangle with a fading bright attack, 64-byte looped cycle."""
    values = []
    for c in range(4):
        bright = 0.35 * (1 - c / 3)
        for i in range(64):
            x = 2 * math.pi * i / 64
            tri = 2 / math.pi * math.asin(math.sin(x))
            values.append(tri + 0.25 * math.sin(2 * x) + bright * math.sin(3 * x))
    return {"name": "bass", "data": to_s8(values, looped=True), "volume": 44, "loop": (192, 64)}


def drum():
    """Soft low drum: a falling sine thump with a little noise, not looped."""
    rng = random.Random(11)
    values, phase = [], 0.0
    for n in range(2000):
        t = n / NOMINAL_RATE
        phase += (55 + 100 * math.exp(-t * 30)) / NOMINAL_RATE
        thump = math.sin(2 * math.pi * phase) * math.exp(-t * 14)
        values.append(thump + 0.25 * math.exp(-t * 90) * (rng.random() * 2 - 1))
    return {"name": "drum", "data": to_s8(end_fade(values, 300)), "volume": 36, "loop": None}


def shaker():
    """Gentle shaker: high-passed noise burst, not looped."""
    rng = random.Random(13)
    values, last = [], 0.0
    for n in range(600):
        t = n / NOMINAL_RATE
        noise = rng.random() * 2 - 1
        values.append((noise - last) * min(1.0, n / 20) * math.exp(-t * 45))
        last = noise
    return {"name": "shaker", "data": to_s8(end_fade(values, 100), peak=90), "volume": 18, "loop": None}


def empty_grid():
    """64 rows x 4 channels of [sample, period, effect, param]."""
    return [[[0, 0, 0, 0] for _ in range(CHANNELS)] for _ in range(ROWS)]


def _sample_header(sample):
    if sample is None:
        return bytes(22) + struct.pack(">HBBHH", 0, 0, 0, 0, 1)
    data = sample["data"]
    if len(data) % 2 or len(data) > 0x1FFFE:
        raise ValueError(f"{sample['name']}: bad sample length {len(data)}")
    loop_start, loop_length = sample["loop"] or (0, 2)
    if loop_start % 2 or loop_length % 2 or loop_start + loop_length > len(data):
        raise ValueError(f"{sample['name']}: bad loop")
    name = sample["name"].encode("ascii")[:22].ljust(22, b"\0")
    return name + struct.pack(">HBBHH", len(data) // 2, 0, sample["volume"], loop_start // 2, loop_length // 2)


def _cell(sample, per, effect, param):
    return bytes(((sample & 0xF0) | (per >> 8), per & 0xFF, ((sample & 0x0F) << 4) | effect, param))


def pack_module(title, samples, patterns, orders):
    """Serialize a 4-channel "M.K." module; samples are numbered from 1."""
    if len(samples) > 31 or not 0 < len(orders) <= 128 or max(orders) >= len(patterns):
        raise ValueError("bad module layout")
    out = bytearray(title.encode("ascii")[:20].ljust(20, b"\0"))
    for i in range(31):
        out += _sample_header(samples[i] if i < len(samples) else None)
    out += bytes((len(orders), 0)) + bytes(orders).ljust(128, b"\0") + b"M.K."
    for grid in patterns:
        for row in grid:
            for cell in row:
                out += _cell(*cell)
    for sample in samples:
        out += bytes(v & 0xFF for v in sample["data"])
    return bytes(out)
