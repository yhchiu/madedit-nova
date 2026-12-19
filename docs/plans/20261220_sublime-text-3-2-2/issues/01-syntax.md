# 01 加入 Markdown、JSON、YAML 語法

[工作地圖](../map.md) · [共用規格](../spec.md)

可直接開始。

沿用 `syntax/` 的 `.syn` 格式及 `extension.list`。檢查 `MadSyntax` 現有的字串、註解與範圍規則，補足辨識這三類檔案所需的最小規則。同步更新 `syntax/Makefile.am` 及納入版本控制的 `syntax/Makefile.in`，確認 CMake 安裝結果。

## 驗收條件

- [x] `.md`、`.markdown` 的標題及圍欄程式碼，`.json` 的字串、數值及常值，`.yaml`、`.yml` 的鍵、字串及註解均能辨識和上色。第一版提供上色，語法驗證留待後續。
- [x] 選單可手動切換這三種語法。打包後從乾淨設定啟動仍會自動選用，既有 C++ 與純文字辨識不變。

## 測試

整合測試用含繁中、跳脫引號、字串內 `#`、跨行圍欄的短檔檢查語法和分色範圍。執行安裝後的程式，逐一開啟五種副檔名。

Linux wxGTK 以 CMake 安裝到隔離目錄後，`wxgtk-integration` 驗證五個副檔名、C++、純文字、逐字分色和選單切換，`wxgtk-smoke` 用安裝版逐一開檔並正常關閉。Autotools 的 `make -C syntax install` 也已比對三份規則和對照表。上色以行首井字標題、三個反引號或波浪號圍欄及一般 YAML 鍵值為範圍。
