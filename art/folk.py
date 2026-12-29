"""People, animals, monsters and the bosses of the deep missions. Everybody stands on the lower edge of his tile."""
import math
from art_base import *  # noqa: F401,F403
from things import crown, ORANGE, CAVE, CRYS

# ------------------------------------------------------------------ people: one body, a palette each (o outline, s d skin, h H hair, t m k clothes, p b legs)
LEG = {"d": [["..oppoopbo..", "..oppoopbo..", "..obboobbo..", "...oo..oo..."], ["..opppopo...", "..oppoobbo..", "..obbo.oo...", "...oo......."], ["...opoppbo..", "..obboopbo..", "...oo.obbo..", "........oo.."]],
       "s": [["...oppbo....", "...oppbo....", "..obbbbo....", "...oooo....."], ["..oppobo....", "..oppoobo...", ".obbo.obbo..", "..oo...oo..."], ["...oppbo....", "...opbo.....", "...obbbo....", "....ooo....."]]}
BODY = {"d": ["...oooooo...", "..ohhhhhHo..", ".ohhhhhhHHo.", ".ohhsshsHHo.", ".ohsssssdHo.", ".ohsossodHo.", ".oosssssdoo.", "..odsssddo..", "..ottttmko..", ".ottttmmkko.", ".osttttmkdo.", ".osttttmkdo.", "..ommmmkko.."],
        "u": ["...oooooo...", "..ohhhhhHo..", ".ohhhhhhHHo.", ".ohhhhhhHHo.", ".ohhhhhhHHo.", ".ohhhhhHHHo.", ".oohhhHHHoo.", "..odHHHddo..", "..ottttmko..", ".ottttmmkko.", ".osttttmkdo.", ".osttttmkdo.", "..ommmmkko.."],
        "s": ["...ooooo....", "..ohhhhhoo..", ".ohhhhhhHHo.", ".osshhhhHHo.", ".osssshhHHo.", ".osossshHHo.", ".ossssddHo..", "..oosssdoo..", "...ottmko...", "..otttmkko..", "..ottsmkko..", "..ottsmkko..", "...ommkko..."]}
CLEG = [["..oppoobbo..", "...oo..oo..."], ["..oppoooo...", "...oo......."], ["...ooopbo...", ".......oo..."]]
PIDX = {"o": 1, "s": 2, "d": 3, "h": 4, "H": 5, "t": 6, "m": 7, "k": 8, "p": 9, "b": 10}
CHEER = [".oo.oooo.oo.", "osoohhhHooso", "ostohhhHHoso", "otohhsshHoko", ".oohssssdoo.", "..osossodo..", "..ossssddo..", "..odsooddo..", "..ottttmko..", "...otttmo...", "...ottmko...", "...ottmko...", "..ommmmkko.."]


def villager(d, f):
    return BODY[d] + LEG["s" if d == "s" else "d"][f]


def child(d, f):
    b = BODY[d]
    return b[0:3] + b[4:8] + [b[8], b[10], b[12]] + CLEG[f]


def cheer():
    return CHEER + LEG["d"][0]


# hair light/dark, clothes light/mid/dark, trousers/dark : outline and skin are shared
def folk(hair, cloth, leg, skin="f8d0a4 cf9070"):
    return hx("2a1e30 " + skin + " " + hair + " " + cloth + " " + leg)


FOLK = [folk("a8683c 7a4630", "7ab4f0 4482d4 2c539c", "7a5a48 4a3438"),        # the hero: brown hair, blue tunic
        folk("f4cc62 cc9036", "f08070 cc4048 8c2840", "a83a48 5a2438"),        # Mira
        folk("eceae4 b4b2c0", "78b06a 47804e 2c5644", "5e5666 3a3448", "f4c8a0 c48868"),        # Bram
        folk("5c3e38 3c2830", "fcd860 e0a434 a86c28", "6a86b8 3c4c78"),        # Pip
        folk("b8b4c0 8a8698", "c89ad8 9462b0 64407c", "e8e0d4 5a4a60", "f4c8a0 c48868"),        # Odda
        folk("9a6a3c 6c4630", "b8dc88 7cb25c 4c7c44", "c0a070 6a5040"),        # Finn
        folk("e8643c b03c30", "d8a878 a87450 744a38", "5a6a90 343c5c"),        # Tess
        folk("8ac86c 4f9450", "a48ae0 7050b8 483484", "584a90 302850"),        # Luma
        folk("c88444 8c5432", "98d078 5c9c50 38683c", "8a6a50 4c3834")]        # Wren


def heads():
    """Hats, braids and beards over the shared head, by villager and direction (down, up, side facing left). 12 wide like the body."""
    def art(rows, m, dy=0):
        c = Cv(18, 22, -3, -3); c.ascii(3, 3 + dy, rows, m); return c
    O = FOLK[0][0]
    hr = lambda n: {"o": O, "h": FOLK[n][3], "H": FOLK[n][4], "r": RED[2], "R": RED[3]}
    out = {}
    out["MIRA_D"] = art(["........oh..", ".........hh.", ".........hH.", ".........HH.", ".........rr.", ".........hH."], hr(1), 5)
    out["MIRA_U"] = art([".....hh.....", "....ohHo....", "....ohHo....", "....orro....", "....ohHo....", ".....oo....."], hr(1), 6)
    out["MIRA_S"] = art([".......hh...", ".......hHo..", ".......hHo..", ".......rro..", ".......hHo..", "........o..."], hr(1), 6)
    b = {"w": CREAM[5], "W": CREAM[3], "o": O}
    out["BRAM_D"] = art(["..owwwwwWo..", "..owwwwwWo..", "...owwwWo...", "....owWo....", ".....oo....."], b, 6)
    out["BRAM_S"] = art([".owww.......", ".owwwWo.....", ".owwWo......", "..owWo......", "...oo......."], b, 6)
    out["ODDA"] = art(["....oooo....", "...ohhhHo...", "...ohhHHo...", "....rrrr...."], hr(4), -2)
    s = {"o": O, "l": GOLD[3], "L": GOLD[2], "k": GOLD[1], "r": RED[2]}
    out["FINN_D"] = art(["....oooo....", "...ollLo....", "..olllLLLo..", "..orrrrrro..", "ollllllllLLo", ".okLLLLLLko."], s, -1)
    out["FINN_S"] = art(["...oooo.....", "..olllLo....", ".ollllLLoo..", ".orrrrrroo..", "ollllllllLLo", ".okLLLLLLko."], s, -1)
    out["TESS_D"] = art(["oo........oo", "ohho....ohHo", "ohho....ohHo", "orho....orHo", ".oo......oo."], hr(6), 3)
    out["TESS_S"] = art([".......ooo..", "......orhho.", "......ohhHHo", ".......ohHHo", "........ooo."], hr(6), 3)
    w = {"o": O, "l": BLUE[3], "L": BLUE[2], "k": BLUE[1], "y": GOLD[3], "Y": GOLD[4]}
    out["LUMA"] = art(["......oo....", ".....ollo...", "....ollLo...", "....olLLo...", "...ollYLko..", "...ollLLko..", "..oyyyyyyyo.", "olllllLLLLko", ".okkkkkkkko."], w, -5)
    g = {"o": O, "l": LEAF[4], "L": LEAF[3], "k": LEAF[2], "r": RED[3], "R": RED[2]}
    out["WREN_D"] = art([".........rr.", "...ooooorRr.", "..olllllRo..", ".ollllLLLko.", "ooLLLLLLkkoo", "..oooooooo.."], g, -2)
    out["WREN_S"] = art(["........rr..", "...ooooorR..", "..olllllRo..", ".ollllLLLko.", "oLLLLLLLkko.", ".oooooooo..."], g, -2)
    return out


HEAD_OF = [("MIRA_D", "MIRA_U", "MIRA_S"), ("BRAM_D", None, "BRAM_S"), (None, None, None), ("ODDA", "ODDA", "ODDA"), ("FINN_D", "FINN_D", "FINN_S"),
           ("TESS_D", "TESS_D", "TESS_S"), ("LUMA", "LUMA", "LUMA"), ("WREN_D", "WREN_D", "WREN_S")]


# ------------------------------------------------------------------ creatures
def ball(c, cx, cy, rx, ry, R, lift=3.1, k=1.7):
    c.ell(cx, cy, rx, ry, lambda x, y: ramp(R, round(lift - ((x + .5 - cx) / rx + (y + .5 - cy) / ry * 1.2) * k * .75 + (1.2 if ((x + .5 - cx) / rx + .42) ** 2 + ((y + .5 - cy) / ry + .5) ** 2 < .05 else 0))))


def eye(c, x, y, w=2, h=2, white=CREAM[5], pup=(30, 22, 44), dx=0):
    c.rect(x, y, w, h, white); c.rect(x + dx, y + h - max(1, h - 1), max(1, w - 1), max(1, h - 1), pup)


INK = (36, 24, 48)
SLIME = hx("1a4638 237048 3aa854 74d060 b8f084 f0ffd0")
BATC = hx("241c38 3c3058 5c4a80 806aa8 a894cc d0c4e8")
CRAB = hx("5c1a34 962a3a d0443c f07850 fcac80 ffe0c0")
GHOST = hx("7a80b4 a4acd4 ccd4ee e8eefa fbfcff ffffff")
KING = hx("1c2c70 2a50a8 3f80d8 6cb0f0 a8dcfc ecfaff")


def slime(f, R=SLIME):
    c = Cv(20, 16, -2, 0); s = f * 1.4
    c.poly([(3 - s * .6, 15), (2 - s * .6, 11 + s), (5, 6 + s), (10, 4 + s), (15, 6 + s), (18 + s * .6, 11 + s), (17 + s * .6, 15)], lambda x, y: ramp(R, round(4.2 - (x - 3) * .13 - (y - 5) * .16 + (y > 13) * -.6)))
    c.ell(6.6, 8 + s, 1.6, 1.2, R[5]); eye(c, 7, 9 + int(s), 2, 3); eye(c, 12, 9 + int(s), 2, 3); c.rect(9, 13, 3, 1, R[0]); c.outline(.5); c.shadow_ell(11, 15, 8, 1.4)
    return c


def bat(f, R=BATC):
    c = Cv(22, 18, -3, -2); u = (0, 5)[f]
    for s in (-1, 1):
        X = lambda v: 11 + s * v
        c.poly([(X(2), 8), (X(6), 3 + u), (X(11), 5 + u * 1.3), (X(9.6), 9 + u * .8), (X(7), 8 + u), (X(5), 11 + u * .5), (X(2), 12)], lambda x, y, s=s: ramp(R, 2.6 - (s > 0) * .8 - (x % 3 == 0) * .8))
    ball(c, 11, 9.5, 3.6, 3.8, R); c.poly([(8, 7), (8, 3), (10.4, 6)], R[3]); c.poly([(14, 7), (14, 3), (11.6, 6)], R[2]); c.px(9, 9, GOLD[4]); c.px(12, 9, GOLD[4]); c.px(9, 10, RED[2]); c.px(12, 10, RED[2]); c.px(10, 12, CREAM[5]); c.px(12, 12, CREAM[5])
    c.outline(.45)
    return c


def crab(f, R=CRAB):
    c = Cv(22, 16, -3, 0)
    for s in (-1, 1):
        X = lambda v: 11 + s * v
        for k in range(3):
            c.line(X(4 + k), 11, X(7 + k - f * (k % 2)), 14, R[1])
        c.line(X(5), 8, X(8), 5 + f, R[2]); ball(c, X(8), 4 + f, 2.6, 2.2, R); c.rect(X(8) - 1, 2 + f, 2, 2, None or R[0])
        c.rect(X(2.5) - 1, 3, 1, 4, R[1]); eye(c, int(X(2.5)) - 1, 2, 2, 2)
    ball(c, 11, 9.6, 6.4, 4, R); c.rect(9, 11, 5, 1, R[0]); c.outline(.45); c.shadow_ell(12, 14.4, 8, 1.4)
    return c


def ghost(f):
    c = Cv(20, 20, -2, -3); R = GHOST
    c.ell(10, 8, 6.6, 6.6, lambda x, y: ramp(R, 4.6 - (x - 5) * .22)); c.rect(4, 8, 13, 8, lambda x, y: ramp(R, 4.6 - (x - 5) * .22 - (y > 13) * .7))
    for k in range(3):
        x = 4 + k * 4.4; c.poly([(x, 15), (x + 4.4, 15), (x + 2.2 + (f - .5) * 2, 19)], lambda i, j: ramp(R, 2.6 - (i > 12)))
    c.rect(7, 6, 2, 4, INK); c.rect(12, 6, 2, 4, INK); c.px(7, 6, CREAM[5]); c.px(12, 6, CREAM[5]); c.ell(10.5, 12, 1.2, 1.4, INK); c.outline(.6)
    return c


def crown_gold(c, x, y, w=9):
    c.rect(x, y + 3, w, 3, lambda i, j: GOLD[3] if i < x + w * .6 else GOLD[2])
    for k in range(3):
        a = x + k * (w - 3) / 2; c.poly([(a, y + 3), (a + 1.5, y - .5), (a + 3, y + 3)], GOLD[3])
    c.px(x + w // 2, y + 4, RED[2]); c.px(x + 1, y + 4, BLUE[3]); c.px(x + w - 2, y + 4, BLUE[3]); c.rect(x, y + 5, w, 1, GOLD[1])


def king(k):
    R = KING if k < 2 else hx("7a4a70 c07090 f0a8b4 fcd4d0 fff0ea ffffff"); s = (0, 1.6, 2.4)[k]
    c = Cv(32, 28, -8, -12)
    c.poly([(3 - s, 27), (3 - s, 19 + s), (8, 11 + s), (16, 8 + s), (24, 11 + s), (29 + s, 19 + s), (29 + s, 27)], lambda x, y: ramp(R, round(4.4 - (x - 5) * .09 - (y - 9) * .12)))
    c.ell(10, 14 + s, 2.6, 1.8, R[5]); crown_gold(c, 11, 3 + int(s), 11)
    eye(c, 10, 16 + int(s), 4, 4, dx=1); eye(c, 19, 16 + int(s), 4, 4, dx=0); c.line(9, 14 + int(s), 13, 15 + int(s), R[0]); c.line(19, 15 + int(s), 23, 14 + int(s), R[0]); c.rect(12, 23, 9, 2, R[0]); c.px(13, 23, CREAM[5]); c.px(19, 23, CREAM[5])
    c.outline(.5); c.shadow_ell(17, 27, 13, 1.4)
    return c


def chicken(f):
    c = Cv(16, 14, 0, 2); ball(c, 8.4, 7, 4.4, 3.6, CREAM, 4.4); c.rect(3, 2 + f, 3, 5, CREAM[5]); c.rect(3, 0 + f, 3, 2, RED[2]); c.px(2, 4 + f, GOLD[2]); c.px(1, 4 + f, GOLD[2]); c.px(3, 6 + f, RED[2]); c.px(4, 3 + f, INK)
    c.poly([(11, 6), (15, 1), (15, 7)], CREAM[4]); c.rect(7, 10, 1, 3, GOLD[1]); c.rect(10, 10, 1, 3 - f, GOLD[1]); c.outline(.5); c.shadow_ell(9, 13, 5, 1.2)
    return c


def frog(f):
    c = Cv(16, 14, 0, 2); y = 2 if f else 0; R = SLIME
    ball(c, 8, 8 - y, 5, 3.8, R); ball(c, 3.6, 11 - y * .5, 2.6, 2, R); ball(c, 12.4, 11 - y * .5, 2.6, 2, R); c.rect(5, 10 - y, 6, 2, R[4])
    for x in (4, 9):
        c.rect(x, 2 - y + 1, 3, 3, R[3]); c.px(x + 1, 3 - y + 1, INK); c.px(x, 2 - y + 1, R[5])
    c.outline(.5); c.shadow_ell(8.6, 13, 6, 1.1)
    return c


def butterfly(f):
    c = Cv(14, 12, 1, 0)
    for s in (-1, 1):
        w = 5.4 if f == 0 else 2.6; X = lambda v: 7 + s * v
        c.poly([(X(.6), 5), (X(w), 0), (X(w + .6), 4), (X(1), 6)], (250, 150, 90) if s < 0 else (226, 110, 80)); c.poly([(X(.6), 6), (X(w - .4), 6), (X(w - 1), 10), (X(1), 8)], GOLD[3] if s < 0 else GOLD[2]); c.px(X(w - 1.4), 3, CREAM[5])
    c.rect(6, 3, 2, 7, INK); c.px(5, 1, INK); c.px(8, 1, INK)
    return c


def firefly():
    c = Cv(9, 9, 3, 3); c.ell(4.5, 4.5, 3.4, 3.4, lambda x, y: (190, 220, 90) if (x + y) % 2 else None); c.ell(4.5, 4.5, 1.8, 1.8, (250, 250, 150)); c.rect(4, 4, 1, 1, CREAM[5])
    return c


def bird():
    c = Cv(16, 11, 0, 3); ball(c, 7, 6, 4.4, 3, BLUE); c.ell(3.6, 3.6, 2.4, 2.2, BLUE[3]); c.px(3, 3, INK); c.poly([(2, 4), (-1, 5), (2, 5.6)], GOLD[2]); c.poly([(10, 5), (15, 2), (14, 6)], BLUE[1]); c.poly([(6, 5), (11, 5), (9, 8)], BLUE[1]); c.rect(5, 7, 3, 1, CREAM[4]); c.rect(6, 9, 1, 2, GOLD[1]); c.rect(8, 9, 1, 2, GOLD[1]); c.outline(.5)
    return c


def cat(k):
    R = hx("3a3040 5c5064 857a8c b0a6b0 d4ccce f4eee8")
    c = Cv(18, 16, -1, 0)
    if k == 3:
        ball(c, 9, 11, 7, 3.8, R); ball(c, 4.6, 10.6, 3, 2.6, R, 3.6); c.poly([(2, 9), (2.4, 6), (5, 8.4)], R[2]); c.line(3, 11, 5, 11, INK); c.line(9, 14, 15, 13, R[1])
    elif k == 0:
        ball(c, 9, 11, 4, 4, R); ball(c, 9, 6, 4.2, 3.6, R, 3.6); c.poly([(5, 5), (5, 0), (8.4, 3)], R[3]); c.poly([(13, 5), (13, 0), (9.6, 3)], R[1]); c.px(7, 6, (120, 200, 90)); c.px(11, 6, (120, 200, 90)); c.px(9, 7, (240, 140, 150)); c.rect(6, 14, 2, 2, R[5]); c.rect(10, 14, 2, 2, R[4])
    else:
        ball(c, 9.6, 9.6, 5.6, 3, R); ball(c, 4, 6.6, 3.2, 2.8, R, 3.6); c.poly([(1.4, 5), (1.4, 1), (4, 4)], R[3]); c.poly([(6.4, 5), (6.4, 1), (4.4, 4)], R[1]); c.px(2, 6, (120, 200, 90)); c.px(1, 7, (240, 140, 150)); c.line(14, 8, 16, 3 + k, R[2]); c.px(16, 2 + k, R[4])
        for x in ((5, 7, 11, 13) if k == 1 else (4, 8, 10, 14)):
            c.rect(x, 12, 1, 3, R[2]); c.px(x, 15, R[5])
    c.outline(.5); c.shadow_ell(10, 15.4, 6.4, 1.1)
    return c


# ------------------------------------------------------------------ the fifteen bosses of the deep missions, 28 x 28, facing left
def boss(n):
    c = Cv(30, 30, -7, -14)
    if n == 0:                                    # THORNBACK: a boar of roots with a back of thorns
        for x in (7, 11, 18, 22):
            c.rect(x, 22, 3, 6, WOOD[1]); c.rect(x, 27, 3, 1, WOOD[0])
        ball(c, 16.5, 17, 9.6, 7, WOOD)
        for k in range(7):
            x = 9 + k * 2.6; c.poly([(x, 13 - (k in (2, 3, 4)) * 2), (x + 2, 4 + abs(k - 3) * 1.4), (x + 4, 13 - (k in (2, 3)) * 2)], LEAF[4 - k // 3])
        ball(c, 7.4, 18.4, 5.6, 5, WOOD, 3.6); c.ell(3.4, 20, 2.4, 2, (226, 150, 130)); c.px(2, 20, INK); c.px(4, 20, INK); eye(c, 6, 15, 3, 3, GOLD[4], RED[1]); c.line(5, 14, 9, 14, WOOD[0]); c.poly([(4, 23), (3, 18.6), (6, 22)], CREAM[5]); c.poly([(9, 23), (10, 19), (11, 22)], CREAM[4])
    elif n == 1:                                  # OLD STUMP
        c.poly([(6, 8), (24, 8), (25, 21), (29, 27), (22, 25), (18, 29), (14, 25), (8, 29), (7, 25), (1, 27), (5, 20)], lambda x, y: ramp(WOOD, 4 - (x - 6) * .14 - (x % 5 == 0) * 1.2)); c.ell(15, 8, 9, 3.6, WOOD[5]); c.ell(15, 8, 5.6, 2, WOOD[4]); c.ell(15, 8, 2.4, 1, WOOD[2])
        for x in (8, 17):
            c.ell(x + 2, 15, 2.6, 2.4, INK); c.rect(x + 1, 14, 2, 2, GOLD[3])
        c.poly([(8, 20), (21, 20), (19, 24), (10, 24)], INK); c.rect(10, 20, 2, 2, CREAM[4]); c.rect(16, 20, 2, 2, CREAM[4]); crown(c, 22, 5, [(0, 0, 3.6), (-3, 1, 2.4)], LEAF, 5); c.rect(4, 14, 3, 2, LEAF[3])
    elif n == 2:                                  # QUEEN BEE
        for s, v in ((-1, 5), (1, 4)):
            c.ell(15 + s * 8, 9, 5.4, 4, lambda x, y, v=v: SNOW[v] if (x + y) % 5 else SNOW[2]); c.ell(15 + s * 7, 15, 3.8, 2.8, SNOW[v - 1])
        c.poly([(8.6, 14), (21.4, 14), (19.6, 23), (15, 29.6), (10.4, 23)], lambda x, y: ramp(GOLD if (y // 3) % 2 else hx("2a1e30 3c2a34 52383a 6a4a40 6a4a40"), 3.6 - (x - 9) * .2)); ball(c, 15, 9, 5, 4.8, GOLD, 2.8)
        eye(c, 10, 8, 3, 4, INK, INK); eye(c, 16, 8, 3, 4, INK, INK); c.px(10, 8, CREAM[5]); c.px(16, 8, CREAM[5]); c.rect(13, 13, 3, 1, RED[1]); crown_gold(c, 11, 0, 8)
    elif n == 3:                                  # MOSSMAW: a huge toad with moss on its back
        G = hx("1c3a2c 2e6238 4c9444 80c050 bce070 eefaa8")
        ball(c, 15, 18, 12.6, 9, G); crown(c, 17, 9.6, [(0, 0, 4), (6, 2, 4), (-4, 1, 3)], LEAF, 9)
        for x in (4, 20):
            ball(c, x + 2.6, 9, 3.8, 3.8, G, 3.6); c.ell(x + 2.4, 9, 2.2, 2.2, GOLD[3]); c.rect(x + 1, 8, 3, 2, INK)
        c.poly([(3, 17), (27, 17), (24, 24), (15, 26), (6, 24)], RED[0]); c.poly([(9, 21), (21, 21), (19, 25), (11, 25)], RED[3]); c.rect(3, 16, 24, 2, G[4]); c.rect(1, 25, 7, 3, G[2]); c.rect(22, 25, 7, 3, G[1])
    elif n == 4:                                  # CAPTAIN CAP: a mushroom captain
        c.poly([(9, 14), (21, 14), (22, 26), (19, 28), (11, 28), (8, 26)], lambda x, y: ramp(CREAM, 4.6 - (x - 9) * .2)); c.ell(15, 9.4, 13.6, 8.4, lambda x, y: ramp(RED, 3.4 - (x + y - 10) * .11) if y < 14 else None); c.rect(3, 13, 24, 2, RED[0])
        for x, y, r in ((8, 7, 2.6), (15, 4, 2.4), (21, 9, 2.4), (13, 10, 1.4)):
            c.ell(x, y, r, r * .8, CREAM[5])
        eye(c, 10, 17, 3, 3); eye(c, 17, 17, 3, 3); c.rect(16, 16, 5, 1, INK); c.rect(10, 16, 4, 1, INK); c.poly([(9, 22), (15, 21), (21, 22), (18, 24), (15, 23), (12, 24)], WOOD[1]); c.rect(8, 27, 5, 2, WOOD[1]); c.rect(17, 27, 5, 2, WOOD[1])
    elif n == 5:                                  # ROCKJAW: a golem of boulders
        for x, y, rx, ry in ((9, 26, 3.6, 3), (21, 26, 3.6, 3), (3.6, 19, 3.4, 5), (26, 19, 3.4, 5), (15, 17, 9, 7.6)):
            ball(c, x, y, rx, ry, STONE)
        ball(c, 14.4, 8.4, 6.6, 5.6, STONE, 3.6); c.rect(9, 7, 4, 2, INK); c.rect(15, 7, 4, 2, INK); c.px(10, 7, ORANGE[4]); c.px(16, 7, ORANGE[4]); c.px(11, 7, ORANGE[4]); c.px(17, 7, ORANGE[4])
        c.rect(8, 11, 13, 4, INK)
        for x in range(8, 21, 3):
            c.poly([(x, 11), (x + 3, 11), (x + 1.5, 13.6)], CREAM[4]); c.poly([(x, 15), (x + 3, 15), (x + 1.5, 12.6)], CREAM[3])
        c.line(17, 18, 20, 22, STONE[1]); c.line(11, 19, 13, 21, STONE[1]); c.rect(18, 14, 4, 1, LEAF[3])
    elif n == 6:                                  # GLOOMWING: a great night bat
        R = hx("141c48 22306c 34489c 5068c8 7c94e8 b8c8fc")
        for s in (-1, 1):
            X = lambda v: 15 + s * v
            c.poly([(X(3), 12), (X(8), 3), (X(14.6), 6), (X(14), 17), (X(11), 14), (X(9), 20), (X(6), 16), (X(3), 22)], lambda x, y, s=s: ramp(R, 2.4 - (s > 0) * .8 - ((x + y // 3) % 5 == 0) * 1)); c.line(X(8), 3, X(9), 19, R[0]); c.line(X(8), 3, X(14), 16, R[0])
        ball(c, 15, 16, 5, 7, R); c.poly([(10, 11), (10, 3), (14, 9)], R[3]); c.poly([(20, 11), (20, 3), (16, 9)], R[2]); eye(c, 11, 12, 3, 3, GOLD[4], RED[2]); eye(c, 16, 12, 3, 3, GOLD[4], RED[2]); c.rect(12, 17, 6, 2, INK); c.px(12, 18, CREAM[5]); c.px(17, 18, CREAM[5]); c.rect(12, 23, 2, 3, R[1]); c.rect(16, 23, 2, 3, R[1])
    elif n == 7:                                  # SHARDSHELL: a crab with a shell of crystals
        for s in (-1, 1):
            X = lambda v: 15 + s * v
            for k in range(3):
                c.line(X(6 + k * 2), 23, X(9 + k * 2), 28, WOOD[2]); c.line(X(6 + k * 2), 24, X(9 + k * 2), 29, WOOD[1])
            ball(c, X(11), 19, 3.6, 3.4, WOOD, 3.6); c.poly([(X(12), 15), (X(14.4), 17), (X(11), 19)], INK)
        for x, y, w, h in ((8, 7, 5, 12), (18, 6, 5, 13), (12, 1, 6, 17), (4, 12, 4, 8), (23, 12, 4, 8)):
            c.poly([(x, y + 3), (x + w / 2, y), (x + w, y + 3), (x + w, y + h), (x, y + h)], lambda i, j, x=x, w=w: CRYS[3] if i < x + w * .4 else CRYS[2] if i < x + w * .7 else CRYS[1]); c.px(x + 1, y + 3, CRYS[4])
        ball(c, 15, 21, 9.6, 5.4, WOOD); eye(c, 10, 18, 3, 3); eye(c, 17, 18, 3, 3); c.rect(12, 24, 7, 1, WOOD[0])
    elif n == 8:                                  # BORER: a worm out of its hole
        P = hx("6e2c44 a84e5c dc8478 f4b49c fcdcc0 fff4e4")
        c.ell(15, 26, 12, 3.4, WOOD[1]); c.ell(15, 25.4, 9.6, 2.2, INK)
        for k in range(4):
            ball(c, 15 + (0, 1, 1, 0)[k], 24 - k * 4.4, 6 + (k == 3) * .6, 3.8, P)
        c.ell(14, 8, 5, 5, P[1]); c.ell(14, 8, 3.6, 3.6, INK)
        for a in range(0, 360, 45):
            x, y = 14 + math.cos(math.radians(a)) * 3.8, 8 + math.sin(math.radians(a)) * 3.8; c.px(x, y, CREAM[5]); c.px(14 + (x - 14) * .7, 8 + (y - 8) * .7, CREAM[4])
        for x, y in ((4, 26), (24, 27), (8, 28), (21, 24)):
            c.rect(x, y, 3, 2, WOOD[3]); c.px(x, y, WOOD[4])
    elif n == 9:                                  # CINDER: a living ember
        F = hx("6a1428 a82830 e04c2c f88838 fcc850 fff4b0")
        for x, y, h in ((5, 14, 8), (9, 9, 11), (14, 5, 13), (19, 8, 11), (24, 13, 9)):
            c.poly([(x - 3.4, y + h), (x - 1, y + h * .4), (x + .6, y - 3), (x + 1.6, y + h * .4), (x + 3.4, y + h)], F[3]); c.poly([(x - 1.4, y + h), (x + .4, y + 1), (x + 1.4, y + h)], F[4])
        ball(c, 15, 19, 10, 8.6, F); c.poly([(8, 15), (14, 17), (13, 20), (8, 19)], F[5]); c.poly([(22, 15), (16, 17), (17, 20), (22, 19)], F[5]); c.rect(11, 17, 2, 3, INK); c.rect(18, 17, 2, 3, INK); c.poly([(10, 23), (20, 23), (15, 26)], F[0]); c.rect(13, 23, 2, 1, F[5]); c.rect(16, 23, 2, 1, F[5])
    elif n == 10:                                 # THE WARDEN: an empty suit of armour
        c.rect(10, 23, 4, 6, STONE[2]); c.rect(16, 23, 4, 6, STONE[1]); c.rect(9, 28, 5, 1, STONE[1]); c.rect(16, 28, 5, 1, STONE[0]); c.poly([(8, 12), (22, 12), (21, 24), (9, 24)], lambda x, y: ramp(STONE, 4.4 - (x - 8) * .2 - (y == 18) * 2)); ball(c, 7, 14, 3.6, 3.4, STONE, 3.8); ball(c, 23, 14, 3.6, 3.4, STONE)
        c.poly([(9.6, 11), (9.6, 5), (15, 2), (20.4, 5), (20.4, 11), (15, 13)], lambda x, y: ramp(STONE, 4.8 - (x - 9) * .2)); c.rect(10, 7, 10, 2, INK); c.px(12, 7, CRYS[3]); c.px(16, 7, CRYS[3]); c.px(12, 8, CRYS[2]); c.px(16, 8, CRYS[2]); c.poly([(14, 3), (16, -1), (22, 1), (18, 4)], RED[2])
        c.rect(2, 1, 2, 19, lambda x, y: STONE[5] if x == 2 else STONE[3]); c.rect(0, 18, 6, 1, GOLD[2]); c.rect(2, 19, 2, 4, WOOD[3]); c.poly([(21, 15), (29, 15), (29, 22), (25, 26), (21, 22)], lambda x, y: ramp(BLUE, 3 - (x > 25))); c.rect(24, 17, 2, 6, GOLD[3]); c.rect(22, 19, 6, 2, GOLD[3])
    elif n == 11:                                 # RATTLE KING: a crowned skull
        ball(c, 15, 13, 10, 9, CREAM, 4.2); c.poly([(8, 18), (22, 18), (20, 27), (10, 27)], lambda x, y: ramp(CREAM, 4 - (x - 9) * .16)); c.ell(10.6, 14, 3, 3.2, INK); c.ell(19, 14, 3, 3.2, INK); c.rect(10, 13, 2, 2, RED[3]); c.rect(18, 13, 2, 2, RED[3]); c.poly([(14.8, 16.4), (13, 20), (16.6, 20)], INK)
        c.rect(10, 23, 10, 1, INK)
        for x in (11, 13, 15, 17, 19):
            c.rect(x, 21, 1, 5, CREAM[1])
        crown_gold(c, 9, 0, 12); c.rect(4, 26, 8, 2, CREAM[4]); c.rect(18, 26, 8, 2, CREAM[3]); c.ell(4, 27, 2, 2, CREAM[5]); c.ell(26, 27, 2, 2, CREAM[4])
    elif n == 12:                                 # THE EYE
        for x, x1 in ((8, 4), (12, 10), (18, 20), (22, 26)):
            c.line(x, 20, x1, 28, RED[1]); c.line(x + 1, 20, x1 + 1, 28, RED[2])
        ball(c, 15, 13, 11.6, 11, hx("8c4a60 c08898 e4c8cc f8ecea ffffff ffffff"), 3.6); c.ell(12.6, 13, 6, 6.6, BLUE[2]); c.ell(12.2, 13, 5, 5.6, BLUE[3]); c.ell(12, 13, 2.8, 4, INK); c.rect(10, 10, 2, 2, CREAM[5])
        for a in ((22, 6, 19, 9), (25, 14, 20, 14), (21, 21, 18, 18)):
            c.line(*a, RED[2])
        c.ell(15, 3, 9, 3, lambda x, y: ramp(RED, 2.4 - (x > 17)) if y < 5 else None)
    elif n == 13:                                 # HEX: a hooded sorcerer
        R = hx("181440 2a2468 443c98 685cc8 988cec c8c0ff")
        c.poly([(15, 1), (22, 8), (24, 20), (27, 29), (3, 29), (6, 20), (8, 8)], lambda x, y: ramp(R, 3.6 - (x - 6) * .13 - ((x + y // 4) % 6 == 0) * .8 - (y > 26) * .7)); c.ell(14.4, 10.6, 5, 5.4, INK); c.rect(11, 9, 3, 2, GOLD[4]); c.rect(16, 9, 3, 2, GOLD[4]); c.px(12, 11, GOLD[2]); c.px(17, 11, GOLD[2])
        c.rect(6, 19, 18, 2, GOLD[2]); c.ell(5, 17, 2.4, 2.4, SKIN[1]); c.rect(3, 5, 2, 24, WOOD[3]); c.rect(4, 5, 1, 24, WOOD[1]); c.ell(4, 4, 3.4, 3.4, CRYS[1]); c.ell(3.6, 3.6, 2.2, 2.2, CRYS[3]); c.px(3, 2, CRYS[4])
        for x, y in ((12, 24), (19, 25), (16, 22)):
            c.px(x, y, GOLD[4])
    else:                                         # STONE IDOL
        R = hx("3a3a48 5c5e6c 84888c aeb2a8 d0d4c0 f0f4e0")
        c.rect(4, 25, 22, 4, lambda x, y: ramp(R, 3.4 - (y - 25) * .6 - (x > 19))); c.poly([(7, 3), (23, 3), (25, 25), (5, 25)], lambda x, y: ramp(R, 4 - (x - 6) * .13 - ((x * 3 + y * 7) % 23 == 0) * 1.4)); c.rect(6, 1, 18, 4, lambda x, y: ramp(R, 4.8 - (x - 6) * .1 - (y == 4) * 2))
        for x in (8, 17):
            c.rect(x, 8, 5, 4, INK); c.rect(x + 1, 9, 3, 2, (90, 240, 170)); c.rect(x + 1, 9, 1, 1, CREAM[5])
        c.rect(13, 10, 4, 6, R[3]); c.rect(16, 10, 1, 6, R[1]); c.rect(12, 15, 6, 1, R[1]); c.rect(8, 18, 14, 4, INK)
        for x in range(9, 21, 3):
            c.rect(x, 18, 2, 2, R[5]); c.rect(x, 20, 2, 2, R[3])
        c.rect(5, 22, 4, 2, LEAF[3]); c.rect(19, 5, 5, 2, LEAF[3]); c.px(20, 7, LEAF[4]); c.px(6, 24, LEAF[4])
    c.outline(.48)
    if n not in (2, 6, 12):
        c.shadow_ell(17, 28.4, 12.6, 1.6)
    return c


ANIMALS = {"SLIME0": slime(0), "SLIME1": slime(1), "BAT0": bat(0), "BAT1": bat(1), "CRAB0": crab(0), "CRAB1": crab(1), "GHOST0": ghost(0), "GHOST1": ghost(1), "KING0": king(0), "KING1": king(1), "KING2": king(2),
           "CHICKEN0": chicken(0), "CHICKEN1": chicken(1), "FROG0": frog(0), "FROG1": frog(1), "FLY0": butterfly(0), "FLY1": butterfly(1), "FIREFLY": firefly(), "BIRD": bird(), "CAT0": cat(0), "CAT1": cat(1), "CAT2": cat(2), "CAT3": cat(3)}
