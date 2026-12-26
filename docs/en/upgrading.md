# Upgrade from MadEdit

[Documentation](../README.md) · [繁體中文](../zh-TW/upgrading.md)

Close the old editor and back up your settings, custom syntax files and drafts before starting MadEdit Nova. Keep the `[MadEdit]` section and existing filenames. Open `.mad-project` files directly with **File → Open Project**.

| Platform | Where MadEdit Nova reads settings |
| --- | --- |
| Linux | `~/.madedit/madedit.cfg` |
| macOS | `~/Library/Application Support/MadEdit/MadEdit.cfg` |
| Windows | `MadEdit.cfg` next to `MadEditNova.exe` |

Windows setup copies `%LOCALAPPDATA%\Programs\MadEdit\MadEdit.cfg` only when the new installation has no settings file. For a portable upgrade, copy your settings and custom syntax files with both editors closed. Re-enable File Explorer integration in Nova if you use it. The editor can rebuild `FontWidth.dat`.

Keep `syntax`, `locale` and `help` beside the portable executable or inside `MadEdit Nova.app/Contents/Resources`. Check your keyboard shortcuts and reopen a project before retiring the old copy. The [settings and recovery guide](../manual/en/60-settings.md) explains how to handle unsaved drafts.
