"""Host checks for the word panel's text helpers (src/util/WordForms.cpp). Needs a host C++ compiler."""

from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]

HARNESS = r"""
#include <cassert>
#include <string>
#include <vector>
#include "WordForms.h"

static bool has(const std::vector<std::string>& forms, const char* form) {
  for (const auto& f : forms) if (f == form) return true;
  return false;
}

int main() {
  using namespace wordForms;
  std::vector<std::string> forms;
  englishForms("children", forms); assert(has(forms, "child"));
  englishForms("wolves", forms); assert(has(forms, "wolf"));
  englishForms("knives", forms); assert(has(forms, "knife"));
  englishForms("happier", forms); assert(has(forms, "happy"));
  englishForms("biggest", forms); assert(has(forms, "big"));
  englishForms("larger", forms); assert(has(forms, "large"));
  englishForms("tried", forms); assert(has(forms, "try"));
  englishForms("quickly", forms); assert(has(forms, "quick"));
  englishForms("went", forms); assert(has(forms, "go"));
  englishForms("women", forms); assert(has(forms, "woman"));
  englishForms("dogs'", forms); assert(has(forms, "dog"));
  englishForms("a", forms); assert(forms.empty());

  assert(isEnglish("") && isEnglish("en-US") && isEnglish("eng") && !isEnglish("de"));
  assert(matchesLanguage("en-en Wiktionary", "en"));
  assert(matchesLanguage("English Wiktionary", "en-GB"));
  assert(matchesLanguage("Deutsch", "de"));
  assert(matchesLanguage("de_wiktionary", "ger"));
  assert(!matchesLanguage("French", "de"));
  assert(!matchesLanguage("anything", ""));
  assert(!matchesLanguage("Franklin Dictionary", "fr"));
  assert(matchesLanguage("Fran\u00e7ais Wiktionary", "fr"));
  assert(matchesLanguage("Espa\u00f1ol Wiktionary", "es"));
  assert(matchesLanguage("Portugu\u00eas", "pt-BR"));
  assert(!matchesLanguage("German-English", "en"));
  assert(matchesLanguage("French", "fr-FR"));
  assert(isEnglish("English"));

  std::string ipa;
  auto text = previewText("<b>run</b><br>/r\xCA\x8Cn/ <i>verb</i><ol><li>To move fast.</li><li>To fl", true, "run", ipa, 600);
  assert(ipa == "/r\xCA\x8Cn/");
  assert(text.find("run") == std::string::npos || text.find("verb") != std::string::npos);
  assert(text.find("To move fast.") != std::string::npos);
  assert(text.find('<') == std::string::npos);

  text = previewText("\x01run\nto move [quickly] on foot", false, "run", ipa, 600);
  assert(ipa.empty());
  assert(text == "to move [quickly] on foot");

  text = previewText("caf\xC3\xA9 na\xC3", false, "x", ipa, 600);
  assert(text == "caf\xC3\xA9 na");
  text = previewText(std::string(599, 'a') + "\xC3\xA9", false, "x", ipa, 600);
  assert(text == std::string(599, 'a'));

  text = previewText(std::string(2000, 'a'), false, "x", ipa, 600);
  assert(text.size() == 600);
  return 0;
}
"""


@unittest.skipIf(shutil.which("c++") is None, "needs a host C++ compiler")
class WordFormsTest(unittest.TestCase):
    def test_word_forms(self):
        with tempfile.TemporaryDirectory() as directory:
            cpp = Path(directory) / "word_forms.cpp"
            executable = Path(directory) / "word_forms"
            cpp.write_text(HARNESS)
            subprocess.run(
                [
                    "c++", "-std=c++20", "-Wall", "-Wextra", "-Werror",
                    "-I", str(ROOT / "src/util"), "-I", str(ROOT / "lib/Epub"),
                    str(cpp), str(ROOT / "src/util/WordForms.cpp"),
                    str(ROOT / "src/util/HtmlToPlainText.cpp"), str(ROOT / "lib/Epub/Epub/htmlEntities.cpp"),
                    "-o", str(executable),
                ],
                check=True,
            )
            subprocess.run([str(executable)], check=True)


if __name__ == "__main__":
    unittest.main()
