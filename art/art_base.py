"""Painting helpers (from MiniGodus): a small canvas, colour ramps, selective outlines, ground shadows.

A sprite is 4 bits per pixel with its OWN 16-colour palette:
  0 transparent, 1..13 colours, 14 window glass (glows at night), 15 ground shadow (darkens what is under it).
"""
import math
import random

GLASS, SHADOW = "glass", "shadow"


def hx(s):
    return [tuple(int(c[i:i + 2], 16) for i in (0, 2, 4)) for c in s.split()]


WOOD = hx("35202e 573338 7e4c3a a86d45 cb935c e9c086")
THATCH = hx("4b2f33 7a5038 a87a3e d0a24a eccb6c fce9a2")
SLATE = hx("23284a 37426a 52648e 7189ab 9bb2c8 cadbe2")
STONE = hx("2f2f49 4f4f6a 75758c 9d9da8 c4c2bd e8e3d2")
PLASTER = hx("67525f 9b7f78 c9ad93 e7d2b0 f7ecd0 fffbea")
CLAY = hx("451d35 782b3b ab4238 d5643d ef9054 fcc283")
LEAF = hx("15303b 1d4c40 2c7043 4c9747 85bb4e c6dd6c")
PINE = hx("0f2434 16393f 1f534b 357258 5f9468 9dba84")
PALM = hx("0e3a3c 11583f 1b8048 40a94c 86cf55 cdee77")
BLUE = hx("1e285a 2a478a 3a70b8 589cda 90caee d4eefa")
SNOW = hx("6d86b8 94aed6 b9cfea d8e6f6 eef5fc ffffff")
GOLD = hx("6b3a2a a8622c dd9a34 f8cf55 fff0a0")
CREAM = hx("6d5a72 9d8a92 cbbcac e9dfc6 faf5e2 ffffff")
SKIN = hx("a05c4c d08c68 f0bc90 fcdcb4")
RED = hx("5c1a34 962a3a d0443c f07850")
GRASS_DK = hx("22513d")[0]


def mul(c, f, blue=0):
    return (max(0, min(255, int(c[0] * f))), max(0, min(255, int(c[1] * f))), max(0, min(255, int(c[2] * f + blue))))


class Cv:
    def __init__(self, w, h, ox=0, oy=0):
        self.w, self.h, self.ox, self.oy = w, h, ox, oy
        self.p = [[None] * w for _ in range(h)]
        self.tag = [[None] * w for _ in range(h)]
        self.cur = None
        self.r = random.Random(w * 1000 + h)

    def px(self, x, y, c):
        x, y = int(x), int(y)
        if 0 <= x < self.w and 0 <= y < self.h and c is not None:
            self.p[y][x] = c
            self.tag[y][x] = self.cur

    def get(self, x, y):
        return self.p[y][x] if 0 <= x < self.w and 0 <= y < self.h else None

    def rect(self, x, y, w, h, c):
        for j in range(int(y), int(y + h)):
            for i in range(int(x), int(x + w)):
                self.px(i, j, c(i, j) if callable(c) else c)

    def poly(self, pts, c):
        ys = [p[1] for p in pts]
        for y in range(int(min(ys)), int(max(ys)) + 1):
            xs = []
            yc = y + .5
            for k in range(len(pts)):
                (x0, y0), (x1, y1) = pts[k], pts[(k + 1) % len(pts)]
                if (y0 <= yc) != (y1 <= yc):
                    xs.append(x0 + (yc - y0) * (x1 - x0) / (y1 - y0))
            xs.sort()
            for a, b in zip(xs[::2], xs[1::2]):
                for x in range(math.ceil(a - .5), math.ceil(b - .5)):
                    self.px(x, y, c(x, y) if callable(c) else c)

    def ell(self, cx, cy, rx, ry, c):
        for y in range(int(cy - ry) - 1, int(cy + ry) + 2):
            for x in range(int(cx - rx) - 1, int(cx + rx) + 2):
                if ((x + .5 - cx) / rx) ** 2 + ((y + .5 - cy) / ry) ** 2 <= 1:
                    self.px(x, y, c(x, y) if callable(c) else c)

    def line(self, x0, y0, x1, y1, c):
        n = int(max(abs(x1 - x0), abs(y1 - y0), 1))
        for k in range(n + 1):
            self.px(round(x0 + (x1 - x0) * k / n), round(y0 + (y1 - y0) * k / n), c)

    def ascii(self, x, y, rows, m):
        for j, r in enumerate(rows):
            for i, ch in enumerate(r):
                if ch in m:
                    self.px(x + i, y + j, m[ch])

    def outline(self, f=.42):
        """Selective outline: a dark tint of the colour it borders, softer on the lit top-left side."""
        add = {}
        for y in range(self.h):
            for x in range(self.w):
                if self.p[y][x] not in (None, SHADOW):
                    continue
                for dx, dy, k in ((0, -1, 1), (-1, 0, 1), (1, 0, 1.25), (0, 1, 1.35)):
                    q = self.get(x + dx, y + dy)
                    if q and q not in (SHADOW, GLASS):
                        add[(x, y)] = mul(q, f * k, 14)
                        break
        for (x, y), c in add.items():
            self.p[y][x] = c

    def shadow_poly(self, pts):
        ys = [p[1] for p in pts]
        t = Cv(self.w, self.h)
        t.poly(pts, SHADOW)
        for y in range(max(0, int(min(ys))), min(self.h, int(max(ys)) + 1)):
            for x in range(self.w):
                if t.p[y][x] and self.p[y][x] is None:
                    self.p[y][x] = SHADOW

    def shadow_ell(self, cx, cy, rx, ry):
        for y in range(self.h):
            for x in range(self.w):
                if self.p[y][x] is None and ((x + .5 - cx) / rx) ** 2 + ((y + .5 - cy) / ry) ** 2 <= 1:
                    self.p[y][x] = SHADOW

    def snow(self, tags, depth=.62, seed=1):
        """Snow on the parts painted with one of `tags`: thick at the top of each column, ragged at its lower edge."""
        r = random.Random(seed)
        for x in range(self.w):
            ys = [y for y in range(self.h) if self.tag[y][x] in tags]
            if not ys:
                continue
            n = len(ys)
            lim = ys[0] + n * depth + math.sin(x * .9 + seed) * 1.6 + r.random() * 2
            for y in ys:
                if y < lim:
                    c = self.p[y][x]
                    l = (c[0] + c[1] + c[2]) / 765 if isinstance(c, tuple) else .5
                    k = 5 if y <= ys[0] + 1 else (4 if l > .55 else (3 if l > .36 else 2))
                    if y > lim - 1.6:
                        k = min(k, 2)
                    if x > self.w * .62:
                        k = max(1, k - 1)
                    self.p[y][x] = SNOW[k]


def ramp(r, v):
    return r[max(0, min(len(r) - 1, int(v)))]
