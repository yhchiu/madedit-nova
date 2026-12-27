# Options, preference layers and recovery

## Personal settings

Both editions use the `[MadEdit]` section. Keep the configuration, custom syntax and drafts together when backing up. The font width cache can be rebuilt.

| Installed edition | Default settings file | Cache |
| --- | --- | --- |
| Windows | `%LOCALAPPDATA%\madedit-nova\madedit-nova.cfg` | `%LOCALAPPDATA%\madedit-nova\cache\` |
| Linux | `~/.config/madedit-nova/madedit-nova.cfg` | `~/.cache/madedit-nova/` |
| macOS | `~/Library/Application Support/madedit-nova/madedit-nova.cfg` | `~/Library/Caches/example.madedit.MadEditNova/` |

Windows and macOS keep `syntax/`, `session/` and `recovery/` beside the settings file. On Linux, the installed edition uses these additional locations.

| Purpose | Default location |
| --- | --- |
| Custom syntax | `~/.local/share/madedit-nova/syntax/` |
| Hot Exit | `~/.local/state/madedit-nova/session/` |
| Crash recovery | `~/.local/state/madedit-nova/recovery/` |
| Locks and socket | `$XDG_RUNTIME_DIR/madedit-nova/` |

To change the Linux base directories, set `XDG_CONFIG_HOME`, `XDG_DATA_HOME`, `XDG_STATE_HOME` or `XDG_CACHE_HOME` to absolute paths before launch. The editor adds `madedit-nova/` to each path. If the runtime directory is unavailable, it tries a private temporary directory.

Portable archives include a `madedit-nova.portable` marker beside the executable or in `MadEdit Nova.app/Contents/Resources` on macOS. The editor stores `data/madedit-nova/madedit-nova.cfg` beside the executable or the app, with `syntax/`, `session/`, `recovery/` and `cache/` next to that file. Move the whole `data` folder with the editor. Portable copies leave the installed profile alone.

Before upgrading, save drafts, close the editor and back up the old folders. On Linux the installed edition checks `~/.madedit-nova/` before `~/.madedit/`. It copies missing settings and syntax files, leaving originals intact. A session and its recovery drafts are imported together from one old folder only if the new profile has neither.

Close the program and back up before editing settings by hand. If using MadEdit Nova itself, choose the session-only option under General to skip saving settings at exit. This also skips Hot Exit and periodic recovery for this run.

## Find and apply a setting

Open Tools → Options and press Ctrl+F. Search by label or key, such as `AutoIndent` or `TrimTrailingSpacesOnSave`. Use the arrow keys to preview results and Enter to focus a setting. Clear the search to see all categories again. From the editor, press Ctrl+Shift+P and choose an Options › result to open the setting without changing it.

Apply saves the changes and keeps Options open. OK saves and closes it. Buttons under Apply changes and open save the pending changes before opening a separate dialog.

| Category | What to change |
| --- | --- |
| General | Interface language, single instance and whether to save settings on exit |
| [Appearance and display](50-display.md) | Theme, side bar, minimap, View menu scope and tab overrides |
| [Edit](20-edit.md) | Tab and indent widths, spaces for tabs, auto indent, character pairs, trimming on save, wrap column and maximum line length before wrapping (restart required) |
| Input and clipboard | Mouse copying, middle-button paste and date format, such as %Y-%m-%d %H:%M:%S. If Ctrl+Z only moves the caret, check movement recording here. |
| Files and encoding | File size limits and default encoding |
| Session and recovery | Reopening files, restoring the caret, Hot Exit and periodic recovery |
| Workspace and Git | Folder watching, Git status, incremental diff and comparison base |
| Fonts and tools | Font and syntax dialogs, external commands and file associations on Windows |
| [Performance](75-performance.md) | Presets and optional features. Changing a shared switch in either category updates both and selects Custom. |
| [Print](10-files.md) | Colors, line numbers, headers and footers |
| [Keys](89-input.md) | Command shortcuts, navigation and context shortcuts |

On Windows, Tools → File Type Associations... lets you add a predefined file type or use Add Custom File Type for an extension. Remove drops an association. Confirm with OK. System permissions and default application policies can affect results.

## Closing with unsaved settings

When you choose Cancel, use Esc to close the dialog or click the window close button, the editor asks what to do with unsaved changes. If you only searched, browsed categories or restored every setting to its original value, the dialog closes without a prompt.

- Continue editing is the default. Press Enter or Esc to return to the dialog with your edits intact.
- Save changes checks the input and asks for confirmation if any changes need review.
- Discard changes drops only edits made since the last successful Apply. You can leave even if a number field is incomplete.

Editing Settings, Context Shortcuts, Configure External Commands, Syntax Highlighting Settings and Windows File Type Associations also check for unsaved edits. Discarding color changes restores the live preview. Any scheme files you saved or deleted stay that way.

## Confirm changes

Confirm changes defaults to Cancel. Press Enter or Esc to return to the pending edits. To discard them, close the settings dialog and choose Discard changes.

- The editor asks before resetting defaults or a layer, removing overrides, promoting tab settings to defaults, replacing a custom performance profile, or deleting or reassigning a shortcut.
- Apply, OK and Apply changes and open show a single review of sensitive changes. These include writing a shared project, expanding automatic trimming, changing draft storage, resetting all keys and enabling external commands. Cancelling the review prevents writes and stops the requested tool from opening.
- Overwriting or deleting a saved color scheme changes the file immediately. Cancelling syntax settings later cannot undo it. Replacing existing context shortcuts or external command definitions and changing Windows file associations also require confirmation.

## Trim trailing spaces on save

In Tools → Options → Edit, check Trim trailing spaces on save, choose a scope and press OK. The option is off by default. Confirm when enabling it or expanding its scope. Subsequent saves run automatically.

- Modified lines only tracks edits from the moment you enable it. Tracking starts over after each successful save. Edits made before enabling the option are excluded.
- Whole document also removes trailing spaces and tabs from untouched lines. For a one-time cleanup, use Edit → Advanced → Trim Trailing Spaces.

Save, Save As and Save All apply this setting before writing a text file. Read-only files, binary files and Hex Mode are skipped. You can undo the cleanup in one step per document. To save the restored spaces, disable trimming first.

Markdown can use two trailing spaces for a line break. To keep them, open a Markdown file, choose Tools → Editing Settings... → Language (Markdown) and set Trim trailing spaces on save to Off. If a project overrides that choice, turn it off at the Document layer.

## Trace an effective setting

Options → Edit shows personal defaults. When a language, project or document overrides a value, the page also lists its effective value and source. Reset editing defaults removes only the six user overrides below. It leaves wrap settings and other layers intact.

Choose Editing Settings... on that page to change layers. OK in the inner dialog or Keep changes in its close prompt returns your edits to Options. Use Apply or OK in Options to save them. The direct Tools → Editing Settings... command saves on OK. Both paths show effective values and sources for the current tab. Later layers take precedence in the order Default → User → Language → Project → Document. The settings are TabColumns and IndentColumns (1 to 80), InsertSpacesInsteadOfTab, AutoIndent and AutoCompletePair (true, false, 1 or 0) and TrimTrailingSpacesOnSave (0 for off, 1 for modified lines only, 2 for the whole document).

Choose a layer and change a value. Inherit removes one override and Reset this layer clears all overrides at that layer. Confirm with OK and verify the source. Language follows the syntax title. Document expires when its tab closes. Project applies to files under named project roots. Editing it writes [Settings] in the shared .mad-project. Refresh Folder first if someone changed the project.

## Two independent ways to recover work

Session and recovery → Hot Exit starts off. Enable it to keep unsaved edits and unnamed drafts on normal exit. Reload files previously open on startup controls clean named files separately. Closing one modified tab still prompts. A batch holds up to 1,024 tabs and 64 MiB, also subject to text and memory limits. Disk-backed modifications or failure to verify a snapshot bring back normal save prompts.

Session and recovery → Periodic crash recovery starts off. About two seconds after editing stops, MadEdit Nova writes and verifies drafts of changed text, one per document across all views. An unexpected stop can lose the last few seconds. Limits are 4 MiB each, 64 MiB total and 1,024 drafts. Hex, binary, disk-backed data and smaller user limits restrict recovery. Turning it off stops further writes and retains completed drafts. Saving or explicitly discarding removes the corresponding draft.

Hot Exit and periodic recovery store unencrypted files in the `session/` and `recovery/` directories listed above, respectively. Keep these directories private. If the disk file changed or disappeared, save the recovered copy separately before comparing. Unreadable data is preserved. Exit and make a private backup before moving an affected directory aside.
