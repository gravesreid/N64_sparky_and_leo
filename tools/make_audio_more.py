"""Chapter 10's sounds and music (made for the N64: the Unreal version stopped at chapter 9),
from make_audio.py's building blocks.

    AUDIO_OUT=build/audiomore python3 tools/make_audio_more.py

The Laser Trap: a hidden space station of mechanical beings, and Professor Whiskertron.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from make_audio import *  # noqa: F401,F403  (SR, osc, put, pad, bass, ... and OUT from AUDIO_OUT)


# ---------------------------------------------------------------- effects

def robot_step():
    """A heavy servo footfall: a clank and a short whirr."""
    dur = 0.25
    t = t_axis(dur)
    clank = filt(noise(dur), "band", (900, 2600)) * exp_env(dur, 0.03)
    whirr = filt(osc("saw", 180 + 120 * t / dur, dur), "low", 1500) * adsr(len(t), 0.01, 0.05, 0.4, 0.1, 0.12) * 0.4
    thump = osc("sine", 90 * np.exp(-t * 8), dur) * exp_env(dur, 0.05)
    return reverb(clank * 0.6 + whirr + thump * 0.8, 0.15, IR_SHORT)


def robot_hurt():
    """Sparking circuits and a falling electronic squawk."""
    dur = 0.45
    t = t_axis(dur)
    squawk = filt(osc("square", 700 * np.exp(-t * 3), dur), "low", 2500) * adsr(len(t), 0.005, 0.1, 0.5, 0.2, 0.25)
    crackle = filt(noise(dur), "high", 3000) * (np.random.default_rng(7).random(len(t)) < 0.05) * 1.5
    return reverb(squawk * 0.7 + crackle * exp_env(dur, 0.15), 0.2, IR_SHORT)


def beep():
    """A console's two-tone beep."""
    return chime([84, 91], 0.08, kind="square", dur=0.12, lp=4000) * 0.7


def force_field():
    """A force field snapping shut: a rising hum and a zap."""
    dur = 0.9
    t = t_axis(dur)
    hum = (osc("saw", 60 * (1 + t), dur) + osc("saw", 61.5 * (1 + t), dur)) * 0.3
    hum = sweep_lowpass(hum, 300, 4000) * adsr(len(t), 0.3, 0.1, 0.8, 0.3, 0.6)
    return reverb(hum + zap_tail(dur), 0.35, IR_CANYON)


def zap_tail(dur):
    t = t_axis(dur)
    z = filt(noise(dur), "band", (2000, 6000)) * np.exp(-np.maximum(t - 0.55, 0) / 0.08) * (t > 0.55)
    return z * 0.8


def drone():
    """A hovering security drone."""
    dur = 0.8
    t = t_axis(dur)
    x = osc("saw", 220 + 15 * np.sin(2 * np.pi * 9 * t), dur) * 0.5 + osc("square", 330, dur) * 0.15
    return filt(x, "low", 2200) * adsr(len(t), 0.05, 0.1, 0.7, 0.2, 0.6)


# ---------------------------------------------------------------- music

def station_theme():
    """The Laser Trap: a cold, humming space station. C minor, 112 bpm. Arpeggiated synths, a
    mechanical clank on the off-beats, a lonely lead."""
    bpm = 112
    beat = 60 / bpm
    bar = 4 * beat
    prog = ["Cm", "Cm", "Ab", "Bb", "Cm", "Cm", "Fm", "G", "Ab", "Bb", "Cm", "G", "Ab", "Fm", "G", "G"]
    CH = {"Cm": [48, 51, 55], "Ab": [44, 48, 51], "Bb": [46, 50, 53], "Fm": [41, 44, 48], "G": [43, 47, 50]}
    length = len(prog) * bar
    n = int((length + 4) * SR)
    pd, ar, bs, dr, ld = (np.zeros(n) for _ in range(5))
    for b, c in enumerate(prog):
        t0 = b * bar
        put(pd, pad([m + 12 for m in CH[c]], bar * 1.05, lp=1000), t0)
        for q in range(8):
            put(bs, synth_bass(CH[c][0] - 12 + (12 if q % 4 == 3 else 0), beat * 0.4, lp=700), t0 + q * beat / 2, 0.8)
        tones = [m + 24 for m in CH[c]] + [CH[c][0] + 36]
        for q in range(16):
            put(ar, blip(tones[[0, 1, 2, 3, 2, 1, 0, 2][q % 8]], beat * 0.2, "pulse25", lp=3000), t0 + q * beat / 4,
                0.22 if q % 4 else 0.32)
        put(dr, kick(), t0)
        put(dr, kick(), t0 + 2 * beat)
        for q in range(8):
            put(dr, hat() * (0.25 if q % 2 else 0.12), t0 + q * beat / 2)
        put(dr, anvil() * 0.18, t0 + 1.5 * beat)
        put(dr, anvil() * 0.12, t0 + 3.5 * beat)
        if b >= 4:
            put(dr, clap() * 0.35, t0 + beat)
            put(dr, clap() * 0.35, t0 + 3 * beat)
    motif = [(4, 0, 2, 72), (4, 2, 1, 75), (4, 3, 1, 74), (5, 0, 4, 72), (6, 0, 2, 68), (6, 2, 2, 72), (7, 0, 4, 71),
             (8, 0, 2, 75), (8, 2, 2, 77), (9, 0, 3, 74), (9, 3, 1, 72), (10, 0, 4, 75), (11, 0, 4, 74),
             (12, 0, 2, 72), (12, 2, 2, 75), (13, 0, 4, 77), (14, 0, 4, 79)]
    for bb, bt, bl_, m in motif:
        put(ld, synth_lead(m, bl_ * beat * 0.92, bright=2200, vib=0.01), bb * bar + bt * beat)
    mix = mix_stereo([(pd, 0, 0.3), (ar, -0.35, 0.25), (bs, 0, 0.42), (dr, 0, 0.4), (ld, 0.25, 0.3)])
    save_loop("MusicStation", with_hall(mix, 0.5), length)


def whiskertron_theme():
    """Professor Whiskertron: a mentor gone wrong. F minor, 150 bpm. Organ stabs over a driving
    bass, a distorted lead, the station's alarm in the strings."""
    bpm = 150
    beat = 60 / bpm
    bar = 4 * beat
    prog = ["Fm", "Fm", "Db", "C", "Fm", "Fm", "Bbm", "C", "Db", "Eb", "Fm", "C", "Db", "Bbm", "C", "C"]
    CH = {"Fm": [53, 56, 60], "Db": [49, 53, 56], "C": [48, 52, 55], "Bbm": [46, 49, 53], "Eb": [51, 55, 58]}
    length = len(prog) * bar
    n = int((length + 4) * SR)
    og, bs, dr, ld = (np.zeros(n) for _ in range(4))
    for b, c in enumerate(prog):
        t0 = b * bar
        for q in (0, 1.5, 3):
            put(og, organ(CH[c][0], beat * 0.7, vib=False) * 0.5 + organ(CH[c][1], beat * 0.7, vib=False) * 0.4
                + organ(CH[c][2], beat * 0.7, vib=False) * 0.4, t0 + q * beat)
        for q in range(16):
            put(bs, synth_bass(CH[c][0] - 24 + (12 if q % 2 else 0), beat * 0.22, lp=800), t0 + q * beat / 4, 0.75)
        for q in range(4):
            put(dr, kick(), t0 + q * beat)
        put(dr, gated_snare() * 0.45, t0 + beat)
        put(dr, gated_snare() * 0.45, t0 + 3 * beat)
        for q in range(16):
            put(dr, hat() * (0.3 if q % 2 else 0.15), t0 + q * beat / 4)
    motif = [(4, 0, 1, 77), (4, 1, 1, 80), (4, 2, 2, 84), (5, 0, 1, 82), (5, 1, 1, 80), (5, 2, 2, 77),
             (6, 0, 2, 82), (6, 2, 2, 85), (7, 0, 4, 84), (8, 0, 2, 85), (8, 2, 2, 84), (9, 0, 2, 82), (9, 2, 2, 79),
             (10, 0, 4, 80), (11, 0, 4, 79), (12, 0, 2, 80), (12, 2, 2, 82), (13, 0, 4, 85), (14, 0, 4, 84)]
    for bb, bt, bl_, m in motif:
        put(ld, dist_guitar(m - 12, bl_ * beat * 0.92, 0.8), bb * bar + bt * beat)
    mix = mix_stereo([(og, -0.2, 0.32), (bs, 0, 0.45), (dr, 0, 0.45), (ld, 0.2, 0.32)])
    save_loop("MusicWhiskertron", with_hall(mix, 0.35), length)


MORE_SFX = {"RobotStep": robot_step, "RobotHurt": robot_hurt, "Beep": beep, "ForceField": force_field, "Drone": drone}

if __name__ == "__main__":
    print("audio ->", os.path.normpath(OUT))
    for name, fn in MORE_SFX.items():
        save(name, fn())
    station_theme()
    whiskertron_theme()
