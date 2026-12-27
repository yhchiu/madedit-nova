# Illustrated tour · rename a function and inspect the changes

Use a fresh copy of the [example project](70-examples.md). Open demo.mad-project and src/report.py. The pictures show the running Linux editor in English. No build tool is needed. Keep edits unsaved during the exercise.

## Prepare the view

Under Tools → Options → Performance enable Automatic code folding analysis, Syntax-colored minimap and Incremental Diff. Click OK. Under View → Appearance, enable Minimap and hide the Side Bar. In View → Line Numbers and Markers, enable Display Line Number and hide space and line-ending marks. Choose View → Change Tracking → Diff Against Disk.

![Custom performance settings with folding, minimap colors and diff enabled](../images/performance.png)

## Find a symbol without leaving the keyboard

Press Ctrl+Shift+P and type goto. The right column shows assigned keys. Choose Goto Anything... and press Enter.

![Command Palette filtered to goto with Goto Anything selected](../images/palette.png)

Type @report. The definition is on line 10 and the call on line 18 is a candidate reference. Move between them with the arrows. Press Enter on the definition or Esc to return.

![Symbol panel showing the report definition and a reference](../images/symbol.png)

## Rename both occurrences

Use Ctrl+G to reach line 6. Click inside the lowercase word total. Press Ctrl+D twice. The active selection moves to line 14. Type subtotal and press Esc. Check both the definition and call. The quoted Total with a capital letter must stay intact.

![Active match on the call to total on line 14](../images/selections.png)

## Inspect the same document in two views

Enable View → Word Wrap → Wrap By Window and View → Appearance → Dark Theme. Press Ctrl+Alt+2. Go to line 10 and press Ctrl+Alt+[. Both views jump from line 10 to 15. The blue rule marks a fold, and the star on the tab marks unsaved content.

![Dark split views with the report body folded and a minimap at right](../images/split.png)

Press Ctrl+Alt+] to reveal the body, then Ctrl+Alt+1 for one view. Turn off Dark Theme and choose No Wrap. Press Ctrl+Home, F8 and Alt+F8. Check total on Disk against subtotal in Current Buffer. Close preserves the edit. Revert Change would restore just this block and leave the other change, so use Close for this exercise.

![Preview Change comparing the saved and edited function headers](../images/change.png)

## Change four matches and undo together

Press Ctrl+Home, then Ctrl+F. Search for items with the checkboxes clear. Wait for 4 matches. Choose Find All or Ctrl+Enter.

![Search showing four matches for items and the Find All button](../images/search.png)

Type a single r. Check lines 6, 7, 13 and 14. Ctrl+Z once restores all four occurrences of items while keeping subtotal. Press Esc to leave the extra carets.

![Four linked edits replace items with r, with blue change markers](../images/batch.png)

## Verify the bytes

Press Alt+3 and Ctrl+Home. The first row starts with three 22 bytes for the opening quotation marks. Each row holds 16 bytes. After renaming, the sample with LF endings is 418 bytes. Tab switches areas. Use Alt+1 to return.

![Hex view of the edited Python source with byte offsets at left](../images/hex.png)

Close the practice copy without saving to discard the rename. Restore the preferences you changed at the start.
