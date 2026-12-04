// Persistent data: drivers, tracks, records and settings.
#pragma once
#include <stdint.h>

static const int MAX_DRIVERS = 12;
static const int MAX_TRACKS = 8;
static const int MAX_SLOTS = 6;   // hand controllers 1..6
static const int NAME_LEN = 14;   // characters, without terminator

enum Lang : uint8_t { LANG_DE = 0, LANG_EN = 1, LANG_KO = 2, LANG_COUNT };
enum RaceMode : uint8_t { MODE_PRACTICE = 0, MODE_LAPS = 1, MODE_TIME = 2 };

struct Driver {
  char name[NAME_LEN + 1];
};

struct Track {
  char name[NAME_LEN + 1];
  uint32_t recordMs;               // 0 = no record yet
  char recordBy[NAME_LEN + 1];
};

struct Config {
  uint8_t lang;
  uint8_t brightness;              // 10..100 %
  uint16_t minLapMs;               // crossings faster than this are ignored
  bool showFuel;

  char wifiSsid[33];
  char wifiPass[65];

  Driver drivers[MAX_DRIVERS];
  uint8_t driverCount;
  Track tracks[MAX_TRACKS];
  uint8_t trackCount;

  // Last race setup, kept so that a race starts with few taps.
  int8_t slotDriver[MAX_SLOTS];    // driver index per controller, -1 = unused
  uint8_t track;
  uint8_t raceMode;                // MODE_LAPS or MODE_TIME
  uint16_t raceLaps;
  uint16_t raceMinutes;
};

void configDefaults(Config& c);
// Removes entries and repairs the indexes that point at them.
void configRemoveDriver(Config& c, int index);
void configRemoveTrack(Config& c, int index);
// Clamps every field to its valid range (after loading from flash).
void configSanitize(Config& c);
