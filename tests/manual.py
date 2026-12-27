from collections import Counter
import gettext
from html.parser import HTMLParser
import re
import runpy
import struct
import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

ROOT = Path(__file__).resolve().parents[1]
manual = runpy.run_path(str(ROOT / "scripts/manual.py"))


class Page(HTMLParser):
    def __init__(self):
        super().__init__()
        self.ids = []
        self.targets = []
        self.images = []

    def handle_starttag(self, tag, attrs):
        data = dict(attrs)
        if "id" in data:
            self.ids.append(data["id"])
        for key in ("href", "src"):
            if key in data:
                self.targets.append(data[key])
        if tag == "img":
            self.images.append((data["src"], data["alt"]))


def check_runtime_keys(path):
    # Compare the actual wxGTK command registry, including every unbound ID,
    # with the Linux column a reader sees. Modifier order is immaterial.
    def normalize(key, separator):
        codes = {"DEL": "DELETE", "INS": "INSERT", "BACK": "BACKSPACE",
                 "PGUP": "PAGEUP", "PGDN": "PAGEDOWN", "KP_ENTER": "NUMENTER"}
        return tuple(sorted(codes.get(k, k) for k in key.upper().split(separator)))

    actual, documented = {}, {}
    for line in path.read_text(encoding="utf-8").splitlines():
        ident, keys = line.split("\t")
        actual[ident] = {normalize(k, "-") for k in keys.split(",") if k}
    reference = ROOT / "docs/manual/en/90-keys.md"
    for line in reference.read_text(encoding="utf-8").splitlines():
        cells = line.split(" | ")
        if len(cells) != 4 or cells[2] == "Unavailable":
            continue
        ident = cells[-1].strip(" |")
        if ident.startswith(("menu", "ec")):
            documented[ident] = {normalize(k, "+") for k in cells[2].split(", ") if k != "—"}
    for ident in sorted(actual.keys() | documented.keys()):
        if actual.get(ident) != documented.get(ident):
            raise SystemExit(f"{ident}: actual {actual.get(ident)}, documented {documented.get(ident)}")
    print(f"Verified {len(actual)} commands and {sum(map(len, actual.values()))} bindings")


def files(folder):
    return {f.relative_to(folder): f.read_bytes() for f in folder.rglob("*") if f.is_file()}


class ManualTest(unittest.TestCase):
    def test_project_guides(self):
        docs = ROOT / "docs"
        index = (docs / "README.md").read_text(encoding="utf-8")
        names = {page.name for page in (docs / "en").glob("*.md")}
        self.assertEqual(names, {page.name for page in (docs / "zh-TW").glob("*.md")})
        for name in names:
            blocks = []
            for lang, other in (("en", "zh-TW"), ("zh-TW", "en")):
                body = (docs / lang / name).read_text(encoding="utf-8")
                self.assertIn(f"]({lang}/{name})", index)
                self.assertIn(f"](../{other}/{name})", body)
                blocks.append(re.findall(r"```[^\n]*\n([\s\S]*?)```", body))
            self.assertEqual(blocks[0], blocks[1], name)

    def test_project_links(self):
        docs = ROOT / "docs"
        pages = [ROOT / "README.md", ROOT / "README.zh-TW.md", docs / "README.md",
                 *docs.glob("en/*.md"), *docs.glob("zh-TW/*.md")]
        for page in pages:
            body = page.read_text(encoding="utf-8")
            targets = re.findall(r"\]\(([^)]+)\)", body)
            targets.extend(re.findall(r'<img src="([^"]+)"', body))
            for target in targets:
                if target.startswith("https://"):
                    continue
                with self.subTest(page=page, target=target):
                    path = (page.parent / target).resolve()
                    self.assertIn(ROOT, path.parents)
                    self.assertTrue(path.is_file())

    def test_readme_editions(self):
        en = (ROOT / "README.md").read_text(encoding="utf-8")
        zh = (ROOT / "README.zh-TW.md").read_text(encoding="utf-8")
        for body, other in ((en, "README.zh-TW.md"), (zh, "README.md")):
            self.assertIn(f"]({other})", body)
            self.assertIn("](LICENSE)", body)
            self.assertIn("](https://github.com/yhchiu/madedit-nova/releases)", body)
            pictures = re.findall(r"!\[([^\]]*)\]\(([^)]+)\)", body)
            self.assertGreaterEqual(len(pictures), 2)
            for alt, path in pictures:
                self.assertTrue(alt.strip())
                self.assertTrue((ROOT / path).read_bytes().startswith(b"\x89PNG\r\n\x1a\n"))
        keys = r"\b(?:(?:Ctrl|Alt)\+(?:Shift\+)?[A-Za-z0-9]+|F1|Esc|Tab)\b"
        self.assertCountEqual(re.findall(keys, en), re.findall(keys, zh))

    def test_brand_in_catalogs(self):
        for locale in ("it_IT", "ja_JP", "zh_CN", "zh_TW"):
            with self.subTest(locale=locale), (ROOT / f"po/{locale}.gmo").open("rb") as data:
                catalog = gettext.GNUTranslations(data)
                for label in ("About MadEdit Nova", "&About MadEdit Nova...", "Quit MadEdit Nova"):
                    translated = catalog.gettext(label)
                    self.assertNotEqual(translated, label)
                    self.assertIn("MadEdit Nova", translated)

    def test_editions(self):
        en, zh = (manual["SOURCE"] / lang for lang in ("en", "zh-TW"))
        index = (manual["SOURCE"] / "README.md").read_text(encoding="utf-8")
        names = sorted(path.name for path in en.glob("*.md"))
        self.assertEqual(names, sorted(path.name for path in zh.glob("*.md")))
        self.assertEqual(re.findall(r"\]\(([^)]+\.md)\)", index),
                         [f"{lang}/{name}" for name in names for lang in ("zh-TW", "en")])
        for name in names:
            english, chinese = ((root / name).read_text(encoding="utf-8") for root in (en, zh))
            with self.subTest(chapter=name):
                for lang, content in [("zh-TW", chinese), ("en", english)]:
                    self.assertIn(f"[{content.splitlines()[0][2:]}]({lang}/{name})", index)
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
                self.assertIn("<title>MadEdit Nova · ", page)
                self.assertIn('class="head">MadEdit Nova', page)
                for launcher in ("MadEditNova.exe", "./madedit-nova", "MadEdit Nova.app"):
                    self.assertIn(launcher, page)
                for location in (r"%LOCALAPPDATA%\madedit-nova\madedit-nova.cfg",
                                 r"%LOCALAPPDATA%\madedit-nova\cache",
                                 "~/.config/madedit-nova/madedit-nova.cfg",
                                 "~/.local/share/madedit-nova/syntax/",
                                 "~/.local/state/madedit-nova/session/",
                                 "~/.local/state/madedit-nova/recovery/",
                                 "~/.cache/madedit-nova/", "$XDG_RUNTIME_DIR/madedit-nova/",
                                 "XDG_CONFIG_HOME", "XDG_DATA_HOME", "XDG_STATE_HOME", "XDG_CACHE_HOME",
                                 "~/.madedit-nova/", "~/.madedit/",
                                 "~/Library/Application Support/madedit-nova/madedit-nova.cfg",
                                 "~/Library/Caches/example.madedit.MadEditNova/",
                                 "data/madedit-nova/madedit-nova.cfg", "madedit-nova.portable"):
                    self.assertIn(location, page)
                self.assertIn("[MadEdit]", page)
                self.assertIn('href="#00-start"', page)
                self.assertNotIn("https://", page)
                self.assertNotIn("<script", page)
                parsed = Page()
                parsed.feed(page)
                self.assertEqual(len(set(parsed.ids)), len(parsed.ids))
                self.assertEqual(len(parsed.images), 9)
                for target in parsed.targets:
                    if target.startswith("#"):
                        self.assertIn(target[1:], parsed.ids)
                    else:
                        asset = (dest / lang / target).resolve()
                        self.assertIn(dest.resolve(), asset.parents)
                        self.assertTrue(asset.is_file(), target)
                for source, alt in parsed.images:
                    self.assertTrue(alt.strip())
                    data = (dest / lang / source).read_bytes()
                    self.assertTrue(data.startswith(b"\x89PNG\r\n\x1a\n"))
                    width, height = struct.unpack(">II", data[16:24])
                    self.assertGreaterEqual(width, 500)
                    self.assertGreaterEqual(height, 200)

    def test_reference(self):
        subprocess.run([sys.executable, str(ROOT / "scripts/manual-keys.py"), "--check"], check=True)
        manifest = (ROOT / "makefiles/manual.mk").read_text(encoding="utf-8").split()
        for source in manual["SOURCE"].rglob("*.md"):
            self.assertIn(source.relative_to(ROOT).as_posix(), manifest)
        with TemporaryDirectory() as tmp:
            manual["build"](Path(tmp))
            self.assertEqual(set(f.as_posix() for f in files(Path(tmp))),
                             {item for item in manifest if item.startswith(("images/", "examples/"))}
                             | {"en/index.html", "zh-TW/index.html", "manual.css"})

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
    if sys.argv[1:2] == ["--keys"]:
        check_runtime_keys(Path(sys.argv[2]))
    else:
        if sys.argv[1:] == ["--install"]:
            sys.argv.pop()
            with TemporaryDirectory() as tmp:
                dest = Path(tmp) / "MadEdit Nova 說明"
                expected = Path(tmp) / "expected"
                subprocess.run(["cmake", "--install", ".", "--prefix", str(dest)],
                               check=True, stdout=subprocess.DEVNULL)
                manual["build"](expected)
                if files(dest / "help") != files(expected):
                    raise SystemExit("Installed help differs from the Markdown build")
        unittest.main()
