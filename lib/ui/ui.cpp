#include "ui.h"

#include "layout_data.h"

#include <stdio.h>
#include <string.h>

#include "app.h"
#include "fmt.h"
#include "lvgl.h"

LV_FONT_DECLARE(font_ui_14)
LV_FONT_DECLARE(font_ui_18)
LV_FONT_DECLARE(font_ui_24)

namespace {

const int W = 480;
const int H = 320;
const int HEADER_H = 40;

const uint32_t COL_BG = 0x0f1318;
const uint32_t COL_PANEL = 0x1b222b;
const uint32_t COL_PANEL2 = 0x262f3a;
const uint32_t COL_ACCENT = 0xe10600;
const uint32_t COL_TEXT = 0xf2f4f7;
const uint32_t COL_DIM = 0x8a96a3;
const uint32_t COL_BEST = 0xc66bff;
const uint32_t COL_OK = 0x35c26b;
const uint32_t COL_LIGHT_OFF = 0x3a1414;

// Controller colours, 1..6.
const uint32_t SLOT_COLORS[MAX_SLOTS] = {0xe53935, 0x1e88e5, 0xfdd835, 0x43a047, 0xfb8c00, 0xeceff1};

enum Screen { SCR_NONE, SCR_HOME, SCR_LIST, SCR_EDIT, SCR_SETUP, SCR_LIVE, SCR_RESULTS, SCR_RECORDS,
              SCR_SETTINGS, SCR_WIFI, SCR_LAYOUT };
Screen current = SCR_NONE;

lv_color_t C(uint32_t hex) { return lv_color_hex(hex); }
void* asPtr(int v) { return (void*)(intptr_t)v; }
int asInt(void* p) { return int((intptr_t)p); }

// ---------------------------------------------------------------- helpers

void show(lv_obj_t* scr, Screen id) {
  lv_obj_t* old = lv_scr_act();
  current = id;
  lv_scr_load(scr);
  if (old && old != scr) lv_obj_del_async(old);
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
  lv_obj_set_style_radius(b, 8, 0);
  lv_obj_set_style_pad_all(b, 0, 0);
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
  lv_obj_set_style_radius(p, 8, 0);
  lv_obj_set_style_pad_all(p, 0, 0);
  lv_obj_clear_flag(p, LV_OBJ_FLAG_SCROLLABLE);
  return p;
}

// Header bar with a back button. Returns the bar so callers can add buttons.
lv_obj_t* header(lv_obj_t* scr, const char* title, lv_event_cb_t back) {
  lv_obj_t* bar = panel(scr, 0, 0, W, HEADER_H, COL_PANEL);
  lv_obj_set_style_radius(bar, 0, 0);
  button(bar, LV_SYMBOL_LEFT, 4, 3, 48, 34, back);
  lv_obj_t* t = label(bar, title, &font_ui_18, COL_TEXT, 62, 0);
  lv_obj_align(t, LV_ALIGN_LEFT_MID, 62, 0);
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

lv_obj_t* row(lv_obj_t* col, int h = 46) {
  lv_obj_t* r = lv_obj_create(col);
  lv_obj_set_size(r, W - 12, h);
  lv_obj_set_style_bg_color(r, C(COL_PANEL), 0);
  lv_obj_set_style_border_width(r, 0, 0);
  lv_obj_set_style_radius(r, 8, 0);
  lv_obj_set_style_pad_all(r, 0, 0);
  lv_obj_clear_flag(r, LV_OBJ_FLAG_SCROLLABLE);
  return r;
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
  lv_obj_t* net;
} home;

void homeRefresh() {
  bool ok = app.link.connected(app.nowMs);
  lv_obj_set_style_bg_color(home.cuDot, C(ok ? COL_OK : COL_ACCENT), 0);
  lv_label_set_text(home.cuText, T(ok ? S_CU_OK : S_CU_OFF));
  char buf[64] = "";
  if (app.platform) app.platform->netInfo(buf, sizeof buf);
  lv_label_set_text(home.net, buf);
}

void tile(lv_obj_t* scr, int col, int rowIdx, const char* icon, StrId text, lv_event_cb_t cb,
          uint32_t color) {
  const int tw = 150, th = 112, gap = 9;
  int x = 6 + col * (tw + gap);
  int y = 60 + rowIdx * (th + gap);
  lv_obj_t* b = lv_btn_create(scr);
  lv_obj_set_pos(b, x, y);
  lv_obj_set_size(b, tw, th);
  lv_obj_set_style_bg_color(b, C(color), 0);
  lv_obj_set_style_radius(b, 12, 0);
  lv_obj_set_style_shadow_width(b, 0, 0);
  lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, nullptr);
  lv_obj_t* i = lv_label_create(b);
  lv_label_set_text(i, icon);
  lv_obj_set_style_text_font(i, &lv_font_montserrat_40, 0);
  lv_obj_set_style_text_color(i, C(COL_TEXT), 0);
  lv_obj_align(i, LV_ALIGN_CENTER, 0, -14);
  lv_obj_t* l = lv_label_create(b);
  lv_label_set_text(l, T(text));
  lv_obj_set_style_text_font(l, &font_ui_18, 0);
  lv_obj_set_style_text_color(l, C(COL_TEXT), 0);
  lv_obj_align(l, LV_ALIGN_BOTTOM_MID, 0, 0);
}

}  // namespace

void uiShowHome() {
  lv_obj_t* scr = newScreen();
  // Chequered strip + title.
  for (int i = 0; i < 4; i++) {
    lv_obj_t* sq = panel(scr, 8 + (i % 2) * 10, 10 + (i / 2) * 10, 10, 10,
                         (i == 0 || i == 3) ? COL_TEXT : COL_PANEL2);
    lv_obj_set_style_radius(sq, 0, 0);
  }
  label(scr, "SLOTCAR MONITOR", &font_ui_24, COL_TEXT, 36, 8);
  lv_obj_t* stripe = panel(scr, 0, 48, W, 3, COL_ACCENT);
  lv_obj_set_style_radius(stripe, 0, 0);

  home.cuDot = panel(scr, 300, 9, 10, 10, COL_ACCENT);
  lv_obj_set_style_radius(home.cuDot, LV_RADIUS_CIRCLE, 0);
  home.cuText = label(scr, "", &font_ui_14, COL_TEXT, 316, 4);
  home.net = cell(scr, &font_ui_14, COL_DIM, 300, 24, 174, LV_TEXT_ALIGN_LEFT);

  tile(scr, 0, 0, LV_SYMBOL_PLAY, S_RACE, [](lv_event_t*) { uiShowSetup(true); }, COL_ACCENT);
  tile(scr, 1, 0, LV_SYMBOL_LOOP, S_PRACTICE, [](lv_event_t*) { uiShowSetup(false); }, 0x1565c0);
  tile(scr, 2, 0, LV_SYMBOL_LIST, S_RECORDS, [](lv_event_t*) { uiShowRecords(); }, 0x6a1b9a);
  tile(scr, 0, 1, LV_SYMBOL_EDIT, S_DRIVERS, [](lv_event_t*) { uiShowDrivers(); }, COL_PANEL2);
  tile(scr, 1, 1, LV_SYMBOL_SHUFFLE, S_TRACKS, [](lv_event_t*) { uiShowTracks(); }, COL_PANEL2);
  tile(scr, 2, 1, LV_SYMBOL_SETTINGS, S_SETTINGS, [](lv_event_t*) { uiShowSettings(); }, COL_PANEL2);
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
    }
  }
  showList();
}

void listDelete(int i) {
  if (listIsTracks) configRemoveTrack(app.cfg, i);
  else configRemoveDriver(app.cfg, i);
  appSave();
  showList();
}

void showList() {
  lv_obj_t* scr = newScreen();
  lv_obj_t* bar = header(scr, T(listIsTracks ? S_TRACKS : S_DRIVERS), backHome);
  button(bar, LV_SYMBOL_PLUS, W - 60, 3, 56, 34,
         [](lv_event_t*) {
           if (listCount() >= listMax()) {
             toast(T(S_LIST_FULL));
             return;
           }
           listEditIndex = -1;
           editText(T(listIsTracks ? S_NEW_TRACK : S_NEW_DRIVER), "", NAME_LEN, false, listNameDone,
                    showList);
         },
         nullptr, COL_ACCENT);
  if (listIsTracks) {
    char ideas[48];
    snprintf(ideas, sizeof ideas, LV_SYMBOL_IMAGE "  %s", T(S_LAYOUTS));
    button(bar, ideas, W - 60 - 176, 3, 170, 34, [](lv_event_t*) { uiShowLayouts(); });
  }
  lv_obj_t* col = column(scr);
  for (int i = 0; i < listCount(); i++) {
    lv_obj_t* r = row(col);
    lv_obj_t* l = label(r, listName(i), &font_ui_18, COL_TEXT, 14, 0);
    lv_obj_align(l, LV_ALIGN_LEFT_MID, 14, 0);
    button(r, LV_SYMBOL_EDIT, W - 12 - 116, 5, 52, 36,
           [](lv_event_t* e) {
             listEditIndex = asInt(lv_event_get_user_data(e));
             editText(T(S_NAME), listName(listEditIndex), NAME_LEN, false, listNameDone, showList);
           },
           asPtr(i));
    button(r, LV_SYMBOL_TRASH, W - 12 - 58, 5, 52, 36,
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
    setup.btnLaps = button(scr, T(S_LAPS), 10, y, 100, 40, [](lv_event_t*) {
      app.cfg.raceMode = MODE_LAPS;
      setupRefreshMode();
    });
    setup.btnTime = button(scr, T(S_TIME), 116, y, 100, 40, [](lv_event_t*) {
      app.cfg.raceMode = MODE_TIME;
      setupRefreshMode();
    });
    lv_obj_t* minus = button(scr, LV_SYMBOL_MINUS, 246, y, 52, 40, setupStep, asPtr(-1));
    lv_obj_add_event_cb(minus, setupStep, LV_EVENT_LONG_PRESSED_REPEAT, asPtr(-1));
    setup.value = cell(scr, &font_ui_18, COL_TEXT, 300, y + 9, 116, LV_TEXT_ALIGN_CENTER);
    lv_obj_t* plus = button(scr, LV_SYMBOL_PLUS, 418, y, 52, 40, setupStep, asPtr(1));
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

// Colours by LayoutLine kind, see layout_data.h.
const uint32_t LAYOUT_COLORS[9] = {0x9aa4af, 0xe53935, 0xfb8c00, 0xfdd835, 0x9c6bff, 0x42a5f5, 0x26c6a6, 0xec5fa8, 0x00bcd4};

const uint32_t LAYOUT_BRIDGE_EDGE = 0xff7043;

void layoutLine(lv_obj_t* parent, const LayoutLine& ln, int width, uint32_t color) {
  lv_obj_t* l = lv_line_create(parent);
  lv_line_set_points(l, &kLayoutPoints[ln.first], ln.count);
  lv_obj_set_style_line_width(l, width, 0);
  lv_obj_set_style_line_color(l, C(color), 0);
  lv_obj_set_style_line_rounded(l, true, 0);
}

void layoutDraw(lv_obj_t* scr, const LayoutInfo& li) {
  lv_obj_t* view = panel(scr, 6, HEADER_H + 4, LAYOUT_VIEW_W, LAYOUT_VIEW_H, COL_PANEL);
  // Track on the floor first, bridges on top with a dark edge so the crossing reads.
  for (int pass = 0; pass < 2; pass++) {
    for (int i = 0; i < li.lineCount; i++) {
      const LayoutLine& ln = kLayoutLines[li.firstLine + i];
      bool up = ln.kind & 0x80;
      if (up != (pass == 1)) continue;
      if (up) layoutLine(view, ln, li.lineWidth + 8, COL_PANEL);
    }
    for (int i = 0; i < li.lineCount && pass == 1; i++) {
      const LayoutLine& ln = kLayoutLines[li.firstLine + i];
      if (ln.kind & 0x80) layoutLine(view, ln, li.lineWidth + 4, LAYOUT_BRIDGE_EDGE);
    }
    for (int i = 0; i < li.lineCount; i++) {
      const LayoutLine& ln = kLayoutLines[li.firstLine + i];
      bool up = ln.kind & 0x80;
      if (up != (pass == 1)) continue;
      layoutLine(view, ln, li.lineWidth, LAYOUT_COLORS[(ln.kind & 0x0f) <= 8 ? (ln.kind & 0x0f) : 0]);
    }
  }
  for (int i = 0; i < li.loopCount; i++) {
    const LayoutLoop& lp = kLayoutLoops[li.firstLoop + i];
    lv_obj_t* ring = lv_obj_create(view);
    lv_obj_set_size(ring, lp.r * 2, lp.r * 2);
    lv_obj_set_pos(ring, lp.x - lp.r, lp.y - lp.r);
    lv_obj_set_style_radius(ring, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(ring, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_color(ring, C(LAYOUT_COLORS[7]), 0);
    lv_obj_set_style_border_width(ring, li.lineWidth > 8 ? 5 : 4, 0);
    lv_obj_clear_flag(ring, LV_OBJ_FLAG_SCROLLABLE);
  }
}

void layoutStep(lv_event_t* e) {
  layoutIndex = (layoutIndex + asInt(lv_event_get_user_data(e)) + LAYOUT_COUNT) % LAYOUT_COUNT;
  uiShowLayouts();
}

}  // namespace

void uiSelectLayout(int index, bool parts) {
  layoutIndex = index < 0 ? 0 : index >= LAYOUT_COUNT ? LAYOUT_COUNT - 1 : index;
  layoutShowParts = parts;
}

void uiShowLayouts() {
  const LayoutInfo& li = kLayouts[layoutIndex];
  lv_obj_t* scr = newScreen();
  lv_obj_t* bar = header(scr, "", [](lv_event_t*) { uiShowTracks(); });
  lv_obj_t* title = cell(bar, &font_ui_18, COL_TEXT, 60, 9, 200, LV_TEXT_ALIGN_LEFT);
  lv_label_set_long_mode(title, LV_LABEL_LONG_DOT);
  lv_obj_set_size(title, 204, 24);
  lv_label_set_text(title, li.name);
  button(bar, layoutShowParts ? LV_SYMBOL_IMAGE : LV_SYMBOL_LIST, W - 214, 3, 48, 34,
         [](lv_event_t*) {
           layoutShowParts = !layoutShowParts;
           uiShowLayouts();
         },
         nullptr, layoutShowParts ? COL_ACCENT : COL_PANEL2);
  button(bar, LV_SYMBOL_LEFT, W - 160, 3, 44, 34, layoutStep, asPtr(-1));
  lv_obj_t* pos = cell(bar, &font_ui_14, COL_DIM, W - 114, 11, 62, LV_TEXT_ALIGN_CENTER);
  lv_label_set_text_fmt(pos, "%d / %d", layoutIndex + 1, int(LAYOUT_COUNT));
  button(bar, LV_SYMBOL_RIGHT, W - 50, 3, 44, 34, layoutStep, asPtr(1));

  if (layoutShowParts) {
    lv_obj_t* box = panel(scr, 6, HEADER_H + 4, LAYOUT_VIEW_W, LAYOUT_VIEW_H, COL_PANEL);
    lv_obj_add_flag(box, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(box, LV_DIR_VER);
    lv_obj_set_style_pad_all(box, 10, 0);
    lv_obj_t* l = label(box, li.parts, &font_ui_14, COL_TEXT, 0, 0);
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
  if (li.needsParts) label(scr, T(S_LAYOUT_BUY), &font_ui_14, COL_ACCENT, 12, y + 32);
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
    lv_obj_t* r = row(col, 52);
    label(r, t.name, &font_ui_18, COL_TEXT, 12, 4);
    if (t.recordMs) {
      char lap[16];
      fmtLap(lap, sizeof lap, t.recordMs);
      snprintf(buf, sizeof buf, "%s", t.recordBy);
      label(r, buf, &font_ui_14, COL_DIM, 12, 28);
      lv_obj_t* l = label(r, lap, &font_ui_24, COL_BEST, 0, 0);
      lv_obj_align(l, LV_ALIGN_RIGHT_MID, -76, 0);
      button(r, LV_SYMBOL_TRASH, W - 12 - 60, 7, 52, 38,
             [](lv_event_t* e) {
               confirm(T(S_RESET_CONFIRM),
                       [](int idx) {
                         app.cfg.tracks[idx].recordMs = 0;
                         app.cfg.tracks[idx].recordBy[0] = 0;
                         appSave();
                         uiShowRecords();
                       },
                       asInt(lv_event_get_user_data(e)));
             },
             asPtr(i));
    } else {
      label(r, T(S_NO_RECORD), &font_ui_14, COL_DIM, 12, 28);
    }
  }
  show(scr, SCR_RECORDS);
}

// ---------------------------------------------------------------- settings
namespace {

lv_obj_t* settingsMinLap = nullptr;

lv_obj_t* settingRow(lv_obj_t* col, StrId title) {
  lv_obj_t* r = row(col);
  lv_obj_t* l = label(r, T(title), &font_ui_18, COL_TEXT, 12, 0);
  lv_obj_align(l, LV_ALIGN_LEFT_MID, 12, 0);
  return r;
}

void minLapStep(lv_event_t* e) {
  int v = int(app.cfg.minLapMs) + asInt(lv_event_get_user_data(e)) * 500;
  app.cfg.minLapMs = uint16_t(v < 500 ? 500 : v > 10000 ? 10000 : v);
  lv_label_set_text_fmt(settingsMinLap, "%u.%u s", unsigned(app.cfg.minLapMs / 1000),
                        unsigned(app.cfg.minLapMs % 1000 / 100));
  app.dirty = true;
}

void settingsBack(lv_event_t*) {
  if (app.dirty) appSave();
  uiShowHome();
}

}  // namespace

void uiShowSettings() {
  lv_obj_t* scr = newScreen();
  header(scr, T(S_SETTINGS), settingsBack);
  lv_obj_t* col = column(scr);
  const int RW = W - 12;

  lv_obj_t* r = settingRow(col, S_LANGUAGE);
  static const char* const names[LANG_COUNT] = {"Deutsch", "English", "한국어"};
  for (int i = 0; i < LANG_COUNT; i++) {
    button(r, names[i], RW - 312 + i * 104, 5, 98, 36,
           [](lv_event_t* e) {
             app.cfg.lang = uint8_t(asInt(lv_event_get_user_data(e)));
             i18nSetLang(app.cfg.lang);
             app.dirty = true;
             uiShowSettings();
           },
           asPtr(i), app.cfg.lang == i ? COL_ACCENT : COL_PANEL2);
  }

  r = settingRow(col, S_BRIGHTNESS);
  lv_obj_t* sl = lv_slider_create(r);
  lv_obj_set_size(sl, 210, 12);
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

  r = settingRow(col, S_MIN_LAP);
  button(r, LV_SYMBOL_MINUS, RW - 232, 5, 52, 36, minLapStep, asPtr(-1));
  settingsMinLap = cell(r, &font_ui_18, COL_TEXT, RW - 176, 12, 114, LV_TEXT_ALIGN_CENTER);
  lv_label_set_text_fmt(settingsMinLap, "%u.%u s", unsigned(app.cfg.minLapMs / 1000),
                        unsigned(app.cfg.minLapMs % 1000 / 100));
  button(r, LV_SYMBOL_PLUS, RW - 58, 5, 52, 36, minLapStep, asPtr(1));

  r = settingRow(col, S_SHOW_FUEL);
  lv_obj_t* sw = lv_switch_create(r);
  lv_obj_align(sw, LV_ALIGN_RIGHT_MID, -10, 0);
  if (app.cfg.showFuel) lv_obj_add_state(sw, LV_STATE_CHECKED);
  lv_obj_add_event_cb(
      sw,
      [](lv_event_t* e) {
        app.cfg.showFuel = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED);
        app.dirty = true;
      },
      LV_EVENT_VALUE_CHANGED, nullptr);

  r = settingRow(col, S_WIFI);
  char buf[80];
  snprintf(buf, sizeof buf, "%s  " LV_SYMBOL_RIGHT,
           app.cfg.wifiSsid[0] ? app.cfg.wifiSsid : T(S_WIFI_NOT_SET));
  button(r, buf, RW - 262, 5, 256, 36, [](lv_event_t*) { uiShowWifi(); });

  r = settingRow(col, S_NETWORK);
  buf[0] = 0;
  if (app.platform) app.platform->netInfo(buf, sizeof buf);
  lv_obj_t* l = label(r, buf, &font_ui_14, COL_DIM, 0, 0);
  lv_obj_align(l, LV_ALIGN_RIGHT_MID, -10, 0);

  r = settingRow(col, S_FIRMWARE);
  snprintf(buf, sizeof buf, "%s   |   %s %s", app.platform ? app.platform->firmwareVersion() : "",
           T(S_CU_VERSION), app.link.version()[0] ? app.link.version() : "-");
  l = label(r, buf, &font_ui_14, COL_DIM, 0, 0);
  lv_obj_align(l, LV_ALIGN_RIGHT_MID, -10, 0);

  show(scr, SCR_SETTINGS);
}

// ---------------------------------------------------------------- wifi
namespace {

const int MAX_SCAN = 10;
char scanNames[MAX_SCAN][33];
int scanCount = -1;  // -1 = not scanned yet

void wifiPasswordDone(const char* text) {
  snprintf(app.cfg.wifiPass, sizeof app.cfg.wifiPass, "%s", text);
  appSave();
  if (app.platform) app.platform->wifiApply(app.cfg);
  uiShowSettings();
}

void wifiAskPassword() {
  editText(T(S_WIFI_PASSWORD), app.cfg.wifiPass, 64, true, wifiPasswordDone, uiShowWifi);
}

void wifiNameDone(const char* text) {
  snprintf(app.cfg.wifiSsid, sizeof app.cfg.wifiSsid, "%s", text);
  wifiAskPassword();
}

}  // namespace

void uiShowWifi() {
  lv_obj_t* scr = newScreen();
  header(scr, T(S_WIFI), [](lv_event_t*) { uiShowSettings(); });
  button(scr, T(S_WIFI_SEARCH), 8, HEADER_H + 8, 228, 42,
         [](lv_event_t*) {
           scanCount = app.platform ? app.platform->wifiScan(scanNames, MAX_SCAN) : 0;
           uiShowWifi();
         },
         nullptr, COL_ACCENT);
  button(scr, T(S_WIFI_MANUAL), 244, HEADER_H + 8, 228, 42, [](lv_event_t*) {
    editText(T(S_WIFI), app.cfg.wifiSsid, 32, false, wifiNameDone, uiShowWifi);
  });
  lv_obj_t* col = column(scr, HEADER_H + 56);
  if (scanCount == 0) {
    label(col, T(S_WIFI_NONE), &font_ui_18, COL_DIM, 0, 0);
  }
  for (int i = 0; i < scanCount; i++) {
    lv_obj_t* b = button(col, scanNames[i], 0, 0, W - 12, 42,
                         [](lv_event_t* e) {
                           int idx = asInt(lv_event_get_user_data(e));
                           snprintf(app.cfg.wifiSsid, sizeof app.cfg.wifiSsid, "%s", scanNames[idx]);
                           wifiAskPassword();
                         },
                         asPtr(i));
    (void)b;
  }
  show(scr, SCR_WIFI);
}

// ---------------------------------------------------------------- init

void uiRefreshNow() {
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
