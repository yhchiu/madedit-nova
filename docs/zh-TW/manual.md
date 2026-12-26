# 維護離線手冊

[文件目錄](../README.md) · [English](../en/manual.md)

[手冊目錄](../manual/README.md)列出英文與繁體中文章節。CMake 建置 `madedit-nova` 時會一併產生兩種語言的手冊。若只想預覽手冊，請在專案根目錄使用 Python 3.8 以上版本執行下列指令，並指定專用的輸出目錄。

```sh
python3 scripts/manual.py build/help
python3 scripts/manual-keys.py --check
python3 tests/manual.py
```

開啟 `build/help/en/index.html` 或 `build/help/zh-TW/index.html`，檢查語言切換連結，並試用瀏覽器的「尋找」搜尋整本手冊。安裝後可直接離線閱讀，無須 Python 或網頁伺服器。

## 更新章節

1. 兩種語言的目錄使用相同的 `NN-topic.md` 檔名。檔名決定章節順序，每篇以一個 `#` 標題開頭，分節使用 `##`。請同步更新雙語目錄。
2. 每段寫在同一行，段落間留空行。使用 UTF-8 文字、連字號清單、圍欄程式碼區塊、反引號行內程式碼和簡單表格。其他章節以檔名連結，共用資源則用相對路徑，例如 `../images/split.png`。轉換程式會將 HTML 視為純文字，遇到外部連結或缺檔會報錯。
3. 若修改指令表、預設按鍵、導覽快捷鍵或繁中翻譯，請執行 `python3 scripts/manual-keys.py`，並提交兩份自動產生的 `90-keys.md`。對話框與滑鼠操作請另行核對 `89-input.md`。

## 擷取圖解實作畫面

準備 [Linux 建置版本](build.md)、C 編譯器、pkg-config、GTK 3 開發套件、Xvfb、xauth 和 xdotool。

```sh
sh scripts/manual-capture.sh dist/linux-x86_64 build/help-images
```

腳本會使用暫時的個人設定和範例副本，以 GDK 擷取 X11 視窗。額外的快捷鍵用來自動選取選單項目。將 PNG 複製到 `docs/manual/images/` 前，請逐張確認內容正確、清晰且無私人資料，再對照兩種語言的操作步驟。

## 檢查安裝結果

在 [Autotools 清單](../../makefiles/manual.mk)列出新增的章節和共用資源。每個資源都要由章節引用，轉換程式才會複製。新增檔案類型時請更新 [CMakeLists.txt](../../CMakeLists.txt) 的安裝規則。檢查安裝後的 `help/` 目錄，並執行 `sh tests/manual-smoke.sh dist/linux-x86_64` 驗證 F1 能開啟手冊。
