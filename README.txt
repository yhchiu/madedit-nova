MadEdit Nova
============
Classic roots. Modern editing.

MadEdit Nova is a cross-platform text and hex editor written in C++ with
wxWidgets. It continues the original MadEdit editor with multiple carets,
project navigation, split views and Git support. The repository name and
Linux command are madedit-nova. Package filenames start with MadEditNova-.

User manual / 使用手冊
----------------------
Press F1 or use Help > User Manual in the main window. The desktop
opens the installed offline HTML in its default application. No server,
Python runtime or network connection is needed to read the manual.
Keep the entire help directory with the package. You can also open
help/en/index.html or help/zh-TW/index.html directly in a browser.
Use browser Find to search the entire edition, including shortcut tables.

主視窗按 F1 或選「求助 > 使用手冊」。可直接開啟 help/zh-TW/index.html。
請保留整個 help 目錄。頁首可切換英文，瀏覽器的尋找可搜尋整本手冊。

Build the manual alone from the checkout with Python 3.8 or later.

    python3 scripts/manual.py build/help
    python3 scripts/manual-keys.py --check
    python3 tests/manual.py

Markdown sources and screenshot instructions are in docs/manual/.
CMake builds the manual with the madedit-nova target. macOS installs it in
MadEdit Nova.app/Contents/Resources/help. Autotools installs it under
share/madedit-nova/help. The optional example commands need their own tools.

Desktop release targets
-----------------------
The Linux x86-64 package targets Debian 10 (Buster) with glibc 2.28,
GTK 3.24 and an X11 desktop. Other distributions need compatible GTK,
GLib, X11, font and image libraries. The package links wxWidgets,
libstdc++ and libgcc statically. It does not need a compiler at runtime.

The Windows x64 package supports Windows 7 SP1 and Windows Server 2012
with a graphical desktop (Server with a GUI) as the minimum client
and server releases. Server Core and 32-bit Windows are outside scope.

GitHub Releases
---------------
The MadEdit Nova desktop release workflow builds installers and portable archives
for Linux x86-64, Windows x64, macOS Apple Silicon and macOS Intel.
Only a newly pushed vMAJOR.MINOR.PATCH tag publishes a release. Normal
branch pushes, tag deletions and prerelease tags do not publish.

Enable GitHub Actions and allow the publish job to write repository
contents. It uses the built-in GitHub token. To test the workflow from
the default branch, choose Actions > MadEdit Nova desktop release > Run workflow.
This builds version 0.0.0 and keeps the downloads as workflow artifacts
for seven days, even when you select a tag for the test.

To publish, tag the intended commit containing the workflow and push
that new tag to the GitHub remote. For example, with origin configured
and version 0.2.10 still unused, run

    git tag v0.2.10
    git push origin v0.2.10

The tag supplies the version for the desktop builds. Publication waits
for all four targets to pass, checks the tag still points to the built
commit and attaches eight packages plus SHA256SUMS to one release.
Check one downloaded file on Linux with

    sha256sum --check --ignore-missing SHA256SUMS

Run python3 tests/release.py with PyYAML installed to exercise version
selection, the package checks and a simulated release without GitHub.

Building desktop packages on Linux
----------------------------------
Run scripts/build.sh from a checkout with Bash, CMake 3.22 or later,
Ninja, Python 3.8 or later, curl, file and flock. On an x86-64 Linux host
the Linux target also needs dpkg-deb, pkg-config and GNU binutils.
Windows x64 needs Boost headers including Xpressive and the
x86_64-w64-mingw32 GCC, G++, windres, strip and objdump tools. On Debian the
packages for these two targets are

    cmake ninja-build curl file util-linux python3 dpkg binutils pkg-config
    libboost-dev g++-mingw-w64-x86-64 binutils-mingw-w64-x86-64

Build only the targets you have toolchains for, or run all three in
Linux, Windows, macOS order.

    ./scripts/build.sh linux windows
    ./scripts/build.sh macos
    ./scripts/build.sh all

With no argument the script builds all three on Linux. It stops at the
first failure and leaves completed packages in dist/. Copy each whole
directory to keep syntax files, translations and help with the program.

    dist/linux-x86_64/madedit-nova
    dist/windows-x86_64/MadEditNova.exe
    open "dist/macos-arm64/MadEdit Nova.app"

On x86-64, the Linux build downloads about 104 MiB from the Debian
archive on first use. It checks the pinned Buster package index and
each package's SHA-256, then extracts GCC 8, Boost and the GTK sysroot
under build/deps/ without installing anything on the host. Copy
build/deps/debian10-cache/ along with the wxWidgets archive for an
offline build. The Buster loader checks all startup libraries and
symbols before installation. A failure stops the release build.

Other Linux architectures use the host's C++17 compiler, Boost headers
and GTK 3 development files. Direct native CMake and Autotools builds
also use the host libraries and may require a newer system at runtime.
The Windows build links wxWidgets and the MinGW runtime statically.
It sets the executable's OS and GUI subsystem versions to 6.1 and
checks its direct imports against tests/windows7-imports.txt before
installation. Verify new imports against the Windows 7 SP1 x64 API
before adding them to the list. Load optional newer APIs dynamically
and provide a fallback when they are absent.

Windows installers are unsigned. The macOS app has an ad hoc signature
only. The macOS packages have no Developer ID signature or notarization.

For macOS on Linux, supply OSXCross with a macOS SDK you are authorized
to use, including AppKit headers. Put its target/bin directory on PATH.
The script looks for arm64-apple-darwin*-cmake. Set OSXCROSS_CMAKE to
the full path of an architecture-specific launcher if needed. For an
Intel Mac, run

    MACOS_ARCH=x86_64 ./scripts/build.sh macos

On a Mac with the Xcode command line tools, CMake, Ninja and Boost,
run ./scripts/build.sh macos to build for the host architecture.

The script checks the SHA-256 of the wxWidgets 3.4.0 release archive
and extracts it under build/deps/. For offline builds, put the official
wxWidgets-3.4.0.tar.bz2 there or set WX_SOURCE_DIR to an unpacked
release. Set BOOST_INCLUDE_DIR to the parent of boost/ when needed.

Builds reuse build/<platform>-<architecture>/ and use build/tmp/ for
temporary files. The Buster build uses build/linux-debian10-x86_64/
to keep its compiler cache separate from native builds.
The script enforces JOBS=1 and nice -n 15. On Linux
it locks the checkout and requires 2 GiB of available RAM before each
configure and build. A systemd user manager limits compilation to 75%
of one CPU and 1536 MiB of RAM. Without it the script limits virtual
memory to 1536 MiB per process.

Check the script without compiling, then test built packages with
Xvfb, xauth, xdotool and GNU coreutils. The Windows test also needs
Wine on an x86-64 Linux host. CTest skips missing GUI test tools.
The Debian 10 build runs the editor under both the host GTK and
Buster's GTK 3.24.5. The latter uses a single Chinese character per
Compose rule and disables OpenGL in Xvfb to isolate host drivers.
The Windows tests select Wine's Windows 7 SP1 (NT 6.1) and Windows 8
(NT 6.2) modes. Also test on native Windows 7 SP1 and Server 2012
with a GUI before release. Wine can expose newer APIs in both modes.

    ./tests/build-script.sh
    ctest --test-dir build/linux-debian10-x86_64 --output-on-failure
    ctest --test-dir build/windows-x86_64 --output-on-failure

Building installers and portable archives
------------------------------------------
Set MADEDIT_VERSION to three numbers separated by dots when building
a release. CMake uses it for the About dialog and the macOS bundle.
Package each completed build separately. The packaging script installs
into a fresh temporary directory so files from a previous run of the
portable editor stay out of dist/release/.

    MADEDIT_VERSION=0.2.10 ./scripts/build.sh linux windows
    python3 scripts/package.py linux-x86_64
    python3 scripts/package.py windows-x86_64
    ./tests/package.sh linux-x86_64 0.2.10
    ./tests/package.sh windows-x86_64 0.2.10

The Linux .deb adds a desktop launcher and /usr/bin/madedit-nova. Extract the
portable .tar.gz and run MadEditNova/madedit-nova on a compatible GTK 3 desktop.
The Windows installer needs NSIS with the amd64-unicode target to build
(tested with NSIS 3.11). It installs under %LOCALAPPDATA%\Programs\MadEdit Nova
for the current user. Extract the portable .zip into a writable directory
and run MadEditNova.exe. The Windows package test installs and uninstalls
in a temporary Wine prefix under Xvfb.

On a Mac, use the native packaging tools to create an installer for
/Applications and a zip containing MadEdit Nova.app. Substitute x86_64 for
arm64 in both commands on an Intel Mac.

    MADEDIT_VERSION=0.2.10 ./scripts/build.sh macos
    python3 scripts/package.py macos-arm64
    ./tests/package.sh macos-arm64 0.2.10

Building MadEdit Nova with Autotools
------------------------------------
Use Python 3.8 or later to build the manual and wxWidgets 3.4.0 or
newer with AUI, core, net, base and IPC enabled.
MadEdit Nova uses the AUI and clipboard implementations from wxWidgets. The
old wxAUI and GTK 2 sources are no longer part of the build.

On Linux, install wxGTK 3.4 and GTK 3 development files, pkg-config, a
C++17 compiler, GNU Make, gettext and Boost headers including Xpressive.
From the source directory run the following commands.

    wx-config --version
    mkdir -p build
    cd build
    ../configure
    make
    make check
    ./madedit-nova

The Linux GUI test uses Xvfb, xauth, xdotool and GNU coreutils. It runs
with a temporary home directory and skips if these tools are missing.

If your system provides an older wxWidgets, install the GTK 3 development
files, CMake and Ninja. Unpack the official wxWidgets-3.4.0.tar.bz2 source
release alongside the MadEdit Nova source directory. From the MadEdit Nova source
directory you can build just the required libraries locally.

    cmake -S ../wxWidgets-3.4.0 -B ../wx-build -G Ninja \
        -DCMAKE_BUILD_TYPE=Release -DwxUSE_WEBVIEW=OFF -DwxUSE_STC=OFF
    nice -n 15 cmake --build ../wx-build --target wxaui wxnet -j1
    mkdir -p build
    cd build
    ../configure --with-wx-config="$PWD/../../wx-build/wx-config"
    make
    make check

Keep the wxWidgets build directory available while using these shared
libraries. For a separate Boost installation, pass --with-boost=PATH
where PATH contains the boost directory.

The macOS and MSYS2 MinGW makefiles under makefiles/ use wx-config.
Set WXCONFIG to select a specific installation. The Dev-C++ and Visual
Studio 2003/2005 projects are historical and target older toolchains.

Resources and upgrades from MadEdit
------------------------------------
Close the original editor before starting MadEdit Nova. Back up your
settings and drafts before switching. Project files keep the .mad-project
extension. Do not rename the [MadEdit] section or existing profile files.

Linux keeps ~/.madedit/madedit.cfg. macOS keeps MadEdit.cfg in the MadEdit
folder under the user's Library/Application Support directory. Windows
uses MadEdit.cfg beside MadEditNova.exe. The Windows installer copies
%LOCALAPPDATA%\Programs\MadEdit\MadEdit.cfg if the new installation does
not already have settings. For a portable install, copy your settings
and custom syntax files into the new folder with both editors closed.
Re-enable Explorer integration in Nova if you use it. FontWidth.dat
is a cache and can be rebuilt.

Keep syntax, locale and help together beside the executable or inside
MadEdit Nova.app/Contents/Resources. Autotools installs syntax and help
under share/madedit-nova and translations under share/locale. The new
catalog name is madedit-nova.mo. Run make -C po update-po in a configured
build directory to refresh translation sources explicitly.


Selecting and editing lines
---------------------------
Ctrl+D selects the current word, then adds the next exact match. Use
Ctrl+Alt+J to skip a match, Ctrl+click to add or remove a caret, and
Ctrl+drag to add a range. Esc keeps just the active caret. Split Selection
into Lines creates one selection per logical line, excluding line endings.

Duplicate Lines (Ctrl+Shift+D), Join Lines (Ctrl+J), Move Lines Up/Down
and Toggle Line Comment (Ctrl+/) work on a line or a contiguous selection.
Use Tools > Sublime Navigation Shortcuts to assign Ctrl+Shift+L to split,
Ctrl+Shift+Up/Down to move and Ctrl+U to remove the primary selection.


Context shortcuts
-----------------
Tools > Context Shortcuts lets you add personal shortcuts to the editor.
No rules are active by default. Choose a command and use Insert command
ID to place its stable name at the caret. Enter one rule per line.

    text | Ctrl-K Ctrl-D | menuDuplicateLines
    hex | Ctrl-K Ctrl-D | menuTextMode
    text,selection,syntax=Python | Ctrl-9 | menuToggleComment
    split | Ctrl-K Ctrl-V | menuOtherView

Use any for all editor contexts, or combine conditions with commas.
Choose at most one mode from text, column and hex. The selection condition
requires selected text. Use split for a split tab, project for a file
inside the current project and syntax= followed by the exact syntax name.
Each condition on the line must hold.

Use Ctrl or Ctrl-Shift with A-Z or 0-9 for each stroke. Separate two
strokes with a space. Ctrl-Shift-U is reserved for input methods. The
first stroke must be free in the existing keyboard settings. Only the
second stroke can reuse a key such as Ctrl-D. A single key and a prefix
cannot overlap in the same context. If a later change in Options creates
a conflict, the original keyboard settings take priority. Reopen Context
Shortcuts to see the conflicting line and correct it.

Esc, loss of focus or a 1.5 second timeout cancels a pending prefix. An
unmatched second key follows normal keyboard handling. Remove all lines
and press OK to disable these rules. Reset All Keys clears them on exit
along with the regular shortcuts. The limit is 256 rules and 65,536
characters in total. Only the local user configuration stores rules.


Completions and snippets
------------------------
Ctrl+Space lists matching words near the caret in the current document.
The scan checks up to 2,000 lines on either side and 256 Ki characters.
Choose Edit > Insert Snippet to expand if, for, def or fn. A matching
prefix before the caret is replaced. Tab and Shift+Tab visit fields,
and Esc exits field navigation. Undo restores the original prefix.

Live completion and Cross-file completion are independent settings in
Tools > Options > Performance. Both start off. Live completion waits
180 ms after typing at least two word characters. Up and Down select
a suggestion. Tab or Enter accepts it and Esc cancels. Typing continues
in the editor. The live scan uses up to 16 Ki characters nearby.

Cross-file completion adds matching words from up to eight open tabs
with the same syntax (4 Ki characters per tab among the first 64 tabs).
When background indexing is enabled and ready, a workspace file also
gets same-language definitions from up to 512 indexed files. The query
skips open files in the disk index and never starts a scan. Above 64
open tabs only buffer candidates are used. Ctrl+Space works independently
of live completion. At the configured size threshold or above 4 MiB,
manual completion stays local and automatic suggestions pause.

Add entries under [Snippets] in madedit.cfg to define or override a name.
For example, log=print(${1:value})$0 selects value and finishes after
the closing parenthesis. Give each field a positive number. Use ${1}
again after a separator to link another occurrence to field 1. Editing
the selected occurrences changes them together in a single undo step.
Use Tab and Shift+Tab to move between groups. The optional $0 marks the
final caret position. A template accepts up to 256 field occurrences.

A syntax group overrides the matching global names. Use the syntax
title, escaping % as %25 and / as %2F (for example C%2FC++).

    [Snippets/Python]
    trace=print("${1:value}", ${1})$0

Available variables are ${TM_FILENAME}, ${TM_FILENAME_BASE},
${TM_DIRECTORY}, ${TM_LINE_NUMBER}, ${TM_LANGUAGE} and ${CURRENT_YEAR}.
Variables insert literal text. Snippets cannot evaluate code.


Folding
-------
Use Edit > Fold Block (Ctrl+Alt+[) at the top of an indented block, or
select several lines to keep the first and hide the rest. A blue rule
marks the collapsed block. Up and Down skip it. Unfold Block (Ctrl+Alt+])
or Unfold All restores the hidden rows. Jumping into hidden text, editing
it, changing wrap layout or switching modes can expand folds. Saving and
printing still include every line.


Automatic code folding analysis in Tools > Options > Performance marks
candidate block headers in the line number margin. Fold Block uses the
hint under the caret when available. You still decide what to collapse.
Turning analysis off keeps existing folds and manual selection and
indentation folding available.

After a 250 ms pause the active text tab is analyzed for indentation.
C/C++, Java, C#, JavaScript, TypeScript and JSON also use brace and bracket
pairs, skipping ordinary quoted strings and C-style comments. These are
lexical hints. Complex literals and embedded languages can be ambiguous.
Analysis stops above 1 MiB, 50,000 lines or the configured text limit.
The editor discards stale results when the document changes.


Recording a macro
-----------------
Ctrl+Alt+M starts or stops recording. Ctrl+Shift+Q replays the latest
recording in the active writable text tab with a single caret. Type text,
move or select with the keyboard, delete, indent, change case or use line
commands. Each change retains its normal undo behavior. The recording
holds up to 8,192 steps in memory and is cleared on a new recording or
exit. Mouse actions, dialogs, clipboard contents and file operations are
excluded.


Edit > Save Macro stores the last recording in the user configuration
under [Macros]. Use Run Saved Macro to choose one to replay or Delete
Saved Macro to remove it. Names can contain up to 64 letters, digits,
spaces, hyphens or underscores. Only explicitly saved recordings persist.
Saving also stores typed characters, so avoid recording sensitive text.
MadEdit Nova checks the entire recording against the supported editing commands
before playback. Project files cannot supply or start a recording.


Editing search matches
----------------------
Open Search with Ctrl+F in a writable text tab. Find All (Ctrl+Enter)
selects all matches of the current search, including adjacent results.
Zero-length matches become insertion points. The current match is primary,
or the first match if you have not stepped through the results.

Type, paste, press Delete or Backspace to edit every selection. Undo and
Redo restore the entire batch and its selections. Press Esc to keep only
the primary caret. If the text cannot be encoded, the batch is rejected.
Column and Hex modes keep their existing editing commands.

Hot Exit
--------
Open Tools > Options > General and enable Hot Exit to keep unsaved
changes and unnamed drafts across a normal exit. It is off by default.
"Reload files previously open on startup" controls clean named tabs.
"Do not save settings" skips Hot Exit for the current run. Closing a
single modified tab still asks whether to save.

Drafts contain unencrypted file bytes. MadEdit Nova stores them in the session
subdirectory of your local user data folder (normally ~/.madedit/session
on Linux and the user's local application data folder on Windows).
Do not share this directory. If a file changes or disappears, MadEdit Nova
opens a separate recovered copy. Use Save As to choose a destination.

The batch can hold up to 1,024 tabs and 64 MiB of content. MadEdit Nova also
checks the configured memory and text size limits. If a modified tab
depends on disk-backed data or the batch cannot be verified, the usual
save prompts let you save, discard or cancel. An unreadable batch is
preserved and blocks Hot Exit for that run. Keep a private backup of it
before moving it out of the session folder while MadEdit Nova is closed.

Periodic crash recovery
-----------------------
Turn on Periodic crash recovery under Tools > Options > Performance
to recover modified text after an unexpected stop. It is off in every
preset. After two seconds without edits, MadEdit Nova writes and verifies
one private, unencrypted draft per changed document in the recovery
subdirectory of local user data. Multiple views share a draft. Keep
this directory private. The last seconds of editing can be lost.

The limit is 4 MiB per document, 64 MiB total and 1,024 drafts. Smaller
configured text and memory limits still apply. Hex, binary, disk-backed
documents and "Do not save settings" suspend snapshots. If a file changed
on disk, recovery opens a detached copy. Use Save As to keep it.

Turning recovery off cancels pending writes and leaves committed drafts
in place. Saving or explicitly discarding a document removes its draft.
At a normal exit Hot Exit and the usual save prompts still apply.
Unreadable or incompatible drafts are preserved. Back them up before
moving them out of the recovery directory while MadEdit Nova is closed.

ChangeLog:
----------
v0.2.9:
1.added that restore the encoding and font(name, size) of a file when reopening it.
2.added that use Ctrl+MouseWheel to decrease or increase the font size.
3.added Japanese language. Thank Tilt for the translations.
4.fixed a bug when converting between Tab and Space char in wordwrap mode.
5.modified that the dialogs will stay on top of main window, not top of all windows.
6.modified the action when associating file types.
7.some minor changes.

v0.2.8:
1.added Japanese Kanji supporting for converting Chinese characters.
2.added the function to split window into multiple Tab Controls (by using wxAuiNotebook)
  ScreenShot: http://madedit.sourceforge.net/screenshot06.png
3.added the function to convert between WordWraps and NewLine chars.
4.added File-Type Associations Dialog under win32.
5.added Search-In-Selection function when searching and replaceing.
6.added Count function in SearchDialog.
7.added ToHalfWidthByOptions, ToFullWidthByOptions to choose the characters(ASCII,Japanese,Korean)
  you want to convert.
8.added ConvertSpaceToTab and ConvertTabToSpace functions.
9.added new syntax files for D, SQL, Verilog and VHDL.
10.fixed that cannot replace text in Hex-Mode.
11.many bug-fixes and changes.

v0.2.7:
1.fixed that ISO-8859-7 charset doesn't available under Win32.
2.fixed that incorrectly handle Japanese halfwidth characters in Shift-JIS charset.
3.supported XIM Over-The-Spot feature under Linux/FreeBSD(wxGTK).
4.added options to set Date/Time format.
5.added a option to reload files previously open on startup.
6.added a option to restore previous caret position when files are opened.
7.fixed a crashing bug that incorrectly detect MAC/DOS new-line char on HTML/PHP files.
8.changed for showing CR, LF, CRLF and EOF in different marks.

v0.2.6:
1.improved the redraw speed under Linux (wxGTK).
2.added charset-detector, a port to C of "universalchardet", for detecting the encoding of files.
  Thanks Jserv (http://blog.linux.org.tw/~jserv/archives/001672.html).
3.improved the speed of FindInFiles function.
4.fixed crashing bug when opening a file begins with a 0x0b/0x0c character.
5.added new syntax files for Fortran, TeX/LaTeX, Squirrel, C#, Visual Basic, ASP(VBScript).
6.many misc changes and bug-fixes.

v0.2.5:
1.fixed crashes when copying and pasting data between TextMode and ColumnMode under Linux.
2.fixed sometimes crashes when using FindInFiles function under Linux.
3.added a dockable Information Window for listing the results of FindInFiles.
4.added Exclude Filters in FindInFiles dialog.
5.added a button ("<<") to get the path of the editing document in FindInFiles dialog.
6.added support for multiple shortcuts on all menu and editor commands.
7.added support for Mouse-Over-Get-Word of StarDict under Win32.
8.added Trim Trialing Spaces function.
9.added Sort Lines function.
10.added a new option to temporary disable or enable MouseSelectToCopy function when pressing Ctrl key.
11.added a new option to choose the Language of UI.
12.added Italian language. Thank Contardi Angelo for the translations.

v0.2.4-2:
1.fixed that lost the last byte of clipboard data (Linux version only).

v0.2.4:
1.added custom Syntax Highlighting settings.
2.added Find/Replace In Files function.
3.some minor changes.

v0.2.3:
1.improved the loading speed for the files contain U+10000~U+10FFFF widechars.
2.improved the repaint speed when the lines are very long(>1MB).
3.added ToHalfWidth, ToFullWidth functions.
4.added WordCount function.
5.added InsertDataTime function.
6.added ecReturnNoIndent(Shift-Enter) to insert NewLine char without indentation.
7.now 'ESC' key can be used in custom keybindings.
8.some minor changes.

v0.2.2:
1.fixed that menu icons will cause crash under Win98.
2.fixed that input incorrect CJK chars under Win98.
3.fixed that copy and then paste data in Column/Hex modes will cause crash under Win98.
4.added a messagebox to notify that madedit cannot find the matched string.
5.added ToUpperCase, ToLowerCase, InvertCase functions.
6.some misc changes.

v0.2.1-2:
1.fixed that it will crash when close ConvertEncodingDialog by pressing top-right 'X' button.
2.fixed the bug of AutoCompletePair function.

v0.2.1:
1.fixed copy/paste text to/from PrimarySelection when use mouse under Linux.
2.added ConvertEncoding function.
3.added ConvertChineseChar(Simplified<=>Traditional) in both of file and clipboard.
4.added AutoCompletePair function. The AutoCompletePair must be defined in syntax files.
5.improved AutoIndent function. The IndentChar and UnindentChar must be defined in syntax files.

v0.2.0:
1.fixed syntax parsing error in non-global range(ex: PHP, JavaScript).
2.fixed that reopen the same file under Win32 because compare filename with case sensitive.
3.added new option of custom KeyBindings.
4.added MouseSelectToCopy and MiddleMouseToPaste functions.
5.added new syntax files for CSS, Windows Registry File, XML.

v0.1.9.9:
1.fixed the incorrect searching result on some search patterns.
2.added SaveAll function.
3.some misc changes.

v0.1.9:
1.replaced Boost.Regex with Boost.Xpressive for searching & replacing Regular Expressions.
  now we can use wxDevCpp with the precompiled wxWidgets library(*.devpak, Unicode version)
  on www.devpaks.org to build MadEdit under win32.
2.added a new function for Multi-Line Editing in Column Mode.
3.several misc changes & bug-fixs.

v0.1.8:
1.fixed that randomly crash when quit MadEdit for Linux version.
2.fixed EscapeChar syntax checking.
3.fixed that Print/Preview incorrectly when the position of Horizontal-ScrollBar is not 0.
4.added a new option of 'Default Encoding'.
5.added automatically detect the encoding of FileName under Linux by current locale.
  When save a file, MadEdit will use UTF8 as default encoding of the FileName.
6.added new syntax files for diff/patch, JavaScript and Ruby.

v0.1.7:
1.fixed several misc bugs.
2.fixed MultiByte Encoding <==> Unicode converting error in v0.1.6 under Linux.
3.removed the linking to the unnecessary libs(e.g. libtiff, libjpeg and libpng) for Linux version.
4.added Print&PrintPreview functions. (Known bug: cannot print/preview correctly on the papers with landscape orientation.)
5.added Comment(Ctrl-M)/Uncomment(Ctrl-Shift-M) functions. MadEdit will add/remove LineComment string to the selected lines, the LineComment must be defined in the syntax files.

v0.1.6:
1.fixed that cannot search U+10000~U+10FFFF ucs4 char under win32.
2.added Increase&Decrease Indent functions. 
When select multi-lines and press 'Tab' will Inc-Indent, and press 'Shift-Tab' will Dec-Indent.

v0.1.5:
1.fixed several bugs.
2.now MadEdit will open the same files once only.
3.improved Reload() function, and MadEdit will reload the files which were changed by another app.

v0.1.4:
1.fixed the bug of Mark Brace incorrect position when use WordWrap.
2.fixed several misc. bugs.
3.used a new approach to determine file types:
  (a)by file extension (b)by the context of first line (c)by file name.
4.added a setting of "Do Not Save Settings to MadEdit.cfg after MadEdit Finish",
  it's useful when you edit 'MadEdit.cfg' by MadEdit.

v0.1.3:
1.fixed several bugs.
2.added Mark Brace Pair.
3.added Go To Left/Right Brace (Ctrl-[ and Ctrl-], press Shift to select).
  the Brace-Pair must be defined in syntax_*.syn files.
4.added Cut Line (Ctrl-Shift-L).
5.added Insert Tab Char (Ctrl-~ or Ctrl-`).
6.supported Drop Files from window-manager under Linux.
7.improved the speed of repaint in HexMode.

v0.1.2:
1.fixed several bugs.
2.added Replace Text/Hex functions.
3.added some fine improvements.

v0.1.1:
  fixed some bugs.
  added RightClick Popup Menu.
  added new syntax files.
  added FindPrevious & FindHexNext/Previous functions.
  changed ShortCuts of Text/Column/HexMode to Alt-1, Alt-2, Alt-3.

v0.1:
  added Edit & Search functions.

v0.0.9:
  Preview & AlphaTest version.


License:
-------
MadEdit Nova is released under the GNU General Public License.


Original MadEdit author
-----------------------
Alston Chen <madedit@gmail.com>


Original project and libraries
------------------------------
MadEdit: http://sourceforge.net/projects/madedit/
wxWidgets: http://www.wxwidgets.org
Boost: http://www.boost.org
Open Clip Art Library: http://www.openclipart.org


Tab groups and document views
-----------------------------
Choose View > Split View (Ctrl+Alt+2) to see two locations in a text
tab. Click either side to edit, or press Ctrl+Alt+0 to switch without
moving the caret. Each side keeps its selections and scroll position.
Edits, undo, redo, bookmarks, folding and saving use the same document.

View > Add View creates up to four columns. Close View removes just the
current column until the last view closes the file with the usual save
prompt. Single View (Ctrl+Alt+1) keeps the active column. Switching to
Column or Hex mode also closes the split.

Use View > Move Tab to New Group on Right or Move Tab to New Group Below
to place different tabs side by side. Drag tabs between groups or use
Merge Tab Groups. A layout records tab groups, the active column and
each column's caret and scroll position. Selections remain in memory only.
On reopening a project or restarting with file reload or Hot Exit,
MadEdit Nova applies the private layout to matching open tabs. It does not
open files from the layout. Inactive pages defer creating extra windows
until shown. Layouts support up to 16 groups and 1,024 tabs.


Display
-------
View > Minimap shows an overview of the active text or column view.
Click a row to center it, drag the shaded viewport to navigate the
document, or use the wheel. Scrolling preserves the caret and selection.
The overview follows wrapped and folded rows. Long documents show a
moving slice. The preference persists and is suspended in Hex mode.

For syntax colors, also enable the minimap color option in Tools >
Options > Performance. This is off in every preset. Visible rows fill
in gradually, up to 64 per refresh. Lines over 512 bytes and documents
over 2 MiB use the plain overview. Smaller configured file limits still
apply. Hiding the minimap releases cached colors.

View > Dark Theme applies a dark palette to open and new documents,
tabs, the Side Bar, search results and quick panels. MadEdit Nova remembers
the preference and requests dark native controls where supported by
the desktop. Turn it off to return to the system appearance and your
syntax colors. Printing and saved syntax schemes keep their own colors.

View > High Contrast Theme uses brighter syntax colors on black.
Turn it off to restore the previous palette, or select Dark Theme
directly. These preferences also apply to new windows and the minimap.

F11 (View > Full Screen) expands the window and keeps the toolbars,
tabs and panels. Press F11 again or Esc in the editor to return.
Esc clears snippet fields or extra carets first. Closing MadEdit Nova while
in full screen preserves the previous window size and position.

Shift+F11 (View > Distraction Free Mode) centers a single editor on
wide screens and temporarily hides the menus, toolbars, status bar,
tabs, Side Bar, results and minimap. Split views retain the full width.
Use Shift+F11 again or Esc to restore the previous panels and return
to the original windowed or full screen mode. Showing search results
also leaves this mode. The Command Palette remains available throughout.


Performance
-----------
Tools > Options > Performance starts in Lightweight mode on new
installations. All options are off. Standard enables workspace
monitoring and background symbol indexing. Developer adds automatic
Git status, incremental diff, live and cross-file completion and automatic
folding analysis. Changing an individual setting switches to Custom.
Choose OK to apply the changes. Future features only store preferences.
No preset enables external text commands, periodic recovery or syntax
coloring in the minimap. Python plugins remain unavailable.

Upgrades retain saved choices for Watch Workspace, Git Status and
Incremental Diff. Missing settings default to off. Opening a folder
still lists files once. With background indexing off, project symbol
queries build a temporary index and release it when the panel closes.
Manual completion, folding, the plain minimap and Hot Exit are separate.

Automatic text analysis and incremental diff skip hex and binary
documents and pause at the smaller of MaxSizeToLoad and MaxTextFileSize.
Individual features may use smaller limits. Returning to eligible text
restores the selected behavior without changing your preferences.


Editing settings
----------------
Tools > Editing Settings shows effective values and their sources for
the current tab. Later layers override earlier ones in this order.

    Default > User > Language > Project > Document

Choose Inherit to remove one override, or Reset this layer to remove
all five at the selected level. OK applies the changes. Language
preferences use the syntax name. A document override lasts until its
tab closes. Project settings apply only to files under a named project's
folders. Editing that layer writes the shared .mad-project file. Refresh
Folder before editing if the definition has changed externally.

    [Settings]
    TabColumns=4
    IndentColumns=4
    InsertSpacesInsteadOfTab=true
    AutoIndent=true
    AutoCompletePair=false

Widths accept 1 through 80. Switches accept true, false, 1 or 0.
Unknown keys are preserved and cannot enable background work or plugins.
View > Tab Column changes the user setting unless a more specific
override is active, in which case the change applies to this tab only.


Projects
--------
File > Save Project As saves an open folder as a .mad-project file.
File > Add Folder to Project offers to save an expanded definition.
Open it with File > Open Project or return via Switch Workspace.
Refresh Folder rereads the definition. Switching keeps all tabs and
unsaved edits. The local profile remembers sidebar visibility and the
last active tab if still open. Unsaved contents stay in separate private drafts.

The UTF-8 definition uses one unique label per folder. Paths are relative
to the definition or absolute. For example

    [Folders]
    app=src
    tests=../tests
    [Project]
    Exclude=generated;*.tmp

Save As rebases the folders and preserves other sections. Commands
in a project never run when it opens. Missing folders remain in the
definition. A project with no available folder leaves the current
workspace intact. The limits are 64 folders and 256 KiB per definition.

All project roots share one scan, one index and the same limits as a
single folder. Goto Anything and the sidebar use label/path keys. A
nested folder owns its files, so they appear only once. Unavailable
roots stay visible. Refresh Folder or enable watching to discover them
when they return. Watched updates reuse unchanged symbol revisions.
Use Refresh Folder if both size and timestamp were preserved.


Project builds
--------------
Edit the UTF-8 .mad-project file, save it, and choose File > Refresh
Folder to reload its definition. Add one default target or several
named targets. For example, with the app folder defined above

    [Build]
    Command=cmake --build build

    [Build:Check current file]
    Root=app
    WorkingDir=.
    Command=g++ -fsyntax-only "${file}"

Select Tools > Build, choose a target and review its working directory,
program and arguments. Only confirm commands from projects you trust.
Opening or refreshing a project never launches a command. Save your
source files first if you want the build to see the latest changes.

The default working directory is the project definition's directory.
Root chooses a folder label from [Folders]. WorkingDir may be absolute
or relative to that base. In both Command and WorkingDir use ${root}
for the base and ${project_dir} for the directory of the definition.
A named editor tab also supplies ${file}, ${file_dir}, ${file_name}
and ${file_base_name} (the name without the last extension).

Install the required tools separately. Use a program on PATH or a path
to an executable. Enclose arguments containing spaces in single or double
quotes. Backslashes are literal. Substitution preserves each argument.
There is no implicit shell, redirection, glob expansion or interactive
input. Use a build tool or an explicit script interpreter for scripts.
Limits are 64 targets, 512 arguments and 32 KiB per expanded command.

Tools > Cancel Build stops the current build. Opening another workspace
or refreshing the definition also cancels the build and clears its results.
Tools > Show Build Output reopens the last output tab. It combines stdout
and stderr, expects UTF-8, and displays up to 256 KiB or 4,096 lines.
Extra output is drained so the program can finish. Double-click a diagnostic
or use Next Build Error and Previous Build Error. Paths are relative to
the working directory unless absolute. Recognized locations include
file:line:column:, file:line:, file(line,column): and file(line):.
Line numbers and character columns start at one.

Use Tools > Context Shortcuts for personal bindings, for example

    project,text | Ctrl-K Ctrl-B | menuBuild
    project | Ctrl-K Ctrl-C | menuCancelBuild
    project | Ctrl-K Ctrl-N | menuNextBuildError
    project | Ctrl-K Ctrl-P | menuPreviousBuildError

The commands also appear in the Command Palette. F8 and Shift+F8 still
navigate changes.


External text commands
----------------------
Enable External text commands in Tools > Options > Performance. Open
Tools > Configure External Commands and enter one section per tool.
For example, if Python 3 is on your PATH as python, try this definition.

    [Command:Format JSON]
    Executable=python
    Arguments=-m json.tool
    Input=Selection
    Output=NewDocument
    Encoding=UTF-8
    Timeout=5000

Select a JSON value in a text tab, choose Tools > Run External Command
or find External / Format JSON in the Command Palette, then review the
program, arguments and destination before clicking Run. Unsaved text is
sent directly to the tool. Install tools separately and only run trusted
programs. They run with your account permissions and can access files.

Definitions belong to your personal settings. A project cannot supply
them or run commands automatically. Executable accepts a program on PATH
or a path without surrounding quotes. The working directory is the
MadEdit Nova settings folder. Arguments are optional. Use single or double
quotes around arguments containing spaces. Backslashes are literal.
There is no implicit shell or project variable expansion.

Input and Encoding are optional and fixed to Selection and UTF-8.
Choose one Output value per command.

    ReplaceSelection    Replace in the original encoding in one undo step.
    NewDocument         Open an unsaved UTF-8 tab.
    OutputPanel         Show the result in a read-only Command Output tab.

Use Tools > Show Command Output to reopen the panel. Use Tools > Cancel
External Command to stop a job. Only one command runs at a time. Timeout
is in milliseconds (1 to 60000, default 5000). For a personal key binding
add a rule in Tools > Context Shortcuts, using the exact command name.

    text,selection | Ctrl-K Ctrl-J | external:Format JSON

Commands require a single selection in text mode below the large-file
threshold. The original selection, UTF-8 input and UTF-8 output are
limited to 256 KiB each. The tool must write nonempty UTF-8 text without
NUL to standard output and exit successfully. Standard error is ignored.
A changed document, caret or selection invalidates the result. A failed
conversion leaves the source unchanged. Disabling the feature or
switching workspaces cancels the job and removes the output panel.


Workspace
---------
Choose File > Open Folder, then use Goto Anything to match relative
paths and append :42 to go to a line. Esc discards the read-only
preview. Ctrl+Alt+P (File > Switch Workspace) reopens one of the last
12 folders, keeping all open tabs and unsaved changes.

File > Watch Workspace checks paths, sizes and modification times every
two seconds in the background. Changes refresh the Side Bar and the
symbol index if enabled. Open buffers keep their edits. Use File > Refresh Folder for an
immediate rescan or when the size and timestamp have both been preserved.

Set WorkspaceExclude in the MadEdit section of madedit.cfg to a
semicolon-separated list of file or directory name patterns. Defaults
are .git;.svn;.hg;node_modules. Scans skip links and limit results to
25,000 files or the 16 MiB scan budget, whichever comes first.

The Side Bar shows files from the same list. Use View > Focus Side
Bar to move to the tree. Use the arrow keys to browse it, Space to
preview the selected file, Enter to open it and Esc to return to the
editor. The read-only preview shows the first 50 lines, up to 256
characters each. View > Side Bar toggles the pane.

Search the workspace
--------------------
In Search > Find/Replace in Files (Ctrl+Shift+F), choose Current
workspace. This read-only source searches the collected file list
across all roots. File filters apply to filenames. Exclude filters
can also match directory names. Workspace exclusions always apply.
The other sources still support replacement.

Open tabs take precedence over saved files. For other files, use
automatic encoding detection or select an encoding. The result tree
shows the folder label and path. Double-click a match to visit it.
Repeat the search after changing the workspace, document or disk file.

Text search skips binary and hex views. Hex search accepts byte patterns.
Both skip files above 4 MiB or at the configured large-file threshold.
The search stops at 10,000 matches or a 16 MiB result budget. Cancel
clears partial results. The status bar reports skips and limits.


Git status
----------
File > Git Status enables background status checks using Git on PATH.
The status bar shows the branch (or detached commit), number of changed
paths and the active file's state. For tracked changes the two letters
show the index and working tree, in that order. A dot means unchanged.
Renames count as a deletion and an addition. Ignored paths and submodule
changes are excluded from the total. Unsaved edits keep their tab star.
The status query disables external Git clean and process filters. Files
managed by those filters may show a different state from a terminal.
Reading Git blobs requires Git with the --no-lazy-fetch option.

The Side Bar marks added (A), modified (M), deleted (D), untracked (?),
ignored (i) and conflicting (!) paths. Deleted files are shown for
reference only. Opening a subfolder limits the tree to that folder.

Use File > Refresh Git Status to check immediately. The automatic poll
runs every three seconds. Status reports are limited to 25,000 entries
and 4 MiB of Git output. The editor works without Git.


Incremental diff
----------------
View > Incremental Diff toggles change marks for the active text file.
Use Diff Against Disk (the default), Diff Against Git HEAD or Diff Against
Git Index to select a baseline. Enable line numbers to see green additions,
blue edits and red deletion markers. Both views of a split tab show the
same changes. The comparison includes line endings and skips the BOM.

F8 and Shift+F8 move to the next and previous change. Alt+F8 opens
Preview Change for the block at the caret. Edit > Revert Change restores
that block to the chosen baseline in a single undoable edit. The editor
checks the baseline again before applying it. Reverting does not write
to disk or update the Git index.

The editor waits briefly after typing and periodically rechecks the
baseline. It compares up to 4 MiB and 100,000 lines per version, subject
to the editor size limits. An unavailable revision never stands for an
empty file.


Comparing versions
------------------
File > Compare Versions opens the diff viewer for a named text tab.
Choose Disk, Git HEAD, Git Index or Current Buffer independently on
either side. Git versions are raw blobs. All versions use the active
file encoding. A missing revision is reported as unavailable.

Use F7 or Shift+F7 in the viewer to move between changes. Go to Left
or Go to Right returns to a line in the current buffer. Recompare reads
the selected versions again. The comparison never saves or stages edits.
File > Diff Files still compares two separate files or tabs.


Source navigation
-----------------
Use @name in Goto Anything, Goto Symbol in Project, F12 for definitions
and Shift+F12 for references. Indexing covers C/C++, Python and the
JavaScript family including TypeScript. JS and TS can refer to one another.
TypeScript uses the existing JavaScript color rules. Results are lexical
candidates based on ASCII identifiers. Imports, dynamic receiver types,
interpolated strings and complex expressions are not fully resolved.


Diff Files
----------
Run File > Diff Files or search for Diff Files in the Command Palette.
Pick the left and right tabs, or choose a file from disk for either
side. In the Side Bar, select two files and choose Diff Files from the
context menu. An open file always uses its current editor text.

The read-only diff shows the source encodings, both line numbers and
line endings on changed lines. Press F7 or Shift+F7 to move between
changes. Place the caret on a line and use Go to Left or Go to Right.
Navigate Back returns to the original editing position. Esc cancels.
If a source changes, choose Recompare to update the view.

Comparison accepts text files up to 4 MiB each, subject to the existing
text and memory preferences. It limits decoded input to 16 MiB, lines
to 100,000 per side, the alignment trace to 2,000,000 entries and the
display to 4 MiB or 50,000 lines. A limit message means that no complete
comparison could be shown.
