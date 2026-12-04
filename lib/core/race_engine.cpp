#include "race_engine.h"

#include <string.h>

static const uint32_t PRESS_RETRY_MS = 1200;
static const uint32_t FINISH_GRACE_MS = 45000;
static const uint32_t LIGHTS_HOLD_MS = 1500;

RaceEngine::RaceEngine() {
  memset(cars_, 0, sizeof cars_);
  phase_ = Phase::Idle;
  mode_ = MODE_PRACTICE;
  lapTarget_ = 0;
  timeLimitMs_ = 0;
  minLapMs_ = 1500;
  orderCount_ = 0;
  finishCount_ = 0;
  startMs_ = pausedTotalMs_ = pauseBeginMs_ = finishingSinceMs_ = frozenElapsedMs_ = 0;
  lastPressMs_ = 0;
  lightsOnMs_ = 0;
  pressedOnce_ = false;
  sawLightsOn_ = false;
  lastStart_ = 0;
  lastMode_ = 0;
  wantStartPress_ = wantTimerReset_ = false;
  revision_ = 0;
}

void RaceEngine::configure(RaceMode mode, uint16_t laps, uint32_t timeLimitMs, uint8_t activeMask,
                           uint16_t minLapMs) {
  mode_ = mode;
  lapTarget_ = laps;
  timeLimitMs_ = timeLimitMs;
  minLapMs_ = minLapMs;
  memset(cars_, 0, sizeof cars_);
  for (int i = 0; i < MAX_SLOTS; i++) cars_[i].active = (activeMask >> i) & 1;
  orderCount_ = 0;
  finishCount_ = 0;
  phase_ = Phase::Idle;
  revision_++;
}

void RaceEngine::start(uint32_t nowMs) {
  for (int i = 0; i < MAX_SLOTS; i++) {
    bool a = cars_[i].active;
    memset(&cars_[i], 0, sizeof cars_[i]);
    cars_[i].active = a;
  }
  orderCount_ = 0;
  finishCount_ = 0;
  pausedTotalMs_ = 0;
  frozenElapsedMs_ = 0;
  wantTimerReset_ = true;
  pressedOnce_ = false;
  sawLightsOn_ = false;
  startMs_ = nowMs;
  if (mode_ == MODE_PRACTICE) {
    // Practice times laps whatever the lights show.
    phase_ = Phase::Running;
  } else {
    phase_ = Phase::Arming;
  }
  revision_++;
}

void RaceEngine::stop() {
  phase_ = Phase::Idle;
  revision_++;
}

void RaceEngine::endNow(uint32_t nowMs) {
  if (phase_ == Phase::Idle || phase_ == Phase::Finished) return;
  if (phase_ != Phase::Finishing) frozenElapsedMs_ = elapsedMs(nowMs);
  phase_ = Phase::Finished;
  revision_++;
}

void RaceEngine::requestPauseToggle() {
  if (phase_ == Phase::Running || phase_ == Phase::Paused || phase_ == Phase::Finishing) {
    wantStartPress_ = true;
  }
}

void RaceEngine::retryStart() {
  if (phase_ != Phase::FalseStart) return;
  phase_ = Phase::Arming;
  pressedOnce_ = false;
  sawLightsOn_ = false;
  revision_++;
}

void RaceEngine::pressStart(uint32_t nowMs) {
  if (pressedOnce_ && nowMs - lastPressMs_ < PRESS_RETRY_MS) return;
  wantStartPress_ = true;
  pressedOnce_ = true;
  lastPressMs_ = nowMs;
}

bool RaceEngine::takeStartPress() {
  bool w = wantStartPress_;
  wantStartPress_ = false;
  return w;
}

bool RaceEngine::takeTimerReset() {
  bool w = wantTimerReset_;
  wantTimerReset_ = false;
  return w;
}

uint32_t RaceEngine::elapsedMs(uint32_t nowMs) const {
  switch (phase_) {
    case Phase::Running:
    case Phase::Finishing:
      return nowMs - startMs_ - pausedTotalMs_;
    case Phase::Paused:
      return pauseBeginMs_ - startMs_ - pausedTotalMs_;
    case Phase::Finished:
      return frozenElapsedMs_;
    default:
      return 0;
  }
}

void RaceEngine::onStatus(const cu::Status& s, uint32_t nowMs) {
  bool changed = s.start != lastStart_ || s.mode != lastMode_;
  lastStart_ = s.start;
  lastMode_ = s.mode;
  for (int i = 0; i < MAX_SLOTS; i++) {
    CarState& c = cars_[i];
    bool pit = (s.pitMask >> i) & 1;
    if (c.fuel != s.fuel[i]) {
      c.fuel = s.fuel[i];
      changed = true;
    }
    if (pit != c.inPit) {
      bool counting = phase_ == Phase::Running || phase_ == Phase::Finishing;
      if (pit && counting && c.active) c.pits++;
      c.inPit = pit;
      changed = true;
    }
  }

  bool running = cu::lightsRunning(s.start);
  switch (phase_) {
    case Phase::Arming:
      if (s.start == 1) {
        // All five lights are on. The next press starts the countdown.
        if (!sawLightsOn_) {
          sawLightsOn_ = true;
          pressedOnce_ = false;
          lightsOnMs_ = nowMs;
        }
        // Hold the full lights for a moment so the drivers can get ready.
        if (nowMs - lightsOnMs_ >= LIGHTS_HOLD_MS) pressStart(nowMs);
      } else if (s.start >= 2 && s.start <= 6) {
        if (sawLightsOn_) {
          phase_ = Phase::Countdown;
          changed = true;
        }
      } else if (s.start >= 8) {
        pressStart(nowMs);  // leftover false start: clear it
      } else if (!sawLightsOn_) {
        pressStart(nowMs);  // track is live: press once to get the lights on
      } else {
        // Lights went out before we saw the countdown.
        phase_ = Phase::Running;
        startMs_ = nowMs;
        changed = true;
      }
      break;
    case Phase::Countdown:
      if (s.start >= 8) {
        phase_ = Phase::FalseStart;
        changed = true;
      } else if (running) {
        phase_ = Phase::Running;
        startMs_ = nowMs;
        pausedTotalMs_ = 0;
        changed = true;
      }
      break;
    case Phase::Running:
    case Phase::Finishing:
      if (mode_ != MODE_PRACTICE && phase_ == Phase::Running && !running) {
        phase_ = Phase::Paused;
        pauseBeginMs_ = nowMs;
        for (int i = 0; i < MAX_SLOTS; i++) cars_[i].tainted = true;
        changed = true;
      }
      break;
    case Phase::Paused:
      if (running) {
        pausedTotalMs_ += nowMs - pauseBeginMs_;
        phase_ = Phase::Running;
        changed = true;
      }
      break;
    default:
      break;
  }
  if (changed) revision_++;
}

void RaceEngine::finishCar(int i) {
  CarState& c = cars_[i];
  if (c.finished) return;
  c.finished = true;
  finishCount_++;
}

// A car that never crossed the line does not hold up the finish. Its first
// crossing during Finishing would only flag it as finished with 0 laps, so
// waiting for it cannot change the result.
void RaceEngine::checkAllFinished() {
  for (int i = 0; i < MAX_SLOTS; i++) {
    if (cars_[i].active && cars_[i].seen && !cars_[i].finished) return;
  }
  phase_ = Phase::Finished;
}

void RaceEngine::onTimer(const cu::Timer& t, uint32_t nowMs) {
  if (t.sector != 1 || t.car >= MAX_SLOTS) return;
  bool counting = phase_ == Phase::Running || phase_ == Phase::Paused || phase_ == Phase::Finishing;
  if (!counting) return;
  CarState& c = cars_[t.car];
  if (!c.active || c.finished) return;

  if (!c.seen) {
    // First crossing starts lap 1.
    c.seen = true;
    c.firstStamp = c.lastStamp = t.timestamp;
    c.tainted = false;
    if (phase_ == Phase::Finishing) finishCar(t.car);
  } else {
    uint32_t dt = t.timestamp - c.lastStamp;
    if (dt == 0) return;            // the CU repeats an event until the next one
    if (dt < minLapMs_) return;     // double trigger
    c.lastStamp = t.timestamp;
    c.laps++;
    c.lastMs = dt;
    if (!c.tainted && (c.bestMs == 0 || dt < c.bestMs)) c.bestMs = dt;
    c.tainted = false;

    if (phase_ == Phase::Finishing) {
      finishCar(t.car);
    } else if (mode_ == MODE_LAPS && c.laps >= lapTarget_) {
      finishCar(t.car);
      frozenElapsedMs_ = elapsedMs(nowMs);
      phase_ = Phase::Finishing;
      finishingSinceMs_ = nowMs;
    }
  }
  if (phase_ == Phase::Finishing) {
    checkAllFinished();
  }
  rank();
  revision_++;
}

void RaceEngine::tick(uint32_t nowMs) {
  if (phase_ == Phase::Running && mode_ == MODE_TIME && elapsedMs(nowMs) >= timeLimitMs_) {
    frozenElapsedMs_ = timeLimitMs_;
    phase_ = Phase::Finishing;
    finishingSinceMs_ = nowMs;
    // Cars that never crossed the line have nothing to complete.
    checkAllFinished();
    revision_++;
  }
  if (phase_ == Phase::Finishing && nowMs - finishingSinceMs_ > FINISH_GRACE_MS) {
    phase_ = Phase::Finished;
    revision_++;
  }
}

// Returns true if a ranks ahead of b.
static bool ahead(const CarState& a, const CarState& b, RaceMode mode) {
  if (mode == MODE_PRACTICE) {
    if ((a.bestMs != 0) != (b.bestMs != 0)) return a.bestMs != 0;
    if (a.bestMs != b.bestMs) return a.bestMs < b.bestMs;
    return a.laps > b.laps;
  }
  if (a.laps != b.laps) return a.laps > b.laps;
  // Same lap count: whoever got there first. Signed compare survives clock wrap.
  return int32_t(a.lastStamp - b.lastStamp) < 0;
}

void RaceEngine::rank() {
  orderCount_ = 0;
  for (int i = 0; i < MAX_SLOTS; i++) {
    cars_[i].pos = 0;
    if (cars_[i].active && cars_[i].seen) order_[orderCount_++] = uint8_t(i);
  }
  for (int i = 1; i < orderCount_; i++) {
    uint8_t k = order_[i];
    int j = i - 1;
    while (j >= 0 && ahead(cars_[k], cars_[order_[j]], mode_)) {
      order_[j + 1] = order_[j];
      j--;
    }
    order_[j + 1] = k;
  }
  for (int i = 0; i < orderCount_; i++) cars_[order_[i]].pos = uint8_t(i + 1);
}

int RaceEngine::ranking(uint8_t out[MAX_SLOTS]) const {
  int n = 0;
  for (int i = 0; i < orderCount_; i++) out[n++] = order_[i];
  // Drivers who have not crossed the line yet follow in controller order.
  for (int i = 0; i < MAX_SLOTS; i++) {
    if (cars_[i].active && !cars_[i].seen) out[n++] = uint8_t(i);
  }
  return n;
}

uint16_t RaceEngine::leaderLaps() const {
  return orderCount_ ? cars_[order_[0]].laps : 0;
}

uint32_t RaceEngine::bestLapMs(int* car) const {
  uint32_t best = 0;
  int who = -1;
  for (int i = 0; i < MAX_SLOTS; i++) {
    if (cars_[i].active && cars_[i].bestMs && (best == 0 || cars_[i].bestMs < best)) {
      best = cars_[i].bestMs;
      who = i;
    }
  }
  if (car) *car = who;
  return best;
}

int RaceEngine::gapToLeader(int car, uint32_t* gapMs) const {
  if (gapMs) *gapMs = 0;
  if (orderCount_ == 0 || !cars_[car].seen) return 0;
  const CarState& lead = cars_[order_[0]];
  const CarState& c = cars_[car];
  if (mode_ == MODE_PRACTICE) {
    if (gapMs && c.bestMs && lead.bestMs) *gapMs = c.bestMs - lead.bestMs;
    return 0;
  }
  if (c.laps == lead.laps) {
    if (gapMs) *gapMs = c.lastStamp - lead.lastStamp;
    return 0;
  }
  // The leader may be on a new lap while this car is still on the lead lap.
  int behind = lead.laps - c.laps;
  return behind;
}
