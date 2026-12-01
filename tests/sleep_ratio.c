#include "sleep_ratio.h"
#include <assert.h>

void graphics_context_set_fill_color(GContext *ctx, GColor color) {
  (void)ctx;
  assert(color == 1);
}

void graphics_fill_rect(GContext *ctx, GRect r, int radius, int corners) {
  assert(radius == 0 && corners == GCornerNone);
  assert(r.x >= 0 && r.y >= 0 && r.x + r.w <= 25 && r.y + r.h <= 25);
  for (int y = r.y; y < r.y + r.h; ++y) {
    for (int x = r.x; x < r.x + r.w; ++x) ctx->pixels[y][x] = 1;
  }
}

static void check(int32_t slept, int32_t awake, int leftHeight, int rightHeight) {
  GContext ctx = {0};
  sleep_ratio_draw(&ctx, 4, 7, 1, (LastSleepDurations){slept, awake});
  for (int y = 0; y < 25; ++y) {
    for (int x = 0; x < 25; ++x) {
      bool baseline = y == 15 && x >= 4 && x < 13;
      bool left = x >= 4 && x < 7 && y >= 15 - leftHeight && y < 15;
      bool right = x >= 10 && x < 13 && y >= 15 - rightHeight && y < 15;
      assert(ctx.pixels[y][x] == (baseline || left || right));
    }
  }
}

int main(void) {
  check(3600, 14400, 2, 8);
  check(3600, 3600, 8, 8);
  check(7200, 3600, 8, 4);
  check(120 * 60, 53 * 60, 8, 4);  // 3.53 pixels rounds to four
  check(0, 3600, 0, 8);
  check(3600, 0, 8, 0);
  check(0, 0, 0, 0);
  check(-1, 3600, 0, 0);
  check(3600, -1, 0, 0);
  check(INT32_MAX, INT32_MAX, 8, 8);
}
