#include "board.h"

#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include <Wire.h>
#include <lvgl.h>

#include "board_config.h"

namespace {

const int W = 480;
const int H = 320;
const int PANEL_W = 320;
const int PANEL_H = 480;
const int BL_CHANNEL = 0;

// This panel ignores partial windows in QSPI mode. LVGL therefore draws into
// a full-frame canvas (in PSRAM) that goes to the panel in one piece.
Arduino_DataBus* bus = nullptr;
Arduino_GFX* panel = nullptr;
Arduino_Canvas* canvas = nullptr;

lv_disp_draw_buf_t drawBuf;
lv_color_t pixels[W * 40];
lv_disp_drv_t dispDrv;
lv_indev_drv_t indevDrv;

void flush(lv_disp_drv_t* drv, const lv_area_t* area, lv_color_t* px) {
  int32_t w = area->x2 - area->x1 + 1;
  int32_t h = area->y2 - area->y1 + 1;
  canvas->draw16bitRGBBitmap(area->x1, area->y1, (uint16_t*)px, w, h);
  if (lv_disp_flush_is_last(drv)) canvas->flush();
  lv_disp_flush_ready(drv);
}

// Reads the first touch point in panel (portrait) coordinates.
bool touchRaw(int& x, int& y) {
  static const uint8_t cmd[8] = {0xB5, 0xAB, 0xA5, 0x5A, 0x00, 0x00, 0x00, 0x08};
  uint8_t buf[8] = {0};
  Wire.beginTransmission(TOUCH_I2C_ADDR);
  Wire.write(cmd, sizeof cmd);
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom(TOUCH_I2C_ADDR, int(sizeof buf)) != int(sizeof buf)) return false;
  for (size_t i = 0; i < sizeof buf; i++) buf[i] = uint8_t(Wire.read());

  // buf[0] = gesture, buf[1] = number of fingers.
  if (buf[0] != 0 || buf[1] == 0 || buf[1] > 5) return false;
  x = ((buf[2] & 0x0F) << 8) | buf[3];
  y = ((buf[4] & 0x0F) << 8) | buf[5];
  return x <= 4000 && y <= 4000;
}

void readTouch(lv_indev_drv_t*, lv_indev_data_t* data) {
  static lv_point_t last = {0, 0};
  int rx, ry;
  if (touchRaw(rx, ry)) {
    long px = map(constrain(rx, TOUCH_X_MIN, TOUCH_X_MAX), TOUCH_X_MIN, TOUCH_X_MAX, 0, PANEL_W - 1);
    long py = map(constrain(ry, TOUCH_Y_MIN, TOUCH_Y_MAX), TOUCH_Y_MIN, TOUCH_Y_MAX, 0, PANEL_H - 1);
    if (BOARD_ROTATION == 3) {
      last.x = lv_coord_t(PANEL_H - 1 - py);
      last.y = lv_coord_t(px);
    } else {
      last.x = lv_coord_t(py);
      last.y = lv_coord_t(PANEL_W - 1 - px);
    }
    data->state = LV_INDEV_STATE_PR;
  } else {
    data->state = LV_INDEV_STATE_REL;
  }
  data->point = last;
}

}  // namespace

void boardInit() {
  bus = new Arduino_ESP32QSPI(LCD_PIN_CS, LCD_PIN_SCK, LCD_PIN_D0, LCD_PIN_D1, LCD_PIN_D2, LCD_PIN_D3);
  panel = new Arduino_AXS15231B(bus, GFX_NOT_DEFINED, 0, false, PANEL_W, PANEL_H);
  canvas = new Arduino_Canvas(PANEL_W, PANEL_H, panel, 0, 0, BOARD_ROTATION);
  if (!canvas->begin(LCD_QSPI_HZ)) {
    Serial.println("Display init failed (is PSRAM enabled?)");
  }
  canvas->fillScreen(0);
  canvas->flush();

  ledcSetup(BL_CHANNEL, 5000, 8);
  ledcAttachPin(LCD_PIN_BL, BL_CHANNEL);
  ledcWrite(BL_CHANNEL, 255);

  Wire.begin(TOUCH_PIN_SDA, TOUCH_PIN_SCL, 400000);

  lv_init();
  lv_disp_draw_buf_init(&drawBuf, pixels, nullptr, W * 40);
  lv_disp_drv_init(&dispDrv);
  dispDrv.hor_res = W;
  dispDrv.ver_res = H;
  dispDrv.flush_cb = flush;
  dispDrv.draw_buf = &drawBuf;
  lv_disp_drv_register(&dispDrv);

  lv_indev_drv_init(&indevDrv);
  indevDrv.type = LV_INDEV_TYPE_POINTER;
  indevDrv.read_cb = readTouch;
  lv_indev_drv_register(&indevDrv);
}

void boardSetBrightness(uint8_t percent) {
  if (percent > 100) percent = 100;
  if (percent < 5) percent = 5;
  ledcWrite(BL_CHANNEL, uint32_t(percent) * 255 / 100);
}
