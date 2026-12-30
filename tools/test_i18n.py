"""Check what the compiler cannot see in the translations."""
import re
import unittest
from pathlib import Path

import usage_api
import wifi

SOURCE = Path(__file__).resolve().parent.parent / "src"
STRING = r'"((?:[^"\\]|\\.)*)"'
ENTRY = re.compile(rf"^\s*X\((\w+), {STRING}, {STRING}\)", re.MULTILINE)
# Values filled in by printf in the firmware and by str.format in the tools.
PLACEHOLDER = re.compile(r"%[-+0#]*\d*(?:\.\d+)?(?:hh|h|ll|l|z)?[a-zA-Z%]|\{\w*\}")


def interface_texts():
    return ENTRY.findall((SOURCE / "i18n/text.h").read_text(encoding="utf-8"))


def accents(size):
    source = (SOURCE / f"ui/fonts/accents_{size}.c").read_text(encoding="utf-8")
    return set(re.search(r"--symbols (\S+)", source).group(1))


class TranslationTest(unittest.TestCase):
    def check(self, name, english, portuguese):
        with self.subTest(name):
            self.assertTrue(english.strip() and portuguese.strip(), "empty translation")
            self.assertEqual(PLACEHOLDER.findall(english), PLACEHOLDER.findall(portuguese),
                             "both languages need the same placeholders in the same order")

    def test_every_entry_is_read(self):
        source = (SOURCE / "i18n/text.h").read_text(encoding="utf-8")
        entries = re.findall(r"^\s+X\(", source, re.MULTILINE)
        self.assertTrue(entries)
        self.assertEqual(len(interface_texts()), len(entries), "write each entry as X(Id, \"English\", \"Português\")")

    def test_interface(self):
        for entry in interface_texts():
            self.check(*entry)

    def test_tools(self):
        for tool in (usage_api, wifi):
            for name, texts in tool.MESSAGES.items():
                self.check(f"{tool.__name__}.{name}", *texts)

    def test_fonts_have_every_letter(self):
        available = {chr(code) for code in range(0x20, 0x7F)} | (accents(16) & accents(18))
        for name, *texts in interface_texts():
            # The browser draws the web form with its own fonts.
            if name.startswith("Form"):
                continue
            for text in texts:
                with self.subTest(name):
                    missing = set(text.replace("\\n", "")) - available
                    self.assertFalse(missing, "add these letters to both files in src/ui/fonts")


if __name__ == "__main__":
    unittest.main()
