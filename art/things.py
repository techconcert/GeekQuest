"""Nature, small things and dungeon props, painted by code. Light comes from the top left. Canvas origin (ox, oy): from the top left of the tile."""
import math
import random
from art_base import *  # noqa: F401,F403

ORANGE = hx("3a1c2c 6e2f2c a8492c d8742e f2a340 fbd678")
DRY = hx("23382c 3b5a30 5f8238 8fae45 bccd58 e6e68a")
PINK = hx("4a2a48 8a4468 c06a90 e595b4 f7c0d2 ffe6ee")
CAVE = hx("231f38 3a3654 57527a 7a769c a09cba cbc8dc")
ORE = hx("6b3a2a b0662c e8a23c ffd860 fff4b0")
CRYS = hx("1c4a80 2a80c0 4cc0e4 98e8f8 ecffff")


def crown(c, cx, cy, blobs, R, seed):
    """Leaf masses: every blob is a lit ball; leaf clumps break its edge and its shading."""
    r = random.Random(seed)
    j = [[r.random() for _ in range(64)] for _ in range(64)]
    for (bx, by, br) in blobs:
        for y in range(int(cy + by - br) - 1, int(cy + by + br) + 2):
            for x in range(int(cx + bx - br) - 1, int(cx + bx + br) + 2):
                dx, dy = (x + .5 - cx - bx) / br, (y + .5 - cy - by) / br
                d = dx * dx + dy * dy
                n = j[(y // 2 + int(by) + 32) % 64][((x + (y // 2 % 2)) // 2 + int(bx) + 32) % 64]
                if d > 1 - n * .22:
                    continue
                c.px(x, y, ramp(R, round(max(.8, 2.6 - (dx + dy * 1.25) * 1.5 + (n - .5) * 1.9))))


def tree(kind, R=LEAF):
    c = Cv(24, 30, -4, -15)
    c.rect(10, 19, 4, 8, lambda x, y: ramp(WOOD, 3.6 - (x - 10) * .8)); c.px(9, 26, WOOD[2]); c.px(14, 26, WOOD[1])
    B = [[(0, 0, 8), (-4, 4, 5.6), (4, 4, 5.8), (-1, -3, 6)], [(0, 1, 7.6), (-5, 2, 5), (5, 3, 5), (1, -4, 5)]][kind]
    crown(c, 11.5, 12, B, R, kind + 3)
    c.outline(.55)
    c.shadow_ell(14, 26, 8.6, 3.2)
    return c


def pine(R=PINE):
    c = Cv(22, 32, -3, -17)
    c.rect(9, 24, 3, 5, lambda x, y: ramp(WOOD, 3 - (x - 9)))
    r = random.Random(1)
    for k in range(4):
        top, w = 1 + k * 5.4, 4.2 + k * 1.75
        for y in range(int(top), int(top) + 10):
            t = (y - top) / 9
            for x in range(22):
                d = (x + .5 - 10.5) / (w * t + .8)
                if abs(d) > 1 + (r.random() - .6) * .16 or y > 26:
                    continue
                c.px(x, y, ramp(R, round(3.1 - d * 1.5 - t * 1.5 + (r.random() < .16) * 1 - (t > .8) * .8)))
    c.outline(.55)
    c.shadow_ell(13, 28, 7.6, 2.8)
    return c


def bush(R=LEAF):
    c = Cv(18, 14, -1, 2)
    crown(c, 8.5, 6.5, [(-3, 1, 4.6), (3, 1, 4.6), (0, -1, 5)], R, 4)
    for x, y in ((4, 6), (8, 3), (12, 6), (8, 8), (5, 9), (12, 9)):
        c.px(x, y, RED[3]); c.px(x + 1, y, RED[2])
    c.outline(.55)
    c.shadow_ell(10, 11, 7.4, 2.4)
    return c


def boulder(kind=0, R=STONE):
    """0 a rock, 1 with ore, 2 with gems."""
    c = Cv(20, 16, -2, 0)
    c.poly([(3, 12), (4, 6), (8, 2), (13, 3), (16, 7), (16, 12), (12, 14), (6, 14)], lambda x, y: ramp(R, 5 - (x + y * 1.3 - 5) * .22 - ((x * 5 + y * 3) % 13 == 0)))
    c.poly([(3, 12), (8, 7), (12, 9), (16, 12), (12, 14), (6, 14)], lambda x, y: ramp(R, 3 - (x > 11) - ((x + y * 2) % 7 == 0)))
    if kind == 1:
        for x, y in ((6, 9), (11, 5), (12, 11), (8, 5)):
            c.rect(x, y, 2, 2, ORE[2]); c.px(x, y, ORE[4]); c.px(x + 1, y + 1, ORE[1])
    if kind == 2:
        for x, y, h in ((6, 3, 7), (10, 1, 8), (13, 6, 5)):
            c.poly([(x, y + 1.5), (x + 1.5, y), (x + 3, y + 1.5), (x + 3, y + h), (x, y + h)], lambda i, j, x=x: CRYS[3] if i <= x else CRYS[2] if i == x + 1 else CRYS[1]); c.px(x + 1, y, CRYS[4])
    c.outline()
    c.shadow_ell(12, 13, 7.2, 2.4)
    return c


def stalagmite():
    c = Cv(18, 24, -1, -8)
    for x0, top, w, b in ((3, 8, 5, 21), (11, 11, 4, 21), (6, 1, 6, 22)):
        for y in range(top, b):
            t = (y - top + 1) / (b - top); hw = w * .5 * t ** .7 + .4
            for x in range(18):
                d = (x + .5 - x0 - w / 2) / hw
                if abs(d) <= 1:
                    c.px(x, y, ramp(CAVE, 3.9 - (d + 1) * 1.4 - ((y - top) % 5 == 4) * .8 + (y == top)))
    c.outline(.5)
    c.shadow_ell(11, 21, 7, 2.2)
    return c


def stump():
    c = Cv(14, 13, 1, 3); c.ell(7, 8, 5, 3.4, WOOD[3]); c.rect(2, 5, 10, 3, lambda x, y: ramp(WOOD, 3.8 - (x - 2) * .25)); c.ell(7, 5, 5, 3, WOOD[5]); c.ell(7, 5, 3, 1.7, WOOD[4]); c.ell(7, 5, 1.2, .8, WOOD[3]); c.outline(); c.shadow_ell(8.4, 10.4, 5.6, 2)
    return c


def logpile():
    c = Cv(18, 16, -1, 1)
    for n, y in ((3, 10), (2, 6), (1, 2)):
        for k in range(n):
            x = 8 - n * 2.5 + k * 5
            c.rect(x, y - 1, 5, 2, WOOD[2]); c.ell(x + 2.5, y + 2, 2.6, 2.4, WOOD[4]); c.ell(x + 2.5, y + 2, 1.2, 1.2, WOOD[2]); c.px(x + 1, y + 1, WOOD[5])
    c.outline(); c.shadow_ell(10, 13.5, 8, 2)
    return c


def fence():
    c = Cv(16, 14, 0, 2)
    for y in (3, 7):
        c.rect(0, y, 16, 2, lambda x, j, y=y: WOOD[5] if j == y else WOOD[3]); c.rect(0, y + 2, 16, 1, WOOD[1])
    for x in (1, 9):
        c.rect(x, 1, 3, 11, lambda i, j, x=x: ramp(WOOD, 4.6 - (i - x) * 1.2)); c.rect(x, 0, 3, 1, WOOD[5]); c.px(x, 12, WOOD[0]); c.px(x + 1, 12, WOOD[0])
    return c


def dock():
    c = Cv(16, 18, 0, 0)
    for y in range(16):
        for x in range(1, 15):
            c.px(x, y, ramp(WOOD, 4.4 - (y % 4 == 3) * 2 + (x == 1) - (x == 14) * 1.5 - ((x * 7 + y // 4 * 5) % 9 == 0)))
    for y in (2, 11):
        for x in (0, 13):
            c.rect(x, y, 3, 5, lambda i, j, x=x: ramp(WOOD, 4.6 - (i - x) * 1.4)); c.rect(x, y, 3, 1, WOOD[5]); c.rect(x, y + 4, 3, 1, WOOD[0])
    return c


def fire(f):
    c = Cv(14, 17, 1, -2)
    c.rect(2, 13, 10, 2, WOOD[2]); c.line(2, 14, 9, 12, WOOD[4]); c.line(11, 14, 4, 12, WOOD[3])
    d = (-1, 1)[f]
    c.poly([(7 + d, 1 + f), (11, 9), (10, 13), (4, 13), (3, 9)], RED[3]); c.poly([(7 - d, 4), (9.6, 10), (9, 13), (5, 13), (4.6, 10)], GOLD[3]); c.poly([(7, 8), (8.4, 11), (8, 13), (6, 13), (5.6, 11)], GOLD[4])
    for x in (0, 4, 8, 11):
        c.rect(x, 14, 3, 2, STONE[3]); c.px(x, 14, STONE[4]); c.px(x + 2, 15, STONE[1])
    return c


def flame(f):
    """The fire in a hearth."""
    c = Cv(10, 11, -3, -7); d = (-.8, .8)[f]
    c.poly([(3 + d, 1 + f), (5, 4), (7 - d, 2 - f), (9, 8), (8, 11), (2, 11), (1, 8)], RED[3]); c.poly([(4 - d, 4), (6, 5), (7.4, 9), (7, 11), (3, 11), (2.6, 8)], GOLD[3]); c.poly([(5, 7), (6.4, 9), (6, 11), (4, 11)], GOLD[4])
    return c


def bell():
    c = Cv(10, 12, -3, 0); c.poly([(3.6, 1), (6.4, 1), (7.6, 7), (9, 9), (1, 9), (2.4, 7)], lambda x, y: ramp(GOLD, 3.7 - (x - 2) * .35)); c.rect(4, 9, 2, 2, WOOD[1]); c.outline(.45)
    return c


def torch(f):
    c = Cv(10, 18, 3, -4)
    c.rect(4, 8, 2, 9, WOOD[3]); c.rect(5, 8, 1, 9, WOOD[1]); c.rect(3, 7, 4, 2, STONE[3]); c.px(6, 8, STONE[1])
    d = (-.8, .8)[f]
    c.poly([(5 + d, 0 + f), (7.6, 4), (7, 7), (3, 7), (2.4, 4)], RED[3]); c.poly([(5 - d, 2), (6.4, 5), (6, 7), (4, 7), (3.6, 5)], GOLD[3]); c.px(5, 6, GOLD[4]); c.px(4, 6, GOLD[4])
    return c


def tuft(k):
    c = Cv(8, 6, 4, 6)
    for x, h, v in ((1, 3, 3), (3, 5, 4), (5, 4, 3), (6, 2, 2)) if k == 0 else ((0, 2, 2), (2, 4, 4), (4, 3, 3), (6, 4, 3)):
        c.line(x, 5, x + (x > 3) - (x < 2), 5 - h, LEAF[v]); c.px(x + (x > 3) - (x < 2), 5 - h, LEAF[5])
    return c


def flowers():
    c = Cv(13, 11, 1, 2)
    for x, y, a, b in ((2, 2, CREAM[5], GOLD[3]), (9, 1, (248, 176, 200), GOLD[3]), (6, 6, GOLD[4], RED[2])):
        c.px(x, y + 2, LEAF[2]); c.px(x, y + 3, LEAF[2]); c.px(x + 1, y + 3, LEAF[4])
        for dx, dy in ((0, -1), (-1, 0), (1, 0), (0, 1)):
            c.px(x + dx, y + dy, a)
        c.px(x, y, b)
    return c


def flowerbed():
    c = Cv(16, 12, 0, 4)
    c.rect(0, 5, 16, 6, WOOD[1]); c.rect(0, 5, 16, 1, WOOD[4]); c.rect(0, 9, 16, 2, lambda x, y: WOOD[4] if y == 9 else WOOD[2]); c.rect(1, 6, 14, 3, WOOD[0])
    for k, (x, a) in enumerate(((1, RED[3]), (4, GOLD[3]), (7, (236, 130, 190)), (10, CREAM[5]), (13, RED[3]))):
        y = 2 + k % 2
        c.rect(x, y + 2, 2, 5 - k % 2, LEAF[3]); c.px(x, y + 5, LEAF[4]); c.rect(x, y, 2, 2, a); c.px(x + 1, y + 1, GOLD[4] if a != GOLD[3] else RED[3]); c.px(x + 2, y + 4, LEAF[2])
    return c


def crop(stage):
    """A tilled bed with a row of plants."""
    c = Cv(16, 20, 0, -4)
    S = hx("3a2430 55353a 6b4433 8a5a3e a3704a")
    c.rect(0, 4, 16, 16, lambda x, y: S[(3, 4, 3, 1)[(y - 4) % 4] - ((x * 5 + y * 3) % 11 == 0)])
    for x in (2, 7, 12):
        for y0 in (10, 18):
            if stage == 0:
                c.px(x, y0 - 2, LEAF[5]); c.px(x + 1, y0 - 2, LEAF[4]); c.px(x, y0 - 1, LEAF[3])
            else:
                h = 5 if stage == 1 else 7
                c.rect(x, y0 - h, 1, h, LEAF[3]); c.px(x - 1, y0 - h + 2, LEAF[4]); c.px(x + 1, y0 - h + 3, LEAF[4]); c.px(x - 1, y0 - 2, LEAF[2]); c.px(x + 2, y0 - h + 2, LEAF[5])
                if stage == 2:
                    c.rect(x, y0 - h + 1, 2, 3, RED[2]); c.px(x, y0 - h + 1, RED[3]); c.px(x, y0 - h, LEAF[4])
    return c


def mushroom():
    c = Cv(12, 11, 2, 4); c.rect(4, 5, 4, 5, lambda x, y: ramp(CREAM, 5 - (x - 4) * .9)); c.ell(6, 4, 5, 3.6, lambda x, y: ramp(RED, 3.2 - (x + y - 5) * .24)); c.rect(1, 5, 10, 1, RED[1])
    for x, y in ((4, 2), (7, 3), (3, 4), (9, 4)):
        c.px(x, y, CREAM[5])
    c.outline(.5); c.shadow_ell(7, 9.4, 4.4, 1.5)
    return c


def herb():
    c = Cv(13, 12, 1, 3)
    for x0, x1, y1 in ((6, 1, 4), (6, 11, 4), (6, 6, 1), (6, 3, 2), (6, 9, 2)):
        c.line(x0, 10, x1, y1, LEAF[3]); c.px(x1, y1, LEAF[5]); c.px(x1 + 1, y1 + 1, LEAF[4]); c.px(x1 - 1, y1 + 2, LEAF[4])
    c.px(6, 1, (170, 130, 230)); c.px(6, 0, (210, 180, 250)); c.px(3, 1, (170, 130, 230)); c.px(9, 1, (170, 130, 230)); c.outline(.55)
    return c


def snowman():
    c = Cv(16, 24, 0, -8)
    c.ell(8, 18, 5.6, 4.8, lambda x, y: ramp(SNOW, 5.4 - (x + y - 20) * .34)); c.ell(8, 11, 4, 3.8, lambda x, y: ramp(SNOW, 5.4 - (x + y - 15) * .4))
    c.rect(4, 7, 8, 1, WOOD[0]); c.rect(5, 2, 6, 5, STONE[1]); c.rect(5, 5, 6, 1, RED[2]); c.px(6, 10, WOOD[0]); c.px(9, 10, WOOD[0]); c.line(7, 12, 9, 12, GOLD[2]); c.px(8, 16, WOOD[0]); c.px(8, 19, WOOD[0]); c.rect(4, 13, 8, 1, RED[2]); c.rect(10, 14, 2, 3, RED[2])
    c.line(13, 15, 15, 11, WOOD[3]); c.line(2, 15, 0, 12, WOOD[3]); c.outline(.6); c.shadow_ell(10, 22, 6, 1.8)
    return c


def reeds():
    c = Cv(14, 22, 1, -6)
    for x, h, b in ((2, 13, 0), (5, 17, 1), (8, 15, -1), (11, 12, 0)):
        c.line(x, 21, x + b, 21 - h, LEAF[3]); c.rect(x + b, 21 - h, 2, 4, WOOD[3]); c.px(x + b, 21 - h, WOOD[4])
    for x, x1, y1 in ((3, 0, 12), (6, 9, 9), (10, 13, 12), (7, 4, 11)):
        c.line(x, 21, x1, y1, LEAF[4]); c.px(x1, y1, LEAF[5])
    c.outline(.55)
    return c


def shell():
    c = Cv(9, 8, 4, 6); P = hx("a8607a e59aa8 fbd0cc fff2ea")
    c.ell(4.5, 4, 4, 3.4, lambda x, y: P[3] if x % 2 else P[2]); c.rect(3, 6, 3, 1, P[0]); c.px(4, 7, P[1]); c.outline(.5)
    return c


def boat():
    c = Cv(26, 17, -5, 0)
    c.poly([(1, 4), (24, 4), (20, 13), (5, 13)], lambda x, y: ramp(WOOD, 4 - (y - 4) * .32 - (x > 16) * .6)); c.ell(12.5, 4.6, 11, 2.4, WOOD[1]); c.line(1, 4, 24, 4, WOOD[5]); c.rect(8, 3, 3, 3, WOOD[4]); c.rect(15, 3, 3, 3, WOOD[4])
    c.line(5, 0, 19, 9, WOOD[5]); c.outline(.5)
    for x in range(3, 23):
        c.px(x, 14 + (x // 3) % 2, BLUE[4 + (x % 3 == 0)])
    return c


def lights():
    c = Cv(16, 9, 0, 0)
    for x in range(16):
        c.px(x, round(1 + 3 * (1 - ((x - 7.5) / 7.5) ** 2)), WOOD[1])
    for x, a in ((1, GOLD[3]), (4, RED[2]), (7, BLUE[3]), (10, GOLD[3]), (13, RED[3])):
        y = round(2 + 3 * (1 - ((x - 7.5) / 7.5) ** 2)); c.poly([(x, y), (x + 3, y), (x + 1.5, y + 4)], a)
    return c


def window():
    """A window in the back wall of a room: 16 wide."""
    c = Cv(16, 17, 0, -9)
    c.rect(1, 0, 14, 15, WOOD[2]); c.rect(1, 0, 14, 1, WOOD[5]); c.rect(1, 0, 1, 15, WOOD[4]); c.rect(3, 2, 10, 11, GLASS); c.rect(7, 2, 2, 11, WOOD[4]); c.rect(3, 7, 10, 1, WOOD[4]); c.rect(0, 14, 16, 2, lambda x, y: WOOD[5] if y == 14 else WOOD[2])
    return c


def exit_light():
    """The way out of the cave: daylight on the floor."""
    c = Cv(16, 16, 0, 0)
    c.poly([(2, 15), (4, 1), (12, 1), (14, 15)], lambda x, y: ramp(GOLD, 2.4 + y * .14 - abs(x - 7.5) * .16) if (x + y) % 2 else None)
    return c


def smoke(k):
    c = Cv(9, 9); r = (2, 3, 4)[k]
    c.ell(4.5, 4.5, r, r, lambda x, y: ramp(SNOW, 5 - k - (x + y > 9)))
    return c


ALL = {"TREE0": tree(0), "TREE1": tree(1), "PINE": pine(), "BUSH": bush(), "ROCK": boulder(), "OREROCK": boulder(1, CAVE), "GEMROCK": boulder(2, CAVE), "STALAG": stalagmite(), "STUMP": stump(),
       "LOGPILE": logpile(), "FENCE": fence(), "DOCK": dock(), "FIRE0": fire(0), "FIRE1": fire(1), "FLAME0": flame(0), "FLAME1": flame(1), "BELL": bell(), "TORCH0": torch(0), "TORCH1": torch(1), "TUFT0": tuft(0), "TUFT1": tuft(1), "FLOWERS": flowers(),
       "FLOWERBED": flowerbed(), "CROP0": crop(0), "CROP1": crop(1), "CROP2": crop(2), "MUSHROOM": mushroom(), "HERB": herb(), "SNOWMAN": snowman(), "REEDS": reeds(), "SHELL": shell(), "BOAT": boat(),
       "LIGHTS": lights(), "WINDOW": window(), "EXIT": exit_light(), "SMOKE0": smoke(0), "SMOKE1": smoke(1), "SMOKE2": smoke(2)}
