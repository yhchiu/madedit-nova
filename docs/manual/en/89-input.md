# Local keys, mouse and custom bindings

## Which window has focus?

| Focus | Keys and effect |
| --- | --- |
| Quick panel | Up/Down moves, Enter accepts, Esc cancels the preview. |
| Search field | Enter finds next, Ctrl+Enter selects all matches in eligible text. Down opens history. Esc hides the dialog. |
| Replace fields | Enter invokes Replace. Down opens the corresponding history. Esc closes the dialog. |
| Side Bar | Arrows move or open/close branches. Space previews, Enter opens, Menu or Shift+F10 opens the context menu, Esc returns to the editor. |
| Comparison viewer | F7 next, Shift+F7 previous, Esc close. In the editor F7 inserts the date and time. |
| Build Output | Enter or double-click follows a diagnostic. F8 belongs to incremental changes. |
| Snippet fields | Tab advances, Shift+Tab goes back, Esc stops field navigation. |
| Live suggestions | Up/Down selects, Enter or Tab accepts, Esc cancels. |
| Editor | Esc dismisses extra carets or fields before leaving focus or full screen. In Hex, Tab switches panes. With several text lines selected, Tab indents. |

Ctrl+wheel changes font size. Double-click a word to select it. Ctrl+click toggles an extra caret in text and Ctrl+drag adds a range. Configure selection copying, its Ctrl requirement and middle-button paste under Options → Input and clipboard. On systems with a primary selection, middle-click can paste different text from Ctrl+V.

## Change one key

Use Tools → Options → Keys. Expand Menu or Editor, select the action and check Assigned Keys. Press the combination in New Key. Check its existing assignment before Add Key. Select an assigned key for Delete Key or Show the Key in Menu. Confirm with OK. The Command Palette reflects current bindings. Desktop hotkeys and input methods may intercept combinations such as Ctrl+Space and Ctrl+Shift+U.

The [reference](90-keys.md) lists factory keys. Tools → Sublime Navigation Shortcuts previews the affected commands. Turn it off before diagnosing a conflict. Reset all keys to default takes effect on restart and also clears context rules when settings are saved.

## Add a conditional shortcut

In Tools → Context Shortcuts put one rule on each line. Use Insert command ID for the last field. For example, use this pair to give the same sequence different meanings.

```
text | Ctrl-K Ctrl-D | menuDuplicateLines
hex | Ctrl-K Ctrl-D | menuTextMode
```

Use any alone or combine conditions with commas. All must match. Pick at most one mode (text, column, hex). Add selection, split, project or syntax=Python for a selection, split tab, file in the project or exact syntax title. Use one or two Ctrl or Ctrl-Shift strokes with A–Z or 0–9. Reserve Ctrl-Shift-U for input methods. Only the second stroke can reuse a normal binding. A single stroke cannot also start a sequence in an overlapping context.

Esc, focus loss or 1.5 seconds cancels the prefix. Unmatched second keys resume ordinary handling. Regular keys win later conflicts. Reopen the dialog to identify the line. Clear all lines and confirm to disable. Up to 256 rules and 65,536 characters are stored locally.
