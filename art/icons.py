"""The 48 item, sign and weather icons, in the order of the item cells of the game (gc_internal.h, world_priv.h). 16 x 16."""
from art_base import *  # noqa: F401,F403
from things import CRYS, ORE, mushroom, boulder, shell, herb

INK = (36, 24, 48)


def at(c, ox, oy):
    """The canvas of a thing without its shadow, moved into a 16x16 icon."""
    d = Cv(16, 16)
    for y in range(c.h):
        for x in range(c.w):
            if c.p[y][x] and c.p[y][x] != SHADOW:
                d.px(x + ox, y + oy, c.p[y][x])
    return d


def heart(R):
    c = Cv(16, 16); c.ell(5, 5.6, 3.6, 3.4, R[2]); c.ell(11, 5.6, 3.6, 3.4, R[2]); c.poly([(1.6, 7), (14.4, 7), (8, 14.4)], R[2]); c.ell(4.6, 4.8, 1.8, 1.4, R[3]); c.poly([(9, 12), (14, 7), (13, 6), (9, 10)], R[1])
    return c


def icon(n):
    c = Cv(16, 16)
    if n == 0:                                    # axe, raised
        c.line(3, 14, 11, 3, WOOD[4]); c.line(4, 14, 12, 3, WOOD[2]); c.poly([(9, 1), (13, 0), (15, 5), (12, 8), (11, 4)], STONE[4]); c.line(13, 0, 15, 5, STONE[5])
    elif n == 1:                                  # axe, down
        c.line(1, 5, 12, 10, WOOD[4]); c.line(1, 6, 12, 11, WOOD[2]); c.poly([(11, 8), (15, 9), (14, 14), (9, 14), (11, 11)], STONE[4]); c.line(14, 14, 9, 14, STONE[5])
    elif n == 2:                                  # rod
        c.line(1, 14, 12, 1, WOOD[4]); c.line(2, 14, 13, 1, WOOD[2]); c.line(14, 1, 14, 13, SNOW[3])
        return c
    elif n == 3:                                  # bobber
        c.ell(8, 10, 2.6, 2.4, CREAM[5]); c.ell(8, 9, 2.4, 1.6, RED[2]); c.rect(8, 5, 1, 3, WOOD[2])
        for x in range(3, 13):
            c.px(x, 13 + (x // 3) % 2, BLUE[5])
        return c
    elif n == 4:                                  # a log carried over the head
        c.rect(1, 6, 12, 6, lambda x, y: ramp(WOOD, 4.4 - (y - 6) * .6)); c.ell(13, 9, 2.4, 3, WOOD[5]); c.ell(13, 9, 1.2, 1.6, WOOD[3]); c.line(3, 8, 7, 8, WOOD[2])
    elif n == 5:                                  # speech
        c.ell(8, 6, 7.4, 5.4, CREAM[5]); c.poly([(5, 10), (9, 10), (5, 15)], CREAM[5])
        for x in (4, 7, 10):
            c.rect(x, 5, 2, 2, BLUE[1])
    elif n == 6:                                  # zzz
        for x, y, s in ((1, 8, 5), (8, 1, 6)):
            c.line(x, y, x + s - 1, y, CREAM[5]); c.line(x + s - 1, y, x, y + s - 1, CREAM[5]); c.line(x, y + s - 1, x + s - 1, y + s - 1, CREAM[5])
        c.outline(.3)
        return c
    elif n == 7:                                  # fish
        c.ell(7, 8, 6, 4, lambda x, y: ramp(BLUE, 4.4 - (y - 5) * .55)); c.poly([(11, 8), (15.6, 4), (15.6, 12)], BLUE[2]); c.rect(3, 7, 2, 2, INK); c.px(3, 7, CREAM[5]); c.line(7, 5, 7, 11, BLUE[1]); c.poly([(6, 4), (10, 4), (8, 2)], BLUE[2])
    elif n == 8:                                  # coin
        c.ell(8, 8, 6, 6.4, GOLD[2]); c.ell(7.4, 7.6, 5, 5.4, GOLD[3]); c.rect(7, 5, 2, 6, GOLD[1]); c.ell(5, 4.6, 1.3, 1, GOLD[4])
    elif n == 9:                                  # wood
        for x, y in ((3, 2), (0, 8)):
            c.rect(x + 2, y, 9, 6, lambda i, j, y=y: ramp(WOOD, 4 - (j - y) * .6)); c.ell(x + 11, y + 3, 2.4, 3, WOOD[5]); c.ell(x + 11, y + 3, 1.2, 1.6, WOOD[3]); c.ell(x + 2, y + 3, 2, 3, WOOD[3])
    elif n == 10:
        c = heart(RED)
    elif n in (11, 12):                           # sword
        for y in range(1, 11):
            c.rect(7, y, 3, 1, lambda x, j: (STONE[5], SNOW[5], STONE[3])[x - 7])
        c.px(8, 0, SNOW[5]); c.rect(5, 11, 7, 1, GOLD[3]); c.rect(8, 12, 1, 3, WOOD[3]); c.px(8, 15, GOLD[2])
        if n == 12:
            c.p.reverse()
    elif n in (13, 14):                           # pickaxe
        c.line(8, 4, 8, 15, WOOD[4]); c.line(9, 4, 9, 15, WOOD[2])
        for x in range(1, 16):
            y = round(1.4 + ((x - 8) / 7) ** 2 * 4); c.rect(x, y, 1, 3 if 3 < x < 13 else 2, STONE[4]); c.px(x, y, STONE[5])
        if n == 14:
            c.p.reverse()
    elif n == 15:                                 # hammer
        c.line(7, 6, 7, 15, WOOD[4]); c.line(8, 6, 8, 15, WOOD[2]); c.rect(3, 1, 10, 5, STONE[3]); c.rect(3, 1, 10, 1, STONE[5]); c.rect(3, 5, 10, 1, STONE[1])
    elif n == 16:
        return at(boulder(0), -2, 1)
    elif n == 17:
        return at(mushroom(), 2, 3)
    elif n == 18:                                 # berries
        c.line(5, 9, 9, 2, LEAF[2]); c.line(11, 9, 9, 2, LEAF[2]); c.ell(12, 3, 2.6, 1.6, LEAF[4])
        for x, y in ((5, 11), (11, 10)):
            c.ell(x, y, 3.2, 3.2, RED[2]); c.ell(x - 1, y - 1, 1.2, 1, RED[3])
    elif n == 19:                                 # flower
        c.line(8, 8, 8, 15, LEAF[3]); c.ell(5.4, 12.6, 2.4, 1.2, LEAF[4])
        for x, y in ((8, 2.6), (4.4, 5), (11.6, 5), (5.8, 8.6), (10.2, 8.6)):
            c.ell(x, y, 2.4, 2.4, CREAM[5])
        c.ell(8, 5.8, 1.9, 1.9, GOLD[3])
    elif n == 20:                                 # shell
        P = hx("a8607a e59aa8 fbd0cc fff2ea"); c.ell(8, 8, 6.6, 6, lambda x, y: P[3] if (x + (y > 8)) % 3 else P[1]); c.rect(5, 12, 6, 2, P[1]); c.rect(6, 14, 4, 1, P[0])
    elif n == 21:
        return at(boulder(1), -2, 1)
    elif n == 22:                                 # gem
        c.poly([(4, 3), (12, 3), (15, 7), (8, 14.6), (1, 7)], CRYS[2]); c.poly([(4, 3), (12, 3), (15, 7), (1, 7)], CRYS[3]); c.poly([(1, 7), (6, 7), (8, 14)], CRYS[1]); c.poly([(5, 4), (9, 4), (7, 6)], CRYS[4])
    elif n == 23:                                 # crop
        c.ell(8, 9.4, 5.8, 5, lambda x, y: ramp(RED, 3.2 - (x + y - 11) * .18)); c.line(8, 5, 8, 1, LEAF[2]); c.poly([(8, 4), (3, 2), (5, 6)], LEAF[4]); c.poly([(8, 4), (13, 2), (11, 6)], LEAF[3]); c.px(5, 7, CREAM[5])
    elif n == 24:                                 # seeds
        c.poly([(4, 5), (12, 5), (14, 13), (11, 15), (5, 15), (2, 13)], lambda x, y: ramp(WOOD, 4.6 - (x - 3) * .25)); c.rect(5, 3, 6, 2, WOOD[4]); c.rect(4, 5, 8, 1, RED[2]); c.line(8, 3, 8, 0, LEAF[3]); c.px(9, 0, LEAF[4]); c.px(6, 1, LEAF[4]); c.rect(7, 9, 2, 3, LEAF[4])
    elif n == 25:
        return at(herb(), 2, 3)
    elif n == 26:                                 # gel
        S = hx("1a4638 237048 3aa854 74d060 b8f084 f0ffd0"); c.poly([(8, 1), (12, 7), (13, 11), (10, 14.6), (6, 14.6), (3, 11), (4, 7)], lambda x, y: ramp(S, 4.2 - (x + y - 10) * .17)); c.ell(6.4, 9, 1.2, 1.8, S[5])
    elif n == 27:                                 # map
        c.rect(1, 3, 14, 11, lambda x, y: hx("e8cc94 f6e4b8 d4b078")[(x // 5) % 3]); c.line(3, 11, 7, 8, RED[2]); c.line(7, 8, 9, 10, RED[2]); c.line(11, 5, 13, 7, RED[2]); c.line(13, 5, 11, 7, RED[2]); c.rect(3, 5, 3, 2, LEAF[3])
    elif n == 28:                                 # key
        c.ell(5, 6, 4, 4, GOLD[3]); c.ell(5, 6, 1.8, 1.8, None or INK); c.rect(8, 5, 7, 2, GOLD[3]); c.rect(12, 7, 2, 3, GOLD[2]); c.rect(9, 7, 1, 2, GOLD[2]); c.px(3, 4, GOLD[4])
    elif n == 29:                                 # shard
        c.poly([(9, 0), (13, 7), (10, 15), (4, 13), (5, 6)], CRYS[2]); c.poly([(9, 0), (8, 8), (4, 13), (5, 6)], CRYS[4]); c.poly([(8, 8), (10, 15), (4, 13)], CRYS[1])
    elif n == 30:                                 # parcel
        c.rect(2, 4, 12, 10, lambda x, y: ramp(WOOD, 4.8 - (y > 5) - (x > 11) * .7)); c.rect(7, 4, 2, 10, RED[2]); c.rect(2, 8, 12, 2, RED[2]); c.ell(5.6, 3, 2.4, 1.6, RED[3]); c.ell(10.4, 3, 2.4, 1.6, RED[3])
    elif n == 31:                                 # charm
        c.line(2, 1, 8, 7, WOOD[4]); c.line(14, 1, 8, 7, WOOD[4]); c.ell(8, 10.4, 4.2, 4.2, GOLD[2]); c.ell(8, 10.4, 2.6, 2.6, RED[2]); c.px(7, 9, CREAM[5])
    elif n == 32:                                 # star
        import math
        p = [(8 + (7.6 if k % 2 == 0 else 3.3) * math.sin(k * math.pi / 5), 8.4 - (7.6 if k % 2 == 0 else 3.3) * math.cos(k * math.pi / 5)) for k in range(10)]
        c.poly(p, lambda x, y: GOLD[3] if x + y < 18 else GOLD[2]); c.rect(6, 6, 2, 2, GOLD[4])
    elif n == 33:
        c = heart(hx("3a3a50 5c5c74 80809a a8a8bc"))
    elif n == 34:                                 # a face
        c.ell(8, 8.6, 6, 6, SKIN[2]); c.poly([(2, 8), (3, 2), (8, 0), (13, 2), (14, 8), (11, 5), (5, 5)], WOOD[2]); c.rect(5, 8, 2, 2, INK); c.rect(10, 8, 2, 2, INK); c.rect(6, 12, 4, 1, RED[2])
    elif n == 35:                                 # attention
        c.ell(8, 8, 7, 7.2, GOLD[3]); c.ell(6, 5, 2, 1.4, GOLD[4]); c.rect(7, 3, 2, 6, RED[1]); c.rect(7, 11, 2, 2, RED[1])
    elif n == 36:                                 # scroll
        c.rect(3, 3, 10, 11, hx("f6e4b8")[0]); c.rect(1, 1, 14, 3, hx("e8cc94")[0]); c.rect(1, 12, 14, 3, hx("d4b078")[0]); c.px(1, 2, WOOD[3]); c.px(14, 13, WOOD[3])
        for y in (6, 8, 10):
            c.rect(5, y, 6 - (y == 10) * 2, 1, WOOD[3])
    elif n == 37:                                 # music
        c.ell(4, 12.4, 2.6, 2, BLUE[3]); c.ell(11.6, 10.6, 2.6, 2, BLUE[3]); c.rect(5, 3, 2, 9, BLUE[3]); c.rect(12, 1, 2, 9, BLUE[3]); c.poly([(5, 3), (14, 1), (14, 4), (5, 6)], BLUE[4])
    elif n in (38, 39):                           # puff of dust
        for x, y, r in (((5, 9, 3.6), (11, 9, 3.6), (8, 6, 3.8), (8, 11, 3)) if n == 38 else ((3, 12, 1.9), (13, 11, 2.1), (8, 3, 2.1), (3, 4, 1.4), (13, 4, 1.4), (8, 13, 1.3))):
            c.ell(x, y, r, r, lambda i, j: ramp(SNOW, 5 - (i + j > 19)))
        c.outline(.7)
        return c
    elif n in (40, 47):                           # sun, moon
        if n == 40:
            import math
            for a in range(0, 360, 45):
                x, y = 7.5 + math.cos(math.radians(a)) * 6.8, 7.5 + math.sin(math.radians(a)) * 6.8
                c.px(round(x), round(y), GOLD[3]); c.px(round(7.5 + (x - 7.5) * .84), round(7.5 + (y - 7.5) * .84), GOLD[2])
            c.ell(8, 8, 4.4, 4.4, GOLD[3]); c.ell(7.2, 7.2, 2.6, 2.6, GOLD[4])
        else:
            c.ell(7.4, 8, 6.4, 6.8, GOLD[4])
            for y in range(16):
                for x in range(16):
                    if (x + .5 - 10.8) ** 2 + (y + .5 - 6) ** 2 < 30:
                        c.p[y][x] = None
            c.px(12, 4, CREAM[5]); c.px(13, 10, CREAM[4]); c.px(9, 7, CREAM[4])
        return c
    else:                                         # clouds and what falls from them
        A = SNOW if n in (41, 45) else hx("3f4a72 5b6890 7f8db0 a5b2cc c8d2e2 e4eaf2")
        if n == 44:                               # fog
            for y, x, w in ((2, 3, 9), (5, 1, 12), (8, 4, 11), (11, 0, 12), (14, 3, 9)):
                c.rect(x, y, w, 2, A[4]); c.rect(x, y + 1, w, 1, A[3])
            return c
        if n == 46:                               # wind
            for y, x, w in ((4, 0, 10), (8, 2, 12), (12, 0, 8)):
                c.rect(x, y, w, 2, SNOW[3]); c.rect(x, y, w, 1, SNOW[5]); c.rect(x + w, y - 2, 2, 3, SNOW[3]); c.rect(x + w - 2, y - 3, 3, 1, SNOW[5])
            return c
        d = 2 if n == 41 else 0
        c.ell(5, 7 + d, 4, 3.4, A[4]); c.ell(9.4, 5 + d, 4.6, 4.4, lambda x, y: ramp(A, 5 - (x + y > 15 + d))); c.ell(12, 7.4 + d, 3.4, 2.8, A[3]); c.rect(3, 8 + d, 11, 2, A[3])
        if n in (42, 43):
            for x in (4, 8, 12):
                c.line(x, 11, x - 1, 14, BLUE[3])
        if n == 43:
            c.poly([(8, 8), (11, 8), (9, 11), (11, 11), (6, 16), (7, 12), (5.6, 12)], GOLD[3])
        if n == 45:
            for x, y in ((3, 12), (8, 11), (12, 13), (5, 14), (10, 15)):
                c.rect(x, y, 2, 1, CREAM[5]); c.px(x, y + 1, SNOW[3])
        return c
    c.outline(.42)
    return c
