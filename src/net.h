#pragma once
#include <stddef.h>

#include "model.h"

// Wi-Fi (station, with an access point as fallback), web view and OTA updates.
void netBegin(const Config& cfg);
void netApply(const Config& cfg);   // reconnect after the credentials changed
void netLoop();
void netInfo(char* out, size_t n);
int netScan(char names[][33], int max);
