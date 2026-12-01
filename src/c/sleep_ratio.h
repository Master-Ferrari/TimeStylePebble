#pragma once
#include "last_sleep.h"

#ifdef PBL_HEALTH
typedef struct {
  char text[14];  // Longest possible ratio is 2147483647.00
  uint8_t columns;
  uint8_t width;
  uint8_t height;
} SleepRatioBadge;

SleepRatioBadge sleep_ratio_badge(LastSleepDurations durations, char decimalSeparator, int maxWidth);
void sleep_ratio_draw(GContext *ctx, int x, int y, const SleepRatioBadge *badge,
                      GColor fill, GColor digits);
#endif
