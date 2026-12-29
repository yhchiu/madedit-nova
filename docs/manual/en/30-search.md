# Search, replace and navigate

## Search one document

Press Ctrl+F and type a query to see highlights and match position. Choose Case Sensitive, Whole Word Only or Use Regular Expressions. The regex engine is Boost.Xpressive. Try `item([0-9]+)` on item12 and replace with `part$1` to keep the number. Check Count first. F3 searches forward and Ctrl+F3 backward. Move Focus to Editor Window returns control to the document.

To change only part of a file, select it before enabling Search In Selection. Check From and To. Ctrl+H opens Replace. Verify with Find Next before using Replace or Replace All. For raw bytes choose Find Hex String, enter BE 00 3A or BE003A and use hexadecimal pairs in the replacement too. Test on a copy.

In writable text Ctrl+Enter (Find All) turns results into selections. Adjacent matches stay separate and zero-length matches become carets. The current match or the first one becomes primary. Type and use Ctrl+Z once to reverse the batch. Use Find Next for browsing. Wait for fresh results after changing text or query.

## Search across files

Open Find/Replace in Files with Ctrl+Shift+F. Choose a source and start with Find. List the First Found Item Only shows one result per file. Ctrl+Shift+R toggles results. Double-click to navigate. Repeat the search after any source changes.

| Source | Behavior and precautions |
| --- | --- |
| Opened Files in Editor | Searches open buffers. Choose Enable Replace to change them, then inspect tabs before saving. |
| Selected Directory | Choose a folder, Include Subdirectories if needed, File Filters (such as *.cpp;*.h), Exclude Filters and encoding. Replacement writes unopened files directly to disk. Back up first. Cancel cannot roll back earlier writes. |
| Current workspace (search only) | Wait for the file list. All roots share workspace exclusions, filename filters and directory exclusions. Open buffers take precedence. Other files use automatic detection or the specified encoding. Cancel clears partial results. |

Workspace text search skips binary files and Hex views. Switch to Hex search for bytes. Both skip oversized files. Check the status bar for skips and limits.

## Jump and return

- Ctrl+G takes a line number starting at 1. Ctrl+Shift+G takes a byte offset starting at 0. Both accept a 0x prefix. Ctrl+[ and Ctrl+] go to left and right braces defined by the syntax. Add Shift to extend selection.
- Search → Goto Anything... fuzzy-matches tabs, recent files and workspace paths. Try `:42`, `main.cpp:42`, `#total` for in-file text or `@calculate` for symbols in this document. Preview with the arrows, Esc to cancel and Enter to go. Ctrl+P prints by default and opens this panel with the Sublime option enabled.
- Navigate Back and Navigate Forward revisit confirmed locations. Toggle Bookmark marks or unmarks a line. Next Bookmark and Previous Bookmark cycle through them. Clear Bookmarks clears this document. F2 is unassigned by default.
- Use Goto Symbol in Project... for project symbols. Press F12 on an identifier for definitions or Shift+F12 for references. Inspect multiple candidates in the panel. Cancel Symbol Indexing stops indexing. With background indexing off, manual queries can still build an index that is released when the panel closes.

Symbol navigation covers C/C++, Python, JavaScript, TypeScript, JSX and TSX. The four script types can refer to one another. Matching uses ASCII identifiers and lexical rules. Check imports, dynamic types, interpolated strings and complex expressions with a text search as well.
