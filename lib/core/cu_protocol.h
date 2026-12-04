// Carrera DIGITAL 124/132 Control Unit (30352) PC-port protocol.
// 19200 baud 8N1. Request: '"' payload '$'. Reply: payload '$' (or '#').
// Numbers travel as ASCII nibbles ('0' + n). Reference: tkem/carreralib.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace cu {

enum Button : uint8_t {
  BTN_ESC_PACECAR = 1,
  BTN_START = 2,
  BTN_SPEED = 5,
  BTN_BRAKE = 6,
  BTN_FUEL = 7,
  BTN_CODE = 8,
};

enum ModeBits : uint8_t {
  MODE_FUEL = 0x1,
  MODE_REAL = 0x2,
  MODE_PIT_LANE = 0x4,
  MODE_LAP_COUNTER = 0x8,
};

struct Status {
  uint8_t fuel[8];   // 0..15 per controller
  uint8_t start;     // 0 racing, 1 all lights on, 2..6 countdown, 7 go, 8/9 false start
  uint8_t mode;      // ModeBits
  uint8_t pitMask;   // bit n = controller n is in the pit lane
  uint8_t display;   // 6 or 8
};

struct Timer {
  uint8_t car;         // 0..7 (0..5 hand controllers, 6 autonomous, 7 pace car)
  uint32_t timestamp;  // CU clock, ms
  uint8_t sector;      // 1 = start/finish
};

enum class MsgType : uint8_t { Bad, Status, Timer, Version, Ack };

struct Message {
  MsgType type;
  Status status;
  Timer timer;
  char version[5];
};

// Low nibble of the byte sum.
uint8_t checksum(const char* p, size_t n);

// Parses one reply (terminator already stripped).
Message parse(const char* buf, size_t len);

// Request builders. Each writes a complete frame and returns its length.
// `out` needs at least 12 bytes.
size_t buildPoll(char* out);
size_t buildVersion(char* out);
size_t buildPress(char* out, uint8_t button);
size_t buildResetTimer(char* out);
size_t buildSetWord(char* out, uint8_t word, uint8_t address, uint8_t value, uint8_t repeat);

inline bool lightsRunning(uint8_t start) { return start == 0 || start == 7; }
// Number of lit start lights (0..5) for a status.start value.
inline uint8_t lightsLit(uint8_t start) {
  if (start == 1) return 5;
  if (start >= 2 && start <= 6) return start - 1;
  return 0;
}

}  // namespace cu
