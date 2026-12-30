"""Sync On Wake never moves the reader back, and its question formats safely in every language."""

from pathlib import Path
import re
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))
from gen_i18n import parse_yaml_file  # noqa: E402

CHECK = r'''
#include <cassert>
#include <cmath>
#include "sync/WakeSyncDecision.h"

static CrossPointPosition at(int spine, int page) {
  CrossPointPosition p{spine, page, 20};
  p.hasResolvedSpineIndex = true;
  p.hasMappedPage = true;
  return p;
}

static WakeSyncStep step(CrossPointPosition local, float localPct, CrossPointPosition remote, float remotePct) {
  return wakeSyncStep(compareProgress(local, localPct, remote, remotePct), localPct, remotePct);
}

int main() {
  // Behind or level with the local place: keep the local place.
  assert(step(at(5, 3), 0.40f, at(4, 9), 0.38f) == WakeSyncStep::Stay);
  assert(step(at(5, 3), 0.40f, at(5, 3), 0.40f) == WakeSyncStep::Stay);
  assert(step(at(5, 3), 0.40f, at(5, 1), 0.39f) == WakeSyncStep::Stay);
  // A little ahead: jump. Far ahead: ask first.
  assert(step(at(5, 3), 0.40f, at(5, 8), 0.41f) == WakeSyncStep::Jump);
  assert(step(at(5, 3), 0.40f, at(9, 0), 0.60f) == WakeSyncStep::Ask);
  // Nothing comparable: keep the local place.
  assert(wakeSyncStep(ProgressComparison::Unknown, NAN, NAN) == WakeSyncStep::Stay);
  assert(wakeSyncStep(ProgressComparison::RemoteAhead, NAN, 0.5f) == WakeSyncStep::Ask);
  // A further chapter with no usable percentage (sent as 0) is asked, not jumped to.
  assert(step(at(5, 3), 0.40f, at(9, 0), 0.0f) == WakeSyncStep::Ask);
  return 0;
}
'''


class WakeSyncTest(unittest.TestCase):
    def test_never_moves_back(self):
        with tempfile.TemporaryDirectory(prefix="wake-sync-test-") as directory:
            work = Path(directory)
            (work / "check.cpp").write_text(CHECK)
            subprocess.run([
                "c++", "-std=c++17", "-Wall", "-Wextra", "-Werror",
                f"-I{ROOT / 'src'}", f"-I{ROOT / 'lib/KOReaderSync'}",
                str(ROOT / "lib/KOReaderSync/ProgressComparison.cpp"), str(work / "check.cpp"),
                "-o", str(work / "check"),
            ], check=True)
            subprocess.run([str(work / "check")], check=True)

    def test_every_language_has_the_strings_with_one_number(self):
        for path in sorted((ROOT / "lib/I18n/translations").glob("*.yaml")):
            values = parse_yaml_file(str(path))
            with self.subTest(language=path.stem):
                for key in ("STR_SYNC_ON_WAKE", "STR_STAY_HERE"):
                    self.assertTrue(values.get(key))
                    self.assertNotIn("%", values[key].replace("%%", ""))
                question = values["STR_CONTINUE_FROM_PERCENT"]
                conversions = re.findall(r"%(?!%)[^%]?", question.replace("%%", ""))
                self.assertEqual(conversions, ["%d"], question)


if __name__ == "__main__":
    unittest.main()
