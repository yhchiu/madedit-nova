# Folders, projects and the Side Bar

## Start with one folder

Choose a root in File → Open Folder... View → Appearance → Side Bar shows or hides the list. Focus Side Bar brings focus to the tree. Use arrows to expand and collapse, Space to preview the first 50 lines read-only (up to 256 characters per line), Enter to open and Esc to return. You can also type part of a relative path in Goto Anything.

Opening scans once by default. File → Refresh Folder rereads immediately. Watch Workspace compares paths, sizes and modification times every two seconds in the background. Refresh manually if a tool preserves size and time. Open tabs keep edits. Scans skip links. The WorkspaceExclude value under [MadEdit] in personal settings takes semicolon-separated name patterns. Defaults exclude .git, .svn, .hg and node_modules.

## Share multiple folders

File → Save Project As... stores the folder list in a UTF-8 .mad-project file. Use Add Folder to Project... and save the expanded definition when prompted. Load it with Open Project... After editing and saving the definition use Refresh Folder. Saving under another name rebases paths and preserves other sections. Opening a project never starts a build.

```
[Folders]
app=src
checks=tests
[Project]
Exclude=generated;*.tmp
```

Assign each folder a unique label. Use absolute paths or paths relative to the definition. Limits are 64 roots and 256 KiB per definition. The list and index identify files by label and path. The innermost root owns overlapping files. Missing roots remain listed. If all are unavailable the current workspace stays open. Refresh when paths return.

Ctrl+Alt+P (Switch Workspace...) selects among the last 12 entries, keeping tabs and edits. The local profile remembers sidebar visibility, the active tab if still open and layout. Keep drafts and personal settings private. See [search](30-search.md) for cross-root queries and [preferences](60-settings.md) for precedence.
