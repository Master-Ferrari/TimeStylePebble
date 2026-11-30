// gcc -std=c99 -DPBL_HEALTH -Itests/stubs -Isrc/c tests/last_sleep.c src/c/last_sleep.c -o test_sleep
#include "last_sleep.h"
#include <assert.h>
#include <string.h>

static time_t midnight = 10 * SECONDS_PER_DAY, now;
static time_t start, end;
static bool denied, asleep, evicted;
static unsigned char flash[32];
static size_t flashSize;
static int writes;
static time_t entries[6][2];
static int count, dailyTotal;
static bool oneDayQueriesOnly;

time_t test_time(void) { return now; }
time_t time_start_of_today(void) { return midnight; }
unsigned health_service_peek_current_activities(void) { return asleep ? HealthActivitySleep : 0; }

HealthServiceAccessibilityMask health_service_any_activity_accessible(unsigned mask, time_t a, time_t b) {
  if (denied) return HealthServiceAccessibilityMaskNoPermission;
  if (evicted || (oneDayQueriesOnly && b-a > SECONDS_PER_DAY)) return HealthServiceAccessibilityMaskNotAvailable;
  if (!count && start < b && end > a) return HealthServiceAccessibilityMaskAvailable;
  for (int i = 0; i < count; ++i) {
    if (entries[i][0] < b && entries[i][1] > a) return HealthServiceAccessibilityMaskAvailable;
  }
  return HealthServiceAccessibilityMaskNotAvailable;
}

HealthServiceAccessibilityMask health_service_metric_accessible(int metric, time_t a, time_t b) {
  assert(metric == HealthMetricSleepSeconds && a == midnight && b == now);
  return dailyTotal > 0 ? HealthServiceAccessibilityMaskAvailable : HealthServiceAccessibilityMaskNotAvailable;
}

int health_service_sum_today(int metric) {
  assert(metric == HealthMetricSleepSeconds);
  return dailyTotal;
}

void health_service_activities_iterate(unsigned mask, time_t a, time_t b, int direction,
                                     HealthActivityIteratorCB visit, void *ctx) {
  assert(mask == HealthActivitySleep && direction == HealthIterationDirectionFuture);
  if (!count) {
    assert(start < b && end > a);
    visit(HealthActivitySleep, start, end, ctx);
    return;
  }
  for (int i = 0; i < count; ++i) {
    if (entries[i][0] < b && entries[i][1] > a &&
        !visit(HealthActivitySleep, entries[i][0], entries[i][1], ctx)) break;
  }
}

int persist_read_data(int key, void *data, size_t size) {
  assert(key == 225 && size >= flashSize);
  memcpy(data, flash, flashSize);
  return (int)flashSize;
}

int persist_write_data(int key, const void *data, size_t size) {
  assert(key == 225 && size <= sizeof(flash));
  memcpy(flash, data, size);
  flashSize = size;
  writes++;
  return (int)size;
}

static void check(bool event, int slept, int awake) {
  LastSleep_refresh(event);
  LastSleepDurations d = LastSleep_getDurations();
  assert(d.sleptSeconds == slept && d.awakeSeconds == awake);
}

static void interval(int i, int startMinute, int endMinute) {
  entries[i][0] = midnight + startMinute * 60;
  entries[i][1] = midnight + endMinute * 60;
}

static void corrected_sleep(void) {
  now = midnight + (19*60 + 55) * 60;
  interval(0, 6*60+15, 10*60);
  interval(1, 8*60, 9*60);  // overlapping record contributes no extra minutes
  interval(2, 10*60+12, 13*60+45);
  interval(3, 17*60+49, 18*60+52);
  count = 4;
  int mainSleep = (7*60+18)*60, awake = (6*60+10)*60;
  // Cache a provisional interval, then let Health remove it.
  check(true, 63*60, 63*60);
  count = 3;
  check(true, mainSleep, awake);
  // If the raw record remains, compare it with the total for today.
  count = 4;
  dailyTotal = mainSleep;
  check(true, mainSleep, awake);
  dailyTotal += 63*60;
  check(true, 63*60, 63*60);  // a confirmed nap must still win
  // Query fallback across midnight: a repeated interval and a waking
  // gap must not inflate the duration of the latest group.
  interval(0, -87, 4);
  interval(1, 10, 58);
  count = 2;
  oneDayQueriesOnly = true;
  dailyTotal = 139*60;
  check(true, 139*60, now - (midnight + 58*60));
}

int main(int argc, char **argv) {
  if (argc == 2 && strcmp(argv[1], "correction") == 0) {
    corrected_sleep();
    return 0;
  }
  // 23:00 today, after sleeping 02:00-10:00 yesterday (37 hours awake).
  now = midnight + 23 * 3600;
  end = midnight - 14 * 3600;
  start = end - 8 * 3600;
  if (argc == 2 && strcmp(argv[1], "restart") == 0) {
    // Previous version's flash record, no sessions left in Pebble Health.
    time_t legacy[] = {start, end};
    memcpy(flash, legacy, sizeof(legacy));
    flashSize = sizeof(legacy);
    evicted = true;
  }
  check(false, 8 * 3600, 37 * 3600);
  evicted = true;
  midnight += SECONDS_PER_DAY;
  now = midnight;
  check(true, 8 * 3600, 38 * 3600);
  now += 60;
  check(false, 8 * 3600, 38 * 3600 + 60);
  denied = true;
  check(true, -1, -1);
  denied = false;
  asleep = true;
  check(true, 8 * 3600, -1);
  asleep = false;
  evicted = false;
  now += 3600;
  start = now - 1800;
  end = now - 60;
  check(true, 1740, 60);
  int before = writes;
  start -= 24 * 3600;
  end -= 24 * 3600;
  check(true, 1740, 60);
  assert(writes == before);
}
