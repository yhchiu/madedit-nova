# Upgrade from MadEdit

[Documentation](../README.md) · [繁體中文](../zh-TW/upgrading.md)

Before upgrading, open the old editor and save any drafts you need. Close it and back up your settings and custom syntax files. MadEdit Nova keeps the `[MadEdit]` section. Open existing `.mad-project` files directly with **File → Open Project**.

## Installed edition

At startup, MadEdit Nova copies the previous settings file only if the new file is missing. It leaves the original intact and preserves any existing Nova settings.

| Platform | New settings file | Previous settings file |
| --- | --- | --- |
| Windows | `%LOCALAPPDATA%\madedit-nova\madedit-nova.cfg` | `MadEdit.cfg` beside `MadEditNova.exe`, then `%LOCALAPPDATA%\Programs\MadEdit\MadEdit.cfg` |
| Linux | `~/.madedit-nova/madedit-nova.cfg` | `~/.madedit/madedit.cfg` |
| macOS | `~/Library/Application Support/madedit-nova/madedit-nova.cfg` | `~/Library/Application Support/MadEdit/MadEdit.cfg` |

## Portable edition

Extract the entire archive to a writable folder. The editor detects the `madedit-nova.portable` marker beside the executable or inside `MadEdit Nova.app/Contents/Resources` on macOS. Settings live in `data/madedit-nova/madedit-nova.cfg` beside the executable or the `.app`. Move the `data` folder with the application.

Portable copies never import the installed profile from the host. On Windows, a portable copy with no new settings file imports an old `MadEdit.cfg` beside the executable. To reuse previous Linux or macOS settings, create `data/madedit-nova` and copy the old file into it as `madedit-nova.cfg` before first launch.

## Custom syntax and drafts

Copy custom syntax files into `syntax` under the new settings directory. The editor rebuilds the `FontWidth.dat` cache. Re-enable File Explorer integration in Nova if you use it.

Old `session` and `recovery` drafts stay in place. Look under `%LOCALAPPDATA%\MadEdit` on Windows or beside the previous settings file on Linux and macOS. Verify that you have saved your work before retiring the old copy. See [settings and recovery](../manual/en/60-settings.md).
