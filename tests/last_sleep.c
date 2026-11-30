// gcc -std=c99 -DPBL_HEALTH -Itests/stubs -Isrc/c tests/last_sleep.c src/c/last_sleep.c -o test_sleep
#include "last_sleep.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static time_t midnight, now;
static bool denied, asleep, evicted;
static unsigned char flash[32];
static size_t flashSize;
static int flashKey, writes;
static time_t entries[6][2];
static int count, totals[7];

time_t test_time(void) { return now; }
time_t time_start_of_today(void) { return midnight; }
unsigned health_service_peek_current_activities(void) { return asleep ? HealthActivitySleep : 0; }

HealthServiceAccessibilityMask health_service_any_activity_accessible(unsigned mask, time_t a, time_t b) {
  assert(mask == HealthActivitySleep && a < b && b <= now);
  if (denied) return HealthServiceAccessibilityMaskNoPermission;
  if (evicted || b < midnight - 2 * SECONDS_PER_DAY) return HealthServiceAccessibilityMaskNotAvailable;
  return HealthServiceAccessibilityMaskAvailable;
}

static int day_index(time_t a, time_t b) {
  int index = (int)((midnight - a) / SECONDS_PER_DAY);
  assert(index >= 0 && index < 7);
  assert(a == midnight - index * SECONDS_PER_DAY);
  assert(b == (index == 0 ? now : a + SECONDS_PER_DAY));
  return index;
}

HealthServiceAccessibilityMask health_service_metric_accessible(int metric, time_t a, time_t b) {
  assert(metric == HealthMetricSleepSeconds);
  int index = day_index(a, b);
  return totals[index] >= 0 ? HealthServiceAccessibilityMaskAvailable : HealthServiceAccessibilityMaskNotAvailable;
}

int health_service_sum_today(int metric) {
  assert(metric == HealthMetricSleepSeconds && now > midnight);
  return totals[0];
}

int health_service_sum(int metric, time_t a, time_t b) {
  assert(metric == HealthMetricSleepSeconds && a < midnight);
  return totals[day_index(a, b)];
}

void health_service_activities_iterate(unsigned mask, time_t a, time_t b, int direction,
                                     HealthActivityIteratorCB visit, void *ctx) {
  assert(mask == HealthActivitySleep && direction == HealthIterationDirectionFuture);
  for (int i = 0; i < count; ++i) {
    if (entries[i][0] < b && entries[i][1] > a &&
        !visit(HealthActivitySleep, entries[i][0], entries[i][1], ctx)) break;
  }
}

int persist_read_data(int key, void *data, size_t size) {
  if (key != flashKey) return -1;
  assert(size >= flashSize);
  memcpy(data, flash, flashSize);
  return (int)flashSize;
}

int persist_write_data(int key, const void *data, size_t size) {
  assert(key == 227 && size <= sizeof(flash));
  memcpy(flash, data, size);
  flashSize = size;
  flashKey = key;
  writes++;
  return (int)size;
}

static void check(bool event, int slept, int awake) {
  LastSleep_refresh(event);
  LastSleepDurations d = LastSleep_getDurations();
  if (d.sleptSeconds != slept || d.awakeSeconds != awake) {
    fprintf(stderr, "expected %d / %d s, got %d / %d s\n", slept, awake, (int)d.sleptSeconds, (int)d.awakeSeconds);
    assert(false);
  }
}

// Times are minutes relative to local midnight, including negative values.
static void interval(int i, int start, int end) {
  entries[i][0] = midnight + start * 60;
  entries[i][1] = midnight + end * 60;
}

static void card_example(int start, int wake, int napStart, int napEnd, int clock) {
  now = midnight + clock * 60;
  int nap = (napEnd - napStart) * 60;
  int total = (wake - start) * 60 + nap;
  int awake = (clock - wake) * 60;
  // Upgrade from 8.4 with the afternoon container already cached.
  struct { time_t start, end; int32_t seconds; } old = {
    midnight + napStart * 60, midnight + napEnd * 60, nap
  };
  memcpy(flash, &old, sizeof(old));
  flashKey = 225;
  flashSize = sizeof(old);
  totals[0] = total;
  interval(0, napStart, napEnd);
  count = 1;
  check(true, total, -1);  // Missing main history: never invent a wake from the nap.
  interval(0, start, wake);
  interval(1, napStart, napEnd);
  count = 2;
  check(true, total, awake);
  int before = writes;
  now += 60;
  check(false, total, awake + 60);
  assert(writes == before);
  evicted = true;
  check(true, total, awake + 60);  // Health has dropped the raw intervals.
  evicted = false;
  count = 1;
  totals[0] -= nap;
  check(true, total - nap, awake + 60);  // Health revises the total.
  interval(0, napStart, napEnd);
  totals[0] = nap;
  check(true, nap, (clock + 1 - napEnd) * 60);  // Entire revised day consists of a nap.
}

static void reporting_days(void) {
  now = midnight + 22 * 3600;
  interval(0, 8*60, 10*60);
  interval(1, 12*60, 15*60);
  interval(2, 18*60, 21*60);
  count = 3;
  totals[0] = 8*3600;
  check(true, 8*3600, 12*3600);  // Both bounds inclusive; a shorter morning sleep still wins.
  interval(1, 12*60, 15*60 + 1);
  totals[0] += 60;
  check(true, totals[0], (6*60 + 59)*60);  // A long afternoon sleep is primary.
  interval(3, 21*60 + 10, 21*60 + 52);
  count = 4;
  check(true, 42*60, 8*60);  // New reporting day before midnight.
  midnight += SECONDS_PER_DAY;
  now = midnight;
  check(true, 42*60, (2*60 + 8)*60);
  totals[1] = totals[0];
  totals[0] = 42*60;
  now += 60;
  check(true, 42*60, (2*60 + 9)*60);

  interval(0, -87, 4);
  interval(1, -40, -15);  // Nested container
  interval(2, 10, 58);
  count = 3;
  totals[0] = -1;  // No day metric. Use the union of actual sleep.
  now = midnight + 4*3600;
  check(true, 139*60, (4*60 - 58)*60);
}

static void archived_total(void) {
  now = midnight + 19 * 3600;
  totals[1] = 6 * 3600;
  interval(0, -(24+18)*60, -(24+12)*60);  // Visible, but belongs to another day.
  count = 1;
  check(true, 6*3600, -1);
  interval(0, -(24+1)*60, -(24-5)*60);  // An overnight session ending yesterday at 05:00.
  check(true, 6*3600, 38*3600);
  evicted = true;
  check(true, 6*3600, 38*3600);
}

int main(int argc, char **argv) {
  struct tm local = {.tm_year = 125, .tm_mon = 0, .tm_mday = 15, .tm_isdst = -1};
  midnight = mktime(&local);
  if (argc == 2 && strcmp(argv[1], "correction") == 0) {
    card_example(7*60 + 40, 13*60 + 30, 16*60 + 15, 17*60 + 30, 20*60 + 30);
    return 0;
  }
  if (argc == 2 && strcmp(argv[1], "archive") == 0) {
    archived_total();
    return 0;
  }
  if (argc == 2 && strcmp(argv[1], "boundaries") == 0) {
    reporting_days();
    return 0;
  }
  // 23:00 today, after sleeping 02:00-10:00 yesterday.
  now = midnight + 23 * 3600;
  interval(0, -22*60, -14*60);
  count = 1;
  if (argc == 2 && strcmp(argv[1], "restart") == 0) {
    memcpy(flash, entries[0], sizeof(entries[0]));
    flashKey = 225;
    flashSize = sizeof(entries[0]);
    evicted = true;
  }
  check(false, 8*3600, 37*3600);
  evicted = true;
  midnight += SECONDS_PER_DAY;
  now = midnight;
  check(true, 8*3600, 38*3600);
  now += 60;
  check(false, 8*3600, 38*3600 + 60);
  denied = true;
  check(true, -1, -1);
  denied = false;
  asleep = true;
  check(true, 8*3600, -1);
  asleep = false;
  evicted = false;
  now += 3600;
  entries[0][0] = now - 1800;
  entries[0][1] = now - 60;
  check(true, 1740, 60);
  int before = writes;
  entries[0][0] -= SECONDS_PER_DAY;
  entries[0][1] -= SECONDS_PER_DAY;
  check(true, 1740, 60);
  assert(writes == before);
}
