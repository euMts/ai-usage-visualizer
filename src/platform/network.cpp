#include "network.h"
#include "i18n/text.h"
#include "update.h"
#include "version.h"
#include <Arduino.h>
#include <Preferences.h>
#include <SD.h>
#include <WebServer.h>
#include <WiFi.h>
#include <atomic>
#include <esp_http_client.h>

// The Arduino WiFiClientSecure header shadows the ESP-IDF bundle header.
extern "C" esp_err_t esp_crt_bundle_attach(void* config);

namespace {
struct WifiSettings {
    char ssid[33];
    char password[65];
};

struct ApiSettings {
    char url[257];
    char key[193];
};

Preferences storage;
Language savedLanguage;
WebServer portal(80);
QueueHandle_t updates;
LiveState state{};
WifiSettings wifi{};
ApiSettings api{};
std::atomic<bool> hotspotWanted{false};
enum class UpdateRequest { None, Check, Install };
std::atomic<UpdateRequest> updateRequest{UpdateRequest::None};
constexpr uint32_t hourMs = 3600000;
uint32_t lastCheck = 0;
uint32_t checkWait = 60000;  // The first automatic check waits for the dashboard to load.
char csrf[33];
uint32_t lastPoll;
bool pollNow = true;

void publish(Connection connection) {
    state.connection = connection;
    state.hasKey = api.key[0] != 0;
    xQueueOverwrite(updates, &state);
}

bool saveWifi(const String& ssid, const String& password) {
    if (!ssid.length() || ssid.length() > 32 || password.length() > 64 ||
        strlen(ssid.c_str()) != ssid.length() || strlen(password.c_str()) != password.length() ||
        (password.length() && password.length() < 8)) return false;
    WifiSettings settings{};
    strcpy(settings.ssid, ssid.c_str());
    strcpy(settings.password, password.c_str());
    return storage.putBytes("wifi", &settings, sizeof(settings)) == sizeof(settings);
}

bool readLine(Stream& input, String& value, bool allowEof = false) {
    while (value.length() <= 64) {
        char ch;
        const bool received = input.readBytes(&ch, 1) == 1;
        if (!received || ch == '\n') {
            if (value.endsWith("\r")) value.remove(value.length() - 1);
            return received || allowEof;
        }
        if (!ch || !value.concat(ch)) return false;
    }
    return false;
}

void importWifi() {
    // The card and the touch controller share VSPI with different pins.
    if (SD.begin(5, SPI, 4000000)) {
        File file = SD.open("/wifi.txt");
        if (file && file.size() <= 104) {
            file.setTimeout(0);
            String ssid, password;
            if (!readLine(file, ssid) || !readLine(file, password, true) ||
                file.available() || !saveWifi(ssid, password)) {
                Serial.println(tr(Text::InvalidWifiFile));
            }
        }
        file.close();
        SD.end();
    }
    SPI.end();
}

void checkSerial() {
    if (!Serial.available()) return;
    String command, ssid, password;
    if (!readLine(Serial, command) || command != "WIFI") return;
    if (readLine(Serial, ssid) && readLine(Serial, password) && saveWifi(ssid, password)) {
        Serial.println("WIFI OK");
        Serial.flush();
        ESP.restart();
    }
    Serial.println("WIFI ERROR");
}

const char form[] PROGMEM = R"html(<!doctype html>
<html lang="%LANG%"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>%TITLE% | AI Usage</title>
<style>
body{margin:0;background:#000;color:#fff;font:16px system-ui}
main{max-width:440px;margin:8vh auto;padding:24px}
h1{font-size:26px}p,small{color:#c8ccd0;line-height:1.5}
label{display:block;margin:24px 0 8px}
input,select,button{box-sizing:border-box;width:100%;padding:14px;border-radius:9px;font:inherit}
input,select{background:#181c20;color:inherit;border:1px solid #586068}
a{color:#30b0ff}button{background:#00e060;color:#000;border:0;font-weight:600;margin-top:24px;cursor:pointer}
</style>
<main><h1>AI Usage</h1><p>%INTRO%</p>
<form method="post" action="/save" autocomplete="off">
<input type="hidden" name="token" value="%TOKEN%">
<label for="lang">%LANGUAGE%</label>
<select id="lang" name="lang"><option value="en">English</option><option value="pt-BR" %PORTUGUESE%>Português (Brasil)</option></select>
<label for="url">%URL_LABEL%</label>
<input id="url" name="url" type="url" required maxlength="256" placeholder="http://192.168.1.10:8000/usage" value="%URL%">
<label for="key">%KEY_LABEL%</label>
<input id="key" name="key" type="password" maxlength="192" %REQUIRED%>
<small>%HELP%</small>
<button>%SAVE%</button>
</form>
<form method="post" action="/wifi" autocomplete="off">
<input type="hidden" name="token" value="%TOKEN%">
<label for="ssid">%SSID_LABEL%</label>
<input id="ssid" name="ssid" required maxlength="32" value="%SSID%">
<label for="password">%PASSWORD_LABEL%</label>
<input id="password" name="password" type="password" maxlength="64">
<small>%WIFI_HELP%</small>
<button>%WIFI_SAVE%</button>
</form><p><small>AI Usage Visualizer )html" APP_VERSION R"html(<br><a href="https://github.com/euMts/ai-usage-visualizer">github.com/euMts/ai-usage-visualizer</a></small></p>
</main></html>)html";

bool authorize() {
    portal.sendHeader("Cache-Control", "no-store");
    portal.sendHeader("X-Frame-Options", "DENY");
    if (portal.authenticate("admin", state.password)) return true;
    portal.requestAuthentication(BASIC_AUTH, "AI Usage");
    return false;
}

String escapeHtml(const char* text) {
    String result(text);
    result.replace("&", "&amp;");
    result.replace("\"", "&quot;");
    result.replace("<", "&lt;");
    result.replace(">", "&gt;");
    return result;
}

void showForm() {
    if (!authorize()) return;
    String page(form);
    page.replace("%LANG%", tr(Text::LanguageTag));
    page.replace("%TITLE%", tr(Text::FormTitle));
    page.replace("%INTRO%", tr(Text::FormIntro));
    page.replace("%LANGUAGE%", tr(Text::FormLanguage));
    page.replace("%PORTUGUESE%", language() == Language::Portuguese ? "selected" : "");
    page.replace("%URL_LABEL%", tr(Text::FormUrl));
    page.replace("%KEY_LABEL%", tr(Text::FormKey));
    page.replace("%SAVE%", tr(Text::FormSave));
    page.replace("%TOKEN%", csrf);
    page.replace("%REQUIRED%", api.key[0] ? "" : "required");
    page.replace("%HELP%", tr(api.key[0] ? Text::FormKeepKey : Text::FormSendKey));
    page.replace("%SSID_LABEL%", tr(Text::WifiName));
    page.replace("%PASSWORD_LABEL%", tr(Text::Password));
    page.replace("%WIFI_HELP%", tr(Text::FormWifiHelp));
    page.replace("%WIFI_SAVE%", tr(Text::FormWifiSave));
    // Last, so that a saved value is never taken for a placeholder.
    page.replace("%URL%", escapeHtml(api.url));
    page.replace("%SSID%", escapeHtml(wifi.ssid));
    portal.send(200, "text/html; charset=utf-8", page);
}

bool validUrl(const String& url) {
    const int start = url.startsWith("https://") ? 8 : url.startsWith("http://") ? 7 : 0;
    if (!start || url.length() <= start || url.length() > 256) return false;
    const int slash = url.indexOf('/', start);
    const String host = url.substring(start, slash < 0 ? url.length() : slash);
    return host.length() && host.indexOf('@') < 0 && url.indexOf('#') < 0 &&
           url.indexOf('?') < 0 && url.indexOf(' ') < 0 && url.indexOf('\r') < 0 && url.indexOf('\n') < 0;
}

bool acceptForm() {
    if (!authorize()) return false;
    if (portal.arg("token") == csrf) return true;
    portal.send(403, "text/plain; charset=utf-8", tr(Text::FormReopen));
    return false;
}

void saveWifiForm() {
    if (!acceptForm()) return;
    if (!saveWifi(portal.arg("ssid"), portal.arg("password"))) {
        portal.send(400, "text/plain; charset=utf-8", tr(Text::FormWifiInvalid));
        return;
    }
    portal.send(200, "text/plain; charset=utf-8", tr(Text::FormWifiSaved));
    delay(500);
    ESP.restart();
}

void saveForm() {
    if (!acceptForm()) return;
    String url = portal.arg("url");
    String key = portal.arg("key");
    url.trim();
    key.trim();
    if (!key.length() && url == api.url) key = api.key;
    if (strlen(url.c_str()) != url.length() || strlen(key.c_str()) != key.length() ||
        !validUrl(url) || !key.length() || key.length() > 192 ||
        key.indexOf('\r') >= 0 || key.indexOf('\n') >= 0) {
        portal.send(400, "text/plain; charset=utf-8", tr(Text::FormInvalid));
        return;
    }
    ApiSettings next{};
    strcpy(next.url, url.c_str());
    strcpy(next.key, key.c_str());
    if (storage.putBytes("api", &next, sizeof(next)) != sizeof(next)) {
        portal.send(500, "text/plain; charset=utf-8", tr(Text::FormStorageError));
        return;
    }
    api = next;
    setLanguage(portal.arg("lang") == "pt-BR" ? Language::Portuguese : Language::English);
    state.reading = {};
    pollNow = true;
    portal.send(200, "text/html; charset=utf-8",
                String("<meta name=viewport content='width=device-width'><p>") + tr(Text::FormSaved) +
                "</p><a href='/'>" + tr(Text::Back) + "</a>");
}

struct Response {
    char body[1025];
    size_t length;
    bool invalid;
};

esp_err_t receive(esp_http_client_event_t* event) {
    if (event->event_id != HTTP_EVENT_ON_DATA) return ESP_OK;
    auto& response = *static_cast<Response*>(event->user_data);
    if (event->data_len > sizeof(response.body) - 1 - response.length ||
        memchr(event->data, 0, event->data_len)) {
        response.invalid = true;
        return ESP_FAIL;
    }
    memcpy(response.body + response.length, event->data, event->data_len);
    response.length += event->data_len;
    return ESP_OK;
}

Connection fetch() {
    Response response{};
    esp_http_client_config_t config{};
    config.url = api.url;
    config.timeout_ms = 5000;
    config.disable_auto_redirect = true;
    config.event_handler = receive;
    config.user_data = &response;
    config.crt_bundle_attach = esp_crt_bundle_attach;
    auto client = esp_http_client_init(&config);
    if (!client) return Connection::Offline;
    const String authorization = String("Bearer ") + api.key;
    esp_http_client_set_header(client, "Authorization", authorization.c_str());
    esp_http_client_set_header(client, "Accept", "application/json");
    const auto result = esp_http_client_perform(client);
    const int code = esp_http_client_get_status_code(client);
    esp_http_client_cleanup(client);
    if (code == 401 || code == 403) return Connection::Unauthorized;
    if (response.invalid) return Connection::InvalidData;
    if (result != ESP_OK || code != 200) return Connection::Offline;
    return parseReading(response.body, state.reading) ? Connection::Online : Connection::InvalidData;
}

// Applies the last request and tells the screen about it.
void updateHotspot() {
    const bool active = state.hotspot[0];
    if (hotspotWanted == active) return;
    if (active) {
        WiFi.softAPdisconnect(true);
        state.hotspot[0] = 0;
    } else {
        uint8_t mac[6];
        WiFi.macAddress(mac);
        char name[sizeof(state.hotspot)];
        snprintf(name, sizeof(name), "AI-Usage-%02X%02X", mac[4], mac[5]);
        if (WiFi.softAP(name, state.password)) {
            strcpy(state.hotspot, name);
        } else {
            hotspotWanted = false;
        }
    }
    publish(state.connection);
}

void publishUpdate(UpdateStep step, int percent = 0) {
    state.update.step = step;
    state.update.percent = percent;
    publish(state.connection);
}

UpdateStep findRelease(char (&version)[16]) {
    const auto step = checkRelease(version);
    lastCheck = millis();
    checkWait = step == UpdateStep::Failed ? hourMs : 12 * hourMs;
    return step;
}

// Looks for a new version without the user asking. A failure is not worth showing.
void checkAutomatically() {
    if (millis() - lastCheck < checkWait) return;
    char version[sizeof(state.update.version)];
    const auto step = findRelease(version);
    if (step == UpdateStep::Failed) return;
    strcpy(state.update.version, version);
    publishUpdate(step);
}

void handleUpdate() {
    const auto request = updateRequest.exchange(UpdateRequest::None);
    if (request == UpdateRequest::None) return;
    if (WiFi.status() != WL_CONNECTED) {
        publishUpdate(UpdateStep::Failed);
    } else if (request == UpdateRequest::Check) {
        publishUpdate(UpdateStep::Checking);
        publishUpdate(findRelease(state.update.version));
    } else if (state.update.step == UpdateStep::Available) {
        publishUpdate(UpdateStep::Downloading);
        if (installRelease(state.update.version, [](int percent) {
                publishUpdate(UpdateStep::Downloading, percent);
            })) {
            publishUpdate(UpdateStep::Restarting);
            delay(1500);
            ESP.restart();
        }
        publishUpdate(UpdateStep::Failed);
    }
}

void networkTask(void*) {
    storage.getBytes("api", &api, sizeof(api));
    if (storage.getBytes("wifi", &wifi, sizeof(wifi)) != sizeof(wifi)) wifi = {};
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    // The loop below retries, because each attempt disturbs whoever is using the hotspot.
    WiFi.setAutoReconnect(false);
    if (wifi.ssid[0]) {
        WiFi.begin(wifi.ssid, wifi.password);
        publish(Connection::Connecting);
    } else {
        hotspotWanted = true;
        publish(Connection::NeedWifi);
    }
    portal.on("/", HTTP_GET, showForm);
    portal.on("/save", HTTP_POST, saveForm);
    portal.on("/wifi", HTTP_POST, saveWifiForm);
    portal.begin();

    uint32_t retry = millis();
    int failures = 0;
    bool automaticHotspot = false;
    while (true) {
        checkSerial();
        if (language() != savedLanguage) {
            savedLanguage = language();
            storage.putUChar("lang", static_cast<uint8_t>(savedLanguage));
        }
        updateHotspot();
        handleUpdate();
        portal.handleClient();
        if (wifi.ssid[0] && WiFi.status() == WL_CONNECTED) {
            if (!state.address[0]) {
                strcpy(state.address, WiFi.localIP().toString().c_str());
                configTime(0, 0, "pool.ntp.org");
                pollNow = true;
                failures = 0;
                if (automaticHotspot) hotspotWanted = automaticHotspot = false;
                publish(api.url[0] ? Connection::Loading : Connection::NeedApi);
            }
            if (api.url[0] && (pollNow || millis() - lastPoll >= 60000)) {
                pollNow = false;
                publish(fetch());
                lastPoll = millis();
            }
            checkAutomatically();
        } else if (wifi.ssid[0]) {
            if (state.address[0]) {
                state.address[0] = 0;
                retry = millis();
                WiFi.reconnect();
                publish(Connection::Connecting);
            }
            if (millis() - retry >= 15000 && !(state.hotspot[0] && WiFi.softAPgetStationNum())) {
                // After two failures, offer the hotspot once. The user can still turn it off.
                if (++failures == 2 && !hotspotWanted) hotspotWanted = automaticHotspot = true;
                WiFi.reconnect();
                retry = millis();
            }
        }
        delay(10);
    }
}

void randomHex(char* output, size_t length) {
    for (size_t i = 0; i < length; ++i) output[i] = "0123456789abcdef"[esp_random() % 16];
}
}

void startNetwork() {
    updates = xQueueCreate(1, sizeof(LiveState));
    if (!updates) return;
    if (!storage.begin("visualizer")) {
        publish(Connection::StorageError);
        return;
    }
    savedLanguage = storage.getUChar("lang", 0) == 1 ? Language::Portuguese : Language::English;
    setLanguage(savedLanguage);
    if (!storage.isKey("wifi")) importWifi();
    randomHex(state.password, sizeof(state.password) - 1);
    randomHex(csrf, sizeof(csrf) - 1);
    Serial.setTimeout(500);
    if (xTaskCreate(networkTask, "network", 12288, nullptr, 1, nullptr) != pdPASS) {
        publish(Connection::StorageError);
    }
}

void requestHotspot(bool on) {
    hotspotWanted = on;
}

void requestUpdate(bool install) {
    updateRequest = install ? UpdateRequest::Install : UpdateRequest::Check;
}

bool readState(LiveState& result) {
    return updates && xQueueReceive(updates, &result, 0) == pdTRUE;
}
