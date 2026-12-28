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

struct LiveState {
    Connection connection;
    char address[16];
    char password[13];
    Reading reading;
};

bool parseReading(const char* json, Reading& result);
