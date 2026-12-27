# File comparison, Git and reverting changes

## Compare separate files

In File → Diff Files... choose a tab or disk file independently for each side. Alternatively select two files in the Side Bar and compare from the context menu. Open files use current editor contents. The read-only result shows encodings, line numbers and changed line endings. F7 and Shift+F7 step between changes. On a line choose Go to Left or Go to Right to visit the source. Navigate Back returns. Use Recompare after a source changes and Esc to close.

## Read repository status

With Git on PATH, File → Git Status enables background checks about every three seconds. Refresh Git Status checks immediately. The status bar shows branch or detached commit, changed path count and active file state. For tracked files the two positions represent index and working tree. A dot means unchanged. A tab star still represents unsaved edits.

The Side Bar uses A for added, M modified, D deleted, ? untracked, i ignored and ! conflicting. Deleted paths are for reference. Renames count as a deletion and an addition. Totals omit ignored paths and submodule changes. Background checks disable external clean and process filters, so terminal results can differ.

## Compare versions of one document

In a named text tab use File → Compare Versions... Choose Disk, Git HEAD (commit), Git Index (staged) or Current Buffer independently on each side. Raw Git content uses the active encoding. Reading blobs needs Git with --no-lazy-fetch support. If a version is unavailable, check whether the file is tracked and the revision contains it. Jump to an available line in the current buffer. Comparing never saves or stages changes.

Under View → Change Tracking, enable Incremental Diff and choose Diff Against Disk (default), Diff Against Git HEAD or Diff Against Git Index. Enable View → Line Numbers and Markers → Display Line Number to see additions in green, edits in blue and deletion marks in red. Comparison includes line endings and skips the BOM. F8 and Shift+F8 step between changes. Alt+F8 previews the current block. Verify the baseline before Edit → Changes → Revert Change. MadEdit Nova checks the baseline again before applying. The edit is undoable in one step and leaves disk and staging area untouched.
