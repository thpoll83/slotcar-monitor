#include "storage.h"

#include <ArduinoJson.h>
#include <Preferences.h>

static const char* NS = "slotcar";
static const char* KEY = "cfg";

static void copyName(char* dst, size_t n, const char* src) {
  snprintf(dst, n, "%s", src ? src : "");
}

void storageLoad(Config& cfg) {
  configDefaults(cfg);
  Preferences prefs;
  if (!prefs.begin(NS, true)) return;
  String json = prefs.getString(KEY, "");
  prefs.end();
  if (json.isEmpty()) return;

  JsonDocument doc;
  if (deserializeJson(doc, json)) return;

  cfg.lang = doc["lang"] | cfg.lang;
  cfg.brightness = doc["bright"] | cfg.brightness;
  cfg.minLapMs = doc["minLap"] | cfg.minLapMs;
  cfg.showFuel = doc["fuel"] | false;
  copyName(cfg.wifiSsid, sizeof cfg.wifiSsid, doc["ssid"] | "");
  copyName(cfg.wifiPass, sizeof cfg.wifiPass, doc["pass"] | "");
  cfg.track = doc["track"] | 0;
  cfg.raceMode = doc["mode"] | uint8_t(MODE_LAPS);
  cfg.raceLaps = doc["laps"] | 20;
  cfg.raceMinutes = doc["minutes"] | 5;

  cfg.driverCount = 0;
  for (JsonVariant v : doc["drivers"].as<JsonArray>()) {
    if (cfg.driverCount >= MAX_DRIVERS) break;
    copyName(cfg.drivers[cfg.driverCount++].name, NAME_LEN + 1, v.as<const char*>());
  }
  cfg.trackCount = 0;
  for (JsonObject t : doc["tracks"].as<JsonArray>()) {
    if (cfg.trackCount >= MAX_TRACKS) break;
    Track& tr = cfg.tracks[cfg.trackCount++];
    copyName(tr.name, NAME_LEN + 1, t["name"] | "");
    tr.recordMs = t["rec"] | 0u;
    copyName(tr.recordBy, NAME_LEN + 1, t["by"] | "");
  }
  int s = 0;
  for (JsonVariant v : doc["slots"].as<JsonArray>()) {
    if (s >= MAX_SLOTS) break;
    cfg.slotDriver[s++] = int8_t(v.as<int>());
  }
  for (; s < MAX_SLOTS; s++) cfg.slotDriver[s] = -1;
  configSanitize(cfg);
}

void storageSave(const Config& cfg) {
  JsonDocument doc;
  doc["lang"] = cfg.lang;
  doc["bright"] = cfg.brightness;
  doc["minLap"] = cfg.minLapMs;
  doc["fuel"] = cfg.showFuel;
  doc["ssid"] = cfg.wifiSsid;
  doc["pass"] = cfg.wifiPass;
  doc["track"] = cfg.track;
  doc["mode"] = cfg.raceMode;
  doc["laps"] = cfg.raceLaps;
  doc["minutes"] = cfg.raceMinutes;
  JsonArray drivers = doc["drivers"].to<JsonArray>();
  for (int i = 0; i < cfg.driverCount; i++) drivers.add(cfg.drivers[i].name);
  JsonArray tracks = doc["tracks"].to<JsonArray>();
  for (int i = 0; i < cfg.trackCount; i++) {
    JsonObject t = tracks.add<JsonObject>();
    t["name"] = cfg.tracks[i].name;
    t["rec"] = cfg.tracks[i].recordMs;
    t["by"] = cfg.tracks[i].recordBy;
  }
  JsonArray slots = doc["slots"].to<JsonArray>();
  for (int s = 0; s < MAX_SLOTS; s++) slots.add(cfg.slotDriver[s]);

  String json;
  serializeJson(doc, json);
  Preferences prefs;
  if (!prefs.begin(NS, false)) return;
  prefs.putString(KEY, json);
  prefs.end();
}
