#include "release.h"
#include <cstring>

namespace {
// Returns the first character after X.Y.Z, or null.
const char* readParts(const char* text, int (&parts)[3]) {
    for (int i = 0; i < 3; ++i) {
        if (i && *text++ != '.') return nullptr;
        const char* start = text;
        parts[i] = 0;
        while (*text >= '0' && *text <= '9' && text - start < 4) parts[i] = parts[i] * 10 + *text++ - '0';
        if (text == start) return nullptr;
    }
    return text;
}
}

bool releaseVersion(const char* tag, int (&parts)[3]) {
    if (*tag != 'v') return false;
    const char* end = readParts(tag + 1, parts);
    return end && !*end;
}

bool newerRelease(const char* tag, const char* running) {
    int release[3], current[3];
    const char* suffix = readParts(running, current);
    if (!releaseVersion(tag, release) || !suffix) return false;
    for (int i = 0; i < 3; ++i) {
        if (release[i] != current[i]) return release[i] > current[i];
    }
    return *suffix == '-';
}
