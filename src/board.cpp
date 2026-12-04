#include "board.h"

#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <lvgl.h>

#include "board_config.h"

namespace {

class Display : public lgfx::LGFX_Device {
#if BOARD_PANEL == 2
  lgfx::Panel_ILI9488 panel_;
#else
  lgfx::Panel_ST7796 panel_;
#endif
#if BOARD_BUS == 2
  lgfx::Bus_Parallel8 bus_;
#else
  lgfx::Bus_SPI bus_;
#endif
  lgfx::Light_PWM light_;
#if BOARD_TOUCH == 1
  lgfx::Touch_FT5x06 touch_;
#elif BOARD_TOUCH == 2
  lgfx::Touch_GT911 touch_;
#elif BOARD_TOUCH == 3
  lgfx::Touch_XPT2046 touch_;
#endif

 public:
  Display() {
    {
      auto cfg = bus_.config();
#if BOARD_BUS == 2
      cfg.freq_write = 20000000;
      cfg.pin_wr = LCD_PIN_WR;
      cfg.pin_rd = LCD_PIN_RD;
      cfg.pin_rs = LCD_PIN_DC;
      cfg.pin_d0 = LCD_PIN_D0;
      cfg.pin_d1 = LCD_PIN_D1;
      cfg.pin_d2 = LCD_PIN_D2;
      cfg.pin_d3 = LCD_PIN_D3;
      cfg.pin_d4 = LCD_PIN_D4;
      cfg.pin_d5 = LCD_PIN_D5;
      cfg.pin_d6 = LCD_PIN_D6;
      cfg.pin_d7 = LCD_PIN_D7;
#else
      cfg.spi_host = SPI2_HOST;
      cfg.spi_mode = 0;
      cfg.freq_write = LCD_SPI_HZ;
      cfg.freq_read = 16000000;
      cfg.spi_3wire = false;
      cfg.use_lock = true;
      cfg.dma_channel = SPI_DMA_CH_AUTO;
      cfg.pin_sclk = LCD_PIN_SCLK;
      cfg.pin_mosi = LCD_PIN_MOSI;
      cfg.pin_miso = LCD_PIN_MISO;
      cfg.pin_dc = LCD_PIN_DC;
#endif
      bus_.config(cfg);
      panel_.setBus(&bus_);
    }
    {
      auto cfg = panel_.config();
      cfg.pin_cs = LCD_PIN_CS;
      cfg.pin_rst = LCD_PIN_RST;
      cfg.pin_busy = -1;
      cfg.panel_width = 320;
      cfg.panel_height = 480;
      cfg.offset_x = 0;
      cfg.offset_y = 0;
      cfg.offset_rotation = 0;
      cfg.readable = false;
      cfg.invert = BOARD_INVERT_COLORS;
      cfg.rgb_order = BOARD_BGR_ORDER ? false : true;
      cfg.dlen_16bit = false;
      cfg.bus_shared = true;
      panel_.config(cfg);
    }
    if (LCD_PIN_BL >= 0) {
      auto cfg = light_.config();
      cfg.pin_bl = LCD_PIN_BL;
      cfg.invert = false;
      cfg.freq = 12000;
      cfg.pwm_channel = 7;
      light_.config(cfg);
      panel_.setLight(&light_);
    }
#if BOARD_TOUCH == 1 || BOARD_TOUCH == 2
    {
      auto cfg = touch_.config();
      cfg.x_min = 0;
      cfg.x_max = 319;
      cfg.y_min = 0;
      cfg.y_max = 479;
      cfg.pin_int = TOUCH_PIN_INT;
      cfg.pin_rst = TOUCH_PIN_RST;
      cfg.bus_shared = false;
      cfg.offset_rotation = TOUCH_ROTATION_OFFSET;
      cfg.i2c_port = 0;
      cfg.pin_sda = TOUCH_PIN_SDA;
      cfg.pin_scl = TOUCH_PIN_SCL;
      cfg.freq = 400000;
      touch_.config(cfg);
      panel_.setTouch(&touch_);
    }
#elif BOARD_TOUCH == 3
    {
      auto cfg = touch_.config();
      cfg.x_min = 300;
      cfg.x_max = 3900;
      cfg.y_min = 200;
      cfg.y_max = 3700;
      cfg.pin_int = TOUCH_PIN_INT;
      cfg.bus_shared = true;
      cfg.offset_rotation = TOUCH_ROTATION_OFFSET;
      cfg.spi_host = SPI2_HOST;
      cfg.freq = 1000000;
      cfg.pin_sclk = LCD_PIN_SCLK;
      cfg.pin_mosi = LCD_PIN_MOSI;
      cfg.pin_miso = LCD_PIN_MISO;
      cfg.pin_cs = TOUCH_PIN_CS;
      touch_.config(cfg);
      panel_.setTouch(&touch_);
    }
#endif
    setPanel(&panel_);
  }
};

Display lcd;

const int W = 480;
const int H = 320;
lv_disp_draw_buf_t drawBuf;
lv_color_t pixels[W * 40];
lv_disp_drv_t dispDrv;
lv_indev_drv_t indevDrv;

void flush(lv_disp_drv_t* drv, const lv_area_t* area, lv_color_t* px) {
  int32_t w = area->x2 - area->x1 + 1;
  int32_t h = area->y2 - area->y1 + 1;
  lcd.startWrite();
  lcd.setAddrWindow(area->x1, area->y1, w, h);
  lcd.writePixels((lgfx::rgb565_t*)&px->full, w * h);
  lcd.endWrite();
  lv_disp_flush_ready(drv);
}

void readTouch(lv_indev_drv_t*, lv_indev_data_t* data) {
#if BOARD_TOUCH != 0
  int32_t x = 0, y = 0;
  if (lcd.getTouch(&x, &y)) {
    data->state = LV_INDEV_STATE_PR;
    data->point.x = lv_coord_t(x);
    data->point.y = lv_coord_t(y);
    return;
  }
#endif
  data->state = LV_INDEV_STATE_REL;
}

}  // namespace

void boardInit() {
  lcd.init();
  lcd.setRotation(BOARD_ROTATION);
  lcd.fillScreen(0);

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
  lcd.setBrightness(uint8_t(percent * 255 / 100));
}
