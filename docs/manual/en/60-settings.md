# Options, preference layers and recovery

## Personal settings

The installed and portable editions keep separate settings. Both use the [MadEdit] section.

| Installed edition | Settings file |
| --- | --- |
| Windows | `%LOCALAPPDATA%\madedit-nova\madedit-nova.cfg` |
| Linux | `~/.madedit-nova/madedit-nova.cfg` |
| macOS | `~/Library/Application Support/madedit-nova/madedit-nova.cfg` |

Portable archives include a `madedit-nova.portable` marker beside the executable or in the app’s Contents/Resources folder on macOS. The editor creates `data/madedit-nova/madedit-nova.cfg` beside the executable or the .app. Move the data folder with the editor and keep it private.

Before upgrading, save any drafts in the old editor, close it and back up your settings. If the new file is missing, the installed edition copies the old settings. The portable edition only imports a previous MadEdit.cfg beside the Windows executable. Old drafts stay in their original location.

Confirm Tools → Options with OK. FontWidth.dat caches character widths. Close the program and back up before editing settings by hand. If using MadEdit Nova itself, choose the session-only option under General to skip saving settings at exit. This also skips Hot Exit and periodic recovery for this run.

- General controls language, single instance, recording caret movements in undo history, file size limits, default encoding, reopening files, Hot Exit and caret restoration. If Ctrl+Z only moves the caret, check movement recording.
- Edit controls maximum line length before wrapping (restart required), wrap column, tab and indent widths, spaces for tabs, automatic indentation, character pairs, mouse copying and middle-button paste. Insert date codes from the menu, for example %Y-%m-%d %H:%M:%S. You can request English names.
- See [printing](10-files.md) for Print and [personal shortcuts](89-input.md) for Keys. Performance starts in Lightweight with optional work off. Python plugins stores a preference only. This release has no plugin runtime.
- On Windows choose Tools → File Type Associations... Add a predefined file type or use Add Custom File Type for an extension. Remove drops an association. Confirm with OK. System permissions and default application policies can affect results.

## Trace an effective setting

Tools → Editing Settings... shows effective values and sources for the current tab. Later layers take precedence in the order Default → User → Language → Project → Document. The five settings are TabColumns and IndentColumns (1 to 80), InsertSpacesInsteadOfTab, AutoIndent and AutoCompletePair (true, false, 1 or 0).

Choose a layer and change a value. Inherit removes one override and Reset this layer clears all five at that layer. Confirm with OK and verify the source. Language follows the syntax title. Document expires when its tab closes. Project applies to files under named project roots. Editing it writes [Settings] in the shared .mad-project. Refresh Folder first if someone changed the project. View → Tab Column normally changes the user setting. With a higher override it changes just this tab.

## Two independent ways to recover work

General → Hot Exit starts off. Enable it to keep unsaved edits and unnamed drafts on normal exit. Reload files previously open on startup controls clean named files separately. Closing one modified tab still prompts. A batch holds up to 1,024 tabs and 64 MiB, also subject to text and memory limits. Disk-backed modifications or failure to verify a snapshot bring back normal save prompts.

Performance → Periodic crash recovery starts off. About two seconds after editing stops, MadEdit Nova writes and verifies drafts of changed text, one per document across all views. An unexpected stop can lose the last few seconds. Limits are 4 MiB each, 64 MiB total and 1,024 drafts. Hex, binary, disk-backed data and smaller user limits restrict recovery. Turning it off stops further writes and retains completed drafts. Saving or explicitly discarding removes the corresponding draft.

Hot Exit and periodic recovery store unencrypted files in the session and recovery subfolders of the current settings directory, respectively. Keep these directories private. If the disk file changed or disappeared, save the recovered copy separately before comparing. Unreadable data is preserved. Exit and make a private backup before moving an affected directory aside.
