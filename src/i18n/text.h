#pragma once

enum class Language : unsigned char { English, Portuguese };

// Every user-facing string lives here as X(id, English, Brazilian Portuguese).
// Both columns are required, so a missing translation fails to compile.
#define TEXTS(X) \
    X(LanguageCode, "EN", "PT") \
    X(LanguageTag, "en", "pt-BR") \
    X(Simulated, "SIMULATED", "SIMULADO") \
    X(NextScenario, "Next", "Alternar") \
    X(OpenSettings, "Settings", "Configurar") \
    X(Settings, "Settings", "Configurações") \
    X(Back, "Back", "Voltar") \
    X(FiveHours, "5 hours", "5 horas") \
    X(Week, "Week", "Semana") \
    X(Unused, "Unused", "Sem uso") \
    X(Good, "Good", "Bem") \
    X(Warning, "Warning", "Alerta") \
    X(Critical, "High risk", "Risco alto") \
    X(Exhausted, "Exhausted", "Esgotado") \
    X(UpdatedAt, "Updated %s", "Atualizado %s") \
    X(NoReading, "No reading", "Sem leitura") \
    X(NeedWifi, "No Wi-Fi", "Sem Wi-Fi") \
    X(Connecting, "Connecting", "Conectando") \
    X(NeedApi, "Set up", "Configurar") \
    X(Loading, "Loading", "Consultando") \
    X(Online, "Online", "Online") \
    X(Offline, "Offline", "Offline") \
    X(Unauthorized, "Invalid key", "Chave inválida") \
    X(InvalidData, "Invalid JSON", "JSON inválido") \
    X(StorageError, "Flash error", "Erro na flash") \
    X(WifiSources, "Wi-Fi via microSD or USB", "Wi-Fi via microSD ou USB") \
    X(OpenAddress, "Open on the same Wi-Fi", "Abra na mesma rede Wi-Fi") \
    X(WifiNetwork, "Wi-Fi network", "Rede Wi-Fi") \
    X(ProvideWifi, "Use wifi.txt or make wifi", "Use wifi.txt ou make wifi") \
    X(CheckWifi, "Check the SSID and password", "Confira o SSID e a senha") \
    X(InvalidWifiFile, "Invalid wifi.txt", "wifi.txt inválido") \
    X(FormTitle, "Settings", "Configurar") \
    X(FormIntro, "The dashboard polls the API every 60 seconds.", "O painel consulta a API a cada 60 segundos.") \
    X(FormLanguage, "Language", "Idioma") \
    X(FormUrl, "API URL", "URL da API") \
    X(FormKey, "API key", "Chave da API") \
    X(FormKeepKey, "Leave blank to keep the key when the URL is unchanged.", "Com a mesma URL, deixe em branco para manter a chave.") \
    X(FormSendKey, "Sent as a Bearer token.", "Enviada como Bearer.") \
    X(FormSave, "Save and refresh", "Salvar e consultar") \
    X(FormSaved, "Settings saved. Check the dashboard.", "Configuração salva. Confira o painel.") \
    X(FormReopen, "Reopen the page.", "Reabra a página.") \
    X(FormInvalid, "Check the API URL and key.", "Confira a URL e a chave da API.") \
    X(FormStorageError, "Could not write to flash.", "Erro ao gravar na flash.") \
    X(InvalidScale, "Valid scale: auto or 1 to 5", "Escala válida: auto ou 1 a 5") \
    X(SimulatorError, "Could not start the simulator", "Erro ao iniciar o simulador")

enum class Text {
#define X(id, english, portuguese) id,
    TEXTS(X)
#undef X
};

Language language();
void setLanguage(Language value);
const char* tr(Text text);
