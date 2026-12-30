#pragma once
#include "services/live.h"

void startNetwork();
// Turns the board's own Wi-Fi network on or off.
void requestHotspot(bool on);
// Looks for a new version, or installs the one already found.
void requestUpdate(bool install);
bool readState(LiveState& state);
