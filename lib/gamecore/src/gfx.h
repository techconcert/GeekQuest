// The renderer of r16 ("Storybook", docs/DESIGN-R16.md): ground, sprites, light and letters.
// Everything draws into one 240x16 strip whose top is at y0, and only between the columns g_cx0 and g_cx1.
#pragma once
#include "gc_internal.h"

extern int g_cx0, g_cx1;                 // clip columns of the part being drawn (multiples of 24)

// ---- sprites (ids: GX_* of gfx_art.h, the enum at the end of that file)
struct GfxBox { int16_t x, y, w, h; };
GfxBox gfx_box(int x, int y, int id, int flip);                         // the pixels a sprite at tile corner x, y covers
void gfx_sprite(uint16_t* out, int y0, int x, int y, int id, int flip, int folk, int rows);   // folk: palette of the people sprites; rows: only the first rows
void gfx_icon(uint16_t* out, int y0, int x, int y, int icon);            // an I_* / WI_* icon, 16x16
void gfx_foot(uint16_t* out, int y0, int cx, int cy, int r);             // soft shadow under somebody
int  gfx_head(int npc, int dir);                                         // headwear of villager 1..8 or -1

// ---- ground
void gfx_map_changed(int area);                                          // call after g_ground was filled
void gfx_ground(uint16_t* out, int s);
int  gfx_water_tick(uint32_t dt);                                        // rolls the water on, marks the blocks; 1 = something changed
int  gfx_has_water(int s);

// ---- light: the last pass over the world
void gfx_light_begin(int s);
void gfx_light_add(int x, int y, int r, int power);                      // power 0..48
void gfx_light_pass(uint16_t* out, int s);
void gfx_look_changed(void);                                             // new tint, wash, depth or season
uint16_t gfx_world_colour(uint16_t c);                                   // one colour through the unlit look (weather drops)
int  gfx_season(void);
int  gfx_dark(void);                                                     // lamps are lit (evening, night, storm)

// ---- letters: big (digits, clock) and middle (text). n: at most n characters. Return the x behind the text.
int  gfx_has_letter(char ch);                                           // in the middle letters
int  gfx_text_w(const char* s, int n, int big);
int  gfx_text(uint16_t* out, int y0, int x, int y, const char* s, int n, uint16_t c, int big);
int  gfx_text_fit(uint16_t* out, int y0, int x, int y, const char* s, int n, uint16_t c, int room);   // closes the gaps when the text is wider than room
void gfx_big(uint16_t* out, int y0, int x, int y, const char* s, uint16_t c, int scale);
