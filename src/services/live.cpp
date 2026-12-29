#include "live.h"
#include <cJSON.h>
#include <cstring>
#include <initializer_list>

namespace {
bool percent(const cJSON* object, const char* name, int& value) {
    const auto* number = cJSON_GetObjectItemCaseSensitive(object, name);
    if (!cJSON_IsNumber(number) || number->valuedouble < 0 || number->valuedouble > 100 ||
        number->valuedouble != number->valueint) return false;
    value = number->valueint;
    return true;
}

bool usage(const cJSON* root, const char* name, Usage& value) {
    const auto* object = cJSON_GetObjectItemCaseSensitive(root, name);
    return cJSON_IsObject(object) && percent(object, "fiveHours", value.fiveHours) &&
           percent(object, "weekly", value.weekly);
}

bool validTime(const char* time) {
    if (strlen(time) != 5 || time[2] != ':') return false;
    for (int i : {0, 1, 3, 4}) {
        if (time[i] < '0' || time[i] > '9') return false;
    }
    return (time[0] < '2' || (time[0] == '2' && time[1] <= '3')) && time[3] <= '5';
}
}

bool parseReading(const char* json, Reading& result) {
    auto* root = cJSON_ParseWithOpts(json, nullptr, true);
    const auto* time = cJSON_GetObjectItemCaseSensitive(root, "updatedAt");
    const auto* clock = cJSON_GetObjectItemCaseSensitive(root, "clock");
    Reading next{};
    const bool valid = cJSON_IsString(time) && validTime(time->valuestring) &&
                       (!clock || (cJSON_IsString(clock) && validTime(clock->valuestring))) &&
                       usage(root, "claude", next.claude) && usage(root, "codex", next.codex);
    if (valid) {
        strcpy(next.time, time->valuestring);
        if (clock) strcpy(next.clock, clock->valuestring);
        result = next;
    }
    cJSON_Delete(root);
    return valid;
}
