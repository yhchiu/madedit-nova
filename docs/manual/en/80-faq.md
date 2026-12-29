# Troubleshooting by symptom

## F1 opens something else or nothing happens

Try Help → User Manual. If it works, inspect F1 under Options → Keys. If the manual is missing, restore the entire help folder from the same package. Open help/en/index.html or help/zh-TW/index.html directly in a browser. If that works but launching fails, check the desktop association for HTML and, on Linux, xdg-open. A successful handoff cannot guarantee that the associated application renders HTML. Restore manual.css, images and examples together if the layout or links break.

## Wrong language, missing colors or unreadable characters

Change the interface language under General and restart. Check the locale folder. Some labels remain in English. For missing colors, check the [tab, language and global highlighting levels](75-performance.md), then check syntax files and select Syntax Type manually. For empty boxes try a font covering the script. For incorrect characters stop editing and check the original bytes and [source encoding](25-format.md). If a conversion lost information, undo before closing or return to a backup.

## Save fails or settings disappear

Keep the tab open. Try Save As... in a writable local directory with free space and verify the new copy. Check read-only state, parent directory, permissions and space for temporary data. For preferences check the session-only option to skip saving, write access to the [settings folder](60-settings.md) for this edition and higher layers in Editing Settings. A document override expires with its tab.

## A draft is unavailable or keeps returning

Save visible drafts to separate files first. A changed disk file can produce a Recovered tab. Compare both before replacing anything. If another instance owns the draft directory, close it normally after saving. Check disk space, ownership and private access. A damaged or unsupported session can disable Hot Exit for the run. A draft that could not be removed may return.

After closing all instances, privately back up the affected session or recovery directory intact before moving it aside. Keep the backup for recovery with the matching release. Never post it with a bug report. Review [restore options](60-settings.md) before expecting automatic recovery. Hot Exit covers normal exit. Periodic recovery can miss recent edits.

## Missing matches, stale symbols or disabled actions

Check focus, read-only status, mode, selection and active syntax. Press Esc to leave multi-selection or preview. Check case, whole words, regex, hex and selection limits. Wait for the workspace scan, refresh after external changes and rerun the search. Inspect exclusions, file filters and [size limits](75-performance.md). For an unsupported language use text search. For Ctrl+P or Ctrl+W conflicts check [keyboard overrides](90-keys.md).

## No Git baseline, build or command output

- Check Git on PATH, repository membership and a tracked revision. If blob reading fails try Disk first. Disk compares against saved bytes even when Git is unavailable.
- Open a named project and refresh after changing its build sections. Check the target root, working directory, saved file and actual executable. Test the [sample project](70-examples.md). F8 moves through changes. Use Next Build Error for diagnostics.
- For external commands check the Performance switch and command name, select one small text range and inspect the confirmation. Try NewDocument and keep the selection still. Check exit status, timeout, output encoding and whether the program only writes to standard error.

## Report a reproducible problem

Record the version from About, operating system, mode, encoding, approximate size, settings changed, steps, expected and observed behavior. Reproduce on invented text in a separate profile if possible. Share only sanitized details. Remove personal paths, filenames and project contents from screenshots.
