#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>

#define SECONDS_PER_DAY 86400
#define time(ptr) test_time()
time_t test_time(void);
time_t time_start_of_today(void);
typedef enum { HealthActivitySleep = 1 } HealthActivity;
typedef unsigned HealthServiceAccessibilityMask;
enum { HealthServiceAccessibilityMaskAvailable = 1, HealthServiceAccessibilityMaskNoPermission = 2,
       HealthServiceAccessibilityMaskNotAvailable = 8, HealthIterationDirectionPast = 0,
       HealthIterationDirectionFuture = 1, HealthMetricSleepSeconds = 3 };
typedef bool (*HealthActivityIteratorCB)(HealthActivity, time_t, time_t, void *);
HealthServiceAccessibilityMask health_service_any_activity_accessible(unsigned, time_t, time_t);
unsigned health_service_peek_current_activities(void);
HealthServiceAccessibilityMask health_service_metric_accessible(int, time_t, time_t);
int health_service_sum_today(int);
int health_service_sum(int, time_t, time_t);
void health_service_activities_iterate(unsigned, time_t, time_t, int, HealthActivityIteratorCB, void *);
int persist_read_data(int, void *, size_t);
int persist_write_data(int, const void *, size_t);

#define TRIG_MAX_ANGLE 65536
#define TRIG_MAX_RATIO 65536
int32_t sin_lookup(int32_t angle);
bool persist_exists(int key);
int32_t persist_read_int(int key);
int persist_write_int(int key, int32_t value);
typedef int GColor;
typedef struct { int x, y; } GPoint;
typedef struct { int x, y, w, h; } GRect;
#define GRect(x,y,w,h) ((GRect){x,y,w,h})
typedef struct { char pixels[25][26]; } GContext;
enum { GCornerNone = 0 };
void graphics_context_set_fill_color(GContext *ctx, GColor color);
void graphics_fill_rect(GContext *ctx, GRect rect, int radius, int corners);
