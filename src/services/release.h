#pragma once

// Reads a release tag such as v1.2.3. Anything else, including a pre-release, is refused.
bool releaseVersion(const char* tag, int (&parts)[3]);
// Whether the release is newer than the running version. A -dev build is older than its release.
bool newerRelease(const char* tag, const char* running);
