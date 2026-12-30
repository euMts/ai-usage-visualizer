"""Serve Claude Code and Codex usage to the board from this computer."""
import hmac
import json
import os
import plistlib
import secrets
import shlex
import shutil
import signal
import socket
import subprocess
import sys
import threading
import time
from contextlib import suppress
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

PORT = 8765
CODEX_INTERVAL = 300
CODEX_TIMEOUT = 20
WINDOWS = {"fiveHours": ("five_hour", 300), "weekly": ("seven_day", 10080)}

DATA = Path.home() / ".local/share/ai-usage-visualizer"
KEY_FILE = DATA / "key"
CLAUDE_FILE = DATA / "claude.json"

NAME = "ai-usage-visualizer"
UNIT = Path.home() / f".config/systemd/user/{NAME}.service"
LABEL = f"io.github.eumts.{NAME}"
AGENT = Path.home() / f"Library/LaunchAgents/{LABEL}.plist"

# Every message needs both languages: (English, Brazilian Portuguese).
MESSAGES = {
    "usage": ("Commands: serve, statusline, install, remove",
              "Comandos: serve, statusline, install, remove"),
    "codex_missing": ("Codex was not found. Install it, sign in, and try again.",
                      "O Codex não foi encontrado. Instale-o, entre na conta e tente de novo."),
    "codex_failed": ("Could not read the Codex usage.", "Não foi possível ler o uso do Codex."),
    "installed": ("The API is running in the background. Two steps are left.\n\n"
                  "1. Enter these in the board's web form:",
                  "A API está rodando em segundo plano. Faltam dois passos.\n\n"
                  "1. Informe estes dados no formulário web da placa:"),
    "key": ("Key", "Chave"),
    "claude": ("2. Let Claude Code send its usage limits to the API. Inside the outer braces of\n   {}, add or replace:",
               "2. Faça o Claude Code enviar os limites de uso à API. Dentro das chaves externas de\n   {}, adicione ou substitua:"),
    "claude_keep": ("Separate it from the other settings with a comma.\n"
                    "Already have a status line? Add its command after \"statusline\", or it will disappear.\n"
                    "Then send a message in Claude Code. The board shows Offline until the first reading.",
                    "Separe-o das outras configurações com uma vírgula.\n"
                    "Já tem uma statusline? Coloque o comando dela depois de \"statusline\", ou ela vai sumir.\n"
                    "Depois, envie uma mensagem no Claude Code. A placa mostra Offline até a primeira leitura."),
    "removed": ("The API was removed. Restore your status line in Claude Code's settings.json.",
                "A API foi removida. Restaure sua statusline no settings.json do Claude Code."),
}


def tr(key):
    locale = os.environ.get("LC_ALL") or os.environ.get("LC_MESSAGES") or os.environ.get("LANG") or ""
    return MESSAGES[key][locale.startswith("pt")]


def write_private(path, text):
    path.parent.mkdir(mode=0o700, parents=True, exist_ok=True)
    temporary = path.with_name(f"{path.name}.{os.getpid()}")
    with open(os.open(temporary, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600), "w") as file:
        file.write(text)
    os.replace(temporary, path)


def window(used, resets_at):
    return {"used": min(100, max(0, int(used))), "resetsAt": resets_at}


def newest(old, new):
    """Pick the latest reading, since an idle session can report an old one."""
    if not old or not new:
        return new or old
    # Usage only grows inside a window. The reset time can vary by a few seconds.
    if abs(new["resetsAt"] - old["resetsAt"]) < 60:
        return max(old, new, key=lambda item: item["used"])
    return max(old, new, key=lambda item: item["resetsAt"])


def load_claude():
    with suppress(OSError, ValueError):
        return json.loads(CLAUDE_FILE.read_text())
    return None


def save_claude(status):
    limits = status.get("rate_limits") or {}
    windows = {name: window(limits[source]["used_percentage"], limits[source]["resets_at"])
               for name, (source, _) in WINDOWS.items() if limits.get(source)}
    if not windows:
        return
    old = (load_claude() or {}).get("windows", {})
    merged = {name: newest(old.get(name), windows.get(name)) for name in WINDOWS}
    write_private(CLAUDE_FILE, json.dumps({"time": time.time(), "windows": merged}))


def statusline(command):
    data = sys.stdin.buffer.read()
    # A failure here must not break the user's status line.
    with suppress(OSError, ValueError, TypeError, KeyError, AttributeError):
        save_claude(json.loads(data))
    return subprocess.run(command, input=data).returncode if command else 0


def parse_codex(result):
    limits = result["rateLimits"]
    found = [limits[name] for name in ("primary", "secondary") if limits.get(name)]
    windows = {name: window(item["usedPercent"], item.get("resetsAt"))
               for name, (_, minutes) in WINDOWS.items()
               for item in found if item.get("windowDurationMins") == minutes}
    if not windows:
        raise ValueError("no known window")
    return {"time": time.time(), "windows": windows}


def read_codex():
    process = subprocess.Popen(["codex", "app-server"], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                               stderr=subprocess.DEVNULL, text=True, start_new_session=True)

    def stop(number):
        # The npm version runs the real program as a child, so signal the whole group.
        with suppress(OSError):
            os.killpg(process.pid, number)

    def send(message):
        process.stdin.write(json.dumps(message) + "\n")
        process.stdin.flush()

    timer = threading.Timer(CODEX_TIMEOUT, stop, [signal.SIGKILL])
    timer.start()
    try:
        send({"id": 1, "method": "initialize",
              "params": {"clientInfo": {"name": NAME, "version": "1"}}})
        for line in process.stdout:
            message = json.loads(line)
            if message.get("id") == 1:
                send({"method": "initialized"})
                send({"id": 2, "method": "account/rateLimits/read"})
            elif message.get("id") == 2:
                return parse_codex(message["result"])
        raise ValueError("no answer")
    finally:
        stop(signal.SIGTERM)
        process.wait()
        timer.cancel()
        process.stdout.close()
        with suppress(OSError):
            process.stdin.close()


class Codex:
    """Keeps the last reading and renews it only when someone asks for it."""

    def __init__(self, read=read_codex):
        self.read = read
        self.reading = None
        self.checked = None
        self.lock = threading.Lock()

    def refresh(self):
        try:
            self.reading = self.read()
        except (OSError, ValueError, TypeError, KeyError, AttributeError):
            print(tr("codex_failed"), file=sys.stderr, flush=True)

    def get(self):
        with self.lock:
            now = time.monotonic()
            if self.checked is None or now - self.checked >= CODEX_INTERVAL:
                self.checked = now
                # The board waits only 5 seconds, so answer now and renew for the next request.
                threading.Thread(target=self.refresh, daemon=True).start()
        return self.reading


def percentages(reading, now):
    result = {}
    for name in WINDOWS:
        item = reading["windows"].get(name)
        expired = item and item["resetsAt"] and item["resetsAt"] <= now
        result[name] = item["used"] if item and not expired else 0
    return result


def usage(claude, codex, now):
    if not claude or not codex:
        return None
    oldest = min(claude["time"], codex["time"])
    return {"claude": percentages(claude, now), "codex": percentages(codex, now),
            "updatedAt": time.strftime("%H:%M", time.localtime(oldest)),
            "clock": time.strftime("%H:%M", time.localtime(now))}


def create_server(address, key, codex):
    class Handler(BaseHTTPRequestHandler):
        timeout = 5

        def do_GET(self):
            expected = f"Bearer {key}".encode()
            received = self.headers.get("Authorization", "").encode("utf-8", "replace")
            if not hmac.compare_digest(received, expected):
                return self.reply(401, {"error": "unauthorized"})
            if self.path != "/usage":
                return self.reply(404, {"error": "not found"})
            body = usage(load_claude(), codex.get(), time.time())
            return self.reply(200, body) if body else self.reply(503, {"error": "no reading yet"})

        def reply(self, status, body):
            data = json.dumps(body).encode()
            self.send_response(status)
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(data)))
            self.end_headers()
            self.wfile.write(data)

        def log_message(self, *_):
            pass

    return ThreadingHTTPServer(address, Handler)


def serve():
    codex = Codex()
    codex.get()
    create_server(("0.0.0.0", PORT), KEY_FILE.read_text().strip(), codex).serve_forever()


def local_address():
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
        with suppress(OSError):
            # Selects the network interface without sending anything.
            probe.connect(("192.0.2.1", 9))
            return probe.getsockname()[0]
    return "127.0.0.1"


def service_environment(codex):
    # Background services get a short PATH, and the npm version of Codex also needs node.
    folders = [str(Path(tool).parent) for tool in (codex, shutil.which("node")) if tool]
    folders += ["/usr/local/bin", "/usr/bin", "/bin"]
    values = {"PATH": ":".join(dict.fromkeys(folders))}
    for name in ("CODEX_HOME", "LANG"):
        if os.environ.get(name):
            values[name] = os.environ[name]
    return values


def systemd_unit(command, environment):
    def quote(text):
        return '"' + text.replace("\\", "\\\\").replace('"', '\\"').replace("%", "%%") + '"'

    variables = "\n".join(f"Environment={quote(f'{name}={value}')}" for name, value in environment.items())
    return f"""[Unit]
Description=AI Usage Visualizer API

[Service]
ExecStart={" ".join(quote(part) for part in command)}
{variables}
Restart=on-failure
RestartSec=10
Nice=10

[Install]
WantedBy=default.target
"""


def launch_agent(command, environment):
    return plistlib.dumps({"Label": LABEL, "ProgramArguments": command, "EnvironmentVariables": environment,
                           "RunAtLoad": True, "KeepAlive": True, "ProcessType": "Background"})


def install():
    codex = shutil.which("codex")
    if not codex:
        sys.exit(tr("codex_missing"))
    if not KEY_FILE.exists():
        write_private(KEY_FILE, secrets.token_hex(24))
    script = str(Path(__file__).resolve())
    command = [sys.executable, script, "serve"]
    environment = service_environment(codex)
    if sys.platform == "darwin":
        AGENT.parent.mkdir(parents=True, exist_ok=True)
        AGENT.write_bytes(launch_agent(command, environment))
        domain = f"gui/{os.getuid()}"
        subprocess.run(["launchctl", "bootout", f"{domain}/{LABEL}"], stderr=subprocess.DEVNULL)
        # The previous agent can take a moment to leave.
        for attempt in range(10):
            last = attempt == 9
            if subprocess.run(["launchctl", "bootstrap", domain, str(AGENT)], check=last,
                              stderr=None if last else subprocess.DEVNULL).returncode == 0:
                break
            time.sleep(0.5)
    else:
        UNIT.parent.mkdir(parents=True, exist_ok=True)
        UNIT.write_text(systemd_unit(command, environment))
        for action in (["daemon-reload"], ["enable", UNIT.name], ["restart", UNIT.name]):
            subprocess.run(["systemctl", "--user", *action], check=True)
    print(tr("installed"))
    print(f"  URL: http://{local_address()}:{PORT}/usage")
    print(f"  {tr('key')}: {KEY_FILE.read_text().strip()}")
    settings = Path(os.environ.get("CLAUDE_CONFIG_DIR") or Path.home() / ".claude") / "settings.json"
    status_line = {"type": "command", "command": f"python3 {shlex.quote(script)} statusline"}
    print(f"\n{tr('claude').format(settings)}\n")
    print(f'"statusLine": {json.dumps(status_line, indent=2, ensure_ascii=False)}')
    print(f"\n{tr('claude_keep')}")


def remove():
    if sys.platform == "darwin":
        subprocess.run(["launchctl", "bootout", f"gui/{os.getuid()}/{LABEL}"], stderr=subprocess.DEVNULL)
        with suppress(FileNotFoundError):
            AGENT.unlink()
    else:
        subprocess.run(["systemctl", "--user", "disable", "--now", UNIT.name], stderr=subprocess.DEVNULL)
        with suppress(FileNotFoundError):
            UNIT.unlink()
        subprocess.run(["systemctl", "--user", "daemon-reload"], check=True)
    shutil.rmtree(DATA, ignore_errors=True)
    print(tr("removed"))


def main():
    command = sys.argv[1] if len(sys.argv) > 1 else ""
    if command == "statusline":
        sys.exit(statusline(sys.argv[2:]))
    actions = {"serve": serve, "install": install, "remove": remove}
    if command not in actions or len(sys.argv) != 2:
        sys.exit(tr("usage"))
    actions[command]()


if __name__ == "__main__":
    main()
