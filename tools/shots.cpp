// Pictures of the game from the real core, for tools/make_screenshots.py and for looking at the art while working on it.
//   shots OUT.ppm key=value ...      240x240 binary PPM
// area=0..7 (GQ_AREA_*)  boss=0..14  delve=1..3 (biome, with seed=N)  day=N (28 days a year, 7 a season)  min=0..1439  wx=0..6  projects=MASK
// hx= hy= (move the hero to a tile, only for the picture)
// run=MILLISECONDS (after everything is set)  card=1..4  chat=NPC  warm=MINUTES (normal play before the picture is set up)  coins=N  temp=TENTHS
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "../lib/gamecore/src/world_priv.h"
extern void ui_debug_show_card(int id);

static int arg(int c, char** v, const char* k, int def) {
  size_t n = std::strlen(k);
  for (int i = 2; i < c; i++) if (!std::strncmp(v[i], k, n) && v[i][n] == '=') return std::atoi(v[i] + n + 1);
  return def;
}
static void run(int ms) { for (; ms > 0; ms -= 25) gc_tick(25); }

int main(int c, char** v) {
  if (c < 2) return 1;
  int mn = arg(c, v, "min", 11 * 60), boss = arg(c, v, "boss", -1), delve = arg(c, v, "delve", 0), area = arg(c, v, "area", -1);
  gc_init(GC_SCENE_VILLAGE, (uint32_t)arg(c, v, "seed", 7), 0);
  gc_set_depth(arg(c, v, "depth", 40));
  gc_set_option(GC_OPT_CARD_PERIOD, 0);
  G.s.projects = (uint16_t)arg(c, v, "projects", 0x3FF);
  G.s.coins = (uint16_t)arg(c, v, "coins", 128);
  G.s.day = (uint16_t)arg(c, v, "day", 9);
  G.s.inv[0] = 24;
  int wx = arg(c, v, "wx", -1);
  gc_set_live_weather(wx < 0 ? 0 : wx, arg(c, v, "temp", 185), 0);
  gc_set_clock(mn / 60, mn % 60, 1);
  G.s.minute = (uint16_t)mn;
  int after = arg(c, v, "run", area >= 0 || boss >= 0 ? 3000 : 0);
  run(113000 - after % 16000);              // past the network lines of the first 90 s, and the bottom bar at what the hero does
  for (int i = arg(c, v, "warm", 0); i > 0; i--) run(60000);
  G.s.minute = (uint16_t)mn;
  gc_set_clock(mn / 60, mn % 60, 1);
  if (area >= 0) world_instant_area(area, SP_ENTRY);
  if (delve) gc_debug(GQ_DBG_DELVE, delve | arg(c, v, "seed", 7) << 2);
  if (boss >= 0) gc_debug(GQ_DBG_BOSS, boss);
  if (arg(c, v, "chat", -1) >= 0) gc_debug(GQ_DBG_FORCE_CHAT, arg(c, v, "chat", 0));
  run(after);
  if (arg(c, v, "card", 0)) { ui_debug_show_card(arg(c, v, "card", 0)); run(100); }
  if (arg(c, v, "hx", -1) >= 0) { A[A_HERO].x = (int16_t)(arg(c, v, "hx", 0) * 16); A[A_HERO].y = (int16_t)(arg(c, v, "hy", 0) * 16); }   // shows him elsewhere
  std::FILE* f = std::fopen(v[1], "wb");
  if (!f) return 1;
  std::fprintf(f, "P6\n%d %d\n255\n", GC_W, GC_H);
  static uint16_t px[GC_STRIP_PIXELS];
  for (int s = 0; s < GC_ROWS; s++) {
    gc_render_strip(s, px);
    for (int i = 0; i < GC_STRIP_PIXELS; i++) {
      int p = px[i], r = p >> 11, g = (p >> 5) & 63, b = p & 31;
      unsigned char q[3] = {(unsigned char)(r << 3 | r >> 2), (unsigned char)(g << 2 | g >> 4), (unsigned char)(b << 3 | b >> 2)};
      std::fwrite(q, 1, 3, f);
    }
  }
  std::fclose(f);
  return 0;
}
