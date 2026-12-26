# Files, tabs and printing

## Open a file and inspect its status

File → New File (Ctrl+N) starts an unnamed tab. Open File... loads an existing file. Recent Files recalls previous paths. Opening a folder gives you a list to browse. Toolbar buttons give quick access to opening, saving and searching. Right-click the editor for the Edit menu.

In text mode the status bar shows the line number, total lines, wrapped subrow and column. CharPos reports byte position and file size. SelSize reports selection size. A single Chinese character can span several UTF-8 bytes, so a column number can differ from a byte offset. Check encoding, read-only and insert or overwrite indicators on the right.

Window → Toggle Window (Ctrl+Tab) returns to the previously active tab. F5 and F6 step through previous and next windows. Use [groups and views](50-display.md) to keep two locations visible.

## When files change on disk

- Ctrl+S saves the current file and Ctrl+Shift+S saves all. Choose paths for unnamed files. Save As... writes under a new name. Check encoding, line endings and destination before saving.
- If another program changes a file, save any edits you need under a separate name. File → Reload File (Ctrl+R) rereads the disk copy. To inspect changes first, use Compare Versions... with Current Buffer and Disk.
- Ctrl+F4 closes a file. Close All closes all tabs. Exit quits the program. Review modified tabs before choosing save, discard or cancel. A normal exit also supports [session restore](60-settings.md).

## Paper, headers and page numbers

Choose paper, orientation and margins in File → Page Setup... Under Tools → Options → Print select syntax colors, line numbers, line endings, tabs and spaces. In Hex mode you can print an offset header on no pages, the first page or every page. Enable the header or footer and fill its left, center and right fields.

Use %f for filename, %p for path, %n for current page, %s for total pages, %d for date and %t for time. Try %n/%s at top right. Check for private paths before sharing. Inspect wrapping and pagination in File → Print Preview... and select a printer with Print... (Ctrl+P by default).
