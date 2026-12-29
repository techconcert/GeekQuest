"""Builds tools/shots.cpp with the real game core and writes the README screenshots to docs/screenshots/ (twice the size of the clock's screen).

    python3 tools/make_screenshots.py [name ...]      # needs g++ and Pillow
"""
import os
import subprocess
import sys
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
SRC = os.path.join(ROOT, "lib", "gamecore", "src")
OUT = os.path.join(ROOT, "docs", "screenshots")
EXE = os.path.join(os.environ.get("TMPDIR", "/tmp"), "gq_shots")
SHOTS = {
    "village": "area=0 run=2500", "forest": "area=1 run=900", "shore": "area=2 run=900", "cave": "area=3 run=900",
    "ruins": "area=4 run=900", "home": "area=5 run=600", "shop": "area=6 run=700", "tavern": "area=7 run=600 min=1170",
    "spring": "area=0 day=1 run=900", "autumn": "area=0 day=16 run=1500", "winter": "area=0 day=23 wx=5 temp=-30 run=1500", "night": "area=0 min=1290 run=2500",
    "festival": "day=6 min=1080 run=3000", "talk": "chat=1 run=12500", "card": "card=1 min=725",
    "deep_forest": "delve=1 seed=9 run=14000", "deep_caves": "delve=2 seed=9 run=14000", "deep_ruins": "delve=3 seed=9 run=14000",
    "boss_forest": "boss=0 run=9000", "boss_caves": "boss=9 run=9000", "boss_ruins": "boss=11 run=9000",
}


def main(only):
    srcs = [os.path.join(SRC, f) for f in sorted(os.listdir(SRC)) if f.endswith(".cpp")]
    subprocess.check_call(["g++", "-std=c++17", "-O2", "-o", EXE, os.path.join(ROOT, "tools", "shots.cpp")] + srcs)
    os.makedirs(OUT, exist_ok=True)
    for name, args in SHOTS.items():
        if only and name not in only:
            continue
        subprocess.check_call([EXE, EXE + ".ppm"] + args.split())
        im = Image.open(EXE + ".ppm")
        im.resize((im.width * 2, im.height * 2), Image.NEAREST).quantize(256, dither=Image.Dither.NONE).save(os.path.join(OUT, name + ".png"), optimize=True)
        print(name)


if __name__ == "__main__":
    main(sys.argv[1:])
