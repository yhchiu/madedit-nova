# Encodings, line endings and syntax colors

## Decode before converting

Choose the source encoding from View → Encoding → All Encodings or the recent list. This reinterprets existing bytes. If a legacy file looks garbled, get the original text readable first. Then choose the destination in Tools → Convert File Encoding... Choose None for additional character conversion unless you need it. Save separately and reopen to check punctuation, unusual characters and the file header. Legacy encodings may lose characters. The General default encoding applies to new files and detection failures.

Tools → Has Unicode BOM (Byte-Order Mark) → Add/Remove BOM toggles the signature for applicable Unicode files. In Hex check the beginning of UTF-8 files for EF BB BF. Follow the requirements of the program receiving the file.

Tools → Convert Chinese Char offers separate file and clipboard operations for Simplified to Traditional Chinese, the reverse, Japanese Kanji to either form and Chinese to Japanese Kanji. Test a small clipboard sample first. Many-to-one mappings can change names or meaning.

## Visual wrapping and stored breaks

Under View → Word Wrap, No Wrap (Ctrl+Q), Wrap By Window (Ctrl+W) and Wrap By Column (Ctrl+E) control display. Set the column width under Options → Edit. View → Line Numbers and Markers → Show End Of Line reveals stored breaks.

- To convert existing endings choose Tools → NewLine Char (File Format) and CRLF (DOS, 0D0A), LF (UNIX, 0A) or CR (MAC, 0D).
- To choose what Enter inserts next, use Tools → Press Enter to Insert NewLine Char.
- To store visual breaks, set the window width or column count and choose Edit → Advanced → WordWraps To NewLine Chars. Select part first or apply to the entire file. The reverse command, NewLine Chars To WordWraps, needs a selection. It removes breaks between adjacent nonempty lines. Check for words that now run together.

## Syntax and color schemes

Detection tries extension, first line and filename, with plain text as fallback. Use View → Syntax Type to switch manually, for example to Markdown, JSON, YAML, Python or C/C++. TypeScript covers .ts, .d.ts, .mts and .cts. It inherits JavaScript colors, context shortcuts and snippets until you set its own. Files ending in .ts also retain JavaScript editing preferences. JSX (.jsx) and TSX (.tsx) highlight tags and expressions using JavaScript and TypeScript rules respectively. Both keep existing JavaScript preferences unless overridden. Syntax also affects matching braces, comments and snippets.

In Tools → Syntax Highlighting Settings... select a syntax and an element. Adjust foreground, background, bold, italic and underline. Use Other Color for a custom color. Load retrieves a scheme, Save stores a named scheme and Delete removes a custom one. Starred schemes are protected. Confirm with OK. In the syntax folder, .syn files define syntax, .sch files store schemes and extension.list, firstline.list and filename.list supply detection rules. Back up before customizing, restart and verify with a sample.
