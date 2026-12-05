#include "net.h"

#include <ArduinoOTA.h>
#include <ESPmDNS.h>
#include <Update.h>
#include <WebServer.h>
#include <WiFi.h>

#include "app.h"
#include "board_config.h"
#include "version.h"
#include "web_page.h"

namespace {

WebServer server(80);
bool servicesUp = false;
bool otaUp = false;
bool apActive = false;
bool staWanted = false;
uint32_t staSinceMs = 0;
const uint32_t STA_GRACE_MS = 20000;
// A new connection counts as failed after this time without success.
uint32_t staApplyMs = 0;
const uint32_t STA_CONNECT_MS = 15000;

void startAp() {
  if (apActive) return;
  WiFi.mode(staWanted ? WIFI_AP_STA : WIFI_AP);
  const char* pass = NET_AP_PASSWORD;
  WiFi.softAP(NET_AP_SSID, strlen(pass) >= 8 ? pass : nullptr);
  apActive = true;
}

void stopAp() {
  if (!apActive) return;
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  apActive = false;
}

void handleState() {
  static char json[3072];
  size_t n = appStateJson(json, sizeof json);
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "application/json", json, n);
}

bool updatesEnabled() { return strlen(OTA_PASSWORD) > 0; }

// Five wrong passwords block every further attempt for a minute.
const uint8_t AUTH_MAX_FAILS = 5;
const uint32_t AUTH_LOCK_MS = 60000;
uint8_t authFails = 0;
bool authLocked = false;
uint32_t authLockedAtMs = 0;

bool authLockActive() {
  if (authLocked && millis() - authLockedAtMs >= AUTH_LOCK_MS) authLocked = false;
  return authLocked;
}

// Checks the update password of the current request and counts wrong ones.
// A request without credentials is the browser's first try, not a guess.
bool passwordOk() {
  if (!updatesEnabled() || authLockActive()) return false;
  if (server.authenticate(OTA_USER, OTA_PASSWORD)) {
    authFails = 0;
    return true;
  }
  if (server.hasHeader("Authorization") && ++authFails >= AUTH_MAX_FAILS) {
    authFails = 0;
    authLocked = true;
    authLockedAtMs = millis();
  }
  return false;
}

// Answers a request that passwordOk() turned down.
void sendRefusal() {
  if (!updatesEnabled()) {
    server.send(403, "text/plain",
                "Updates over Wi-Fi are off. Flash over USB with the installer script to set a password.");
  } else if (authLockActive()) {
    server.send(429, "text/plain", "Too many wrong passwords. Wait a minute.");
  } else {
    server.requestAuthentication(BASIC_AUTH, "Slotcar Monitor update");
  }
}

void handleUpdatePage() {
  if (!passwordOk()) {
    sendRefusal();
    return;
  }
  String page = FPSTR(UPDATE_PAGE);
  page.replace("%VERSION%", FW_VERSION);
  server.send(200, "text/html", page);
}

bool uploadAccepted = false;

void handleUpdateDone() {
  // The password was checked when the upload started. Do not check again,
  // or one wrong upload would count as two wrong passwords.
  bool accepted = uploadAccepted;
  uploadAccepted = false;
  if (!accepted) {
    sendRefusal();
    return;
  }
  bool ok = !Update.hasError();
  server.sendHeader("Connection", "close");
  server.send(ok ? 200 : 500, "text/plain", ok ? "OK" : Update.errorString());
  if (ok) {
    delay(300);
    ESP.restart();
  }
}

void handleUpdateData() {
  HTTPUpload& up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    // The request headers are complete here, so check the password before
    // anything touches the flash.
    uploadAccepted = passwordOk();
    if (uploadAccepted) Update.begin(UPDATE_SIZE_UNKNOWN);
  } else if (!uploadAccepted) {
    return;
  } else if (up.status == UPLOAD_FILE_WRITE) {
    Update.write(up.buf, up.currentSize);
  } else if (up.status == UPLOAD_FILE_END) {
    Update.end(true);
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    Update.abort();
  }
}

void startServices() {
  if (servicesUp) return;
  servicesUp = true;
  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", WEB_PAGE); });
  server.on("/api/state", HTTP_GET, handleState);
  server.on("/update", HTTP_GET, handleUpdatePage);
  server.on("/update", HTTP_POST, handleUpdateDone, handleUpdateData);
  server.onNotFound([]() { server.send(404, "text/plain", "not found"); });
  server.begin();

  if (updatesEnabled()) {
    ArduinoOTA.setHostname(NET_HOSTNAME);  // also starts mDNS: http://slotcar.local
    ArduinoOTA.setPassword(OTA_PASSWORD);
    ArduinoOTA.begin();
    otaUp = true;
  } else {
    MDNS.begin(NET_HOSTNAME);
  }
  MDNS.addService("http", "tcp", 80);
}

}  // namespace

void netApply(const Config& cfg) {
  staWanted = cfg.wifiSsid[0] != 0;
  if (staWanted) {
    WiFi.mode(apActive ? WIFI_AP_STA : WIFI_STA);
    WiFi.setHostname(NET_HOSTNAME);
    WiFi.setAutoReconnect(true);
    WiFi.disconnect();
    WiFi.begin(cfg.wifiSsid, cfg.wifiPass);
    staSinceMs = millis();
    staApplyMs = staSinceMs;
  } else {
    WiFi.disconnect();
    startAp();
  }
}

void netBegin(const Config& cfg) {
  WiFi.persistent(false);
  netApply(cfg);
  startServices();
}

void netLoop() {
  if (staWanted) {
    bool up = WiFi.status() == WL_CONNECTED;
    if (up) {
      staSinceMs = millis();
      stopAp();
    } else if (millis() - staSinceMs > STA_GRACE_MS) {
      startAp();  // home Wi-Fi unreachable: stay usable through the access point
    }
  }
  server.handleClient();
  if (otaUp) ArduinoOTA.handle();
}

void netInfo(char* out, size_t n) {
  if (WiFi.status() == WL_CONNECTED) {
    snprintf(out, n, "http://%s", WiFi.localIP().toString().c_str());
  } else if (apActive) {
    snprintf(out, n, "AP %s  %s", NET_AP_SSID, WiFi.softAPIP().toString().c_str());
  } else {
    snprintf(out, n, "...");
  }
}

WifiState netState() {
  if (!staWanted) return WifiState::AccessPoint;
  if (WiFi.status() == WL_CONNECTED) return WifiState::Connected;
  return millis() - staApplyMs < STA_CONNECT_MS ? WifiState::Connecting : WifiState::Failed;
}

void netScanStart() {
  if (WiFi.getMode() == WIFI_AP) WiFi.mode(WIFI_AP_STA);
  WiFi.scanDelete();
  WiFi.scanNetworks(true);  // in the background, so the screen stays usable
}

int netScanResult(WifiNet* out, int max) {
  int found = WiFi.scanComplete();
  if (found == WIFI_SCAN_RUNNING) return -1;
  int n = 0;
  // The driver sorts by signal strength, strongest first.
  for (int i = 0; i < found && n < max; i++) {
    String ssid = WiFi.SSID(i);
    if (ssid.isEmpty()) continue;
    bool dup = false;
    for (int k = 0; k < n; k++) dup |= ssid == out[k].ssid;
    if (dup) continue;
    snprintf(out[n].ssid, sizeof out[n].ssid, "%s", ssid.c_str());
    int rssi = WiFi.RSSI(i);
    out[n].rssi = int8_t(rssi < -127 ? -127 : rssi > 0 ? 0 : rssi);
    out[n].secure = WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
    n++;
  }
  WiFi.scanDelete();
  return n;
}

void netDeviceInfo(DeviceInfo& info) {
  info.heapKb = ESP.getFreeHeap() / 1024;
  info.psramKb = ESP.getFreePsram() / 1024;
  info.uptimeS = millis() / 1000;
  int rssi = WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0;
  info.rssi = int8_t(rssi < -127 ? -127 : rssi > 0 ? 0 : rssi);
  snprintf(info.mac, sizeof info.mac, "%s", WiFi.macAddress().c_str());
}
