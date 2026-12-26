"""Extract the two factory keyboard maps and optional overrides from the editor."""
import argparse
import gettext
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
FRAME = (ROOT / "src/MadEditFrame.cpp").read_text(encoding="utf-8")
EDITOR = (ROOT / "src/MadEdit/MadEditCommand.cpp").read_text(encoding="utf-8")
with (ROOT / "po/zh_TW.gmo").open("rb") as catalog:
    translate = gettext.GNUTranslations(catalog).gettext


def platform(source, windows):
    def choose(match):
        return (match[2] if windows == (match[1] == "ifdef") else match[3]) or ""
    result = re.sub(r"^#(ifndef|ifdef) __WXMSW__\n(.*?)(?:^#else\n(.*?))?^#endif",
                    choose, source, flags=re.M | re.S)
    if re.search("^#", result, re.M):
        raise ValueError("New platform condition in keyboard map")
    return result


def shortcut(line):
    flags, code, command = re.search(r"ShortCut\(([^,]+),\s*([^)]+)\),\s*(\w+)", line).groups()
    modifiers = [part.title() for part in re.findall("wxACCEL_([A-Z]+)", flags) if part != "NORMAL"]
    name = code.replace("WXK_", "").strip("'")
    key = {"BACK": "Backspace", "RETURN": "Enter", "NUMPAD_ENTER": "NumEnter",
           "PAGEUP": "PageUp", "PAGEDOWN": "PageDown"}.get(name, name.title())
    return "+".join(modifiers + [key]), command


def commands(windows):
    labels, keys, aliases = {}, {}, {}
    table = platform(FRAME.split("CommandData CommandTable[]=")[1].split("// end editor")[0], windows)
    for entry in re.findall(r"\{([^{}]+)\}", table):
        fields = [s.strip() for s in re.split(r',(?=(?:[^"]*"[^"]*")*[^"]*$)', entry)]
        edit, level, _, name, label, binding, kind, _, submenu, hint = fields
        if kind == "wxITEM_SEPARATOR":
            continue
        def string(value):
            return "" if value == "0" else re.fullmatch(r'(?:_|wxT)\("(.*)"\)', value)[1]
        if level == "0":
            group = string(label)
            continue
        if submenu != "0":
            if level == "1":
                parent = string(label)
            continue
        ident = string(name) or edit
        if ident in labels:
            raise ValueError("Duplicate command " + ident)
        labels[ident] = (group if name != "0" else "Editor",
                         parent if level == "2" else "", string(label) or string(hint))
        if edit != "0":
            aliases[edit] = ident
        if string(binding):
            key = string(binding).replace("-", "+").replace("DEL", "Delete").replace("TAB", "Tab")
            if key in keys:
                raise ValueError("Duplicate menu key " + key)
            keys[key] = ident
    expected = sum("wxITEM_SEPARATOR" not in row and "&g_Menu_" not in row
                   for row in table.split("{")[2:])
    if len(labels) != expected:
        raise ValueError("Unrecognized command row")
    defaults = EDITOR.split("void MadKeyBindings::AddDefaultBindings(bool overwrite)")[1].split("\n}")[0]
    for line in platform(defaults, windows).splitlines():
        if "Add(" in line:
            key, edit = shortcut(line)
            ident = aliases[edit]
            if keys.setdefault(key, ident) != ident:
                raise ValueError("Conflicting key " + key)
    return labels, keys


def chapter(zh):
    labels, win = commands(True)
    linux_labels, linux = commands(False)
    overrides = FRAME.split("const MadMenuOverrides navigationKeys = {")[1].split("};")[0]
    changes = dict(shortcut(line) for line in overrides.splitlines() if line.strip())
    def local(value):
        text = translate(value) if zh and value else value
        return re.sub(r"\(&.\)|&", "", text).strip()
    def title(ident):
        if not ident:
            return "—"
        _, parent, name = labels[ident]
        return " → ".join(local(part) for part in (parent, name) if part)
    def bindings(table, ident):
        return ", ".join(key for key, cmd in table.items() if cmd == ident) or "—"
    rows = ["# 選單、指令與快捷鍵對照" if zh else "# Menu commands and keyboard reference", "",
            ("用瀏覽器尋找按鍵或指令代號。— 表示未指定。列出新設定的所有按鍵，包含同一功能的其他按法。子選單的字型、語法、編碼、最近開啟檔案和視窗清單隨環境改變。"
             if zh else "Search for a key or ID with browser Find. A dash means unassigned. The tables include alternate factory bindings. Font families, syntaxes, encodings, recent files and open windows depend on your installation and session."), "",
            "## Sublime Navigation Shortcuts", "",
            ("工具選單開啟後，只有下列鍵位改變。關閉即可恢復。"
             if zh else "Enable this option under Tools to redirect just these keys. Turn it off to restore your bindings."), "",
            "| 按鍵 | 預設 | 開啟後 |" if zh else "| Key | Default | Enabled |", "| --- | --- | --- |"]
    for key, ident in changes.items():
        if win.get(key) != linux.get(key):
            raise ValueError("Platform dependent override " + key)
        rows.append(f"| {key} | {title(win.get(key))} | {title(ident)} |")
    group = None
    for ident, (section, _, _) in labels.items():
        if section != group:
            group = section
            rows.extend(["", "## " + local(group), "",
                         "| 功能 | Windows | Linux | 指令代號 |" if zh else "| Action | Windows | Linux | Command ID |",
                         "| --- | --- | --- | --- |"])
        other = bindings(linux, ident) if ident in linux_labels else ("無此項" if zh else "Unavailable")
        rows.append(f"| {title(ident)} | {bindings(win, ident)} | {other} | {ident} |")
    return "\n".join(rows) + "\n"


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    for lang in ("en", "zh-TW"):
        path = ROOT / "docs/manual" / lang / "90-keys.md"
        expected = chapter(lang == "zh-TW")
        if args.check:
            if path.read_text(encoding="utf-8") != expected:
                raise SystemExit("Refresh the keyboard tables with scripts/manual-keys.py")
        else:
            path.write_bytes(expected.encode("utf-8"))
