"""Build two searchable offline pages from MadEdit Nova's Markdown subset."""
import argparse
from html import escape
from pathlib import Path
import re
import shutil

SOURCE = Path(__file__).resolve().parents[1] / "docs/manual"
LANGUAGES = {"en": "English", "zh-TW": "繁體中文"}
INLINE = re.compile(r"`([^`]+)`|(!?)\[([^\]]+)\]\(([^)]+)\)")


def inline(line, folder, assets):
    pieces = []
    start = 0
    for match in INLINE.finditer(line):
        pieces.append(escape(line[start:match.start()]))
        start = match.end()
        code, picture, label, path = match.groups()
        if code:
            pieces.append("<code>" + escape(code) + "</code>")
            continue
        if not (folder / path).is_file():
            raise ValueError("Missing link: " + path)
        if re.fullmatch(r"\d\d-[a-z-]+\.md", path) and not picture:
            target = "#" + path[:-3]
        elif re.fullmatch(r"\.\./(images|examples)/[\w./-]+", path) and ".." not in path[3:]:
            target = path
            assets.add(path[3:])
        else:
            raise ValueError("Invalid link: " + path)
        if picture:
            pieces.append(f'<img src="{target}" alt="{escape(label)}">')
        else:
            pieces.append(f'<a href="{target}">{escape(label)}</a>')
    pieces.append(escape(line[start:]))
    return "".join(pieces)


def chapter(file, assets):
    lines = file.read_text(encoding="utf-8").splitlines()
    if not lines or not lines[0].startswith("# "):
        raise ValueError("Missing title in " + str(file))
    title = escape(lines[0][2:])
    html = [f'<h2 id="{file.stem}">{title}</h2>']
    i = 1
    def render(text):
        return inline(text.strip(), file.parent, assets)
    while i < len(lines):
        line = lines[i]
        i += 1
        if line.startswith("```"):
            end = lines.index("```", i)
            html.append("<pre><code>" + escape("\n".join(lines[i:end])) + "</code></pre>")
            i = end + 1
        elif line.startswith("## "):
            html.append("<h3>" + render(line[3:]) + "</h3>")
        elif line.startswith("- "):
            html.append("<ul>")
            while True:
                html.append("<li>" + render(lines[i-1][2:]) + "</li>")
                if i >= len(lines) or not lines[i].startswith("- "):
                    break
                i += 1
            html.append("</ul>")
        elif line.startswith("|"):
            html.append('<div class="scroll"><table>')
            width = len(line.split("|"))
            i -= 1
            row = 0
            while i < len(lines) and lines[i].startswith("|"):
                cells = lines[i].split("|")
                if len(cells) != width or cells[-1]:
                    raise ValueError("Broken table: " + lines[i])
                if row != 1:
                    tag = "th" if row == 0 else "td"
                    html.append("<tr>" + "".join(
                        f"<{tag}>{render(cell)}</{tag}>" for cell in cells[1:-1]) + "</tr>")
                elif not all(cell.strip() == "---" for cell in cells[1:-1]):
                    raise ValueError("Missing table separator")
                row += 1
                i += 1
            html.append("</table></div>")
        elif line.strip():
            html.append("<p>" + render(line) + "</p>")
    return title, "\n".join(html)


def build(output):
    assets = set()
    for lang in LANGUAGES:
        other = next(key for key in LANGUAGES if key != lang)
        dest = output / lang
        dest.mkdir(parents=True, exist_ok=True)
        chapters = sorted((SOURCE / lang).glob("[0-9][0-9]-*.md"))
        contents, body = [], []
        top = "目錄" if lang == "zh-TW" else "Contents"
        for file in chapters:
            title, html = chapter(file, assets)
            contents.append(f'<li><a href="#{file.stem}">{title}</a></li>')
            body.append(html + f'<p class="top"><a href="#top">↑ {top}</a></p>')
        if not contents:
            raise ValueError("No chapters for " + lang)
        page = f"""<!doctype html>
<html lang="{lang}"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>MadEdit Nova · {top}</title><link rel="stylesheet" href="../manual.css"></head>
<body id="top"><div class="head">MadEdit Nova
<a lang="{other}" href="../{other}/index.html">{LANGUAGES[other]}</a></div>
<h1>{top}</h1><ol>{''.join(contents)}</ol>
{''.join(body)}
</body></html>
"""
        (dest / "index.html").write_bytes(page.encode())
    for path in sorted(assets | {"manual.css"}):
        (output / path).parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(SOURCE / path, output / path)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    build(parser.parse_args().output)
