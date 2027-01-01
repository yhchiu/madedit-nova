<img src="images/256x256/madedit-nova.png" width="96" height="96" alt="" align="right">

# MadEdit Nova

English · [繁體中文](README.zh-TW.md) · [Download](https://github.com/yhchiu/madedit-nova/releases) · [User manual](docs/manual/README.md) · [GPLv2](LICENSE)

MadEdit Nova is a text and hex editor for **Windows, Linux and macOS**. You can edit source code, work with columns of data and inspect the underlying bytes in the same tab.

## Features

- **[Three editing modes](docs/manual/en/20-edit.md)** — Use `Alt+1` for text, `Alt+2` for rectangular selections and `Alt+3` for hex.
- **[Multiple carets](docs/manual/en/30-search.md)** — Select repeated words or all matches of a regular expression, then edit them together.
- **[Code editing](docs/manual/en/35-automation.md)** — Complete words, expand snippets, fold blocks and record repetitive edits as macros.
- **[Encoding tools](docs/manual/en/25-format.md)** — Detect and convert encodings, change line endings and convert between Traditional and Simplified Chinese.
- **[Project navigation](docs/manual/en/40-workspace.md)** — Search across folders, jump to definitions and references, and [split a tab](docs/manual/en/50-display.md) to see two parts of a file.
- **[Change review](docs/manual/en/45-compare.md)** — Compare edits with the saved file, Git HEAD or the staging area. Preview and revert individual changes.

![MadEdit Nova in dark mode with blue marks beside the two lines where total was renamed to subtotal](docs/images/edit-en.png)

## Installation

We recommend downloading MadEdit Nova from **[GitHub Releases](https://github.com/yhchiu/madedit-nova/releases)**. If packages aren't available yet, you can [build from source](docs/en/build.md).

Under **Assets**, look for `MadEditNova-<version>-` followed by the suffix for your platform.

| Platform | Installer | Portable archive |
| --- | --- | --- |
| Windows x64 | `windows-x86_64-setup.exe` | `windows-x86_64-portable.zip` |
| Linux x86-64 with GTK 3 | `linux-x86_64.deb` or `linux-x86_64.rpm` | `linux-x86_64-portable.tar.gz` |
| macOS Apple Silicon | `macos-arm64.pkg` | `macos-arm64-portable.zip` |
| macOS Intel | `macos-x86_64.pkg` | `macos-x86_64-portable.zip` |

Run the installer for your system. The `.deb` is for Debian and Ubuntu. The `.rpm` is for Fedora, RHEL and compatible distributions. The Windows installer is unsigned. The macOS packages have no Developer ID signature or notarization.

For a portable copy, extract the entire archive to a writable folder. Launch `MadEditNova.exe` on Windows, `./madedit-nova` on Linux or `MadEdit Nova.app` on macOS. Portable settings and drafts live in `data/madedit-nova/` beside the executable or app. Keep the `data` folder when moving or upgrading your copy.

[System requirements](docs/manual/en/00-start.md) · [Settings and upgrades](docs/en/upgrading.md)

## Usage

Try the edit shown above with the [sample project](docs/manual/en/70-examples.md). You can follow along without installing Python. To see the blue change marks, enable **View → Line Numbers and Markers → Display Line Number** and **View → Change Tracking → Incremental Diff**.

1. Press **Ctrl+O** and open a copy of [report.py](docs/manual/examples/src/report.py). The offline manual includes it in `help/examples/src/`.
2. Click inside `total` on line 6. Press **Ctrl+D** twice to select the function name and its call on line 14.
3. Type `subtotal` and press **Esc**. Both names change, while the label `Total` stays the same.
4. Press **Alt+3** and then **Ctrl+Home**. The first three bytes, `22 22 22`, are the opening triple quotes. **Tab** switches between the hex and text areas. **Alt+1** returns to text mode.

![Hex mode with the first three bytes of report.py selected alongside the matching quotation marks](docs/images/hex-en.png)

Press **Ctrl+Shift+P** to find a command or **F1** to open the offline manual.

[Illustrated tour](docs/manual/en/05-tour.md) · [Keyboard shortcuts](docs/manual/en/90-keys.md) · [Troubleshooting](docs/manual/en/80-faq.md) · [Project documentation](docs/README.md) · [Credits](docs/en/credits.md) · [History](docs/en/history.md)
