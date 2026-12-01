#include "sleep_ratio.h"

#ifdef PBL_HEALTH
#include <string.h>

// Each glyph is three pixels wide. The comma descends one row below the digits.
static const char symbols[] = "0123456789.,-";
static const uint8_t glyphs[][6] = {
  {7, 5, 5, 5, 7}, {2, 6, 2, 2, 7}, {7, 1, 7, 4, 7}, {7, 1, 7, 1, 7},
  {5, 5, 7, 1, 1}, {7, 4, 7, 1, 7}, {7, 4, 7, 5, 7}, {7, 1, 2, 2, 2},
  {7, 5, 7, 5, 7}, {7, 5, 7, 1, 7},
  {0, 0, 0, 0, 2}, {0, 0, 0, 0, 2, 4}, {0, 0, 7, 0, 0}
};

SleepRatioBadge sleep_ratio_badge(LastSleepDurations durations, char decimalSeparator, int maxWidth) {
  SleepRatioBadge badge = {.text = "--"};
  if (durations.sleptSeconds > 0 && durations.awakeSeconds >= 0) {
    uint32_t sleep = (uint32_t)durations.sleptSeconds;
    uint64_t hundredths = ((uint64_t)durations.awakeSeconds * 100 + sleep / 2) / sleep;
    snprintf(badge.text, sizeof(badge.text), "%u%c%02u", (unsigned)(hundredths / 100),
             decimalSeparator == ',' ? ',' : '.', (unsigned)(hundredths % 100));
  }

  int length = strlen(badge.text);
  int columns = (maxWidth - 1) / 4;
  if (columns >= length) columns = length;
  // Keep the separator and both decimals together on a narrow sidebar.
  else if (length > 3 && length - 3 < columns) columns = length - 3;
  if (columns < 1) columns = 1;
  badge.columns = columns;
  badge.width = 4 * columns + 1;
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
  for (int start = 0; start < length; start += badge->columns) {
    int count = length - start;
    if (count > badge->columns) count = badge->columns;
    int left = x + (w - (4 * count - 1)) / 2;
    for (int i = 0; i < count; ++i) {
      const uint8_t *rows = glyphs[strchr(symbols, badge->text[start + i]) - symbols];
      for (int row = 0; row < 6; ++row) {
        for (int col = 0; col < 3; ++col) {
          if (rows[row] & (4 >> col)) {
            graphics_fill_rect(ctx, GRect(left + 4 * i + col, y + 2 + row, 1, 1), 0, GCornerNone);
          }
        }
      }
    }
    y += 7;
  }
}
#endif
