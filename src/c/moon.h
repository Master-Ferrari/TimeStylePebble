#pragma once
#include <pebble.h>

bool Moon_setLocation(int32_t packed);
void Moon_update(time_t now);
void Moon_draw(GContext *ctx, GPoint center, GColor color);
