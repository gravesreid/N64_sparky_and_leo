"""Shrink the 128x128 textures to 64x64 in 16 colours (CI4): 2 KB of the N64's 4 KB of texture
memory, like a 32x32 at 16 bits, but four times the detail. Adds the plain white one used for
untextured things.

    python3 tools/shrink_textures.py <in dir> <out dir>
"""
import os
import sys

from PIL import Image

src, dst = sys.argv[1], sys.argv[2]
os.makedirs(dst, exist_ok=True)
for name in sorted(os.listdir(src)):
    if name.endswith(".png"):
        im = Image.open(os.path.join(src, name)).convert("RGB").resize((64, 64), Image.BOX)
        im.quantize(16, method=Image.MEDIANCUT, dither=Image.NONE).save(os.path.join(dst, name))
Image.new("RGB", (8, 8), (255, 255, 255)).save(os.path.join(dst, "T_White.png"))
