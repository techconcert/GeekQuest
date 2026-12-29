// Weather particles (design 6.4): rain, storm, snow and windy leaves without a framebuffer.
// A particle's position is a pure function of (index, phase); nothing is stored per frame.
// Chunk 6.
#include "world_priv.h"
#include "gfx.h"

static uint16_t s_phase;       // advances every 120 ms (rain) or 200 ms (snow, leaves)
static uint16_t s_acc;         // ms since the last phase step
static uint8_t  s_last_w = 0xFF;
static uint8_t  s_last_on;     // particles were visible at the last tick
static uint8_t  s_level;       // governor: 0 full, 1 half density and rate, 2 stopped
static uint8_t  s_fps_low;     // the last reported FPS was under 12
static int32_t  s_low_ms;      // ms the FPS has been under 12
static uint8_t  s_outdoors = 1;

// Particles live in the world strips 1..13 (HUD above, band below, design 6.6).
enum { FIRST_STRIP = 1, LAST_STRIP = 13, MAX_PARTICLES = 24 };

// Per weather: particle count and ms per phase.
static const uint8_t  COUNT[GQ_W_COUNT]  GC_ROM_ATTR = {0, 0, 16, 24, 0, 16, 8};
static const uint16_t PERIOD[GQ_W_COUNT] GC_ROM_ATTR = {0, 0, 120, 120, 0, 200, 200};
static const uint8_t  RAIN_SPEED[3]      GC_ROM_ATTR = {16, 24, 32};
// windy: {colour index for even, odd particles} per season
static const uint8_t  LEAF[4][2]         GC_ROM_ATTR = {{P_WHITE, P_SAND}, {4, 3}, {12, P_YELLOW}, {P_GREY, P_WHITE}};

static uint16_t colour(int i) { return gfx_world_colour(GC_RD16(&GC_PALETTE[i])); }

static int hash16(int i, int salt) {
  uint32_t h = (uint32_t)(i + 1) * 2654435761u + (uint32_t)salt * 40503u;
  h ^= h >> 15; h *= 2246822519u; h ^= h >> 13;
  return (int)(h & 0xFFFF);
}

static int count_now(int w) {
  int n = GC_RD8(&COUNT[w]);
  if (s_level == 1) n >>= 1;
  return n > MAX_PARTICLES ? MAX_PARTICLES : n;
}

static int period_now(int w) {
  int p = GC_RD16(&PERIOD[w]);
  return s_level == 1 ? p * 2 : p;
}

static int active(void) {
  return s_level < 2 && s_outdoors && GC_RD8(&COUNT[cal_weather_shown()]) != 0;
}

// Governor (design 6.1): under 8 fps the particles stop; under 12 fps for 5 s they halve in
// density and rate; above 18 fps everything is restored. fps_x10 <= 0 means unknown.
void weather_set_fps(int fps_x10) {
  if (fps_x10 <= 0) return;
  int old = s_level;
  s_fps_low = fps_x10 < 120;
  if (fps_x10 < 80) s_level = 2;
  else if (fps_x10 > 180) { s_level = 0; s_low_ms = 0; }
  else if (s_level == 2) s_level = 1;
  if (!s_fps_low) s_low_ms = 0;
  if (s_level != old) gc_mark_all_dirty();
}

// Where particle i is in a phase: the corner of its 4x4 box.
static void particle(int w, int i, int phase, int* px, int* py) {
  int p7 = phase & 127, x0 = (hash16(i, w) & 0xFF) * 240 / 256, yb = hash16(i, 77) & 0xFF;     // every motion repeats after 128 phases
  if (w == GQ_W_SNOW) {
    int t = (p7 + i * 5) & 15;
    *px = x0 + (t < 8 ? t : 15 - t) - 4;
    *py = (yb + p7 * ((i & 1) ? 4 : 2)) & 255;
  } else if (w == GQ_W_WINDY) {
    int t = (p7 * 2 + i * 3) & 15;
    *px = (x0 + p7 * ((i & 1) ? 6 : 4)) & 255;
    *py = 24 + yb * 190 / 256 + (t < 8 ? t : 15 - t);
  } else {
    *px = x0;
    *py = (yb + p7 * GC_RD8(&RAIN_SPEED[i % 3])) & 255;
  }
}

void weather_tick(uint32_t dt) {
  if (dt > 250) dt = 250;
  int w = cal_weather_shown();
  int area = world_area();
  s_outdoors = ((area != GQ_AREA_CAVE && area < GQ_AREA_HOME) || (area == GQ_AREA_DELVE && G.s.dv_state == 1)) ? 1 : 0;
  if (s_fps_low && s_level == 0) {
    s_low_ms += (int32_t)dt;
    if (s_low_ms >= 5000) { s_level = 1; gc_mark_all_dirty(); }
  }
  int on = active();
  if (w != s_last_w || on != s_last_on) {      // state changed: wipe or start particles
    s_last_w = (uint8_t)w;
    s_last_on = (uint8_t)on;
    s_acc = 0;
    gc_mark_all_dirty();
    return;
  }
  if (!on) return;
  s_acc = (uint16_t)(s_acc + dt);
  int p = period_now(w);
  if (s_acc < p) return;
  s_acc = (uint16_t)(s_acc - p);               // one step per call: no catch-up
  if (s_acc >= p) s_acc = 0;
  s_phase++;
  // odd and even strips take turns; only the blocks a particle leaves or enters are sent
  int n = count_now(w);
  for (int i = 0; i < n; i++)
    for (int old = 0; old < 2; old++) {
      int x, y;
      particle(w, i, s_phase - old * 2, &x, &y);
      for (int s = y >> 4; s <= (y + 3) >> 4; s++)
        if (s >= FIRST_STRIP && s <= LAST_STRIP && (s & 1) == (s_phase & 1)) mark_rect(x, s * GC_STRIP_H, 4, 1);
    }
}

static void put(uint16_t* out, int y0, int x, int y, uint16_t c) {
  int py = y - y0;
  if (x < g_cx0 || x >= g_cx1 || py < 0 || py >= GC_STRIP_H) return;
  out[py * GC_W + x] = c;
}

void weather_render(int strip, uint16_t* out) {
  if (strip < FIRST_STRIP || strip > LAST_STRIP || !active()) return;
  int w = cal_weather_shown();
  int n = count_now(w);
  int y0 = strip * GC_STRIP_H;
  // each strip shows the phase it was last scheduled for, so its picture does not depend on
  // when it happened to be redrawn
  int ph = s_phase;
  if ((ph & 1) != (strip & 1)) ph--;
  uint16_t white = colour(P_WHITE), sh = colour(P_GREY);
  int leaf = cal_season() & 3;
  for (int i = 0; i < n; i++) {
    int x, y;
    particle(w, i, ph, &x, &y);
    if (y + 4 <= y0 || y >= y0 + GC_STRIP_H) continue;
    if (w == GQ_W_SNOW) {                      // a grey edge keeps flakes visible on snow
      for (int k = 0; k < 2; k++) { put(out, y0, x, y + k, white); put(out, y0, x + 1, y + k, white); }
      put(out, y0, x + 2, y + 1, sh);
      put(out, y0, x + 1, y + 2, sh);
    } else if (w == GQ_W_WINDY) {              // a leaf or petal, 4x3 with cut corners
      uint16_t c = colour(GC_RD8(&LEAF[leaf][i & 1]) & 15);
      for (int k = 0; k < 11; k++) if (k != 0 && k != 3) put(out, y0, x + (k & 3), y + (k >> 2), c);
    } else {
      int r = (white >> 11) & 31, g = (white >> 5) & 63, b = white & 31;
      uint16_t rain = (uint16_t)(((r * 4 / 5) << 11) | ((g * 15 / 16) << 5) | b);   // light blue, follows the day tint
      for (int k = 0; k < 4; k++) put(out, y0, x, y + k, rain);
    }
  }
}
