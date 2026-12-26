# Editing the MadEdit manual

Run `python3 scripts/manual.py build/help` from the checkout and open [English](en/00-start.md) or [繁體中文](zh-TW/00-start.md) as `build/help/<language>/index.html`. Run `python3 tests/manual.py` to check the converter. Use a dedicated output directory.

Each NN-topic.md starts with one # title. File order sets the contents. Use ## for sections, one paragraph per line, blank lines between paragraphs, hyphen lists, fenced code, inline backticks and simple pipe tables. For chapter links use the local Markdown filename. Put shared screenshots in images and samples in examples. Link them with relative paths, for example `../images/selection.png`. The converter escapes HTML and rejects external links and missing files. Use plain UTF-8 text for menu paths and keys.

Run `python3 scripts/manual-keys.py` after changing the command table, default keys, navigation overrides or Traditional Chinese catalog. Commit both generated 90-keys.md files. Use `--check` to detect drift. Review dialog and mouse handlers separately for 89-input.md.

## Reproducing the tour

Use a Linux package built from this checkout, a C compiler, pkg-config, GTK 3 development files, Xvfb, xauth and xdotool. Run `sh scripts/manual-capture.sh dist/linux-x86_64 build/help-images` from the checkout. The script uses a temporary profile and example copy, and captures unmodified X11 client windows with GDK. The extra bindings in that profile only automate menu selection. Inspect each PNG for content, legibility and private data before copying into images. Check both editions against the resulting states.

## Packaging

Add each new source page and shared asset to makefiles/manual.mk for Autotools. Reference each asset from the manual so the offline converter copies it. For a new asset type update the CMake installation patterns. Inspect the installed help tree and run tests/manual-smoke.sh with the Linux package directory.
