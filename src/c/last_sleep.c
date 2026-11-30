#include "last_sleep.h"

#ifdef PBL_HEALTH
#define LEGACY_SLEEP_KEY 225
#define SLEEP_SUMMARY_KEY 227
#define SLEEP_HISTORY_DAYS 7
#define HEALTH_DAY_CUTOFF (21 * 3600)

typedef struct {
  time_t day;   // Local midnight of the Pebble Health reporting day
  time_t wake;  // UTC timestamp, or zero if only the daily total is available
  int32_t seconds;
  bool regular;
} SleepSummary;

typedef struct {
  time_t after, through;  // Assign each interval by its end, even across midnight
  time_t lastEnd, regularEnd;
  int32_t seconds;
} DayIntervals;

static SleepSummary saved;
static time_t readingTime, nextHistoryCheck;
static bool permissionDenied, currentlyAsleep;

static time_t local_midnight(time_t timestamp) {
  struct tm date = *localtime(&timestamp);
  date.tm_hour = date.tm_min = date.tm_sec = 0;
  date.tm_isdst = -1;
  return mktime(&date);
}

static int minute_of_day(time_t timestamp) {
  struct tm *local = localtime(&timestamp);
  return local->tm_hour * 60 + local->tm_min;
}

// The public iterator folds Sleep and Nap into HealthActivitySleep. Mirror
// activity_algorithm_post_process_sleep_sessions() on each raw container,
// before grouping. Pebble's two local-time bounds are inclusive.
static bool is_regular_sleep(time_t start, time_t end) {
  if (end - start > 3 * 3600) return true;
  int from = minute_of_day(start), to = minute_of_day(end);
  return from < 12 * 60 || from > 21 * 60 || to < 12 * 60 || to > 21 * 60;
}

static bool record_interval(HealthActivity activity, time_t start, time_t end, void *context) {
  DayIntervals *intervals = context;
  if (activity != HealthActivitySleep || start <= 0 || end <= start ||
      end <= intervals->after || end > intervals->through ||
      (currentlyAsleep && end / 60 == readingTime / 60)) return true;

  if (end > intervals->regularEnd && is_regular_sleep(start, end)) intervals->regularEnd = end;
  // Forward iteration is sorted by start. Count overlapping minutes once if
  // the daily total is unavailable; exclude time awake between intervals.
  if (end > intervals->lastEnd) {
    time_t uncovered = start > intervals->lastEnd ? start : intervals->lastEnd;
    intervals->seconds += end - uncovered;
    intervals->lastEnd = end;
  }
  return true;
}

static void restore_summary(void) {
  if (persist_read_data(SLEEP_SUMMARY_KEY, &saved, sizeof(saved)) == (int)sizeof(saved) &&
      saved.day > 0 && saved.seconds > 0) return;
  saved = (SleepSummary){0};

  // Versions through 8.3 stored start/end. 8.4 added the duration.
  struct { time_t start, end; int32_t seconds; } old = {0};
  int bytes = persist_read_data(LEGACY_SLEEP_KEY, &old, sizeof(old));
  if (bytes != (int)(2 * sizeof(time_t)) && bytes != (int)sizeof(old)) return;
  if (old.start <= 0 || old.end <= old.start) return;
  int32_t seconds = bytes == (int)sizeof(old) ? old.seconds : (int32_t)(old.end - old.start);
  if (seconds <= 0) return;
  time_t day = local_midnight(old.end);
  if (old.end > day + HEALTH_DAY_CUTOFF) day = local_midnight(day + 36 * 3600);
  saved = (SleepSummary){day, old.end, seconds, is_regular_sleep(old.start, old.end)};
}

static SleepSummary read_day(time_t day, time_t previousDay, time_t until, bool today) {
  DayIntervals intervals = {.after = previousDay + HEALTH_DAY_CUTOFF,
                            .through = day + HEALTH_DAY_CUTOFF};
  if (intervals.through > readingTime) intervals.through = readingTime;
  HealthServiceAccessibilityMask access =
      health_service_any_activity_accessible(HealthActivitySleep, intervals.after, intervals.through);
  if (access & HealthServiceAccessibilityMaskAvailable) {
    health_service_activities_iterate(HealthActivitySleep, intervals.after, intervals.through,
                                     HealthIterationDirectionFuture, record_interval, &intervals);
  }

  // The on-watch Today and weekday bars use whole reporting-day totals.
  // Sub-day queries for past dates are prorated by the SDK.
  int32_t total = 0;
  if (day < until && (health_service_metric_accessible(HealthMetricSleepSeconds, day, until) &
                      HealthServiceAccessibilityMaskAvailable)) {
    total = today ? health_service_sum_today(HealthMetricSleepSeconds)
                  : health_service_sum(HealthMetricSleepSeconds, day, until);
  }
  bool haveSavedDay = saved.day == day && saved.wake <= readingTime;
  if (!intervals.lastEnd && total <= 0) return haveSavedDay ? saved : (SleepSummary){0};

  SleepSummary result = {.day = day, .seconds = total > 0 ? total : intervals.seconds};
  bool completeIntervals = intervals.lastEnd && intervals.seconds == result.seconds;
  if (intervals.regularEnd) {
    result.wake = intervals.regularEnd;
    result.regular = true;
  } else if (haveSavedDay && saved.regular && !(total > 0 && completeIntervals)) {
    // The SDK may already have evicted the main sleep while retaining a nap.
    result.wake = saved.wake;
    result.regular = true;
    if (total <= 0 && saved.seconds > result.seconds) result.seconds = saved.seconds;
  } else if (completeIntervals) {
    // A nap-only day still has a known wake if the intervals cover its total.
    result.wake = intervals.lastEnd;
  } else if (haveSavedDay && saved.seconds == result.seconds) {
    result.wake = saved.wake;
  }
  return result;
}

void LastSleep_refresh(bool historyChanged) {
  time_t now = time(NULL);
  if (!historyChanged && readingTime && now / 60 == readingTime / 60) return;
  if (!readingTime) restore_summary();
  if (now < readingTime) nextHistoryCheck = 0;
  readingTime = now;

  time_t today = time_start_of_today();
  HealthServiceAccessibilityMask access = health_service_any_activity_accessible(
      HealthActivitySleep, today < now ? today : now - 60, now);
  bool wasDenied = permissionDenied;
  permissionDenied = (access & HealthServiceAccessibilityMaskNoPermission) != 0;
  if (permissionDenied) return;
  bool wasAsleep = currentlyAsleep;
  currentlyAsleep = (health_service_peek_current_activities() & HealthActivitySleep) != 0;
  if (!historyChanged && !wasDenied && wasAsleep == currentlyAsleep && now < nextHistoryCheck) return;
  nextHistoryCheck = now + 15 * 60;

  // A completed late-evening sleep belongs to tomorrow's total. It can
  // already supply its own duration and wake before that total is posted.
  time_t day = today, until = now;
  int firstDay = 0;
  if (now > today + HEALTH_DAY_CUTOFF) {
    day = local_midnight(today + 36 * 3600);
    firstDay = -1;
  }
  for (int i = firstDay; i < SLEEP_HISTORY_DAYS; ++i) {
    time_t previousDay = local_midnight(day - 12 * 3600);
    SleepSummary result = read_day(day, previousDay, until, i == 0);
    if (result.seconds > 0) {
      if (result.day != saved.day || result.wake != saved.wake ||
          result.seconds != saved.seconds || result.regular != saved.regular) {
        saved = result;
        persist_write_data(SLEEP_SUMMARY_KEY, &saved, sizeof(saved));
      }
      break;
    }
    until = day < now ? day : now;
    day = previousDay;
  }
}

LastSleepDurations LastSleep_getDurations(void) {
  if (permissionDenied || saved.seconds <= 0 || saved.wake > readingTime ||
      (!saved.wake && saved.day > readingTime))
    return (LastSleepDurations){-1, -1};
  int32_t awake = saved.wake && !currentlyAsleep ? (int32_t)(readingTime - saved.wake) : -1;
  return (LastSleepDurations){saved.seconds, awake};
}
#endif
