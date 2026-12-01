#include "sleep_ratio.h"

#ifdef PBL_HEALTH
#include <string.h>

// Four-pixel digits have a heavier stem and keep an open counter in 0, 6, 8 and 9.
enum { GLYPH_WIDTH = 4, GLYPH_ADVANCE = GLYPH_WIDTH + 1 };
static const char symbols[] = "0123456789.,-";
static const uint8_t glyphs[][6] = {
  {15, 13, 13, 13, 15}, {6, 14, 6, 6, 15}, {15, 3, 15, 12, 15}, {15, 3, 15, 3, 15},
  {11, 11, 15, 3, 3}, {15, 12, 15, 3, 15}, {15, 12, 15, 13, 15}, {15, 3, 6, 6, 6},
  {15, 13, 15, 13, 15}, {15, 11, 15, 3, 15},
  {0, 0, 0, 0, 6}, {0, 0, 0, 0, 6, 4}, {0, 0, 15, 0, 0}
};

SleepRatioBadge sleep_ratio_badge(LastSleepDurations durations, char decimalSeparator, int maxWidth) {
  SleepRatioBadge badge = {.text = "--"};
  if (durations.sleptSeconds > 0 && durations.awakeSeconds >= 0) {
    uint32_t sleep = (uint32_t)durations.sleptSeconds;
    uint64_t tenths = ((uint64_t)durations.awakeSeconds * 10 + sleep / 2) / sleep;
    snprintf(badge.text, sizeof(badge.text), "%u%c%u", (unsigned)(tenths / 10),
             decimalSeparator == ',' ? ',' : '.', (unsigned)(tenths % 10));
  }

  int length = strlen(badge.text);
  int columns = (maxWidth - 1) / GLYPH_ADVANCE;
  if (columns >= length) columns = length;
  else if (columns > 2 && length == columns + 1) --columns;
  if (columns < 1) columns = 1;
  badge.columns = columns;
  badge.width = GLYPH_ADVANCE * columns + 1;
  badge.height = 9 + 7 * ((length - 1) / columns);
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
  for (int start = 0; start < length;) {
    int remaining = length - start;
    int count = remaining;
    if (count > badge->columns) count = badge->columns;
    // Keep the separator with its digit when a long ratio spans several lines.
    if (remaining == count + 1 && count > 1) --count;
    int left = x + (w - (GLYPH_ADVANCE * count - 1)) / 2;
    for (int i = 0; i < count; ++i) {
      const uint8_t *rows = glyphs[strchr(symbols, badge->text[start + i]) - symbols];
      for (int row = 0; row < 6; ++row) {
        for (int col = 0; col < GLYPH_WIDTH; ++col) {
          if (rows[row] & (1 << (GLYPH_WIDTH - 1 - col))) {
            graphics_fill_rect(ctx, GRect(left + GLYPH_ADVANCE * i + col, y + 2 + row, 1, 1), 0, GCornerNone);
          }
        }
      }
    }
    start += count;
    y += 7;
  }
}
#endif
