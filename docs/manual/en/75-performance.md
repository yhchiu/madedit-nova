# Performance and large files

## Start with a workload

Choose Tools → Options → Performance and confirm with OK. To diagnose a slowdown, note your current settings, choose Lightweight and repeat the same edit in a copy. Enable one feature at a time. An individual change selects Custom.

| Preset | What runs |
| --- | --- |
| Lightweight | New profiles use Basic highlighting. The optional checkboxes are off. Folder opening scans once. Manual completion, folding, plain minimap and Hot Exit are independent. |
| Standard | Uses Full highlighting and adds workspace watching and background project symbol indexing. Useful for frequent navigation. |
| Developer | Also enables live and cross-file completion, automatic folding analysis, Git status and incremental diff. |
| Custom | Starts with current selections. Enable only what you need. |

No preset enables periodic recovery, syntax-colored minimap or external commands. Recheck these after changing presets. Upgrades can retain earlier choices. Disable watching for slow storage, exclude generated directories and narrow workspace roots before expanding file limits. Turning off background indexing still permits manual project queries. To reduce typing pauses, disable automatic folding, live suggestions and incremental comparison individually. Hide the minimap to release cached colors.

## Change syntax highlighting

For a quick check, choose View → Syntax highlighting for this tab → Basic or Off and repeat the slow edit. This affects both views of the same document. Choose Use language or global setting to reset it. Closing the tab also clears this choice.

To save a preference, open Tools → Options → Performance. Set Syntax highlighting for all languages. Under Highlighting by language, select a language and choose its level or Use global setting. Click OK. A tab choice takes priority over a language choice, which takes priority over the global level. Changing the preset keeps language and tab choices.

| Level | What you see |
| --- | --- |
| Full | Definition rules plus advanced scanning for Rust, Go, JSX, TSX, Vue, Svelte and Markdown, including supported embedded languages. |
| Basic | Definition rules, including keywords, comments and strings where available. Markdown keeps headings and fences. Vue and Svelte use outer rules. Other languages generally look the same as Full. |
| Off | Plain text colors in the editor and minimap. The selected language still controls editing preferences, comment commands, snippets and brace navigation. |

Older profiles keep Full. If the previous preset was Lightweight, the resulting combination appears as Custom. Select Lightweight to adopt Basic. Changing levels rescans affected open text tabs and can take time for large files. The editor keeps your text and undo history. File size alone does not change this setting.

## Three different size decisions

In Files and encoding enter byte counts without grouping commas. Check the actual values in your profile. The defaults below are decimal bytes.

- MaxSizeToLoad defaults to 20,000,000. At or below it, loading all bytes into memory also needs reported free memory greater than twice the file size plus 15 MiB. Otherwise the editor can read file blocks from disk. Keep the original file available and unchanged while editing.
- MaxTextFileSize defaults to 10,000,000. At or above this size opening goes to Hex, even for text. Smaller files may also be detected as binary. Switching to text or column can require substantial time and memory.
- Automatic text features pause at the smaller of the two thresholds, including equality. A zero limit disables eligible automatic text work. Hex and binary content also suspend it. Returning to eligible text resumes selected features. Workspace monitoring and Git status are separate.

For example, a 12,000,000 byte log opens in Hex with default settings even if it fits in memory. To view it as text, first inspect a smaller extract. Raise the text limit only if necessary and reopen the copy. An individual feature can still have a lower ceiling.

## Practical limits

| Work | Upper bounds and response |
| --- | --- |
| Folder and Git | All roots share 25,000 files or 16 MiB scan budget. Git status accepts 25,000 entries and 4 MiB output. Exclude unnecessary trees or open a smaller root. |
| Workspace search | Up to 4 MiB per file below configured thresholds, 10,000 hits or 16 MiB of results. Narrow filters before retrying. |
| Symbols and completion | Symbol input up to 4 MiB. Above 4 MiB or at the configured limit completion stays manual and local. |
| Folding | After 250 ms idle, analysis covers up to 1 MiB and 50,000 lines. Select a range to fold larger blocks manually. |
| Minimap | At most 64 rows colored per refresh. Lines over 512 bytes or files over 2 MiB use a plain overview. |
| Comparison | Up to 4 MiB and 100,000 lines per side. Decoded inputs share 16 MiB and alignment allows 2,000,000 trace entries. Viewer output is limited to 4 MiB or 50,000 lines. Compare extracts if a full result is unavailable. |

## Inspect and change large data safely

Work on a local copy with room for the original, the result and temporary data. With low free memory a save can need temporary space beside the file. The historical Hex design addresses about 32 GiB using 16 bytes per row. This is an upper design range, with practical limits from row counts, memory, disk and filesystem. Test on a copy well before approaching it.

Use Ctrl+Shift+G to jump to a known byte such as 0x100, then Find Hex String for a short pattern. Verify the offset and nearby bytes before overwriting a pair. Avoid whole-file sorting, blanket replacements, huge clipboard selections and forcing binary data into text. For long lines try No Wrap first. The maximum line length for wrapping defaults to 4,096 and changes after restart.

Save As... to a separate path, reopen and check size and the edited area. Keep a separate backup. [Recovery](60-settings.md) has smaller limits and cannot cover every large file.
