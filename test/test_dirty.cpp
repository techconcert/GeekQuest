// The clock sends only the blocks marked dirty (gc_dirty_cols: 24 columns of a strip). This plays the game in every kind of place, keeps a
// persistent picture made only of the blocks that were marked, each run of them drawn with gc_render_part into a buffer filled with a poison
// colour, and compares it again and again with a full redraw: they must be equal pixel for pixel. It also measures how much is sent per tick.
//   DIRTY_VERBOSE=1  lists what differs instead of stopping
#include "gq_test.h"
#include "../lib/gamecore/src/world_priv.h"

static uint16_t s_screen[GC_ROWS][GC_STRIP_PIXELS];
enum { POISON = 0x5AA5 };

static void draw_part(int s, int a, int b, uint16_t* to) {
  for (int i = 0; i < GC_STRIP_PIXELS; i++) gqt::strip[i] = POISON;
  for (int i = GC_STRIP_PIXELS; i < GC_STRIP_PIXELS + 64; i++) gqt::strip[i] = 0xBEEF;
  gc_render_part(s, gqt::strip, a * GC_BLOCK, b * GC_BLOCK);
  for (int i = 0; i < GC_STRIP_PIXELS; i++) {
    int x = i % GC_W;
    if (x < a * GC_BLOCK || x >= b * GC_BLOCK) CHECK(gqt::strip[i] == POISON);           // a part leaves the rest alone
  }
  for (int i = GC_STRIP_PIXELS; i < GC_STRIP_PIXELS + 64; i++) CHECK(gqt::strip[i] == 0xBEEF);
  for (int r = 0; r < GC_STRIP_H; r++) std::memcpy(to + r * GC_W + a * GC_BLOCK, gqt::strip + r * GC_W + a * GC_BLOCK, (size_t)(b - a) * GC_BLOCK * 2);
}

static int draw_marked(void) {                          // the drawing loop of firmware/main.cpp; returns the blocks sent
  uint32_t mask = gc_dirty_mask();
  int sent = 0;
  for (int s = 0; s < GC_ROWS; s++) {
    uint32_t todo = gc_dirty_cols(s);
    CHECK((todo != 0) == ((mask >> s) & 1));
    while (todo) {
      int a = 0;
      while (!((todo >> a) & 1)) a++;
      int b = a + 1;
      while ((todo >> b) & 3) b++;
      draw_part(s, a, b, s_screen[s]);
      todo &= ~(((1u << (b - a)) - 1) << a);
      sent += b - a;
    }
  }
  gc_clear_dirty();
  CHECK(gc_dirty_mask() == 0);
  return sent;
}

static int stale_strips(const char* what) {
  int bad = 0;
  for (int s = 0; s < GC_ROWS; s++) {
    gqt::render_strip_guarded(s);
    int n = 0, first = -1, x0 = GC_W, x1 = 0;
    for (int i = 0; i < GC_STRIP_PIXELS; i++)
      if (s_screen[s][i] != gqt::strip[i]) { n++; if (first < 0) first = i; if (i % GC_W < x0) x0 = i % GC_W; if (i % GC_W > x1) x1 = i % GC_W; }
    if (!n) continue;
    bad++;
    if (std::getenv("DIRTY_VERBOSE")) std::printf("  %s: strip %d, %d pixels differ, columns %d..%d, from row %d\n", what, s, n, x0, x1, s * 16 + first / GC_W);
  }
  return bad;
}

// where: 0..7 an area, 10..12 a deep mission, 20..34 a boss, 40 a talk, 50 a night in bed
struct Case { const char* name; int where, day, minute, weather, ticks; };

int main(int argc, char** argv) {
  const char* only = argc > 1 ? argv[1] : 0;             // one case by name
  static const Case C[] = {
    {"village", 0, 9, 600, GQ_W_CLEAR, 9000}, {"village at night", 0, 2, 1260, GQ_W_CLEAR, 4000}, {"village, snow", 0, 23, 700, GQ_W_SNOW, 3000},
    {"festival", 0, 6, 1000, GQ_W_CLEAR, 5000},
    {"rain", 0, 3, 600, GQ_W_RAIN, 2500}, {"storm at night", 0, 3, 1230, GQ_W_STORM, 2500}, {"windy", 0, 16, 700, GQ_W_WINDY, 2500}, {"fog", 0, 16, 700, GQ_W_FOG, 1200},
    {"forest", 1, 9, 700, GQ_W_CLEAR, 2500}, {"shore", 2, 9, 700, GQ_W_CLEAR, 2500}, {"cave", 3, 9, 700, GQ_W_CLEAR, 2500}, {"ruins", 4, 9, 700, GQ_W_CLEAR, 2500},
    {"home", 5, 9, 700, GQ_W_CLEAR, 1500}, {"shop", 6, 9, 700, GQ_W_CLEAR, 1500}, {"tavern", 7, 9, 1200, GQ_W_CLEAR, 1500},
    {"deep forest", 10, 9, 700, GQ_W_CLEAR, 4000}, {"deep caves", 11, 9, 700, GQ_W_CLEAR, 4000}, {"deep ruins", 12, 9, 700, GQ_W_CLEAR, 4000},
    {"boss 1", 20, 9, 700, GQ_W_CLEAR, 900}, {"boss 4", 23, 9, 700, GQ_W_CLEAR, 900}, {"boss 6", 25, 9, 700, GQ_W_CLEAR, 900}, {"boss 9", 28, 9, 700, GQ_W_CLEAR, 900},
    {"boss 11", 30, 9, 700, GQ_W_CLEAR, 900}, {"boss 13", 32, 9, 700, GQ_W_CLEAR, 900}, {"boss 15", 34, 9, 700, GQ_W_CLEAR, 900},
    {"talk", 40, 9, 700, GQ_W_CLEAR, 3000}, {"in bed", 50, 9, 1425, GQ_W_CLEAR, 4000},
  };
  long all = 0, ticks = 0;
  int bad_cases = 0;
  for (const Case& c : C) {
    if (only && std::strcmp(only, c.name)) continue;
    gc_init(GC_SCENE_VILLAGE, 7, 0);
    gc_set_depth(40);
    G.s.projects = 0x3FF; G.s.day = (uint16_t)c.day; G.s.minute = (uint16_t)c.minute; G.s.coins = 90;
    gc_set_option(GC_OPT_CARD_PERIOD, 1);
    gc_set_live_weather(c.weather, 185, 0);
    int wall = c.minute;
    gc_set_clock(wall / 60, wall % 60, 1);
    for (int i = 0; i < 40; i++) gc_tick(250);
    if (c.where < 8) world_instant_area(c.where, SP_ENTRY);
    else if (c.where < 20) gc_debug(GQ_DBG_DELVE, (c.where - 9) | 5 << 2);
    else if (c.where < 40) gc_debug(GQ_DBG_BOSS, c.where - 20);
    else if (c.where == 40) gc_debug(GQ_DBG_FORCE_CHAT, 1);
    draw_marked();
    gc_mark_all_dirty();
    draw_marked();
    long sent = 0, ms = 0;
    int stale = 0, compares = 0;
    for (int t = 0; t < c.ticks; t++) {
      ms += 33;
      if (ms >= 3000) { ms -= 3000; wall = (wall + 1) % 1440; gc_set_clock(wall / 60, wall % 60, 1); }
      gc_tick(33);
      if ((t & 15) == 7) gc_tick(33);                    // two ticks between two pictures
      sent += draw_marked();
      if (t % 13 == 12) { compares++; stale += stale_strips(c.name); }
    }
    std::printf("%-18s %4d compares, stale strips %d; %ld.%02ld of 150 blocks per tick\n", c.name, compares, stale, sent / c.ticks, sent * 100 / c.ticks % 100);
    if (stale) bad_cases++;
    all += sent; ticks += c.ticks;
  }
  std::printf("average: %ld.%02ld of 150 blocks per 33 ms tick\n", all / ticks, all * 100 / ticks % 100);
  CHECK(bad_cases == 0);
  CHECK(all < ticks * 40);
  std::printf("test_dirty: all passed\n");
  return 0;
}
