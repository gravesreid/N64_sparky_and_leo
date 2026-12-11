"""Turn the screenshots a DEV_SHOTS build prints to its log back into PNGs.

    python3 tools/shots.py <ares log> <out dir> [prefix]
"""
import base64
import os
import sys

from PIL import Image

log, out = sys.argv[1], sys.argv[2]
prefix = sys.argv[3] if len(sys.argv) > 3 else "shot"
os.makedirs(out, exist_ok=True)
cur, data, meta = None, [], None
for line in open(log, errors="replace"):
    line = line.strip()
    if line.startswith("SHOTBEGIN"):
        _, n, w, h, stride = line.split()
        cur, data, meta = int(n), [], (int(w), int(h), int(stride))
    elif line.startswith("SHOT ") and cur is not None:
        data.append(line[5:])
    elif line.startswith("SHOTEND") and cur is not None:
        raw = base64.b64decode("".join(data) + "===")
        w, h, stride = meta
        img = Image.new("RGB", (w, h))
        px = img.load()
        for y in range(h):
            for x in range(w):
                o = y * stride + x * 2
                v = (raw[o] << 8) | raw[o + 1]
                r, g, b = (v >> 11) & 31, (v >> 6) & 31, (v >> 1) & 31
                px[x, y] = (r * 255 // 31, g * 255 // 31, b * 255 // 31)
        path = os.path.join(out, f"{prefix}{cur}.png")
        img.resize((w * 2, h * 2), Image.NEAREST).save(path)
        print(path)
        cur = None
