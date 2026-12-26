from collections import Counter
import re
import runpy
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

manual = runpy.run_path(str(Path(__file__).resolve().parents[1] / "scripts/manual.py"))


class ManualTest(unittest.TestCase):
    def test_editions(self):
        en, zh = (manual["SOURCE"] / lang for lang in ("en", "zh-TW"))
        names = sorted(path.name for path in en.glob("*.md"))
        self.assertEqual(names, sorted(path.name for path in zh.glob("*.md")))
        for name in names:
            english, chinese = ((root / name).read_text(encoding="utf-8") for root in (en, zh))
            with self.subTest(chapter=name):
                for pattern in [r"\d+(?:,\d{3})*", r"(?:Ctrl|Alt|Shift)\+(?![a-z])[A-Za-z0-9+\[\]/-]+",
                                r"\]\(([^)]+)\)", r"```[^\n]*\n([\s\S]*?)```", r"^## "]:
                    self.assertEqual(Counter(re.findall(pattern, english, re.M)),
                                     Counter(re.findall(pattern, chinese, re.M)), pattern)

    def test_offline(self):
        with TemporaryDirectory() as tmp:
            dest = Path(tmp) / "test 說明"
            manual["build"](dest)
            for lang in manual["LANGUAGES"]:
                page = (dest / lang / "index.html").read_text(encoding="utf-8")
                self.assertIn('href="#00-start"', page)
                self.assertNotIn("https://", page)
                self.assertNotIn("<script", page)

    def test_markdown(self):
        with TemporaryDirectory() as tmp:
            file = Path(tmp) / "01-test.md"
            file.write_text("# Test\n## One\n- `<&>`\n- [here](01-test.md)\n"
                            "| A | B |\n| --- | --- |\n| 1 | 2 |\n```\n<a>\n```\n")
            _, html = manual["chapter"](file, set())
            for expected in ('href="#01-test"', '&lt;&amp;&gt;', '<td>2</td>', '&lt;a&gt;'):
                self.assertIn(expected, html)
            for bad in ["missing.md", "https://docs.example", "../01-test.md"]:
                with self.assertRaises(ValueError):
                    manual["inline"](f"[bad]({bad})", file.parent, set())


if __name__ == "__main__":
    unittest.main()
