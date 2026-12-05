// LVGL 8.4 configuration. Anything not set here keeps LVGL's default.
#ifndef LV_CONF_H
#define LV_CONF_H

#define LV_COLOR_DEPTH 16
#define LV_COLOR_16_SWAP 0

#define LV_MEM_CUSTOM 0
#define LV_MEM_SIZE (72U * 1024U)

#define LV_DISP_DEF_REFR_PERIOD 20
#define LV_INDEV_DEF_READ_PERIOD 20

#ifdef SLOTCAR_SIM
#define LV_TICK_CUSTOM 0
#else
#define LV_TICK_CUSTOM 1
#define LV_TICK_CUSTOM_INCLUDE "Arduino.h"
#define LV_TICK_CUSTOM_SYS_TIME_EXPR (millis())
#endif

#define LV_USE_LOG 0
#define LV_USE_ASSERT_NULL 1
#define LV_USE_ASSERT_MALLOC 1

// Built-in fonts supply the LV_SYMBOL_* icons (fallback of the font_ui_* fonts).
#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_MONTSERRAT_18 1
#define LV_FONT_MONTSERRAT_24 1
#define LV_FONT_MONTSERRAT_40 0
// UI fonts with Latin-1 glyphs (umlauts) and the Hangul used by the Korean
// texts, see tools/gen_fonts.py.
#define LV_FONT_CUSTOM_DECLARE \
  LV_FONT_DECLARE(font_ui_14) LV_FONT_DECLARE(font_ui_18) LV_FONT_DECLARE(font_ui_24) LV_FONT_DECLARE(font_icons_44)
#define LV_FONT_DEFAULT &font_ui_18

#define LV_USE_THEME_DEFAULT 1
#define LV_THEME_DEFAULT_DARK 1
#define LV_THEME_DEFAULT_GROW 0
#define LV_THEME_DEFAULT_TRANSITION_TIME 0

// Widgets that the UI does not use.
#define LV_USE_ANIMIMG 0
#define LV_USE_CALENDAR 0
#define LV_USE_CHART 0
#define LV_USE_COLORWHEEL 0
#define LV_USE_IMGBTN 0
#define LV_USE_LED 0
#define LV_USE_METER 0
#define LV_USE_SPAN 0
#define LV_USE_SPINBOX 0
#define LV_USE_SPINNER 0
#define LV_USE_TABVIEW 0
#define LV_USE_TILEVIEW 0
#define LV_USE_WIN 0
#define LV_USE_MENU 0
#define LV_USE_CANVAS 0
#define LV_USE_ARC 0
#define LV_USE_ROLLER 0
#define LV_USE_TABLE 0
#define LV_BUILD_EXAMPLES 0

#endif
