// Race logic. Fed with CU status and lap events; knows nothing about
// hardware or the display.
#pragma once
#include "cu_protocol.h"
#include "model.h"

enum class Phase : uint8_t {
  Idle,
  Arming,      // asking the CU to show all five lights
  Countdown,   // CU counts the lights down
  FalseStart,  // CU reports a jump start
  Running,
  Paused,      // track power cut by the start button (also covers the restart countdown)
  Finishing,   // winner is through or time is up; others complete their lap
  Finished,
};

struct CarState {
  bool active;         // a driver holds this controller
  bool seen;           // crossed the line at least once
  bool finished;
  bool tainted;        // current lap spans a pause: no best lap from it
  bool inPit;
  uint8_t fuel;        // 0..15
  uint8_t pits;
  uint8_t pos;         // 1-based rank, 0 = unranked
  uint16_t laps;
  uint32_t lastMs;     // last lap time, 0 = none
  uint32_t bestMs;     // best lap time, 0 = none
  uint32_t firstStamp; // CU clock at the first crossing
  uint32_t lastStamp;  // CU clock at the latest crossing
};

class RaceEngine {
 public:
  RaceEngine();

  // activeMask: bit n = controller n takes part.
  void configure(RaceMode mode, uint16_t laps, uint32_t timeLimitMs, uint8_t activeMask,
                 uint16_t minLapMs);
  void start(uint32_t nowMs);
  void stop();             // back to Idle
  void endNow(uint32_t nowMs);  // force Finished with the current standings
  void requestPauseToggle();
  void retryStart();       // after a false start

  void onStatus(const cu::Status& s, uint32_t nowMs);
  void onTimer(const cu::Timer& t, uint32_t nowMs);
  void tick(uint32_t nowMs);

  // The engine asks for CU actions through these; the owner executes them.
  bool takeStartPress();
  bool takeTimerReset();

  Phase phase() const { return phase_; }
  RaceMode mode() const { return mode_; }
  uint16_t lapTarget() const { return lapTarget_; }
  uint32_t timeLimitMs() const { return timeLimitMs_; }
  uint32_t elapsedMs(uint32_t nowMs) const;
  uint8_t lights() const { return cu::lightsLit(lastStart_); }
  bool fuelMode() const { return (lastMode_ & cu::MODE_FUEL) != 0; }
  const CarState& car(int i) const { return cars_[i]; }
  // Controller indexes in ranking order; returns the count.
  int ranking(uint8_t out[MAX_SLOTS]) const;
  uint16_t leaderLaps() const;
  // Overall best lap of this session. car = -1 if none.
  uint32_t bestLapMs(int* car) const;
  // Increments whenever standings change; lets the UI skip redraws.
  uint32_t revision() const { return revision_; }
  // Gap of `car` to the leader. Returns laps behind (>0), or 0 and sets gapMs.
  int gapToLeader(int car, uint32_t* gapMs) const;

 private:
  void rank();
  void finishCar(int i);
  void checkAllFinished();
  void pressStart(uint32_t nowMs);

  Phase phase_;
  RaceMode mode_;
  uint16_t lapTarget_;
  uint32_t timeLimitMs_;
  uint16_t minLapMs_;
  CarState cars_[MAX_SLOTS];
  uint8_t order_[MAX_SLOTS];
  uint8_t orderCount_;
  uint8_t finishCount_;

  uint32_t startMs_;       // local clock at green
  uint32_t pausedTotalMs_;
  uint32_t pauseBeginMs_;
  uint32_t finishingSinceMs_;
  uint32_t frozenElapsedMs_;
  uint32_t lastPressMs_;
  uint32_t lightsOnMs_;
  bool pressedOnce_;
  bool sawLightsOn_;

  uint8_t lastStart_;
  uint8_t lastMode_;
  bool wantStartPress_;
  bool wantTimerReset_;
  uint32_t revision_;
};
