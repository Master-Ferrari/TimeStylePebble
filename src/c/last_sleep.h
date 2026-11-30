#pragma once
#include <pebble.h>

#ifdef PBL_HEALTH
typedef struct {
  int32_t sleptSeconds;
  int32_t awakeSeconds;
} LastSleepDurations;

void LastSleep_refresh(bool historyChanged);
LastSleepDurations LastSleep_getDurations(void);
#endif
