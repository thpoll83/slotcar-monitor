// Application state shared by the touch UI and the web view.
#pragma once
#include <stddef.h>

#include "cu_link.h"
#include "i18n.h"
#include "model.h"
#include "race_engine.h"

// One network found by a Wi-Fi scan.
struct WifiNet {
  char ssid[33];
  int8_t rssi;   // dBm
  bool secure;   // needs a password
};

enum class WifiState : uint8_t {
  AccessPoint,  // no home network set up, the board runs its own
  Connecting,
  Connected,
  Failed,       // the home network did not accept the board or is out of reach
};

// Numbers for the About page.
struct DeviceInfo {
  uint32_t heapKb;    // free internal RAM
  uint32_t psramKb;   // free PSRAM
  uint32_t uptimeS;
  int8_t rssi;        // dBm of the home network, 0 if not connected
  char mac[18];
};

// Hardware services. Implemented by the firmware and by the simulator.
struct Platform {
  virtual ~Platform() {}
  virtual void saveConfig(const Config& cfg) = 0;
  virtual void setBrightness(uint8_t percent) = 0;
  // Reconnects with the credentials in cfg.
  virtual void wifiApply(const Config& cfg) = 0;
  // One line for the screen, e.g. "192.168.1.23" or "AP SlotcarMonitor 192.168.4.1".
  virtual void netInfo(char* out, size_t n) = 0;
  virtual WifiState wifiState() = 0;
  // Starts a scan in the background.
  virtual void wifiScanStart() = 0;
  // Returns -1 while the scan runs, then the number of networks written,
  // strongest first.
  virtual int wifiScanResult(WifiNet* out, int max) = 0;
  virtual void deviceInfo(DeviceInfo& info) = 0;
  virtual const char* firmwareVersion() = 0;
};

struct App {
  Config cfg;
  RaceEngine race;
  CuLink link;
  Platform* platform;
  RaceMode sessionMode;
  uint8_t sessionTrack;
  bool sessionActive;
  bool recordBroken;      // this session set a new track record
  bool dirty;             // cfg has unsaved changes
  uint32_t nowMs;
};

extern App app;

// app.cfg must be loaded before this is called.
void appInit(Platform* platform, CuLink::WriteFn cuWrite);
void appLoop(uint32_t nowMs);
void appSave();

// Starts a practice session or a race with the setup stored in cfg.
// Returns false if no controller has a driver.
bool appStartSession(RaceMode mode);
void appEndSession();

// Name of the driver on a controller; "" if none.
const char* appSlotName(int slot);

// Live state for the web view. Returns the length written.
size_t appStateJson(char* out, size_t n);
