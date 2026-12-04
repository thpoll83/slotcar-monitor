#include "cu_link.h"

#include <string.h>

static const uint32_t REPLY_TIMEOUT_MS = 150;
static const uint32_t MIN_GAP_MS = 8;

void CuLink::begin(WriteFn write, MessageFn onMessage, void* ctx) {
  write_ = write;
  onMessage_ = onMessage;
  ctx_ = ctx;
}

bool CuLink::push(const Cmd& c) {
  if (qCount_ >= QUEUE) return false;
  queue_[(qHead_ + qCount_) % QUEUE] = c;
  qCount_++;
  return true;
}

bool CuLink::press(uint8_t button) {
  Cmd c;
  c.len = uint8_t(cu::buildPress(c.data, button));
  return push(c);
}

bool CuLink::resetTimer() {
  Cmd c;
  c.len = uint8_t(cu::buildResetTimer(c.data));
  return push(c);
}

bool CuLink::setWord(uint8_t word, uint8_t address, uint8_t value, uint8_t repeat) {
  Cmd c;
  c.len = uint8_t(cu::buildSetWord(c.data, word, address, value, repeat));
  return push(c);
}

void CuLink::loop(uint32_t nowMs) {
  if (!write_) return;
  if (waiting_) {
    if (nowMs - sentMs_ < REPLY_TIMEOUT_MS) return;
    waiting_ = false;  // no answer; fall through and ask again
    rxLen_ = 0;
  } else if (nowMs - sentMs_ < MIN_GAP_MS) {
    return;
  }

  bool nowConnected = connected(nowMs);
  if (nowConnected && !wasConnected_) {
    Cmd c;
    c.len = uint8_t(cu::buildVersion(c.data));
    push(c);
  }
  if (!nowConnected) version_[0] = 0;
  wasConnected_ = nowConnected;

  Cmd c;
  if (qCount_ > 0 && nowConnected) {
    c = queue_[qHead_];
    qHead_ = (qHead_ + 1) % QUEUE;
    qCount_--;
  } else {
    if (!nowConnected) qCount_ = 0;  // do not replay stale presses after a reconnect
    c.len = uint8_t(cu::buildPoll(c.data));
  }
  write_(c.data, c.len, ctx_);
  waiting_ = true;
  sentMs_ = nowMs;
}

void CuLink::feed(char ch, uint32_t nowMs) {
  if (ch == '$' || ch == '#') {
    cu::Message m = cu::parse(rx_, rxLen_);
    rxLen_ = 0;
    waiting_ = false;
    if (m.type == cu::MsgType::Bad) return;
    lastRxMs_ = nowMs;
    everHeard_ = true;
    if (m.type == cu::MsgType::Version) {
      memcpy(version_, m.version, sizeof version_);
    }
    if (onMessage_) onMessage_(m, ctx_);
    return;
  }
  if (rxLen_ < sizeof rx_) {
    rx_[rxLen_++] = ch;
  } else {
    rxLen_ = 0;  // garbage; resync on the next terminator
  }
}
