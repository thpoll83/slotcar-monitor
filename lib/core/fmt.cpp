#include "fmt.h"

#include <stdio.h>

void fmtLap(char* out, size_t n, uint32_t ms) {
  if (ms == 0) {
    snprintf(out, n, "-");
    return;
  }
  uint32_t min = ms / 60000;
  uint32_t sec = (ms / 1000) % 60;
  uint32_t milli = ms % 1000;
  if (min)
    snprintf(out, n, "%u:%02u.%03u", unsigned(min), unsigned(sec), unsigned(milli));
  else
    snprintf(out, n, "%u.%03u", unsigned(sec), unsigned(milli));
}

void fmtClock(char* out, size_t n, uint32_t ms) {
  uint32_t s = ms / 1000;
  uint32_t h = s / 3600;
  uint32_t m = (s / 60) % 60;
  s %= 60;
  if (h)
    snprintf(out, n, "%u:%02u:%02u", unsigned(h), unsigned(m), unsigned(s));
  else
    snprintf(out, n, "%02u:%02u", unsigned(m), unsigned(s));
}

size_t jsonEscape(char* out, size_t n, const char* s) {
  size_t o = 0;
  if (n == 0) return 0;
  for (; *s && o + 7 < n; s++) {
    unsigned char c = (unsigned char)*s;
    if (c == '"' || c == '\\') {
      out[o++] = '\\';
      out[o++] = char(c);
    } else if (c < 0x20) {
      o += size_t(snprintf(out + o, n - o, "\\u%04x", c));
    } else {
      out[o++] = char(c);
    }
  }
  out[o] = 0;
  return o;
}
