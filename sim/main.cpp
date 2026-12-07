// Host renderer: draws every screen into an image file, without hardware.
// Build and run with sim/run.sh. Output: sim/out/*.ppm (and PNG via Pillow).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>

#include "app.h"
#include "lvgl.h"
#include "ui.h"

static const int W = 480, H = 320;
static lv_color_t fb[W * H];
static uint32_t now = 100000;

static void flush(lv_disp_drv_t* drv, const lv_area_t* a, lv_color_t* px) {
  for (int y = a->y1; y <= a->y2; y++)
    for (int x = a->x1; x <= a->x2; x++) fb[y * W + x] = *px++;
  lv_disp_flush_ready(drv);
}

struct SimPlatform : Platform {
  void saveConfig(const Config&) override {}
  void setBrightness(uint8_t) override {}
  void wifiApply(const Config&) override {}
  void netInfo(char* out, size_t n) override { snprintf(out, n, "http://192.168.1.42"); }
  WifiState wifiState() override { return WifiState::Connected; }
  void wifiScanStart() override {}
  int wifiScanResult(WifiNet* out, int max) override {
    const WifiNet found[] = {{"FRITZ!Box 7590", -48, true}, {"Gastnetz", -63, false},
                             {"Nachbar-WLAN", -71, true}, {"Werkstatt", -84, true}};
    int n = 0;
    for (; n < 4 && n < max; n++) out[n] = found[n];
    return n;
  }
  void deviceInfo(DeviceInfo& info) override {
    info.heapKb = 182; info.psramKb = 7640; info.uptimeS = 5025; info.rssi = -48;
    snprintf(info.mac, sizeof info.mac, "AA:BB:CC:12:34:56");
  }
  const char* firmwareVersion() override { return "sim"; }
};

static void cuWrite(const char*, size_t, void*) {}

static void feedFrame(const std::string& body) {
  std::string f = body;
  f += char('0' + cu::checksum(f.data() + 1, f.size() - 1));
  for (char c : f) app.link.feed(c, now);
  app.link.feed('$', now);
}
static void status(int start, int mode = 0) {
  std::string f = "?:";
  const int fuel[8] = {14, 9, 12, 4, 15, 15, 0, 0};
  for (int i = 0; i < 8; i++) f += char('0' + fuel[i]);
  f += char('0' + start);
  f += char('0' + mode);
  f += "006";
  feedFrame(f);
}
static void lap(int car, uint32_t ts) {
  std::string f = "?";
  f += char('0' + car + 1);
  static const int sh[8] = {24, 28, 16, 20, 8, 12, 0, 4};
  for (int s : sh) f += char('0' + ((ts >> s) & 0xF));
  f += '1';
  feedFrame(f);
}

static int cuStart = 0, cuMode = 0;
static void run(uint32_t ms) {
  for (uint32_t t = 0; t < ms; t += 10) {
    now += 10;
    lv_tick_inc(10);
    status(cuStart, cuMode);
    appLoop(now);
    lv_timer_handler();
  }
}

static void shot(const char* name) {
  run(150);
  lv_obj_invalidate(lv_scr_act());
  lv_refr_now(NULL);
  char path[256];
  snprintf(path, sizeof path, "sim/out/%s.ppm", name);
  FILE* f = fopen(path, "wb");
  if (!f) { perror(path); exit(1); }
  fprintf(f, "P6\n%d %d\n255\n", W, H);
  for (int i = 0; i < W * H; i++) {
    lv_color32_t c;
    c.full = lv_color_to32(fb[i]);
    fputc(c.ch.red, f); fputc(c.ch.green, f); fputc(c.ch.blue, f);
  }
  fclose(f);
  printf("wrote %s\n", path);
}

static void countdown() {
  // The engine presses start twice; play the CU's side of that.
  cuStart = 0; run(100);
  cuStart = 1; run(1800);
}

int main(int argc, char** argv) {
  uint8_t lang = LANG_DE;
  if (argc > 1 && !strcmp(argv[1], "en")) lang = LANG_EN;
  if (argc > 1 && !strcmp(argv[1], "ko")) lang = LANG_KO;
  lv_init();
  static lv_disp_draw_buf_t draw;
  static lv_color_t buf[W * 40];
  lv_disp_draw_buf_init(&draw, buf, NULL, W * 40);
  static lv_disp_drv_t drv;
  lv_disp_drv_init(&drv);
  drv.hor_res = W; drv.ver_res = H; drv.flush_cb = flush; drv.draw_buf = &draw;
  lv_disp_drv_register(&drv);

  static SimPlatform platform;
  configDefaults(app.cfg);
  app.cfg.lang = lang;
  Config& c = app.cfg;
  snprintf(c.drivers[2].name, sizeof c.drivers[2].name, "Lena");
  snprintf(c.drivers[3].name, sizeof c.drivers[3].name, "Max");
  snprintf(c.drivers[4].name, sizeof c.drivers[4].name, "Opa");
  c.driverCount = 5;
  snprintf(c.tracks[0].name, sizeof c.tracks[0].name, "Wohnzimmer GP");
  snprintf(c.tracks[1].name, sizeof c.tracks[1].name, "Keller-Ring");
  c.tracks[1].recordMs = 5873;
  snprintf(c.tracks[1].recordBy, sizeof c.tracks[1].recordBy, "Mama");
  c.trackCount = 2;
  for (int i = 0; i < 4; i++) c.slotDriver[i] = int8_t(i);
  snprintf(c.wifiSsid, sizeof c.wifiSsid, "FRITZ!Box 7590");
  appInit(&platform, cuWrite);
  uiInit();
  std::string sfx = lang == LANG_EN ? "_en" : lang == LANG_KO ? "_ko" : "";
  auto name = [&](const char* n) { static std::string s; s = n + sfx; return s.c_str(); };

  shot(name("01_home"));
  uiShowSetup(true);   shot(name("02_race_setup"));
  uiShowDrivers();     shot(name("03_drivers"));
  uiShowDrivers(); run(50);
  uiShowNameEditor();  shot(name("04_name_editor"));
  uiSelectSettingsTab(0); uiShowSettings(); shot(name("09_settings"));
  uiSelectSettingsTab(1); uiShowSettings(); shot(name("17_settings_system"));
  uiSelectSettingsTab(2); uiShowSettings(); shot(name("18_settings_language"));
  uiSelectSettingsTab(3); uiShowSettings(); shot(name("19_settings_about"));
  uiSelectSettingsTab(0);
  uiShowWifi(); run(400); shot(name("10_wifi"));
  uiShowDisplayTest(0); shot(name("20_display_test_colour"));
  uiShowDisplayTest(5); shot(name("21_display_test_touch"));
  // A note fades after two seconds, so take the picture right away.
  uiShowDrivers(); run(300); uiShowNote(); shot(name("22_note"));
  run(3000);

  // Race: 4 drivers, 10 laps.
  c.raceMode = MODE_LAPS; c.raceLaps = 10;
  appStartSession(MODE_LAPS);
  uiShowLive();
  countdown();
  cuStart = 4; run(300);
  shot(name("05_start_lights"));
  cuStart = 0; run(200);
  const uint32_t lapMs[4] = {6412, 6530, 7102, 6845};
  uint32_t ts[4] = {900, 1100, 1300, 1500};
  for (int i = 0; i < 4; i++) lap(i, ts[i]);
  for (int n = 0; n < 6; n++) {
    for (int i = 0; i < 4; i++) {
      if (i == 2 && n == 5) continue;  // Lena is a lap down
      ts[i] += lapMs[i] + uint32_t((n * 37 + i * 91) % 300) - 150;
      lap(i, ts[i]);
    }
    run(6500);
  }
  shot(name("06_live_race"));
  // Finish the race.
  for (int n = 0; n < 5; n++) {
    for (int i = 0; i < 4; i++) {
      ts[i] += lapMs[i] + uint32_t((n * 53 + i * 31) % 300) - 150;
      lap(i, ts[i]);
    }
    run(6500);
  }
  shot(name("07_results"));
  uiShowRecords();     shot(name("08_records"));
  uiSelectLayout(1, false);  uiShowLayouts(); shot(name("13_track_idea"));
  uiSelectLayout(10, false); uiShowLayouts(); shot(name("14_track_idea_bridge"));
  uiSelectLayout(14, false); uiShowLayouts(); shot(name("15_track_idea_looping"));
  uiSelectLayout(9, true);   uiShowLayouts(); shot(name("16_track_idea_parts"));
  uiSelectLayout(10, false, true);      uiShowLayouts(); shot(name("23_track_idea_3d"));
  uiSelectLayout(14, false, true, 50);  uiShowLayouts(); shot(name("24_track_idea_3d_looping"));
  uiSelectLayout(1, false, true, 320);  uiShowLayouts(); shot(name("25_track_idea_3d_turned"));
  uiSelectLayout(0, false);

  // Practice with fuel display.
  c.showFuel = true; cuMode = cu::MODE_FUEL;
  appEndSession();
  appStartSession(MODE_PRACTICE);
  uiShowLive();
  run(100);
  for (int i = 0; i < 3; i++) lap(i, 500 + i * 100);
  for (int i = 0; i < 3; i++) lap(i, 7000 + i * 400);
  run(3000);
  shot(name("11_practice_fuel"));
  return 0;
}
