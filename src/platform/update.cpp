#include "update.h"
#include "services/release.h"
#include "version.h"
#include <Arduino.h>
#include <cstring>
#include <esp_https_ota.h>
#include <esp_ota_ops.h>

// The Arduino WiFiClientSecure header shadows the ESP-IDF bundle header.
extern "C" esp_err_t esp_crt_bundle_attach(void* config);

// Keeps the Arduino core from accepting a new version before it runs.
extern "C" bool verifyRollbackLater() {
    return true;
}

namespace {
#define RELEASES "https://github.com/euMts/ai-usage-visualizer/releases"
constexpr uint32_t trialMs = 30000;

// GitHub answers with a redirect to the page of the latest release.
struct Redirect {
    char location[128];
};

esp_err_t readLocation(esp_http_client_event_t* event) {
    if (event->event_id == HTTP_EVENT_ON_HEADER && !strcasecmp(event->header_key, "Location")) {
        strlcpy(static_cast<Redirect*>(event->user_data)->location, event->header_value, sizeof(Redirect::location));
    }
    return ESP_OK;
}
}

UpdateStep checkRelease(char (&version)[16]) {
    version[0] = 0;
    Redirect redirect{};
    esp_http_client_config_t config{};
    config.url = RELEASES "/latest";
    config.method = HTTP_METHOD_HEAD;
    config.timeout_ms = 10000;
    config.disable_auto_redirect = true;
    config.event_handler = readLocation;
    config.user_data = &redirect;
    config.crt_bundle_attach = esp_crt_bundle_attach;
    auto client = esp_http_client_init(&config);
    if (!client) return UpdateStep::Failed;
    // Reports an error for the redirect that it does not follow, so only the code matters.
    esp_http_client_perform(client);
    const int code = esp_http_client_get_status_code(client);
    esp_http_client_cleanup(client);
    if (code != 302) return UpdateStep::Failed;
    if (!strcmp(redirect.location, RELEASES)) return UpdateStep::NoRelease;
    constexpr char prefix[] = RELEASES "/tag/";
    const char* tag = redirect.location + sizeof(prefix) - 1;
    int parts[3];
    if (strncmp(redirect.location, prefix, sizeof(prefix) - 1) || strlen(tag) >= sizeof(version) ||
        !releaseVersion(tag, parts)) return UpdateStep::Failed;
    strcpy(version, tag);
    return newerRelease(tag, APP_VERSION) ? UpdateStep::Available : UpdateStep::Current;
}

bool installRelease(const char* version, void (*progress)(int percent)) {
    char url[192];
    snprintf(url, sizeof(url), RELEASES "/download/%s/ai-usage-visualizer-esp32-2432s028r-%s.bin", version, version);
    esp_http_client_config_t http{};
    http.url = url;
    http.timeout_ms = 15000;
    http.crt_bundle_attach = esp_crt_bundle_attach;
    http.keep_alive_enable = true;
    // The download address that GitHub redirects to is long.
    http.buffer_size = 4096;
    http.buffer_size_tx = 4096;
    esp_https_ota_config_t config{};
    config.http_config = &http;
    esp_https_ota_handle_t update = nullptr;
    if (esp_https_ota_begin(&config, &update) != ESP_OK) return false;
    const int size = esp_https_ota_get_image_size(update);
    int percent = 0;
    esp_err_t result;
    while ((result = esp_https_ota_perform(update)) == ESP_ERR_HTTPS_OTA_IN_PROGRESS) {
        const int next = size > 0 ? static_cast<int>(esp_https_ota_get_image_len_read(update) * 100LL / size) : 0;
        if (next != percent) progress(percent = next);
        delay(1);
    }
    if (result != ESP_OK || !esp_https_ota_is_complete_data_received(update)) {
        esp_https_ota_abort(update);
        return false;
    }
    // Checks the SHA-256 hash inside the image before selecting it.
    return esp_https_ota_finish(update) == ESP_OK;
}

void confirmUpdate() {
    static bool done = false;
    if (done || millis() < trialMs) return;
    done = true;
    esp_ota_img_states_t state;
    if (esp_ota_get_state_partition(esp_ota_get_running_partition(), &state) == ESP_OK &&
        state == ESP_OTA_IMG_PENDING_VERIFY) esp_ota_mark_app_valid_cancel_rollback();
}
