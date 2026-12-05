#!/usr/bin/env python3
"""Generate the plasma pistol charge-up sound (r247).

The pistol charges over exactly one second (charge_pp 0 -> 1.0 in
PlayerPreThink), so the sample is 1.0 s long: a rising electrical whine that
climbs from 110 Hz to 880 Hz, with a crackle layer that thickens as the
charge builds, and a bright "ready" ping in the last 60 ms so the player
hears when the overcharge is armed.

Pure stdlib, no dependencies. 16-bit mono 22050 Hz, matching the rest of
solitude/sound/weapons/.

    python3 tools/gen_plasma_charge.py
"""

import math
import os
import random
import struct
import wave

RATE = 22050
DUR = 1.0
N = int(RATE * DUR)

OUT = os.path.join(
    os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
    "solitude", "sound", "weapons", "plasma_charge.wav",
)


def main():
    random.seed(1234)
    samples = []

    f_lo, f_hi = 110.0, 880.0
    phase = 0.0

    for i in range(N):
        t = i / RATE
        p = t / DUR                      # 0..1 through the charge

        # exponential pitch climb -- sounds like a capacitor filling up
        f = f_lo * (f_hi / f_lo) ** p
        phase += 2.0 * math.pi * f / RATE

        # main whine: sine plus a bit of third harmonic that grows with charge
        whine = math.sin(phase) + 0.35 * p * math.sin(3.0 * phase)

        # electrical crackle: band-limited noise, thicker near full charge
        spark = (random.random() * 2.0 - 1.0) * (0.06 + 0.30 * p * p)
        # only let the crackle through in short bursts so it reads as static
        burst = 0.45 + 0.55 * math.sin(2.0 * math.pi * (8.0 + 22.0 * p) * t)
        spark *= max(0.0, burst)

        # gentle swell, then a soft fade so the tail does not click
        env = 0.18 + 0.82 * p
        if t > 0.94:
            env *= (1.0 - t) / 0.06

        v = (whine * 0.55 + spark) * env

        # arming ping in the last 60 ms
        if t >= 0.94:
            tp = t - 0.94
            ping = math.sin(2.0 * math.pi * 1500.0 * tp) * math.exp(-tp * 45.0)
            v += ping * 0.5

        v = max(-1.0, min(1.0, v * 0.85))
        samples.append(int(v * 32767))

    assert len(samples) == N
    peak = max(abs(s) for s in samples)
    assert peak > 8000, "charge sound is too quiet: %d" % peak

    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with wave.open(OUT, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(struct.pack("<%dh" % N, *samples))

    print("wrote %s (%d frames, %.2fs, peak %d)" % (OUT, N, DUR, peak))


if __name__ == "__main__":
    main()
