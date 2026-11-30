// Render the actual watch spans to a 25 x 25 character grid for comparison.
#include "moon.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int32_t sin_lookup(int32_t angle) {
  return lround(sin((uint16_t)angle * (6.283185307179586 / 65536)) * TRIG_MAX_RATIO);
}
bool persist_exists(int key) { return false; }
int32_t persist_read_int(int key) { return -1; }
int persist_write_int(int key, int32_t value) { return 4; }
void graphics_context_set_fill_color(GContext *ctx, GColor color) {}
void graphics_fill_rect(GContext *ctx, GRect r, int radius, int corners) {
  assert(r.h == 1 && r.x >= 0 && r.x+r.w <= 25 && r.y >= 0 && r.y < 25);
  memset(&ctx->pixels[r.y][r.x], '#', r.w);
}

int main(int argc, char **argv) {
  assert(argc == 3);
  GContext ctx = {0};
  for (int y = 0; y < 25; y++) memset(ctx.pixels[y], '.', 25);
  Moon_setLocation(atoi(argv[2]));
  Moon_update((time_t)atol(argv[1]));
  Moon_draw(&ctx, (GPoint){12, 12}, 1);
  for (int y = 0; y < 25; y++) puts(ctx.pixels[y]);
}
