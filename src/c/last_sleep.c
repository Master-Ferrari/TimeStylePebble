#include "last_sleep.h"

#ifdef PBL_HEALTH
// Preserve the on-watch record written by TimeStyle Moon 8.1.
#define LAST_SLEEP_PERSIST_KEY 225
#define SLEEP_HISTORY_DAYS 7

typedef struct {
  time_t start;
  time_t end;
} SleepSession;

static SleepSession lastSleep;
static time_t readingTime, nextHistoryCheck;
static bool permissionDenied, currentlyAsleep;

static bool record_session(HealthActivity activity, time_t start, time_t end,
                           void *context) {
  if (activity != HealthActivitySleep || start <= 0 || end <= start ||
      end > readingTime || (currentlyAsleep && end / 60 == readingTime / 60)) {
    return true;
  }
  *(SleepSession *)context = (SleepSession){start, end};
  return false;
}

void LastSleep_refresh(bool historyChanged) {
  time_t now = time(NULL);
  if (!historyChanged && readingTime && now / 60 == readingTime / 60) return;
  if (!readingTime) {
    persist_read_data(LAST_SLEEP_PERSIST_KEY, &lastSleep, sizeof(lastSleep));
  }
  if (now < readingTime) nextHistoryCheck = 0;
  readingTime = now;

  time_t midnight = time_start_of_today();
  time_t end = now;
  time_t start = end == midnight ? midnight - SECONDS_PER_DAY : midnight;
  HealthServiceAccessibilityMask access =
      health_service_any_activity_accessible(HealthActivitySleep, start, end);
  bool wasDenied = permissionDenied;
  permissionDenied = (access & HealthServiceAccessibilityMaskNoPermission) != 0;
  if (permissionDenied) return;

  bool wasAsleep = currentlyAsleep;
  currentlyAsleep = (health_service_peek_current_activities() & HealthActivitySleep) != 0;
  if (!historyChanged && !wasDenied && wasAsleep == currentlyAsleep && now < nextHistoryCheck) return;
  nextHistoryCheck = now + 15 * 60;

  // Some firmware exposes only a short session history. Check earlier
  // windows even when today's window is empty or unsupported. The iterator
  // returns both original endpoints for a session spanning a window edge.
  for (int day = 0; day < SLEEP_HISTORY_DAYS; day++) {
    if (day > 0) {
      end = start;
      if (lastSleep.end > 0 && end < lastSleep.end && lastSleep.end <= now) break;
      start = end - SECONDS_PER_DAY;
      access = health_service_any_activity_accessible(HealthActivitySleep, start, end);
    }
    if (access & HealthServiceAccessibilityMaskNoPermission) {
      permissionDenied = true;
      return;
    }
    if (!(access & HealthServiceAccessibilityMaskAvailable)) continue;
    SleepSession found = {0};
    health_service_activities_iterate(HealthActivitySleep, start, end,
                                     HealthIterationDirectionPast, record_session, &found);
    if (!found.end) continue;
    if (found.end > lastSleep.end || lastSleep.end > now ||
        (found.end == lastSleep.end && found.start != lastSleep.start)) {
      lastSleep = found;
      persist_write_data(LAST_SLEEP_PERSIST_KEY, &lastSleep, sizeof(lastSleep));
    }
    break;
  }
}

LastSleepDurations LastSleep_getDurations(void) {
  if (permissionDenied || lastSleep.start <= 0 || lastSleep.end <= lastSleep.start ||
      lastSleep.end > readingTime) {
    return (LastSleepDurations){-1, -1};
  }
  return (LastSleepDurations){lastSleep.end - lastSleep.start,
                             currentlyAsleep ? -1 : (int32_t)(readingTime - lastSleep.end)};
}
#endif
