#pragma once
#include "demo.h"

struct Reading {
    Usage claude;
    Usage codex;
    char time[6];
};

enum class Connection {
    NeedWifi, Connecting, NeedApi, Loading, Online, Offline, Unauthorized, InvalidData, StorageError
};

enum class UpdateStep { Idle, Checking, NoRelease, Current, Available, Downloading, Restarting, Failed };

struct UpdateState {
    UpdateStep step;
    char version[16];  // Tag of the latest release. Empty while unknown.
    int percent;
};

struct LiveState {
    Connection connection;
    char address[16];
    char password[9];
    char hotspot[17];  // Name of the board's own network. Empty while it is off.
    bool hasKey;
    UpdateState update;
    Reading reading;
};

bool parseReading(const char* json, Reading& result);
