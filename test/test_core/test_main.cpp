// Host tests for the protocol and race logic:  pio test -e native
#include <string.h>
#include <unity.h>

#include "cu_link.h"
#include "cu_protocol.h"
#include "fmt.h"
#include "model.h"
#include "race_engine.h"

void setUp() {}
void tearDown() {}

// Builds frames the way the CU does, so the parser is tested against the
// documented layout and not against itself.
static size_t timerFrame(char* out, int car, uint32_t ts, int sector = 1) {
  size_t n = 0;
  out[n++] = '?';
  out[n++] = char('0' + car + 1);
  static const int shifts[8] = {24, 28, 16, 20, 8, 12, 0, 4};
  for (int s : shifts) out[n++] = char('0' + ((ts >> s) & 0xF));
  out[n++] = char('0' + sector);
  out[n] = char('0' + cu::checksum(out + 1, n - 1));
  return n + 1;
}

static size_t statusFrame(char* out, uint8_t start, uint8_t mode = 0, uint8_t pit = 0,
                          uint8_t fuel = 15, bool longForm = false) {
  size_t n = 0;
  out[n++] = '?';
  out[n++] = ':';
  for (int i = 0; i < 8; i++) out[n++] = char('0' + fuel);
  out[n++] = char('0' + start);
  out[n++] = char('0' + mode);
  out[n++] = char('0' + (pit & 0xF));
  out[n++] = char('0' + (pit >> 4));
  out[n++] = '6';
  if (longForm) {
    out[n++] = '0';
    out[n++] = '1';
  }
  out[n] = char('0' + cu::checksum(out + 1, n - 1));
  return n + 1;
}

static cu::Status st(uint8_t start, uint8_t pit = 0) {
  cu::Status s;
  memset(&s, 0, sizeof s);
  s.start = start;
  s.pitMask = pit;
  return s;
}
static cu::Timer tm(uint8_t car, uint32_t ts) { return cu::Timer{car, ts, 1}; }

static void test_builders() {
  char b[16];
  size_t n = cu::buildPoll(b);
  TEST_ASSERT_EQUAL_STRING_LEN("\"?$", b, n);
  n = cu::buildPress(b, cu::BTN_START);
  TEST_ASSERT_EQUAL_STRING_LEN("\"T22$", b, n);   // carreralib: pack("cYC", b"T", 2) == b"T22"
  n = cu::buildResetTimer(b);
  TEST_ASSERT_EQUAL_STRING_LEN("\"=101$", b, n);  // pack("cYYC", b"=", 1, 0) == b"=101"
  // setspeed(address=2, value=5): pack("cBYYC", b"J", 0|2<<5, 5, 2) -> "J0452;"
  n = cu::buildSetWord(b, 0, 2, 5, 2);
  TEST_ASSERT_EQUAL_STRING_LEN("\"J0452;$", b, n);
}

static void test_parse_timer() {
  char f[32];
  size_t n = timerFrame(f, 2, 0x12345678u);
  cu::Message m = cu::parse(f, n);
  TEST_ASSERT_TRUE(m.type == cu::MsgType::Timer);
  TEST_ASSERT_EQUAL_UINT8(2, m.timer.car);
  TEST_ASSERT_EQUAL_HEX32(0x12345678u, m.timer.timestamp);
  TEST_ASSERT_EQUAL_UINT8(1, m.timer.sector);
  f[4] ^= 1;  // corrupt one nibble
  TEST_ASSERT_TRUE(cu::parse(f, n).type == cu::MsgType::Bad);
}

static void test_parse_status() {
  char f[32];
  size_t n = statusFrame(f, 3, cu::MODE_FUEL | cu::MODE_PIT_LANE, 0x21, 9);
  TEST_ASSERT_EQUAL(16, n);
  cu::Message m = cu::parse(f, n);
  TEST_ASSERT_TRUE(m.type == cu::MsgType::Status);
  TEST_ASSERT_EQUAL_UINT8(3, m.status.start);
  TEST_ASSERT_EQUAL_UINT8(5, m.status.mode);
  TEST_ASSERT_EQUAL_HEX8(0x21, m.status.pitMask);
  TEST_ASSERT_EQUAL_UINT8(9, m.status.fuel[5]);
  TEST_ASSERT_EQUAL_UINT8(6, m.status.display);
  n = statusFrame(f, 1, 0, 0, 15, true);  // newer firmware: two extra bytes
  TEST_ASSERT_EQUAL(18, n);
  m = cu::parse(f, n);
  TEST_ASSERT_TRUE(m.type == cu::MsgType::Status);
  TEST_ASSERT_EQUAL_UINT8(1, m.status.start);
  TEST_ASSERT_TRUE(cu::parse("?:123", 5).type == cu::MsgType::Bad);
  TEST_ASSERT_TRUE(cu::parse("", 0).type == cu::MsgType::Bad);
}

static void test_parse_version() {
  char f[8] = "05337";
  f[5] = char('0' + cu::checksum(f + 1, 4));
  cu::Message m = cu::parse(f, 6);
  TEST_ASSERT_TRUE(m.type == cu::MsgType::Version);
  TEST_ASSERT_EQUAL_STRING("5337", m.version);
}

// --- link ---------------------------------------------------------------
static char sent[256];
static size_t sentLen;
static int timers, statuses;
static void wr(const char* d, size_t n, void*) {
  memcpy(sent + sentLen, d, n);
  sentLen += n;
  sent[sentLen] = 0;
}
static void onMsg(const cu::Message& m, void*) {
  if (m.type == cu::MsgType::Timer) timers++;
  if (m.type == cu::MsgType::Status) statuses++;
}

static void test_link() {
  CuLink link;
  link.begin(wr, onMsg, nullptr);
  sentLen = 0;
  timers = statuses = 0;
  uint32_t now = 1000;
  link.loop(now);
  TEST_ASSERT_EQUAL_STRING("\"?$", sent);
  TEST_ASSERT_FALSE(link.connected(now));
  link.loop(now + 50);  // still waiting: nothing new
  TEST_ASSERT_EQUAL(3, sentLen);
  link.loop(now + 200);  // timeout: asks again
  TEST_ASSERT_EQUAL(6, sentLen);

  char f[32];
  size_t n = statusFrame(f, 0);
  now += 210;
  for (size_t i = 0; i < n; i++) link.feed(f[i], now);
  link.feed('$', now);
  TEST_ASSERT_EQUAL(1, statuses);
  TEST_ASSERT_TRUE(link.connected(now));

  // Queued presses go out first, then the version request added on connect.
  sentLen = 0;
  link.press(cu::BTN_START);
  now += 10;
  link.loop(now);
  TEST_ASSERT_EQUAL_STRING("\"T22$", sent);
  link.feed('T', now); link.feed('2', now); link.feed('2', now); link.feed('$', now);
  sentLen = 0;
  now += 10;
  link.loop(now);
  TEST_ASSERT_EQUAL_STRING("\"0$", sent);
  link.feed('0', now); link.feed('5', now); link.feed('3', now); link.feed('3', now);
  link.feed('7', now); link.feed(char('0' + cu::checksum("5337", 4)), now); link.feed('$', now);
  TEST_ASSERT_EQUAL_STRING("5337", link.version());
  TEST_ASSERT_FALSE(link.connected(now + 5000));
}

// --- race engine --------------------------------------------------------
static void startRace(RaceEngine& e, uint32_t& now) {
  e.start(now);
  TEST_ASSERT_TRUE(e.takeTimerReset());
  e.onStatus(st(0), now);                 // track live -> engine presses start
  TEST_ASSERT_TRUE(e.takeStartPress());
  now += 100;
  e.onStatus(st(1), now);                 // lights on, held for a moment
  TEST_ASSERT_FALSE(e.takeStartPress());
  now += 1600;
  e.onStatus(st(1), now);
  TEST_ASSERT_TRUE(e.takeStartPress());   // second press starts the countdown
  for (uint8_t s = 2; s <= 6; s++) {
    now += 1000;
    e.onStatus(st(s), now);
    TEST_ASSERT_TRUE(e.phase() == Phase::Countdown);
    TEST_ASSERT_EQUAL(s - 1, e.lights());
  }
  now += 1000;
  e.onStatus(st(0), now);
  TEST_ASSERT_TRUE(e.phase() == Phase::Running);
}

static void test_lap_race() {
  RaceEngine e;
  e.configure(MODE_LAPS, 3, 0, 0b000011, 1500);
  uint32_t now = 5000;
  startRace(e, now);

  // Both cross the line (start of lap 1), then race.
  e.onTimer(tm(0, 1000), now);
  e.onTimer(tm(1, 1200), now);
  TEST_ASSERT_EQUAL(0, e.car(0).laps);
  e.onTimer(tm(0, 1000), now);          // CU repeats the event: ignored
  e.onTimer(tm(0, 1400), now);          // 400 ms: double trigger, ignored
  TEST_ASSERT_EQUAL(0, e.car(0).laps);
  e.onTimer(tm(5, 1300), now);          // controller 6 is not in the race
  TEST_ASSERT_FALSE(e.car(5).seen);

  e.onTimer(tm(0, 8000), now);          // lap 1: 7.000
  e.onTimer(tm(1, 7700), now);          // lap 1: 6.500, now leads
  TEST_ASSERT_EQUAL_UINT32(7000, e.car(0).lastMs);
  TEST_ASSERT_EQUAL(1, e.car(1).pos);
  TEST_ASSERT_EQUAL(2, e.car(0).pos);
  uint32_t gap;
  TEST_ASSERT_EQUAL(0, e.gapToLeader(0, &gap));
  TEST_ASSERT_EQUAL_UINT32(300, gap);

  e.onTimer(tm(1, 14000), now);         // lap 2: 6.300
  TEST_ASSERT_EQUAL(1, e.gapToLeader(0, &gap));
  e.onTimer(tm(0, 14500), now);         // lap 2: 6.500
  e.onTimer(tm(1, 20100), now);         // lap 3: 6.100 -> wins
  TEST_ASSERT_TRUE(e.phase() == Phase::Finishing);
  TEST_ASSERT_TRUE(e.car(1).finished);
  e.onTimer(tm(1, 27000), now);         // winner keeps driving: not counted
  TEST_ASSERT_EQUAL(3, e.car(1).laps);
  e.onTimer(tm(0, 21500), now);         // second car completes its lap
  TEST_ASSERT_TRUE(e.phase() == Phase::Finished);
  TEST_ASSERT_EQUAL(3, e.car(0).laps);
  TEST_ASSERT_EQUAL(1, e.car(1).pos);
  int who;
  TEST_ASSERT_EQUAL_UINT32(6100, e.bestLapMs(&who));
  TEST_ASSERT_EQUAL(1, who);
  uint8_t order[MAX_SLOTS];
  TEST_ASSERT_EQUAL(2, e.ranking(order));
  TEST_ASSERT_EQUAL(1, order[0]);
}

static void test_time_race_and_pause() {
  RaceEngine e;
  e.configure(MODE_TIME, 0, 60000, 0b000101, 1500);
  uint32_t now = 0;
  startRace(e, now);
  uint32_t green = now;
  e.onTimer(tm(0, 100), now);
  e.onTimer(tm(2, 150), now);
  now = green + 10000;
  e.onTimer(tm(0, 10100), now);
  TEST_ASSERT_EQUAL_UINT32(10000, e.car(0).bestMs);

  // Pause for 30 s. The clock stops and the interrupted lap sets no best time.
  e.requestPauseToggle();
  TEST_ASSERT_TRUE(e.takeStartPress());
  e.onStatus(st(1), now);
  TEST_ASSERT_TRUE(e.phase() == Phase::Paused);
  now += 30000;
  TEST_ASSERT_EQUAL_UINT32(10000, e.elapsedMs(now));
  e.onStatus(st(3), now);
  TEST_ASSERT_TRUE(e.phase() == Phase::Paused);
  e.onStatus(st(0), now);
  TEST_ASSERT_TRUE(e.phase() == Phase::Running);
  TEST_ASSERT_EQUAL_UINT32(10000, e.elapsedMs(now));
  e.onTimer(tm(0, 45100), now + 5000);   // 35 s lap including the pause
  TEST_ASSERT_EQUAL(2, e.car(0).laps);
  TEST_ASSERT_EQUAL_UINT32(10000, e.car(0).bestMs);
  e.onTimer(tm(0, 50100), now + 10000);  // clean 5 s lap counts again
  TEST_ASSERT_EQUAL_UINT32(5000, e.car(0).bestMs);

  now = green + 30000 + 60000;
  e.tick(now);
  TEST_ASSERT_TRUE(e.phase() == Phase::Finishing);
  e.onTimer(tm(0, 99000), now);
  TEST_ASSERT_TRUE(e.phase() == Phase::Finishing);  // car 3 is still out
  e.onTimer(tm(2, 99500), now);
  TEST_ASSERT_TRUE(e.phase() == Phase::Finished);
  TEST_ASSERT_EQUAL_UINT32(60000, e.elapsedMs(now + 9999));
  TEST_ASSERT_EQUAL(1, e.car(0).pos);
}

static void test_false_start_and_practice() {
  RaceEngine e;
  e.configure(MODE_LAPS, 5, 0, 0b000011, 1500);
  uint32_t now = 0;
  e.start(now);
  e.onStatus(st(1), now);
  now += 2000;
  e.onStatus(st(1), now);
  TEST_ASSERT_TRUE(e.takeStartPress());
  e.onStatus(st(3), now);
  e.onStatus(st(9), now);
  TEST_ASSERT_TRUE(e.phase() == Phase::FalseStart);
  e.onTimer(tm(0, 500), now);
  TEST_ASSERT_FALSE(e.car(0).seen);
  e.retryStart();
  TEST_ASSERT_TRUE(e.phase() == Phase::Arming);
  e.onStatus(st(9), now);
  TEST_ASSERT_TRUE(e.takeStartPress());

  RaceEngine p;
  p.configure(MODE_PRACTICE, 0, 0, 0b111111, 1500);
  p.start(0);
  TEST_ASSERT_TRUE(p.phase() == Phase::Running);
  p.onStatus(st(1), 10);  // lights do not pause practice
  TEST_ASSERT_TRUE(p.phase() == Phase::Running);
  p.onTimer(tm(3, 100), 0);
  p.onTimer(tm(4, 200), 0);
  p.onTimer(tm(3, 9100), 0);
  p.onTimer(tm(4, 8200), 0);
  p.onTimer(tm(3, 16100), 0);  // car 4 (index 3): 2 laps, best 7.0; car 5: 1 lap, best 8.0
  TEST_ASSERT_EQUAL(1, p.car(3).pos);
  p.onTimer(tm(4, 14200), 0);  // car 5 best 6.0 -> leads on best lap
  TEST_ASSERT_EQUAL(1, p.car(4).pos);
  p.onStatus(st(0, 0b001000), 20);
  TEST_ASSERT_EQUAL(1, p.car(3).pits);
  p.endNow(30);
  TEST_ASSERT_TRUE(p.phase() == Phase::Finished);
}

static void test_model_and_fmt() {
  Config c;
  configDefaults(c);
  c.slotDriver[0] = 0; c.slotDriver[1] = 2; c.slotDriver[2] = 3;
  configRemoveDriver(c, 2);
  TEST_ASSERT_EQUAL(3, c.driverCount);
  TEST_ASSERT_EQUAL(-1, c.slotDriver[1]);
  TEST_ASSERT_EQUAL(2, c.slotDriver[2]);
  TEST_ASSERT_EQUAL_STRING("Kind 2", c.drivers[2].name);
  c.slotDriver[3] = 0;  // duplicate of slot 0
  c.raceLaps = 0;
  configSanitize(c);
  TEST_ASSERT_EQUAL(-1, c.slotDriver[3]);
  TEST_ASSERT_EQUAL(1, c.raceLaps);

  char b[32];
  fmtLap(b, sizeof b, 6412);  TEST_ASSERT_EQUAL_STRING("6.412", b);
  fmtLap(b, sizeof b, 66412); TEST_ASSERT_EQUAL_STRING("1:06.412", b);
  fmtLap(b, sizeof b, 0);     TEST_ASSERT_EQUAL_STRING("-", b);
  fmtClock(b, sizeof b, 161000); TEST_ASSERT_EQUAL_STRING("02:41", b);
  jsonEscape(b, sizeof b, "A\"b\\c");
  TEST_ASSERT_EQUAL_STRING("A\\\"b\\\\c", b);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_builders);
  RUN_TEST(test_parse_timer);
  RUN_TEST(test_parse_status);
  RUN_TEST(test_parse_version);
  RUN_TEST(test_link);
  RUN_TEST(test_lap_race);
  RUN_TEST(test_time_race_and_pause);
  RUN_TEST(test_false_start_and_practice);
  RUN_TEST(test_model_and_fmt);
  return UNITY_END();
}
