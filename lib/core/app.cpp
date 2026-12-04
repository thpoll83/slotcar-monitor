#include "app.h"

#include <stdio.h>
#include <string.h>

#include "fmt.h"

App app;

static void onCuMessage(const cu::Message& m, void*) {
  if (m.type == cu::MsgType::Status) app.race.onStatus(m.status, app.nowMs);
  if (m.type == cu::MsgType::Timer) app.race.onTimer(m.timer, app.nowMs);
}

void appInit(Platform* platform, CuLink::WriteFn cuWrite) {
  app.platform = platform;
  app.sessionActive = false;
  app.recordBroken = false;
  app.dirty = false;
  app.nowMs = 0;
  configSanitize(app.cfg);
  i18nSetLang(app.cfg.lang);
  app.link.begin(cuWrite, onCuMessage, nullptr);
}

void appSave() {
  configSanitize(app.cfg);
  if (app.platform) app.platform->saveConfig(app.cfg);
  app.dirty = false;
}

const char* appSlotName(int slot) {
  if (slot < 0 || slot >= MAX_SLOTS) return "";
  int d = app.cfg.slotDriver[slot];
  if (d < 0 || d >= app.cfg.driverCount) return "";
  return app.cfg.drivers[d].name;
}

bool appStartSession(RaceMode mode) {
  uint8_t mask = 0;
  for (int s = 0; s < MAX_SLOTS; s++) {
    if (appSlotName(s)[0]) mask |= uint8_t(1 << s);
  }
  if (!mask || app.cfg.trackCount == 0) return false;
  app.sessionMode = mode;
  app.sessionTrack = app.cfg.track;
  app.recordBroken = false;
  app.sessionActive = true;
  app.race.configure(mode, app.cfg.raceLaps, uint32_t(app.cfg.raceMinutes) * 60000u, mask,
                     app.cfg.minLapMs);
  app.race.start(app.nowMs);
  return true;
}

void appEndSession() {
  app.race.stop();
  app.sessionActive = false;
  if (app.dirty) appSave();
}

static void checkRecord() {
  if (!app.sessionActive || app.sessionTrack >= app.cfg.trackCount) return;
  int car;
  uint32_t best = app.race.bestLapMs(&car);
  if (!best) return;
  Track& t = app.cfg.tracks[app.sessionTrack];
  if (t.recordMs != 0 && best >= t.recordMs) return;
  t.recordMs = best;
  strncpy(t.recordBy, appSlotName(car), NAME_LEN);
  t.recordBy[NAME_LEN] = 0;
  app.recordBroken = true;
  app.dirty = true;
}

void appLoop(uint32_t nowMs) {
  app.nowMs = nowMs;
  app.link.loop(nowMs);
  app.race.tick(nowMs);
  if (app.race.takeTimerReset()) app.link.resetTimer();
  if (app.race.takeStartPress()) app.link.press(cu::BTN_START);

  static uint32_t seenRev = 0;
  static Phase seenPhase = Phase::Idle;
  if (app.race.revision() != seenRev) {
    seenRev = app.race.revision();
    checkRecord();
    Phase p = app.race.phase();
    // Write flash once per race, not once per lap.
    if (p != seenPhase && p == Phase::Finished && app.dirty) appSave();
    seenPhase = p;
  }
}

static const char* phaseName(Phase p) {
  switch (p) {
    case Phase::Idle: return "idle";
    case Phase::Arming: return "arming";
    case Phase::Countdown: return "countdown";
    case Phase::FalseStart: return "falsestart";
    case Phase::Running: return "running";
    case Phase::Paused: return "paused";
    case Phase::Finishing: return "finishing";
    case Phase::Finished: return "finished";
  }
  return "";
}

size_t appStateJson(char* out, size_t n) {
  const RaceEngine& r = app.race;
  char esc[64];
  size_t o = 0;
#define APPEND(...)                                             \
  do {                                                          \
    if (o < n) o += size_t(snprintf(out + o, n - o, __VA_ARGS__)); \
    if (o >= n) o = n - 1;                                      \
  } while (0)

  const char* mode = app.sessionMode == MODE_PRACTICE ? "practice"
                     : app.sessionMode == MODE_LAPS ? "laps" : "time";
  APPEND("{\"lang\":\"%s\",\"cu\":%s,\"active\":%s,\"phase\":\"%s\",\"mode\":\"%s\"",
         i18nLang() == LANG_EN ? "en" : "de", app.link.connected(app.nowMs) ? "true" : "false",
         app.sessionActive ? "true" : "false", phaseName(r.phase()), mode);
  APPEND(",\"lights\":%u,\"elapsed\":%lu,\"lapTarget\":%u,\"timeLimit\":%lu,\"leaderLaps\":%u",
         unsigned(r.lights()), (unsigned long)r.elapsedMs(app.nowMs), unsigned(r.lapTarget()),
         (unsigned long)r.timeLimitMs(), unsigned(r.leaderLaps()));
  APPEND(",\"fuel\":%s,\"newRecord\":%s", (app.cfg.showFuel && r.fuelMode()) ? "true" : "false",
         app.recordBroken ? "true" : "false");

  uint8_t trackIdx = app.sessionActive ? app.sessionTrack : app.cfg.track;
  if (trackIdx < app.cfg.trackCount) {
    const Track& t = app.cfg.tracks[trackIdx];
    jsonEscape(esc, sizeof esc, t.name);
    APPEND(",\"track\":\"%s\",\"record\":%lu", esc, (unsigned long)t.recordMs);
    jsonEscape(esc, sizeof esc, t.recordBy);
    APPEND(",\"recordBy\":\"%s\"", esc);
  }

  int bestCar;
  uint32_t best = r.bestLapMs(&bestCar);
  APPEND(",\"bestLap\":%lu,\"bestCar\":%d,\"cars\":[", (unsigned long)best, bestCar);
  uint8_t order[MAX_SLOTS];
  int count = app.sessionActive ? r.ranking(order) : 0;
  for (int i = 0; i < count; i++) {
    int s = order[i];
    const CarState& c = r.car(s);
    uint32_t gapMs = 0;
    int gapLaps = r.gapToLeader(s, &gapMs);
    jsonEscape(esc, sizeof esc, appSlotName(s));
    APPEND("%s{\"slot\":%d,\"name\":\"%s\",\"pos\":%u,\"laps\":%u,\"last\":%lu,\"best\":%lu,"
           "\"gapMs\":%lu,\"gapLaps\":%d,\"fuel\":%u,\"pits\":%u,\"inPit\":%s,\"finished\":%s}",
           i ? "," : "", s + 1, esc, unsigned(c.pos), unsigned(c.laps), (unsigned long)c.lastMs,
           (unsigned long)c.bestMs, (unsigned long)gapMs, gapLaps, unsigned(c.fuel),
           unsigned(c.pits), c.inPit ? "true" : "false", c.finished ? "true" : "false");
  }
  APPEND("],\"tracks\":[");
  for (int i = 0; i < app.cfg.trackCount; i++) {
    const Track& t = app.cfg.tracks[i];
    jsonEscape(esc, sizeof esc, t.name);
    APPEND("%s{\"name\":\"%s\",\"record\":%lu", i ? "," : "", esc, (unsigned long)t.recordMs);
    jsonEscape(esc, sizeof esc, t.recordBy);
    APPEND(",\"by\":\"%s\"}", esc);
  }
  APPEND("]}");
#undef APPEND
  return o;
}
