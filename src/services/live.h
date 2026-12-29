#pragma once
#include "demo.h"

struct Reading {
    Usage claude;
    Usage codex;
    char time[6];
    char clock[6];  // Current local time. Empty when the API does not send it.
};

enum class Connection {
    NeedWifi, Connecting, NeedApi, Loading, Online, Offline, Unauthorized, InvalidData, StorageError
};

struct LiveState {
    Connection connection;
    char address[16];
    char password[13];
    char hotspot[17];  // Name of the board's own network. Empty while it is off.
    bool hasKey;
    Reading reading;
};

bool parseReading(const char* json, Reading& result);
