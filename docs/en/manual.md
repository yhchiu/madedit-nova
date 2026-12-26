# Maintain the offline manual

[Documentation](../README.md) · [繁體中文](../zh-TW/manual.md)

The [manual index](../manual/README.md) links to the English and Traditional Chinese chapters. CMake builds both editions with `madedit-nova`. To preview them without compiling the editor, run the following from the checkout with Python 3.8 or later. Use a dedicated output directory.

```sh
python3 scripts/manual.py build/help
python3 scripts/manual-keys.py --check
python3 tests/manual.py
```

Open `build/help/en/index.html` or `build/help/zh-TW/index.html`. Check the language switch and use browser Find to search an entire edition. The installed pages work offline without Python or a web server.

## Update a chapter

1. Use the same `NN-topic.md` filename in both language directories. File order sets the contents. Give each file one `#` title and use `##` for sections. Update the index in both languages.
2. Put each paragraph on one line and separate paragraphs with blank lines. Use UTF-8 text, hyphen lists, fenced code, inline backticks and simple pipe tables. Link to other chapters by filename. Link to shared assets with relative paths such as `../images/split.png`. The converter escapes HTML and rejects external links and missing files.
3. When commands, default keys, navigation overrides or the Traditional Chinese catalog change, run `python3 scripts/manual-keys.py` and commit both generated `90-keys.md` files. Review dialog and mouse behavior separately for `89-input.md`.

## Capture the illustrated tour

Use a [Linux build](build.md), a C compiler, pkg-config, GTK 3 development files, Xvfb, xauth and xdotool.

```sh
sh scripts/manual-capture.sh dist/linux-x86_64 build/help-images
```

The script uses a temporary profile and a copy of the examples. It captures X11 client windows with GDK. The extra shortcuts automate menu selection. Check each PNG for accuracy, legibility and private data before copying it into `docs/manual/images/`. Verify both editions against the pictures.

## Check the installed copy

List every new chapter and asset in [the Autotools manifest](../../makefiles/manual.mk). Reference each asset from a chapter so the converter copies it. For new file types update the patterns in [CMakeLists.txt](../../CMakeLists.txt). Inspect the installed `help/` directory and run `sh tests/manual-smoke.sh dist/linux-x86_64` to check the F1 launcher.
