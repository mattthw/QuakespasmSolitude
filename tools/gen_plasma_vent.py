#!/usr/bin/env python3
"""Generate the plasma overheat vent sound (r250).

The pistol/rifle heat pool cools at 0.45 (0.40 for the rifle) per second, so a
locked-out gun takes a little over two seconds to come back. The sample is
2.2 s: a hot gas hiss that starts with a metallic latch thump, sweeps down
from a bright rush to a low exhausted sigh, and finishes with a short rising
chirp so the player knows the gun is ready again.

Pure stdlib, no dependencies. 16-bit mono 22050 Hz, matching the rest of
solitude/sound/weapons/.

    python3 tools/gen_plasma_vent.py
"""

import math
import os
import random
import struct
import wave

RATE = 22050
DUR = 2.2
N = int(RATE * DUR)

OUT = os.path.join(
    os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
    "solitude", "sound", "weapons", "plasma_vent.wav",
)


def main():
    random.seed(4242)
    samples = []

    # one-pole lowpass state for the hiss body
    lp = 0.0
    # highpassed layer that carries the initial rush
    prev = 0.0
    hp = 0.0

    for i in range(N):
        t = i / RATE

        # ---- hiss: white noise through a falling lowpass -------------------
        n = random.uniform(-1.0, 1.0)
        # cutoff sweeps 7 kHz -> 900 Hz over the sample
        frac = t / DUR
        cut = 7000.0 * math.pow(900.0 / 7000.0, frac)
        a = 1.0 - math.exp(-2.0 * math.pi * cut / RATE)
        lp += a * (n - lp)

        # airy top layer that dies out quickly
        hp = 0.95 * (hp + n - prev)
        prev = n
        top = hp * max(0.0, 1.0 - t / 0.9) * 0.25

        body = lp * 1.6

        # ---- envelope: latch, rush, long fade ------------------------------
        if t < 0.012:
            env = t / 0.012
        else:
            env = math.pow(max(0.0, 1.0 - (t - 0.012) / (DUR - 0.012)), 1.35)

        v = (body + top) * env

        # ---- latch thump ---------------------------------------------------
        if t < 0.22:
            thump = math.sin(2.0 * math.pi * (140.0 - 260.0 * t) * t)
            v += thump * math.exp(-t * 26.0) * 0.55
            # metallic click right at the start
            v += n * math.exp(-t * 220.0) * 0.5

        # ---- ready chirp in the last 140 ms --------------------------------
        if t >= DUR - 0.14:
            tc = t - (DUR - 0.14)
            f = 780.0 + 900.0 * (tc / 0.14)
            chirp = math.sin(2.0 * math.pi * f * tc) * math.exp(-tc * 18.0)
            v += chirp * 0.32

        # 2 ms fade-in so the latch click does not start on a sample edge
        v *= min(1.0, t / 0.002)

        v = max(-1.0, min(1.0, v * 0.8))
        samples.append(int(v * 32767))

    assert len(samples) == N
    # normalise so the tail chirp never hard-clips
    raw = max(abs(s) for s in samples) or 1
    scale = (0.88 * 32767.0) / raw
    samples = [int(s * scale) for s in samples]
    peak = max(abs(s) for s in samples)
    assert peak > 8000, "vent sound is too quiet: %d" % peak
    # must be silent at the very start and end so it does not click
    assert abs(samples[0]) < 200, "vent sound starts with a click"
    assert abs(samples[-1]) < 400, "vent sound ends with a click"

    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with wave.open(OUT, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(struct.pack("<%dh" % N, *samples))

    print("wrote %s (%d frames, %.2fs, peak %d)" % (OUT, N, DUR, peak))


if __name__ == "__main__":
    main()
