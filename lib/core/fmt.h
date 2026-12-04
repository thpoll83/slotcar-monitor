// Text formatting shared by the display and the web view.
#pragma once
#include <stddef.h>
#include <stdint.h>

// "6.412" or "1:06.412". Writes "-" for 0.
void fmtLap(char* out, size_t n, uint32_t ms);
// "02:41" or "1:02:41".
void fmtClock(char* out, size_t n, uint32_t ms);
// Appends `s` as a JSON string body (no quotes), escaping as needed.
size_t jsonEscape(char* out, size_t n, const char* s);
