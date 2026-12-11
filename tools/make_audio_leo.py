"""Leo's voice, from make_audio.py's building blocks (he's a person: no yowling).

    AUDIO_OUT=build/audioleo python3 tools/make_audio_leo.py

A young man's voice (a glottal buzz around 90-210 Hz through his vocal tract's resonances):
"Ow!", "Agh!", "Whoooaaa!" on the way down, and "Ohhh..." when he's seeing stars.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from make_audio import *  # noqa: F401,F403


def man(vowels, f0, rasp=0.0, breath=0.05):
    """voice(), with a chest: the bottom of the buzz kept under the resonances, which would
    otherwise drown a pitch this low."""
    dur = sum(d for _, d in vowels)
    n = int(dur * SR)
    pitch = np.interp(np.arange(n), np.linspace(0, n, len(f0)), f0)
    if rasp:
        pitch *= 1 + rasp * filt(rng.normal(0, 1, n), "low", 40) * 3
    buzz = filt(osc("saw", pitch, dur), "low", 3200)
    x = formant_filter(buzz + breath * noise(dur), vowels)
    chest = filt(buzz, "low", 380)
    x = x / (np.max(np.abs(x)) + 1e-9) + 0.75 * chest / (np.max(np.abs(chest)) + 1e-9)
    return x * adsr(n, 0.015, 0.05, 0.9, 0.06, dur - 0.06)


def ow():
    """"Ow!": starts sharp and high, falls away."""
    x = man([("a", 0.09), ("a", 0.07), ("u", 0.13)], (165, 195, 155, 105), rasp=0.02, breath=0.06)
    return reverb(pad_tail(x, 0.2), 0.15, IR_SHORT)


def agh():
    """"Agh!": a knock's worth of breath first, then a rougher, shorter one."""
    x = np.concatenate([huff(0.035) * 0.5, man([("a", 0.1), ("e", 0.1)], (150, 165, 125, 100), rasp=0.05, breath=0.1)])
    return reverb(pad_tail(x, 0.2), 0.15, IR_SHORT)


def whoa():
    """"Whoooaaa!": up in alarm, wobbling, then dropping off into the distance."""
    x = man([("u", 0.1), ("o", 0.2), ("a", 0.35), ("a", 0.25), ("o", 0.2)], (120, 180, 205, 190, 200, 160, 125, 90), rasp=0.02, breath=0.06)
    n = len(x)
    x = x * np.interp(np.arange(n), [0, n * 0.6, n], [1, 1, 0.35])
    return reverb(pad_tail(x, 0.6), 0.35, IR_CANYON)


def ohhh():
    """"Ohhh...": out cold, sliding down to nothing."""
    x = man([("a", 0.12), ("o", 0.35), ("u", 0.35)], (150, 135, 112, 95, 75), rasp=0.035, breath=0.08)
    return reverb(pad_tail(x, 0.4), 0.25, IR_SHORT)


LEO_SFX = {"LeoHurt1": ow, "LeoHurt2": agh, "LeoFall": whoa, "LeoDown": ohhh}

if __name__ == "__main__":
    print("audio ->", os.path.normpath(OUT))
    for name, fn in LEO_SFX.items():
        save(name, fn())
