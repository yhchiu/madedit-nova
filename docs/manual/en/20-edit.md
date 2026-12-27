# Text, column and hexadecimal editing

## Choose a mode

- Alt+1 (Text Mode) edits a continuous stream. Insert toggles insertion and overwrite. Hold Shift with arrow keys to extend a selection. Ctrl+A selects all. Ctrl+X, Ctrl+C and Ctrl+V cut, copy and paste. Backspace deletes to the left. Delete removes selected text or the next character. Ctrl+Z undoes and Ctrl+Shift+Z redoes.
- Alt+2 (Column Mode) edits rectangular blocks. Try three lines starting with two-letter codes. Drag from the left edge of the first code to the right edge of the third. Check that only the two columns are highlighted, then type or paste multiple lines. Turn off wrapping and check tab width first. Alt+1 returns to regular text.
- Alt+3 (Hex Mode) inspects bytes by offset. Tab switches between the hexadecimal and text areas. In a copy starting with ABC, type 48 at offset 0 in the hex area. Switch back to text to see HBC. Select bytes before using Delete in Hex. Deleting or pasting a different length shifts subsequent offsets. Save a separate copy and verify it.

Choose Edit → Advanced → Copy As Hex String to copy the selection as continuous digits or Copy As Hex String with Space for separated pairs. See [search](30-search.md) to locate bytes.

## Edit multiple occurrences

Find these commands under Edit → Multiple Selections. In writable text press Ctrl+D to select a word and repeat to add the next exact match. Ctrl+Alt+J skips an occurrence. Remove Primary Selection drops the active range. Split Selection into Lines makes one range per logical line without the line endings. Ctrl+click toggles a caret and Ctrl+drag adds a range.

Type, paste, Backspace or Delete across all locations. Undo and redo restore text and selections as a batch. A character that cannot be encoded prevents the whole edit. Esc keeps the primary caret and makes commands requiring one continuous range available again.

## Lines, indentation and comments

Edit → Line Operations → Cut Line (Ctrl+Shift+L) cuts whole lines. Delete Line (Ctrl+L) removes them. Duplicate Lines (Ctrl+Shift+D) copies in place. Move Lines Up and Move Lines Down reposition a block. Join Lines (Ctrl+J) combines selected lines or joins the next one. Select a continuous range first to operate on a block. Ctrl+Y deletes lines on Linux. On Windows Ctrl+Y redoes.

Select several lines and press Tab to indent or Shift+Tab to outdent. Advanced also offers Increase Indent and Decrease Indent. Edit → Insert → Insert Tab Char forces a tab. When the syntax defines a line comment, use Ctrl+M to comment, Ctrl+Shift+M to uncomment and Ctrl+/ to toggle. F7 inserts the date and time using the format under Options → Input and clipboard.

With Auto Indent enabled, Enter continues the line's indentation. Shift+Enter skips it once. Under Edit → Indentation (this tab), change Auto Indent, spaces for tabs or either width for just this file. Inherit indentation settings removes these four tab overrides and keeps character pairing and trimming on save. To change the default, choose Tools → Options → Edit. Check the [setting source](60-settings.md) if the current tab behaves differently.

## Clean up and sort

Use Edit → Advanced to change a selection to uppercase or lowercase, invert case or convert fullwidth and halfwidth characters. The by Options... variants let you choose character groups. Tab Chars To Space Chars and its inverse modify selected content. Trim Trailing Spaces removes trailing spaces and tabs across the document. You can also [enable automatic trimming on save](60-settings.md).

Choose ascending or descending order under Edit → Sort, with case-sensitive variants available. Select lines first to sort only part of a file. Otherwise sorting covers the file. Sort Options... controls direction, case sensitivity, numeric order and duplicate removal. Reuse them with Sort Lines by Current Options. Check headers, numbers and duplicates on a copy.

Tools → Word Count reports words, characters with and without spaces, halfwidth and fullwidth words, lines and character details for the selection or whole file.
