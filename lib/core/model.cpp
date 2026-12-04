#include "model.h"

#include <string.h>

static void setName(char* dst, const char* src) {
  strncpy(dst, src, NAME_LEN);
  dst[NAME_LEN] = 0;
}

void configDefaults(Config& c) {
  memset(&c, 0, sizeof c);
  c.lang = LANG_DE;
  c.brightness = 100;
  c.minLapMs = 1500;
  c.showFuel = false;
  setName(c.drivers[0].name, "Papa");
  setName(c.drivers[1].name, "Mama");
  setName(c.drivers[2].name, "Kind 1");
  setName(c.drivers[3].name, "Kind 2");
  c.driverCount = 4;
  setName(c.tracks[0].name, "Wohnzimmer");
  c.trackCount = 1;
  for (int i = 0; i < MAX_SLOTS; i++) c.slotDriver[i] = i < 2 ? i : -1;
  c.track = 0;
  c.raceMode = MODE_LAPS;
  c.raceLaps = 20;
  c.raceMinutes = 5;
}

void configRemoveDriver(Config& c, int index) {
  if (index < 0 || index >= c.driverCount) return;
  for (int i = index; i < c.driverCount - 1; i++) c.drivers[i] = c.drivers[i + 1];
  c.driverCount--;
  for (int s = 0; s < MAX_SLOTS; s++) {
    if (c.slotDriver[s] == index) c.slotDriver[s] = -1;
    else if (c.slotDriver[s] > index) c.slotDriver[s]--;
  }
}

void configRemoveTrack(Config& c, int index) {
  if (index < 0 || index >= c.trackCount) return;
  for (int i = index; i < c.trackCount - 1; i++) c.tracks[i] = c.tracks[i + 1];
  c.trackCount--;
  if (c.track == index) c.track = 0;
  else if (c.track > index) c.track--;
}

void configSanitize(Config& c) {
  if (c.lang >= LANG_COUNT) c.lang = LANG_DE;
  if (c.brightness < 10) c.brightness = 10;
  if (c.brightness > 100) c.brightness = 100;
  if (c.minLapMs < 500) c.minLapMs = 500;
  if (c.minLapMs > 10000) c.minLapMs = 10000;
  if (c.driverCount > MAX_DRIVERS) c.driverCount = MAX_DRIVERS;
  if (c.trackCount > MAX_TRACKS) c.trackCount = MAX_TRACKS;
  for (int i = 0; i < MAX_DRIVERS; i++) c.drivers[i].name[NAME_LEN] = 0;
  for (int i = 0; i < MAX_TRACKS; i++) {
    c.tracks[i].name[NAME_LEN] = 0;
    c.tracks[i].recordBy[NAME_LEN] = 0;
  }
  c.wifiSsid[32] = 0;
  c.wifiPass[64] = 0;
  for (int s = 0; s < MAX_SLOTS; s++) {
    if (c.slotDriver[s] < -1 || c.slotDriver[s] >= c.driverCount) c.slotDriver[s] = -1;
    // One driver holds one controller.
    for (int k = 0; k < s; k++)
      if (c.slotDriver[s] >= 0 && c.slotDriver[k] == c.slotDriver[s]) c.slotDriver[s] = -1;
  }
  if (c.track >= c.trackCount) c.track = 0;
  if (c.raceMode != MODE_TIME) c.raceMode = MODE_LAPS;
  if (c.raceLaps < 1) c.raceLaps = 1;
  if (c.raceLaps > 999) c.raceLaps = 999;
  if (c.raceMinutes < 1) c.raceMinutes = 1;
  if (c.raceMinutes > 180) c.raceMinutes = 180;
}
