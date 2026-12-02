#include "moon.h"

#define MOON_LOCATION_KEY 226
#define RADIUS 11
#define DIAMETER (2 * RADIUS + 1)
#define RIM_WIDTH 2

typedef struct { float x, y, z; } Vector;
typedef struct { int x, y, z; } Light;

static int32_t location = -1;
static bool locationLoaded;
static time_t rasterMinute = -1;
static uint32_t rows[DIAMETER];

// Tenths of degrees: (latitude + 90) in the upper bits, (longitude + 180)
// in the lower twelve. (0, 0) is a valid geographic position.
static bool valid_location(int32_t packed) {
  return packed >= 0 && (packed >> 12) <= 1800 && (packed & 4095) <= 3600;
}

static void load_location(void) {
  if (locationLoaded) return;
  locationLoaded = true;
  if (persist_exists(MOON_LOCATION_KEY)) {
    int32_t stored = persist_read_int(MOON_LOCATION_KEY);
    if (valid_location(stored)) location = stored;
  }
}

bool Moon_setLocation(int32_t packed) {
  load_location();
  if (!valid_location(packed) || location == packed) return false;
  location = packed;
  persist_write_int(MOON_LOCATION_KEY, packed);
  rasterMinute = -1;
  return true;
}

static float sine(float degrees) {
  return sin_lookup((int32_t)(degrees * (TRIG_MAX_ANGLE / 360.0f))) / (float)TRIG_MAX_RATIO;
}

static float cosine(float degrees) { return sine(degrees + 90.0f); }

static Vector equatorial(float lon, float lat) {
  // Rotate an ecliptic unit vector by the obliquity of the Earth (23.44 deg).
  float x = cosine(lat) * cosine(lon), y = cosine(lat) * sine(lon), z = sine(lat);
  return (Vector){x, 0.917482f * y - 0.397777f * z, 0.397777f * y + 0.917482f * z};
}

static Vector cross(Vector a, Vector b) {
  return (Vector){a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x};
}

static float dot(Vector a, Vector b) { return a.x*b.x + a.y*b.y + a.z*b.z; }

static unsigned integer_sqrt(unsigned n) {
  unsigned root = 0;
  for (unsigned bit = 1u << 20; bit; bit >>= 2) {
    if (n >= root + bit) {
      n -= root + bit;
      root = (root >> 1) + bit;
    } else {
      root >>= 1;
    }
  }
  return root;
}

// The low-order Sun/Moon ephemeris used by our bundled SunCalc. Project
// sunlight into a sky view whose top points to the observer's zenith.
static Light moon_light(time_t utc, int32_t packed) {
  int32_t seconds = utc - 946728000;  // J2000.0, 2000-01-01 12:00 UTC
  float day = seconds / 86400.0f;
  float anomaly = 357.5291f + 0.98560028f * day;
  Vector sun = equatorial(anomaly + 282.9372f + 1.9148f*sine(anomaly)
                          + 0.0200f*sine(2*anomaly) + 0.0003f*sine(3*anomaly), 0);
  Vector moon = equatorial(218.316f + 13.176396f*day + 6.289f*sine(134.963f + 13.064993f*day),
                           5.128f*sine(93.272f + 13.229350f*day));
  Vector zenith = {0, 0, 1};  // celestial north up until the first position fix
  if (valid_location(packed)) {
    float lat = (packed >> 12) * 0.1f - 90;
    float lon = (packed & 4095) * 0.1f - 180;
    float sidereal = 280.16f + 0.9856235f*day + (seconds % 86400) / 240.0f + lon;
    zenith = (Vector){cosine(lat)*cosine(sidereal), cosine(lat)*sine(sidereal), sine(lat)};
  }
  Vector right = cross(moon, zenith);
  unsigned length = integer_sqrt((unsigned)(dot(right, right) * 1048576));
  if (length < 2) {  // at the zenith/nadir the vertical on the disk is undefined
    right = cross(moon, (Vector){0, 0, 1});
    length = integer_sqrt((unsigned)(dot(right, right) * 1048576));
  }
  Vector down = cross(moon, right);
  float scale = 1048576.0f / length;
  return (Light){(int)(dot(sun, right)*scale), (int)(dot(sun, down)*scale),
                 (int)((0.00257f - dot(sun, moon))*1024)};
}

// The rim lies between concentric radii of 11.5 and 9.5 pixels.
// Only pixels inside the smaller circle depend on the light direction.
static void rasterize(Light light) {
  static const uint8_t width[RADIUS + 1] = {11, 11, 11, 11, 10, 10, 9, 9, 8, 7, 5, 3};
  const int inner_diameter = DIAMETER - 2 * RIM_WIDTH;
  for (int y = -RADIUS; y <= RADIUS; ++y) {
    int dy = y < 0 ? -y : y, edge = width[dy];
    uint32_t row = 0;
    for (int x = -edge; x <= edge; ++x) {
      int distance_sq4 = 4 * (x*x + y*y);
      if (distance_sq4 <= inner_diameter * inner_diameter) {
        int z = integer_sqrt((DIAMETER * DIAMETER - distance_sq4) * 16);
        if (8*(x*light.x + y*light.y) + z*light.z <= 0) continue;
      }
      row |= 1u << (x + RADIUS);
    }
    rows[y + RADIUS] = row;
  }
}

void Moon_update(time_t now) {
  load_location();
  if (rasterMinute != now / 60) {
    rasterize(moon_light(now, location));
    rasterMinute = now / 60;
  }
}

void Moon_draw(GContext *ctx, GPoint center, GColor color) {
  graphics_context_set_fill_color(ctx, color);
  for (int y = 0; y < DIAMETER; ++y) {
    uint32_t bits = rows[y];
    int x = center.x - RADIUS;
    while (bits) {
      while (!(bits & 1)) { ++x; bits >>= 1; }
      int start = x;
      while (bits & 1) { ++x; bits >>= 1; }
      graphics_fill_rect(ctx, GRect(start, center.y + y - RADIUS, x - start, 1), 0, GCornerNone);
    }
  }
}
