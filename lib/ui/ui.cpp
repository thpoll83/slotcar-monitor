#include "ui.h"

#include "layout_data.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(ESP32)
#include <esp_heap_caps.h>
#endif

#include "app.h"
#include "fmt.h"
#include "lvgl.h"

LV_FONT_DECLARE(font_ui_14)
LV_FONT_DECLARE(font_ui_18)
LV_FONT_DECLARE(font_ui_24)
LV_FONT_DECLARE(font_icons_44)

namespace {

const int W = 480;
const int H = 320;
const int HEADER_H = 50;
// Buttons are at least 42 pixels high (6.4 mm on this panel), and a tap up to
// TAP_MARGIN pixels outside a button still counts.
const int BTN_H = 42;
const int TAP_MARGIN = 6;

// Home screen icons in font_icons_44 (Font Awesome code points).
#define ICON_FLAG "\xEF\x84\x9E"
#define ICON_STOPWATCH "\xEF\x8B\xB2"
#define ICON_TROPHY "\xEF\x82\x91"
#define ICON_COMPASS "\xEF\x95\xA8"
#define ICON_DRIVER "\xEF\x93\xBB"
#define ICON_ROAD "\xEF\x80\x98"
#define ICON_WIFI "\xEF\x87\xAB"
#define ICON_COG "\xEF\x80\x93"

const uint32_t COL_BG = 0x0f1318;
const uint32_t COL_PANEL = 0x1b222b;
const uint32_t COL_PANEL2 = 0x262f3a;
const uint32_t COL_ACCENT = 0xe10600;
const uint32_t COL_TEXT = 0xf2f4f7;
const uint32_t COL_DIM = 0x8a96a3;
const uint32_t COL_BEST = 0xc66bff;
const uint32_t COL_OK = 0x35c26b;
const uint32_t COL_LIGHT_OFF = 0x3a1414;
const uint32_t COL_WARN = 0xfdd835;

// Screens fade in. Short, because the panel redraws the full frame over QSPI.
const uint32_t FADE_MS = 120;
// A note stays this long, then fades out.
const uint32_t NOTE_MS = 2000;

// Controller colours, 1..6.
const uint32_t SLOT_COLORS[MAX_SLOTS] = {0xe53935, 0x1e88e5, 0xfdd835, 0x43a047, 0xfb8c00, 0xeceff1};

enum Screen { SCR_NONE, SCR_HOME, SCR_LIST, SCR_EDIT, SCR_SETUP, SCR_LIVE, SCR_RESULTS, SCR_RECORDS,
              SCR_SETTINGS, SCR_WIFI, SCR_LAYOUT, SCR_TEST };
Screen current = SCR_NONE;

lv_color_t C(uint32_t hex) { return lv_color_hex(hex); }
void* asPtr(int v) { return (void*)(intptr_t)v; }
int asInt(void* p) { return int((intptr_t)p); }

// ---------------------------------------------------------------- helpers

// The new screen appears at once under a dark cover that fades away. The cover
// is one object on the top layer, so quick taps cannot catch a half-loaded
// screen (lv_scr_load_anim crashes when a second load interrupts the first).
lv_obj_t* fadeCover = nullptr;

void show(lv_obj_t* scr, Screen id) {
  lv_obj_t* old = lv_scr_act();
  current = id;
  lv_scr_load(scr);
  if (!old || old == scr) return;
  lv_obj_del_async(old);
  if (fadeCover) lv_obj_del(fadeCover);
  lv_obj_t* c = lv_obj_create(lv_layer_top());
  fadeCover = c;
  lv_obj_add_event_cb(
      c,
      [](lv_event_t* e) {
        if (lv_event_get_target(e) == fadeCover) fadeCover = nullptr;
      },
      LV_EVENT_DELETE, nullptr);
  lv_obj_set_pos(c, 0, 0);
  lv_obj_set_size(c, W, H);
  lv_obj_set_style_bg_color(c, lv_color_hex(COL_BG), 0);
  lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(c, 0, 0);
  lv_obj_set_style_radius(c, 0, 0);
  lv_obj_set_style_opa(c, LV_OPA_70, 0);
  lv_obj_clear_flag(c, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_clear_flag(c, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_move_background(c);  // below a note or a message box
  lv_obj_fade_out(c, FADE_MS, 0);
  lv_obj_del_delayed(c, FADE_MS + 30);
}

lv_obj_t* newScreen() {
  lv_obj_t* scr = lv_obj_create(NULL);
  lv_obj_set_style_bg_color(scr, C(COL_BG), 0);
  lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
  lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
  return scr;
}

lv_obj_t* label(lv_obj_t* parent, const char* text, const lv_font_t* font, uint32_t color, int x,
                int y) {
  lv_obj_t* l = lv_label_create(parent);
  lv_label_set_text(l, text);
  lv_obj_set_style_text_font(l, font, 0);
  lv_obj_set_style_text_color(l, C(color), 0);
  lv_obj_set_pos(l, x, y);
  return l;
}

// Fixed-width, single-line label.
lv_obj_t* cell(lv_obj_t* parent, const lv_font_t* font, uint32_t color, int x, int y, int w,
               lv_text_align_t align) {
  lv_obj_t* l = label(parent, "", font, color, x, y);
  lv_label_set_long_mode(l, LV_LABEL_LONG_CLIP);
  lv_obj_set_width(l, w);
  lv_obj_set_style_text_align(l, align, 0);
  return l;
}

lv_obj_t* button(lv_obj_t* parent, const char* text, int x, int y, int w, int h, lv_event_cb_t cb,
                 void* user = nullptr, uint32_t color = COL_PANEL2) {
  lv_obj_t* b = lv_btn_create(parent);
  lv_obj_set_pos(b, x, y);
  lv_obj_set_size(b, w, h);
  lv_obj_set_style_bg_color(b, C(color), 0);
  lv_obj_set_style_shadow_width(b, 0, 0);
  lv_obj_set_style_radius(b, 10, 0);
  lv_obj_set_style_pad_all(b, 0, 0);
  lv_obj_set_ext_click_area(b, TAP_MARGIN);
  if (cb) lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, user);
  lv_obj_t* l = lv_label_create(b);
  lv_label_set_text(l, text);
  lv_obj_set_style_text_color(l, C(COL_TEXT), 0);
  lv_obj_center(l);
  return b;
}

void setButtonText(lv_obj_t* btn, const char* text) {
  lv_label_set_text(lv_obj_get_child(btn, 0), text);
}

lv_obj_t* panel(lv_obj_t* parent, int x, int y, int w, int h, uint32_t color = COL_PANEL) {
  lv_obj_t* p = lv_obj_create(parent);
  lv_obj_set_pos(p, x, y);
  lv_obj_set_size(p, w, h);
  lv_obj_set_style_bg_color(p, C(color), 0);
  lv_obj_set_style_bg_opa(p, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(p, 0, 0);
  lv_obj_set_style_radius(p, 10, 0);
  lv_obj_set_style_pad_all(p, 0, 0);
  lv_obj_clear_flag(p, LV_OBJ_FLAG_SCROLLABLE);
  return p;
}

// Decoration inside a tappable row: the tap goes to the row.
lv_obj_t* passive(lv_obj_t* o) {
  lv_obj_clear_flag(o, LV_OBJ_FLAG_CLICKABLE);
  return o;
}

// Header bar: back button at the left, title in the centre. Every screen below
// Home uses it. Returns the bar so callers can add buttons at the right.
lv_obj_t* header(lv_obj_t* scr, const char* title, lv_event_cb_t back) {
  lv_obj_t* bar = panel(scr, 0, 0, W, HEADER_H, COL_PANEL);
  lv_obj_set_style_radius(bar, 0, 0);
  button(bar, LV_SYMBOL_LEFT, 4, 4, 68, BTN_H, back);
  lv_obj_t* t = label(bar, title, &font_ui_18, COL_TEXT, 0, 0);
  lv_obj_align(t, LV_ALIGN_CENTER, 0, 0);
  return bar;
}

// Scrollable column below the header.
lv_obj_t* column(lv_obj_t* scr, int top = HEADER_H) {
  lv_obj_t* c = lv_obj_create(scr);
  lv_obj_set_pos(c, 0, top);
  lv_obj_set_size(c, W, H - top);
  lv_obj_set_style_bg_opa(c, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(c, 0, 0);
  lv_obj_set_style_radius(c, 0, 0);
  lv_obj_set_style_pad_all(c, 6, 0);
  lv_obj_set_style_pad_row(c, 6, 0);
  lv_obj_set_flex_flow(c, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_scroll_dir(c, LV_DIR_VER);
  return c;
}

lv_obj_t* row(lv_obj_t* col, int h = 54) {
  lv_obj_t* r = lv_obj_create(col);
  lv_obj_set_size(r, W - 12, h);
  lv_obj_set_style_bg_color(r, C(COL_PANEL), 0);
  lv_obj_set_style_border_width(r, 0, 0);
  lv_obj_set_style_radius(r, 10, 0);
  lv_obj_set_style_pad_all(r, 0, 0);
  lv_obj_clear_flag(r, LV_OBJ_FLAG_SCROLLABLE);
  return r;
}

// Short message at the bottom of the screen. It needs no tap and fades out
// after NOTE_MS. Use toast() for messages the user must read.
lv_obj_t* noteObj = nullptr;
void note(const char* text, uint32_t color = COL_PANEL2) {
  if (noteObj) lv_obj_del(noteObj);
  lv_obj_t* n = lv_obj_create(lv_layer_top());
  noteObj = n;
  lv_obj_add_event_cb(
      n,
      [](lv_event_t* e) {
        if (lv_event_get_target(e) == noteObj) noteObj = nullptr;
      },
      LV_EVENT_DELETE, nullptr);
  lv_obj_set_size(n, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
  lv_obj_set_style_bg_color(n, C(color), 0);
  lv_obj_set_style_bg_opa(n, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(n, 1, 0);
  lv_obj_set_style_border_color(n, C(COL_TEXT), 0);
  lv_obj_set_style_border_opa(n, LV_OPA_30, 0);
  lv_obj_set_style_radius(n, 20, 0);
  lv_obj_set_style_pad_hor(n, 20, 0);
  lv_obj_set_style_pad_ver(n, 9, 0);
  lv_obj_clear_flag(n, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_clear_flag(n, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_t* l = lv_label_create(n);
  lv_label_set_text(l, text);
  lv_obj_set_style_text_font(l, &font_ui_18, 0);
  lv_obj_set_style_text_color(l, C(color == COL_WARN ? 0x101010 : COL_TEXT), 0);
  lv_obj_align(n, LV_ALIGN_BOTTOM_MID, 0, -12);
  lv_obj_fade_out(n, 300, NOTE_MS);
  lv_obj_del_delayed(n, NOTE_MS + 350);
}

// Four bars for the signal strength. (x, y) is the bottom left corner.
void signalBars(lv_obj_t* parent, int x, int y, int rssi) {
  int level = rssi >= -55 ? 4 : rssi >= -67 ? 3 : rssi >= -78 ? 2 : 1;
  for (int i = 0; i < 4; i++) {
    int h = 5 + i * 4;
    lv_obj_t* b = passive(panel(parent, x + i * 6, y - h, 4, h, i < level ? COL_TEXT : 0x44505d));
    lv_obj_set_style_radius(b, 1, 0);
  }
}

// Small padlock. (x, y) is the top left corner, 10 x 14 pixels.
void padlock(lv_obj_t* parent, int x, int y) {
  lv_obj_t* shackle = passive(panel(parent, x + 1, y, 8, 10, COL_PANEL));
  lv_obj_set_style_bg_opa(shackle, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(shackle, 2, 0);
  lv_obj_set_style_border_color(shackle, C(COL_DIM), 0);
  lv_obj_set_style_radius(shackle, 4, 0);
  lv_obj_t* body = passive(panel(parent, x, y + 6, 10, 8, COL_DIM));
  lv_obj_set_style_radius(body, 2, 0);
}

void toast(const char* text) {
  static const char* btns[2];
  btns[0] = T(S_OK);
  btns[1] = "";
  lv_obj_t* m = lv_msgbox_create(NULL, NULL, text, btns, false);
  lv_obj_set_width(m, 340);
  lv_obj_center(m);
  lv_obj_add_event_cb(
      m, [](lv_event_t* e) { lv_msgbox_close(lv_event_get_current_target(e)); },
      LV_EVENT_VALUE_CHANGED, nullptr);
}

void (*confirmYes)(int) = nullptr;
int confirmArg = 0;
void confirm(const char* text, void (*yes)(int), int arg) {
  static const char* btns[3];
  btns[0] = T(S_YES);
  btns[1] = T(S_NO);
  btns[2] = "";
  confirmYes = yes;
  confirmArg = arg;
  lv_obj_t* m = lv_msgbox_create(NULL, NULL, text, btns, false);
  lv_obj_set_width(m, 340);
  lv_obj_center(m);
  lv_obj_add_event_cb(
      m,
      [](lv_event_t* e) {
        lv_obj_t* box = lv_event_get_current_target(e);
        bool yes = lv_msgbox_get_active_btn(box) == 0;
        lv_msgbox_close(box);
        if (yes && confirmYes) confirmYes(confirmArg);
      },
      LV_EVENT_VALUE_CHANGED, nullptr);
}

void backHome(lv_event_t*) { uiShowHome(); }

// ---------------------------------------------------------------- home

struct {
  lv_obj_t* cuDot;
  lv_obj_t* cuText;
  lv_obj_t* wifi;
  lv_obj_t* net;
} home;

bool wifiFromSettings = false;  // where the back button of the Wi-Fi screen leads

uint32_t wifiColor(WifiState st) {
  return st == WifiState::Connected ? COL_OK
         : st == WifiState::Connecting ? COL_WARN
         : st == WifiState::Failed ? COL_ACCENT : COL_DIM;
}

void homeRefresh() {
  bool ok = app.link.connected(app.nowMs);
  lv_obj_set_style_bg_color(home.cuDot, C(ok ? COL_OK : COL_ACCENT), 0);
  lv_label_set_text(home.cuText, T(ok ? S_CU_OK : S_CU_OFF));
  lv_obj_align_to(home.cuDot, home.cuText, LV_ALIGN_OUT_LEFT_MID, -6, 0);
  char buf[64] = "";
  if (app.platform) {
    app.platform->netInfo(buf, sizeof buf);
    lv_obj_set_style_text_color(home.wifi, C(wifiColor(app.platform->wifiState())), 0);
  }
  lv_label_set_text(home.net, buf);
}

// Tile with a racing icon and its name. Eight of them fill the home screen,
// 4 x 2.
void tile(lv_obj_t* scr, int index, const char* icon, StrId text, lv_event_cb_t cb, uint32_t top,
          uint32_t bottom, uint32_t ink = COL_TEXT) {
  const int cellW = W / 4, tw = 112, th = 120;
  lv_obj_t* b = lv_btn_create(scr);
  lv_obj_set_pos(b, (index % 4) * cellW + (cellW - tw) / 2, 36 + (index / 4) * (th + 6));
  lv_obj_set_size(b, tw, th);
  // One flat colour. A gradient shows stripes on this 16-bit panel.
  lv_obj_set_style_bg_color(b, lv_color_mix(C(top), C(bottom), 128), 0);
  lv_obj_set_style_radius(b, 16, 0);
  lv_obj_set_style_shadow_width(b, 0, 0);
  lv_obj_set_style_pad_all(b, 0, 0);
  // The tile shrinks a little while a finger is on it.
  lv_obj_set_style_transform_width(b, -3, LV_STATE_PRESSED);
  lv_obj_set_style_transform_height(b, -3, LV_STATE_PRESSED);
  lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, nullptr);
  lv_obj_t* i = lv_label_create(b);
  lv_label_set_text(i, icon);
  lv_obj_set_style_text_font(i, &font_icons_44, 0);
  lv_obj_set_style_text_color(i, C(ink), 0);
  lv_obj_align(i, LV_ALIGN_CENTER, 0, -14);
  lv_obj_t* l = lv_label_create(b);
  lv_label_set_text(l, T(text));
  lv_obj_set_style_text_font(l, &font_ui_14, 0);
  lv_obj_set_style_text_color(l, C(ink), 0);
  lv_obj_align(l, LV_ALIGN_BOTTOM_MID, 0, -10);
}

}  // namespace

void uiShowHome() {
  lv_obj_t* scr = newScreen();
  // Status bar: name at the left, Control Unit and Wi-Fi state at the right.
  lv_obj_t* bar = panel(scr, 0, 0, W, 30, COL_PANEL);
  lv_obj_set_style_radius(bar, 0, 0);
  for (int i = 0; i < 4; i++) {
    lv_obj_t* sq = panel(bar, 8 + (i % 2) * 7, 8 + (i / 2) * 7, 7, 7,
                         (i == 0 || i == 3) ? COL_TEXT : COL_ACCENT);
    lv_obj_set_style_radius(sq, 0, 0);
  }
  label(bar, T(S_APP_TITLE), &font_ui_18, COL_TEXT, 30, 4);
  home.wifi = label(bar, LV_SYMBOL_WIFI, &font_ui_14, COL_DIM, 0, 0);
  lv_obj_align(home.wifi, LV_ALIGN_RIGHT_MID, -8, 0);
  home.cuText = label(bar, "", &font_ui_14, COL_TEXT, 0, 0);
  lv_obj_align(home.cuText, LV_ALIGN_RIGHT_MID, -38, 0);
  home.cuDot = panel(bar, 0, 0, 10, 10, COL_ACCENT);
  lv_obj_set_style_radius(home.cuDot, LV_RADIUS_CIRCLE, 0);

  tile(scr, 0, ICON_FLAG, S_RACE, [](lv_event_t*) { uiShowSetup(true); }, 0xf0291f, 0xb80500);
  tile(scr, 1, ICON_STOPWATCH, S_PRACTICE, [](lv_event_t*) { uiShowSetup(false); }, 0xf58a1f, 0xc85e00);
  tile(scr, 2, ICON_TROPHY, S_RECORDS, [](lv_event_t*) { uiShowRecords(); }, 0xffd22e, 0xe0a800, 0x16191d);
  tile(scr, 3, ICON_COMPASS, S_LAYOUTS, [](lv_event_t*) { uiShowLayouts(); }, 0x5d6875, 0x3a444f);
  tile(scr, 4, ICON_DRIVER, S_DRIVERS, [](lv_event_t*) { uiShowDrivers(); }, 0xd9401a, 0x9c2a08);
  tile(scr, 5, ICON_ROAD, S_TRACKS, [](lv_event_t*) { uiShowTracks(); }, 0xb5243a, 0x7d1226);
  tile(scr, 6, ICON_WIFI, S_WIFI,
       [](lv_event_t*) {
         wifiFromSettings = false;
         uiShowWifi();
       },
       0xc9cfd6, 0x8f99a4, 0x16191d);
  tile(scr, 7, ICON_COG, S_SETTINGS, [](lv_event_t*) { uiShowSettings(); }, 0x6f7a86, 0x48525d);

  // Address of the live view in the browser.
  home.net = cell(scr, &font_ui_14, COL_DIM, 0, H - 26, W, LV_TEXT_ALIGN_CENTER);
  homeRefresh();
  show(scr, SCR_HOME);
}

// ---------------------------------------------------------------- text editor
namespace {

struct {
  char title[40];
  char initial[66];
  int maxLen;
  bool password;
  void (*done)(const char* text);
  void (*cancel)();
  lv_obj_t* ta;
} edit;

void editText(const char* title, const char* initial, int maxLen, bool password,
              void (*done)(const char*), void (*cancel)()) {
  snprintf(edit.title, sizeof edit.title, "%s", title);
  snprintf(edit.initial, sizeof edit.initial, "%s", initial);
  edit.maxLen = maxLen;
  edit.password = password;
  edit.done = done;
  edit.cancel = cancel;
  uiShowNameEditor();
}

}  // namespace

void uiShowNameEditor() {
  lv_obj_t* scr = newScreen();
  header(scr, edit.title, [](lv_event_t*) {
    if (edit.cancel) edit.cancel();
  });
  edit.ta = lv_textarea_create(scr);
  lv_obj_set_pos(edit.ta, 8, HEADER_H + 8);
  lv_obj_set_size(edit.ta, W - 16, 44);
  lv_textarea_set_one_line(edit.ta, true);
  lv_textarea_set_max_length(edit.ta, uint32_t(edit.maxLen));
  lv_textarea_set_text(edit.ta, edit.initial);
  // LVGL shows each typed character for 1.5 s, then replaces it with a dot.
  lv_textarea_set_password_mode(edit.ta, edit.password);
  lv_obj_set_style_text_font(edit.ta, &font_ui_18, 0);
  lv_obj_add_state(edit.ta, LV_STATE_FOCUSED);

  lv_obj_t* kb = lv_keyboard_create(scr);
  lv_obj_set_size(kb, W, H - HEADER_H - 60);
  lv_obj_align(kb, LV_ALIGN_BOTTOM_MID, 0, 0);
  lv_keyboard_set_textarea(kb, edit.ta);
  lv_obj_add_event_cb(
      kb,
      [](lv_event_t* e) {
        lv_event_code_t code = lv_event_get_code(e);
        if (code == LV_EVENT_READY) {
          // Copy first: the callback replaces the screen that owns the text.
          char text[66];
          snprintf(text, sizeof text, "%s", lv_textarea_get_text(edit.ta));
          if (edit.done) edit.done(text);
        } else if (code == LV_EVENT_CANCEL) {
          if (edit.cancel) edit.cancel();
        }
      },
      LV_EVENT_ALL, nullptr);
  show(scr, SCR_EDIT);
}

// ---------------------------------------------------------------- drivers / tracks
namespace {

bool listIsTracks = false;
int listEditIndex = -1;  // -1 = new entry

void showList();

int listCount() { return listIsTracks ? app.cfg.trackCount : app.cfg.driverCount; }
int listMax() { return listIsTracks ? MAX_TRACKS : MAX_DRIVERS; }
char* listName(int i) { return listIsTracks ? app.cfg.tracks[i].name : app.cfg.drivers[i].name; }

void listNameDone(const char* text) {
  // Trim spaces; ignore empty names.
  while (*text == ' ') text++;
  char name[NAME_LEN + 1];
  snprintf(name, sizeof name, "%s", text);
  int n = int(strlen(name));
  while (n > 0 && name[n - 1] == ' ') name[--n] = 0;
  if (n > 0) {
    int i = listEditIndex;
    if (i < 0 && listCount() < listMax()) {
      i = listCount();
      if (listIsTracks) {
        memset(&app.cfg.tracks[i], 0, sizeof(Track));
        app.cfg.trackCount++;
      } else {
        app.cfg.driverCount++;
      }
    }
    if (i >= 0) {
      strcpy(listName(i), name);
      appSave();
      showList();
      note(T(S_SAVED), COL_OK);
      return;
    }
  }
  showList();
}

void listDelete(int i) {
  if (listIsTracks) configRemoveTrack(app.cfg, i);
  else configRemoveDriver(app.cfg, i);
  appSave();
  showList();
  note(T(S_DELETED));
}

void showList() {
  lv_obj_t* scr = newScreen();
  lv_obj_t* bar = header(scr, T(listIsTracks ? S_TRACKS : S_DRIVERS), backHome);
  button(bar, LV_SYMBOL_PLUS, W - 72, 4, 68, BTN_H,
         [](lv_event_t*) {
           if (listCount() >= listMax()) {
             note(T(S_LIST_FULL), COL_WARN);
             return;
           }
           listEditIndex = -1;
           editText(T(listIsTracks ? S_NEW_TRACK : S_NEW_DRIVER), "", NAME_LEN, false, listNameDone,
                    showList);
         },
         nullptr, COL_ACCENT);
  lv_obj_t* col = column(scr);
  for (int i = 0; i < listCount(); i++) {
    lv_obj_t* r = row(col);
    lv_obj_t* l = label(r, listName(i), &font_ui_18, COL_TEXT, 14, 0);
    lv_obj_align(l, LV_ALIGN_LEFT_MID, 14, 0);
    button(r, LV_SYMBOL_EDIT, W - 12 - 136, 6, 62, BTN_H,
           [](lv_event_t* e) {
             listEditIndex = asInt(lv_event_get_user_data(e));
             editText(T(S_NAME), listName(listEditIndex), NAME_LEN, false, listNameDone, showList);
           },
           asPtr(i));
    button(r, LV_SYMBOL_TRASH, W - 12 - 68, 6, 62, BTN_H,
           [](lv_event_t* e) { confirm(T(S_DELETE_CONFIRM), listDelete, asInt(lv_event_get_user_data(e))); },
           asPtr(i));
  }
  show(scr, SCR_LIST);
}

}  // namespace

void uiShowDrivers() {
  listIsTracks = false;
  showList();
}
void uiShowTracks() {
  listIsTracks = true;
  showList();
}

// ---------------------------------------------------------------- setup
namespace {

struct {
  bool race;
  lv_obj_t* slotDd[MAX_SLOTS];
  lv_obj_t* value;
  lv_obj_t* btnLaps;
  lv_obj_t* btnTime;
} setup;

void setupRefreshMode() {
  bool laps = app.cfg.raceMode == MODE_LAPS;
  lv_obj_set_style_bg_color(setup.btnLaps, C(laps ? COL_ACCENT : COL_PANEL2), 0);
  lv_obj_set_style_bg_color(setup.btnTime, C(laps ? COL_PANEL2 : COL_ACCENT), 0);
  if (laps) lv_label_set_text_fmt(setup.value, "%u %s", unsigned(app.cfg.raceLaps), T(S_LAPS));
  else lv_label_set_text_fmt(setup.value, "%u %s", unsigned(app.cfg.raceMinutes), T(S_MINUTES_SHORT));
}

void setupStep(lv_event_t* e) {
  int dir = asInt(lv_event_get_user_data(e));
  // A held button moves in steps of five.
  int step = lv_event_get_code(e) == LV_EVENT_LONG_PRESSED_REPEAT ? 5 : 1;
  if (app.cfg.raceMode == MODE_LAPS) {
    int v = int(app.cfg.raceLaps) + dir * step;
    app.cfg.raceLaps = uint16_t(v < 1 ? 1 : v > 999 ? 999 : v);
  } else {
    int v = int(app.cfg.raceMinutes) + dir * step;
    app.cfg.raceMinutes = uint16_t(v < 1 ? 1 : v > 180 ? 180 : v);
  }
  setupRefreshMode();
}

void setupSlotChanged(lv_event_t* e) {
  int s = asInt(lv_event_get_user_data(e));
  int d = int(lv_dropdown_get_selected(setup.slotDd[s])) - 1;
  app.cfg.slotDriver[s] = int8_t(d);
  // A driver holds one controller: free the other slot.
  for (int k = 0; k < MAX_SLOTS; k++) {
    if (k != s && d >= 0 && app.cfg.slotDriver[k] == d) {
      app.cfg.slotDriver[k] = -1;
      lv_dropdown_set_selected(setup.slotDd[k], 0);
    }
  }
}

void setupStart(lv_event_t*) {
  if (app.cfg.trackCount == 0) {
    toast(T(S_NEED_TRACK));
    return;
  }
  appSave();
  if (!appStartSession(setup.race ? RaceMode(app.cfg.raceMode) : MODE_PRACTICE)) {
    toast(T(S_NEED_DRIVER));
    return;
  }
  uiShowLive();
}

}  // namespace

void uiShowSetup(bool race) {
  setup.race = race;
  lv_obj_t* scr = newScreen();
  header(scr, T(race ? S_RACE : S_PRACTICE), backHome);

  int y = HEADER_H + 8;
  label(scr, T(S_TRACK), &font_ui_18, COL_DIM, 10, y + 8);
  lv_obj_t* dd = lv_dropdown_create(scr);
  lv_obj_set_pos(dd, 110, y);
  lv_obj_set_size(dd, 250, 40);
  static char opts[(NAME_LEN + 2) * (MAX_DRIVERS + 1) + 16];
  opts[0] = 0;
  for (int i = 0; i < app.cfg.trackCount; i++) {
    if (i) strcat(opts, "\n");
    strcat(opts, app.cfg.tracks[i].name);
  }
  lv_dropdown_set_options(dd, opts);
  lv_dropdown_set_selected(dd, app.cfg.track);
  lv_obj_add_event_cb(
      dd, [](lv_event_t* e) { app.cfg.track = uint8_t(lv_dropdown_get_selected(lv_event_get_target(e))); },
      LV_EVENT_VALUE_CHANGED, nullptr);
  y += 48;

  if (race) {
    setup.btnLaps = button(scr, T(S_LAPS), 10, y, 100, BTN_H, [](lv_event_t*) {
      app.cfg.raceMode = MODE_LAPS;
      setupRefreshMode();
    });
    setup.btnTime = button(scr, T(S_TIME), 116, y, 100, BTN_H, [](lv_event_t*) {
      app.cfg.raceMode = MODE_TIME;
      setupRefreshMode();
    });
    lv_obj_t* minus = button(scr, LV_SYMBOL_MINUS, 236, y, 62, BTN_H, setupStep, asPtr(-1));
    lv_obj_add_event_cb(minus, setupStep, LV_EVENT_LONG_PRESSED_REPEAT, asPtr(-1));
    setup.value = cell(scr, &font_ui_18, COL_TEXT, 300, y + 10, 106, LV_TEXT_ALIGN_CENTER);
    lv_obj_t* plus = button(scr, LV_SYMBOL_PLUS, 408, y, 62, BTN_H, setupStep, asPtr(1));
    lv_obj_add_event_cb(plus, setupStep, LV_EVENT_LONG_PRESSED_REPEAT, asPtr(1));
    setupRefreshMode();
    y += 48;
  }

  // Driver per controller.
  snprintf(opts, sizeof opts, "%s", T(S_NO_DRIVER));
  for (int i = 0; i < app.cfg.driverCount; i++) {
    strcat(opts, "\n");
    strcat(opts, app.cfg.drivers[i].name);
  }
  for (int s = 0; s < MAX_SLOTS; s++) {
    int x = 10 + (s % 3) * 156;
    int yy = y + (s / 3) * 46;
    lv_obj_t* badge = panel(scr, x, yy, 30, 40, SLOT_COLORS[s]);
    lv_obj_t* n = lv_label_create(badge);
    lv_label_set_text_fmt(n, "%d", s + 1);
    lv_obj_set_style_text_color(n, C(0x101010), 0);
    lv_obj_set_style_text_font(n, &font_ui_18, 0);
    lv_obj_center(n);
    lv_obj_t* sd = lv_dropdown_create(scr);
    lv_obj_set_pos(sd, x + 34, yy);
    lv_obj_set_size(sd, 114, 40);
    lv_obj_set_style_pad_hor(sd, 8, 0);
    lv_dropdown_set_options(sd, opts);
    lv_dropdown_set_selected(sd, uint16_t(app.cfg.slotDriver[s] + 1));
    lv_obj_add_event_cb(sd, setupSlotChanged, LV_EVENT_VALUE_CHANGED, asPtr(s));
    setup.slotDd[s] = sd;
  }

  lv_obj_t* go = button(scr, T(S_START), 10, H - 54, W - 20, 46, setupStart, nullptr, COL_ACCENT);
  lv_obj_set_style_text_font(lv_obj_get_child(go, 0), &font_ui_24, 0);
  show(scr, SCR_SETUP);
}

// ---------------------------------------------------------------- live
namespace {

struct LiveRow {
  lv_obj_t* box;
  lv_obj_t* chip;
  lv_obj_t* pos;
  lv_obj_t* name;
  lv_obj_t* laps;
  lv_obj_t* last;
  lv_obj_t* best;
  lv_obj_t* gap;
  lv_obj_t* fuel;
};

struct {
  lv_obj_t* center;
  lv_obj_t* right;
  lv_obj_t* fastest;
  lv_obj_t* pauseBtn;
  LiveRow rows[MAX_SLOTS];
  lv_obj_t* overlay;
  lv_obj_t* lights[5];
  lv_obj_t* message;
  lv_obj_t* restartBtn;
  uint32_t seenRev;
  bool first;
} live;

const char* trackName() {
  return app.sessionTrack < app.cfg.trackCount ? app.cfg.tracks[app.sessionTrack].name : "";
}

void fillGap(char* out, size_t n, int slot, bool leader) {
  const RaceEngine& r = app.race;
  out[0] = 0;
  if (leader || !r.car(slot).seen) return;
  uint32_t gapMs = 0;
  int lapsBehind = r.gapToLeader(slot, &gapMs);
  if (lapsBehind > 0) {
    snprintf(out, n, "+%d %s", lapsBehind, T(S_LAP_UNIT));
  } else if (gapMs) {
    snprintf(out, n, "+%u.%03u", unsigned(gapMs / 1000), unsigned(gapMs % 1000));
  }
}

void liveRefreshTable() {
  const RaceEngine& r = app.race;
  uint8_t order[MAX_SLOTS];
  int count = r.ranking(order);
  int bestCar;
  uint32_t best = r.bestLapMs(&bestCar);
  bool fuel = app.cfg.showFuel && r.fuelMode();
  char buf[40];
  for (int i = 0; i < MAX_SLOTS; i++) {
    LiveRow& row = live.rows[i];
    if (i >= count) {
      lv_obj_add_flag(row.box, LV_OBJ_FLAG_HIDDEN);
      continue;
    }
    lv_obj_clear_flag(row.box, LV_OBJ_FLAG_HIDDEN);
    int s = order[i];
    const CarState& c = r.car(s);
    lv_obj_set_style_bg_color(row.chip, C(SLOT_COLORS[s]), 0);
    if (c.pos) lv_label_set_text_fmt(row.pos, "%u", unsigned(c.pos));
    else lv_label_set_text(row.pos, "-");
    if (c.finished) snprintf(buf, sizeof buf, "%s " LV_SYMBOL_OK, appSlotName(s));
    else snprintf(buf, sizeof buf, "%s", appSlotName(s));
    lv_label_set_text(row.name, buf);
    lv_label_set_text_fmt(row.laps, "%u", unsigned(c.laps));
    fmtLap(buf, sizeof buf, c.lastMs);
    lv_label_set_text(row.last, buf);
    fmtLap(buf, sizeof buf, c.bestMs);
    lv_label_set_text(row.best, buf);
    lv_obj_set_style_text_color(row.best, C(s == bestCar && c.bestMs ? COL_BEST : COL_TEXT), 0);
    fillGap(buf, sizeof buf, s, i == 0);
    lv_label_set_text(row.gap, buf);
    if (fuel) {
      lv_obj_clear_flag(row.fuel, LV_OBJ_FLAG_HIDDEN);
      lv_bar_set_value(row.fuel, c.fuel, LV_ANIM_OFF);
    } else {
      lv_obj_add_flag(row.fuel, LV_OBJ_FLAG_HIDDEN);
    }
  }
  if (best) {
    char t[16];
    fmtLap(t, sizeof t, best);
    lv_label_set_text_fmt(live.fastest, "%s\n%s  %s", T(S_BEST_LAP), t, appSlotName(bestCar));
  } else {
    lv_label_set_text(live.fastest, "");
  }
}

void liveRefresh() {
  const RaceEngine& r = app.race;
  Phase p = r.phase();
  if (p == Phase::Finished) {
    uiShowResults();
    return;
  }
  if (live.first || r.revision() != live.seenRev) {
    live.seenRev = r.revision();
    live.first = false;
    liveRefreshTable();
  }

  char buf[40], clock[16];
  uint32_t elapsed = r.elapsedMs(app.nowMs);
  fmtClock(clock, sizeof clock, elapsed);
  if (r.mode() == MODE_LAPS) {
    unsigned lap = r.leaderLaps() + 1u;
    if (lap > r.lapTarget()) lap = r.lapTarget();
    if (p == Phase::Finishing) snprintf(buf, sizeof buf, "%s", T(S_FINISH));
    else if (lap == r.lapTarget() && r.lapTarget() > 1 && r.leaderLaps() > 0)
      snprintf(buf, sizeof buf, "%s", T(S_LAST_LAP));
    else snprintf(buf, sizeof buf, "%s %u/%u", T(S_LAP), lap, unsigned(r.lapTarget()));
    lv_label_set_text(live.center, buf);
    lv_label_set_text(live.right, clock);
  } else if (r.mode() == MODE_TIME) {
    uint32_t left = elapsed >= r.timeLimitMs() ? 0 : r.timeLimitMs() - elapsed;
    // Round up so that the clock shows 00:00 only when time is up.
    fmtClock(buf, sizeof buf, left + 999);
    lv_label_set_text(live.center, p == Phase::Finishing ? T(S_FINISH) : buf);
    lv_label_set_text_fmt(live.right, "%s %u", T(S_LAP), unsigned(r.leaderLaps()));
  } else {
    lv_label_set_text(live.center, T(S_PRACTICE));
    lv_label_set_text(live.right, clock);
  }

  // Start lights overlay.
  bool cuOk = app.link.connected(app.nowMs);
  bool overlay = p == Phase::Arming || p == Phase::Countdown || p == Phase::FalseStart ||
                 p == Phase::Paused || !cuOk;
  if (overlay) {
    lv_obj_clear_flag(live.overlay, LV_OBJ_FLAG_HIDDEN);
    uint8_t lit = cuOk ? r.lights() : 0;
    bool blink = p == Phase::FalseStart && (app.nowMs / 300) % 2 == 0;
    for (int i = 0; i < 5; i++) {
      bool on = blink || i < lit;
      lv_obj_set_style_bg_color(live.lights[i], C(on ? COL_ACCENT : COL_LIGHT_OFF), 0);
    }
    StrId msg = !cuOk ? S_WAIT_CU
                : p == Phase::FalseStart ? S_FALSE_START
                : p == Phase::Paused ? S_PAUSED : S_GET_READY;
    lv_label_set_text(live.message, T(msg));
    if (p == Phase::FalseStart && cuOk) lv_obj_clear_flag(live.restartBtn, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(live.restartBtn, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_add_flag(live.overlay, LV_OBJ_FLAG_HIDDEN);
  }
  if (live.pauseBtn) setButtonText(live.pauseBtn, T(p == Phase::Paused ? S_RESUME : S_PAUSE));
}

void liveEnd(int) {
  bool anyLap = false;
  for (int s = 0; s < MAX_SLOTS; s++) anyLap |= app.race.car(s).laps > 0;
  if (anyLap) {
    app.race.endNow(app.nowMs);
    uiShowResults();
  } else {
    appEndSession();
    uiShowHome();
  }
}

}  // namespace

void uiShowLive() {
  lv_obj_t* scr = newScreen();
  lv_obj_t* bar = panel(scr, 0, 0, W, 36, COL_PANEL);
  lv_obj_set_style_radius(bar, 0, 0);
  lv_obj_t* tr = cell(bar, &font_ui_18, COL_DIM, 8, 7, 150, LV_TEXT_ALIGN_LEFT);
  lv_label_set_text(tr, trackName());
  live.center = cell(bar, &font_ui_24, COL_TEXT, 150, 3, 180, LV_TEXT_ALIGN_CENTER);
  live.right = cell(bar, &font_ui_18, COL_TEXT, 332, 7, 140, LV_TEXT_ALIGN_RIGHT);

  // Column titles.
  const int y0 = 39;
  struct { StrId id; int x, w; lv_text_align_t a; } cols[] = {
      {S_COL_DRIVER, 44, 140, LV_TEXT_ALIGN_LEFT},  {S_COL_LAPS, 180, 44, LV_TEXT_ALIGN_RIGHT},
      {S_COL_LAST, 228, 84, LV_TEXT_ALIGN_RIGHT},   {S_COL_BEST, 316, 84, LV_TEXT_ALIGN_RIGHT},
      {S_COL_GAP, 400, 72, LV_TEXT_ALIGN_RIGHT},
  };
  for (auto& c : cols) {
    lv_obj_t* l = cell(scr, &font_ui_14, COL_DIM, c.x, y0, c.w, c.a);
    lv_label_set_text(l, T(c.id));
  }

  for (int i = 0; i < MAX_SLOTS; i++) {
    LiveRow& r = live.rows[i];
    r.box = panel(scr, 4, 58 + i * 35, W - 8, 33, i % 2 ? COL_BG : COL_PANEL);
    lv_obj_set_style_radius(r.box, 4, 0);
    r.pos = cell(r.box, &font_ui_24, COL_TEXT, 2, 1, 24, LV_TEXT_ALIGN_CENTER);
    r.chip = panel(r.box, 29, 4, 6, 25, SLOT_COLORS[i]);
    lv_obj_set_style_radius(r.chip, 2, 0);
    r.name = cell(r.box, &font_ui_18, COL_TEXT, 40, 5, 136, LV_TEXT_ALIGN_LEFT);
    r.laps = cell(r.box, &font_ui_18, COL_TEXT, 176, 5, 44, LV_TEXT_ALIGN_RIGHT);
    r.last = cell(r.box, &font_ui_18, COL_TEXT, 224, 5, 84, LV_TEXT_ALIGN_RIGHT);
    r.best = cell(r.box, &font_ui_18, COL_TEXT, 312, 5, 84, LV_TEXT_ALIGN_RIGHT);
    r.gap = cell(r.box, &font_ui_18, COL_DIM, 396, 5, 72, LV_TEXT_ALIGN_RIGHT);
    r.fuel = lv_bar_create(r.box);
    lv_obj_set_pos(r.fuel, 40, 28);
    lv_obj_set_size(r.fuel, 130, 4);
    lv_bar_set_range(r.fuel, 0, 15);
    lv_obj_set_style_bg_color(r.fuel, C(COL_OK), LV_PART_INDICATOR);
  }

  live.fastest = label(scr, "", &font_ui_14, COL_BEST, 8, H - 46);
  bool race = app.race.mode() != MODE_PRACTICE;
  live.pauseBtn = nullptr;
  if (race) {
    live.pauseBtn = button(scr, T(S_PAUSE), W - 244, H - 48, 116, 42,
                           [](lv_event_t*) { app.race.requestPauseToggle(); });
  }
  button(scr, T(S_END), W - 122, H - 48, 116, 42, [](lv_event_t*) {
    if (app.race.mode() == MODE_PRACTICE) liveEnd(0);
    else confirm(T(S_END_CONFIRM), liveEnd, 0);
  });

  // Start lights.
  live.overlay = panel(scr, 50, 62, 380, 180, 0x000000);
  lv_obj_set_style_bg_opa(live.overlay, LV_OPA_90, 0);
  lv_obj_set_style_border_width(live.overlay, 2, 0);
  lv_obj_set_style_border_color(live.overlay, C(COL_PANEL2), 0);
  for (int i = 0; i < 5; i++) {
    live.lights[i] = panel(live.overlay, 28 + i * 68, 22, 52, 52, COL_LIGHT_OFF);
    lv_obj_set_style_radius(live.lights[i], LV_RADIUS_CIRCLE, 0);
  }
  live.message = cell(live.overlay, &font_ui_24, COL_TEXT, 0, 92, 380, LV_TEXT_ALIGN_CENTER);
  live.restartBtn = button(live.overlay, T(S_RESTART), 120, 130, 140, 40,
                           [](lv_event_t*) { app.race.retryStart(); }, nullptr, COL_ACCENT);
  lv_obj_add_flag(live.restartBtn, LV_OBJ_FLAG_HIDDEN);

  live.first = true;
  show(scr, SCR_LIVE);
  liveRefresh();
}

// ---------------------------------------------------------------- results

void uiShowResults() {
  const RaceEngine& r = app.race;
  lv_obj_t* scr = newScreen();
  lv_obj_t* bar = panel(scr, 0, 0, W, HEADER_H, COL_PANEL);
  lv_obj_set_style_radius(bar, 0, 0);
  char buf[64];
  snprintf(buf, sizeof buf, LV_SYMBOL_OK "  %s  -  %s", T(S_RESULT),
           app.sessionTrack < app.cfg.trackCount ? app.cfg.tracks[app.sessionTrack].name : "");
  lv_obj_t* t = label(bar, buf, &font_ui_18, COL_TEXT, 10, 0);
  lv_obj_align(t, LV_ALIGN_LEFT_MID, 10, 0);
  fmtClock(buf, sizeof buf, r.elapsedMs(app.nowMs));
  lv_obj_t* c = label(bar, buf, &font_ui_18, COL_DIM, 0, 0);
  lv_obj_align(c, LV_ALIGN_RIGHT_MID, -10, 0);

  uint8_t order[MAX_SLOTS];
  int count = r.ranking(order);
  int bestCar;
  r.bestLapMs(&bestCar);
  const uint32_t medal[3] = {0xffc107, 0xb0bec5, 0xcd7f32};
  for (int i = 0; i < count; i++) {
    int s = order[i];
    const CarState& car = r.car(s);
    lv_obj_t* box = panel(scr, 4, HEADER_H + 4 + i * 33, W - 8, 31, i % 2 ? COL_BG : COL_PANEL);
    lv_obj_set_style_radius(box, 4, 0);
    lv_obj_t* pos = cell(box, &font_ui_24, i < 3 && car.pos ? medal[i] : COL_TEXT, 2, 0, 24,
                         LV_TEXT_ALIGN_CENTER);
    if (car.pos) lv_label_set_text_fmt(pos, "%u", unsigned(car.pos));
    else lv_label_set_text(pos, "-");
    lv_obj_t* chip = panel(box, 29, 3, 6, 25, SLOT_COLORS[s]);
    lv_obj_set_style_radius(chip, 2, 0);
    lv_label_set_text(cell(box, &font_ui_18, COL_TEXT, 40, 4, 136, LV_TEXT_ALIGN_LEFT), appSlotName(s));
    lv_label_set_text_fmt(cell(box, &font_ui_18, COL_TEXT, 176, 4, 70, LV_TEXT_ALIGN_RIGHT), "%u %s",
                          unsigned(car.laps), T(S_COL_LAPS));
    fmtLap(buf, sizeof buf, car.bestMs);
    lv_label_set_text(cell(box, &font_ui_18, s == bestCar && car.bestMs ? COL_BEST : COL_TEXT, 250, 4,
                           100, LV_TEXT_ALIGN_RIGHT), buf);
    fillGap(buf, sizeof buf, s, i == 0);
    lv_label_set_text(cell(box, &font_ui_18, COL_DIM, 354, 4, 114, LV_TEXT_ALIGN_RIGHT), buf);
  }

  if (app.recordBroken && app.sessionTrack < app.cfg.trackCount) {
    const Track& tr = app.cfg.tracks[app.sessionTrack];
    char lap[16];
    fmtLap(lap, sizeof lap, tr.recordMs);
    snprintf(buf, sizeof buf, "%s: %s  %s", T(S_NEW_RECORD), lap, tr.recordBy);
    label(scr, buf, &font_ui_18, COL_BEST, 10, H - 82);
  }
  button(scr, T(S_HOME), 10, H - 52, 180, 44, [](lv_event_t*) {
    appEndSession();
    uiShowHome();
  });
  button(scr, T(S_REMATCH), 200, H - 52, W - 210, 44,
         [](lv_event_t*) {
           if (app.dirty) appSave();
           if (appStartSession(app.sessionMode)) uiShowLive();
         },
         nullptr, COL_ACCENT);
  show(scr, SCR_RESULTS);
}

// ---------------------------------------------------------------- track ideas
namespace {

int layoutIndex = 0;
bool layoutShowParts = false;
bool layoutSolid = false;  // 3D view of the drawing
int layoutAngle = 20;      // degrees the 3D view is turned

// Colours by LayoutLine kind, see layout_data.h.
// Start piece white, every lane change red, 1/3 straight darker and curve 1/45 lighter than the road.
const uint32_t LAYOUT_COLORS[11] = {0x9aa4af, 0xf2f4f7, 0xe53935, 0xe53935, 0x9c6bff, 0x42a5f5,
                                    0x26c6a6, 0xec5fa8, 0xe53935, 0x6d7782, 0xc3cad2};

const uint32_t LAYOUT_BRIDGE_EDGE = 0xff7043;

// The drawing is rendered once per layout into a picture in RAM. Every pixel
// gets its share of the track's edge, which LVGL's own lines cannot do for
// points between two pixels.
lv_color_t* layoutPixels = nullptr;
uint8_t* layoutMask = nullptr;
lv_img_dsc_t layoutImage;

void* layoutAlloc(size_t bytes) {
#if defined(ESP32)
  void* p = heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM);
  if (p) return p;
#endif
  return malloc(bytes);
}

struct MaskBox { int x0, y0, x1, y1; };

void maskGrow(MaskBox& box, float xa, float ya, float xb, float yb, float reach) {
  int x0 = int(floorf((xa < xb ? xa : xb) - reach)), x1 = int(ceilf((xa > xb ? xa : xb) + reach));
  int y0 = int(floorf((ya < yb ? ya : yb) - reach)), y1 = int(ceilf((ya > yb ? ya : yb) + reach));
  if (x0 < 0) x0 = 0;
  if (y0 < 0) y0 = 0;
  if (x1 >= LAYOUT_VIEW_W) x1 = LAYOUT_VIEW_W - 1;
  if (y1 >= LAYOUT_VIEW_H) y1 = LAYOUT_VIEW_H - 1;
  if (x0 < box.x0) box.x0 = x0;
  if (y0 < box.y0) box.y0 = y0;
  if (x1 > box.x1) box.x1 = x1;
  if (y1 > box.y1) box.y1 = y1;
}

void maskPut(int x, int y, float cover) {
  if (cover <= 0) return;
  uint8_t v = cover >= 1 ? 255 : uint8_t(cover * 255);
  uint8_t& m = layoutMask[y * LAYOUT_VIEW_W + x];
  if (v > m) m = v;
}

// Marks the pixels of a stroke from a to b with rounded ends.
void maskSegment(float xa, float ya, float xb, float yb, float half) {
  MaskBox box = {LAYOUT_VIEW_W, LAYOUT_VIEW_H, -1, -1};
  maskGrow(box, xa, ya, xb, yb, half + 1);
  float dx = xb - xa, dy = yb - ya, len2 = dx * dx + dy * dy;
  for (int y = box.y0; y <= box.y1; y++) {
    for (int x = box.x0; x <= box.x1; x++) {
      float px = x + 0.5f - xa, py = y + 0.5f - ya;
      float t = len2 > 0 ? (px * dx + py * dy) / len2 : 0;
      t = t < 0 ? 0 : t > 1 ? 1 : t;
      float ex = px - t * dx, ey = py - t * dy;
      maskPut(x, y, half + 0.5f - sqrtf(ex * ex + ey * ey));
    }
  }
}

void maskRing(float cx, float cy, float r, float half) {
  MaskBox box = {LAYOUT_VIEW_W, LAYOUT_VIEW_H, -1, -1};
  maskGrow(box, cx - r, cy - r, cx + r, cy + r, half + 1);
  for (int y = box.y0; y <= box.y1; y++) {
    for (int x = box.x0; x <= box.x1; x++) {
      float ex = x + 0.5f - cx, ey = y + 0.5f - cy;
      maskPut(x, y, half + 0.5f - fabsf(sqrtf(ex * ex + ey * ey) - r));
    }
  }
}

// Paints the marked pixels of the box in one colour and clears the marks.
void maskPaint(const MaskBox& box, uint32_t color) {
  lv_color_t c = C(color);
  for (int y = box.y0; y <= box.y1; y++) {
    uint8_t* m = &layoutMask[y * LAYOUT_VIEW_W + box.x0];
    lv_color_t* p = &layoutPixels[y * LAYOUT_VIEW_W + box.x0];
    for (int x = box.x0; x <= box.x1; x++, m++, p++) {
      if (*m == 255) *p = c;
      else if (*m) *p = lv_color_mix(c, *p, *m);
      *m = 0;
    }
  }
}

// How a point of the layout lands in the picture. Flat: as stored. 3D: turned
// around the middle, seen from above at an angle, bridges lifted.
struct LayoutView {
  bool solid = false;
  float ca = 1, sa = 0, scale = 1, ox = 0, oy = 0;
};
LayoutView layoutView;

const float LAYOUT_TILT_Y = 0.55f;  // depth shrinks to this share
const float LAYOUT_TILT_Z = 0.83f;  // height shows with this share

void layoutProject(float x, float y, float z, float& sx, float& sy) {
  const LayoutView& v = layoutView;
  if (!v.solid) {
    sx = x;
    sy = y;
    return;
  }
  x -= LAYOUT_VIEW_W / 2.0f;
  y -= LAYOUT_VIEW_H / 2.0f;
  sx = v.ox + (x * v.ca - y * v.sa) * v.scale;
  sy = v.oy + ((x * v.sa + y * v.ca) * LAYOUT_TILT_Y - z * LAYOUT_TILT_Z) * v.scale;
}

// Marks the pixels inside a four-sided face without dents. The corners go around the face.
// A pixel counts by how far its middle lies inside the nearest edge.
void maskQuad(const MaskBox& box, float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3) {
  const float qx[4] = {x0, x1, x2, x3}, qy[4] = {y0, y1, y2, y3};
  float area = 0, nx[4], ny[4];
  bool edge[4];
  for (int e = 0; e < 4; e++) {
    int f = (e + 1) & 3;
    area += qx[e] * qy[f] - qx[f] * qy[e];
    float dx = qx[f] - qx[e], dy = qy[f] - qy[e], len = sqrtf(dx * dx + dy * dy);
    edge[e] = len > 0.001f;
    nx[e] = edge[e] ? -dy / len : 0;
    ny[e] = edge[e] ? dx / len : 0;
  }
  float turn = area < 0 ? -1.0f : 1.0f;
  for (int y = box.y0; y <= box.y1; y++) {
    for (int x = box.x0; x <= box.x1; x++) {
      float inside = 1;
      for (int e = 0; e < 4 && inside > 0; e++) {
        if (!edge[e]) continue;
        float d = turn * ((x + 0.5f - qx[e]) * nx[e] + (y + 0.5f - qy[e]) * ny[e]) + 0.5f;
        if (d < inside) inside = d;
      }
      maskPut(x, y, inside);
    }
  }
}

// Writes a word onto a flat face of the picture, lying on the face like paint. u: the four corners
// of the face in layout pixels, z: its height. The word runs along the longer side.
void layoutWrite(const char* word, const LayoutPoint* u, float z, uint32_t color) {
  const lv_font_t* font = &font_ui_18;
  enum { TW = 96, TH = 24 };
  static uint8_t ink[TW * TH];
  memset(ink, 0, sizeof ink);
  int pen = 0, top = TH, bottom = 0;
  for (const char* c = word; *c; c++) {
    lv_font_glyph_dsc_t g;
    if (!lv_font_get_glyph_dsc(font, &g, uint8_t(*c), uint8_t(c[1]))) continue;
    const uint8_t* bits = lv_font_get_glyph_bitmap(font, uint8_t(*c));
    int gy = font->line_height - font->base_line - g.box_h - g.ofs_y;
    for (int y = 0; bits && g.bpp == 4 && y < g.box_h; y++) {
      for (int x = 0; x < g.box_w; x++) {
        int n = y * g.box_w + x, tx = pen + g.ofs_x + x, ty = gy + y;
        uint8_t a = (n & 1) ? bits[n / 2] & 0x0f : bits[n / 2] >> 4;
        if (!a || tx < 0 || tx >= TW || ty < 0 || ty >= TH) continue;
        ink[ty * TW + tx] = uint8_t(a * 17);
        if (ty < top) top = ty;
        if (ty > bottom) bottom = ty;
      }
    }
    pen += g.adv_w;
  }
  if (pen <= 0 || bottom < top) return;
  float wordW = pen, wordH = bottom - top + 1;

  // Along the longer side, turned so that the word reads from left to right in the picture.
  float ax = (u[1].x - u[0].x) / 8.0f, ay = (u[1].y - u[0].y) / 8.0f;
  float bx = (u[2].x - u[1].x) / 8.0f, by = (u[2].y - u[1].y) / 8.0f;
  float longSide = sqrtf(ax * ax + ay * ay), shortSide = sqrtf(bx * bx + by * by);
  if (shortSide > longSide) {
    float t = ax; ax = bx; bx = t;
    t = ay; ay = by; by = t;
    t = longSide; longSide = shortSide; shortSide = t;
  }
  if (longSide < 1) return;
  ax /= longSide;
  ay /= longSide;
  const LayoutView& v = layoutView;
  if ((v.solid ? ax * v.ca - ay * v.sa : ax) < 0) {
    ax = -ax;
    ay = -ay;
  }
  float mx = (u[0].x + u[1].x + u[2].x + u[3].x) / 32.0f, my = (u[0].y + u[1].y + u[2].y + u[3].y) / 32.0f;
  float size = longSide * 0.8f / wordW;  // layout pixels per pixel of the word
  if (shortSide * 0.7f / wordH < size) size = shortSide * 0.7f / wordH;

  MaskBox box = {LAYOUT_VIEW_W, LAYOUT_VIEW_H, -1, -1};
  for (int c = 0; c < 4; c++) {
    float sx, sy;
    layoutProject(u[c].x / 8.0f, u[c].y / 8.0f, z, sx, sy);
    maskGrow(box, sx, sy, sx, sy, 1);
  }
  for (int y = box.y0; y <= box.y1; y++) {
    for (int x = box.x0; x <= box.x1; x++) {
      // Back from the picture to the face, then to the word.
      float lx = x + 0.5f, ly = y + 0.5f;
      if (v.solid) {
        float px = (lx - v.ox) / v.scale, py = ((ly - v.oy) / v.scale + z * LAYOUT_TILT_Z) / LAYOUT_TILT_Y;
        lx = px * v.ca + py * v.sa + LAYOUT_VIEW_W / 2.0f;
        ly = -px * v.sa + py * v.ca + LAYOUT_VIEW_H / 2.0f;
      }
      float dx = lx - mx, dy = ly - my;
      float tx = (dx * ax + dy * ay) / size + wordW / 2 - 0.5f;
      float ty = (-dx * ay + dy * ax) / size + top + wordH / 2 - 0.5f;
      int ix = int(floorf(tx)), iy = int(floorf(ty));
      if (ix < -1 || ix >= TW || iy < -1 || iy >= TH) continue;
      float fx = tx - ix, fy = ty - iy;
      auto at = [&](int qx, int qy) { return qx < 0 || qx >= TW || qy < 0 || qy >= TH ? 0.0f : float(ink[qy * TW + qx]); };
      float a = (at(ix, iy) * (1 - fx) + at(ix + 1, iy) * fx) * (1 - fy) + (at(ix, iy + 1) * (1 - fx) + at(ix + 1, iy + 1) * fx) * fy;
      maskPut(x, y, a / 255.0f);
    }
  }
  maskPaint(box, color);
}

enum LayoutStroke { STROKE_TOP, STROKE_SIDE, STROKE_SHADOW };

// side: the same band a few pixels lower, which reads as the edge of the piece.
// shadow: the band on the floor.
// The track is a flat band: at every point it reaches half its width to both sides, across the
// direction of travel. So it ends straight at the joint of its last piece, in the flat view and
// seen at an angle, and it gets narrower where the view shortens it.
void layoutLine(const LayoutLine& ln, float width, uint32_t color, LayoutStroke how = STROKE_TOP) {
  if (ln.count < 2) return;
  MaskBox all = {LAYOUT_VIEW_W, LAYOUT_VIEW_H, -1, -1};
  const LayoutPoint* pt = &kLayoutPoints[ln.first];
  float half = width / 2 / layoutView.scale, drop = how == STROKE_SIDE ? width * 0.3f : 0;
  float lx0 = 0, ly0 = 0, rx0 = 0, ry0 = 0;
  for (int i = 0; i < ln.count; i++) {
    const LayoutPoint& a = pt[i > 0 ? i - 1 : 0];
    const LayoutPoint& b = pt[i + 1 < ln.count ? i + 1 : i];
    float dx = b.x - a.x, dy = b.y - a.y, len = sqrtf(dx * dx + dy * dy);
    if (len < 0.01f) continue;
    float ox = -dy / len * half, oy = dx / len * half;
    float z = how == STROKE_SHADOW ? 0 : pt[i].z / 8.0f, lx, ly, rx, ry;
    layoutProject(pt[i].x / 8.0f + ox, pt[i].y / 8.0f + oy, z, lx, ly);
    layoutProject(pt[i].x / 8.0f - ox, pt[i].y / 8.0f - oy, z, rx, ry);
    ly += drop;
    ry += drop;
    if (i) {
      // Every face but the last reaches a little into the next one, so no seam shows.
      float ex = 0, ey = 0;
      if (i + 1 < ln.count) {
        float fx = (lx + rx - lx0 - rx0) / 2, fy = (ly + ry - ly0 - ry0) / 2, flen = sqrtf(fx * fx + fy * fy);
        if (flen > 0.01f) {
          ex = fx / flen * 0.8f;
          ey = fy / flen * 0.8f;
        }
      }
      MaskBox box = {LAYOUT_VIEW_W, LAYOUT_VIEW_H, -1, -1};
      maskGrow(box, lx0, ly0, rx + ex, ry + ey, 1);
      maskGrow(box, rx0, ry0, lx + ex, ly + ey, 1);
      maskQuad(box, lx0, ly0, rx0, ry0, rx + ex, ry + ey, lx + ex, ly + ey);
      maskGrow(all, lx0, ly0, rx + ex, ry + ey, 1);
      maskGrow(all, rx0, ry0, lx + ex, ly + ey, 1);
    }
    lx0 = lx;
    ly0 = ly;
    rx0 = rx;
    ry0 = ry;
  }
  maskPaint(all, color);
}

// A thin round line along the middle of the track, between the two lanes.
void layoutLane(const LayoutLine& ln, uint32_t color) {
  MaskBox box = {LAYOUT_VIEW_W, LAYOUT_VIEW_H, -1, -1};
  const LayoutPoint* pt = &kLayoutPoints[ln.first];
  float xa = 0, ya = 0;
  for (int i = 0; i < ln.count; i++) {
    float xb, yb;
    layoutProject(pt[i].x / 8.0f, pt[i].y / 8.0f, pt[i].z / 8.0f, xb, yb);
    if (i) {
      maskSegment(xa, ya, xb, yb, 0.5f);
      maskGrow(box, xa, ya, xb, yb, 2);
    }
    xa = xb;
    ya = yb;
  }
  maskPaint(box, color);
}

uint32_t layoutDark(uint32_t color) {
  return ((color >> 16 & 0xff) * 5 / 10) << 16 | ((color >> 8 & 0xff) * 5 / 10) << 8 | (color & 0xff) * 5 / 10;
}

uint32_t layoutColor(const LayoutLine& ln) {
  return LAYOUT_COLORS[(ln.kind & 0x0f) <= 10 ? (ln.kind & 0x0f) : 0];
}

// Sets the 3D view so that the turned layout fills the picture.
void layoutFit(const LayoutInfo& li, int angle, float width) {
  LayoutView& v = layoutView;
  v = LayoutView();
  v.solid = true;
  v.ca = cosf(angle * 0.0174533f);
  v.sa = sinf(angle * 0.0174533f);
  float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
  auto take = [&](float x, float y, float z) {
    float sx, sy;
    layoutProject(x, y, z, sx, sy);
    if (sx < x0) x0 = sx;
    if (sx > x1) x1 = sx;
    if (sy < y0) y0 = sy;
    if (sy > y1) y1 = sy;
  };
  for (int i = 0; i < li.lineCount; i++) {
    const LayoutLine& ln = kLayoutLines[li.firstLine + i];
    for (int k = 0; k < ln.count; k++) {
      const LayoutPoint& p = kLayoutPoints[ln.first + k];
      take(p.x / 8.0f, p.y / 8.0f, 0);
      take(p.x / 8.0f, p.y / 8.0f, p.z / 8.0f);
    }
  }
  float margin = width * 1.2f + 4;
  float sx = (LAYOUT_VIEW_W - 2 * margin) / (x1 - x0 + 0.01f), sy = (LAYOUT_VIEW_H - 2 * margin) / (y1 - y0 + 0.01f);
  v.scale = sx < sy ? sx : sy;
  if (v.scale > 1.5f) v.scale = 1.5f;
  v.ox = LAYOUT_VIEW_W / 2.0f - (x0 + x1) / 2 * v.scale;
  v.oy = LAYOUT_VIEW_H / 2.0f - (y0 + y1) / 2 * v.scale;
}

bool layoutRender(const LayoutInfo& li, bool solid, int angle) {
  const size_t count = size_t(LAYOUT_VIEW_W) * LAYOUT_VIEW_H;
  if (!layoutPixels) layoutPixels = static_cast<lv_color_t*>(layoutAlloc(count * sizeof(lv_color_t)));
  if (!layoutMask) layoutMask = static_cast<uint8_t*>(layoutAlloc(count));
  if (!layoutPixels || !layoutMask) return false;
  memset(layoutMask, 0, count);
  for (size_t i = 0; i < count; i++) layoutPixels[i] = C(COL_PANEL);

  float width = li.lineWidth / 8.0f;
  layoutView = LayoutView();
  if (solid) {
    layoutFit(li, angle, width);
    width *= layoutView.scale;
    if (width < 3) width = 3;
  }
  auto each = [&](bool up, float w, int fixed, LayoutStroke how) {
    for (int i = 0; i < li.lineCount; i++) {
      const LayoutLine& ln = kLayoutLines[li.firstLine + i];
      if (ln.kind & 0x40 || bool(ln.kind & 0x80) != up) continue;
      layoutLine(ln, w, fixed >= 0 ? uint32_t(fixed) : how == STROKE_SIDE ? layoutDark(layoutColor(ln)) : layoutColor(ln), how);
    }
  };
  // A fine line between the two lanes and a black stroke at every joint between pieces.
  const uint32_t laneColor = 0x39424d, jointColor = 0x05070a;
  auto marks = [&](bool up) {
    for (int i = 0; i < li.lineCount; i++) {
      const LayoutLine& ln = kLayoutLines[li.firstLine + i];
      if (!(ln.kind & 0x40) && bool(ln.kind & 0x80) == up) layoutLane(ln, laneColor);
    }
    MaskBox box = {LAYOUT_VIEW_W, LAYOUT_VIEW_H, -1, -1};
    int first = li.firstJoint + (up ? li.floorJoints : 0), n = up ? li.bridgeJoints : li.floorJoints;
    for (int i = first; i < first + n; i++) {
      const LayoutPoint& a = kLayoutJoints[2 * i];
      const LayoutPoint& b = kLayoutJoints[2 * i + 1];
      float xa, ya, xb, yb;
      layoutProject(a.x / 8.0f, a.y / 8.0f, a.z / 8.0f, xa, ya);
      layoutProject(b.x / 8.0f, b.y / 8.0f, b.z / 8.0f, xb, yb);
      maskSegment(xa, ya, xb, yb, 0.7f);
      maskGrow(box, xa, ya, xb, yb, 2);
    }
    maskPaint(box, jointColor);
  };
  // The Control Unit's housing beside the start piece: a low box in 3D, a plate in the flat view.
  // It comes after the track on the floor, because its lid hides what lies behind it, and before
  // the bridges, which pass over it.
  auto unit = [&]() {
    const LayoutPoint* u = &kLayoutUnits[4 * (&li - kLayouts)];
    float tall = solid ? li.lineWidth / 8.0f * 0.5f : 0;
    for (int level = 0; level < (solid ? 2 : 1); level++) {
      float x[4], y[4];
      MaskBox box = {LAYOUT_VIEW_W, LAYOUT_VIEW_H, -1, -1};
      for (int c = 0; c < 4; c++) {
        layoutProject(u[c].x / 8.0f, u[c].y / 8.0f, 0, x[c], y[c]);
        if (level == 0 && solid) {
          // The walls: the floor outline joined with the lifted one.
          float tx, ty;
          layoutProject(u[c].x / 8.0f, u[c].y / 8.0f, tall, tx, ty);
          maskSegment(x[c], y[c], tx, ty, 1.5f);
          maskGrow(box, x[c], y[c], tx, ty, 3);
        } else if (solid) {
          layoutProject(u[c].x / 8.0f, u[c].y / 8.0f, tall, x[c], y[c]);
        }
      }
      for (int c = 0; c < 4; c++) maskGrow(box, x[c], y[c], x[(c + 1) & 3], y[(c + 1) & 3], 2);
      maskQuad(box, x[0], y[0], x[1], y[1], x[2], y[2], x[3], y[3]);
      if (level == 0 && solid) {
        for (int c = 0; c < 4; c++) {
          float tx[2], ty[2];
          layoutProject(u[c].x / 8.0f, u[c].y / 8.0f, tall, tx[0], ty[0]);
          layoutProject(u[(c + 1) & 3].x / 8.0f, u[(c + 1) & 3].y / 8.0f, tall, tx[1], ty[1]);
          maskQuad(box, x[c], y[c], x[(c + 1) & 3], y[(c + 1) & 3], tx[1], ty[1], tx[0], ty[0]);
          maskGrow(box, tx[0], ty[0], tx[1], ty[1], 2);
        }
        maskPaint(box, 0x2c343d);
      } else {
        maskPaint(box, 0x4a5561);
        for (int c = 0; c < 4; c++) maskSegment(x[c], y[c], x[(c + 1) & 3], y[(c + 1) & 3], 0.6f);
        maskPaint(box, 0x8a96a3);
        layoutWrite("Start", u, tall, 0xf2f4f7);
      }
    }
  };
  // Track on the floor first. Bridges go on top with a coloured edge so the crossing reads.
  if (solid) {
    each(true, width, 0x0d1116, STROKE_SHADOW);
    each(false, width, -1, STROKE_SIDE);
    each(false, width, -1, STROKE_TOP);
    marks(false);
    unit();
    // Supports: a post from the floor to the bridge every eighth point.
    for (int i = 0; i < li.lineCount; i++) {
      const LayoutLine& ln = kLayoutLines[li.firstLine + i];
      if (!(ln.kind & 0x80) || ln.kind & 0x40) continue;
      MaskBox box = {LAYOUT_VIEW_W, LAYOUT_VIEW_H, -1, -1};
      for (int k = 0; k < ln.count; k += 8) {
        const LayoutPoint& p = kLayoutPoints[ln.first + k];
        if (p.z < li.lineWidth) continue;  // lower than one track width
        float xa, ya, xb, yb;
        layoutProject(p.x / 8.0f, p.y / 8.0f, 0, xa, ya);
        layoutProject(p.x / 8.0f, p.y / 8.0f, p.z / 8.0f, xb, yb);
        maskSegment(xa, ya, xb, yb, 1.4f);
        maskGrow(box, xa, ya, xb, yb, 3);
      }
      maskPaint(box, 0x6f7a86);
    }
    each(true, width, -1, STROKE_SIDE);
    each(true, width + 3, LAYOUT_BRIDGE_EDGE, STROKE_TOP);
    each(true, width, -1, STROKE_TOP);
  } else {
    each(false, width, -1, STROKE_TOP);
    marks(false);
    unit();
    each(true, width + 8, COL_PANEL, STROKE_TOP);
    each(true, width + 4, LAYOUT_BRIDGE_EDGE, STROKE_TOP);
    each(true, width, -1, STROKE_TOP);
  }
  marks(true);
  if (solid) {
    // Loopings stand on the track as a band of small faces. The faces are painted from the far
    // one to the near one. The side the cars drive on is light, the back is dark.
    static uint16_t order[256];
    static float depth[256];
    int n = 0;
    const LayoutView& v = layoutView;
    auto towardEye = [&](float x, float y, float z) { return (x * v.sa + y * v.ca) * LAYOUT_TILT_Z + z * LAYOUT_TILT_Y; };
    for (int i = 0; i < li.lineCount; i++) {
      const LayoutLine& ln = kLayoutLines[li.firstLine + i];
      if (!(ln.kind & 0x40)) continue;
      for (int q = 0; q + 3 < ln.count && n < 256; q += 2) {
        const LayoutPoint* p = &kLayoutPoints[ln.first + q];
        float d = towardEye(p[0].x + p[3].x, p[0].y + p[3].y, p[0].z + p[3].z);
        int k = n++;
        for (; k > 0 && depth[k - 1] > d; k--) {
          depth[k] = depth[k - 1];
          order[k] = order[k - 1];
        }
        depth[k] = d;
        order[k] = uint16_t(ln.first + q);
      }
    }
    for (int k = 0; k < n; k++) {
      const LayoutPoint* p = &kLayoutPoints[order[k]];  // left, right, next left, next right
      float ux = p[1].x - p[0].x, uy = p[1].y - p[0].y, uz = p[1].z - p[0].z;
      float wx = p[2].x - p[0].x, wy = p[2].y - p[0].y, wz = p[2].z - p[0].z;
      bool front = towardEye(uy * wz - uz * wy, uz * wx - ux * wz, ux * wy - uy * wx) > 0;
      float x[4], y[4];
      for (int c = 0; c < 4; c++) layoutProject(p[c].x / 8.0f, p[c].y / 8.0f, p[c].z / 8.0f, x[c], y[c]);
      // Each face reaches a little into the next one, so no gap shows between them.
      for (int c = 0; c < 2; c++) {
        float dx = x[c + 2] - x[c], dy = y[c + 2] - y[c], len = sqrtf(dx * dx + dy * dy);
        if (len > 0.01f) {
          x[c + 2] += dx / len * 0.7f;
          y[c + 2] += dy / len * 0.7f;
        }
      }
      MaskBox box = {LAYOUT_VIEW_W, LAYOUT_VIEW_H, -1, -1};
      maskGrow(box, x[0], y[0], x[3], y[3], 2);
      maskGrow(box, x[1], y[1], x[2], y[2], 2);
      maskQuad(box, x[0], y[0], x[1], y[1], x[3], y[3], x[2], y[2]);
      maskPaint(box, front ? LAYOUT_COLORS[7] : 0xa3447a);
      // Rims and the line between the lanes.
      maskSegment(x[0], y[0], x[2], y[2], 0.6f);
      maskSegment(x[1], y[1], x[3], y[3], 0.6f);
      maskPaint(box, front ? 0x7a2f58 : 0x5e2446);
      if (front) {
        maskSegment((x[0] + x[1]) / 2, (y[0] + y[1]) / 2, (x[2] + x[3]) / 2, (y[2] + y[3]) / 2, 0.5f);
        maskPaint(box, 0x7a2f58);
      }
    }
  }
  for (int i = 0; i < li.loopCount && !solid; i++) {
    const LayoutLoop& lp = kLayoutLoops[li.firstLoop + i];
    float cx, cy, r = lp.r / 8.0f * layoutView.scale, half = width > 8 ? 2.5f : 2.0f;
    layoutProject(lp.x / 8.0f, lp.y / 8.0f, 0, cx, cy);
    MaskBox box = {LAYOUT_VIEW_W, LAYOUT_VIEW_H, -1, -1};
    maskRing(cx, cy, r, half);
    maskGrow(box, cx - r, cy - r, cx + r, cy + r, half + 1);
    maskPaint(box, LAYOUT_COLORS[7]);
  }
  return true;
}

void layoutDraw(lv_obj_t* scr, const LayoutInfo& li) {
  lv_obj_t* view = panel(scr, 6, HEADER_H + 4, LAYOUT_VIEW_W, LAYOUT_VIEW_H, COL_PANEL);
  if (!layoutRender(li, layoutSolid, layoutAngle)) return;
  layoutImage.header.cf = LV_IMG_CF_TRUE_COLOR;
  layoutImage.header.always_zero = 0;
  layoutImage.header.w = LAYOUT_VIEW_W;
  layoutImage.header.h = LAYOUT_VIEW_H;
  layoutImage.data_size = uint32_t(LAYOUT_VIEW_W) * LAYOUT_VIEW_H * sizeof(lv_color_t);
  layoutImage.data = reinterpret_cast<const uint8_t*>(layoutPixels);
  lv_img_cache_invalidate_src(&layoutImage);
  lv_obj_set_style_clip_corner(view, true, 0);
  lv_obj_t* img = lv_img_create(view);
  lv_img_set_src(img, &layoutImage);
  lv_obj_set_pos(img, 0, 0);
}

void layoutStep(lv_event_t* e) {
  layoutIndex = (layoutIndex + asInt(lv_event_get_user_data(e)) + LAYOUT_COUNT) % LAYOUT_COUNT;
  uiShowLayouts();
}

}  // namespace

void uiSelectLayout(int index, bool parts, bool solid, int angle) {
  layoutIndex = index < 0 ? 0 : index >= LAYOUT_COUNT ? LAYOUT_COUNT - 1 : index;
  layoutShowParts = parts;
  layoutSolid = solid;
  layoutAngle = angle;
}

void uiShowLayouts() {
  const LayoutInfo& li = kLayouts[layoutIndex];
  lv_obj_t* scr = newScreen();
  lv_obj_t* bar = header(scr, "", backHome);
  lv_obj_t* title = cell(bar, &font_ui_18, COL_TEXT, 76, 13, 160, LV_TEXT_ALIGN_CENTER);
  lv_label_set_long_mode(title, LV_LABEL_LONG_DOT);
  lv_obj_set_size(title, 160, 24);
  lv_label_set_text(title, li.name[i18nLang() < 3 ? i18nLang() : 1]);
  button(bar, layoutShowParts ? LV_SYMBOL_IMAGE : LV_SYMBOL_LIST, W - 240, 4, 58, BTN_H,
         [](lv_event_t*) {
           layoutShowParts = !layoutShowParts;
           uiShowLayouts();
         },
         nullptr, layoutShowParts ? COL_ACCENT : COL_PANEL2);
  button(bar, LV_SYMBOL_LEFT, W - 176, 4, 56, BTN_H, layoutStep, asPtr(-1));
  lv_obj_t* pos = cell(bar, &font_ui_14, COL_DIM, W - 118, 16, 56, LV_TEXT_ALIGN_CENTER);
  lv_label_set_text_fmt(pos, "%d / %d", layoutIndex + 1, int(LAYOUT_COUNT));
  button(bar, LV_SYMBOL_RIGHT, W - 60, 4, 56, BTN_H, layoutStep, asPtr(1));

  if (layoutShowParts) {
    lv_obj_t* box = panel(scr, 6, HEADER_H + 4, LAYOUT_VIEW_W, LAYOUT_VIEW_H, COL_PANEL);
    lv_obj_add_flag(box, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(box, LV_DIR_VER);
    lv_obj_set_style_pad_all(box, 10, 0);
    lv_obj_t* l = label(box, li.parts[i18nLang() < 3 ? i18nLang() : 1], &font_ui_14, COL_TEXT, 0, 0);
    lv_obj_set_width(l, LAYOUT_VIEW_W - 24);
    lv_obj_set_style_text_line_space(l, 5, 0);
  } else {
    layoutDraw(scr, li);
  }

  int y = HEADER_H + 4 + LAYOUT_VIEW_H + 8;
  char buf[96];
  snprintf(buf, sizeof buf, "%u x %u cm", unsigned(li.widthCm), unsigned(li.depthCm));
  label(scr, buf, &font_ui_24, COL_TEXT, 12, y);
  if (li.lapMm[1])
    snprintf(buf, sizeof buf, "%s %u.%02u / %u.%02u m", T(S_LAYOUT_LAP), unsigned(li.lapMm[0] / 1000),
             unsigned(li.lapMm[0] % 1000 / 10), unsigned(li.lapMm[1] / 1000), unsigned(li.lapMm[1] % 1000 / 10));
  else
    snprintf(buf, sizeof buf, "%s %u.%02u m", T(S_LAYOUT_LAP), unsigned(li.lapMm[0] / 1000),
             unsigned(li.lapMm[0] % 1000 / 10));
  lv_obj_t* lap = cell(scr, &font_ui_24, COL_BEST, W - 12 - 250, y, 250, LV_TEXT_ALIGN_RIGHT);
  lv_label_set_text(lap, buf);
  if (!layoutShowParts) {
    // Legend for the colours this layout uses, in the corner beside the buttons.
    bool used[11] = {false};
    for (int i = 0; i < li.lineCount; i++) {
      uint8_t kind = kLayoutLines[li.firstLine + i].kind;
      if (!(kind & 0x40) && (kind & 0x0f) <= 10) used[kind & 0x0f] = true;
    }
    struct Entry { bool show; uint32_t color; StrId text; };
    const Entry entries[] = {
        {used[2] || used[3] || used[8], LAYOUT_COLORS[2], S_LEGEND_SWITCH},
        {used[9], LAYOUT_COLORS[9], S_LEGEND_THIRD},
        {used[10], LAYOUT_COLORS[10], S_LEGEND_CURVE45},
        {used[4], LAYOUT_COLORS[4], S_LEGEND_JUNCTION},
        {used[5], LAYOUT_COLORS[5], S_LEGEND_CURVE2},
        {used[6], LAYOUT_COLORS[6], S_LEGEND_BANKED},
        {used[7], LAYOUT_COLORS[7], S_LEGEND_CURVE3},
        {li.loopCount > 0, LAYOUT_COLORS[7], S_LEGEND_LOOP},
    };
    int left = layoutSolid ? 156 : 82;
    lv_obj_t* legend = lv_obj_create(scr);
    lv_obj_remove_style_all(legend);
    lv_obj_set_pos(legend, left, H - BTN_H - 2);
    lv_obj_set_size(legend, W - 8 - left, BTN_H);
    lv_obj_set_flex_flow(legend, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(legend, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(legend, 8, 0);
    lv_obj_set_style_pad_row(legend, 2, 0);
    lv_obj_clear_flag(legend, LV_OBJ_FLAG_SCROLLABLE);
    for (const Entry& e : entries) {
      if (!e.show) continue;
      lv_obj_t* item = lv_obj_create(legend);
      lv_obj_remove_style_all(item);
      lv_obj_set_size(item, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
      lv_obj_set_flex_flow(item, LV_FLEX_FLOW_ROW);
      lv_obj_set_flex_align(item, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
      lv_obj_set_style_pad_column(item, 4, 0);
      lv_obj_t* dot = lv_obj_create(item);
      lv_obj_remove_style_all(dot);
      lv_obj_set_size(dot, 14, 8);
      lv_obj_set_style_radius(dot, 2, 0);
      lv_obj_set_style_bg_color(dot, C(e.color), 0);
      lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
      lv_obj_t* name = lv_label_create(item);
      lv_label_set_text(name, T(e.text));
      lv_obj_set_style_text_font(name, &font_ui_14, 0);
      lv_obj_set_style_text_color(name, C(COL_DIM), 0);
    }
    button(scr, layoutSolid ? "2D" : "3D", 6, H - BTN_H - 2, 68, BTN_H,
           [](lv_event_t*) {
             layoutSolid = !layoutSolid;
             uiShowLayouts();
           },
           nullptr, layoutSolid ? COL_ACCENT : COL_PANEL2);
    if (layoutSolid)
      button(scr, LV_SYMBOL_REFRESH, 80, H - BTN_H - 2, 68, BTN_H, [](lv_event_t*) {
        layoutAngle = (layoutAngle + 30) % 360;
        uiShowLayouts();
      });
  }
  show(scr, SCR_LAYOUT);
}

// ---------------------------------------------------------------- records

void uiShowRecords() {
  lv_obj_t* scr = newScreen();
  header(scr, T(S_RECORDS), backHome);
  lv_obj_t* col = column(scr);
  char buf[48];
  for (int i = 0; i < app.cfg.trackCount; i++) {
    const Track& t = app.cfg.tracks[i];
    lv_obj_t* r = row(col, 56);
    label(r, t.name, &font_ui_18, COL_TEXT, 12, 6);
    if (t.recordMs) {
      char lap[16];
      fmtLap(lap, sizeof lap, t.recordMs);
      snprintf(buf, sizeof buf, "%s", t.recordBy);
      label(r, buf, &font_ui_14, COL_DIM, 12, 31);
      lv_obj_t* l = label(r, lap, &font_ui_24, COL_BEST, 0, 0);
      lv_obj_align(l, LV_ALIGN_RIGHT_MID, -82, 0);
      button(r, LV_SYMBOL_TRASH, W - 12 - 68, 7, 62, BTN_H,
             [](lv_event_t* e) {
               confirm(T(S_RESET_CONFIRM),
                       [](int idx) {
                         app.cfg.tracks[idx].recordMs = 0;
                         app.cfg.tracks[idx].recordBy[0] = 0;
                         appSave();
                         uiShowRecords();
                         note(T(S_DELETED));
                       },
                       asInt(lv_event_get_user_data(e)));
             },
             asPtr(i));
    } else {
      label(r, T(S_NO_RECORD), &font_ui_14, COL_DIM, 12, 31);
    }
  }
  show(scr, SCR_RECORDS);
}

// ---------------------------------------------------------------- settings
namespace {

enum { TAB_RACE, TAB_SYSTEM, TAB_LANGUAGE, TAB_ABOUT, TAB_COUNT };
int settingsTab = TAB_RACE;
lv_obj_t* settingsMinLap = nullptr;

lv_obj_t* settingRow(lv_obj_t* col, const char* title, int h = 54) {
  lv_obj_t* r = row(col, h);
  lv_obj_t* l = label(r, title, &font_ui_18, COL_TEXT, 12, 0);
  lv_obj_align(l, LV_ALIGN_LEFT_MID, 12, 0);
  return r;
}

// Row with a title at the left and a fixed text at the right.
void infoRow(lv_obj_t* col, const char* title, const char* value) {
  lv_obj_t* r = settingRow(col, title, 38);
  lv_obj_t* l = label(r, value, &font_ui_14, COL_DIM, 0, 0);
  lv_obj_align(l, LV_ALIGN_RIGHT_MID, -12, 0);
}

void minLapStep(lv_event_t* e) {
  int v = int(app.cfg.minLapMs) + asInt(lv_event_get_user_data(e)) * 500;
  app.cfg.minLapMs = uint16_t(v < 500 ? 500 : v > 10000 ? 10000 : v);
  lv_label_set_text_fmt(settingsMinLap, "%u.%u s", unsigned(app.cfg.minLapMs / 1000),
                        unsigned(app.cfg.minLapMs % 1000 / 100));
  app.dirty = true;
}

void settingsBack(lv_event_t*) {
  bool saved = app.dirty;
  if (saved) appSave();
  uiShowHome();
  if (saved) note(T(S_SAVED), COL_OK);
}

void tabRace(lv_obj_t* col) {
  const int RW = W - 12;
  lv_obj_t* r = settingRow(col, T(S_MIN_LAP));
  button(r, LV_SYMBOL_MINUS, RW - 250, 6, 62, BTN_H, minLapStep, asPtr(-1));
  settingsMinLap = cell(r, &font_ui_18, COL_TEXT, RW - 184, 16, 112, LV_TEXT_ALIGN_CENTER);
  lv_label_set_text_fmt(settingsMinLap, "%u.%u s", unsigned(app.cfg.minLapMs / 1000),
                        unsigned(app.cfg.minLapMs % 1000 / 100));
  button(r, LV_SYMBOL_PLUS, RW - 68, 6, 62, BTN_H, minLapStep, asPtr(1));

  r = settingRow(col, T(S_SHOW_FUEL));
  lv_obj_t* sw = lv_switch_create(r);
  lv_obj_align(sw, LV_ALIGN_RIGHT_MID, -12, 0);
  lv_obj_set_size(sw, 64, 34);
  lv_obj_set_ext_click_area(sw, 10);
  if (app.cfg.showFuel) lv_obj_add_state(sw, LV_STATE_CHECKED);
  lv_obj_add_event_cb(
      sw,
      [](lv_event_t* e) {
        app.cfg.showFuel = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED);
        app.dirty = true;
      },
      LV_EVENT_VALUE_CHANGED, nullptr);
}

void tabSystem(lv_obj_t* col) {
  const int RW = W - 12;
  lv_obj_t* r = settingRow(col, T(S_BRIGHTNESS));
  lv_obj_t* sl = lv_slider_create(r);
  lv_obj_set_size(sl, 210, 14);
  lv_obj_set_ext_click_area(sl, 16);
  lv_obj_align(sl, LV_ALIGN_RIGHT_MID, -22, 0);
  lv_slider_set_range(sl, 10, 100);
  lv_slider_set_value(sl, app.cfg.brightness, LV_ANIM_OFF);
  lv_obj_add_event_cb(
      sl,
      [](lv_event_t* e) {
        app.cfg.brightness = uint8_t(lv_slider_get_value(lv_event_get_target(e)));
        if (app.platform) app.platform->setBrightness(app.cfg.brightness);
        app.dirty = true;
      },
      LV_EVENT_VALUE_CHANGED, nullptr);

  r = settingRow(col, T(S_WIFI));
  char buf[80];
  snprintf(buf, sizeof buf, "%s  " LV_SYMBOL_RIGHT,
           app.cfg.wifiSsid[0] ? app.cfg.wifiSsid : T(S_WIFI_NOT_SET));
  button(r, buf, RW - 262, 6, 256, BTN_H, [](lv_event_t*) {
    if (app.dirty) appSave();
    wifiFromSettings = true;
    uiShowWifi();
  });

  r = settingRow(col, T(S_DISPLAY_TEST));
  button(r, LV_SYMBOL_RIGHT, RW - 110, 6, 104, BTN_H, [](lv_event_t*) {
    if (app.dirty) appSave();
    uiShowDisplayTest(0);
  });
}

void tabLanguage(lv_obj_t* col) {
  static const char* const names[LANG_COUNT] = {"Deutsch", "English", "한국어"};
  for (int i = 0; i < LANG_COUNT; i++) {
    bool on = app.cfg.lang == i;
    char buf[40];
    snprintf(buf, sizeof buf, on ? LV_SYMBOL_OK "  %s" : "%s", names[i]);
    button(col, buf, 0, 0, W - 12, 52,
           [](lv_event_t* e) {
             app.cfg.lang = uint8_t(asInt(lv_event_get_user_data(e)));
             i18nSetLang(app.cfg.lang);
             app.dirty = true;
             uiShowSettings();
           },
           asPtr(i), on ? COL_ACCENT : COL_PANEL);
  }
}

void tabAbout(lv_obj_t* col) {
  char buf[80];
  DeviceInfo d;
  memset(&d, 0, sizeof d);
  if (app.platform) app.platform->deviceInfo(d);
  infoRow(col, T(S_FIRMWARE), app.platform ? app.platform->firmwareVersion() : "");
  infoRow(col, T(S_CU_VERSION), app.link.version()[0] ? app.link.version() : "-");
  buf[0] = 0;
  if (app.platform) app.platform->netInfo(buf, sizeof buf);
  infoRow(col, T(S_ADDRESS), buf);
  if (app.cfg.wifiSsid[0] && d.rssi) snprintf(buf, sizeof buf, "%s  %d dBm", app.cfg.wifiSsid, int(d.rssi));
  else snprintf(buf, sizeof buf, "%s", app.cfg.wifiSsid[0] ? app.cfg.wifiSsid : T(S_WIFI_NOT_SET));
  infoRow(col, T(S_WIFI), buf);
  snprintf(buf, sizeof buf, "RAM %u KB   PSRAM %u KB", unsigned(d.heapKb), unsigned(d.psramKb));
  infoRow(col, T(S_MEMORY), buf);
  snprintf(buf, sizeof buf, "%u:%02u:%02u", unsigned(d.uptimeS / 3600), unsigned(d.uptimeS / 60 % 60),
           unsigned(d.uptimeS % 60));
  infoRow(col, T(S_UPTIME), buf);
  infoRow(col, "MAC", d.mac);
}

}  // namespace

void uiSelectSettingsTab(int tab) { settingsTab = tab < 0 || tab >= TAB_COUNT ? TAB_RACE : tab; }

void uiShowSettings() {
  lv_obj_t* scr = newScreen();
  header(scr, T(S_SETTINGS), settingsBack);

  // Tab bar.
  const StrId tabs[TAB_COUNT] = {S_RACE, S_SYSTEM, S_LANGUAGE, S_ABOUT};
  const int tw = (W - 12 - 3 * 4) / TAB_COUNT;
  for (int i = 0; i < TAB_COUNT; i++) {
    button(scr, T(tabs[i]), 6 + i * (tw + 4), HEADER_H + 6, tw, BTN_H,
           [](lv_event_t* e) {
             settingsTab = asInt(lv_event_get_user_data(e));
             uiShowSettings();
           },
           asPtr(i), i == settingsTab ? COL_ACCENT : COL_PANEL2);
  }

  lv_obj_t* col = column(scr, HEADER_H + 50);
  if (settingsTab == TAB_SYSTEM) tabSystem(col);
  else if (settingsTab == TAB_LANGUAGE) tabLanguage(col);
  else if (settingsTab == TAB_ABOUT) tabAbout(col);
  else tabRace(col);
  show(scr, SCR_SETTINGS);
}

// ---------------------------------------------------------------- display test
namespace {

const int TEST_STAGES = 6;
const uint32_t TEST_COLORS[TEST_STAGES - 1] = {0xff0000, 0x00ff00, 0x0000ff, 0xffffff, 0x000000};
const int DOT = 48;

struct {
  int stage;
  lv_obj_t* hint;
  lv_obj_t* pos;
  lv_obj_t* cursor;
  lv_obj_t* dots[5];
  bool hit[5];
} test;

void testTouch(lv_event_t*) {
  lv_indev_t* in = lv_indev_get_act();
  if (!in) return;
  lv_point_t p;
  lv_indev_get_point(in, &p);
  lv_label_set_text_fmt(test.pos, "x %d   y %d", int(p.x), int(p.y));
  lv_obj_clear_flag(test.cursor, LV_OBJ_FLAG_HIDDEN);
  lv_obj_set_pos(test.cursor, p.x - 7, p.y - 7);
  bool all = true;
  for (int i = 0; i < 5; i++) {
    lv_area_t a;
    lv_obj_get_coords(test.dots[i], &a);
    if (p.x >= a.x1 && p.x <= a.x2 && p.y >= a.y1 && p.y <= a.y2 && !test.hit[i]) {
      test.hit[i] = true;
      lv_obj_set_style_bg_color(test.dots[i], C(COL_OK), 0);
    }
    all &= test.hit[i];
  }
  if (all) {
    lv_label_set_text_fmt(test.hint, LV_SYMBOL_OK "  %s", T(S_TEST_DONE));
    lv_obj_set_style_text_color(test.hint, C(COL_OK), 0);
  }
}

void testBack(lv_event_t*) {
  settingsTab = TAB_SYSTEM;
  uiShowSettings();
}

}  // namespace

void uiShowDisplayTest(int stage) {
  test.stage = stage < 0 ? 0 : stage >= TEST_STAGES ? TEST_STAGES - 1 : stage;
  lv_obj_t* scr = newScreen();
  if (test.stage < TEST_STAGES - 1) {
    // One colour over the whole panel. Dead pixels and wrong colour order show here.
    uint32_t color = TEST_COLORS[test.stage];
    lv_obj_set_style_bg_color(scr, C(color), 0);
    bool dark = color == 0x000000 || color == 0x0000ff || color == 0xff0000;
    lv_obj_t* l = label(scr, "", &font_ui_18, dark ? 0xffffff : 0x000000, 0, 0);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text_fmt(l, "%d / %d\n%s", test.stage + 1, TEST_STAGES, T(S_TEST_TAP));
    lv_obj_center(l);
    lv_obj_add_event_cb(scr, [](lv_event_t*) { uiShowDisplayTest(test.stage + 1); }, LV_EVENT_CLICKED,
                        nullptr);
  } else {
    // Touch: a dot in each corner and one in the centre. Each turns green when
    // the reported position reaches it.
    lv_obj_set_style_bg_color(scr, C(0x000000), 0);
    test.hint = label(scr, T(S_TEST_TOUCH), &font_ui_18, COL_TEXT, 0, 0);
    lv_obj_align(test.hint, LV_ALIGN_TOP_MID, 0, 14);
    test.pos = label(scr, "", &font_ui_18, COL_DIM, 0, 0);
    lv_obj_set_width(test.pos, 200);
    lv_obj_set_style_text_align(test.pos, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(test.pos, LV_ALIGN_TOP_MID, 0, 44);
    const int px[5] = {0, W - DOT, 0, W - DOT, (W - DOT) / 2};
    const int py[5] = {0, 0, H - DOT, H - DOT, (H - DOT) / 2};
    for (int i = 0; i < 5; i++) {
      test.hit[i] = false;
      test.dots[i] = passive(panel(scr, px[i], py[i], DOT, DOT, COL_PANEL2));
      lv_obj_set_style_radius(test.dots[i], LV_RADIUS_CIRCLE, 0);
      lv_obj_set_style_border_width(test.dots[i], 2, 0);
      lv_obj_set_style_border_color(test.dots[i], C(COL_TEXT), 0);
    }
    test.cursor = passive(panel(scr, 0, 0, 14, 14, COL_ACCENT));
    lv_obj_set_style_radius(test.cursor, LV_RADIUS_CIRCLE, 0);
    lv_obj_add_flag(test.cursor, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(scr, testTouch, LV_EVENT_PRESSING, nullptr);
    char buf[48];
    snprintf(buf, sizeof buf, LV_SYMBOL_LEFT "  %s", T(S_SETTINGS));
    button(scr, buf, (W - 220) / 2, H - 50, 220, 42, testBack);
  }
  show(scr, SCR_TEST);
}

// ---------------------------------------------------------------- wifi
namespace {

const int MAX_SCAN = 12;
WifiNet scanNets[MAX_SCAN];
int scanCount = -1;     // -1 = not scanned yet
bool scanning = false;
char pendingSsid[33];   // network picked in the list, not stored yet
bool wifiWatch = false; // new credentials were applied, report how it went

struct {
  lv_obj_t* status;
  lv_obj_t* list;
  WifiState seen;
} wifi;

WifiState wifiState() { return app.platform ? app.platform->wifiState() : WifiState::AccessPoint; }

void wifiStatusRefresh() {
  WifiState st = wifiState();
  wifi.seen = st;
  char buf[64] = "";
  if (st == WifiState::Connecting) snprintf(buf, sizeof buf, "%s", T(S_WIFI_CONNECTING));
  else if (st == WifiState::Failed) snprintf(buf, sizeof buf, "%s", T(S_WIFI_FAILED));
  else if (app.platform) app.platform->netInfo(buf, sizeof buf);
  lv_label_set_text(wifi.status, buf);
  lv_obj_set_style_text_color(wifi.status, C(wifiColor(st)), 0);
}

void wifiStore(const char* pass) {
  snprintf(app.cfg.wifiSsid, sizeof app.cfg.wifiSsid, "%s", pendingSsid);
  snprintf(app.cfg.wifiPass, sizeof app.cfg.wifiPass, "%s", pass);
  appSave();
  if (app.platform) app.platform->wifiApply(app.cfg);
  wifiWatch = app.cfg.wifiSsid[0] != 0;
  uiShowWifi();
  if (wifiWatch) note(T(S_WIFI_CONNECTING));
}

void wifiAskPassword() {
  // Offer the stored password only for the network it belongs to.
  bool same = !strcmp(pendingSsid, app.cfg.wifiSsid);
  editText(T(S_WIFI_PASSWORD), same ? app.cfg.wifiPass : "", 64, true, wifiStore, uiShowWifi);
}

void wifiNameDone(const char* text) {
  while (*text == ' ') text++;
  if (!*text) {
    uiShowWifi();
    return;
  }
  snprintf(pendingSsid, sizeof pendingSsid, "%s", text);
  wifiAskPassword();
}

void wifiPick(lv_event_t* e) {
  const WifiNet& n = scanNets[asInt(lv_event_get_user_data(e))];
  snprintf(pendingSsid, sizeof pendingSsid, "%s", n.ssid);
  if (n.secure) wifiAskPassword();
  else wifiStore("");
}

void wifiScanBegin() {
  if (scanning || !app.platform) return;
  scanning = true;
  app.platform->wifiScanStart();
}

void wifiFillList() {
  lv_obj_clean(wifi.list);
  if (scanning) {
    label(wifi.list, T(S_WIFI_SCANNING), &font_ui_18, COL_DIM, 0, 0);
    return;
  }
  if (scanCount == 0) label(wifi.list, T(S_WIFI_NONE), &font_ui_18, COL_DIM, 0, 0);
  const int RW = W - 12;
  for (int i = 0; i < scanCount; i++) {
    const WifiNet& n = scanNets[i];
    lv_obj_t* r = row(wifi.list, 48);
    lv_obj_set_style_bg_color(r, C(COL_PANEL2), LV_STATE_PRESSED);
    lv_obj_add_event_cb(r, wifiPick, LV_EVENT_CLICKED, asPtr(i));
    bool inUse = !strcmp(n.ssid, app.cfg.wifiSsid);
    lv_obj_t* l = cell(r, &font_ui_18, COL_TEXT, 14, 13, RW - 90, LV_TEXT_ALIGN_LEFT);
    lv_label_set_long_mode(l, LV_LABEL_LONG_DOT);
    lv_obj_set_height(l, 24);
    if (inUse) lv_label_set_text_fmt(l, LV_SYMBOL_OK "  %s", n.ssid);
    else lv_label_set_text(l, n.ssid);
    if (n.secure) padlock(r, RW - 62, 17);
    signalBars(r, RW - 38, 33, n.rssi);
  }
  char buf[48];
  snprintf(buf, sizeof buf, "%s", T(S_WIFI_OTHER));
  button(wifi.list, buf, 0, 0, RW, 48, [](lv_event_t*) {
    editText(T(S_WIFI), "", 32, false, wifiNameDone, uiShowWifi);
  });
}

void wifiForget(int) {
  pendingSsid[0] = 0;
  wifiStore("");
  note(T(S_DELETED));
}

// Runs on every screen: scan results, and the outcome of a new connection.
void wifiRefresh() {
  if (scanning && app.platform) {
    int n = app.platform->wifiScanResult(scanNets, MAX_SCAN);
    if (n >= 0) {
      scanning = false;
      scanCount = n;
      if (current == SCR_WIFI) wifiFillList();
    }
  }
  WifiState st = wifiState();
  if (wifiWatch && st != WifiState::Connecting) {
    wifiWatch = false;
    if (st == WifiState::Connected) note(T(S_WIFI_CONNECTED), COL_OK);
    else if (st == WifiState::Failed) note(T(S_WIFI_FAILED), COL_ACCENT);
  }
  if (current == SCR_WIFI && st != wifi.seen) wifiStatusRefresh();
}

}  // namespace

void uiShowWifi() {
  lv_obj_t* scr = newScreen();
  lv_obj_t* bar = header(scr, T(S_WIFI), [](lv_event_t*) {
    if (wifiFromSettings) {
      settingsTab = TAB_SYSTEM;
      uiShowSettings();
    } else {
      uiShowHome();
    }
  });
  button(bar, LV_SYMBOL_REFRESH, W - 72, 4, 68, BTN_H,
         [](lv_event_t*) {
           wifiScanBegin();
           wifiFillList();
         },
         nullptr, COL_ACCENT);

  // The network the board uses now.
  bool set = app.cfg.wifiSsid[0] != 0;
  lv_obj_t* card = panel(scr, 6, HEADER_H + 6, W - 12, 56, COL_PANEL);
  lv_obj_t* name = cell(card, &font_ui_18, COL_TEXT, 14, 6, W - 12 - 90, LV_TEXT_ALIGN_LEFT);
  lv_label_set_long_mode(name, LV_LABEL_LONG_DOT);
  lv_obj_set_height(name, 24);
  lv_label_set_text(name, set ? app.cfg.wifiSsid : T(S_WIFI_NOT_SET));
  wifi.status = cell(card, &font_ui_14, COL_DIM, 14, 32, W - 12 - 90, LV_TEXT_ALIGN_LEFT);
  wifiStatusRefresh();
  if (set) {
    button(card, LV_SYMBOL_TRASH, W - 12 - 68, 7, 62, BTN_H,
           [](lv_event_t*) { confirm(T(S_WIFI_FORGET_CONFIRM), wifiForget, 0); });
  }

  wifi.list = column(scr, HEADER_H + 64);
  if (scanCount < 0) wifiScanBegin();
  wifiFillList();
  show(scr, SCR_WIFI);
}

// ---------------------------------------------------------------- init

void uiShowNote() { note(T(S_SAVED), COL_OK); }

void uiRefreshNow() {
  wifiRefresh();
  if (current == SCR_LIVE) liveRefresh();
  else if (current == SCR_HOME) homeRefresh();
}

void uiInit() {
  lv_disp_t* disp = lv_disp_get_default();
  lv_theme_t* th = lv_theme_default_init(disp, lv_color_hex(COL_ACCENT), lv_color_hex(0x1565c0),
                                         true, &font_ui_18);
  lv_disp_set_theme(disp, th);
  lv_timer_create([](lv_timer_t*) { uiRefreshNow(); }, 100, nullptr);
  uiShowHome();
}
