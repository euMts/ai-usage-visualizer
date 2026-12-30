import http.client
import json
import os
import plistlib
import re
import stat
import subprocess
import sys
import tempfile
import threading
import time
import unittest
import urllib.error
import urllib.request
import xml.etree.ElementTree as ElementTree
from pathlib import Path
from unittest import mock

import usage_api as api

LATER = time.time() + 3600

# Answers like "codex app-server", then stays open until it is stopped.
FAKE_CODEX = """
import json, sys, time
for line in sys.stdin:
    message = json.loads(line)
    if message["method"] == "initialize":
        print(json.dumps({"id": 1, "result": {}}), flush=True)
    elif message["method"] == "account/rateLimits/read":
        weekly = {"usedPercent": 14, "windowDurationMins": 10080, "resetsAt": None}
        print(json.dumps({"id": 2, "result": {"rateLimits": {"primary": weekly}}}), flush=True)
        time.sleep(60)
"""


def reading(five_hours, weekly, resets_at=LATER):
    return {"time": time.time(), "windows": {"fiveHours": api.window(five_hours, resets_at),
                                             "weekly": api.window(weekly, resets_at)}}


def status(used, resets_at):
    limit = {"used_percentage": used, "resets_at": resets_at}
    return {"rate_limits": {"five_hour": limit, "seven_day": limit}}


class UsageApiTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        patch = mock.patch.object(api, "CLAUDE_FILE", Path(folder.name) / "data/claude.json")
        patch.start()
        self.addCleanup(patch.stop)

    def five_hours(self):
        return api.load_claude()["windows"]["fiveHours"]["used"]

    def test_status_line_keeps_the_newest_reading(self):
        api.save_claude(status(40.9, LATER))
        self.assertEqual(self.five_hours(), 40)
        api.save_claude(status(30, LATER + 5))
        self.assertEqual(self.five_hours(), 40)
        api.save_claude(status(2, LATER + 18000))
        self.assertEqual(self.five_hours(), 2)
        api.save_claude(status(90, LATER))
        self.assertEqual(self.five_hours(), 2)
        api.save_claude({"model": {}})
        self.assertEqual(self.five_hours(), 2)
        if sys.platform != "win32":
            self.assertEqual(stat.S_IMODE(api.CLAUDE_FILE.stat().st_mode), 0o600)

    def test_status_line_runs_the_original_command(self):
        copy = [sys.executable, "-c", "import sys; sys.stdout.buffer.write(sys.stdin.buffer.read())"]
        with tempfile.TemporaryDirectory() as home:
            for data in (b"not json", b"[]", b'{"rate_limits": 1}'):
                result = subprocess.run([sys.executable, api.__file__, "statusline", *copy], input=data,
                                        stdout=subprocess.PIPE,
                                        env={**os.environ, "HOME": home, "USERPROFILE": home})
                self.assertEqual((result.returncode, result.stdout), (0, data))

    def test_codex_windows_are_matched_by_duration(self):
        weekly = {"usedPercent": 14, "windowDurationMins": 10080, "resetsAt": LATER}
        result = api.parse_codex({"rateLimits": {"primary": weekly, "secondary": None}})
        self.assertEqual(api.percentages(result, time.time()), {"fiveHours": 0, "weekly": 14})
        with self.assertRaises(ValueError):
            api.parse_codex({"rateLimits": {"primary": None, "secondary": None}})

    def test_codex_is_started_and_stopped(self):
        with tempfile.TemporaryDirectory() as folder:
            script = Path(folder) / "fake.py"
            script.write_text(FAKE_CODEX)
            if sys.platform == "win32":
                Path(folder, "codex").write_text("#!/bin/sh\nexit 1\n")
                Path(folder, "codex.cmd").write_text(f'@"{sys.executable}" "{script}" %*\n')
            else:
                launcher = Path(folder) / "codex"
                launcher.write_text(f'#!/bin/sh\n"{sys.executable}" "{script}" "$@"\n')
                launcher.chmod(0o700)
            path = os.pathsep.join([folder, os.environ["PATH"]])
            started = time.monotonic()
            with mock.patch.dict(os.environ, {"PATH": path}):
                result = api.read_codex()
            self.assertLess(time.monotonic() - started, api.CODEX_TIMEOUT)
        self.assertEqual(result["windows"]["weekly"]["used"], 14)

    def test_expired_window_is_zero(self):
        body = api.usage(reading(80, 50, time.time() - 1), reading(27, 52), time.time())
        self.assertEqual(body["claude"], {"fiveHours": 0, "weekly": 0})
        self.assertEqual(body["codex"], {"fiveHours": 27, "weekly": 52})
        self.assertRegex(body["updatedAt"], r"^\d\d:\d\d$")

    def test_codex_is_read_once_per_interval_and_survives_errors(self):
        done = threading.Semaphore(0)
        answers = [reading(1, 2), ValueError()]

        def read():
            try:
                answer = answers.pop(0)
                if isinstance(answer, Exception):
                    raise answer
                return answer
            finally:
                done.release()

        codex = api.Codex(read)
        codex.get()
        self.assertTrue(done.acquire(timeout=5))
        codex.get()
        self.assertEqual(len(answers), 1)
        codex.checked -= api.CODEX_INTERVAL
        with mock.patch("sys.stderr"):
            codex.get()
            self.assertTrue(done.acquire(timeout=5))
        self.assertEqual(codex.reading["windows"]["weekly"]["used"], 2)

    def test_http(self):
        codex = mock.Mock()
        codex.get.return_value = reading(27, 52)
        server = api.create_server(("127.0.0.1", 0), "secret", codex)
        threading.Thread(target=server.serve_forever, daemon=True).start()
        self.addCleanup(server.server_close)
        self.addCleanup(server.shutdown)

        def get(path, key):
            request = urllib.request.Request(f"http://127.0.0.1:{server.server_port}{path}",
                                             headers={"Authorization": f"Bearer {key}"})
            try:
                with urllib.request.urlopen(request, timeout=5) as response:
                    return response.status, response.read()
            except urllib.error.HTTPError as error:
                with error:
                    return error.code, error.read()

        self.assertEqual(get("/usage", "wrong")[0], 401)
        self.assertEqual(get("/other", "secret")[0], 404)
        self.assertEqual(get("/usage", "secret")[0], 503)
        api.save_claude(status(64, LATER))
        code, body = get("/usage", "secret")
        self.assertEqual(code, 200)
        self.assertLessEqual(len(body), 1024)
        self.assertEqual(json.loads(body)["claude"], {"fiveHours": 64, "weekly": 64})

    def test_page_opens_only_on_this_computer(self):
        codex = mock.Mock()
        codex.get.return_value = None
        server = api.create_server(("127.0.0.1", 0), "secret", codex)
        threading.Thread(target=server.serve_forever, daemon=True).start()
        self.addCleanup(server.server_close)
        self.addCleanup(server.shutdown)

        def get(path, host):
            connection = http.client.HTTPConnection("127.0.0.1", server.server_port, timeout=5)
            self.addCleanup(connection.close)
            connection.request("GET", path, headers={"Host": host})
            response = connection.getresponse()
            return response.status, response.read().decode()

        api.save_claude(status(64, LATER))
        code, body = get("/", "localhost:8765")
        self.assertEqual(code, 200)
        self.assertNotIn("/*TEXTS*/", body)
        self.assertNotIn("secret", body)
        for key in re.findall(r'"(page_\w+)"', api.PAGE_FILE.read_text(encoding="utf-8")):
            self.assertIn(key, api.MESSAGES)
        code, body = get("/details", "127.0.0.1:8765")
        self.assertEqual(code, 200)
        self.assertEqual(json.loads(body)["claude"]["windows"]["weekly"]["used"], 64)
        self.assertIsNone(json.loads(body)["codex"])
        self.assertEqual(get("/usage", "localhost")[0], 401)
        for path in ("/", "/details"):
            self.assertEqual(get(path, "example.com")[0], 401)
            other = lambda: (server.socket.accept()[0], ("192.168.1.20", 5000))
            with mock.patch.object(server, "get_request", other):
                self.assertEqual(get(path, "localhost")[0], 401)

    def test_service_files(self):
        command = ["/usr/bin/python3", "/tmp/100% mine/usage_api.py", "serve"]
        unit = api.systemd_unit(command, {"PATH": "/bin"})
        self.assertIn('ExecStart="/usr/bin/python3" "/tmp/100%% mine/usage_api.py" "serve"', unit)
        self.assertIn('Environment="PATH=/bin"', unit)
        agent = plistlib.loads(api.launch_agent(command, {"PATH": "/bin"}))
        self.assertEqual(agent["ProgramArguments"], command)

    def test_scheduled_task(self):
        command = [r"C:\Program Files\Python\pythonw.exe", r"C:\Tom & Ana\usage_api.py", "serve"]
        task = api.scheduled_task(command, r"PC\Tom & Ana")
        root = ElementTree.fromstring(task.encode("utf-16"))
        values = {item.tag.split("}")[1]: item.text for item in root.iter()}
        self.assertEqual(values["Command"], command[0])
        self.assertEqual(values["Arguments"], r'"C:\Tom & Ana\usage_api.py" serve')
        self.assertEqual(values["UserId"], r"PC\Tom & Ana")


if __name__ == "__main__":
    unittest.main()
