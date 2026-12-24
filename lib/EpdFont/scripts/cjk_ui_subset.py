#!/usr/bin/env python3
"""Cut the Chinese/Japanese glyphs the menus use out of Noto Sans CJK SC.

The built-in UI fonts carry only the CJK characters that appear in the translation
files, not whole scripts: about 1,000 characters instead of 30,000. This script reads
every translations/*.yaml, keeps the characters from U+2E80 up (CJK radicals,
punctuation, kana, ideographs, full-width forms), and writes:

  builtinFonts/source/NotoSansCJKsc/NotoSansCJKsc-UI-{Medium,Bold}.ttf  the subsets
  cjk_ui_intervals.txt                                                  one "lo,hi" range per line

convert-builtin-fonts.sh adds the subsets to the UI font stack and passes the ranges as
--additional-intervals. Run it again, then convert-builtin-fonts.sh, after a translation
adds a character; test/test_ui_font_coverage.py fails until then.

Built from Noto Sans CJK version 2.004 (the .ttc collections). Another version draws some
glyphs differently, so the headers then change for reasons unrelated to the translations.

Usage: python3 cjk_ui_subset.py [path to the NotoSansCJK .ttc directory]
"""

import re
import sys
from pathlib import Path

from fontTools import subset
from fontTools.ttLib import TTCollection

SCRIPTS = Path(__file__).resolve().parent
TRANSLATIONS = SCRIPTS.parents[1] / "I18n" / "translations"
OUT_DIR = SCRIPTS.parent / "builtinFonts" / "source" / "NotoSansCJKsc"
INTERVALS = SCRIPTS / "cjk_ui_intervals.txt"
FIRST_CJK = 0x2E80
# Noto Sans CJK collections hold JP, KR, SC, TC, HK; Simplified Chinese is face 2.
SC_FACE = 2
# Regular UI text is Ubuntu Sans SemiBold and bold is ExtraBold; these are the CJK
# weights that look closest at 8-12 px.
WEIGHTS = {"Medium": "Medium", "Bold": "Bold"}
VALUE = re.compile(r'^STR_\w+:\s*"(.*)"\s*$|^_language_name:\s*"(.*)"\s*$')


def menu_codepoints():
    cps = set()
    for path in sorted(TRANSLATIONS.glob("*.yaml")):
        for line in path.read_text(encoding="utf-8").splitlines():
            m = VALUE.match(line)
            if m:
                cps.update(ord(ch) for ch in (m[1] or m[2] or "") if ord(ch) >= FIRST_CJK)
    return sorted(cps)


def ranges(cps):
    out = []
    for cp in cps:
        if out and cp == out[-1][1] + 1:
            out[-1][1] = cp
        else:
            out.append([cp, cp])
    return out


def main():
    ttc_dir = Path(sys.argv[1] if len(sys.argv) > 1 else "/usr/share/fonts/noto-cjk")
    cps = menu_codepoints()
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    for weight, name in WEIGHTS.items():
        font = TTCollection(ttc_dir / f"NotoSansCJK-{weight}.ttc").fonts[SC_FACE]
        if "SC" not in font["name"].getDebugName(1):
            sys.exit(f"face {SC_FACE} of NotoSansCJK-{weight}.ttc is not Simplified Chinese")
        options = subset.Options()
        options.layout_features = []  # the converter draws single glyphs
        options.hinting = False  # fontconvert.py uses the auto-hinter
        options.name_IDs = ["*"]  # keep the copyright and licence names
        subsetter = subset.Subsetter(options)
        subsetter.populate(unicodes=cps)
        subsetter.subset(font)
        font.recalcTimestamp = False  # same bytes on every run
        font.save(OUT_DIR / f"NotoSansCJKsc-UI-{name}.ttf")
    found = set(TTCollection(ttc_dir / "NotoSansCJK-Medium.ttc").fonts[SC_FACE].getBestCmap())
    missing = [f"U+{cp:04X}" for cp in cps if cp not in found]
    if missing:
        sys.exit(f"Noto Sans CJK SC lacks {' '.join(missing)}")
    INTERVALS.write_text("".join(f"0x{lo:04X},0x{hi:04X}\n" for lo, hi in ranges(cps)))
    print(f"{len(cps)} characters in {len(ranges(cps))} ranges")


if __name__ == "__main__":
    main()
