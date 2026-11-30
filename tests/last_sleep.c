// gcc -std=c99 -DPBL_HEALTH -Itests/stubs -Isrc/c tests/last_sleep.c src/c/last_sleep.c -o test_sleep
#include "last_sleep.h"
#include <assert.h>
#include <string.h>

static time_t midnight = 10 * SECONDS_PER_DAY, now;
static time_t start, end;
static bool denied, asleep, evicted;
static time_t flash[2];
static int writes;

time_t test_time(void) { return now; }
time_t time_start_of_today(void) { return midnight; }
unsigned health_service_peek_current_activities(void) { return asleep ? HealthActivitySleep : 0; }

HealthServiceAccessibilityMask health_service_any_activity_accessible(unsigned mask, time_t a, time_t b) {
  if (denied) return HealthServiceAccessibilityMaskNoPermission;
  return !evicted && start < b && end > a ? HealthServiceAccessibilityMaskAvailable :
                                           HealthServiceAccessibilityMaskNotAvailable;
}

void health_service_activities_iterate(unsigned mask, time_t a, time_t b, int direction,
                                     HealthActivityIteratorCB visit, void *ctx) {
  assert(mask == HealthActivitySleep && direction == HealthIterationDirectionPast);
  assert(start < b && end > a);
  visit(HealthActivitySleep, start, end, ctx);
}

int persist_read_data(int key, void *data, size_t size) {
  assert(key == 225 && size == sizeof(flash));
  memcpy(data, flash, size);
  return (int)size;
}

int persist_write_data(int key, const void *data, size_t size) {
  assert(key == 225 && size == sizeof(flash));
  memcpy(flash, data, size);
  writes++;
  return (int)size;
}

static void check(bool event, int slept, int awake) {
  LastSleep_refresh(event);
  LastSleepDurations d = LastSleep_getDurations();
  assert(d.sleptSeconds == slept && d.awakeSeconds == awake);
}

int main(int argc, char **argv) {
  // 23:00 today, after sleeping 02:00-10:00 yesterday (37 hours awake).
  now = midnight + 23 * 3600;
  end = midnight - 14 * 3600;
  start = end - 8 * 3600;
  if (argc == 2 && strcmp(argv[1], "restart") == 0) {
    // Previous version's flash record, no sessions left in Pebble Health.
    flash[0] = start;
    flash[1] = end;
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
