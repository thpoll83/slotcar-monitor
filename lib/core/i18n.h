// German and English UI strings.
#pragma once
#include <stdint.h>

#define I18N_STRINGS(X)                                                              \
  X(APP_TITLE, "Slotcar Monitor", "Slotcar Monitor")                                 \
  X(PRACTICE, "Training", "Practice")                                                \
  X(RACE, "Rennen", "Race")                                                          \
  X(DRIVERS, "Fahrer", "Drivers")                                                    \
  X(TRACKS, "Strecken", "Tracks")                                                    \
  X(RECORDS, "Rekorde", "Records")                                                   \
  X(SETTINGS, "Einstellungen", "Settings")                                           \
  X(CU_OK, "CU verbunden", "CU connected")                                           \
  X(CU_OFF, "CU nicht verbunden", "CU not connected")                                \
  X(TRACK, "Strecke", "Track")                                                       \
  X(LAPS, "Runden", "Laps")                                                          \
  X(TIME, "Zeit", "Time")                                                            \
  X(MINUTES_SHORT, "min", "min")                                                     \
  X(START, "START", "START")                                                         \
  X(NO_DRIVER, "- frei -", "- free -")                                               \
  X(NEED_DRIVER, "Bitte mindestens einen Fahrer wählen.", "Pick at least one driver.") \
  X(NEED_TRACK, "Bitte zuerst eine Strecke anlegen.", "Add a track first.")          \
  X(COL_DRIVER, "Fahrer", "Driver")                                                  \
  X(COL_LAPS, "Rd.", "Laps")                                                         \
  X(COL_LAST, "Letzte", "Last")                                                      \
  X(COL_BEST, "Beste", "Best")                                                       \
  X(COL_GAP, "Abstand", "Gap")                                                       \
  X(LAP, "Runde", "Lap")                                                             \
  X(LAP_UNIT, "Rd.", "lap")                                                          \
  X(PAUSE, "Pause", "Pause")                                                         \
  X(RESUME, "Weiter", "Resume")                                                      \
  X(END, "Beenden", "End")                                                           \
  X(END_CONFIRM, "Rennen wirklich beenden?", "End the race now?")                    \
  X(GET_READY, "Achtung ...", "Get ready ...")                                       \
  X(PAUSED, "Pause", "Paused")                                                       \
  X(FALSE_START, "Fehlstart!", "False start!")                                       \
  X(RESTART, "Neustart", "Restart")                                                  \
  X(WAIT_CU, "Warte auf Control Unit ...", "Waiting for Control Unit ...")           \
  X(LAST_LAP, "Letzte Runde!", "Final lap!")                                         \
  X(FINISH, "Ziel!", "Finish!")                                                      \
  X(RESULT, "Ergebnis", "Result")                                                    \
  X(NEW_RECORD, "Neuer Streckenrekord", "New track record")                          \
  X(REMATCH, "Nochmal", "Rematch")                                                   \
  X(HOME, "Menü", "Menu")                                                            \
  X(NO_RECORD, "kein Rekord", "no record")                                           \
  X(RESET, "Löschen", "Clear")                                                       \
  X(RESET_CONFIRM, "Rekord löschen?", "Clear this record?")                          \
  X(DELETE_CONFIRM, "Wirklich löschen?", "Really delete?")                           \
  X(YES, "Ja", "Yes")                                                                \
  X(NO, "Nein", "No")                                                                \
  X(NAME, "Name", "Name")                                                            \
  X(NEW_DRIVER, "Neuer Fahrer", "New driver")                                        \
  X(NEW_TRACK, "Neue Strecke", "New track")                                          \
  X(LIST_FULL, "Liste ist voll.", "The list is full.")                               \
  X(LANGUAGE, "Sprache", "Language")                                                 \
  X(BRIGHTNESS, "Helligkeit", "Brightness")                                          \
  X(MIN_LAP, "Kürzeste Runde", "Shortest lap")                                       \
  X(SHOW_FUEL, "Tank / Boxenstopps", "Fuel / pit stops")                             \
  X(WIFI, "WLAN", "Wi-Fi")                                                           \
  X(WIFI_PASSWORD, "WLAN-Passwort", "Wi-Fi password")                                \
  X(WIFI_SEARCH, "Netze suchen", "Scan networks")                                    \
  X(WIFI_MANUAL, "Name eingeben", "Enter name")                                      \
  X(WIFI_NONE, "Kein Netz gefunden.", "No network found.")                           \
  X(WIFI_NOT_SET, "nicht eingerichtet", "not set up")                                \
  X(NETWORK, "Netzwerk", "Network")                                                  \
  X(FIRMWARE, "Firmware", "Firmware")                                                \
  X(CU_VERSION, "Control Unit", "Control Unit")                                      \
  X(BEST_LAP, "Schnellste Runde", "Fastest lap")                                     \
  X(OK, "OK", "OK")

enum StrId : uint8_t {
#define X(id, de, en) S_##id,
  I18N_STRINGS(X)
#undef X
  S_COUNT
};

void i18nSetLang(uint8_t lang);
uint8_t i18nLang();
const char* T(StrId id);
