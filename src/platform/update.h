#pragma once
#include "services/live.h"

// Finds the latest published release. The version is filled in when there is one.
UpdateStep checkRelease(char (&version)[16]);
// Downloads the release into the spare partition and selects it for the next start.
// The running version stays selected if anything fails.
bool installRelease(const char* version, void (*progress)(int percent));
// Accepts a new version after it runs for a while. Until then, a crash or reset brings the old one back.
void confirmUpdate();
