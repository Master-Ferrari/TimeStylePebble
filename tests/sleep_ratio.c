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
  SleepRatioBadge badge = sleep_ratio_badge((LastSleepDurations){slept, awake}, 96);
  assert(strcmp(badge.text, expected) == 0);
  assert(badge.width == 6 * strlen(expected) + 3 && badge.height == 11);
}

static void check_pixels(void) {
  const char *image[] = {
    " +++++++++++++ ",
    "+++++++++++++++",
    "+++###+++###+++",
    "++##+##+##+##++",
    "++##+##++++##++",
    "++##+##+++##+++",
    "++##+##++##++++",
    "++##+##+##+++++",
    "+++###++#####++",
    "+++++++++++++++",
    " +++++++++++++ "
  };
  SleepRatioBadge badge = sleep_ratio_badge((LastSleepDurations){10*3600, 2*3600}, 30);
  assert(strcmp(badge.text, "02") == 0);
  GContext ctx;
  memset(&ctx, ' ', sizeof(ctx));
  sleep_ratio_draw(&ctx, 3, 5, &badge, '+', '#');
  for (int y = 0; y < 25; ++y) {
    for (int x = 0; x < 25; ++x) {
      char expected = ' ';
      if (x >= 3 && x < 18 && y >= 5 && y < 16) expected = image[y - 5][x - 3];
      assert(ctx.pixels[y][x] == expected);
    }
  }
}

int main(void) {
  check(8*3600, 12*3600, "15");
  check(7*3600 + 42*60, 3*3600 + 18*60, "04");
  check(5, 5, "10");
  check(20, 1, "01");
  check(21, 1, "00");
  check(20, 39, "20");
  check(1000, 449, "04");
  check(INT32_MAX, INT32_MAX, "10");
  check(1, INT32_MAX, "21474836470");
  check(60, 0, "00");
  check(0, 0, "--");
  check(0, 60, "--");
  check(-1, 60, "--");
  check(60, -1, "--");
  check_pixels();
  SleepRatioBadge wide = sleep_ratio_badge((LastSleepDurations){1, INT32_MAX}, 30);
  assert(strcmp(wide.text, "21474836470") == 0);
  assert(wide.columns == 4 && wide.width == 27 && wide.height == 27);
}
