# Upgrade from MadEdit or MadEdit Nova

[Documentation](../README.md) · [繁體中文](../zh-TW/upgrading.md)

Before upgrading, save any drafts you need, close all instances and back up your profile. Keep the backup until you have checked your settings, syntax and restored tabs. The configuration format and `[MadEdit]` section are unchanged. Open existing `.mad-project` files with **File → Open Project**.

## Installed edition

On startup the editor copies the first available old settings file only if the new file is missing. It leaves the originals intact.

| Platform | Settings file (default) | Previous files in search order |
| --- | --- | --- |
| Linux | `~/.config/madedit-nova/madedit-nova.cfg` | `~/.madedit-nova/madedit-nova.cfg`, then `~/.madedit/madedit.cfg` |
| Windows | `%LOCALAPPDATA%\madedit-nova\madedit-nova.cfg` | `MadEdit.cfg` beside `MadEditNova.exe`, then `%LOCALAPPDATA%\Programs\MadEdit\MadEdit.cfg` |
| macOS | `~/Library/Application Support/madedit-nova/madedit-nova.cfg` | `~/Library/Application Support/MadEdit/MadEdit.cfg` |

On Windows and macOS, `syntax/`, `session/` and `recovery/` stay next to the settings file. Windows keeps everything in Local AppData, including the new `cache\` subfolder. macOS uses `~/Library/Caches/<Bundle ID>/` for the cache.

### Linux directories

The installed edition follows the [XDG Base Directory Specification](https://specifications.freedesktop.org/basedir/latest/). Use absolute paths for the base directories. Unset, empty or relative values use the defaults below.

| Base variable | Default location | Contents |
| --- | --- | --- |
| `XDG_CONFIG_HOME` | `~/.config/madedit-nova/` | `madedit-nova.cfg` |
| `XDG_DATA_HOME` | `~/.local/share/madedit-nova/` | Custom definitions in `syntax/` |
| `XDG_STATE_HOME` | `~/.local/state/madedit-nova/` | Hot Exit in `session/`, crash recovery in `recovery/` |
| `XDG_CACHE_HOME` | `~/.cache/madedit-nova/` | Rebuildable font width cache |
| `XDG_RUNTIME_DIR` | `$XDG_RUNTIME_DIR/madedit-nova/` | Locks and single-instance socket |

If the runtime directory is missing, unsafe or too long for the socket, the editor warns and tries a private `/tmp/madedit-nova-<uid>/` owned by the current user with permissions `0700`.

System defaults are read-only. The first readable `madedit-nova/madedit-nova.cfg` under `XDG_CONFIG_DIRS` (default `/etc/xdg`) supplies missing settings. `XDG_DATA_DIRS` (default `/usr/local/share:/usr/share`) supplies additional syntax and translations under `madedit-nova/`. Both lists use colons and skip relative entries.

## Custom syntax and drafts

- The editor imports missing `.syn`, `.sch`, `.att` and `.list` files from the old `syntax/` folders in the order above. On Windows the current package supplies bundled definitions. Custom attributes can still be imported.
- The editor takes `session/tabs.bin` and completed `recovery/draft-*.bin` files together from the first old profile with drafts. On Windows the old draft folder is `%LOCALAPPDATA%\MadEdit\`. If the new profile already has a session or recovery drafts, it keeps that set intact. Check other old folders separately for additional drafts.
- Keep the hidden `.syntax-imported` and `.drafts-imported` markers when backing up data and state. They prevent already imported items from reappearing after you remove them. Drafts are unencrypted. Keep backups private. The editor rebuilds its font width cache.

## Portable edition

Extract the complete archive to a writable folder. The editor detects `madedit-nova.portable` beside the executable or in `MadEdit Nova.app/Contents/Resources` on macOS. Move the entire `data` folder with the executable or the `.app`. Subfolders are created as needed.

```text
data/madedit-nova/
├── madedit-nova.cfg
├── syntax/
├── session/
├── recovery/
└── cache/
```

Portable copies never import the host's installed profile. On Windows they can import a previous `MadEdit.cfg` and custom syntax beside the executable. To reuse old Linux or macOS settings, copy the file to `data/madedit-nova/madedit-nova.cfg` before the first launch.

See [settings and recovery](../manual/en/60-settings.md). If you used File Explorer integration, re-enable it in Nova.
