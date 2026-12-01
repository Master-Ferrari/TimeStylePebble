#pragma once
#include "last_sleep.h"

#ifdef PBL_HEALTH
enum {
  SLEEP_RATIO_BAR_WIDTH = 3,
  SLEEP_RATIO_WIDTH = 9,
  SLEEP_RATIO_BAR_HEIGHT = 8,
  SLEEP_RATIO_HEIGHT = SLEEP_RATIO_BAR_HEIGHT + 1
};

static inline void sleep_ratio_draw(GContext *ctx, int x, int y, GColor color,
                                   LastSleepDurations durations) {
  int base = y + SLEEP_RATIO_BAR_HEIGHT;
  graphics_context_set_fill_color(ctx, color);
  graphics_fill_rect(ctx, GRect(x, base, SLEEP_RATIO_WIDTH, 1), 0, GCornerNone);
  if (durations.sleptSeconds < 0 || durations.awakeSeconds < 0) return;

  // Use the same whole minutes as the two H:MM labels. This also keeps
  // the rounded scale within 32 bits for the full range of durations.
  int32_t minutes[] = {durations.sleptSeconds / 60, durations.awakeSeconds / 60};
  int32_t largest = minutes[0] > minutes[1] ? minutes[0] : minutes[1];
  if (largest == 0) return;
  for (int i = 0; i < 2; ++i) {
    int height = (minutes[i] * SLEEP_RATIO_BAR_HEIGHT + largest / 2) / largest;
    if (height > 0) {
      int left = x + i * (SLEEP_RATIO_WIDTH - SLEEP_RATIO_BAR_WIDTH);
      graphics_fill_rect(ctx, GRect(left, base - height, SLEEP_RATIO_BAR_WIDTH, height),
                         0, GCornerNone);
    }
  }
}
#endif
