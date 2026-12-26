# Explicit file lists keep private files out of source archives and installs.
manual_assets = examples/commands.txt examples/data/stock.json \
	examples/demo.mad-project examples/keys.txt \
	examples/personal.ini examples/src/report.py \
	images/batch.png images/change.png \
	images/hex.png images/palette.png \
	images/performance.png images/search.png \
	images/selections.png images/split.png \
	images/symbol.png manual.css
manual_files = en/index.html zh-TW/index.html $(manual_assets)
manual_sources = docs/manual/README.md docs/manual/en/00-start.md \
	docs/manual/en/05-tour.md docs/manual/en/10-files.md \
	docs/manual/en/20-edit.md docs/manual/en/25-format.md \
	docs/manual/en/30-search.md docs/manual/en/35-automation.md \
	docs/manual/en/40-workspace.md docs/manual/en/45-compare.md \
	docs/manual/en/50-display.md docs/manual/en/60-settings.md \
	docs/manual/en/65-tools.md docs/manual/en/70-examples.md \
	docs/manual/en/75-performance.md docs/manual/en/80-faq.md \
	docs/manual/en/89-input.md docs/manual/en/90-keys.md \
	docs/manual/zh-TW/00-start.md docs/manual/zh-TW/05-tour.md \
	docs/manual/zh-TW/10-files.md docs/manual/zh-TW/20-edit.md \
	docs/manual/zh-TW/25-format.md docs/manual/zh-TW/30-search.md \
	docs/manual/zh-TW/35-automation.md docs/manual/zh-TW/40-workspace.md \
	docs/manual/zh-TW/45-compare.md docs/manual/zh-TW/50-display.md \
	docs/manual/zh-TW/60-settings.md docs/manual/zh-TW/65-tools.md \
	docs/manual/zh-TW/70-examples.md docs/manual/zh-TW/75-performance.md \
	docs/manual/zh-TW/80-faq.md docs/manual/zh-TW/89-input.md \
	docs/manual/zh-TW/90-keys.md
