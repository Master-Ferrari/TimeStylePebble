#include "sleep_ratio.h"
#include <assert.h>
#include <limits.h>
#include <string.h>

static GColor currentColor;

void graphics_context_set_fill_color(GContext *ctx, GColor color) {
  (void)ctx;
  currentColor = color;
}

void graphics_fill_rect(GContext *ctx, GRect r, int radius, int corners) {
  assert(radius == 0 && corners == GCornerNone);
  assert(r.x >= 0 && r.y >= 0 && r.x + r.w <= 25 && r.y + r.h <= 25);
  for (int y = r.y; y < r.y + r.h; ++y) {
    memset(&ctx->pixels[y][r.x], currentColor, r.w);
  }
}

static void check(int32_t slept, int32_t awake, const char *expected) {
  SleepRatioBadge badge = sleep_ratio_badge((LastSleepDurations){slept, awake}, '.', 96);
  assert(strcmp(badge.text, expected) == 0);
  assert(badge.width == 4 * strlen(expected) + 1 && badge.height == 9);
}

static void check_pixels(char separator) {
  const char *image[] = {
    " +++++++++++++++ ",
    "+++++++++++++++++",
    "++#++++++###+###+",
    "+##++++++#+++#+#+",
    "++#++++++###+#+#+",
    "++#++++++++#+#+#+",
    "+###++#++###+###+",
    "+++++++++++++++++",
    " +++++++++++++++ "
  };
  SleepRatioBadge badge = sleep_ratio_badge((LastSleepDurations){8*3600, 12*3600}, separator, 30);
  assert(strcmp(badge.text, separator == ',' ? "1,50" : "1.50") == 0);
  GContext ctx;
  memset(&ctx, ' ', sizeof(ctx));
  sleep_ratio_draw(&ctx, 3, 5, &badge, '+', '#');
  for (int y = 0; y < 25; ++y) {
    for (int x = 0; x < 25; ++x) {
      char expected = ' ';
      if (x >= 3 && x < 20 && y >= 5 && y < 14) expected = image[y - 5][x - 3];
      if (separator == ',' && x == 3 + 5 && y == 5 + 7) expected = '#';
      assert(ctx.pixels[y][x] == expected);
    }
  }
}

int main(void) {
  check(8*3600, 12*3600, "1.50");
  check(7*3600 + 42*60, 3*3600 + 18*60, "0.43");
  check(5, 5, "1.00");
  check(200, 1, "0.01");
  check(201, 1, "0.00");
  check(200, 199, "1.00");
  check(INT32_MAX, INT32_MAX, "1.00");
  check(1, INT32_MAX, "2147483647.00");
  check(60, 0, "0.00");
  check(0, 0, "--");
  check(0, 60, "--");
  check(-1, 60, "--");
  check(60, -1, "--");
  check_pixels('.');
  check_pixels(',');
  SleepRatioBadge wide = sleep_ratio_badge((LastSleepDurations){1, INT32_MAX}, ',', 30);
  assert(strcmp(wide.text, "2147483647,00") == 0);
  assert(wide.columns == 7 && wide.width == 29 && wide.height == 16);
}
