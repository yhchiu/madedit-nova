# Display, views and tab groups

## Reading preferences

Use View → Font Name, Font Size or Set Font... to choose type and size. Ctrl+Alt+F toggles Fixed Width Mode. The Line Spacing menu offers presets from 100% to 250%. Options accepts 100% to 500%.

Under View → Line Numbers and Markers, Display Line Number, Show End Of Line, Show Tab Char and Show Space Char are off by default. Mark Active Line highlights the current line. Mark Brace Pair highlights matching braces.

## Choose which tabs change

Open View → Appearance → Display settings... or Tools → Options → Appearance and display. View menu scope controls line numbers and markers, fixed width, wrapping and line spacing.

- User defaults is the initial scope. Changing a setting in View updates the current tab and the default, including other open tabs that inherit it.
- Document (this tab only) keeps the change in this tab until it closes. Select Inherit beside a setting to follow its default again. Use this tab as default copies the tab overrides to user defaults and clears those overrides.
- View → Tab Column shows its target. It changes this tab only when the scope is Document or a language, project or document already overrides the width. Otherwise it changes the user default. See [editing layers](60-settings.md).

Theme, Side Bar and Minimap apply across tabs regardless of this scope.

## Theme and minimap

View → Appearance groups the themes, Side Bar and Minimap. Dark Theme changes the editor, tabs, sidebar, results and panels. Some native controls follow the desktop. High Contrast Theme uses brighter syntax colors on black. Turn high contrast off to return to the previous palette. Saved syntax schemes and print colors stay independent.

Minimap shows text and column views. Click to center, drag the shaded viewport or scroll with the wheel. This preserves the caret and selection. It follows wraps and folds, shows a slice of long documents and pauses in Hex. Enable syntax colors separately under Performance.

## Two positions in one file

Under View → Views and Tab Groups, Split View (Ctrl+Alt+2) opens two views in a text tab. Ctrl+Alt+0 (Focus Other View) changes focus. Carets, selections and scrolling are independent. Text, undo, redo, bookmarks, folding, changes and saving are shared.

Use Add View for up to four columns. Close View removes the current column, following normal file closing rules for the last one. Ctrl+Alt+1 (Single View) keeps the active column. Switching to Column or Hex also ends the split.

## Different files side by side

Open two tabs and choose Move Tab to New Group on Right or Move Tab to New Group Below under View → Views and Tab Groups. Drag tabs between groups and use Merge Tab Groups to reunite them. Layouts remember up to 16 groups and 1,024 tabs including active column, carets and scrolling. Project reopening and session restore apply layouts to matching open tabs. Layouts alone never open files or store selections.

## Full screen and focus

F11 (Full Screen) retains panels and toolbars. Shift+F11 (Distraction Free Mode) hides menus, toolbars, tabs, sidebar, status bar, results and minimap. A single view is centered on wide screens while split views retain full width. Ctrl+Shift+P still opens the palette. Press the same key again or Esc in the editor to return. Showing search results also ends distraction-free editing.
