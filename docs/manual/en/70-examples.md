# Try a small project

## Build a stock report

Copy the entire examples folder from the help directory to a writable location. Keep [demo.mad-project](../examples/demo.mad-project), [src/report.py](../examples/src/report.py) and [data/stock.json](../examples/data/stock.json) in that layout. Use File → Open Project... on the copy. The Side Bar shows app and samples. In report.py check that Editing Settings gives a project tab width of 4.

The two optional targets require a separately installed Python 3.6 or later. If the program on PATH is called python, change python3 in both Command lines and in the personal command below. After saving project changes choose Refresh Folder.

- Choose Tools → Build... and inspect the default target. Its working directory should end in src. Run it to read the disk copy and print Total followed by 8. Change the second count from 5 to 6, save stock.json and rebuild to get 9. Restore 5 and save again.
- With stock.json active, choose Check JSON. The last argument should be its full path. Build prints formatted JSON without modifying the file. Cancel if the preview names another file.

## Add personal settings independently

[personal.ini](../examples/personal.ini) is a fragment. Close MadEdit Nova, back up the settings file and merge only the desired entries into their existing sections. Reopen report.py and insert trace from Insert Snippet.... Type items in the first field to update both occurrences. Undo the test edit.

For a second exercise, enable External text commands and paste [commands.txt](../examples/commands.txt) in Configure External Commands.... Add [keys.txt](../examples/keys.txt) under Context Shortcuts if Ctrl-K is free. In stock.json select all and press Ctrl+K then Ctrl+J. Check the preview and run. A new unsaved document shows the formatted selection. The original stays unchanged. Ctrl+K then Ctrl+B in a project text file opens Build. Remove the rules before removing the command. Restore the settings backup with MadEdit Nova closed to undo all personal changes.
