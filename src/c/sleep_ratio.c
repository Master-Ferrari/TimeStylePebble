#include "sleep_ratio.h"

#ifdef PBL_HEALTH
#include <string.h>

enum { GLYPH_WIDTH = 5, GLYPH_HEIGHT = 7, GLYPH_ADVANCE = GLYPH_WIDTH + 1, BADGE_PADDING = 2 };
// Bold five-by-seven digits followed by the dash for unavailable readings.
static const uint8_t glyphs[][GLYPH_HEIGHT] = {
  {14, 27, 27, 27, 27, 27, 14}, {6, 14, 30, 6, 6, 6, 31},
  {14, 27, 3, 6, 12, 24, 31},   {30, 3, 3, 14, 3, 3, 30},
  {3, 7, 15, 27, 31, 3, 3},     {31, 24, 24, 30, 3, 3, 30},
  {14, 24, 24, 30, 27, 27, 14}, {31, 3, 6, 6, 12, 12, 12},
  {14, 27, 27, 14, 27, 27, 14}, {14, 27, 27, 15, 3, 3, 14},
  {0, 0, 0, 14, 0, 0, 0}
};

SleepRatioBadge sleep_ratio_badge(LastSleepDurations durations, int maxWidth) {
  SleepRatioBadge badge = {.text = "--"};
  if (durations.sleptSeconds > 0 && durations.awakeSeconds >= 0) {
    uint32_t sleep = (uint32_t)durations.sleptSeconds;
    uint64_t tenths = ((uint64_t)durations.awakeSeconds * 10 + sleep / 2) / sleep;
    // Keep the leading zero below one. Split the value before formatting
    // so even the longest ratio fits Pebble's 32-bit printf arguments.
    snprintf(badge.text, sizeof(badge.text), "%u%u",
             (unsigned)(tenths / 10), (unsigned)(tenths % 10));
  }

  int length = strlen(badge.text);
  int columns = (maxWidth - 2 * BADGE_PADDING + 1) / GLYPH_ADVANCE;
  if (columns > length) columns = length;
  if (columns < 1) columns = 1;
  badge.columns = columns;
  badge.width = GLYPH_ADVANCE * columns - 1 + 2 * BADGE_PADDING;
  badge.height = GLYPH_HEIGHT + 2 * BADGE_PADDING + (GLYPH_HEIGHT + 1) * ((length - 1) / columns);
  return badge;
}

void sleep_ratio_draw(GContext *ctx, int x, int y, const SleepRatioBadge *badge,
                      GColor fill, GColor digits) {
  int w = badge->width, h = badge->height;
  graphics_context_set_fill_color(ctx, fill);
  graphics_fill_rect(ctx, GRect(x + 1, y, w - 2, h), 0, GCornerNone);
  graphics_fill_rect(ctx, GRect(x, y + 1, w, h - 2), 0, GCornerNone);
  graphics_context_set_fill_color(ctx, digits);

  int length = strlen(badge->text);
  for (int start = 0; start < length; start += badge->columns) {
    int count = length - start;
    if (count > badge->columns) count = badge->columns;
    int left = x + (w - (GLYPH_ADVANCE * count - 1)) / 2;
    for (int i = 0; i < count; ++i) {
      char ch = badge->text[start + i];
      const uint8_t *rows = glyphs[ch == '-' ? 10 : ch - '0'];
      for (int row = 0; row < GLYPH_HEIGHT; ++row) {
        for (int col = 0; col < GLYPH_WIDTH; ++col) {
          if (rows[row] & (1 << (GLYPH_WIDTH - 1 - col))) {
            graphics_fill_rect(ctx, GRect(left + GLYPH_ADVANCE * i + col, y + BADGE_PADDING + row, 1, 1), 0, GCornerNone);
          }
        }
      }
    }
    y += GLYPH_HEIGHT + 1;
  }
}
#endif
