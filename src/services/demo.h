#pragma once

struct Usage {
    int fiveHours;
    int weekly;
};

struct Snapshot {
    Usage claude;
    Usage codex;
    const char* time;
    bool online;
};

enum class UsageLevel { Unused, Good, Warning, Critical, Exhausted };

UsageLevel usageLevel(int percent);
const Snapshot& demoSnapshot(unsigned index);
unsigned nextSnapshot(unsigned index);
