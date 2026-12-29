// Shared internals of the game core (not part of the public API).
#pragma once
#include "gamecore.h"
#include "gq_types.h"
#include "gq_mod.h"
#include "assets_gen.h"

// ---- tile ids (what stands on a map tile; gfx.cpp and world.cpp say how it looks)
enum {
  T_GRASS = 0, T_TUFT = 1, T_FLOWER = 2, T_PATH = 3,
  T_WATER = 4, T_WATER2 = 5, T_TREE = 6, T_ROCK = 7,
  T_ROOF_BLUE = 8, T_ROOF_RED = 11, T_ROOF_BROWN = 14,   // + 0/1/2 = left/middle/right
  T_WALL_WIN_L = 17, T_WALL_DOOR = 18, T_WALL_WIN_R = 19,
  T_FENCE = 20, T_DOCK = 21, T_BENCH = 22, T_STUMP = 23, T_LOGPILE = 24,
  T_FIRE = 25, T_FIRE2 = 26, T_SIGN_SHOP = 27, T_SIGN_TAVERN = 28,
  T_NONE = 0xFF
};

// ---- item, sign and weather icons (GX_ICON0 + id)
enum {
  I_AXE_UP = 0, I_AXE_DOWN = 1, I_ROD = 2, I_BOBBER = 3, I_LOG = 4,
  I_BUBBLE = 5, I_ZZZ = 6, I_FISH = 7, I_COIN = 8, I_WOOD = 9, I_HEART = 10,
  I_STAR = 32, I_FACE = 34,
  I_NONE = -1
};

enum { DIR_DOWN = 0, DIR_UP = 1, DIR_LEFT = 2, DIR_RIGHT = 3 };
// palette indices
enum { P_OUTLINE = 1, P_SAND = 7, P_WHITE = 13, P_GREY = 14, P_YELLOW = 15 };

// ---- shared state (gamecore.cpp) ----
extern uint8_t  g_ground[GC_ROWS][GC_COLS];
extern uint8_t  g_obj[GC_ROWS][GC_COLS];
extern uint16_t g_ui[16];       // untinted palette for HUD / dialogue
extern uint32_t g_dirty, g_cover;        // strips to redraw over their whole width; parts of strips: mark_rect
extern char     g_status[4][32];
extern int      g_hour, g_min, g_clock_valid;

uint32_t gc_rnd();
uint32_t gc_rng_get(void);
void gc_rng_set(uint32_t state);
int gc_scene_id(void);
void mark_rows(int y, int h);                  // whole strips
void mark_rect(int x, int y, int w, int h);    // only the 24 px blocks the rectangle touches
void unmark_strips(uint32_t mask);
int  look_channel(int v, int maxv, int c, int warm, int level, int indoor);   // one colour channel through the look (gfx.cpp makes its tables with it)
void str_copy(char* dst, const char* src, int cap);
int str_len(const char* s);
void set_tint(int r256, int g256, int b256);

int  look_is_dark(void);

// ---- drawing into one 240x16 strip whose top is at y0 ----
void fill_rect(uint16_t* out, int y0, int x, int y, int w, int h, uint16_t c);
void darken_rect(uint16_t* out, int y0, int x, int y, int w, int h);
void draw_text(uint16_t* out, int y0, int x, int y, const char* s, uint16_t c, int scale, int shadow);
void draw_text_n(uint16_t* out, int y0, int x, int y, const char* s, int n, uint16_t c, int scale);

// ---- village scene (game.cpp) ----
void world_draw_object(uint16_t* out, int y0, int tx, int ty);      // world.cpp: what stands on a tile
void world_draw_hero(uint16_t* out, int y0, int x, int y, int dir, int step);
void ui_clock_changed(void);
void village_init(uint32_t seed);
void village_tick(uint32_t dt);
void village_render(int s, uint16_t* out);
void village_status_changed();
void gq_pump(void);   // deliver queued events (game.cpp)
