#include "last_sleep.h"

#ifdef PBL_HEALTH
#define LAST_SLEEP_PERSIST_KEY 225
#define SLEEP_HISTORY_DAYS 7
// Pebble's Android SleepSessionGrouper joins containers up to an hour apart.
#define MAX_SLEEP_GAP (60 * 60)

typedef struct {
  time_t start;
  time_t end;
  int32_t seconds;
} SleepSession;

typedef struct {
  SleepSession previous;
  SleepSession latest;
} SleepHistory;

static SleepSession lastSleep;
static time_t readingTime, nextHistoryCheck;
static bool permissionDenied, currentlyAsleep;

static bool record_session(HealthActivity activity, time_t start, time_t end,
                           void *context) {
  if (activity != HealthActivitySleep || start <= 0 || end <= start ||
      end > readingTime || (currentlyAsleep && end / 60 == readingTime / 60)) {
    return true;
  }
  SleepHistory *history = context;
  SleepSession *session = &history->latest;
  if (!session->end || (start > session->end && start - session->end > MAX_SLEEP_GAP)) {
    history->previous = *session;
    *session = (SleepSession){start, end, end - start};
  } else if (end > session->end) {
    // Count the union of actual sleep, excluding awake gaps and avoiding
    // duplicate minutes in overlapping/cross-midnight records.
    time_t uncovered = start > session->end ? start : session->end;
    session->seconds += end - uncovered;
    session->end = end;
  }
  return true;
}

static void read_window(time_t start, time_t end, SleepHistory *history) {
  if (end <= start) return;
  HealthServiceAccessibilityMask access =
      health_service_any_activity_accessible(HealthActivitySleep, start, end);
  if (access & HealthServiceAccessibilityMaskNoPermission) {
    permissionDenied = true;
  } else if (access & HealthServiceAccessibilityMaskAvailable) {
    health_service_activities_iterate(HealthActivitySleep, start, end,
                                     HealthIterationDirectionFuture, record_session, history);
  }
}

static SleepSession select_session(const SleepHistory *history, time_t midnight) {
  SleepSession latest = history->latest;
  SleepSession previous = history->previous;
  if (!previous.end && lastSleep.end > 0 && latest.start > lastSleep.end &&
      latest.start - lastSleep.end > MAX_SLEEP_GAP) {
    previous = lastSleep;
  }
  // PebbleOS closes its sleep-total window at 21:00. Within the same
  // reporting day, if the entire total is already accounted for by the
  // preceding sleep, a later separate interval is still unconfirmed.
  if (previous.end > midnight && latest.end < midnight + 21 * 3600 &&
      (health_service_metric_accessible(HealthMetricSleepSeconds, midnight, readingTime) &
       HealthServiceAccessibilityMaskAvailable) &&
      health_service_sum_today(HealthMetricSleepSeconds) == previous.seconds) {
    return previous;
  }
  return latest;
}

void LastSleep_refresh(bool historyChanged) {
  time_t now = time(NULL);
  if (!historyChanged && readingTime && now / 60 == readingTime / 60) return;
  if (!readingTime) {
    int bytes = persist_read_data(LAST_SLEEP_PERSIST_KEY, &lastSleep, sizeof(lastSleep));
    if (bytes == (int)(2 * sizeof(time_t)) && lastSleep.start > 0 && lastSleep.end > lastSleep.start) {
      // Versions 8.1–8.3 persisted a single interval with no separate duration.
      lastSleep.seconds = lastSleep.end - lastSleep.start;
    } else if (bytes != (int)sizeof(lastSleep)) {
      lastSleep = (SleepSession){0};
    }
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

  SleepHistory history = {0};
  time_t oldest = midnight - (SLEEP_HISTORY_DAYS - 1) * SECONDS_PER_DAY;
  read_window(oldest, now, &history);
  if (!history.latest.end && !permissionDenied) {
    // Some versions expose individual days but reject the wider query.
    for (time_t day = oldest; day < now && !permissionDenied; day += SECONDS_PER_DAY) {
      time_t until = day + SECONDS_PER_DAY;
      read_window(day, until < now ? until : now, &history);
    }
  }
  if (permissionDenied || !history.latest.end) return;

  SleepSession found = select_session(&history, midnight);
  // A fresh record today can correct a later provisional wake time today.
  // Older history alone must not roll back a saved session that aged out.
  if (found.end < lastSleep.end && lastSleep.end <= now && found.end < midnight) return;
  if (found.start != lastSleep.start || found.end != lastSleep.end ||
      found.seconds != lastSleep.seconds) {
    lastSleep = found;
    persist_write_data(LAST_SLEEP_PERSIST_KEY, &lastSleep, sizeof(lastSleep));
  }
}

LastSleepDurations LastSleep_getDurations(void) {
  if (permissionDenied || lastSleep.start <= 0 || lastSleep.seconds <= 0 ||
      lastSleep.end <= lastSleep.start || lastSleep.end > readingTime) {
    return (LastSleepDurations){-1, -1};
  }
  return (LastSleepDurations){lastSleep.seconds,
                             currentlyAsleep ? -1 : (int32_t)(readingTime - lastSleep.end)};
}
#endif
