"""Every Chinese/Japanese character in the translations is in each built-in UI font.

The UI fonts carry only the CJK characters the menus use (lib/EpdFont/scripts/cjk_ui_subset.py).
A translation that adds one must regenerate them, or the menu shows a box for it.
"""
from pathlib import Path
import re
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))
from gen_i18n import parse_yaml_file

FIRST_CJK = 0x2E80
UI_FONTS = ("ubuntu_8_regular", "ubuntu_10_regular", "ubuntu_10_bold", "ubuntu_12_regular", "ubuntu_12_bold")
INTERVAL = re.compile(r"\{ 0x([0-9A-F]+), 0x([0-9A-F]+), 0x[0-9A-F]+ \}")


class UiFontCoverageTest(unittest.TestCase):
    def test_translated_cjk_characters_are_in_every_ui_font(self):
        needed = {}
        for path in sorted((ROOT / "lib/I18n/translations").glob("*.yaml")):
            for key, value in parse_yaml_file(str(path)).items():
                if key.startswith("STR_") or key == "_language_name":
                    for ch in value:
                        if ord(ch) >= FIRST_CJK:
                            needed.setdefault(ord(ch), f"{path.name} {key}")
        self.assertTrue(needed, "no CJK translation found")
        for font in UI_FONTS:
            header = (ROOT / f"lib/EpdFont/builtinFonts/{font}.h").read_text()
            table = header[header.index(f"{font}Intervals[]"):]
            ranges = [(int(lo, 16), int(hi, 16)) for lo, hi in INTERVAL.findall(table[: table.index("};")])]
            missing = [f"U+{cp:04X} ({where})" for cp, where in sorted(needed.items())
                       if not any(lo <= cp <= hi for lo, hi in ranges)]
            with self.subTest(font=font):
                self.assertEqual(missing, [], "run cjk_ui_subset.py, then convert-builtin-fonts.sh")


if __name__ == "__main__":
    unittest.main()
