#pragma once
#include <stddef.h>

#include "app.h"
#include "model.h"

// Wi-Fi (station, with an access point as fallback), web view and OTA updates.
void netBegin(const Config& cfg);
void netApply(const Config& cfg);   // reconnect after the credentials changed
void netLoop();
void netInfo(char* out, size_t n);
WifiState netState();
void netScanStart();
int netScanResult(WifiNet* out, int max);  // -1 while the scan runs
void netDeviceInfo(DeviceInfo& info);
