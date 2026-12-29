#pragma once
#include "services/live.h"

void startNetwork();
// Turns the board's own Wi-Fi network on or off.
void requestHotspot(bool on);
bool readState(LiveState& state);
