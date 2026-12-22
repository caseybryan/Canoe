#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Canoe's pictures (the band screen and the six HOME tiles) -> firmware/src/kids_art.h.

    python3 tools/gen_kids_art.py

The shapes are drawn here with Pillow at 8x and stored as 4-bit coverage, rows back to back (gfx.c cv_alpha), so one
picture can be drawn in any colour. The header is committed: a normal build does not run this. Units: the picture is
-1 .. 1 across and down."""
import math
from pathlib import Path
from PIL import Image, ImageDraw

OUT = Path(__file__).resolve().parent.parent / "firmware" / "src" / "kids_art.h"
SS = 8


class Pen:
    def __init__(self, px):
        self.n = px * SS
        self.im = Image.new("L", (self.n, self.n), 0)
        self.d = ImageDraw.Draw(self.im)

    def p(self, x, y):
        return ((x + 1) * self.n / 2, (y + 1) * self.n / 2)

    def w(self, w):
        return max(1, round(w * self.n / 2))

    def line(self, pts, w, ink=255):
        q = [self.p(*a) for a in pts]
        self.d.line(q, fill=ink, width=self.w(w), joint="curve")
        r = self.w(w) / 2
        for x, y in (q[0], q[-1]):
            self.d.ellipse([x - r, y - r, x + r, y + r], fill=ink)

    def oval(self, x0, y0, x1, y1, w=None, ink=255):
        b = [*self.p(x0, y0), *self.p(x1, y1)]
        self.d.ellipse(b, fill=ink) if w is None else self.d.ellipse(b, outline=ink, width=self.w(w))

    def box(self, x0, y0, x1, y1, r, w=None, ink=255):
        b = [*self.p(x0, y0), *self.p(x1, y1)]
        rr = r * self.n / 2
        if w is None:
            self.d.rounded_rectangle(b, rr, fill=ink)
        else:
            self.d.rounded_rectangle(b, rr, outline=ink, width=self.w(w))

    def arc(self, r, a0, a1, w, cx=0.0, cy=0.0):
        n = 48
        self.line([(cx + r * math.cos(math.radians(a0 + (a1 - a0) * i / n)),
                    cy + r * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)], w)

    def poly(self, pts, ink=255):
        self.d.polygon([self.p(*a) for a in pts], fill=ink)


def drums(p):
    w = .17
    p.line([(-.05, -.35), (.55, -.9)], w)
    p.oval(-.85, -.5, .85, .1, w)
    p.line([(-.77, -.2), (-.77, .55)], w)
    p.line([(.77, -.2), (.77, .55)], w)
    p.line([(-.77 * math.cos(math.radians(a)), .55 + .3 * math.sin(math.radians(a))) for a in range(0, 181, 10)], w)


def bass(p):
    p.oval(-.75, .1, .2, .85)
    p.line([(.1, .45), (.1, -.8)], .19)
    p.line([(.1, -.8), (.7, -.35)], .19)


def chords(p):
    for x, h in ((-.6, .1), (0, -.3), (.6, -.7)):
        p.box(x - .24, h, x + .24, .8, .16)


def tune(p):
    p.poly([((.95 if i % 2 == 0 else .42) * math.cos(-math.pi / 2 + i * math.pi / 5),
             .06 + (.95 if i % 2 == 0 else .42) * math.sin(-math.pi / 2 + i * math.pi / 5)) for i in range(10)])


def save(p):
    p.box(-.8, -.8, .8, .8, .16)
    p.box(-.42, -.84, .42, -.22, .06, ink=0)
    p.box(.08, -.72, .28, -.34, .04)
    p.box(-.5, .1, .5, .84, .06, ink=0)
    p.line([(-.28, .36), (.28, .36)], .1)
    p.line([(-.28, .6), (.28, .6)], .1)


def songs(p):
    for i in (0, 1, 2):
        x, y = -.85 + i * .27, -.8 + i * .27
        p.box(x - .1, y - .1, x + 1.26, y + 1.16, .2, ink=0)
        p.box(x, y, x + 1.16, y + 1.06, .14, w=.13)
    p.oval(-.02, .32, .3, .6)
    p.line([(.24, .45), (.24, -.04)], .09)
    p.line([(.24, -.04), (.5, .12)], .09)


def over(p):
    p.arc(.66, -20, 270, .2)
    p.poly([(-.06, -1.0), (-.06, -.32), (.5, -.66)])


def speed(p):
    p.arc(.82, 180, 360, .19, cy=.35)
    p.line([(0, .35), (.4, -.12)], .17)
    p.oval(-.17, .18, .17, .52)


def notes(p):
    for i, h in enumerate((.45, .8, 1.15, 1.5)):
        x = -.88 + i * .48
        p.box(x, .78 - h, x + .32, .78, .07)


def loud(p):
    for i, y in enumerate((-.4, .3, -.1, .5)):
        x = -.75 + i * .5
        p.line([(x, -.8), (x, .8)], .1)
        p.box(x - .19, y - .15, x + .19, y + .15, .07)


def cat(p):
    p.poly([(-.82, -.95), (-.82, .1), (-.1, -.45)])
    p.poly([(.82, -.95), (.82, .1), (.1, -.45)])
    p.oval(-.85, -.6, .85, .88)
    for s in (-1, 1):
        p.oval(s * .36 - .13, -.12, s * .36 + .13, .2, ink=0)
        p.line([(s * .3, .5), (0, .42)], .08, ink=0)
    p.poly([(-.14, .28), (.14, .28), (0, .46)], ink=0)


def rocket(p):
    p.poly([(-.3, .1), (-.78, .62), (-.3, .5)])
    p.poly([(.3, .1), (.78, .62), (.3, .5)])
    p.oval(-.38, -1.0, .38, .75)
    p.box(-.38, .42, .38, .9, 0, ink=0)
    p.oval(-.17, -.45, .17, -.11, ink=0)
    p.poly([(-.2, .52), (.2, .52), (0, 1.0)])


def heart(p):
    p.oval(-.92, -.78, .06, .2)
    p.oval(-.06, -.78, .92, .2)
    p.poly([(-.85, -.05), (.85, -.05), (0, .88)])
    p.box(-.4, -.3, .4, .1, .1)


def sun(p):
    p.oval(-.48, -.48, .48, .48)
    for i in range(8):
        a = i * math.pi / 4
        p.line([(.68 * math.cos(a), .68 * math.sin(a)), (.88 * math.cos(a), .88 * math.sin(a))], .17)


def rain(p):
    p.oval(-.92, -.45, -.1, .22)
    p.oval(-.5, -.85, .4, .1)
    p.oval(.05, -.55, .92, .22)
    p.box(-.6, -.2, .6, .22, .1)
    for x in (-.45, .05, .55):
        p.line([(x, .48), (x - .16, .85)], .15)


def ghost(p):
    p.oval(-.7, -.92, .7, .5)
    p.box(-.7, -.2, .7, .7, 0)
    for x in (-.47, 0, .47):
        p.oval(x - .23, .45, x + .23, .92)
    for s in (-1, 1):
        p.oval(s * .28 - .14, -.4, s * .28 + .14, -.02, ink=0)
    p.oval(-.12, .12, .12, .36, ink=0)


def moon(p):
    p.oval(-.9, -.9, .9, .9)
    p.oval(-.25, -1.05, 1.35, .55, ink=0)


def disc(p):
    p.oval(-1, -1, 1, 1)


SMALL, BIG, TILE = 18, 26, 36
ART = ([("KA_TRK_S", SMALL, f) for f in (drums, bass, chords, tune)] +
       [("KA_TRK_L", BIG, f) for f in (drums, bass, chords, tune)] +
       [("KA_TILE", TILE, f) for f in (save, songs, over, speed, notes, loud)] + [("KA_DISC", 42, disc)] +
       [("KA_SONG", TILE, f) for f in (cat, rocket, tune, heart, sun, rain, ghost, moon)])


def nibbles(px, fn):
    p = Pen(px)
    fn(p)
    v = [(a * 15 + 127) // 255 for a in p.im.resize((px, px), Image.BOX).tobytes()]
    v += [0] * (len(v) & 1)
    return [v[i] << 4 | v[i + 1] for i in range(0, len(v), 2)]


def main():
    sets, total = {}, 0
    for name, px, fn in ART:
        sets.setdefault((name, px), []).append((fn.__name__, nibbles(px, fn)))
    out = ["/* generated by tools/gen_kids_art.py: Canoe's pictures, 4-bit coverage (gfx.c cv_alpha) */", "#pragma once"]
    for (name, px), pics in sets.items():
        n = len(pics[0][1])
        out += [f"#define {name}_PX {px}", f"static const uint8_t {name}[{len(pics)}][{n}] = {{"]
        for who, b in pics:
            total += n
            out.append(f"    {{   /* {who} */")
            out += ["        " + ", ".join(f"0x{v:02x}" for v in b[i:i + 18]) + "," for i in range(0, n, 18)]
            out.append("    },")
        out.append("};")
    OUT.write_text("\n".join(out) + "\n")
    print(f"{OUT.name}: {total} B")


if __name__ == "__main__":
    main()
