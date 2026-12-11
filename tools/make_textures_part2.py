"""Part Two's textures (chapters 11-24: the race tracks, the junk moon, the comet, the
singularity), painted the way tools/make_textures.py paints the rest.

    python3 tools/make_textures_part2.py <out dir>
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import make_textures as mt  # noqa: E402
from make_textures import N, xx, yy, fbm, grain, ramp, rng, np  # noqa: E402


def checker():
    """The start/finish line: big black and white squares, a little scuffed."""
    sq = ((xx // 32) + (yy // 32)) % 2
    t = np.where(sq == 0, 0.92, 0.08) + grain(1100, 0.06) + (fbm(1101) - 0.5) * 0.08
    return ramp(t, [(20, 20, 24), (235, 235, 230)])


def dirt():
    """Packed arena dirt for the monster trucks: tyre ruts and pebbles."""
    t = fbm(1110) * 0.7 + grain(1111, 0.2)
    img = ramp(t, [(92, 60, 38), (128, 88, 55), (156, 112, 72)])
    rut = (np.abs(((xx + (fbm(1112) * 30).astype(int)) % 64) - 20) < 5)
    img[rut] = img[rut] * 0.75
    pebbles = rng(1113).random((N, N)) > 0.985
    img[pebbles] = (190, 170, 140)
    return img


def ice():
    """The comet's frozen track: pale blue, cracked, glinting."""
    t = 0.55 + (fbm(1120) - 0.5) * 0.4 + grain(1121, 0.05)
    img = ramp(t, [(140, 185, 225), (190, 220, 245), (235, 248, 255)])
    r = rng(1122)
    for _ in range(14):
        x, y = r.integers(0, N), r.integers(0, N)
        a = r.random() * np.pi
        for k in range(r.integers(10, 40)):
            img[int(y + np.sin(a) * k) % N, int(x + np.cos(a) * k) % N] = (110, 150, 200)
    glint = r.random((N, N)) > 0.995
    img[glint] = (255, 255, 255)
    return img


def void():
    """Inside the singularity: deep violet swirls, specks of swallowed starlight."""
    # (bands that wrap round both edges, bent by noise: it tiles)
    swirl = 0.5 + 0.5 * np.sin(2 * np.pi * (xx + 2 * yy) / N + fbm(1130) * 9)
    t = swirl * 0.6 + fbm(1131) * 0.4
    img = ramp(t, [(8, 2, 18), (36, 10, 70), (90, 30, 140), (170, 90, 230)])
    stars = rng(1132).random((N, N)) > 0.992
    img[stars] = (240, 220, 255)
    return img


def rust():
    """The junk moon's scrap: rusted plate, riveted, flaking paint."""
    t = fbm(1140) * 0.8 + grain(1141, 0.15)
    img = ramp(t, [(80, 38, 22), (128, 62, 30), (168, 92, 48), (110, 110, 100)])
    seam = ((yy % 43) < 2) | ((xx % 64) < 2)
    img[seam] = (50, 30, 22)
    rivet = (((xx % 64) - 6) ** 2 + ((yy % 43) - 6) ** 2) < 5
    img[rivet] = (170, 150, 130)
    paint = fbm(1142) > 0.62
    img[paint] = img[paint] * 0.3 + np.array([40, 90, 140]) * 0.7
    return img


def curb():
    """A track's kerb: red and white stripes."""
    stripe = (xx // 32) % 2
    t = np.where(stripe == 0, 0.9, 0.15) + grain(1150, 0.05)
    return ramp(t, [(200, 30, 30), (240, 235, 230)])


TEXTURES = {"T_Checker": checker, "T_Dirt": dirt, "T_Ice": ice, "T_Void": void, "T_Rust": rust, "T_Curb": curb}

if __name__ == "__main__":
    mt.OUT = sys.argv[1] if len(sys.argv) > 1 else "build/textures/full"
    for name, fn in TEXTURES.items():
        mt.save(name, fn())
