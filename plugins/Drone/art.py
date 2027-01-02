#!/usr/bin/env python3
"""art.py - draws Drone's SCOPE bar film strip into assets/.

    python3 plugins/Drone/art.py

The PNG is committed, so a normal plugin build does not need Pillow.
Each frame is one bipolar bar for a Scope 1-8 value from -1 to 1.
"""

import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "tools"))
import skin_art as A  # noqa: E402

OUT = os.path.join(HERE, "assets")
FRAMES = 33
BAR_W, BAR_H = 120, 340
BAR_X = [24, 180, 336, 492, 648, 804, 960, 1116]
ACCENT = "ffffa21a"
TRACK = "ff434347"
MID = "ff8a8a8e"
BG = "ff1e1d1e"
LABEL = "ffd0d0d4"


def bar_frame(index):
    c = A.Canvas(BAR_W, BAR_H, BG)
    pad_x = 38
    top = 18
    bottom = BAR_H - 36
    mid = (top + bottom) / 2.0
    half = (bottom - top) / 2.0
    value = -1.0 + 2.0 * index / float(FRAMES - 1)
    c.panel((pad_x, top, BAR_W - 2 * pad_x, bottom - top), radius=8, fill=TRACK)
    c.line([(pad_x - 6, mid), (BAR_W - pad_x + 6, mid)], MID, 2.0)
    if abs(value) > 0.01:
        h = abs(value) * half
        if h < 3.0:
            h = 3.0
        y0 = mid - h if value >= 0.0 else mid
        c.panel((pad_x + 6, y0, BAR_W - 2 * pad_x - 12, h), radius=4, fill=ACCENT)
    return c


def page_background():
    c = A.Canvas(A.PAGE_W, A.PAGE_H, BG)
    for i, x in enumerate(BAR_X):
        c.text(str(i + 1), x + BAR_W / 2.0, 548, size=22, colour=LABEL, anchor="ma")
    return c


def main():
    os.makedirs(OUT, exist_ok=True)
    frames = [bar_frame(i) for i in range(FRAMES)]
    path = A.film_strip(frames, os.path.join(OUT, "scope_bar.png"))
    print("wrote", path)
    bg = page_background()
    bg_path = os.path.join(OUT, "scope_page.png")
    bg.save(bg_path)
    print("wrote", bg_path)


if __name__ == "__main__":
    main()
