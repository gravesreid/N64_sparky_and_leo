"""Part Two's sounds and music (chapters 11-24), from make_audio.py's building blocks.

    AUDIO_OUT=build/audiopart2 python3 tools/make_audio_part2.py

Go-karts, monster trucks, rockets, bazookas, intergalactic emergencies and the singularity.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from make_audio import *  # noqa: F401,F403  (SR, osc, put, pad, ... and OUT from AUDIO_OUT)


# ---------------------------------------------------------------- effects

def engine():
    """A little two-stroke engine, as a seamless loop (the game plays it faster as you speed up):
    exactly 40 cycles of a 80 Hz buzz in half a second, with a firing pulse on every cycle."""
    dur = 0.5
    t = t_axis(dur)
    f = 80.0
    x = osc("saw", f, dur) * 0.6 + osc("square", f * 0.5, dur) * 0.35 + osc("sine", f * 3, dur) * 0.15
    pulse = np.exp(-((t * f) % 1.0) * 9)   # one thump per cycle
    x = np.tanh(2.2 * x * (0.55 + 0.45 * pulse))
    x = filt(x, "low", 1800)
    return x * 0.7


def bazooka():
    """A shoulder-fired rocket: a hollow thoomp, then the hiss of the motor."""
    dur = 1.0
    t = t_axis(dur)
    thoomp = osc("sine", 70 + 140 * np.exp(-t / 0.04), dur) * exp_env(dur, 0.12, 0.002)
    tube = filt(noise(dur), "band", (300, 1200)) * exp_env(dur, 0.06)
    hiss = sweep_lowpass(noise(dur), 6000, 1500) * adsr(len(t), 0.03, 0.2, 0.5, 0.4, 0.5) * 0.6
    return reverb(np.tanh(1.6 * (thoomp + tube * 0.8 + hiss)), 0.3, IR_CANYON)


def boost():
    """A turbo kick: a rising whoosh with a growl under it."""
    dur = 0.8
    t = t_axis(dur)
    w = sweep_lowpass(noise(dur), 600, 7000) * adsr(len(t), 0.05, 0.2, 0.6, 0.4, 0.4)
    g = filt(osc("saw", 90 + 160 * t / dur, dur), "low", 900) * adsr(len(t), 0.02, 0.1, 0.7, 0.3, 0.5) * 0.6
    return reverb(w + g, 0.25, IR_SHORT)


def go():
    """The race start's GO: a bright, long chord after the countdown beeps."""
    return chime([79, 83, 86, 91], 0.0, kind="square", dur=0.6, lp=5000) * 0.8


def ring():
    """Through a ring: a sparkling upward arpeggio."""
    return chime([84, 88, 91, 96], 0.045, kind="tri", dur=0.35, lp=7000) * 0.8


def crush():
    """A junk car squashed flat: crunching metal and breaking glass."""
    dur = 0.9
    t = t_axis(dur)
    crunch = filt(noise(dur), "band", (200, 2500)) * exp_env(dur, 0.15)
    creak = np.tanh(3 * osc("saw", 120 * np.exp(-t * 2), dur)) * exp_env(dur, 0.25) * 0.4
    glass = filt(noise(dur), "high", 5000) * (rng.random(len(t)) < 0.03) * exp_env(dur, 0.3) * 3
    thump = osc("sine", 55, dur) * exp_env(dur, 0.12)
    return reverb(np.tanh(1.5 * (crunch + creak + glass + thump)), 0.25, IR_SHORT)


# ---------------------------------------------------------------- music

def chords_track(name, bpm, prog, CH, wet=0.35, **parts):
    """A loop over a chord progression: each part is a function (bufs, bar, t0, chord, beat)."""
    beat = 60 / bpm
    bar = 4 * beat
    length = len(prog) * bar
    n = int((length + 4) * SR)
    bufs = {k: np.zeros(n) for k in parts}
    for b, c in enumerate(prog):
        for k, fn in parts.items():
            fn(bufs[k], b, b * bar, CH[c], beat)
    return bufs, length


def race_theme():
    """Go-kart racing: E major, 160 bpm. Octave bass, four on the floor, a cheeky lead."""
    prog = ["E", "E", "C#m", "A", "E", "B", "A", "B", "E", "E", "C#m", "A", "F#m", "A", "B", "B"]
    CH = {"E": [52, 56, 59], "C#m": [49, 52, 56], "A": [45, 49, 52], "B": [47, 51, 54], "F#m": [42, 45, 49]}

    def bass(buf, b, t0, ch, beat):
        for q in range(8):
            put(buf, synth_bass(ch[0] - 12 + (12 if q % 2 else 0), beat * 0.4, lp=900), t0 + q * beat / 2, 0.8)

    def drums(buf, b, t0, ch, beat):
        for q in range(4):
            put(buf, kick(), t0 + q * beat)
        put(buf, snare() * 0.6, t0 + beat)
        put(buf, snare() * 0.6, t0 + 3 * beat)
        for q in range(8):
            put(buf, hat() * (0.3 if q % 2 else 0.15), t0 + q * beat / 2)

    def stabs(buf, b, t0, ch, beat):
        for q in (0.5, 1.5, 2.5, 3.5):
            for m in ch:
                put(buf, blip(m + 12, beat * 0.25, "pulse25", lp=3500) * 0.4, t0 + q * beat)

    melody = [76, 78, 80, 83, 80, 78, 76, 73, 75, 76, 78, 80, 81, 80, 78, 75]

    def lead(buf, b, t0, ch, beat):
        if b < 4:
            return
        for q in range(4):
            m = melody[(b * 4 + q) % len(melody)]
            put(buf, synth_lead(m, beat * 0.85, bright=3500), t0 + q * beat)

    bufs, length = chords_track("race", 160, prog, CH, bass=bass, drums=drums, stabs=stabs, lead=lead)
    mix = mix_stereo([(bufs["bass"], 0, 0.42), (bufs["drums"], 0, 0.42), (bufs["stabs"], -0.3, 0.3), (bufs["lead"], 0.25, 0.3)])
    save_loop("MusicRace", with_hall(mix, 0.25), length)


def emergency_theme():
    """An intergalactic emergency: D minor, 132 bpm. A siren arpeggio, toms, urgent strings."""
    prog = ["Dm", "Dm", "Bb", "C", "Dm", "Dm", "Gm", "A", "Bb", "C", "Dm", "A", "Gm", "Bb", "A", "A"]
    CH = {"Dm": [50, 53, 57], "Bb": [46, 50, 53], "C": [48, 52, 55], "Gm": [43, 46, 50], "A": [45, 49, 52]}

    def pads(buf, b, t0, ch, beat):
        put(buf, pad([m + 12 for m in ch], 4 * beat * 1.05, lp=1400), t0)

    def siren(buf, b, t0, ch, beat):
        tones = [ch[0] + 24, ch[2] + 24, ch[1] + 24, ch[2] + 24]
        for q in range(16):
            put(buf, blip(tones[q % 4], beat * 0.2, "square", lp=3000), t0 + q * beat / 4, 0.25 if q % 4 else 0.35)

    def drums(buf, b, t0, ch, beat):
        put(buf, kick(), t0)
        put(buf, kick(), t0 + 1.5 * beat)
        put(buf, kick(), t0 + 2 * beat)
        put(buf, snare() * 0.5, t0 + beat)
        put(buf, snare() * 0.5, t0 + 3 * beat)
        for q in range(4):
            put(buf, tom(110 - q * 15) * 0.35, t0 + (3 + q / 4) * beat)
        for q in range(8):
            put(buf, hat() * 0.2, t0 + q * beat / 2)

    def bass(buf, b, t0, ch, beat):
        for q in range(8):
            put(buf, synth_bass(ch[0] - 12, beat * 0.35, lp=700), t0 + q * beat / 2, 0.8)

    bufs, length = chords_track("emergency", 132, prog, CH, pads=pads, siren=siren, drums=drums, bass=bass)
    mix = mix_stereo([(bufs["pads"], 0, 0.3), (bufs["siren"], 0.3, 0.22), (bufs["drums"], 0, 0.42), (bufs["bass"], 0, 0.4)])
    save_loop("MusicEmergency", with_hall(mix, 0.35), length)


def truck_theme():
    """Monster trucks: E minor rock, 128 bpm. Distorted power chords, a big backbeat."""
    prog = ["Em", "Em", "G", "A", "Em", "Em", "C", "D", "Em", "G", "A", "C", "Em", "D", "C", "B"]
    CH = {"Em": [40], "G": [43], "A": [45], "C": [48], "D": [50], "B": [47]}
    riff = [0, 0, 3, 0, 5, 0, 3, 2]

    def guitar(buf, b, t0, ch, beat):
        for q in range(8):
            m = ch[0] + (riff[q] if b % 4 < 2 else 0)
            put(buf, dist_guitar(m, beat * 0.45, 0.9), t0 + q * beat / 2)

    def drums(buf, b, t0, ch, beat):
        put(buf, kick(), t0)
        put(buf, kick(), t0 + 0.5 * beat)
        put(buf, kick(), t0 + 2 * beat)
        put(buf, gated_snare() * 0.55, t0 + beat)
        put(buf, gated_snare() * 0.55, t0 + 3 * beat)
        for q in range(8):
            put(buf, hat() * (0.3 if q % 2 else 0.18), t0 + q * beat / 2)

    def bass(buf, b, t0, ch, beat):
        for q in range(8):
            put(buf, bass_note(ch[0] - 12, beat * 0.45), t0 + q * beat / 2, 0.9)

    def lead(buf, b, t0, ch, beat):
        if b % 8 < 6 or b < 8:
            return
        for q, d in ((0, 1), (1, 1), (2, 2)):
            put(buf, synth_lead(ch[0] + 24 + [7, 10, 12][q], d * beat * 0.9, bright=2800), t0 + q * beat)

    bufs, length = chords_track("truck", 128, prog, CH, guitar=guitar, drums=drums, bass=bass, lead=lead)
    mix = mix_stereo([(bufs["guitar"], -0.2, 0.32), (bufs["drums"], 0, 0.45), (bufs["bass"], 0.1, 0.35), (bufs["lead"], 0.25, 0.25)])
    save_loop("MusicTruck", with_hall(mix, 0.2), length)


def bass_note(m, dur):
    return bass(m, dur, "saw")


def rocket_theme():
    """Rocket flight: D mixolydian, 140 bpm. Heroic horns over shimmering arpeggios."""
    prog = ["D", "D", "C", "G", "D", "D", "Bm", "A", "G", "A", "D", "Bm", "G", "C", "A", "A"]
    CH = {"D": [50, 54, 57], "C": [48, 52, 55], "G": [43, 47, 50], "Bm": [47, 50, 54], "A": [45, 49, 52]}

    def arps(buf, b, t0, ch, beat):
        tones = [ch[0] + 24, ch[1] + 24, ch[2] + 24, ch[0] + 36]
        for q in range(16):
            put(buf, blip(tones[[0, 1, 2, 3, 2, 1, 2, 3][q % 8]], beat * 0.22, "pulse25", lp=4500), t0 + q * beat / 4, 0.22)

    def pads(buf, b, t0, ch, beat):
        put(buf, pad([m + 12 for m in ch], 4 * beat * 1.05, lp=1800), t0)

    def drums(buf, b, t0, ch, beat):
        put(buf, kick(), t0)
        put(buf, kick(), t0 + 2.5 * beat)
        put(buf, gated_snare() * 0.45, t0 + beat)
        put(buf, gated_snare() * 0.45, t0 + 3 * beat)
        for q in range(8):
            put(buf, hat() * (0.25 if q % 2 else 0.12), t0 + q * beat / 2)
        if b % 4 == 3:
            for q in range(4):
                put(buf, tom(140 - q * 20) * 0.4, t0 + (2 + q * 0.5) * beat)

    tune = [(0, 2, 74), (2, 1, 76), (3, 1, 78), (4, 3, 81), (7, 1, 79), (8, 2, 78), (10, 2, 76), (12, 4, 74)]

    def horns(buf, b, t0, ch, beat):
        if b < 4:
            return
        half = (b - 4) % 4
        for st, ln, m in tune:
            if st // 4 == half:
                put(buf, horn(m - 12, ln * beat * 0.9), t0 + (st % 4) * beat)

    bufs, length = chords_track("rocket", 140, prog, CH, arps=arps, pads=pads, drums=drums, horns=horns)
    mix = mix_stereo([(bufs["arps"], -0.3, 0.26), (bufs["pads"], 0, 0.28), (bufs["drums"], 0, 0.4), (bufs["horns"], 0.2, 0.38)])
    save_loop("MusicRocket", with_hall(mix, 0.4), length)


def singularity_theme():
    """The singularity: slow and vast, A minor drifting nowhere, 76 bpm. A drone, bells falling
    into the dark, a heartbeat of taiko."""
    prog = ["Am", "F", "Dm", "E", "Am", "F", "Bb", "E"]
    CH = {"Am": [45, 48, 52], "F": [41, 45, 48], "Dm": [38, 41, 45], "E": [40, 44, 47], "Bb": [46, 50, 53]}

    def drone(buf, b, t0, ch, beat):
        put(buf, pad([ch[0], ch[0] + 7, ch[0] + 12, ch[1] + 12], 4 * beat * 1.1, lp=900), t0)

    def bells(buf, b, t0, ch, beat):
        notes = [ch[2] + 36, ch[1] + 36, ch[0] + 36, ch[2] + 24]
        for q, m in enumerate(notes):
            put(buf, bell(m, 2.0, 2.5) * 0.5, t0 + q * beat)

    def drums(buf, b, t0, ch, beat):
        put(buf, taiko() * 0.6, t0)
        put(buf, taiko() * 0.35, t0 + 0.5 * beat)
        if b % 2:
            put(buf, taiko() * 0.45, t0 + 2.5 * beat)

    bufs, length = chords_track("sing", 76, prog * 2, CH, drone=drone, bells=bells, drums=drums)
    mix = mix_stereo([(bufs["drone"], 0, 0.4), (bufs["bells"], 0.3, 0.2), (bufs["drums"], 0, 0.35)])
    save_loop("MusicSingularity", with_hall(mix, 0.6), length)


def finale_theme():
    """The final battle: C minor turning to C major, 168 bpm. Organ, guitars, everything."""
    prog = ["Cm", "Cm", "Ab", "Bb", "Cm", "Cm", "Fm", "G", "Ab", "Bb", "Cm", "Ab", "C", "F", "G", "G"]
    CH = {"Cm": [48, 51, 55], "Ab": [44, 48, 51], "Bb": [46, 50, 53], "Fm": [41, 44, 48], "G": [43, 47, 50],
          "C": [48, 52, 55], "F": [41, 45, 48]}

    def org(buf, b, t0, ch, beat):
        for q in (0, 1.5, 3):
            for m in ch:
                put(buf, organ(m + 12, beat * 0.7, vib=False) * 0.35, t0 + q * beat)

    def gtr(buf, b, t0, ch, beat):
        for q in range(8):
            put(buf, dist_guitar(ch[0] - 12, beat * 0.4, 0.7), t0 + q * beat / 2)

    def drums(buf, b, t0, ch, beat):
        for q in range(4):
            put(buf, kick(), t0 + q * beat)
        put(buf, gated_snare() * 0.5, t0 + beat)
        put(buf, gated_snare() * 0.5, t0 + 3 * beat)
        for q in range(16):
            put(buf, hat() * (0.3 if q % 2 else 0.15), t0 + q * beat / 4)

    motif = [72, 75, 79, 77, 75, 74, 75, 72]

    def lead(buf, b, t0, ch, beat):
        if b < 4:
            return
        up = 4 if b >= 12 else 3   # the minor third turns major at the end
        for q in range(4):
            m = motif[(b * 4 + q) % 8]
            if m == 75:
                m = 72 + up
            put(buf, synth_lead(m + 12, beat * 0.9, bright=3800, vib=0.01), t0 + q * beat)

    bufs, length = chords_track("finale", 168, prog, CH, org=org, gtr=gtr, drums=drums, lead=lead)
    mix = mix_stereo([(bufs["org"], -0.25, 0.26), (bufs["gtr"], 0.25, 0.25), (bufs["drums"], 0, 0.45), (bufs["lead"], 0, 0.32)])
    save_loop("MusicFinale", with_hall(mix, 0.35), length)


PART2_SFX = {"Engine": engine, "Bazooka": bazooka, "Boost": boost, "Go": go, "Ring": ring, "Crush": crush}

if __name__ == "__main__":
    print("audio ->", os.path.normpath(OUT))
    for name, fn in PART2_SFX.items():
        save(name, fn())
    which = sys.argv[1:] or ["race", "emergency", "truck", "rocket", "singularity", "finale"]
    for w in which:
        globals()[w + "_theme"]()
