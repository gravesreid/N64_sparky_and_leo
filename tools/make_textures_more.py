"""Chapter 10's textures (made for the N64: the Unreal version stopped at chapter 9), painted
the way tools/make_textures.py paints the rest.

    python3 tools/make_textures_more.py <out dir>

The Laser Trap: Professor Whiskertron's hidden space station.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import make_textures as mt  # noqa: E402
from make_textures import N, xx, yy, fbm, grain, ramp, rng, np  # noqa: E402


def station():
    """The station's floor plates: dark gunmetal, cut into tiles, with violet guide lights."""
    t = 0.5 + (fbm(900) - 0.5) * 0.2 + grain(901, 0.06)
    img = ramp(t, [(48, 50, 62), (72, 74, 90), (95, 98, 115)])
    seam = ((xx % 64) < 2) | ((yy % 64) < 2)
    img[seam] = (28, 28, 36)
    bolt = (((xx % 64) - 8) ** 2 + ((yy % 64) - 8) ** 2 < 4) | (((xx % 64) - 56) ** 2 + ((yy % 64) - 56) ** 2 < 4)
    img[bolt] = (120, 122, 140)
    light = (np.abs((yy % 64) - 32) < 2) & ((xx % 16) < 8)
    img[light] = (190, 110, 255)
    return img


def circuit():
    """Walls of circuitry: traces between chips, glowing where the power runs."""
    img = np.full((N, N, 3), 22.0) + grain(910, 10)[..., None]
    img[..., 1] += 18
    r = rng(911)
    for _ in range(26):
        x0, y0 = r.integers(0, N), r.integers(0, N)
        horiz = r.random() < 0.5
        length = r.integers(16, 64)
        col = (60, 220, 160) if r.random() < 0.35 else (40, 110, 90)
        for k in range(length):
            x, y = (x0 + (k if horiz else 0)) % N, (y0 + (0 if horiz else k)) % N
            img[y, x] = col
            img[(y + 1) % N, x] = col
    for _ in range(6):
        cx, cy = r.integers(8, N - 24), r.integers(8, N - 20)
        img[cy:cy + 14, cx:cx + 20] = (35, 35, 42)
        img[cy + 2:cy + 12:3, cx - 2:cx + 22] = (150, 150, 160)
    return img


def prison():
    """A cell's force-field bars over a dark back wall."""
    t = 0.4 + (fbm(920) - 0.5) * 0.2
    img = ramp(t, [(30, 25, 45), (55, 45, 75)])
    bar = (np.abs((xx % 32) - 16) < 3)
    img[bar] = (200, 120, 255)
    img[np.abs((xx % 32) - 16) < 1] = (250, 220, 255)
    img[(yy % 128) < 6] = (80, 82, 95)
    return img


def chrome():
    """Polished chrome for the mechanical guards: bands of reflection."""
    t = 0.5 + 0.35 * np.sin(yy * 0.09 + (fbm(930) - 0.5) * 3) + grain(931, 0.05)
    img = ramp(t, [(70, 75, 90), (170, 175, 190), (235, 238, 245)])
    img[(yy % 32) < 1] = (60, 62, 75)
    return img


TEXTURES = {"T_Station": station, "T_Circuit": circuit, "T_Prison": prison, "T_Chrome": chrome}

if __name__ == "__main__":
    mt.OUT = sys.argv[1] if len(sys.argv) > 1 else "build/textures/full"
    for name, fn in TEXTURES.items():
        mt.save(name, fn())
