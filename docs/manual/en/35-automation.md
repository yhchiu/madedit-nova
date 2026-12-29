# Completions, snippets, folding and macros

## Complete a nearby word

Type a prefix and press Ctrl+Space (Edit → Complete Word...) to choose a nearby word. Manual lookup covers up to 2,000 lines on either side with a budget of 256 Ki characters. In Tools → Options → Performance, Live completion waits 180 ms after at least two word characters and checks 16 Ki characters nearby. Keep typing to refine suggestions. Use the arrows, Tab or Enter to accept and Esc to cancel.

Cross-file completion is independent. It checks up to 8 tabs with matching syntax among the first 64, using 4 Ki characters per tab. For workspace files a ready background index adds same-language definitions from up to 512 indexed files, skipping open files. Above 64 tabs only in-memory candidates are used. Completion never starts a project scan.

## Expand linked fields

In writable text type if, choose Edit → Insert → Insert Snippet... and select if. The matching prefix is replaced. Other built-ins include for, def and fn. Tab advances, Shift+Tab goes back, Esc leaves field navigation and Undo can restore the prefix. Personal templates go under [Snippets] in the settings file. Names under [Snippets/Python] override matching global names. Escape % as %25 and / as %2F in syntax titles, for example C%2FC++.

```
[Snippets/Python]
trace=print("${1:value}", ${1})$0
```

The first field starts as value. Repeat its number after a separator to edit both occurrences together. Positive numbers set visit order and $0 marks the end. A template allows 256 field occurrences. Variables `${TM_FILENAME}`, `${TM_FILENAME_BASE}`, `${TM_DIRECTORY}`, `${TM_LINE_NUMBER}`, `${TM_LANGUAGE}` and `${CURRENT_YEAR}` insert the filename, base name, directory, line, syntax and year as literal text.

## Collapse a block

Place the caret on an indented block header or select several lines and press Ctrl+Alt+[ (Edit → Folding → Fold Block). A blue rule marks hidden lines below the first. Up and Down skip them. Ctrl+Alt+] expands the block and Unfold All reveals everything. Navigation, editing, wrapping or mode changes can expand folds. Saving and printing include all content.

Automatic code folding analysis under Performance marks candidate headers in the margin. It uses indentation and, in C/C++, Java, C#, JavaScript, TypeScript, JSX, TSX, JSON and JSONC, bracket pairs outside ordinary strings and C-style comments. Complex literals can confuse the hints. Manual folding works with analysis disabled.

## Repeat an edit

With one caret in writable text press Ctrl+Alt+M. Type, move or select with the keyboard, delete, indent or change case. Press the same key to stop. Move to the next location and replay with Ctrl+Shift+Q. Each step retains its own undo behavior. Mouse actions, dialogs, clipboard and file operations are excluded. A recording holds up to 8,192 steps. Recording again or exiting clears the temporary copy.

Edit → Macros → Save Macro... stores the latest recording under a name of up to 64 letters, digits, spaces, hyphens or underscores. Use Run Saved Macro... or Delete Saved Macro... to manage it. Typed characters are saved under [Macros] in personal settings. Avoid sensitive material. Projects cannot supply or start macros.
