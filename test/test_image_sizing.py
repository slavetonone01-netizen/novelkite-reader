"""Check the EPUB image display-size rules in lib/Epub/Epub/blocks/ImageSizing.h.

Run: python3 test/test_image_sizing.py (requires a host C++ compiler).
"""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]

DRIVER = r"""
#include <cstdio>
#include "Epub/blocks/ImageSizing.h"
int main() {
  imageSizing::Input in{};
  int cssWAbs, cssHAbs, inlineText;
  while (std::scanf("%d %d %d %d %d %d %d %d %d %d", &in.srcWidth, &in.srcHeight, &in.containerWidth,
                    &in.pageHeight, &in.emPx, &in.cssWidth, &in.cssHeight, &cssWAbs, &cssHAbs, &inlineText) == 10) {
    in.cssWidthAbsolute = cssWAbs;
    in.cssHeightAbsolute = cssHAbs;
    in.inlineWithText = inlineText;
    const imageSizing::Size size = imageSizing::displaySize(in);
    std::printf("%d %d\n", size.width, size.height);
  }
}
"""

TEXT_WIDTH = 440
PAGE_HEIGHT = 700
EM = 20


class ImageSizingTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.directory = tempfile.TemporaryDirectory()
        cpp = Path(cls.directory.name) / "sizing.cpp"
        cls.executable = Path(cls.directory.name) / "sizing"
        cpp.write_text(DRIVER)
        subprocess.run(
            ["c++", "-std=c++17", "-Wall", "-Werror", "-I", str(ROOT / "lib/Epub"), str(cpp), "-o",
             str(cls.executable)],
            check=True,
        )

    @classmethod
    def tearDownClass(cls):
        cls.directory.cleanup()

    def size(self, src_w, src_h, css_w=0, css_h=0, css_w_abs=False, css_h_abs=False, inline=False,
             width=TEXT_WIDTH, height=PAGE_HEIGHT):
        line = " ".join(str(int(v)) for v in (src_w, src_h, width, height, EM, css_w, css_h, css_w_abs, css_h_abs,
                                              inline))
        out = subprocess.run([str(self.executable)], input=line + "\n", capture_output=True, text=True, check=True)
        w, h = out.stdout.split()
        return int(w), int(h)

    def test_small_image_doubles(self):
        self.assertEqual(self.size(150, 100), (300, 200))

    def test_medium_image_fills_text_width(self):
        self.assertEqual(self.size(300, 200), (440, 293))

    def test_large_image_fits_width(self):
        self.assertEqual(self.size(1200, 800), (440, 293))

    def test_tall_image_fits_page(self):
        self.assertEqual(self.size(200, 600), (233, 700))
        self.assertEqual(self.size(1000, 3000), (233, 700))

    def test_icon_keeps_pixel_size(self):
        self.assertEqual(self.size(32, 32), (32, 32))
        self.assertEqual(self.size(400, 40), (400, 40))

    def test_image_after_text_keeps_pixel_size(self):
        self.assertEqual(self.size(150, 100, inline=True), (150, 100))
        self.assertEqual(self.size(900, 600, inline=True), (440, 293))

    def test_percent_width_is_not_scaled(self):
        # width: 50% of a 440 px text area
        self.assertEqual(self.size(1000, 500, css_w=220), (220, 110))
        self.assertEqual(self.size(100, 50, css_w=220), (220, 110))

    def test_percent_width_fits_page(self):
        self.assertEqual(self.size(100, 400, css_w=440), (175, 700))

    def test_css_px_width_follows_pixel_scale(self):
        self.assertEqual(self.size(1000, 500, css_w=150, css_w_abs=True), (300, 150))
        self.assertEqual(self.size(1000, 500, css_w=400, css_w_abs=True), (440, 220))

    def test_em_height_is_not_scaled(self):
        # height: 1em inline symbol
        self.assertEqual(self.size(64, 64, css_h=20), (20, 20))
        # height: 10em block image
        self.assertEqual(self.size(100, 200, css_h=200), (100, 200))

    def test_both_css_lengths_keep_requested_ratio(self):
        self.assertEqual(self.size(100, 100, css_w=880, css_h=440), (440, 220))
        self.assertEqual(self.size(100, 100, css_w=100, css_h=100, css_w_abs=True, css_h_abs=True), (200, 200))

    def test_mixed_units_scale_neither_axis(self):
        # width: 50% (220 px) with height: 200px keeps the requested 220x200 box
        self.assertEqual(self.size(100, 100, css_w=220, css_h=200, css_h_abs=True), (220, 200))
        # width: 200px with height: 10em (200 px) keeps the requested 200x200 box
        self.assertEqual(self.size(100, 100, css_w=200, css_h=200, css_w_abs=True), (200, 200))

    def test_minimum_one_pixel(self):
        self.assertEqual(self.size(10000, 1), (440, 1))


if __name__ == "__main__":
    unittest.main()
