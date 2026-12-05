// Slotcar Monitor: race monitor for the Carrera DIGITAL 124/132 Control Unit.
#include <Arduino.h>
#include <lvgl.h>

#include "app.h"
#include "board.h"
#include "board_config.h"
#include "net.h"
#include "storage.h"
#include "ui.h"
#include "version.h"

namespace {

HardwareSerial& cuSerial = Serial1;

struct DevicePlatform : Platform {
  void saveConfig(const Config& cfg) override { storageSave(cfg); }
  void setBrightness(uint8_t percent) override { boardSetBrightness(percent); }
  void wifiApply(const Config& cfg) override { netApply(cfg); }
  void netInfo(char* out, size_t n) override { ::netInfo(out, n); }
  WifiState wifiState() override { return netState(); }
  void wifiScanStart() override { netScanStart(); }
  int wifiScanResult(WifiNet* out, int max) override { return netScanResult(out, max); }
  void deviceInfo(DeviceInfo& info) override { netDeviceInfo(info); }
  const char* firmwareVersion() override { return FW_VERSION; }
} platform;

void cuWrite(const char* data, size_t len, void*) { cuSerial.write((const uint8_t*)data, len); }

}  // namespace

void setup() {
  Serial.begin(115200);
  storageLoad(app.cfg);
  boardInit();
  boardSetBrightness(app.cfg.brightness);

  cuSerial.begin(19200, SERIAL_8N1, CU_PIN_RX, CU_PIN_TX);
  appInit(&platform, cuWrite);
  uiInit();
  netBegin(app.cfg);
  Serial.printf("Slotcar Monitor %s ready\n", FW_VERSION);
}

void loop() {
  uint32_t now = millis();
  while (cuSerial.available()) app.link.feed(char(cuSerial.read()), now);
  appLoop(now);
  lv_timer_handler();
  netLoop();
  delay(2);
}
