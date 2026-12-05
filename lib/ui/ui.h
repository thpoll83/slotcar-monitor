// Touch UI (LVGL 8). 480x320 landscape.
#pragma once
#include <stdint.h>

// LVGL and a display must be registered before uiInit().
void uiInit();

// Direct navigation, used by the simulator for screenshots.
void uiShowHome();
void uiShowDrivers();
void uiShowTracks();
void uiShowLayouts();  // track ideas with drawings and parts lists
void uiSelectLayout(int index, bool parts);  // which idea uiShowLayouts() opens
void uiShowSetup(bool race);
void uiShowLive();
void uiShowResults();
void uiShowRecords();
void uiShowSettings();
void uiShowWifi();
void uiShowNameEditor();
// Runs the periodic refresh once (the simulator has no timer loop).
void uiRefreshNow();
