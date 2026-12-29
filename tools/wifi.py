"""Send Wi-Fi credentials to the CYD without exposing them in shell history."""
import getpass
import os
import sys
import time
from pathlib import Path

import serial
from serial.tools.list_ports import comports


EXAMPLE_PORT = "/dev/cu.usbserial-XXXX" if sys.platform == "darwin" else "/dev/ttyUSB0"

# Every message needs both languages: (English, Brazilian Portuguese).
MESSAGES = {
    "port": (f"Pass the port with make wifi PORT={EXAMPLE_PORT}",
             f"Informe a porta com make wifi PORT={EXAMPLE_PORT}"),
    "password": ("Wi-Fi password: ", "Senha do Wi-Fi: "),
    "limits": ("Check the SSID (1 to 32 bytes) and password (empty or 8 to 64 bytes).",
               "Confira o SSID (1 a 32 bytes) e a senha (vazia ou de 8 a 64 bytes)."),
    "characters": ("Invalid characters in the network name or password.",
                   "Caracteres inválidos na rede ou senha."),
    "saved": ("Wi-Fi saved. The board will restart.", "Wi-Fi salvo. A placa vai reiniciar."),
    "refused": ("The ESP32 refused the settings.", "O ESP32 recusou a configuração."),
    "timeout": ("No response. Check the port and close the serial monitor.",
                "Sem resposta. Confira a porta e feche o monitor serial."),
}


def tr(key):
    locale = os.environ.get("LC_ALL") or os.environ.get("LC_MESSAGES") or os.environ.get("LANG") or ""
    return MESSAGES[key][locale.startswith("pt")]


def read_env(path=Path(__file__).resolve().parent.parent / ".env"):
    """Return the network name and password from .env, or None without a name."""
    if not path.exists():
        return None
    values = {}
    for line in path.read_text(encoding="utf-8").splitlines():
        name, separator, value = line.partition("=")
        if separator and not name.lstrip().startswith("#"):
            value = value.strip()
            if len(value) > 1 and value[0] == value[-1] and value[0] in "\"'":
                value = value[1:-1]
            values[name.strip()] = value
    if not values.get("WIFI_SSID"):
        return None
    return values["WIFI_SSID"], values.get("WIFI_PASSWORD", "")


def main():
    ports = [port.device for port in comports() if port.vid is not None]
    if len(sys.argv) == 2:
        device = sys.argv[1]
    elif len(ports) == 1:
        device = ports[0]
    else:
        sys.exit(tr("port"))

    ssid, password = read_env() or (input("SSID: "), getpass.getpass(tr("password")))
    ssid, password = ssid.encode(), password.encode()
    if not 1 <= len(ssid) <= 32 or (password and not 8 <= len(password) <= 64):
        sys.exit(tr("limits"))
    if any(char in ssid + password for char in (b"\r", b"\n", b"\0")):
        sys.exit(tr("characters"))

    with serial.Serial(device, 115200, timeout=0.5, write_timeout=2) as board:
        # Opening the serial port can reset the ESP32.
        time.sleep(3)
        board.reset_input_buffer()
        board.write(b"WIFI\n" + ssid + b"\n" + password + b"\n")
        deadline = time.monotonic() + 10
        while time.monotonic() < deadline:
            response = board.readline().strip()
            if response == b"WIFI OK":
                print(tr("saved"))
                return
            if response == b"WIFI ERROR":
                sys.exit(tr("refused"))
    sys.exit(tr("timeout"))


if __name__ == "__main__":
    main()
