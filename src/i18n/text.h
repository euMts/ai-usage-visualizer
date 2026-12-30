#pragma once

enum class Language : unsigned char { English, Portuguese };

// Every user-facing string lives here as X(id, English, Brazilian Portuguese).
// Both columns are required, so a missing translation fails to compile.
#define TEXTS(X) \
    X(LanguageCode, "EN", "PT") \
    X(LanguageTag, "en", "pt-BR") \
    X(Simulated, "SIMULATED", "SIMULADO") \
    X(Settings, "Settings", "Ajustes") \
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
    X(PageNumber, "Page %d/%d", "Página %d/%d") \
    X(NetworkPage, "Network", "Rede") \
    X(HotspotPage, "Hotspot", "Hotspot") \
    X(ScreenPage, "Screen", "Tela") \
    X(OptionsPage, "Options", "Opções") \
    X(BoardPage, "Board", "Placa") \
    X(UpdatePage, "Update", "Atualizar") \
    X(Address, "Address", "Endereço") \
    X(User, "User", "Usuário") \
    X(Password, "Password", "Senha") \
    X(ApiKey, "API key", "Chave da API") \
    X(KeySaved, "Saved", "Salva") \
    X(KeyMissing, "Missing", "Não definida") \
    X(Status, "Status", "Estado") \
    X(OpenAddress, "Open the address on the same\nWi-Fi to set up the API.", "Abra o endereço na mesma rede\nWi-Fi para configurar a API.") \
    X(ProvideWifi, "Set it up on the Hotspot page,\nby USB, or by microSD.", "Configure pela página Hotspot,\npor USB ou por microSD.") \
    X(CheckWifi, "Check the Wi-Fi name\nand password.", "Confira o nome e a senha\ndo Wi-Fi.") \
    X(HotspotSwitch, "Board's own Wi-Fi", "Wi-Fi da própria placa") \
    X(WifiName, "Wi-Fi name", "Nome do Wi-Fi") \
    X(HotspotHint, "Join this Wi-Fi and open the\naddress to set up the board.", "Entre nesse Wi-Fi e abra o\nendereço para configurar.") \
    X(Brightness, "Brightness", "Brilho") \
    X(TurnOff, "Turn off the screen", "Apagar a tela") \
    X(Never, "Never", "Nunca") \
    X(TurnOffHint, "While the screen is off, the first\ntouch only lights it.", "Com a tela apagada, o primeiro\ntoque apenas acende.") \
    X(RotateScreen, "Rotate the screen", "Girar a tela") \
    X(Rotate, "Rotate", "Girar") \
    X(WakeOnAlert, "Light up at high usage", "Acender em uso alto") \
    X(InterfaceLanguage, "Language", "Idioma") \
    X(Yes, "Yes", "Sim") \
    X(No, "No", "Não") \
    X(Version, "Version", "Versão") \
    X(Uptime, "Running for", "Ligada há") \
    X(FreeMemory, "Free memory", "Memória livre") \
    X(CreatedBy, "Created by", "Criado por") \
    X(Repository, "Repository", "Repositório") \
    X(RestartBoard, "Restart the board", "Reiniciar a placa") \
    X(Restart, "Restart", "Reiniciar") \
    X(ScreenDefaults, "Screen defaults", "Padrões da tela") \
    X(Restore, "Restore", "Restaurar") \
    X(Confirm, "Confirm", "Confirmar") \
    X(Installed, "Installed", "Instalada") \
    X(Latest, "Latest", "Mais recente") \
    X(Check, "Check", "Verificar") \
    X(Install, "Install", "Instalar") \
    X(UpdateIdle, "Not checked", "Não verificado") \
    X(UpdateChecking, "Checking", "Verificando") \
    X(UpdateNoRelease, "No version published", "Nenhuma publicada") \
    X(UpdateCurrent, "Up to date", "Em dia") \
    X(UpdateAvailable, "New version", "Nova versão") \
    X(UpdateDownloading, "Downloading %d%%", "Baixando %d%%") \
    X(UpdateRestarting, "Restarting", "Reiniciando") \
    X(UpdateFailed, "Failed, try again", "Falhou, tente de novo") \
    X(UpdateHint, "Keep the board powered while\nit downloads and restarts.", "Mantenha a placa ligada até ela\nbaixar a versão e reiniciar.") \
    X(InvalidWifiFile, "Invalid wifi.txt", "wifi.txt inválido") \
    X(FormTitle, "Settings", "Configurar") \
    X(FormIntro, "The dashboard polls the API every 60 seconds.", "O painel consulta a API a cada 60 segundos.") \
    X(FormLanguage, "Language", "Idioma") \
    X(FormUrl, "API URL", "URL da API") \
    X(FormKey, "API key", "Chave da API") \
    X(FormKeepKey, "Leave blank to keep the key when the URL is unchanged.", "Com a mesma URL, deixe em branco para manter a chave.") \
    X(FormSendKey, "Sent as a Bearer token.", "Enviada como Bearer.") \
    X(FormSave, "Save and refresh", "Salvar e consultar") \
    X(FormWifiHelp, "2.4 GHz only. Leave the password blank for an open network.", "Somente 2,4 GHz. Deixe a senha em branco para uma rede aberta.") \
    X(FormWifiSave, "Save and restart", "Salvar e reiniciar") \
    X(FormWifiSaved, "Wi-Fi saved. The board is restarting.", "Wi-Fi salvo. A placa está reiniciando.") \
    X(FormWifiInvalid, "Check the Wi-Fi name and password.", "Confira o nome e a senha do Wi-Fi.") \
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
