"""A very small 3D-to-pixel-art renderer for the buildings of the game.

Buildings are modelled in pixels (x right, y towards us, z up) and seen like the game map: straight from the south and from above, so
screen y = y - z and everything lands on whole pixels. Each pixel gets a step of its material's colour ramp from the light, a cast shadow
and a small pattern (shingles, planks, bricks...), then edges are drawn: a tinted outline, dark creases, light on the upper edges.
"""
import math
import os
import sys
import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from art_base import hx, mul, GLASS, SHADOW  # noqa: E402

L = np.array([-.52, .42, .74]); L = L / np.linalg.norm(L)


def h2(a, b):
    v = np.sin(np.asarray(a) * 12.9898 + np.asarray(b) * 78.233) * 43758.5453
    return v - np.floor(v)


class Mat:
    def __init__(self, ramp, pat="plain", k=1.0, lift=0.0, em=False):
        self.r, self.pat, self.k, self.lift, self.em = np.array(hx(ramp) if isinstance(ramp, str) else ramp), pat, k, lift, em


def pattern(m, P, n):
    """Change in ramp steps at world points P (N,3) for a face with normal n."""
    x, y, z = P[:, 0], P[:, 1], P[:, 2]
    t = x if abs(n[1]) >= abs(n[0]) else y            # along the face
    up = z if abs(n[2]) < .95 else y                    # up the face
    p, o = m.pat, np.zeros(len(P))
    if p in ("shingle", "slate", "tile"):
        s = (-z if abs(n[2]) < .95 else y) * (1.0 if n[2] < .8 else 1.3)
        if p == "tile":                                 # half-round tiles: ridges running down the slope
            q = np.floor(t) % 3
            o += np.where(q == 0, .8, np.where(q == 2, -.9, 0)) - (np.floor(s + 40) % 5 == 4) * .5
        else:
            row = np.floor((s + 400) / 3); q = (s + 400) % 3
            w = 4 if p == "shingle" else 5
            c = np.floor((t + 400 + (row % 2) * w / 2) / w); e = (t + 400 + (row % 2) * w / 2) % w
            o += (q >= 2) * -1.0 - (e < 1) * .6 + (h2(c, row) - .5) * 1.3
    elif p == "thatch":
        o += (h2(np.floor(t), np.floor((z + 100) / 4)) - .5) * 1.8 - (np.floor(z + 100) % 5 == 0) * .9
    elif p == "plank":
        o += (np.floor(t + 400) % 4 == 0) * -1.0 + (h2(np.floor((t + 400) / 4), 3) - .5) * .7
    elif p == "log":
        q = np.floor(up + 400) % 3; o += np.where(q == 2, .7, np.where(q == 0, -1.1, 0))
    elif p == "brick":
        row = np.floor((up + 400) / 3); e = np.floor(t + 400 + (row % 2) * 3) % 6
        o += -1.0 * ((np.floor(up + 400) % 3 == 0) | (e == 0)) * .8 + (h2(np.floor((t + 400 + (row % 2) * 3) / 6), row) > .75) * .7
    elif p == "stone":
        row = np.floor((up + 400) / 4); e = np.floor(t + 400 + (row % 2) * 3) % 7
        o += -1.0 * ((np.floor(up + 400) % 4 == 0) | (e == 0)) * 1.0 + (h2(np.floor((t + 400 + (row % 2) * 3) / 7), row) - .5) * 1.5
    elif p == "turf":
        v = h2(np.floor(t / 1.6), np.floor((z * 1.2 + y) / 1.6)); o += (v > .78) * 1.2 - (v < .2) * 1.1
    elif p == "leaf":
        v = h2(np.floor((x + np.floor(z / 2)) / 2), np.floor((z + y * .4) / 2)); o += (v - .5) * 2.0
    elif p == "mud":
        v = h2(np.floor(t / 3), np.floor(up / 2)); o += (v > .85) * .6 - (v < .1) * .7
    elif p == "stripe":
        o += np.where(np.floor((up + 400) / 3) % 2 == 0, 1.1, -1.1)
    elif p == "vstripe":
        o += np.where(np.floor((t + 400) / 3) % 2 == 0, 1.4, -1.6)
    elif p == "spots":
        o += 0
    return o * m.k


class Model:
    def __init__(self):
        self.t = []

    def tri(self, a, b, c, m, smooth=None):
        self.t.append((np.array(a, float), np.array(b, float), np.array(c, float), m, smooth))

    def quad(self, a, b, c, d, m):
        self.tri(a, b, c, m); self.tri(a, c, d, m)

    def poly(self, pts, m):
        for i in range(1, len(pts) - 1):
            self.tri(pts[0], pts[i], pts[i + 1], m)

    def box(self, x0, y0, z0, x1, y1, z1, m, top=None):
        a, b, c, d = (x0, y0), (x1, y0), (x1, y1), (x0, y1)
        for p, q in ((a, b), (b, c), (c, d), (d, a)):
            self.quad((*p, z0), (*q, z0), (*q, z1), (*p, z1), m)
        self.quad((*a, z1), (*b, z1), (*c, z1), (*d, z1), top or m)

    def rings(self, rs, m, cap=None):
        """Joins rings of points, lowest first; the last one is closed with a cap."""
        for A, B in zip(rs, rs[1:]):
            n = len(A)
            for i in range(n):
                j = (i + 1) % n
                self.quad(A[i], A[j], B[j], B[i], m)
        self.poly(rs[-1], cap or m)

    def lathe(self, cx, cy, prof, m, n=20, cap=None, sy=1.0):
        rs = [[(cx + r * math.cos(2 * math.pi * (i + .5) / n), cy + r * sy * math.sin(2 * math.pi * (i + .5) / n), z) for i in range(n)] for r, z in prof]
        self.rings(rs, m, cap)

    def cyl(self, cx, cy, r, z0, z1, m, cap=None, n=20):
        self.lathe(cx, cy, [(r, z0), (r, z1)], m, n, cap)

    def cone(self, cx, cy, r, z0, z1, m, n=20, tip=.2, eave=0):
        self.lathe(cx, cy, ([(r - 1.4, z0 - eave)] if eave else []) + [(r, z0), (tip, z1)], m, n, None, .8 if eave else 1.0)

    def dome(self, cx, cy, r, z0, m, h=None, n=24):
        h = (h or r) * .74                             # squashed: seen from above a true half ball reads as an egg
        self.lathe(cx, cy, [(r * math.cos(a), z0 + h * math.sin(a)) for a in [k * math.pi / 2 / 8 for k in range(8)] + [1.55]], m, n, None, .8)

    def gable(self, x0, y0, x1, y1, z0, h, m, wall, axis="x", over=2, thick=1.6, bend=0):
        """A gable roof over the walls x0..x1, y0..y1 whose tops are at z0. The ridge runs along axis. bend > 0: slopes that sag inwards."""
        ex, ey = (over, over)
        if axis == "x":
            ym = (y0 + y1) / 2; hw = (y1 - y0) / 2; drop = h * over / hw
            for x in (x0, x1):
                self.tri((x, y0, z0), (x, y1, z0), (x, ym, z0 + h), wall)
            for s in (-1, 1):
                pr = [(hw + over, z0 - drop), (hw * .5, z0 + h * .5 - bend), (0, z0 + h)]
                for (a, za), (b, zb) in zip(pr, pr[1:]):
                    self.quad((x0 - ex, ym + s * a, za + thick), (x1 + ex, ym + s * a, za + thick), (x1 + ex, ym + s * b, zb + thick), (x0 - ex, ym + s * b, zb + thick), m)
                    for x in (x0 - ex, x1 + ex):
                        self.quad((x, ym + s * a, za + thick), (x, ym + s * b, zb + thick), (x, ym + s * b, zb), (x, ym + s * a, za), m)
                a, za = pr[0]
                self.quad((x0 - ex, ym + s * a, za), (x1 + ex, ym + s * a, za), (x1 + ex, ym + s * a, za + thick), (x0 - ex, ym + s * a, za + thick), m)
        else:
            xm = (x0 + x1) / 2; hw = (x1 - x0) / 2; drop = h * over / hw
            for y in (y0, y1):
                self.tri((x0, y, z0), (x1, y, z0), (xm, y, z0 + h), wall)
            for s in (-1, 1):
                pr = [(hw + over, z0 - drop), (hw * .5, z0 + h * .5 - bend), (0, z0 + h)]
                for (a, za), (b, zb) in zip(pr, pr[1:]):
                    self.quad((xm + s * a, y0 - ey, za + thick), (xm + s * a, y1 + ey, za + thick), (xm + s * b, y1 + ey, zb + thick), (xm + s * b, y0 - ey, zb + thick), m)
                    self.quad((xm + s * a, y1 + ey, za), (xm + s * a, y1 + ey, za + thick), (xm + s * b, y1 + ey, zb + thick), (xm + s * b, y1 + ey, zb), m)

    def hip(self, x0, y0, x1, y1, z0, h, m, over=2, ridge=None, curve=0, lift=0, axis="x"):
        """A hipped roof; curve pulls the middle of the slopes in, lift raises the corners of the eaves (east Asian roofs)."""
        X0, Y0, X1, Y1 = x0 - over, y0 - over, x1 + over, y1 + over
        cx, cy = (X0 + X1) / 2, (Y0 + Y1) / 2
        w, d = (X1 - X0) / 2, (Y1 - Y0) / 2
        if ridge is None:
            ridge = max(0, abs(w - d))
        rx, ry = (ridge, .3) if axis == "x" else (.3, ridge)
        rs = []
        N = 6
        for k in range(N + 1):
            t = k / N
            s = t ** (1 / (1 + curve)) if curve else t      # horizontal travel runs ahead of the height
            hw, hd = w + (rx - w) * s, d + (ry - d) * s
            ring = []
            for (ax, ay, bx, by) in ((-1, -1, 1, -1), (1, -1, 1, 1), (1, 1, -1, 1), (-1, 1, -1, -1)):
                for q in range(4):
                    u = q / 4
                    c = abs(u - .5) * 2
                    ring.append((cx + hw * (ax + (bx - ax) * u), cy + hd * (ay + (by - ay) * u), z0 + h * t + lift * c ** 3 * (1 - t) ** 3))
            rs.append(ring)
        low = [(cx + (px - cx) * .97, cy + (py - cy) * .97, pz - 1.6) for px, py, pz in rs[0]]
        self.rings([low] + rs, m)

    def add(self, o, dx=0, dy=0, dz=0):
        d = np.array([dx, dy, dz], float)
        for a, b, c, m, s in o.t:
            self.t.append((a + d, b + d, c + d, m, s))

    def turn(self, deg, cx, cy):
        c, s = math.cos(math.radians(deg)), math.sin(math.radians(deg))
        f = lambda p: np.array([cx + (p[0] - cx) * c - (p[1] - cy) * s, cy + (p[0] - cx) * s + (p[1] - cy) * c, p[2]])
        self.t = [(f(a), f(b), f(q), m, k) for a, b, q, m, k in self.t]
        return self


def render(model, w, h, ox, oy, outline=.42, crease=1.0, edge=1.0, contrast=1.0, shadow=True, steps=None, line=None):
    """Draws the model with its origin at pixel (ox, oy). Returns rows of colours, None, GLASS or SHADOW."""
    T = model.t
    A = np.array([t[0] for t in T]); B = np.array([t[1] for t in T]); C = np.array([t[2] for t in T])
    N = np.cross(B - A, C - A); ln = np.linalg.norm(N, axis=1); ok = ln > 1e-6
    N[ok] /= ln[ok][:, None]
    N[(N[:, 1] + N[:, 2]) < -1e-6] *= -1                # faces look towards the viewer
    # view: along (0, -1, -1): depth = y + z
    depth = np.full((h, w), -1e9); idx = np.full((h, w), -1, int); PP = np.zeros((h, w, 3))
    for i in range(len(T)):
        if not ok[i]:
            continue
        a, b, c = A[i], B[i], C[i]
        sx = np.array([a[0], b[0], c[0]]) + ox; sy = np.array([a[1] - a[2], b[1] - b[2], c[1] - c[2]]) + oy
        x0, x1 = max(0, math.floor(sx.min())), min(w, math.ceil(sx.max()) + 1); y0, y1 = max(0, math.floor(sy.min())), min(h, math.ceil(sy.max()) + 1)
        if x0 >= x1 or y0 >= y1:
            continue
        gx, gy = np.meshgrid(np.arange(x0, x1) + .5, np.arange(y0, y1) + .503)
        D = (sy[1] - sy[2]) * (sx[0] - sx[2]) + (sx[2] - sx[1]) * (sy[0] - sy[2])
        if abs(D) < 1e-6:
            continue
        u = ((sy[1] - sy[2]) * (gx - sx[2]) + (sx[2] - sx[1]) * (gy - sy[2])) / D
        v = ((sy[2] - sy[0]) * (gx - sx[2]) + (sx[0] - sx[2]) * (gy - sy[2])) / D
        q = 1 - u - v
        ins = (u >= -1e-6) & (v >= -1e-6) & (q >= -1e-6)
        P = u[..., None] * a + v[..., None] * b + q[..., None] * c
        d = P[..., 1] + P[..., 2]
        sub = depth[y0:y1, x0:x1]
        hit = ins & (d > sub + 1e-4)
        sub[hit] = d[hit]; idx[y0:y1, x0:x1][hit] = i; PP[y0:y1, x0:x1][hit] = P[hit]
    on = idx >= 0

    def lit(P, n=None):                                  # 1 where nothing stands between P and the light
        O = P + L * .15 + (n * .35 if n is not None else 0)
        free = np.ones(len(P), bool)
        E1, E2 = B - A, C - A
        H = np.cross(L, E2); det = (E1 * H).sum(1)
        good = np.abs(det) > 1e-7
        for i in np.nonzero(good & ok)[0]:
            S = O - A[i]; u = S @ H[i] / det[i]
            Q = np.cross(S, E1[i]); v = Q @ L / det[i]; t = Q @ E2[i] / det[i]
            free &= ~((u >= 0) & (v >= 0) & (u + v <= 1) & (t > .05))
        return free

    out = [[None] * w for _ in range(h)]
    ys, xs = np.nonzero(on)
    ids = idx[ys, xs]; P = PP[ys, xs]; n = N[ids]
    sh = lit(P, n)
    dif = np.clip(n @ L, 0, 1)
    val = 1.0 + 3.6 * np.where(sh, dif, dif * .15 + .02) * contrast + (contrast < 1) * .8
    lev = np.zeros((h, w)); 
    for i in np.unique(ids):
        k = ids == i; m = T[i][3]
        val[k] += pattern(m, P[k], N[i]) + m.lift
    lev[ys, xs] = val
    nrm = np.zeros((h, w, 3)); nrm[ys, xs] = n
    mid = {}
    mt = np.full((h, w), -1, int)
    for y, x, i in zip(ys, xs, ids):
        mt[y, x] = mid.setdefault(id(T[i][3]), len(mid))
    # creases and lit edges
    add = np.zeros((h, w))
    for dy, dx in ((0, 1), (1, 0), (0, -1), (-1, 0)):
        q = np.roll(np.roll(depth, -dy, 0), -dx, 1); qo = np.roll(np.roll(on, -dy, 0), -dx, 1); qn = np.roll(np.roll(nrm, -dy, 0), -dx, 1)
        near = on & qo & (q - depth > 3.2)
        add = np.where(near, np.minimum(add, -1.0 * crease), add)          # something stands in front: a dark line behind it
        turnn = on & qo & (np.abs(q - depth) < 2.2) & ((qn * nrm).sum(2) < .75)
        if (dy, dx) in ((1, 0), (0, 1)):
            add = np.where(turnn & (nrm[..., 2] > qn[..., 2] + .1) & (add == 0), .9 * edge, add)      # the upper side of a bend catches light
    lev = lev + add
    for y, x, i in zip(ys, xs, ids):
        m = T[i][3]
        if m.em == "glass":
            out[y][x] = GLASS; continue
        r = m.r
        v = 4.0 if m.em else lev[y, x]
        if steps:
            v = round(v / steps) * steps
        out[y][x] = tuple(int(c) for c in r[max(0, min(len(r) - 1, int(round(v * (len(r) - 1) / 5))))])
    # ground shadow
    if shadow:
        gy, gx = np.nonzero(~on)
        G = np.stack([gx + .5 - ox, gy + .5 - oy, np.zeros(len(gx))], 1)
        s = lit(G)
        for y, x, f in zip(gy, gx, s):
            if not f:
                out[y][x] = SHADOW
    render.roof = [[bool(on[y, x]) and T[idx[y, x]][3] in getattr(model, "roof", ()) for x in range(w)] for y in range(h)]      # what snow can lie on
    if outline:
        o2 = [r[:] for r in out]
        for y in range(h):
            for x in range(w):
                if on[y, x]:
                    continue
                for dx, dy, k in ((0, -1, .9), (-1, 0, .9), (1, 0, 1.2), (0, 1, 1.35)):
                    X, Y = x + dx, y + dy
                    if 0 <= X < w and 0 <= Y < h and on[Y, X] and out[Y][X] != GLASS:
                        o2[y][x] = hx(line)[0] if line else mul(out[Y][X], outline * k, 12); break
        out = o2
    return out


def quant13(px):
    """At most 13 colours a sprite: the limit of the clock's 4-bit sprites (glass and shadow have their own numbers)."""
    cnt = {}
    for r in px:
        for q in r:
            if isinstance(q, tuple):
                cnt[q] = cnt.get(q, 0) + 1
    if len(cnt) <= 13:
        return px
    cur = [(np.array(c, float), n, [c]) for c, n in cnt.items()]
    while len(cur) > 13:
        P = np.array([c[0] for c in cur]); W = np.array([c[1] for c in cur], float)
        d = (((P[:, None] - P[None]) ** 2) * np.array([2, 4, 3])).sum(2) * np.sqrt(np.minimum(W[:, None], W[None]))
        d[np.arange(len(cur)), np.arange(len(cur))] = 1e18
        i, j = divmod(int(d.argmin()), len(cur))
        a, b = cur[i], cur[j]
        cur = [c for k, c in enumerate(cur) if k not in (i, j)] + [((a[0] * a[1] + b[0] * b[1]) / (a[1] + b[1]), a[1] + b[1], a[2] + b[2])]
    m = {c: tuple(int(v) for v in g[0]) for g in cur for c in g[2]}
    return [[m.get(q, q) if isinstance(q, tuple) else q for q in r] for r in px]
