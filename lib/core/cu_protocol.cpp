#include "cu_protocol.h"

#include <string.h>

namespace cu {

static inline uint8_t nib(char c) { return uint8_t(c) & 0x0F; }

uint8_t checksum(const char* p, size_t n) {
  unsigned s = 0;
  for (size_t i = 0; i < n; i++) s += uint8_t(p[i]);
  return s & 0x0F;
}

Message parse(const char* b, size_t n) {
  Message m;
  memset(&m, 0, sizeof m);
  m.type = MsgType::Bad;
  if (n == 0) return m;

  if (b[0] == '?' && n >= 2 && b[1] == ':') {
    // "?:" 8xfuel start mode pitLo pitHi display [2 unknown] checksum
    if (n < 16) return m;
    bool ok = nib(b[n - 1]) == checksum(b + 1, n - 2);
    if (!ok && n > 16) ok = nib(b[15]) == checksum(b + 1, 14);
    if (!ok) return m;
    for (int i = 0; i < 8; i++) m.status.fuel[i] = nib(b[2 + i]);
    m.status.start = nib(b[10]);
    m.status.mode = nib(b[11]);
    m.status.pitMask = uint8_t(nib(b[12]) | (nib(b[13]) << 4));
    m.status.display = nib(b[14]);
    m.type = MsgType::Status;
    return m;
  }

  if (b[0] == '?') {
    // "?" address 8xtimestamp sector checksum
    if (n != 12) return m;
    if (nib(b[11]) != checksum(b + 1, 10)) return m;
    uint8_t addr = nib(b[1]);
    if (addr < 1 || addr > 8) return m;
    const char* t = b + 2;
    uint32_t ts = 0;
    ts |= uint32_t(nib(t[0])) << 24;
    ts |= uint32_t(nib(t[1])) << 28;
    ts |= uint32_t(nib(t[2])) << 16;
    ts |= uint32_t(nib(t[3])) << 20;
    ts |= uint32_t(nib(t[4])) << 8;
    ts |= uint32_t(nib(t[5])) << 12;
    ts |= uint32_t(nib(t[6])) << 0;
    ts |= uint32_t(nib(t[7])) << 4;
    m.timer.car = addr - 1;
    m.timer.timestamp = ts;
    m.timer.sector = nib(b[10]);
    m.type = MsgType::Timer;
    return m;
  }

  if (b[0] == '0' && n == 6) {
    if (nib(b[5]) != checksum(b + 1, 4)) return m;
    memcpy(m.version, b + 1, 4);
    m.version[4] = 0;
    m.type = MsgType::Version;
    return m;
  }

  // Replies to T, J, = and : echo the command.
  m.type = MsgType::Ack;
  return m;
}

static size_t finish(char* out, size_t n, bool withChecksum) {
  // out[0] is '"', out[1] the command char; checksum covers what follows it.
  if (withChecksum) {
    out[n] = char('0' + checksum(out + 2, n - 2));
    n++;
  }
  out[n++] = '$';
  return n;
}

size_t buildPoll(char* out) {
  out[0] = '"';
  out[1] = '?';
  return finish(out, 2, false);
}

size_t buildVersion(char* out) {
  out[0] = '"';
  out[1] = '0';
  return finish(out, 2, false);
}

size_t buildPress(char* out, uint8_t button) {
  out[0] = '"';
  out[1] = 'T';
  out[2] = char('0' + (button & 0x0F));
  return finish(out, 3, true);
}

size_t buildResetTimer(char* out) {
  out[0] = '"';
  out[1] = '=';
  out[2] = '1';
  out[3] = '0';
  return finish(out, 4, true);
}

size_t buildSetWord(char* out, uint8_t word, uint8_t address, uint8_t value, uint8_t repeat) {
  uint8_t b = uint8_t((word & 0x1F) | (address << 5));
  out[0] = '"';
  out[1] = 'J';
  out[2] = char('0' + (b & 0x0F));
  out[3] = char('0' + (b >> 4));
  out[4] = char('0' + (value & 0x0F));
  out[5] = char('0' + (repeat & 0x0F));
  return finish(out, 6, true);
}

}  // namespace cu
