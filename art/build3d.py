"""The buildings and furniture of the game as small 3D models (see r3.py). Coordinates are pixels, 16 per tile, on the real footprint."""
import math
from r3 import Mat, Model, render
from art_base import Cv, hx

GLASS_M = Mat("222222", em="glass")
GOLD = Mat("6b3a2a a8622c dd9a34 f8cf55 fff0a0")
FIRE1 = Mat("d9502a d9502a f07830 f07830 f8a040", em=True)
FIRE2 = Mat("ffe070 ffe070 fff0a0 fff0a0 fffbd8", em=True)
WATER = Mat("2a5c9c 2a5c9c 3f86c8 5fb0e4 a8dcf4")
TEAL = Mat("127a64 1a8a72 22a084 2cb494 50cca8")
WHITE = Mat("8a90a8 b8bccc dcdfe6 f2f3f2 ffffff")


def win(m, x, z, w, h, y, fr, sill=None):
    m.box(x - 1, y, z - 1, x + w + 1, y + .5, z + h + 1, fr)
    m.box(x, y + .5, z, x + w, y + .7, z + h, GLASS_M)
    if sill:
        m.box(x - 1, y, z - 2, x + w + 1, y + 1.4, z - 1, sill)


def door(m, x, w, h, y, fr, dr, z=0):
    m.box(x - 1, y, z, x + w + 1, y + .5, z + h + 1, fr)
    m.box(x, y + .5, z, x + w, y + .8, z + h, dr)
    m.box(x + w - 1.6, y + .8, z + h / 2 - .5, x + w - .6, y + 1, z + h / 2 + .5, GOLD)


def arch(m, x, w, h, y, fr, dr, z=0):
    """A round-topped door: stacked slices."""
    r = w / 2
    for e, mt, dy in ((1, fr, 0), (0, dr, .5)):
        m.box(x - e, y + dy, z, x + w + e, y + dy + .4, z + h - r, mt)
        R = r + e
        for k in range(int(R) + 1):
            hw = math.sqrt(max(0, R * R - k * k))
            m.box(x + r - hw, y + dy, z + h - r + k, x + r + hw, y + dy + .4, z + h - r + k + 1, mt)


def flame(m, x, y, z, s=1.0):
    m.lathe(x, y, [(1.6 * s, z), (2.6 * s, z + 2 * s), (1.6 * s, z + 5 * s), (.2, z + 8 * s)], FIRE1, 10)
    m.lathe(x, y + 1.6 * s, [(1.0 * s, z), (1.5 * s, z + 1.6 * s), (.2, z + 4.6 * s)], FIRE2, 8)


def logs(m, x, y, bark, end, n=3, L=9):
    for row in range(n - 1, -1, -1):
        for k in range(row + 1):
            cx, z = x + k * 5 + (n - 1 - row) * 2.5, (n - 1 - row) * 4.2
            pts = [(cx + 2.4 * math.cos(a * math.pi / 5), z + 2.4 + 2.4 * math.sin(a * math.pi / 5)) for a in range(10)]
            for i in range(10):
                (a, b), (c, d) = pts[i], pts[(i + 1) % 10]
                m.quad((a, y - L, b), (c, y - L, d), (c, y, d), (a, y, b), bark)
            m.poly([(a, y, b) for a, b in pts], end)


ROOF = Mat("451d35 782b3b ab4238 d5643d ef9054 fcc283", "shingle", .8)
BLUE = Mat("1e285a 2a478a 3a70b8 589cda 90caee d4eefa", "shingle", .8)
WALL = Mat("67525f 9b7f78 c9ad93 e7d2b0 f7ecd0 fffbea")
WOOD = Mat("35202e 573338 7e4c3a a86d45 cb935c e9c086")
PLANK = Mat("35202e 573338 7e4c3a a86d45 cb935c e9c086", "plank")
PROOF = Mat("35202e 573338 7e4c3a a86d45 cb935c e9c086", "plank", .9)      # a roof of planks
LOG = Mat("35202e 573338 7e4c3a a86d45 cb935c e9c086", "log", .9)
DARK = Mat("1e1828 2a2030 35202e 402838 402838")
PALE = Mat("7e4c3a a86d45 cb935c e9c086 fbe6b8")
BASE = Mat("2f2f49 4f4f6a 75758c 9d9da8 c4c2bd e8e3d2", "stone")
STONE = Mat("2f2f49 4f4f6a 75758c 9d9da8 c4c2bd e8e3d2")
STRAW = Mat("4b2f33 7a5038 a87a3e d0a24a eccb6c fce9a2", "thatch")
MARBLE = Mat("6c6a86 9c9ab0 c8c4c8 e6e0d6 f6f1e4 ffffff")
SANDST = Mat("5c4250 8c6a5c bc9872 dcc090 f0deb0 fcf4d4", "stone", .8)
FLOW = Mat("b03a5c d8506a f0788a f8b0a8 ffe0c0", "leaf", 1.2)
LEAFM = Mat("15303b 1d4c40 2c7043 4c9747 85bb4e c6dd6c", "leaf")
def frame(m, x0, x1, y, z0, z1, xs=()):
    """Timber: corner posts, a top beam and more posts at xs."""
    for x in (x0, x1 - 1.4, *xs):
        m.box(x, y, z0, x + 1.4, y + .6, z1, WOOD)
    m.box(x0, y, z1 - 1.4, x1, y + .6, z1, WOOD)


def well(m):
    m.cyl(8, 9.6, 6.6, 0, 6, BASE, BASE); m.cyl(8, 9.6, 4.6, 6, 6.2, WATER)
    for x in (2.6, 13.4):
        m.box(x - 1, 8, 5, x + 1, 10, 15, WOOD)
    m.gable(2, 5, 14, 11, 13.6, 6, ROOF, WOOD, "y", over=1.5, thick=1.4); m.box(7, 9, 9, 9, 11, 12, WOOD)


def cut_shadow(c, right, bottom):
    """A shadow reaches at most to column right and 3 px below the footprint: longer ones cost flash and fall on the neighbours."""
    from art_base import SHADOW
    for y in range(c.h):
        for x in range(c.w):
            if c.p[y][x] == SHADOW and (x + c.ox >= right or y + c.oy >= bottom):
                c.p[y][x] = None
    return c


STRIPE = Mat("8a3a4c b04a54 d86a5c f0ddd0 fbf2e4 ffffff", "vstripe", 1.3)
CLOTH = Mat("9a90a4 c4bcc4 e4dcd8 f6f0e6 ffffff")
REDC = Mat("5c1a34 962a3a c23a3c e05a48 f58a64")
BLUEC = Mat("1e285a 2a478a 3a70b8 589cda 90caee")
GREEN = Mat("15303b 1d4c40 2c7043 4c9747 85bb4e c6dd6c", "leaf", 1.2)
BRICKR = Mat("3a2230 5e3038 8c4a40 b06a50 cc8c68 e4b088", "brick", .8)
RUIN = Mat("4a3c4c 705c5c 9c8468 c4aa80 e2cc9c f6e8c0", "stone", .8)
RUINP = Mat("4a3c4c 705c5c 9c8468 c4aa80 e2cc9c f6e8c0")
SOIL = Mat("3a2430 55353a 6b4433 8a5a3e a3704a")
GEM = Mat("1c5a8c 2a8cc0 4cc0e4 98e8f8 e8ffff")
ROOFS = (ROOF, BLUE, STRAW)


def home(m):
    """The hero's cottage: a red roof, a gabled porch over the door, flower boxes."""
    m.box(3, 13, 0, 45, 28, 3, BASE); m.box(4, 14, 3, 44, 27, 18, WALL); frame(m, 4, 44, 27, 3, 18)
    m.gable(4, 14, 44, 27, 18, 11, ROOF, WALL, "x", over=2.4, thick=2)
    m.box(16, 20, 0, 32, 30, 18, WALL); frame(m, 16, 32, 30, 0, 18); m.gable(16, 16, 32, 30, 18, 12, ROOF, WALL, "y", over=2.5, thick=2)
    door(m, 21, 6, 10, 30.4, WOOD, PLANK); win(m, 22, 18, 4, 4, 30.4, WOOD)
    for x in (7.6, 36):
        win(m, x, 7, 4, 5, 27.4, WOOD, FLOW)
    m.box(36, 15, 18, 41, 20, 36, BASE); m.box(35, 14, 34, 42, 21, 36, BASE)


def shop(m):
    """Mira's shop: blue roof, two shop windows and a striped awning."""
    m.box(3, 13, 0, 45, 28, 3, BASE); m.box(4, 14, 3, 44, 27, 19, WALL); frame(m, 4, 44, 27, 3, 19)
    m.gable(4, 14, 44, 27, 19, 12, BLUE, WALL, "x", over=2.4, thick=2)
    m.box(17, 22, 19, 31, 28, 28, WALL); frame(m, 17, 31, 28, 19, 28); m.gable(17, 17, 31, 28, 28, 8, BLUE, WALL, "y", over=2, thick=1.8); win(m, 21.6, 21, 5, 5, 28.2, WOOD)
    door(m, 21, 6, 10, 27.4, WOOD, PLANK)
    for x in (7, 33):
        win(m, x, 5, 8, 6, 27.4, WOOD, WOOD); m.quad((x - 2, 27, 16), (x + 10, 27, 16), (x + 10, 31, 12.4), (x - 2, 31, 12.4), STRIPE)


def tavern(m):
    """Odda's tavern: a thatched hall with an upper floor, a barrel by the door."""
    m.box(3, 16, 0, 45, 29, 4, BASE); m.box(4, 17, 4, 44, 28, 27, WALL); frame(m, 4, 44, 28, 4, 27, (15, 31.6)); m.box(4, 28, 13, 44, 28.8, 14.6, WOOD)
    m.gable(4, 17, 44, 28, 27, 11, STRAW, WALL, "x", over=2, thick=3)
    arch(m, 20.5, 7, 11, 28.6, WOOD, PLANK)
    for x in (8, 36):
        win(m, x, 6, 4, 4, 28.4, WOOD); win(m, x, 16.6, 4, 4, 28.4, WOOD)
    win(m, 21, 16.6, 6, 4, 28.4, WOOD)
    m.box(8, 17, 27, 13, 22, 45, BRICKR); m.box(7, 16, 43, 14, 23, 45, BRICKR)
    m.cyl(33.4, 30, 2.6, 0, 7, PLANK, PALE, 10)


def bench(m):
    for x in (2, 12):
        m.box(x, 6, 0, x + 2, 12, 5, WOOD)
    m.box(1, 6, 5, 15, 12, 6.6, PLANK); m.box(1, 5, 9, 15, 6, 12, WOOD); m.box(2, 5, 5, 3, 6, 12, WOOD); m.box(13, 5, 5, 14, 6, 12, WOOD)


def logpile(m):
    logs(m, 3, 14, WOOD, PALE, 3, 9)


def signpost(m, k):
    m.box(7, 11, 0, 9, 13, 18, WOOD); m.box(1, 12.5, 8, 15, 14, 17, PLANK)
    if k == 0:
        for q in range(-3, 4):
            w = math.sqrt(10.5 - q * q); m.box(8 - w, 14, 12.5 + q - .5, 8 + w, 14.4, 12.5 + q + .5, GOLD)
    else:
        m.box(5, 14, 10, 10, 14.4, 15, PALE); m.box(10, 14, 11, 12, 14.3, 14, PALE); m.box(5, 14.4, 14, 10, 14.6, 16, WHITE)


def board(m):
    for x in (2, 13):
        m.box(x, 11, 0, x + 1.6, 13, 17, WOOD)
    m.box(1, 12, 6, 16, 13.4, 16, PLANK); m.gable(1, 10, 16, 15, 16, 3, ROOF, WOOD, "x", over=1, thick=1)
    for x, z, w, h, mt in ((3, 9, 4, 5, WHITE), (8, 11, 3, 4, CLOTH), (12, 8, 3, 4, WHITE), (8, 7, 3, 3, REDC)):
        m.box(x, 13.4, z, x + w, 13.8, z + h, mt)


def lantern(m):
    m.box(7.2, 12, 0, 8.8, 14, 15, WOOD); m.box(6, 11, 0, 10, 15, 1.6, BASE)
    m.box(5, 11, 15, 11, 15, 16.2, WOOD); m.box(5.4, 11.4, 16.2, 10.6, 14.8, 21, GLASS_M); m.box(5, 11, 21, 11, 15.4, 22.2, DARK); m.box(6.6, 12, 22.2, 9.4, 14, 23.6, DARK)


def bridge(m):
    for k in range(8):
        m.box(1.5, k * 2 - .05, 0, 14.5, k * 2 + 1.7, 1.4, PALE if k % 3 else WOOD)
    for x in (0, 14):
        m.box(x, 0, 4, x + 2, 16, 5.6, WOOD)
        for y in (0, 8):
            m.box(x, y, 0, x + 2, y + 2, 6.6, PALE)


def stall(m):
    m.box(2, 7, 0, 30, 14, 7, PLANK); m.box(1, 6, 7, 31, 15, 8.4, PALE)
    for x in (2, 28):
        m.box(x, 5, 0, x + 2, 7, 20, WOOD)
    m.quad((0, 3, 25), (32, 3, 25), (32, 15, 19), (0, 15, 19), STRIPE); m.box(0, 14.6, 17, 32, 15, 19, STRIPE)
    for x, mt in ((4, REDC), (7.5, GOLD), (11, REDC), (17, GREEN), (20.5, GREEN), (24, GOLD), (27, REDC)):
        m.dome(x + 1, 11, 1.9, 8.4, mt, 2.4, 8)


def bell(m):
    """Two posts and a roof: 16 x 32, the lower tile is the base. The bell itself is a sprite of its own, so that it can swing."""
    m.box(1, 23, 0, 15, 31, 3, BASE)
    for x in (2, 12):
        m.box(x, 26, 3, x + 2, 28, 27, WOOD)
    m.box(2, 26, 24, 14, 28, 26, WOOD); m.gable(2, 22, 14, 31, 27, 7, ROOF, WOOD, "y", over=2, thick=1.6)


def fountain(m, f=.5):
    m.cyl(8, 9, 7.6, 0, 4, BASE, STONE); m.cyl(8, 9, 6, 4, 4.3, WATER); m.cyl(8, 9, 1.6, 4, 10, STONE, n=8); m.cyl(8, 9, 3.4, 10, 11.4, STONE, WATER, 12)
    for k in range(5):
        a = k * 1.2566 + f * .6; m.box(8 + 3.8 * math.cos(a) - .5, 9 + 2.4 * math.sin(a), 6 + f, 8 + 3.8 * math.cos(a) + .5, 9.6 + 2.4 * math.sin(a), 9 + f, WHITE)
    m.lathe(8, 9, [(1, 11), (1.6, 14 + f), (.2, 16 + f)], WHITE, 6)


def stage(m):
    m.box(0, 2, 0, 32, 15, 5, PLANK, PALE)
    for x in (0, 30):
        m.box(x, 2, 5, x + 2, 4, 25, WOOD)
    m.box(0, 2, 23, 32, 3.4, 25, WOOD); m.box(2, 2, 7, 30, 2.6, 23, REDC)
    for x in (2, 25):
        m.box(x, 2.6, 7, x + 5, 3.6, 23, STRIPE)
    m.box(11, 9, 5, 12, 10, 14, WOOD); m.box(9, 9.4, 11, 14, 10, 14, PALE)


def ftable(m):
    for x in (2, 12):
        m.box(x, 11, 0, x + 1.6, 13, 6, WOOD)
    m.box(0, 5, 6, 16, 14, 7.4, CLOTH); m.box(0, 14, 3.6, 16, 14.4, 7.4, CLOTH); m.dome(4, 9.6, 2.4, 7.4, GOLD, 3, 10); m.dome(11, 9, 2, 7.4, REDC, 3, 8); m.cyl(8, 11, 1, 7.4, 10, BLUEC, n=6)


def chest(m, op=0):
    W2 = PLANK; m.box(1.5, 5, 0, 14.5, 13, 6, W2)
    if op:
        m.box(1.5, 4, 6, 14.5, 5.4, 13, W2); m.box(3, 6, 5.8, 13, 12, 6.4, GOLD); m.dome(6, 9, 2, 6.2, GOLD, 2.4, 8); m.dome(10, 9, 2, 6.2, GOLD, 2, 8)
    else:
        m.rings([[(1.5, 9 - 4 * math.cos(a), 6 + 4 * math.sin(a)) for a in (0, .8, 1.57, 2.35, 3.14)], [(14.5, 9 - 4 * math.cos(a), 6 + 4 * math.sin(a)) for a in (0, .8, 1.57, 2.35, 3.14)]], W2)
        m.poly([(1.5, 9 - 4 * math.cos(a), 6 + 4 * math.sin(a)) for a in (0, .8, 1.57, 2.35, 3.14)], W2)
    for x in (1.5, 12.5):
        m.box(x, 13, 0, x + 2, 13.4, 6, GOLD)
    m.box(1.5, 13, 5, 14.5, 13.5, 6.4, GOLD); m.box(6.8, 13.4, 3, 9.2, 14, 6.6, GOLD)


def barrel(m):
    m.lathe(8, 9, [(4.4, 0), (5.6, 4), (5.6, 7), (4.6, 11)], PLANK, 14, PALE)
    for z in (2.4, 8):
        m.lathe(8, 9, [(5.4, z), (5.6, z + 1.2)], STONE, 14)


def pillar(m):
    m.box(1.5, 3, 0, 14.5, 15, 3, RUINP); m.cyl(8, 9, 4.8, 3, 21, RUINP, n=12); m.box(2, 3.6, 21, 14, 14.4, 24, RUINP); m.box(3.4, 5, 24, 12, 13, 25, RUINP)


def altar(m):
    m.box(0, 3, 0, 16, 16, 2.4, RUINP); m.box(2, 5, 2.4, 14, 14, 9, RUIN); m.box(1, 4, 9, 15, 15, 11, RUINP); m.dome(8, 9.6, 3, 11, GOLD, 3.4, 10); m.box(6.6, 14, 4, 9.4, 14.4, 7, GEM)


def stairs(m):
    for k in range(5):
        m.box(1.5, 1 + k * 3, 0, 14.5, 4 + k * 3, 13 - k * 2.6, RUINP)
    for x in (0, 14.5):
        m.box(x, 1, 0, x + 1.5, 15, 14, RUIN)


def gate(m):
    """The way through a wall of the ruins: 16 x 16, stands on the wall row and rises over it."""
    m.box(0, 6, 0, 3, 14, 22, RUIN); m.box(13, 6, 0, 16, 14, 22, RUIN); m.box(-1, 6, 20, 17, 14.6, 24, RUINP); m.box(3, 6, 0, 13, 7, 20, DARK)
    m.box(7, 14.6, 20.6, 9, 15, 23.4, GEM)


def bed(m):
    """16 x 32."""
    m.box(1, 4, 0, 15, 30, 5, PLANK); m.box(1, 3, 0, 15, 5, 13, PLANK); m.box(1, 28.6, 0, 15, 30, 8, PLANK)
    m.box(2, 5, 5, 14, 28.6, 7, CLOTH); m.box(3, 6, 7, 13, 12, 9, WHITE); m.box(1.6, 14, 5, 14.4, 28.4, 8, REDC); m.box(1.6, 14, 8, 14.4, 16.4, 8.6, CLOTH)


def table3(m):
    m.cyl(8, 9, 1.8, 0, 7, WOOD, n=8); m.lathe(8, 9, [(7.4, 7), (7.4, 8.6)], WOOD, 18, PALE, .8); m.cyl(5, 9, 1.4, 8.6, 11, BLUEC, WHITE, 8); m.dome(11, 9, 1.9, 8.6, GOLD, 2.4, 8)


def stool(m):
    for x in (4.4, 10):
        m.box(x, 10, 0, x + 1.4, 12, 4, WOOD)
    m.lathe(8, 9, [(4.4, 4), (4.4, 5.6)], WOOD, 14, PALE, .8)


def counter(m):
    m.box(0, 4, 0, 16, 13, 9, PLANK); m.box(-.5, 3, 9, 16.5, 14, 10.6, PALE)


def shelf(m):
    m.box(0, 3, 0, 16, 9, 20, WOOD); m.box(1.4, 9, 1.4, 14.6, 9.3, 9, DARK); m.box(1.4, 9, 10.6, 14.6, 9.3, 18.4, DARK)
    for x, z, w, h, mt in ((2, 1.4, 2, 6, REDC), (4.2, 1.4, 2, 5, BLUEC), (6.4, 1.4, 2, 6, GREEN), (10, 1.4, 3.6, 4, GOLD), (2.4, 10.6, 3.6, 4, PALE), (7, 10.6, 2, 5.4, BLUEC), (9.2, 10.6, 2, 6, REDC), (11.6, 10.6, 2, 5, GOLD)):
        m.box(x, 9.3, z, x + w, 10, z + h, mt)


def hearth(m):
    m.box(0, 2, 0, 16, 11, 19, BRICKR); m.box(-1, 2, 14, 17, 12.4, 16, PALE); m.box(3, 11, 0, 13, 11.3, 11, DARK); m.box(3, 2, 19, 13, 9, 30, BRICKR)
    m.box(3.6, 11.3, 0, 12.4, 13, 2, WOOD)


def plant(m):
    m.lathe(8, 10, [(2.6, 0), (3.6, 5)], ROOF, 10, SOIL)
    for dx, dy, z, r in ((0, 0, 5, 4.4), (-3, 1, 5.4, 3), (3, 1, 5.4, 3), (0, 0, 9.4, 3)):
        m.lathe(8 + dx, 10 + dy, [(max(.1, r * math.cos(a)), z + r * .8 * (1 + math.sin(a))) for a in [math.pi * (k / 6 - .5) for k in range(7)]], GREEN, 10, None, .75)


MODELS = {"HOME": (home, 48, 32), "SHOP": (shop, 48, 32), "TAVERN": (tavern, 48, 32), "WELL": (well, 16, 16), "BENCH": (bench, 16, 16), "LOGPILE": (logpile, 16, 16),
          "SIGNS": (signpost, 16, 16, 0), "SIGNT": (signpost, 16, 16, 1), "BOARD": (board, 16, 16), "LANTERN": (lantern, 16, 16), "BRIDGE": (bridge, 16, 16),
          "STALL": (stall, 32, 16), "BELLT": (bell, 16, 32), "FOUNT": (fountain, 16, 16), "STAGE": (stage, 32, 16),
          "FTABLE": (ftable, 16, 16), "CHEST": (chest, 16, 16, 0), "CHESTO": (chest, 16, 16, 1), "BARREL": (barrel, 16, 16), "PILLAR": (pillar, 16, 16), "ALTAR": (altar, 16, 16),
          "STAIRS": (stairs, 16, 16), "GATE": (gate, 16, 16), "BED": (bed, 16, 32), "TABLE": (table3, 16, 16), "STOOL": (stool, 16, 16), "COUNTER": (counter, 16, 16),
          "SHELF": (shelf, 16, 16), "HEARTH": (hearth, 16, 16), "PLANT": (plant, 16, 16)}


def paint(fn, W, H, *a, shadow=True):
    """Renders a model. Returns a canvas whose origin is the top left of the footprint; the tag "roof" marks what snow lies on."""
    m = Model(); m.roof = ROOFS
    fn(m, *a)
    c = Cv(W + 24, H + 44, -8, -40)
    px = render(m, c.w, c.h, 8, 40, shadow=shadow)
    for y in range(c.h):
        for x in range(c.w):
            c.p[y][x] = px[y][x]; c.tag[y][x] = "roof" if render.roof[y][x] else None
    return cut_shadow(c, W + 6, H + 3)
