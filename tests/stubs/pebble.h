#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>

#define SECONDS_PER_DAY 86400
#define time(ptr) test_time()
time_t test_time(void);
time_t time_start_of_today(void);
typedef enum { HealthActivitySleep = 1 } HealthActivity;
typedef unsigned HealthServiceAccessibilityMask;
enum { HealthServiceAccessibilityMaskAvailable = 1, HealthServiceAccessibilityMaskNoPermission = 2,
       HealthServiceAccessibilityMaskNotAvailable = 8, HealthIterationDirectionPast = 0 };
typedef bool (*HealthActivityIteratorCB)(HealthActivity, time_t, time_t, void *);
HealthServiceAccessibilityMask health_service_any_activity_accessible(unsigned, time_t, time_t);
unsigned health_service_peek_current_activities(void);
void health_service_activities_iterate(unsigned, time_t, time_t, int, HealthActivityIteratorCB, void *);
int persist_read_data(int, void *, size_t);
int persist_write_data(int, const void *, size_t);
