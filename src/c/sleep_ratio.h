#pragma once
#include "last_sleep.h"

#ifdef PBL_HEALTH
typedef struct {
  char text[12];  // Longest possible reading is 21474836470 (in tenths).
  uint8_t columns;
  uint8_t width;
  uint8_t height;
} SleepRatioBadge;

SleepRatioBadge sleep_ratio_badge(LastSleepDurations durations, int maxWidth);
void sleep_ratio_draw(GContext *ctx, int x, int y, const SleepRatioBadge *badge,
                      GColor fill, GColor digits);
#endif
