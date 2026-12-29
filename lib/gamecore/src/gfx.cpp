// The renderer of r16: textured ground with round edges, run-length sprites, light, letters. See gfx.h and docs/DESIGN-R16.md.
// Same rules as the core: no heap, no libc, no floating point. Tables in flash are read with GC_RD8/16/32 only.
#include "gfx.h"
#include "world_priv.h"
#include "gfx_art.h"

int g_cx0 = 0, g_cx1 = GC_W;

alignas(4) static const uint8_t BAYER[16] GC_ROM_ATTR = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
static inline int bayer(int x, int y) { return GC_RD8(&BAYER[(y & 3) * 4 + (x & 3)]); }
static inline uint16_t dark(uint16_t c) { return (uint16_t)(((c >> 1) & 0x7BEF) + ((c >> 3) & 0x18E3)); }        // 62%

// ---------------------------------------------------------------- sprites
// The busy ones (trees, people): rows packed one after the other (pack_row in art/gen.py): a byte with the number of bytes that follow, then tokens. 0x0n: n clear pixels.
// 0xFn: n + 1 shadow pixels. 0x00, 0xcn: n + 5 pixels of colour c. 0xab: pixel a, then pixel b. Clear pixels at the end of a row are left out.
static inline GxSpr spr(int id) {
  const GxSpr* p = &GX_SPR[id];
  GxSpr s = {GC_RD8(&p->w), GC_RD8(&p->h), (int8_t)GC_RD8(&p->ox), (int8_t)GC_RD8(&p->oy), GC_RD16(&p->pal), GC_RD16(&p->off)};
  return s;
}

static uint8_t s_snowy, s_night;                 // roofs carry snow; windows glow

GfxBox gfx_box(int x, int y, int id, int flip) {
  GxSpr s = spr(id);
  GfxBox b = {(int16_t)(x + (flip ? 16 - s.ox - s.w : s.ox)), (int16_t)(y + s.oy), s.w, s.h};
  return b;
}

struct Pen { uint16_t* dst; const uint16_t* pal; int x, w, r, flip; };
static GC_NOINLINE void span(const Pen& d, int c, int n, int v) {          // n pixels of value v from sprite column c
  int a = d.x + (d.flip ? d.w - c - n : c), e = a + n;
  if (a < g_cx0) a = g_cx0;
  if (e > g_cx1) e = g_cx1;
  if (a >= e) return;
  uint16_t *p = d.dst + a, *end = d.dst + e;
  if (v == 15) {
    do { *p = dark(*p); } while (++p < end);
  } else if (v == 14) {
    for (int q = a - d.x + d.r; p < end; p++, q++) *p = s_night ? (q & 3 ? 0xFEAE : 0xFFB6) : (q & 2 ? 0x4AF1 : 0x6C97);
  } else {
    uint16_t col = GC_RD16(&d.pal[v]);
    do { *p = col; } while (++p < end);
  }
}

// Values of one row from sprite column c on, as runs.
static inline void run_out(const Pen& d, uint16_t* q, int plain, int c, int n, int v) {
  if (!v) return;
  if (plain && v < 14) { uint16_t col = GC_RD16(&d.pal[v]); for (uint16_t *o = q + c, *stop = o + n; o < stop; o++) *o = col; }
  else span(d, c, n, v);
}

// Range coded sprites, coded() in art/gen.py: the pixels in reading order as yes/no questions about their neighbours. No row can be skipped.
struct Coder { const uint8_t* p; uint32_t range, code; };
static uint8_t s_prob[65];                       // GX_PROB, in RAM
static GC_INLINE inline int ask(Coder& k, int ctx) {
  uint32_t bound = (k.range >> 8) * s_prob[ctx];
  int yes = k.code < bound;
  if (yes) k.range = bound; else { k.code -= bound; k.range -= bound; }
  while (k.range < 1u << 24) { k.range <<= 8; k.code = k.code << 8 | GC_RD8(k.p++); }
  return yes;
}
GC_HOT static void blit_coded(Pen& d, uint16_t* out, int off, int r0, int r1, int y, int plain) {
  uint8_t line[GX_MAXW + 2];
  int w = d.w;
  for (int i = 0; i < w + 2; i++) line[i] = 0;
  Coder k = {&GX_DATA[off], 0xFFFFFFFFu, 0};
  for (int i = 0; i < 4; i++) k.code = k.code << 8 | GC_RD8(k.p++);
  if (!s_prob[0]) for (int i = 0; i < 65; i++) s_prob[i] = GC_RD8(&GX_PROB[i]);
  for (int r = 0; r < r1; r++) {
    int l = 0, ll = 0, ul = 0, u = line[1];
    d.dst = out + (y + r) * GC_W;
    d.r = r;
    uint16_t* q = d.dst + d.x;
    int from = 0;                                // the run of equal pixels up to here
    for (int x = 0; x < w; x++) {
      int ur = line[x + 2], v;
      if (ask(k, (l == u) | (u == ul) << 1 | (u == ur) << 2 | (u == 0) << 3 | (l == 0) << 4)) v = u;
      else if (l != u && ask(k, 32 | (ul == u) | (l == 0) << 1 | (u == ur) << 2 | (l == ll) << 3)) v = l;
      else if (ur != u && ur != l && ask(k, 48 | (l == 0))) v = ur;
      else {
        int n = 1;
        for (int i = 0; i < 4; i++) n = n * 2 + ask(k, 49 + n);
        v = n & 15;
      }
      line[x + 1] = (uint8_t)v;
      if (v != l) { if (r >= r0) run_out(d, q, plain, from, x - from, l); from = x; }
      ll = l; l = v; ul = u; u = ur;
    }
    if (r >= r0) run_out(d, q, plain, from, w - from, l);
  }
}

GC_HOT static void blit(uint16_t* out, int y0, int bx, int y, const GxSpr& s, int flip, const uint16_t* pal, int rows) {
  int h = rows < s.h ? rows : s.h;
  if (y >= y0 + GC_STRIP_H || y + h <= y0 || bx >= g_cx1 || bx + s.w <= g_cx0) return;
  int r0 = y < y0 ? y0 - y : 0, r1 = y + h > y0 + GC_STRIP_H ? y0 + GC_STRIP_H - y : h;
  Pen d;
  d.pal = pal; d.w = s.w; d.flip = flip; d.x = bx;
  int plain = !flip && bx >= g_cx0 && bx + s.w <= g_cx1;
  if (s.off >= GX_CODED) { blit_coded(d, out, s.off, r0, r1, y - y0, plain); return; }
  const uint8_t* p = &GX_DATA[s.off];
  for (int r = 0; r < r0; r++) p += 1 + GC_RD8(p);
  for (int r = r0; r < r1; r++) {
    const uint8_t* end = p + 1 + GC_RD8(p);
    p++;
    d.dst = out + (y + r - y0) * GC_W;
    d.r = r;
    int c = 0;
    uint16_t* q = d.dst + bx;
    while (p < end) {
      int t = GC_RD8(p++), v = t >> 4, n = t & 15;
      if (!t) { t = GC_RD8(p++); v = t >> 4; n = (t & 15) + 5; }
      else if (!v) { c += n; continue; }
      else if (v == 15) n++;
      else {                                      // a pair
        if (plain && v < 14) q[c] = GC_RD16(&d.pal[v]); else span(d, c, 1, v);
        if (n) { if (plain && n < 14) q[c + 1] = GC_RD16(&d.pal[n]); else span(d, c + 1, 1, n); }
        c += 2;
        continue;
      }
      run_out(d, q, plain, c, n, v);
      c += n;
    }
  }
}

void gfx_sprite(uint16_t* out, int y0, int x, int y, int id, int flip, int folk, int rows) {
  GxSpr s = spr(id);
  const uint16_t* pal = &GX_PAL[s.pal];
  if (id >= GX_V_d0 && id <= GX_V_CHEER) pal = &GX_FOLK[folk * 10] - 1;
  else if (s_snowy && (id == GX_HOME || id == GX_SHOP || id == GX_TAVERN || id == GX_WELL || id == GX_BOARD || id == GX_BELLT)) pal += 13;
  blit(out, y0, x + (flip ? 16 - s.ox - s.w : s.ox), y + s.oy, s, flip, pal, rows);
}

void gfx_icon(uint16_t* out, int y0, int x, int y, int icon) {
  gfx_sprite(out, y0, x, y, GX_ICON0 + (icon >= 0 && icon < 48 ? icon : 0), 0, 0, 99);
}

int gfx_dark(void) { return s_night; }

int gfx_head(int npc, int dir) {
  if (npc < 1 || npc > 8) return -1;
  int h = GC_RD8(&GX_HEAD[(npc - 1) * 3 + (dir == DIR_DOWN ? 0 : (dir == DIR_UP ? 1 : 2))]);
  return h == 255 ? -1 : h;
}

void gfx_foot(uint16_t* out, int y0, int cx, int cy, int r) {
  for (int y = cy - 2; y <= cy + 1; y++) {
    if (y < y0 || y >= y0 + GC_STRIP_H) continue;
    int w = (y == cy - 2 || y == cy + 1) ? r - 2 : r;
    for (int x = cx - w; x < cx + w; x++) if (x >= g_cx0 && x < g_cx1) out[(y - y0) * GC_W + x] = dark(out[(y - y0) * GC_W + x]);
  }
}

// ---------------------------------------------------------------- the map as materials
enum { C_GRASS, C_PATH, C_SAND, C_WATER, C_ICE, C_CFLOOR, C_ROCK, C_RFLOOR, C_RWALL, C_WOOD, C_WALL, C_VOID };
#define BIT(c) (1u << (c))
static uint8_t  s_mat[GC_ROWS][GC_COLS];         // C_* | distance to the shore (water) << 4
static uint16_t s_row[GC_ROWS];                  // which C_* a row holds
static uint8_t  s_area, s_sandy;
static int16_t  s_rx0, s_rx1, s_ry0, s_ry1;      // rooms: the floor in pixels
static uint32_t s_wms;                           // water clock
static uint8_t  s_wph[GC_ROWS];                  // the water phase each strip shows
static uint16_t s_rgrass[24], s_rpath[8], s_ramp[(GM_COUNT - GM_SAND) * 8], s_rwater[16];     // this season's colours, in RAM
static uint8_t  s_rseason = 0xFF;
enum { W_STEP = 340 };

static int classify(int g) {
  switch (g) {
    case T_PATH: return C_PATH;
    case WT_SAND: case WT_SAND_SHELL: return C_SAND;
    case T_WATER: case T_WATER2: case WT_WAVE: case WT_WAVE2: return C_WATER;
    case WT_ICE: return C_ICE;
    case WT_CAVE_FLOOR: case WT_CAVE_EXIT: return C_CFLOOR;
    case WT_CAVE_WALL: case WT_CAVE_WALL_TOP: return C_ROCK;
    case WT_RUIN_FLOOR: return C_RFLOOR;
    case WT_RUIN_WALL: return C_RWALL;
    case WT_FLOOR_WOOD: case WT_RUG: return C_WOOD;
    case WT_WALL_IN: case WT_WALL_IN_WINDOW: case WT_DOOR_MAT: return C_WALL;
    case WT_VOID: return C_VOID;
    default: return C_GRASS;
  }
}

static inline int mat(int x, int y) {            // the map goes on beyond its edges
  x = x < 0 ? 0 : (x > GC_COLS - 1 ? GC_COLS - 1 : x);
  y = y < 0 ? 0 : (y > GC_ROWS - 1 ? GC_ROWS - 1 : y);
  return s_mat[y][x];
}
static inline int cls(int x, int y) { return mat(x, y) & 15; }

void gfx_map_changed(int area) {
  s_area = (uint8_t)area;
  s_sandy = 0;
  int x0 = 99, x1 = -1, ty0 = 99, ty1 = -1;
  for (int y = 0; y < GC_ROWS; y++) {
    s_row[y] = 0;
    for (int x = 0; x < GC_COLS; x++) {
      int c = classify(g_ground[y][x]);
      if (c == C_RWALL && g_obj[y][x] == WT_RUIN_DOOR) c = C_RFLOOR;      // an opening in the wall
      s_mat[y][x] = (uint8_t)c;
      s_row[y] |= (uint16_t)BIT(c);
      if (c == C_SAND) s_sandy = 1;
      if (c == C_WOOD) { if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < ty0) ty0 = y; if (y > ty1) ty1 = y; }
    }
  }
  s_rx0 = (int16_t)(x0 * 16); s_rx1 = (int16_t)(x1 * 16 + 16); s_ry0 = (int16_t)(ty0 * 16); s_ry1 = (int16_t)(ty1 * 16 + 16);
  for (int d = 1; d < 4; d++)                    // how far each water tile is from land, up to 3
    for (int y = 0; y < GC_ROWS; y++)
      for (int x = 0; x < GC_COLS; x++) {
        int c = cls(x, y);
        if (c != C_WATER && c != C_ICE) continue;
        int in = 1;
        for (int k = 0; k < 4 && in; k++) {
          int m = mat(x + (k == 0) - (k == 1), y + (k == 2) - (k == 3)), mc = m & 15;
          in = (mc == C_WATER || mc == C_ICE) && (m >> 4) >= d - 1;
        }
        if (in || d == 1) s_mat[y][x] = (uint8_t)(c | d << 4);
      }
  gfx_look_changed();                            // caves and rooms have their own light
}

static void load_ramps(void) {
  int se = gfx_season();
  if (s_rseason == se) return;
  s_rseason = (uint8_t)se;
  for (int i = 0; i < 8; i++) s_rpath[i] = GC_RD16(&GX_PATH_R[se * 8 + i]);
  for (int i = 0; i < 24; i++) {                 // three versions of the grass: the middle shades one darker, as is, one lighter
    int v = i & 7, k = (unsigned)(v - 3) <= 2 ? v + (i >> 3) - 1 : v;
    s_rgrass[i] = GC_RD16(&GX_GRASS_R[se * 8 + k]);
  }
  for (unsigned i = 0; i < sizeof(s_ramp) / 2; i++) s_ramp[i] = GC_RD16(&GX_RAMP[i]);
  for (int i = 0; i < 16; i++) s_rwater[i] = GC_RD16(&GX_WATER[i]);
}

static inline const uint16_t* ramp_of(int m) { return &s_ramp[(m - GM_SAND) * 8]; }
static inline uint16_t shade(const uint16_t* r, int i) { return r[i < 0 ? 0 : (i > 7 ? 7 : i)]; }

// Textures: pixel x of a row is nibble x of its words.
static inline const uint32_t* row64(const uint8_t* t, int y) { return (const uint32_t*)(const void*)(t + ((y & 63) << 5)); }
static inline const uint32_t* row32(const uint8_t* t, int y) { return (const uint32_t*)(const void*)(t + ((y & 31) << 4)); }
static inline int nib64(const uint32_t* r, int x) { return (int)(GC_RD32(&r[(x >> 3) & 7]) >> ((x & 7) << 2)) & 15; }
static inline int nib32(const uint32_t* r, int x) { return (int)(GC_RD32(&r[(x >> 3) & 3]) >> ((x & 7) << 2)) & 15; }

// ---------------------------------------------------------------- fields
// How much a pixel belongs to a set of materials, 0..255, 128 = the edge: eased between the four tile centres round it and wobbled by noise.
// The wobble is below half of the way, so a cell whose corners agree is all in or all out.
alignas(4) static const uint8_t EASE[16] GC_ROM_ATTR = {0, 0, 1, 2, 3, 4, 6, 7, 9, 10, 12, 13, 14, 15, 16, 16};
enum { FO = 8, FN = GC_W + FO + 8 };             // field rows start FO columns to the left of the screen
struct Corners { int cy; uint8_t k[17]; };        // the corner bits of a row of cells
GC_HOT static int field(uint8_t* f, Corners& cn, unsigned set, int y) {      // returns 0 / 1 / 2: nothing, mixed, everything
  int v = y - 8, cy = v >> 4, sy = GC_RD8(&EASE[v & 15]);
  int j0 = (g_cx0 - FO - 8) >> 4, j1 = (g_cx1 + 3 - 8) >> 4;
  if (cn.cy != cy) {
    cn.cy = cy;
    for (int j = j0; j <= j1; j++)
      cn.k[j + 2] = (uint8_t)((set >> cls(j, cy) & 1) | (set >> cls(j + 1, cy) & 1) << 1 | (set >> cls(j, cy + 1) & 1) << 2 | (set >> cls(j + 1, cy + 1) & 1) << 3);
  }
  const uint32_t* noise = row64(GX_NOISE, y);
  int any = 0, all = 1;
  for (int j = j0; j <= j1; j++) {
    int k = cn.k[j + 2], a = j * 16 + 8 + FO;     // column of the cell's left edge in f
    if (k == 0 || k == 15) {
      uint32_t w = k ? 0xFFFFFFFFu : 0;
      if (k) any = 1; else all = 0;
      for (int i = a < 0 ? 0 : a, e = a + 16 > FN ? FN : a + 16; i < e; i += 4) *(uint32_t __attribute__((__may_alias__))*)(void*)(f + i) = w;
      continue;
    }
    any = 1; all = 0;
    int l = (k & 1) * (16 - sy) + (k >> 2 & 1) * sy, r = (k >> 1 & 1) * (16 - sy) + (k >> 3) * sy;
    int base = l * 16 - 56, rise = r - l;
    for (int i = 0; i < 16; i++) {
      if (a + i < 0 || a + i >= FN) continue;
      int q = base + rise * GC_RD8(&EASE[i]) + nib64(noise, a + i - FO) * 7;
      f[a + i] = (uint8_t)(q < 0 ? 0 : (q > 255 ? 255 : q));
    }
  }
  return any ? (all ? 2 : 1) : 0;
}

// ---------------------------------------------------------------- outdoors
struct Line { const uint32_t *grass, *big, *soft; int y; };

static inline uint16_t grass_px(const Line& t, int x) {
  int n = (nib64(t.big, x >> 2) - 8) * 2 + (bayer(x, t.y) >> 1) - 4;      // wide soft patches that hide the repeat of the texture
  return s_rgrass[((1 + (n > 6) - (n < -9)) << 3) | nib64(t.grass, x)];
}
GC_HOT static void grass_run(uint16_t* d, const Line& t, int x, int e) {      // x, e: multiples of 4
  for (; x < e; x += 4) {
    int n = (nib64(t.big, x >> 2) - 8) * 2 - 4;
    uint32_t w = GC_RD32(&t.grass[(x >> 3) & 7]) >> ((x & 7) << 2), b = GC_RD32((const uint32_t*)(const void*)&BAYER[(t.y & 3) * 4]);
    for (int i = 0; i < 4; i++, w >>= 4, b >>= 8) {
      int q = n + (int)((b & 255) >> 1);
      d[x + i] = s_rgrass[((1 + (q > 6) - (q < -9)) << 3) | (w & 15)];
    }
  }
}

alignas(4) static const uint8_t WAVE[16] GC_ROM_ATTR = {0, 1, 2, 4, 6, 7, 8, 8, 8, 7, 6, 4, 3, 2, 1, 0};

GC_HOT static void outdoors(uint16_t* out, int s) {
  alignas(4) uint8_t W[FN], WU[FN], WD[FN], P[FN], I[FN];
  Corners cw = {99, {}}, cu = {99, {}}, cd = {99, {}}, cp = {99, {}}, ci = {99, {}};
  unsigned near = 0;
  for (int k = s - 1; k <= s + 1; k++) if (k >= 0 && k < GC_ROWS) near |= s_row[k];
  int ph = s_wph[s], wave = GC_RD8(&WAVE[ph & 15]), wave2 = GC_RD8(&WAVE[(ph + 7) & 15]);
  unsigned wet = BIT(C_WATER) | BIT(C_ICE);
  for (int r = 0; r < GC_STRIP_H; r++) {
    int y = s * 16 + r;
    uint16_t* d = out + r * GC_W;
    Line t = {row64(GX_GRASS, y), row64(GX_NOISE, (y >> 2) + 30), row32(GX_SOFT, y), y};
    int hw = near & wet ? field(W, cw, wet, y) : 0;
    int hu = 0, hd = 0;
    if (near & wet) { hu = field(WU, cu, wet, y - 4); hd = field(WD, cd, wet, y + 2); }
    int hp = near & BIT(C_PATH) ? field(P, cp, BIT(C_PATH), y) : 0;
    int hi = hw && (near & BIT(C_ICE)) ? field(I, ci, BIT(C_ICE), y) : 0;
    if (!hw && !hp && !s_sandy) { grass_run(d, t, g_cx0, g_cx1); continue; }
    const uint32_t *caus = row32(GX_CAUS, y * 2 + (ph >> 1)), *caus2 = row32(GX_CAUS, y + 17 + ph), *noise = row64(GX_NOISE, y * 2);
    const uint16_t *sand = ramp_of(GM_SAND), *bank = ramp_of(GM_BANK), *ice = ramp_of(GM_ICE);
    int v = y - 8, cy = v >> 4, sy = GC_RD8(&EASE[v & 15]);
    for (int x = g_cx0; x < g_cx1; x++) {
      int i = x + FO, w = hw ? W[i] : 0;
      if (w >= 128) {
        if (!s_sandy && hu < 2 && (!hu || WU[i] < 128)) { d[x] = shade(bank, w < 150 ? 5 : (w < 185 ? 3 : 1)); continue; }      // the bank under the grass
        if (hi && I[i] >= 128) { d[x] = I[i] < 150 ? 0xFFFF : shade(ice, nib32(t.soft, x) + (((x + y * 2) & 31) < 2)); continue; }
        int u = x - 8, j = u >> 4, sx = GC_RD8(&EASE[u & 15]);                 // how deep it is here
        int a = (mat(j, cy) >> 4) * (16 - sy) + (mat(j, cy + 1) >> 4) * sy, b = (mat(j + 1, cy) >> 4) * (16 - sy) + (mat(j + 1, cy + 1) >> 4) * sy;
        int deep = a * 16 + (b - a) * sx, e = w - 128;                         // 0..768, 0..127
        int foam = e + (nib64(noise, x * 2) - 8) * 2;
        if (foam < 8 + wave * 2) { d[x] = 0xFFFF; continue; }
        int idx = (deep * 13 + e * 16 + bayer(x, y) * 24 + nib64(t.big, (x >> 2) + 7) * 24) >> 10;
        if (s_sandy && foam > 44 + wave2 * 4 && foam < 58 + wave2 * 4 && deep < 300 && nib64(noise, x * 2 + ph) > 6) { d[x] = s_rwater[0]; continue; }
        int ca = nib32(caus, x + (ph >> 1)) + nib32(caus2, x + 31 - (ph >> 2));
        if (ca >= 4) idx -= idx > 9 ? 2 : 1;
        if (ca >= 5) idx -= 1;
        d[x] = s_rwater[idx < 1 ? 1 : (idx > 15 ? 15 : idx)];
        continue;
      }
      if (s_sandy) {
        int idx = nib32(t.soft, x);
        if (w > 92 + wave * 2) idx = 1; else if (w > 60 + bayer(x, y)) idx = 2;      // wet sand
        d[x] = shade(sand, idx);
        continue;
      }
      int p = hp ? P[i] : 0;
      uint16_t c;
      if (p >= 128) c = s_rpath[p < 146 ? 2 : nib32(t.soft, x)];
      else if (p > 104 && ((x + y) & 1)) c = s_rgrass[8 + 2];                  // a ragged edge of grass
      else c = grass_px(t, x);
      if (hd && WD[i] >= 128) c = s_rgrass[8 + 7];                             // the lip over the water catches the light
      else if (w > 100) c = s_rgrass[8 + 1];
      d[x] = c;
    }
  }
}

// ---------------------------------------------------------------- caves
enum { CLIFF = 11 };
GC_HOT static void cave(uint16_t* out, int s) {
  alignas(4) uint8_t R[FN], B[FN], U[FN];
  Corners cr = {99, {}}, cb = {99, {}}, cu = {99, {}};
  const uint16_t *flo = ramp_of(GM_CFLOOR), *top = ramp_of(GM_CROCK), *face = ramp_of(GM_CFACE);
  for (int r = 0; r < GC_STRIP_H; r++) {
    int y = s * 16 + r;
    uint16_t* d = out + r * GC_W;
    int hr = field(R, cr, BIT(C_ROCK), y), hb = field(B, cb, BIT(C_ROCK), y + CLIFF), hu = field(U, cu, BIT(C_ROCK), y - 4);
    const uint32_t *soft = row32(GX_SOFT, y), *rock = row32(GX_CLIFF, y), *stone = row32(GX_STONES, y & 15), *big = row64(GX_NOISE, (y >> 1) + 9);
    for (int x = g_cx0; x < g_cx1; x++) {
      int i = x + FO, w = hr ? R[i] : 0;
      uint16_t c;
      if (w >= 128) {
        int b = hb ? B[i] : 0;
        if (b < 128) {                                                      // the stone face over the floor
          int idx = nib32(stone, x);
          if (b > 84) idx = 7; else if (w < 158) idx -= 2; else if (b > 40) idx++;
          c = shade(face, idx);
          if (R[i - 5] < 128) c = shade(face, idx + 1);
        } else {
          int idx = nib32(rock, x) - (nib64(big, x >> 1) < 6);
          if (b < 158) idx = 6; else if (w < 150) idx = 1;
          c = shade(top, idx);
        }
      } else {
        c = shade(flo, nib32(soft, x) + (nib64(big, x >> 1) > 10) - (nib64(big, x >> 1) < 5));
        if ((hu && U[i] >= 128) || (hr && (R[i - 4] >= 128 || w > 96))) c = dark(c);
      }
      d[x] = c;
    }
  }
}

// ---------------------------------------------------------------- ruins: straight walls
static void ruins(uint16_t* out, int s) {
  const uint16_t *flo = ramp_of(GM_RFLOOR), *top = ramp_of(GM_RTOP), *face = ramp_of(GM_RFACE);
  for (int tx = g_cx0 >> 4; tx <= (g_cx1 - 1) >> 4; tx++) {
    int wall = cls(tx, s) == C_RWALL, up = cls(tx, s - 1) == C_RWALL, dn = cls(tx, s + 1) == C_RWALL, lf = cls(tx - 1, s) == C_RWALL, rt = cls(tx + 1, s) == C_RWALL;
    for (int r = 0; r < 16; r++) {
      int y = s * 16 + r;
      const uint32_t *slab = row32(GX_SLAB, y), *stone = row32(GX_STONES, y & 15), *big = row64(GX_NOISE, (y >> 1) + 9);
      for (int q = 0; q < 16; q++) {
        int x = tx * 16 + q;
        if (x < g_cx0 || x >= g_cx1) continue;
        uint16_t c;
        if (wall) {
          int idx = nib32(slab, x + 7);
          if (!dn && r > 13) idx = 7;
          else if (!lf && q < 2) idx = 6;
          else if ((!rt && q > 13) || (!up && r < 2)) idx = 1;
          c = shade(top, idx);
        } else if (up && r < 12) {                                          // the brick face of the wall above
          c = shade(face, r == 0 ? 7 : nib32(stone, x) - (r > 8));
        } else {
          c = shade(flo, nib32(slab, x) + (nib64(big, x >> 1) > 10) - (nib64(big, x >> 1) < 5));
          if ((up && r < 15) || (lf && q < 4)) c = dark(c);
        }
        out[r * GC_W + x] = c;
      }
    }
  }
}

// ---------------------------------------------------------------- rooms: a tall back wall, thin beams on the other sides, darkness round it
static void room(uint16_t* out, int s) {
  const uint16_t *wood = ramp_of(GM_WOOD), *wall = ramp_of(GM_WALL);
  enum { BACK = 36, SIDE = 5 };
  for (int r = 0; r < 16; r++) {
    int y = s * 16 + r, t = y - (s_ry0 - BACK);
    const uint32_t *plank = row32(GX_PLANK, y), *big = row64(GX_NOISE, y);
    int px = g_cx0 - s_rx0, p6;                                            // x in the pattern of posts (36) and of panel boards (6)
    while (px < 0) px += 36;
    while (px >= 36) px -= 36;
    for (p6 = px; p6 >= 6; ) p6 -= 6;
    for (int x = g_cx0; x < g_cx1; x++, px = px == 35 ? 0 : px + 1, p6 = p6 == 5 ? 0 : p6 + 1) {
      uint16_t c = 0;
      int in = x >= s_rx0 && x < s_rx1, side = x >= s_rx0 - SIDE && x < s_rx1 + SIDE;
      if (side && t >= 0 && y < s_ry1 + SIDE) {
        int g = in && y < s_ry1 + 16 ? g_ground[y >> 4][x >> 4] : 0;
        if (y < s_ry0 && in) {                                             // the back wall: beam, plaster with posts, panels
          if (t < 4) c = shade(wood, t == 0 ? 7 : 4 - t);
          else if (t >= BACK - 11) c = shade(wood, t == BACK - 11 ? 7 : (t == BACK - 10 ? 2 : (t == BACK - 1 ? 0 : (p6 == 0 ? 1 : 4 - (p6 == 5)))));
          else if (px < 3) c = shade(wood, 5 - px * 2);
          else c = shade(wall, 5 + (nib64(big, x) > 11) - (nib64(big, x) < 4) - (t < 8) * 2 - (px == 3));
        } else if (in && y < s_ry1) {
          int q = x & 15, k = y & 15;
          if (g == WT_RUG) {
            int l = g_ground[y >> 4][(x >> 4) - 1] != WT_RUG && q < 4, rr = g_ground[y >> 4][(x >> 4) + 1] != WT_RUG && q > 11;
            int u = g_ground[(y >> 4) - 1][x >> 4] != WT_RUG && k < 4, dn = g_ground[(y >> 4) + 1][x >> 4] != WT_RUG && k > 11;
            int dx = ((x - 120) < 0 ? 119 - x : x - 120), dy = y - 160 < 0 ? 159 - y : y - 160, dia = dx + dy * 2;
            int edge = l | rr | u | dn, out1 = (l && q == 0) | (rr && q == 15) | (u && k < 2) | (dn && k > 13);
            c = out1 ? 0x6945 : (edge ? 0xE5EE : (dia < 6 ? 0xFEEC : (dia < 13 ? 0x3A73 : (dia < 16 ? 0xE5EE : ((x + y) & 3 ? 0xB9C8 : 0xC24A)))));
          } else c = shade(wood, nib32(plank, x));
          if (y < s_ry0 + 3 || x < s_rx0 + 3) c = dark(c);
        } else if (y >= s_ry1 && in && g == WT_DOOR_MAT) {                 // the way out: a mat, daylight
          c = y == s_ry1 || (x & 15) == 0 || (x & 15) == 15 ? 0x6945 : ((x ^ y) & 1 ? 0xC4AC : 0xD56F);
        } else {
          int b = y >= s_ry1 ? y - s_ry1 : (x < s_rx0 ? s_rx0 - 1 - x : x - s_rx1);
          c = shade(wood, b == 0 ? 7 : 4 - b);
        }
      }
      out[r * GC_W + x] = c;
    }
  }
}

void gfx_ground(uint16_t* out, int s) {
  load_ramps();
  unsigned m = s_row[s];
  if (m & (BIT(C_WOOD) | BIT(C_WALL) | BIT(C_VOID))) room(out, s);
  else if (m & (BIT(C_RFLOOR) | BIT(C_RWALL))) ruins(out, s);
  else if (m & (BIT(C_CFLOOR) | BIT(C_ROCK))) cave(out, s);
  else outdoors(out, s);
}

int gfx_has_water(int s) {
  for (int k = s - 1; k <= s + 1; k++) if (k >= 0 && k < GC_ROWS && (s_row[k] & BIT(C_WATER))) return 1;
  return 0;
}

// Water rolls over the screen: a strip changes its phase a fifteenth of a step after the one above it.
int gfx_water_tick(uint32_t dt) {
  s_wms += dt;
  int any = 0;
  for (int s = 1; s < GC_ROWS - 1; s++) {
    uint8_t ph = (uint8_t)((s_wms + (uint32_t)(s * W_STEP / GC_ROWS)) / W_STEP);
    if (ph == s_wph[s]) continue;
    s_wph[s] = ph;
    if (!gfx_has_water(s)) continue;
    any = 1;
    for (int x = 0; x < GC_COLS; x++)
      if (cls(x, s) == C_WATER || cls(x, s - 1) == C_WATER || cls(x, s + 1) == C_WATER) mark_rect(x * 16 - 8, s * 16, 32, 16);
  }
  return any;
}

// ---------------------------------------------------------------- light
// Every pixel of the world goes through a table per colour channel: season wash, day tint, colour depth. Four sets of tables, from the plain look
// to warm lamp light, and an ordered dither between them.
static uint16_t s_lr[4][32], s_lg[4][64], s_lb[4][32];
struct Lamp { int16_t x, y; uint8_t r, power; uint32_t inv; };
static Lamp s_lamp[14];
static int s_nlamp, s_ls;

void gfx_look_changed(void) {
  int indoor = s_area == GQ_AREA_CAVE || s_area == GQ_AREA_RUINS || (s_area == GQ_AREA_DELVE && G.s.dv_state > 1) ? 1 : (s_area >= GQ_AREA_HOME && s_area <= GQ_AREA_TAVERN ? 2 : 0);
  static const int16_t WARM[3] = {278, 242, 194};
  for (int l = 0; l < 4; l++)
    for (int c = 0; c < 3; c++) {
      int n = c == 1 ? 64 : 32;
      uint16_t* to = c == 0 ? s_lr[l] : (c == 1 ? s_lg[l] : s_lb[l]);
      for (int v = 0; v < n; v++) {
        int q = look_channel(v, n - 1, c, l ? (int)WARM[c] : 0, l, indoor);
        to[v] = (uint16_t)(c == 0 ? q << 11 : (c == 1 ? q << 5 : q));
      }
    }
  s_night = look_is_dark();
  s_snowy = gfx_season() == GQ_WINTER;
}

uint16_t gfx_world_colour(uint16_t c) { return (uint16_t)(s_lr[0][c >> 11] | s_lg[0][(c >> 5) & 63] | s_lb[0][c & 31]); }

void gfx_light_begin(int s) { s_nlamp = 0; s_ls = s; }
void gfx_light_add(int x, int y, int r, int power) {
  if (s_nlamp >= 14 || y + r < s_ls * 16 || y - r >= s_ls * 16 + 16 || x + r < g_cx0 || x - r >= g_cx1) return;
  Lamp& a = s_lamp[s_nlamp++];
  a.x = (int16_t)x; a.y = (int16_t)y; a.r = (uint8_t)r; a.power = (uint8_t)power;
  a.inv = ((uint32_t)power << 16) / (uint32_t)(r * r);
}

GC_HOT void gfx_light_pass(uint16_t* out, int s) {
  uint8_t li[GC_W / 4];
  for (int r = 0; r < GC_STRIP_H; r++) {
    uint16_t* d = out + r * GC_W;
    if (!s_nlamp) {
      for (uint16_t *p = d + g_cx0, *e = d + g_cx1; p < e; p++) { uint32_t c = *p; *p = (uint16_t)(s_lr[0][c >> 11] | s_lg[0][(c >> 5) & 63] | s_lb[0][c & 31]); }
      continue;
    }
    if (!(r & 1)) {
      for (int q = g_cx0 >> 2; q < g_cx1 >> 2; q++) li[q] = 0;
      for (int k = 0; k < s_nlamp; k++) {
        const Lamp& a = s_lamp[k];
        int dy = s * 16 + r - a.y, r2 = a.r * a.r, left = r2 - dy * dy;
        if (left <= 0) continue;
        for (int q = g_cx0 >> 2; q < g_cx1 >> 2; q++) {
          int dx = q * 4 + 2 - a.x, m = left - dx * dx;
          if (m <= 0) continue;
          int v = li[q] + (int)(((uint32_t)m * a.inv) >> 16);
          li[q] = (uint8_t)(v > 48 ? 48 : v);
        }
      }
    }
    uint32_t by = GC_RD32((const uint32_t*)(const void*)&BAYER[(r & 3) * 4]);
    for (int x = g_cx0; x < g_cx1; x++) {
      uint32_t c = d[x];
      int l = (li[x >> 2] + (int)((by >> ((x & 3) * 8)) & 15)) >> 4;
      if (l > 3) l = 3;
      d[x] = (uint16_t)(s_lr[l][c >> 11] | s_lg[l][(c >> 5) & 63] | s_lb[l][c & 31]);
    }
  }
}

// ---------------------------------------------------------------- letters
static int glyph(char ch, int big) {
  if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 32);
  int n = big ? GX_BIG_COUNT : GX_MID_COUNT;
  for (int i = 0; i < n; i++) if (GX_FCHARS[i] == ch) return i;
  return -1;
}
static int adv(int g, int big) { return g < 0 ? 8 : GC_RD8(&(big ? GX_FBIG_M : GX_FMID_M)[g * 4]); }

int gfx_has_letter(char ch) { return glyph(ch, 0) >= 0; }

int gfx_text_w(const char* s, int n, int big) {
  int w = 0;
  for (int i = 0; i < n && s[i]; i++) w += adv(glyph(s[i], big), big);
  return w;
}

static inline uint16_t grey(uint16_t c, int v) {
  return v == 3 ? c : (v == 2 ? dark(c) : (uint16_t)((c >> 2) & 0x39E7));
}

static int text(uint16_t* out, int y0, int x, int y, const char* s, int n, uint16_t c, int big, int less, int scale) {
  const uint8_t *bits = big ? GX_FBIG : GX_FMID, *meta = big ? GX_FBIG_M : GX_FMID_M;
  for (int i = 0; i < n && s[i]; i++) {
    int g = glyph(s[i], big), w = adv(g, big);
    if (g < 0) g = glyph('?', 0);
    int off = GC_RD8(&meta[g * 4 + 1]) | GC_RD8(&meta[g * 4 + 2]) << 8, h = GC_RD8(&meta[g * 4 + 3]), top = h & 15, bw = (w + 3) >> 2;
    h = (h >> 4) + 1;
    if (x < g_cx1 && x + w * scale > g_cx0)
      for (int r = 0; r < h * scale; r++) {
        int yy = y + top * scale + r - y0;
        if (yy < 0 || yy >= GC_STRIP_H) continue;
        const uint8_t* row = &bits[off + r / scale * bw];
        for (int q = 0; q < w * scale; q++) {
          int k = scale == 1 ? q : q / scale, v = (GC_RD8(&row[k >> 2]) >> (6 - (k & 3) * 2)) & 3, xx = x + q;
          if (v && xx >= g_cx0 && xx < g_cx1) out[yy * GC_W + xx] = grey(c, v);
        }
      }
    x += (w - less) * scale;
  }
  return x;
}

int gfx_text(uint16_t* out, int y0, int x, int y, const char* s, int n, uint16_t c, int big) {
  if (y + 16 <= y0 || y >= y0 + GC_STRIP_H) return x + gfx_text_w(s, n, big);
  return text(out, y0, x, y, s, n, c, big, 0, 1);
}
int gfx_text_fit(uint16_t* out, int y0, int x, int y, const char* s, int n, uint16_t c, int room) {
  if (y + 16 <= y0 || y >= y0 + GC_STRIP_H) return x;
  return text(out, y0, x, y, s, n, c, 0, gfx_text_w(s, n, 0) > room, 1);
}
void gfx_big(uint16_t* out, int y0, int x, int y, const char* s, uint16_t c, int scale) {
  if (y + 16 * scale > y0 && y < y0 + GC_STRIP_H) text(out, y0, x, y, s, 99, c, 1, 0, scale);
}
