# Project builds and external text commands

## Build sources saved on disk

In a named project add [Build] or [Build:Check] with a Command containing the executable and arguments. Root can name a [Folders] label. The default base is the project definition's directory. WorkingDir can be absolute or relative to that base. Save the project, choose File → Refresh Folder, return to a named source tab and save it.

Both Command and WorkingDir accept `${root}` for the selected base and `${project_dir}` for the project directory. A named tab also supplies `${file}` for the full path, `${file_dir}` for its directory, `${file_name}` for the filename and `${file_base_name}` without its final extension. Limits are 64 targets, 512 argument entries and 32 KiB per expanded command.

Choose Tools → Build..., select a target and check directory, program and arguments before pressing Build. Install tools separately. Use PATH or an executable path. Quote arguments containing spaces with single or double quotes. Backslashes are literal. Substitution retains argument boundaries. There is no implicit shell, redirection, glob expansion or interactive input. Programs run with your account permissions. Confirm only trusted commands.

Tools → Show Build Output reopens combined standard output and error. Prefer UTF-8. Display stops at 256 KiB or 4,096 lines. Double-click diagnostics or use Next Build Error and Previous Build Error. Recognized locations include `file:line:column:`, `file:line:`, `file(line,column):` and `file(line):`. Relative paths use the working directory. Lines and character columns start at 1. Cancel Build stops work. Switching workspace or refreshing the definition also stops work and clears results.

## Send unsaved selected text to a tool

Enable External text commands under Performance. Enter personal definitions under Tools → Configure External Commands... Start each with [Command:Name] and use unique names. Executable takes a program name or path without surrounding quotes. Arguments is optional. Quote individual arguments containing spaces. Commands run in the [user data directory](60-settings.md), the parent of `syntax/`. On installed Linux builds it defaults to `~/.local/share/madedit-nova/`. No implicit shell or project variables are available.

Make a single selection in text mode and choose Tools → Run External Command... or find the tool under External in the palette. Review program, arguments and destination before pressing Run. The program receives your selection on standard input and can access files with your permissions. Projects cannot supply personal commands or run them automatically.

Input is fixed to Selection and Encoding to UTF-8. Output is required. NewDocument opens an unsaved UTF-8 tab. OutputPanel displays read-only results that Show Command Output can reopen. ReplaceSelection writes back in the original encoding with one undo step. Try NewDocument first.

One command runs at a time. Use Cancel External Command to stop it. Timeout ranges from 1 to 60000 ms with a default of 5000. Original selection, UTF-8 input and output each have a 256 KiB limit. Programs must exit successfully with nonempty UTF-8 on standard output and no NUL. Standard error is ignored. Changing the document, caret or selection discards the result. Conversion failure leaves the source intact. Switching workspace or disabling the feature cancels work and removes the output page.
