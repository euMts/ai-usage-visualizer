import tempfile
import unittest
from pathlib import Path

import wifi


class ReadEnvTest(unittest.TestCase):
    def read(self, text):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / ".env"
            path.write_text(text, encoding="utf-8")
            return wifi.read_env(path)

    def test_values(self):
        self.assertEqual(self.read("# note\nWIFI_SSID=Casa Nova\nWIFI_PASSWORD=a=b#c\n"), ("Casa Nova", "a=b#c"))
        self.assertEqual(self.read("WIFI_SSID='Rede'\nWIFI_PASSWORD=\" x \"\n"), ("Rede", " x "))
        self.assertEqual(self.read("WIFI_SSID=Aberta\n"), ("Aberta", ""))

    def test_missing_name_asks_the_user(self):
        self.assertIsNone(self.read("WIFI_SSID=\nWIFI_PASSWORD=secret\n"))
        self.assertIsNone(wifi.read_env(Path("/nonexistent/.env")))


if __name__ == "__main__":
    unittest.main()
