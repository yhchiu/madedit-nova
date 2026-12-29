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

Choose View → Syntax Type to change highlighting, brace matching, comments and snippets for the current file. On opening a file the editor tries the extension, first line and filename, then falls back to Plain Text. Personal mappings take priority within each step. The names tsconfig.json and jsconfig.json select JSONC ahead of the bundled .json rule. A personal .json rule still takes priority.

- TypeScript covers .ts (including .d.ts), .mts and .cts. JSX and TSX add tags and expressions to JavaScript and TypeScript respectively. Plain .js and .ts stay in script mode.
- PowerShell covers .ps1, .psm1 and .psd1. Other languages include Rust (.rs), Go, Kotlin (.kt and .kts), Swift, Dart, R, Zig and .zon. Shell scripts include .bash, .zsh, .ksh and startup files such as .bashrc. Gemfile and Rakefile use Ruby.
- TOML, INI and JSONC have separate rules. Choose INI manually for a .cfg file when appropriate. JSON Lines (.jsonl and .ndjson) and .geojson share JSON. Makefile covers Makefile, GNUmakefile, .mak and .mk. CMake covers CMakeLists.txt and .cmake.
- Dockerfile also covers Containerfile, Dockerfile.dev, Dockerfile.prod, Dockerfile.test and Containerfile.dev. Dotenv recognizes .env and the suffixes .local, .production, .development, .test, .example and .staging. The file .env.json uses JSON. Git Ignore covers .gitignore and .dockerignore. Highlighting does not expand variables or evaluate ignore rules.
- SCSS, Sass, Less, GraphQL (.graphql and .gql), Terraform (.hcl, .tf and .tfvars), Protocol Buffers (.proto) and SystemVerilog (.sv and .svh) have separate rules. The .v extension keeps Verilog. Log highlights levels. CSV and TSV recognize quoted fields across lines without alternating column colors.

## Existing settings and limits

Until you set your own colors, context shortcuts or snippets, TypeScript, JSX and TSX use JavaScript settings. INI inherits Windows Registry File, JSONC inherits JSON, and Makefile and CMake inherit UNIX Configuration. Editing preferences carry over for files that used these older rules, including .ts, .jsx, .tsx, .ini, the two JSON project names, Makefile, .mak and CMakeLists.txt. Check trim and indentation options before saving.

Choose [Full highlighting](75-performance.md) for the following lexical features. Rust supports raw strings with up to 255 hash marks and comments nested up to 255 levels. Complex generics can look like tags. JSX and TSX track up to four alternating tag and expression contexts, with 31 tag levels or 15 nested braces per context. Vue and Svelte support basic template expressions and script or style sections in JavaScript, TypeScript, CSS, SCSS, Sass or Less. Unknown section languages use plain text.

Markdown recognizes js, javascript, ts, typescript, c, cpp, c++, py and python after a fence. Unknown or missing labels keep the fence color. Use at most three leading spaces and close with the same marker at least as many times. Fence lookahead stops at 4096 characters. Inline code, bold and links are limited to short single lines. Keep trailing spaces if you use two spaces for a line break.

To use exact matches, put # madedit-list-v2 on the first line of your personal firstline.list or filename.list. Use @bash for an interpreter in the first list or =Dockerfile.dev for a complete filename in the second. Follow the key with whitespace and the .syn filename. Unversioned lists keep substring and filename stem matching.

In Tools → Syntax Highlighting Settings... select a syntax and an element. Adjust foreground, background, bold, italic and underline. Use Other Color for a custom color. Load retrieves a scheme, Save stores a named scheme and Delete removes a custom one. Starred schemes are protected. Confirm with OK. In the syntax folder, .syn files define syntax, .sch files store schemes and extension.list, firstline.list and filename.list supply detection rules. Back up before customizing, restart and verify with a sample.
