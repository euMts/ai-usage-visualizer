#pragma once
#include "services/live.h"
#include "services/screen.h"

struct BoardStatus {
    uint32_t uptimeS;
    uint32_t freeMemory;  // Bytes.
};

struct UiActions {
    void (*saveSettings)(const DisplaySettings& settings);
    void (*setHotspot)(bool on);
    void (*update)(bool install);  // Looks for a version, or installs the one found.
    void (*restart)();
    BoardStatus (*boardStatus)();
};

void createDashboard(bool live, const DisplaySettings& settings, UiActions actions);
void updateDashboard(const LiveState& state);
