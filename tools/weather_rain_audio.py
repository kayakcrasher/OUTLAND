#!/usr/bin/env python3
"""Makes assets/audio/environment/verda_rain.wav: an original, procedural rain loop. No recordings.

A soft hiss (the far rain) under thousands of short drops, wrapped round the end so the loop has no seam.
"""
import math
from pathlib import Path
import random
import struct
import wave

RATE, SECONDS = 22050, 9


def rain():
    rng = random.Random(20261225)
    count = RATE * SECONDS
    out = [0.0] * count
    # The hiss: white noise with its lows and its very top taken off, run twice round so it meets itself.
    noise = [rng.uniform(-1, 1) for _ in range(count)]
    low = high = 0.0
    for i in range(2 * count):
        n = noise[i % count]
        high += (n - high) * .55
        low += (high - low) * .09
        if i >= count:
            out[i - count] = (high - low) * .16
    # The drops: a click with a short ring, mostly faint.
    for _ in range(SECONDS * 420):
        start, loud = rng.randrange(count), .03 + .22 * rng.random() ** 5
        pitch, fade = rng.uniform(900, 4200), rng.uniform(260, 700)
        for k in range(220):
            t = k / RATE
            out[(start + k) % count] += loud * math.sin(2 * math.pi * pitch * t) * math.exp(-t * fade) * min(1, k / 6)
    peak = max(abs(s) for s in out)
    return [s / peak * .82 for s in out]


path = Path(__file__).resolve().parent.parent / "assets/audio/environment/verda_rain.wav"
with wave.open(str(path), "wb") as f:
    f.setnchannels(1); f.setsampwidth(2); f.setframerate(RATE)
    f.writeframes(b"".join(struct.pack("<h", round(s * 32767)) for s in rain()))
print(path, path.stat().st_size)
