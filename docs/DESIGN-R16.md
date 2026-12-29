# GeekQuest r16: the "Storybook" graphics revamp

r16 brings the look of MiniGodus r9/r10 to GeekQuest. Only the picture changes: the maps, the walk grid, quests, shops, bosses, the save
format, the web pages, the recovery layer and the flash limits stay as they are, and an r15 save loads.

## 1. What we learned from MiniGodus

| Lesson | What r16 does |
|---|---|
| r9 shipped whole-strip redraws; a full map frame was four times dearer and walking was not smooth (27 fps average, loops of 120 ms). r10 fixed it with 24 px blocks. | Blocks from the first build (section 5). |
| Parts drawn at different times must fit together. | Every pixel is a pure function of the game state and a small display state. `test_dirty` compares marked blocks with a whole redraw, pixel for pixel. |
| Struct copies and byte loads from flash fault on the ESP8266. | Tables are read only through `GC_RD8/16/32`, are aligned to 4, and records are read field by field. |
| Flash is tight. | One art header, sprites coded at about 1.5 bits a pixel, palette swaps instead of second sprites, a size budget (section 6). |
| Text on tinted glass was hard to read. | The top and bottom bars are white on black in bold letters. |
| Emulated speed is not clock speed. | `tools/clockbench` counts instructions; the frame rate itself is read on the clock's status page. |
| Leftover art stays in the way. | The old sheets and renderer live in `archive/r15/`; nothing compiles them. |

## 2. The picture

* **Same light everywhere**: from the top left, tinted outlines, soft shadows on the ground to the right.
* **Ground**: the 15x15 tile maps stay the model. Outdoors and in caves the renderer eases between tile centres and adds noise, so paths,
  shores, ponds and rock get round, organic edges. Ruins and rooms keep straight edges.
  * water: darker with depth, foam at the shore, slow caustics; an earth bank under grass, wet sand on the beach
  * cave: rock tops with a stone face towards the viewer; ruins: brick faces; rooms: a tall plaster and timber back wall
* **Things** may be taller than their tile and are drawn from back to front together with the people, so the hero walks behind trees and houses.
* **Seasons**: the grass and leaf colours change by palette (blossom in spring, dry green in summer, orange in autumn, snow in winter, also on roofs).
* **Night**: moonlight, with warm light from windows, lanterns, the campfire, torches and hearths.
* **People** are 12x17 bodies; villagers share the body and differ by palette and headwear. The 15 deep bosses are drawn larger than a tile (the
  hit area is unchanged).
* **Bars**: white on black, Inter Bold with smoothed edges. The order in the top bar is unchanged: gold, focus item, season and day, weather and
  temperature, clock.

## 3. Drawing order of a strip

1. ground, 2. flat things (rug, tufts, bridge, dock), 3. per tile row: things, then actors standing in that row, 4. signs over heads and
boss shots, 5. light and look (season wash, day tint, colour depth) through small lookup tables, 6. weather, 7. bars, boxes and cards (never tinted).

## 4. Files

* `art/`: the painters (`art_base.py`, `r3.py` from MiniGodus; `build3d.py`: buildings and furniture as small 3D models,
  `things.py`, `folk.py`, `icons.py`), `gen.py` writes `lib/gamecore/src/gfx_art.h` and `gfx_ids.h`.
* `tools/shots.cpp`, `tools/make_screenshots.py`: any scene as a picture, for review and for the README.
* `tools/clockbench/`: instructions per picture and per step on the clock's processor.
* `lib/gamecore/src/gfx.cpp`, `gfx.h`: the renderer. `world.cpp` keeps maps, walking and the actor table.
* `tools/font5x7.py` and `tools/palette.py` still feed the small text and the safe mode screen (`assets_gen.h`).

## 5. Dirty blocks

`gc_dirty_mask()` keeps its meaning (one bit per strip). New: `gc_dirty_cols(s)` returns ten bits, one per 24 px block of strip `s`, and
`gc_render_part(s, out, x0, x1)` draws only that part (x0, x1 multiples of 24). Actors and animated things mark their own rectangles; water
rolls down the screen, two strips at a time; rain, snow and leaves mark only the blocks of their drops. The firmware joins runs of blocks with at
most one clean block between them and sends each run as its own window (`lcd::pushRect`).

## 6. Budgets

| | r15 | r16 limit |
|---|---|---|
| firmware .bin | 454,784 B | 481,280 B (CI) |
| art in flash | 18.8 KB | 46 KB |
| static RAM | 41.6 KB | +3 KB |

Reached: about 478.5 KB of 481.3 KB, 28.2 KB of art, 43.5 KB of static RAM. Two kinds of sprite coding: trees and people, which are on the screen by the
dozen, are packed in rows that can be skipped; everything else goes through a range coder that asks, pixel by pixel, "like the one above?
like the one to the left?" and is half the size (26.2 KB became 13.1 KB for all sprites).

Speed, counted by `tools/clockbench` (million instructions, no flash cache or SPI time):

| village by day | r15 | r16 |
|---|---|---|
| whole picture | 1.2 | 10.5 |
| average redraw per step | 0.29 | 0.74 |
| pixels sent per step | 13,542 | 3,709 |

One step has 5.3 million cycles at 30 frames a second, so ordinary play stays at the frame cap by this count; a whole new picture (another area, a
new step of the evening light) takes a few steps. The real frame rate has to be read on the clock's status page.

## 7. Safety

The recovery layer, rescue hotspot, safe mode, gates and flash writes are not touched. `firmware/main.cpp` and `st7789.cpp` change only in how a
strip is sent, so the recovery revision goes to 16. The safe mode screen keeps the old 5x7 font and does not use the new renderer.

## 8. Tests

All r15 tests, plus: `test_dirty` (section 1) over all areas, seasons, weathers and boss rooms; the `check_bin`; the browser test of the update page; the emulated preview.
