// German, English and Korean UI strings.
#pragma once
#include <stdint.h>

#define I18N_STRINGS(X)                                                                                     \
  X(APP_TITLE, "Slotcar Monitor", "Slotcar Monitor", "Slotcar Monitor")                                     \
  X(PRACTICE, "Training", "Practice", "연습")                                                                 \
  X(RACE, "Rennen", "Race", "레이스")                                                                          \
  X(DRIVERS, "Fahrer", "Drivers", "드라이버")                                                                   \
  X(TRACKS, "Strecken", "Tracks", "트랙")                                                                     \
  X(RECORDS, "Rekorde", "Records", "기록")                                                                    \
  X(SETTINGS, "Einstellungen", "Settings", "설정")                                                            \
  X(CU_OK, "CU verbunden", "CU connected", "CU 연결됨")                                                        \
  X(CU_OFF, "CU nicht verbunden", "CU not connected", "CU 연결 안 됨")                                          \
  X(TRACK, "Strecke", "Track", "트랙")                                                                        \
  X(LAPS, "Runden", "Laps", "랩")                                                                            \
  X(TIME, "Zeit", "Time", "시간")                                                                             \
  X(MINUTES_SHORT, "min", "min", "분")                                                                       \
  X(START, "START", "START", "시작")                                                                          \
  X(NO_DRIVER, "- frei -", "- free -", "- 없음 -")                                                            \
  X(NEED_DRIVER, "Bitte mindestens einen Fahrer wählen.", "Pick at least one driver.", "드라이버를 한 명 이상 선택하세요.")\
  X(NEED_TRACK, "Bitte zuerst eine Strecke anlegen.", "Add a track first.", "먼저 트랙을 추가하세요.")                \
  X(COL_DRIVER, "Fahrer", "Driver", "드라이버")                                                                 \
  X(COL_LAPS, "Rd.", "Laps", "랩")                                                                           \
  X(COL_LAST, "Letzte", "Last", "최근")                                                                       \
  X(COL_BEST, "Beste", "Best", "최고")                                                                        \
  X(COL_GAP, "Abstand", "Gap", "차이")                                                                        \
  X(LAP, "Runde", "Lap", "랩")                                                                               \
  X(LAP_UNIT, "Rd.", "lap", "랩")                                                                            \
  X(PAUSE, "Pause", "Pause", "일시정지")                                                                        \
  X(RESUME, "Weiter", "Resume", "계속")                                                                       \
  X(END, "Beenden", "End", "종료")                                                                            \
  X(END_CONFIRM, "Rennen wirklich beenden?", "End the race now?", "레이스를 종료할까요?")                            \
  X(GET_READY, "Achtung ...", "Get ready ...", "준비 ...")                                                    \
  X(PAUSED, "Pause", "Paused", "일시정지")                                                                      \
  X(FALSE_START, "Fehlstart!", "False start!", "부정 출발!")                                                    \
  X(RESTART, "Neustart", "Restart", "재시작")                                                                  \
  X(WAIT_CU, "Warte auf Control Unit ...", "Waiting for Control Unit ...", "컨트롤 유닛 대기 중 ...")               \
  X(LAST_LAP, "Letzte Runde!", "Final lap!", "마지막 랩!")                                                      \
  X(FINISH, "Ziel!", "Finish!", "피니시!")                                                                     \
  X(RESULT, "Ergebnis", "Result", "결과")                                                                     \
  X(NEW_RECORD, "Neuer Streckenrekord", "New track record", "새 트랙 기록")                                      \
  X(REMATCH, "Nochmal", "Rematch", "다시 하기")                                                                 \
  X(HOME, "Menü", "Menu", "메뉴")                                                                             \
  X(NO_RECORD, "kein Rekord", "no record", "기록 없음")                                                         \
  X(RESET, "Löschen", "Clear", "삭제")                                                                        \
  X(RESET_CONFIRM, "Rekord löschen?", "Clear this record?", "기록을 삭제할까요?")                                   \
  X(DELETE_CONFIRM, "Wirklich löschen?", "Really delete?", "정말 삭제할까요?")                                     \
  X(YES, "Ja", "Yes", "예")                                                                                  \
  X(NO, "Nein", "No", "아니요")                                                                                \
  X(NAME, "Name", "Name", "이름")                                                                             \
  X(NEW_DRIVER, "Neuer Fahrer", "New driver", "새 드라이버")                                                     \
  X(NEW_TRACK, "Neue Strecke", "New track", "새 트랙")                                                         \
  X(LIST_FULL, "Liste ist voll.", "The list is full.", "목록이 가득 찼습니다.")                                      \
  X(LANGUAGE, "Sprache", "Language", "언어")                                                                  \
  X(BRIGHTNESS, "Helligkeit", "Brightness", "밝기")                                                           \
  X(MIN_LAP, "Kürzeste Runde", "Shortest lap", "최소 랩 타임")                                                   \
  X(SHOW_FUEL, "Tank / Boxenstopps", "Fuel / pit stops", "연료 / 피트 스톱")                                      \
  X(WIFI, "WLAN", "Wi-Fi", "Wi-Fi")                                                                         \
  X(WIFI_PASSWORD, "WLAN-Passwort", "Wi-Fi password", "Wi-Fi 비밀번호")                                         \
  X(WIFI_NONE, "Kein Netz gefunden.", "No network found.", "네트워크를 찾을 수 없습니다.")                              \
  X(WIFI_NOT_SET, "nicht eingerichtet", "not set up", "설정 안 됨")                                             \
  X(NETWORK, "Netzwerk", "Network", "네트워크")                                                                 \
  X(FIRMWARE, "Firmware", "Firmware", "펌웨어")                                                                \
  X(CU_VERSION, "Control Unit", "Control Unit", "컨트롤 유닛")                                                   \
  X(BEST_LAP, "Schnellste Runde", "Fastest lap", "가장 빠른 랩")                                                 \
  X(LAYOUTS, "Bahnideen", "Track ideas", "트랙 아이디어") \
  X(LAYOUT_LAP, "Runde", "Lap", "랩") \
  X(LEGEND_SWITCH, "Weiche", "Lane change", "차선 변경") \
  X(LEGEND_THIRD, "1/3-Gerade", "1/3 straight", "1/3 직선") \
  X(LEGEND_CURVE45, "Kurve 1/45", "Curve 1/45", "커브 1/45") \
  X(LEGEND_JUNCTION, "Kreuzung", "Junction", "교차로") \
  X(LEGEND_CURVE2, "Kurve 2", "Curve 2", "커브 2") \
  X(LEGEND_BANKED, "Steilkurve", "Banked", "뱅크 커브") \
  X(LEGEND_CURVE3, "Kurve 3", "Curve 3", "커브 3") \
  X(LEGEND_LOOP, "Looping", "Looping", "루프") \
  X(SYSTEM, "System", "System", "시스템") \
  X(ABOUT, "Info", "About", "정보") \
  X(DISPLAY_TEST, "Displaytest", "Display test", "화면 테스트") \
  X(TEST_TAP, "Tippen für die nächste Farbe", "Tap for the next colour", "누르면 다음 색") \
  X(TEST_TOUCH, "Alle fünf Punkte berühren", "Touch all five dots", "점 다섯 개를 모두 누르세요") \
  X(TEST_DONE, "Touch in Ordnung", "Touch works", "터치 정상") \
  X(MEMORY, "Freier Speicher", "Free memory", "여유 메모리") \
  X(UPTIME, "Laufzeit", "Uptime", "가동 시간") \
  X(ADDRESS, "Adresse", "Address", "주소") \
  X(SAVED, "Gespeichert", "Saved", "저장됨") \
  X(DELETED, "Gelöscht", "Deleted", "삭제됨") \
  X(WIFI_CONNECTED, "WLAN verbunden", "Wi-Fi connected", "Wi-Fi 연결됨") \
  X(WIFI_FAILED, "WLAN-Verbindung fehlgeschlagen", "Wi-Fi connection failed", "Wi-Fi 연결 실패") \
  X(WIFI_CONNECTING, "Verbinde ...", "Connecting ...", "연결 중 ...") \
  X(WIFI_SCANNING, "Suche Netze ...", "Scanning ...", "검색 중 ...") \
  X(WIFI_OTHER, "Anderes Netz ...", "Other network ...", "다른 네트워크 ...") \
  X(WIFI_FORGET_CONFIRM, "Dieses Netz vergessen?", "Forget this network?", "이 네트워크를 지울까요?") \
  X(OK, "OK", "OK", "확인")

enum StrId : uint8_t {
#define X(id, de, en, ko) S_##id,
  I18N_STRINGS(X)
#undef X
  S_COUNT
};

void i18nSetLang(uint8_t lang);
uint8_t i18nLang();
const char* T(StrId id);
// "de", "en" or "ko".
const char* i18nCode();
