// World: areas and interiors built from scripts, walk grid, path finding, actor table,
// area changes through the curtain, dynamic objects, sprite list and dirty tracking.
// (design 11.5; hero.cpp holds the scheduler and the activities, npc.cpp the others.)
#include "world_priv.h"
#include "gfx.h"
#include "gfx_ids.h"
#include "boss.h"
#include "map_data.h"
#include "delve.h"

Actor A[A_COUNT];

// ---------------------------------------------------------------- world state
static uint8_t  s_walk[GC_ROWS][GC_COLS];
static uint8_t  s_area;
static uint8_t  s_spot[SP_COUNT];
static struct { uint8_t tile, area, spot; } s_exit[6];
static uint8_t  s_nexit;
static uint8_t  s_fount_frame, s_fire_frame, s_bell_frame, s_zzz_frame;
static uint32_t s_fount_acc, s_fire_acc, s_bell_acc, s_dyn_acc, s_idle_acc, s_zzz_acc;
static int32_t  s_bell_ms;
static uint8_t  s_resync, s_rebuild;

struct Dyn { uint8_t area, tile, now, orig; uint16_t timer; };
static Dyn s_dyn[16];

static struct { uint8_t st, area, spot, show; uint16_t t; } s_tr;
enum { TR_IDLE, TR_CLOSE, TR_OPEN };

// ---- sprite list (static, 48 entries: 8 actors x at most 6 each)
struct Op { int16_t x, y, base; uint8_t id, flip, top, folk, rows; };   // base: the lower edge it is sorted by; top: drawn over everything
static Op s_ops[48];
static int s_nops;

// ------------------------------------------------------------------ helpers
int rnd_range(int lo, int hi) { return lo + (int)(gc_rnd() % (uint32_t)(hi - lo + 1)); }

static int ground_blocked(uint8_t g) {
  switch (g) {
    case T_WATER: case T_WATER2: case WT_VOID: case WT_WALL_IN: case WT_WALL_IN_WINDOW: case WT_CAVE_WALL:
    case WT_CAVE_WALL_TOP: case WT_RUIN_WALL: case WT_WAVE: case WT_WAVE2: return 1;
    default: return 0;
  }
}

static int obj_walkable(uint8_t o) {
  switch (o) {
    case T_DOCK: case T_BENCH: case WT_BRIDGE_H: case WT_BRIDGE_V: case T_WALL_DOOR: case WT_DOOR_MAT: case WT_BED_BOT:
    case WT_STOOL: case WT_SAND_SHELL: case WT_MUSHROOM: case WT_HERB: case WT_RUIN_DOOR: case WT_RUG: return 1;
    default: return 0;
  }
}

static int tile_walk(uint8_t g, uint8_t o) { return o == T_NONE ? !ground_blocked(g) : obj_walkable(o); }

void recompute_walk(void) {
  for (int y = 0; y < GC_ROWS; y++)
    for (int x = 0; x < GC_COLS; x++) s_walk[y][x] = (uint8_t)tile_walk(g_ground[y][x], g_obj[y][x]);
}

int walkable(int x, int y) { return x >= 0 && y >= 0 && x < GC_COLS && y < GC_ROWS && s_walk[y][x]; }

int aligned(const Actor* a) { return (a->x & 15) == 0 && (a->y & 15) == 0; }
int tile_x(const Actor* a) { return (a->x + 8) >> 4; }
int tile_y(const Actor* a) { return (a->y + 8) >> 4; }

// BFS on the 15x15 grid (uniform cost: same result as A*). A path is at most 48 tiles.
int find_path(Actor* a, int gx, int gy) {
  a->plen = a->pidx = 0;
  if (!walkable(gx, gy)) return 0;
  int sx = tile_x(a), sy = tile_y(a);
  if (sx < 0 || sy < 0 || sx >= GC_COLS || sy >= GC_ROWS) return 0;
  if (sx == gx && sy == gy) return 1;
  static uint8_t prev[GC_ROWS * GC_COLS];
  static uint8_t queue[GC_ROWS * GC_COLS];
  for (int i = 0; i < GC_ROWS * GC_COLS; i++) prev[i] = 0xFF;
  int qh = 0, qt = 0;
  uint8_t start = TI(sx, sy), goal = TI(gx, gy);
  queue[qt++] = start;
  prev[start] = start;
  static const int8_t DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};
  while (qh < qt) {
    uint8_t t = queue[qh++];
    if (t == goal) break;
    int x = TX(t), y = TY(t);
    for (int d = 0; d < 4; d++) {
      int nx = x + DX[d], ny = y + DY[d];
      if (!walkable(nx, ny)) continue;
      uint8_t n = TI(nx, ny);
      if (prev[n] != 0xFF) continue;
      prev[n] = t;
      queue[qt++] = n;
    }
  }
  if (prev[goal] == 0xFF) return 0;
  int len = 0;
  for (uint8_t t = goal; t != start && len <= 48; t = prev[t]) len++;
  if (len > 48) return 0;
  int i = len;
  for (uint8_t t = goal; t != start; t = prev[t]) a->path[--i] = t;
  a->plen = (uint8_t)len;
  return 1;
}

int arrived(const Actor* a) { return a->pidx >= a->plen && aligned(a); }

void face(Actor* a, int tx, int ty) {
  int dx = tx - tile_x(a), dy = ty - tile_y(a);
  if (dx > 0) a->dir = DIR_RIGHT;
  else if (dx < 0) a->dir = DIR_LEFT;
  else if (dy > 0) a->dir = DIR_DOWN;
  else if (dy < 0) a->dir = DIR_UP;
}

void place(Actor* a, int tx, int ty) {
  a->x = (int16_t)(tx * 16);
  a->y = (int16_t)(ty * 16);
  a->plen = a->pidx = 0;
  a->move_acc = 0;
}

void actor_clear(Actor* a) {
  uint8_t* p = (uint8_t*)a;
  for (unsigned i = 0; i < sizeof(Actor); i++) p[i] = 0;
  a->item = a->emote = I_NONE;
  a->ex = a->ey = -1;
  a->dir = DIR_DOWN;
  a->ms_per_px = 34;
}

Actor* actor_alloc(void) {
  for (int i = 1; i < A_COUNT; i++)
    if (A[i].kind == AK_NONE) { actor_clear(&A[i]); return &A[i]; }
  return 0;
}

static void move_actor(Actor* a, uint32_t dt) {
  a->move_acc = (uint16_t)(a->move_acc + dt);
  int guard = 0;
  while (a->move_acc >= a->ms_per_px && guard++ < 64) {
    a->move_acc = (uint16_t)(a->move_acc - a->ms_per_px);
    int moving = 0;
    if (a->pidx < a->plen) {
      uint8_t t = a->path[a->pidx];
      int tx = TX(t) * 16, ty = TY(t) * 16;
      if (aligned(a) && !walkable(TX(t), TY(t))) {   // the map changed under the path: stop here
        a->plen = a->pidx;
      } else {
        if (a->x != tx) {
          int d = tx > a->x ? 1 : -1;
          a->x = (int16_t)(a->x + d);
          a->dir = d > 0 ? DIR_RIGHT : DIR_LEFT;
        } else if (a->y != ty) {
          int d = ty > a->y ? 1 : -1;
          a->y = (int16_t)(a->y + d);
          a->dir = d > 0 ? DIR_DOWN : DIR_UP;
        }
        if (a->x == tx && a->y == ty) a->pidx++;
        moving = 1;
      }
    }
    if (moving) {
      if (++a->moved >= 6) { a->moved = 0; a->step = (uint8_t)((a->step + 1) & 3); }
    } else {
      a->step = 0;
      a->move_acc = 0;
      break;
    }
  }
}

// --------------------------------------------------------------- map build
static uint32_t s_rs;
static uint32_t scat_rnd(void) { s_rs ^= s_rs << 13; s_rs ^= s_rs >> 17; s_rs ^= s_rs << 5; return s_rs; }

#if !defined(ARDUINO_ARCH_ESP8266)
unsigned g_dbg_reach;   // host tests: reach_ok() calls, for the work bound of a room build
#endif

// every spot and exit still reachable from the entry?
static int reach_ok(void) {
#if !defined(ARDUINO_ARCH_ESP8266)
  g_dbg_reach++;
#endif
  if (s_spot[SP_ENTRY] == 0xFF) return 1;
  static uint8_t seen[GC_ROWS * GC_COLS], q[GC_ROWS * GC_COLS];
  for (int i = 0; i < GC_ROWS * GC_COLS; i++) seen[i] = 0;
  int qh = 0, qt = 0;
  q[qt++] = s_spot[SP_ENTRY];
  seen[s_spot[SP_ENTRY]] = 1;
  static const int8_t DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};
  while (qh < qt) {
    uint8_t t = q[qh++];
    for (int d = 0; d < 4; d++) {
      int nx = TX(t) + DX[d], ny = TY(t) + DY[d];
      if (!walkable(nx, ny) || seen[TI(nx, ny)]) continue;
      seen[TI(nx, ny)] = 1;
      q[qt++] = TI(nx, ny);
    }
  }
  for (int i = 0; i < SP_COUNT; i++) if (s_spot[i] != 0xFF && !seen[s_spot[i]]) return 0;
  for (int i = 0; i < s_nexit; i++) if (!seen[s_exit[i].tile]) return 0;
  return 1;
}

static int scatter_ground(uint8_t g) {
  return g == T_GRASS || g == T_TUFT || g == T_FLOWER || g == WT_SAND || g == WT_CAVE_FLOOR || g == WT_RUIN_FLOOR;
}

static int is_special(uint8_t t) {
  for (int i = 0; i < SP_COUNT; i++) if (s_spot[i] == t) return 1;
  for (int i = 0; i < s_nexit; i++) if (s_exit[i].tile == t) return 1;
  return 0;
}

static void scatter(int x0, int y0, int w, int h, uint8_t tile, int count, int opi, uint32_t seed) {
  s_rs = seed ^ ((uint32_t)(opi + 1) * 0x85EBCA6Bu);
  if (!s_rs) s_rs = 1;
  recompute_walk();
  int placed = 0;
  for (int tries = 0; tries < count * 6 && placed < count; tries++) {
    int x = x0 + (int)(scat_rnd() % (uint32_t)w), y = y0 + (int)(scat_rnd() % (uint32_t)h);
    if (x < 0 || y < 0 || x >= GC_COLS || y >= GC_ROWS) continue;
    if (g_obj[y][x] != T_NONE || !scatter_ground(g_ground[y][x]) || is_special(TI(x, y))) continue;
    if (!obj_walkable(tile)) {
      s_walk[y][x] = 0;
      if (!reach_ok()) { s_walk[y][x] = 1; continue; }
    }
    g_obj[y][x] = tile;
    placed++;
  }
}

static void fill(int type, int xy, int wh, uint8_t tile) {
  int x0 = xy >> 4, y0 = xy & 15, w = wh >> 4, h = wh & 15;
  if (w == 0) w = 16;
  if (h == 0) h = 16;
  for (int y = y0; y < y0 + h && y < GC_ROWS; y++)
    for (int x = x0; x < x0 + w && x < GC_COLS; x++) {
      if (type == MO_GROUND) g_ground[y][x] = tile;
      else g_obj[y][x] = tile;
    }
}

static void run_script(const MapOp* p, int season) {
  int skip = 0;
  for (int i = 0; i < 100; i++) {
    uint8_t op = GC_RD8(&p[i].op), xy = GC_RD8(&p[i].xy), wh = GC_RD8(&p[i].wh), tile = GC_RD8(&p[i].tile),
            arg = GC_RD8(&p[i].arg);
    if (op == MO_END) break;
    if (skip) { skip = 0; continue; }
    switch (op) {
      case MO_GROUND: case MO_OBJ: fill(op, xy, wh, tile); break;
      case MO_SCATTER: scatter(xy >> 4, xy & 15, (wh >> 4) ? (wh >> 4) : 16, (wh & 15) ? (wh & 15) : 16, tile, arg, i,
                                  (uint32_t)(0x9E3779B1u * (uint32_t)(s_area + 1))); break;
      case MO_HOUSE: {
        int x = xy >> 4, y = xy & 15;
        if (x + 2 < GC_COLS && y + 1 < GC_ROWS) {
          for (int k = 0; k < 3; k++) g_obj[y][x + k] = (uint8_t)(tile + k);
          g_obj[y + 1][x] = T_WALL_WIN_L;
          g_obj[y + 1][x + 1] = T_WALL_DOOR;
          g_obj[y + 1][x + 2] = T_WALL_WIN_R;
        }
        break;
      }
      case MO_SPOT: if (tile < SP_COUNT && (xy >> 4) < GC_COLS && (xy & 15) < GC_ROWS) s_spot[tile] = TI(xy >> 4, xy & 15); break;
      case MO_EXIT:
        if (s_nexit < 6 && (xy >> 4) < GC_COLS && (xy & 15) < GC_ROWS) {
          s_exit[s_nexit].tile = TI(xy >> 4, xy & 15); s_exit[s_nexit].area = tile; s_exit[s_nexit].spot = arg; s_nexit++;
        }
        break;
      case MO_IF_PROJECT: if (!econ_project_built(arg)) skip = 1; break;
      case MO_IF_SEASON: if (!((arg >> season) & 1)) skip = 1; break;
      default: break;
    }
  }
}

// ---------------------------------------------------- R8: rooms of a deep level (docs/DESIGN-R8.md 2.2)
// A room is a pure function of (G.s.dv_seed, dv_state, dv_cur, season, dv_seen bit); the global RNG is not used.
enum { DF_WALLOBJ = 1, DF_FEATOBJ = 2, DF_DOOROBJ = 4, DF_PATH = 8, DF_THICK = 16 };
struct DvRule { uint8_t floor, wall, feat, flags; };
static const DvRule DV_RULE[3] GC_ROM_ATTR = {
  {T_GRASS, T_TREE, T_WATER, DF_WALLOBJ | DF_PATH},
  {WT_CAVE_FLOOR, WT_CAVE_WALL, WT_CAVE_WALL, DF_THICK},
  {WT_RUIN_FLOOR, WT_RUIN_WALL, WT_RUIN_PILLAR, DF_FEATOBJ | DF_DOOROBJ},
};
// scatter rows per biome: tile, count, flags (bits 0-3 seasons, 16 = only in a room not left yet, 32 = in every second room)
static const uint8_t DV_SCAT[3][5][3] GC_ROM_ATTR = {
  {{T_TREE, 14, 15}, {T_ROCK, 2, 15}, {WT_BUSH, 2, 16 | 3}, {WT_MUSHROOM, 2, 16 | 5}, {WT_HERB, 2, 16 | 7}},
  {{WT_STALAG, 5, 15}, {T_ROCK, 2, 15}, {WT_ORE_ROCK, 3, 16 | 15}, {WT_GEM_ROCK, 1, 32 | 16 | 15}, {0, 0, 0}},
  {{T_ROCK, 3, 15}, {WT_BARREL, 2, 15}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}},
};
// Door (or exit marker) on side d at offset p: the wall tile is returned, the tile inside it goes to *in; n tiles
// inward become ground (obj on the first one). thick = rows of the top wall.
static int dv_door(int d, int p, int thick, int n, uint8_t ground, uint8_t obj, uint8_t* in) {
  static const int8_t IX[4] = {0, -1, 0, 1}, IY[4] = {1, 0, -1, 0};
  int x = (d & 1) ? (d == 1 ? 14 : 0) : p, y = (d & 1) ? p : (d == 2 ? 14 : 0), ix = IX[d], iy = IY[d], w = TI(x, y);
  for (int k = 0; k < n; k++, x += ix, y += iy) {
    g_ground[y][x] = ground;
    g_obj[y][x] = k ? (uint8_t)T_NONE : obj;
  }
  int m = d == 0 ? thick : 1;
  *in = TI(TX(w) + ix * m, TY(w) + iy * m);
  return w;
}

static int delve_build_room(void) {
  uint32_t seed = G.s.dv_seed ? G.s.dv_seed : 1;
  const DelveGraph* dg = delve_gen(seed);
  int r = G.s.dv_cur < dg->n ? G.s.dv_cur : 0;
  int b = G.s.dv_state - 1;
  if (b < 0 || b > 2) b = 0;
  int season = cal_season() & 3, fresh = !((G.s.dv_seen >> r) & 1), kind = delve_kind(r);
  const DvRule* ru = &DV_RULE[b];
  uint8_t floor = GC_RD8(&ru->floor), wall = GC_RD8(&ru->wall), feat = GC_RD8(&ru->feat), fl = GC_RD8(&ru->flags);
  int thick = (fl & DF_THICK) ? 2 : 1, wtype = (fl & DF_WALLOBJ) ? MO_OBJ : MO_GROUND;
  int gap = (fl & DF_PATH) ? 3 : 1;
  uint8_t gnd = (fl & DF_PATH) ? (uint8_t)T_PATH : floor, in;
  fill(MO_GROUND, 0, ALL, floor);
  fill(wtype, XY(0, 0), WH(15, 1), wall); fill(wtype, XY(0, 14), WH(15, 1), wall);
  fill(wtype, XY(0, 1), WH(1, 13), wall); fill(wtype, XY(14, 1), WH(1, 13), wall);
  if (fl & DF_THICK) { fill(MO_GROUND, XY(0, 1), WH(15, 1), wall); fill(MO_GROUND, XY(0, 0), WH(15, 1), WT_CAVE_WALL_TOP); }
  s_spot[SP_ENTRY] = TI(7, 12);
  s_rs = dvh(seed, (uint32_t)r, 4) | 1;               // the room's own xorshift stream
  int l = dg->link[r] & 15, mk = (kind & DK_EXIT) ? ((l << 2 | l >> 2) & 15) : 0;   // mk: the way out, opposite the single door
  for (int d = 0; d < 4; d++) {
    int door = (l >> d) & 1, p = 7;                   // doors sit mid-edge, so both rooms agree (cut list of the design)
    if (!(door | ((mk >> d) & 1))) continue;
    int w = dv_door(d, p, thick, (door || b != 2) ? (d || !(fl & DF_THICK) ? gap : 2) : 0,
                    (door && (fl & DF_DOOROBJ)) ? wall : gnd, (door && (fl & DF_DOOROBJ)) ? (uint8_t)WT_RUIN_DOOR : (uint8_t)T_NONE, &in);
    if (door) {
      s_spot[SP_TARGET_A + d] = in;
      s_exit[s_nexit].tile = (uint8_t)w; s_exit[s_nexit].area = GQ_AREA_DELVE; s_exit[s_nexit++].spot = (uint8_t)d;
    } else {
      s_spot[SP_DOOR] = in;
      if (b == 2) { g_obj[TY(w)][TX(w)] = WT_STAIRS; g_obj[7][7] = WT_ALTAR; }
      else if (b == 1) g_ground[TY(w)][TX(w)] = WT_CAVE_EXIT;
    }
  }
  uint32_t hs = scat_rnd();                            // middle feature: one block inside x 4..10, y 5..9 (or none)
  int bw = 1 + (int)(hs >> 4) % 3, bh = 1 + (int)(hs >> 6) % 3;
  // R11: an exit room is the boss arena: no middle block and no first scatter row
  if ((hs & 3) && !(kind & DK_EXIT)) fill((fl & DF_FEATOBJ) ? MO_OBJ : MO_GROUND, XY(4 + (int)(hs >> 8) % (8 - bw), 5 + (int)(hs >> 12) % (6 - bh)), WH(bw, bh), feat);
  if (kind & DK_CHEST) {                              // a chest in a corner of the ring (doors are mid-edge): always reachable
    int x = (hs & 4) ? 12 : 2, y = (hs & 8) ? 10 : 3;
    g_obj[y][x] = fresh ? WT_CHEST : WT_CHEST_OPEN;
    s_spot[SP_SITE] = TI(x, y + 1);
  }
  uint32_t sseed = scat_rnd();
  for (int k = 0; k < 5; k++) {
    const uint8_t* e = DV_SCAT[b][k];
    uint8_t f = GC_RD8(&e[2]);
    if ((k == 0 && (kind & DK_EXIT)) || !((f >> season) & 1) || ((f & 16) && !fresh) || ((f & 32) && (sseed & 1))) continue;
    scatter(1, 1, 13, 13, GC_RD8(&e[0]), GC_RD8(&e[1]), k, sseed >> 1);
  }
  return r;
}

static void apply_dyn(void) {
  for (int i = 0; i < 16; i++)
    if (s_dyn[i].timer && s_dyn[i].area == s_area) g_obj[TY(s_dyn[i].tile)][TX(s_dyn[i].tile)] = s_dyn[i].now;
}

void world_build_area(int area) {
  if (area < 0 || area > GQ_AREA_DELVE) area = GQ_AREA_VILLAGE;
  s_area = (uint8_t)area;
  for (int y = 0; y < GC_ROWS; y++)
    for (int x = 0; x < GC_COLS; x++) { g_ground[y][x] = T_GRASS; g_obj[y][x] = T_NONE; }
  for (int i = 0; i < SP_COUNT; i++) s_spot[i] = 0xFF;
  s_nexit = 0;
  int season = cal_season() & 3, salt = area * 31;
  switch (area) {
    case GQ_AREA_VILLAGE: run_script(MAP_VILLAGE, season); run_script(MAP_VILLAGE2, season); break;
    case GQ_AREA_FOREST: run_script(MAP_FOREST, season); break;
    case GQ_AREA_SHORE: run_script(MAP_SHORE, season); break;
    case GQ_AREA_CAVE: run_script(MAP_CAVE, season); break;
    case GQ_AREA_RUINS: run_script(MAP_RUINS, season); break;
    case GQ_AREA_HOME: run_script(MAP_HOME, season); break;
    case GQ_AREA_SHOP: run_script(MAP_SHOP, season); break;
    case GQ_AREA_DELVE: salt += delve_build_room() * 37; break;
    default: run_script(MAP_TAVERN, season); break;
  }
  if (area == GQ_AREA_VILLAGE && cal_festival() >= 0) {   // festival decoration (non-blocking spots only)
    static const uint8_t F[4] = {TI(6, 5), TI(8, 5), TI(10, 8), TI(11, 8)};
    for (int i = 0; i < 4; i++) {
      uint8_t t = F[i];
      if (g_obj[TY(t)][TX(t)] == T_NONE) g_obj[TY(t)][TX(t)] = (uint8_t)(i < 2 ? WT_FEST_LIGHTS : WT_FEST_TABLE);
    }
  }
  // decoration of plain grass: depends on the area and the season only
  for (int y = 0; y < GC_ROWS; y++)
    for (int x = 0; x < GC_COLS; x++) {
      if (g_ground[y][x] != T_GRASS) continue;
      uint32_t h = ((uint32_t)(x * 73 + y * 151 + salt) * 2654435761u) >> 24;
      int r = (int)(h & 15);
      int fl = season == GQ_SPRING ? 4 : (season == GQ_SUMMER ? 2 : 0);
      int tu = season == GQ_SPRING ? 8 : (season == GQ_SUMMER ? 6 : 5);
      if (r < fl) g_ground[y][x] = T_FLOWER;
      else if (r < tu) g_ground[y][x] = T_TUFT;
    }
  apply_dyn();
  recompute_walk();
  s_nops = 0;                                    // nobody is drawn until the next tick has placed them
  gfx_map_changed(area);
}

int world_spot(int spot, int* tx, int* ty) {
  if (spot < 0 || spot >= SP_COUNT || s_spot[spot] == 0xFF) return 0;
  if (tx) *tx = TX(s_spot[spot]);
  if (ty) *ty = TY(s_spot[spot]);
  return 1;
}

int world_find_exit(int target_area, int* tx, int* ty, int* arg) {
  for (int i = 0; i < s_nexit; i++)
    if (s_exit[i].area == target_area) {
      if (tx) *tx = TX(s_exit[i].tile);
      if (ty) *ty = TY(s_exit[i].tile);
      if (arg) *arg = s_exit[i].spot;
      return 1;
    }
  return 0;
}

int world_area(void) { return s_area; }

int world_area_open(int area) {
  switch (area) {
    case GQ_AREA_SHORE: return econ_project_built(PRJ_BRIDGE);
    case GQ_AREA_CAVE: return econ_tool(GQ_TOOL_PICK) >= 1;
    case GQ_AREA_RUINS: return econ_tool(GQ_TOOL_LANTERN) >= 1;
    default: return area >= 0 && area < GQ_AREA_COUNT;
  }
}

// first step of the shortest route between two areas (BFS over the 8-node graph)
int world_next_hop(int from, int to) {
  static const uint8_t ADJ[GQ_AREA_COUNT] = {
    0xEE /*village: forest shore cave home shop tavern*/, 0x11 /*forest: village ruins*/, 0x01, 0x01, 0x02, 0x01, 0x01, 0x01 };
  // ADJ bits: bit n = area n. village: 1,2,3,5,6,7 = 0xEE. forest: 0,4 = 0x11. ruins: forest = 0x02.
  if (from == to || from < 0 || to < 0 || from >= GQ_AREA_COUNT || to >= GQ_AREA_COUNT) return -1;
  int prev[GQ_AREA_COUNT], q[GQ_AREA_COUNT], qh = 0, qt = 0;
  for (int i = 0; i < GQ_AREA_COUNT; i++) prev[i] = -1;
  prev[from] = from;
  q[qt++] = from;
  while (qh < qt) {
    int a = q[qh++];
    for (int b = 0; b < GQ_AREA_COUNT; b++)
      if ((ADJ[a] >> b) & 1 && prev[b] < 0) { prev[b] = a; q[qt++] = b; }
  }
  if (prev[to] < 0) return -1;
  int c = to;
  for (int i = 0; i < GQ_AREA_COUNT && prev[c] != from; i++) c = prev[c];
  return c;
}

// ------------------------------------------------------- dynamic objects
static int mark_objects(int a, int b);
static void mark_object(int tx, int ty) { mark_rect(tx * 16 - 8, ty * 16 - 20, 32, 40); }

void world_obj_change(int tx, int ty, int now, int regrow_s) {
  if (tx < 0 || ty < 0 || tx >= GC_COLS || ty >= GC_ROWS) return;
  if (s_area == GQ_AREA_DELVE) {   // generated rooms keep no timers: the change is final until the room is rebuilt
    g_obj[ty][tx] = (uint8_t)now;
    recompute_walk();
    mark_object(tx, ty);
    return;
  }
  uint8_t t = TI(tx, ty);
  int slot = -1, lowest = 0;
  for (int i = 0; i < 16; i++) {
    if (s_dyn[i].timer && s_dyn[i].area == s_area && s_dyn[i].tile == t) { slot = i; break; }
  }
  uint8_t orig = g_obj[ty][tx];
  if (slot < 0) {
    for (int i = 0; i < 16; i++) if (!s_dyn[i].timer) { slot = i; break; }
    if (slot < 0) {   // table full: the entry that is closest to growing back grows back now
      for (int i = 1; i < 16; i++) if (s_dyn[i].timer < s_dyn[lowest].timer) lowest = i;
      if (s_dyn[lowest].area == s_area) g_obj[TY(s_dyn[lowest].tile)][TX(s_dyn[lowest].tile)] = s_dyn[lowest].orig;
      slot = lowest;
    }
    s_dyn[slot].orig = orig;
  }
  s_dyn[slot].area = s_area; s_dyn[slot].tile = t; s_dyn[slot].now = (uint8_t)now;
  s_dyn[slot].timer = (uint16_t)(regrow_s < 1 ? 1 : (regrow_s > 60000 ? 60000 : regrow_s));
  g_obj[ty][tx] = (uint8_t)now;
  recompute_walk();
  mark_object(tx, ty);
}

static int occupied(int x, int y) {
  for (int i = 0; i < A_COUNT; i++)
    if (A[i].kind != AK_NONE && A[i].visible && tile_x(&A[i]) == x && tile_y(&A[i]) == y) return 1;
  return 0;
}

static void dyn_tick(void) {
  for (int i = 0; i < 16; i++) {
    Dyn* d = &s_dyn[i];
    if (!d->timer || --d->timer) continue;
    int x = TX(d->tile), y = TY(d->tile);
    uint8_t next = d->orig;
    int again = 0;
    if (d->now == WT_CROP_0) { next = WT_CROP_1; again = 1; }
    if (d->area == s_area && !tile_walk(g_ground[y][x], (uint8_t)next) && occupied(x, y)) { d->timer = 5; continue; }
    d->now = next;
    if (again) d->timer = 300;
    if (d->area == s_area) { g_obj[y][x] = next; recompute_walk(); mark_object(x, y); }
  }
}

// make sure nobody stands on a tile that is blocked now (map rebuilt, project built)
static void fix_actors(void) {
  for (int i = 0; i < A_COUNT; i++) {
    Actor* a = &A[i];
    if (a->kind == AK_NONE || !a->visible) continue;
    int x = tile_x(a), y = tile_y(a);
    if (walkable(x, y) && aligned(a)) continue;
    if (walkable(x, y)) continue;
    int done = 0;
    for (int r = 1; r < GC_COLS && !done; r++)
      for (int dy = -r; dy <= r && !done; dy++)
        for (int dx = -r; dx <= r && !done; dx++) {
          if (dx != -r && dx != r && dy != -r && dy != r) continue;
          if (walkable(x + dx, y + dy)) { place(a, x + dx, y + dy); done = 1; }
        }
    if (!done) a->visible = 0;
  }
}

// --------------------------------------------------------------- area change
static void enter_area(int area, int spot, int show) {
  world_build_area(area);
  for (int i = 1; i < A_COUNT; i++) actor_clear(&A[i]);
  Actor* h = &A[A_HERO];
  int tx = 0, ty = 0;
  if (!world_spot(spot, &tx, &ty) && !world_spot(SP_ENTRY, &tx, &ty)) {
    for (int y = 0; y < GC_ROWS; y++) for (int x = 0; x < GC_COLS; x++) if (walkable(x, y)) { tx = x; ty = y; y = GC_ROWS; break; }
  }
  place(h, tx, ty);
  h->dir = DIR_DOWN;
  if (show) {
    if (!h->visible) { h->visible = 1; h->emote = I_NONE; h->ex = h->ey = -1; }
  } else {   // night camera: the hero sleeps indoors, a Zzz sits above his door
    int dx = 2, dy = 3;
    world_find_exit(GQ_AREA_HOME, &dx, &dy, 0);
    h->visible = 0;
    h->emote = I_ZZZ;
    h->ex = (int16_t)(dx * 16);
    h->ey = (int16_t)(dy * 16 - 14);
  }
  npc_populate();
  gc_mark_all_dirty();
}

void world_instant_area(int area, int spot) {
  s_tr.st = TR_IDLE;
  enter_area(area, spot, 1);
}

int world_change_area(int area, int spot, int show_hero) {
  if (s_tr.st != TR_IDLE || area < 0 || area > GQ_AREA_DELVE) return 0;
  s_tr.st = TR_CLOSE; s_tr.area = (uint8_t)area; s_tr.spot = (uint8_t)spot; s_tr.show = (uint8_t)show_hero; s_tr.t = 0;
  ui_curtain(1);
  return 1;
}

int world_transition_busy(void) { return s_tr.st != TR_IDLE; }

static void transition_tick(uint32_t dt) {
  if (s_tr.st == TR_IDLE) return;
  s_tr.t = (uint16_t)(s_tr.t + (dt > 1000 ? 1000 : dt));
  if (s_tr.st == TR_CLOSE) {
    if (ui_curtain_closed() || s_tr.t >= 450) {     // the timer is for a curtain that never reports closed
      enter_area(s_tr.area, s_tr.spot, s_tr.show);
      ui_curtain(0);
      s_tr.st = TR_OPEN;
      s_tr.t = 0;
    }
  } else if (s_tr.t >= 330) {
    s_tr.st = TR_IDLE;
    gq_emit(GQ_EV_AREA, s_area, 0);
  }
}

void world_chime(void) { s_bell_ms = 6000; mark_objects(WT_BELL_BASE, WT_BELL_BASE); }

// ------------------------------------------------------ sprite composition
static int actor_ops(int i, Op* ops) {
  const Actor* a = &A[i];
  int n = 0;
  static const uint8_t cycle[4] = {0, 1, 0, 2};
  if (a->kind == AK_NONE) return 0;
  int flip = a->dir == DIR_RIGHT, tall = 0;
  int16_t base = (int16_t)(a->y + 16);
  if (a->visible) {
    if (a->kind == AK_HERO || a->kind == AK_VILLAGER) {
      int face_ = a->dir == DIR_DOWN ? 0 : (a->dir == DIR_UP ? 1 : 2), child = a->id == GQ_NPC_PIP && a->kind == AK_VILLAGER;
      int npc = a->kind == AK_VILLAGER ? a->id : 0;
      Op body = {a->x, a->y, base, (uint8_t)((child ? GX_C_d0 : GX_V_d0) + face_ * 3 + cycle[a->step]), (uint8_t)flip, 0, (uint8_t)(npc <= 8 ? npc : 0), 99};
      Op item = {0, 0, base, 0, 0, 0, 0, 99};
      int has_item = a->item != I_NONE, item_behind = a->dir == DIR_UP && a->pose == POSE_NORMAL, hd = gfx_head(npc, a->dir);
      Op head = {a->x, a->y, base, (uint8_t)(hd < 0 ? 0 : hd), (uint8_t)flip, 0, 0, 99};
      switch (a->pose) {
        case POSE_BED: body.id = GX_V_d0; body.flip = 0; body.y = (int16_t)(a->y - 18); body.rows = 5; hd = -1; break;      // only the hair shows on the pillow
        case POSE_SIT: body.y = head.y = (int16_t)(a->y + 2); body.rows = 14; break;
        case POSE_SWING:                                                    // a step forward and the sword
          body.id = (uint8_t)(body.id - cycle[a->step] + 1);
          has_item = 1;
          item.id = GX_ICON0 + (a->dir == DIR_DOWN ? WI_SWORD_DOWN : WI_SWORD_UP);
          item.x = (int16_t)(a->x + (a->dir == DIR_LEFT ? -9 : (a->dir == DIR_RIGHT ? 9 : (a->dir == DIR_UP ? 5 : -5))));
          item.y = (int16_t)(a->y + (a->dir == DIR_DOWN ? 9 : (a->dir == DIR_UP ? -11 : -4)));
          item_behind = a->dir == DIR_UP;
          break;
        case POSE_HURT: body.id = GX_V_CHEER; body.flip = 1; body.y = (int16_t)(a->y + 1); break;
        case POSE_CHEER: if (!child) { body.id = GX_V_CHEER; body.y = head.y = (int16_t)(a->y - 1); } break;
        default: break;
      }
      if (child) head.y = (int16_t)(a->y + 6);
      if (a->item != I_NONE && a->pose != POSE_SWING) {
        item.id = (uint8_t)(GX_ICON0 + a->item);
        if (a->item == I_LOG) { item.x = a->x; item.y = (int16_t)(a->y - 12); item_behind = 0; }
        else if (a->item == I_ROD) {
          item.flip = (uint8_t)(a->dir == DIR_LEFT);
          item.x = (int16_t)(a->x + (a->dir == DIR_LEFT ? -10 : 10));
          item.y = (int16_t)(a->y - 6);
        } else {  // axe, pick, hammer
          item.flip = (uint8_t)(a->dir == DIR_LEFT);
          item.x = (int16_t)(a->x + (a->dir == DIR_LEFT ? -9 : (a->dir == DIR_RIGHT ? 9 : 6)));
          item.y = (int16_t)(a->y + (a->dir == DIR_DOWN ? 2 : -3));
        }
      }
      if (has_item && item_behind) ops[n++] = item;
      ops[n++] = body;
      if (hd >= 0) { ops[n++] = head; tall = 3; }
      if (has_item && !item_behind) ops[n++] = item;
      if (a->item == I_ROD) {
        Op bob = {(int16_t)(a->x + 26), (int16_t)(a->y + 6 + a->bob), base, GX_ICON0 + I_BOBBER, 0, 0, 0, 99};
        ops[n++] = bob;
      }
    } else {
      int id, fl = flip;
      if (a->kind == AK_CRITTER) {
        static const uint8_t first[5] = {GX_CHICKEN0, GX_FROG0, GX_FLY0, GX_FIREFLY, GX_BIRD};
        int t = a->id < 5 ? a->id : 0;
        id = first[t] + (t < 3 ? (a->anim & 1) : 0);
      } else if (a->kind == AK_CAT) {
        id = a->pose == POSE_BED ? GX_CAT3 : (a->dir == DIR_DOWN || a->dir == DIR_UP ? GX_CAT0 : GX_CAT1 + (a->step & 1));
      } else if (a->phase) {                                                // a boss of the deep missions faces the hero
        id = GX_BOSS0 + a->phase - 1;
        fl = A[A_HERO].x > a->x;
        tall = 13;
      } else if (a->id == GQ_MON_BOSS) {
        id = a->pose == POSE_HURT ? GX_KING2 : GX_KING0 + (a->anim & 1);
        fl = 0;
        tall = 11;
      } else {
        static const uint8_t first[4][3] = {{GX_SLIME0, GX_OOZE0, GX_EMBER0}, {GX_BAT0, GX_BAT0, GX_NBAT0}, {GX_CRAB0, GX_RCRAB0, GX_BEETLE0}, {GX_GHOST0, GX_GHOST0, GX_GHOST0}};
        int k = a->id < 4 ? a->id : 0, row = a->bob;                         // the recolours of r8: 9 beetle, 10 ooze and rock crab, 11 ember slime and night bat
        id = first[k][row == 10 ? 1 : (row ? 2 : 0)] + (a->anim & 1);
        fl = (a->anim >> 1) & 1;                                            // monsters look either way, for life
      }
      Op body = {a->x, a->y, base, (uint8_t)id, (uint8_t)fl, 0, 0, 99};
      ops[n++] = body;
    }
  }
  if (a->kind == AK_HERO && a->visible && a->pose == POSE_BED) {
    // R5: "Zzz Zzz Zzz" drifting up from the pillow while the hero sleeps with the screen on (3 copies, each starts again below the head)
    for (int k = 0; k < 3; k++) {
      int f = (s_zzz_frame + k * 2) % 6;
      Op z = {(int16_t)(a->x + 6 + k * 9), (int16_t)(a->y - 18 - f * 3), base, GX_ICON0 + I_ZZZ, 0, 1, 0, 99};
      ops[n++] = z;
    }
    return n;
  }
  if (a->emote != I_NONE) {
    Op e = {a->ex >= 0 ? a->ex : a->x, a->ex >= 0 ? a->ey : (int16_t)(a->y - 18 - tall), base, (uint8_t)(GX_ICON0 + a->emote), 0, 1, 0, 99};
    ops[n++] = e;
  }
  return n;
}

static int has_foot(const Actor* a) { return a->visible && (a->kind == AK_HERO || a->kind == AK_VILLAGER) && a->pose != POSE_BED; }

static void rebuild_ops(void) {
  Op tmp[6];
  s_nops = 0;
  for (int i = 0; i < A_COUNT; i++) {
    int n = actor_ops(i, tmp);
    uint32_t h = 2166136261u;
    int x0 = 9999, y0 = 9999, x1 = -9999, y1 = -9999;
    if (has_foot(&A[i])) { x0 = A[i].x + 2; x1 = x0 + 12; y0 = A[i].y + 13; y1 = y0 + 4; }
    for (int k = 0; k < n; k++) {
      const Op& o = tmp[k];
      h = (h ^ (uint32_t)(uint16_t)o.x) * 16777619u;
      h = (h ^ (uint32_t)(uint16_t)o.y) * 16777619u;
      h = (h ^ (uint32_t)(o.id << 16 | o.rows << 8 | o.flip)) * 16777619u;
      h = (h ^ o.folk) * 16777619u;
      GfxBox b = gfx_box(o.x, o.y, o.id, o.flip);
      if (b.x < x0) x0 = b.x;
      if (b.y < y0) y0 = b.y;
      if (b.x + b.w > x1) x1 = b.x + b.w;
      if (b.y + b.h > y1) y1 = b.y + b.h;
      if (s_nops < 48) s_ops[s_nops++] = o;
    }
    h ^= (uint32_t)n;
    if (h != A[i].sig) {
      mark_rect(A[i].box_x, A[i].box_y, A[i].box_w, A[i].box_h);
      if (!n) x0 = y0 = x1 = y1 = 0;
      mark_rect(x0, y0, x1 - x0, y1 - y0);
      A[i].sig = h;
      A[i].box_x = (int16_t)x0; A[i].box_y = (int16_t)y0; A[i].box_w = (int16_t)(x1 - x0); A[i].box_h = (int16_t)(y1 - y0);
    }
  }
  for (int i = 0; i < BOSS_SHOTS; i++) {      // R11: the boss's shots
    const BossShot& sh = g_bshot[i];
    if (sh.life && s_nops < 48) { Op o = {(int16_t)((sh.x >> 4) - 8), (int16_t)((sh.y >> 4) - 8), 0, (uint8_t)(GX_ICON0 + sh.icon), 0, 1, 0, 99}; s_ops[s_nops++] = o; }
  }
  for (int i = 1; i < s_nops; i++) {          // stable insertion sort by (top, base)
    Op k = s_ops[i];
    int j = i - 1;
    while (j >= 0 && (s_ops[j].top > k.top || (s_ops[j].top == k.top && s_ops[j].base > k.base))) { s_ops[j + 1] = s_ops[j]; j--; }
    s_ops[j + 1] = k;
  }
}

// ------------------------------------------------------------------ render
// What stands on a tile, as a sprite: 255 = nothing, or drawn by the ground or by another tile of the same thing.
enum { ID0 = 255 };
static const uint8_t OBJ_SPR[96] GC_ROM_ATTR = {
  ID0, ID0, ID0, ID0, ID0, ID0, GX_TREE0, GX_ROCK, ID0, ID0, ID0, ID0, ID0, ID0, ID0, ID0, ID0, ID0, ID0, ID0,                       // 0..19 ground, tree, rock, houses
  GX_FENCE, GX_DOCK, GX_BENCH, GX_STUMP, GX_LOGPILE, GX_FIRE0, GX_FIRE0, GX_SIGNS, GX_SIGNT, ID0, ID0, GX_SNOWMAN,                    // 20..31
  GX_BOARD, GX_WELL, GX_LANTERN, GX_LANTERN, GX_BRIDGE, GX_BRIDGE, GX_CROP0, GX_CROP1, GX_CROP2,                                      // 32..40
  GX_STALL, ID0, GX_FLOWERBED, GX_BELLT, ID0, ID0, GX_FOUNT, GX_FOUNT, GX_STAGE, ID0, GX_FTABLE, GX_LIGHTS, GX_BUSH, GX_MUSHROOM, GX_HERB,   // 41..55
  GX_PINE, ID0, GX_SHELL, ID0, ID0, GX_REEDS, GX_BOAT, GX_CHEST,                                                                      // 56..63
  ID0, ID0, ID0, GX_OREROCK, GX_GEMROCK, GX_STALAG, ID0, ID0, ID0, GX_PILLAR, ID0, GX_ALTAR, GX_CHESTO, GX_TORCH0, GX_TORCH0, GX_STAIRS,   // 64..79
  ID0, ID0, ID0, ID0, ID0, GX_BED, GX_TABLE, GX_STOOL, GX_COUNTER, GX_SHELF, GX_BARREL, GX_HEARTH, GX_HEARTH, ID0, GX_PLANT, ID0,      // 80..95
};

// Things one walks on: they lie under everybody, whatever row he stands in.
static int is_flat(int o) { return o == T_DOCK || o == WT_BRIDGE_V || o == WT_BRIDGE_H || o == T_BENCH || o == WT_STOOL || o == WT_BED_BOT || o == WT_SAND_SHELL || o == WT_HERB || o == WT_MUSHROOM || o == WT_CROP_0 || o == WT_STAIRS; }

static uint32_t tile_hash(int x, int y) { uint32_t h = (uint32_t)(x * 73 + y * 151 + s_area * 31 + 7) * 2654435761u; return h >> 20; }

static int tree_sprite(int x, int y) {
  // spring, summer, autumn, winter: + 0 green, 1 blossom, 2 dry green, 3 orange, 4 red, 5 snow
  static const uint8_t K[4][4] = {{0, 0, 1, 0}, {2, 2, 0, 2}, {3, 4, 3, 2}, {5, 5, 5, 5}};
  uint32_t h = tile_hash(x, y);
  return ((h & 1) ? GX_TREE1 : GX_TREE0) + K[gfx_season()][(h >> 1) & 3];
}

static GC_NOINLINE void put(uint16_t* out, int y0, int x, int y, int id, int flip) { gfx_sprite(out, y0, x, y, id, flip, 0, 99); }

void world_draw_object(uint16_t* out, int y0, int tx, int ty) {
  int o = g_obj[ty][tx], x = tx * 16, y = ty * 16;
  if (o >= 96) return;
  if (o == T_WALL_WIN_L && ty) {                       // a house: its roof tiles say which one
    int r = g_obj[ty - 1][tx];
    put(out, y0, x, y - 16, r == T_ROOF_RED ? GX_HOME : (r == T_ROOF_BLUE ? GX_SHOP : GX_TAVERN), 0);
    return;
  }
  if (o == WT_RUIN_DOOR) { if (ty == 0) put(out, y0, x, 13, GX_GATE, 0); return; }       // behind the top bar: shown in the wall face below it
  int id = GC_RD8(&OBJ_SPR[o]);
  if (id == ID0) return;
  switch (o) {
    case T_TREE: id = tree_sprite(tx, ty); break;
    case WT_PINE: if (gfx_season() == GQ_WINTER) id = GX_PINE_W; break;
    case T_FIRE: id += s_fire_frame; break;
    case WT_TORCH: if (ty == GC_ROWS - 1) return; id += s_fire_frame; y += ty ? 1 : 20; break;
    case WT_BED_BOT: y -= 16; break;
    case WT_BELL_BASE:
      put(out, y0, x, y - 16, id, 0);
      put(out, y0, x + (s_bell_ms > 0 ? s_bell_frame * 2 - 1 : 0), y - 8, GX_BELL, 0);
      return;
    case WT_HEARTH: put(out, y0, x, y, id, 0); put(out, y0, x, y, GX_FLAME0 + s_fire_frame, 0); return;
    default: break;
  }
  put(out, y0, x, y, id, o == WT_FOUNTAIN && s_fount_frame);
}

void world_draw_hero(uint16_t* out, int y0, int x, int y, int dir, int step) {
  gfx_sprite(out, y0, x, y, GX_V_d0 + (dir == DIR_DOWN ? 0 : (dir == DIR_UP ? 3 : 6)) + step, dir == DIR_RIGHT, 0, 99);
}

// Marks everything whose tile is a or b. Returns how many there are.
static int mark_objects(int a, int b) {
  int n = 0;
  for (int y = 0; y < GC_ROWS; y++)
    for (int x = 0; x < GC_COLS; x++) {
      int o = g_obj[y][x];
      if (o != a && o != b) continue;
      n++;
      if (o == WT_BELL_BASE) mark_rect(x * 16 - 4, y * 16 - 9, 24, 28);
      else if (o == WT_TORCH) mark_rect(x * 16, y ? y * 16 - 6 : 13, 16, 24);
      else mark_rect(x * 16 - 2, y * 16 - 14, 24, 32);
    }
  return n;
}

static void lights(int s) {
  gfx_light_begin(s);
  int dark = gfx_dark();
  for (int y = s - 5 < 0 ? 0 : s - 5; y < s + 6 && y < GC_ROWS; y++)
    for (int x = 0; x < GC_COLS; x++) {
      int o = g_obj[y][x], px = x * 16 + 8, py = y * 16 + 8;
      if (o == WT_TORCH) gfx_light_add(px, y ? py : 22, 90, 60);
      else if (o == WT_ALTAR) gfx_light_add(px, py - 6, 34, 34);
      else if (o == WT_GEM_ROCK && s_area != GQ_AREA_VILLAGE) gfx_light_add(px, py, 22, 22);
      else if (!dark) continue;
      else if (o == WT_HEARTH) gfx_light_add(px, py + 6, 78, 60);
      else if (o == WT_TABLE) gfx_light_add(px, py - 6, 40, 34);
      else if (o == T_FIRE) gfx_light_add(px, py, 56, 60);
      else if (o == WT_LANTERN_POST) gfx_light_add(px, py - 14, 40, 52);
      else if (o == WT_FEST_LIGHTS || o == WT_STAGE_L) gfx_light_add(px, py, 34, 40);
      else if (o == T_WALL_WIN_L || o == T_WALL_WIN_R) gfx_light_add(px, py + 2, 30, 46);
      else if (o == T_WALL_DOOR) gfx_light_add(px, py - 14, 24, 44);
    }
}

void world_render(int s, uint16_t* out) {
  int y0 = s * GC_STRIP_H;
  gfx_ground(out, s);
  for (int ty = s ? s - 1 : 0; ty <= s + 1 && ty < GC_ROWS; ty++)         // what lies on the ground
    for (int tx = 0; tx < GC_COLS; tx++) {
      int g = g_ground[ty][tx], o = g_obj[ty][tx], x = tx * 16, y = ty * 16;
      if (o == T_NONE) {
        uint32_t h = tile_hash(tx, ty);
        if (g == T_FLOWER) put(out, y0, x + (int)(h & 3), y + (int)(h >> 2 & 3), GX_FLOWERS, (int)(h >> 4 & 1));
        else if (g == T_TUFT && gfx_season() != GQ_WINTER) put(out, y0, x + (int)(h & 7) - 3, y + (int)(h >> 3 & 7) - 3, GX_TUFT0 + (int)(h >> 6 & 1), 0);
        else if (g == WT_CAVE_EXIT) put(out, y0, x, y, GX_EXIT, 0);
      }
      if (g == WT_WALL_IN_WINDOW && g_obj[ty + 1][tx] != WT_SHELF) put(out, y0, x, y, GX_WINDOW, 0);
      if (is_flat(o)) world_draw_object(out, y0, tx, ty);
    }
  int k = 0;
  for (int ty = s ? s - 1 : 0; ty <= s + 4; ty++) {                       // row by row: the things of a row, then who stands before them
    if (ty < GC_ROWS)
      for (int tx = 0; tx < GC_COLS; tx++) if (g_obj[ty][tx] != T_NONE && !is_flat(g_obj[ty][tx])) world_draw_object(out, y0, tx, ty);
    for (; k < s_nops && !s_ops[k].top && s_ops[k].base < (ty + 2) * 16; k++) {
      const Op& o = s_ops[k];
      if (o.id >= GX_V_d0 && o.id < GX_V_CHEER && o.rows != 5) gfx_foot(out, y0, o.x + 8, o.base - 1, 6);
      gfx_sprite(out, y0, o.x, o.y, o.id, o.flip, o.folk, o.rows);
    }
  }
  while (k < s_nops && !s_ops[k].top) k++;
  for (; k < s_nops; k++) gfx_sprite(out, y0, s_ops[k].x, s_ops[k].y, s_ops[k].id, s_ops[k].flip, 0, 99);
  lights(s);
  gfx_light_pass(out, s);
}

// ------------------------------------------------------------ init and tick
void world_init(void) {
  for (int i = 0; i < 16; i++) s_dyn[i].timer = 0;
  s_tr.st = TR_IDLE;
  s_resync = s_rebuild = 0;
  s_bell_ms = 0;
  s_fount_frame = s_fire_frame = s_bell_frame = 0;
  s_fount_acc = s_fire_acc = s_bell_acc = s_dyn_acc = s_idle_acc = 0;
  for (int i = 0; i < A_COUNT; i++) { actor_clear(&A[i]); }
  boss_clear();
  Actor* h = &A[A_HERO];
  h->kind = AK_HERO;
  h->visible = 1;
  h->ms_per_px = 24;
  enter_area(GQ_AREA_VILLAGE, SP_ENTRY, 1);
  hero_reset();
  rebuild_ops();
}

static void rebuild_current(void) {
  world_build_area(s_area);
  fix_actors();
  gc_mark_all_dirty();
}

void world_tick(uint32_t dt) {
  transition_tick(dt);

  // animated tiles
  if (gfx_water_tick(dt)) s_idle_acc = 0;
  s_fount_acc += dt;
  if (s_fount_acc >= 650) { s_fount_acc -= 650; s_fount_frame ^= 1; mark_objects(WT_FOUNTAIN, WT_FOUNTAIN); }
  s_fire_acc += dt;
  if (s_fire_acc >= 220) {
    s_fire_acc -= 220;
    s_fire_frame ^= 1;
    if (mark_objects(T_FIRE, WT_HEARTH) | mark_objects(WT_TORCH, WT_TORCH)) s_idle_acc = 0;
  }
  if (s_bell_ms > 0) {
    s_bell_ms -= (int32_t)dt;
    s_bell_acc += dt;
    if (s_bell_acc >= 300) { s_bell_acc = 0; s_bell_frame ^= 1; mark_objects(WT_BELL_BASE, WT_BELL_BASE); }
    if (s_bell_ms <= 0) { s_bell_frame = 0; mark_objects(WT_BELL_BASE, WT_BELL_BASE); }
  }
  // R5: the hero's Zzz while he lies in bed
  if (A[A_HERO].visible && A[A_HERO].pose == POSE_BED) {
    s_zzz_acc += dt;
    if (s_zzz_acc >= 450) { s_zzz_acc -= 450; s_zzz_frame = (uint8_t)((s_zzz_frame + 1) % 6); s_idle_acc = 0; }
  } else s_zzz_acc = 0;
  // objects that grow back (once a second)
  s_dyn_acc += dt;
  if (s_dyn_acc >= 1000) { s_dyn_acc -= 1000; if (s_dyn_acc > 1000) s_dyn_acc = 0; dyn_tick(); }
  // liveness: something on screen changes at least every 1.5 s even in a still room
  s_idle_acc += dt;
  if (s_idle_acc >= 1500) { s_idle_acc = 0; mark_rows(A[A_HERO].y, 16); }

  if (s_rebuild) { s_rebuild = 0; rebuild_current(); }
  if (s_resync && s_tr.st == TR_IDLE) { s_resync = 0; npc_sync(); }

  A[A_HERO].ms_per_px = econ_tool(GQ_TOOL_BOOTS) >= 1 ? 18 : 24;
  hero_tick(&A[A_HERO], dt);
  for (int i = 1; i < A_COUNT; i++) if (A[i].kind != AK_NONE) npc_tick(i, dt);
  boss_tick(dt);
  for (int i = 0; i < A_COUNT; i++) if (A[i].kind != AK_NONE) move_actor(&A[i], dt);
  rebuild_ops();
  hero_update_presence();
}

void world_on_event(int ev, int a, int b) {
  (void)b;
  switch (ev) {
    case GQ_EV_HOUR:
      s_resync = 1;
      if (econ_project_built(PRJ_BELL)) world_chime();
      break;
    case GQ_EV_NEW_DAY: case GQ_EV_BUILT: case GQ_EV_FESTIVAL: s_rebuild = 1; s_resync = 1; break;
    default: (void)a; break;
  }
}

int world_actor_count(void) {
  int n = 0;
  for (int i = 0; i < A_COUNT; i++)
    if (A[i].kind != AK_NONE && A[i].visible && A[i].x > -16 && A[i].x < GC_W) n++;
  return n;
}
