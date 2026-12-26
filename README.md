<img src="images/256x256/madedit-nova.png" width="96" height="96" alt="" align="right">

# MadEdit Nova

**Classic roots. Modern editing.**

MadEdit Nova is a cross-platform text and hex editor built on the original MadEdit. Switch between text, column and hex editing in the same file. Navigate a project by symbol, edit several matches at once and review changes against disk or Git.

[繁體中文使用手冊](docs/manual/zh-TW/00-start.md) · [English manual](docs/manual/en/00-start.md) · [Illustrated tour](docs/manual/en/05-tour.md) · [Build and release instructions](README.txt)

![Two views of the same Python file in MadEdit Nova](docs/manual/images/split.png)

## Get started

For a tagged release, choose the installer or portable archive for your system. Filenames begin with `MadEditNova-` followed by the version and platform. Extract the entire portable archive before launching.

| Platform | Installer | Portable launcher |
| --- | --- | --- |
| Linux x86-64 | Debian package `madedit-nova` | `MadEditNova/madedit-nova` |
| Windows x64 | Per-user setup | `MadEditNova\MadEditNova.exe` |
| macOS Apple Silicon or Intel | PKG for your architecture | `MadEdit Nova.app` |

Press **F1** for offline help or **Ctrl+Shift+P** to search for a command. The [sample project](docs/manual/en/70-examples.md) includes two folders and a short exercise.

## Upgrading from MadEdit

Close the previous editor and back up your settings and drafts first. MadEdit Nova keeps the existing profile locations and opens `.mad-project` files directly. On Windows, setup copies the previous default installation's `MadEdit.cfg` only when Nova has no settings file. For a portable copy, keep that file beside `MadEditNova.exe`.

See [settings and recovery](docs/manual/en/60-settings.md) or [設定與復原](docs/manual/zh-TW/60-settings.md) for details.

## License and origins

MadEdit Nova continues the original MadEdit project under the GNU General Public License. The [original credits and change history](README.txt) remain part of the source distribution.
