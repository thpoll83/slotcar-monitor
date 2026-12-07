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
// Which idea uiShowLayouts() opens. solid: 3D view, turned by angle degrees.
void uiSelectLayout(int index, bool parts, bool solid = false, int angle = 20);
void uiShowSetup(bool race);
void uiShowLive();
void uiShowResults();
void uiShowRecords();
void uiShowSettings();
void uiSelectSettingsTab(int tab);  // 0 race, 1 system, 2 language, 3 about
void uiShowWifi();
// Panel and touch check. Stages 0..4 fill the screen with one colour, stage 5
// is the touch test.
void uiShowDisplayTest(int stage);
void uiShowNameEditor();
// Shows the "Saved" note, for the simulator's screenshot.
void uiShowNote();
// Runs the periodic refresh once (the simulator has no timer loop).
void uiRefreshNow();
