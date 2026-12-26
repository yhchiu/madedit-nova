# MadEdit Nova 使用手冊 · User manual

在主視窗按 F1 或選「求助 → 使用手冊」開啟離線版。用瀏覽器的「尋找」查整本，或從下表閱讀 Markdown 原文。

Press F1 in the main window or choose Help → User Manual for the offline edition. Use Find in your browser to search the whole manual, or open a chapter below.

| 繁體中文 | English |
| --- | --- |
| [MadEdit Nova 使用手冊](zh-TW/00-start.md) | [MadEdit Nova user manual](en/00-start.md) |
| [圖解實作 · 重新命名函式並檢查差異](zh-TW/05-tour.md) | [Illustrated tour · rename a function and inspect the changes](en/05-tour.md) |
| [檔案、分頁與列印](zh-TW/10-files.md) | [Files, tabs and printing](en/10-files.md) |
| [文字、區塊與十六進位編輯](zh-TW/20-edit.md) | [Text, column and hexadecimal editing](en/20-edit.md) |
| [編碼、換行與語法配色](zh-TW/25-format.md) | [Encodings, line endings and syntax colors](en/25-format.md) |
| [尋找、取代與跳轉](zh-TW/30-search.md) | [Search, replace and navigate](en/30-search.md) |
| [補全、片段、摺疊與巨集](zh-TW/35-automation.md) | [Completions, snippets, folding and macros](en/35-automation.md) |
| [資料夾、專案與側欄](zh-TW/40-workspace.md) | [Folders, projects and the Side Bar](en/40-workspace.md) |
| [檔案比較、Git 與還原差異](zh-TW/45-compare.md) | [File comparison, Git and reverting changes](en/45-compare.md) |
| [顯示、視圖與分頁群組](zh-TW/50-display.md) | [Display, views and tab groups](en/50-display.md) |
| [選項、偏好層級與復原](zh-TW/60-settings.md) | [Options, preference layers and recovery](en/60-settings.md) |
| [專案建置與外部文字命令](zh-TW/65-tools.md) | [Project builds and external text commands](en/65-tools.md) |
| [動手做一個小專案](zh-TW/70-examples.md) | [Try a small project](en/70-examples.md) |
| [效能調校與大型檔案](zh-TW/75-performance.md) | [Performance and large files](en/75-performance.md) |
| [常見問題與故障排除](zh-TW/80-faq.md) | [Troubleshooting by symptom](en/80-faq.md) |
| [局部按鍵、滑鼠與個人快捷鍵](zh-TW/89-input.md) | [Local keys, mouse and custom bindings](en/89-input.md) |
| [選單、指令與快捷鍵對照](zh-TW/90-keys.md) | [Menu commands and keyboard reference](en/90-keys.md) |

## Editing the manual

Run `python3 scripts/manual.py build/help` from the checkout and open `build/help/zh-TW/index.html` or `build/help/en/index.html`. Use a dedicated output directory. Run `python3 tests/manual.py` to check the chapter lists, keys, local links and assets.

Each NN-topic.md starts with one # title. File order sets the contents. Use ## for sections, one paragraph per line, blank lines between paragraphs, hyphen lists, fenced code, inline backticks and simple pipe tables. For chapter links use the local Markdown filename. Put shared screenshots in images and samples in examples. Link them with relative paths, for example `../images/selection.png`. The converter escapes HTML and rejects external links and missing files. Use plain UTF-8 text for menu paths and keys.

Run `python3 scripts/manual-keys.py` after changing the command table, default keys, navigation overrides or Traditional Chinese catalog. Commit both generated 90-keys.md files. Use `--check` to detect drift. Review dialog and mouse handlers separately for 89-input.md.

## Reproducing the tour

Use a Linux package built from this checkout, a C compiler, pkg-config, GTK 3 development files, Xvfb, xauth and xdotool. Run `sh scripts/manual-capture.sh dist/linux-x86_64 build/help-images` from the checkout. The script uses a temporary profile and example copy, and captures unmodified X11 client windows with GDK. The extra bindings in that profile only automate menu selection. Inspect each PNG for content, legibility and private data before copying into images. Check both editions against the resulting states.

## Packaging

Add each new source page and shared asset to makefiles/manual.mk for Autotools. Reference each asset from the manual so the offline converter copies it. For a new asset type update the CMake installation patterns. Inspect the installed help tree and run tests/manual-smoke.sh with the Linux package directory.
