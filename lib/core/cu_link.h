// Request/response pump for the Control Unit. No hardware dependency:
// the owner feeds received bytes and provides a write function.
#pragma once
#include "cu_protocol.h"

class CuLink {
 public:
  typedef void (*WriteFn)(const char* data, size_t len, void* ctx);
  typedef void (*MessageFn)(const cu::Message& msg, void* ctx);

  void begin(WriteFn write, MessageFn onMessage, void* ctx);

  // Call often. Sends the next request once the previous one is answered
  // or has timed out.
  void loop(uint32_t nowMs);
  void feed(char c, uint32_t nowMs);

  // Queue a CU button press / timer reset. Returns false if the queue is full.
  bool press(uint8_t button);
  bool resetTimer();
  bool setWord(uint8_t word, uint8_t address, uint8_t value, uint8_t repeat);

  bool connected(uint32_t nowMs) const { return everHeard_ && nowMs - lastRxMs_ < 1500; }
  const char* version() const { return version_; }

 private:
  struct Cmd {
    char data[12];
    uint8_t len;
  };
  bool push(const Cmd& c);

  WriteFn write_ = nullptr;
  MessageFn onMessage_ = nullptr;
  void* ctx_ = nullptr;

  static const int QUEUE = 8;
  Cmd queue_[QUEUE];
  uint8_t qHead_ = 0, qCount_ = 0;

  char rx_[32];
  uint8_t rxLen_ = 0;
  bool waiting_ = false;
  uint32_t sentMs_ = 0;
  uint32_t lastRxMs_ = 0;
  bool everHeard_ = false;
  bool wasConnected_ = false;
  char version_[5] = "";
};
