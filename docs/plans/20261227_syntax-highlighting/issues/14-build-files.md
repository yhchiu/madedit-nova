# 14 CMake 與 Makefile

[工作單與進度](../map.md) · [效能限制與共同驗收](../spec.md) · [停止與通知](../spec.md#停止與通知)

直接前置為 07、08、09、10、11、12、13。

以專用規則取代 `CMakeLists.txt`、`Makefile` 的通用設定檔對應，加入 `.cmake`、`.mk`，檢查 `.mak` 相容性。保留其他 UNIX Configuration 使用者。

## 驗收

- [x] 開啟本專案 `CMakeLists.txt`、`cmake/mingw64.cmake` 和合成 Makefile，檢查變數、目標、命令、註解、續行與括號。語法切換不得改寫配方行首 Tab。
- [x] 確認安裝版和可攜版均可手動切換，重跑大量建置檔的開啟與捲動。完成 07–14 後對照起始版驗收第二階段。
- [x] 核對固定成本與功能相容性，效能樣本併入 [工作單 14 的本機量測](../spec.md#本輪適用方式)。

## 驗證紀錄

安裝版實開本專案 CMakeLists.txt 與 mingw64.cmake。安裝、可攜版的合成樣本驗證切換、另存與 Tab。Makefile 標記常見目標、指令、變數前綴，未解析命令內容。`.mak` 與 `.mk` 共用。01 至 14 為 39 至 52 份定義，22 個共同樣本切換規則，首屏差值中位數 −0.237 ms，16 MiB C++ −54.285 ms，三個檔首檢查均只重算一行。詳見進度表。

另以相同綁核方式執行 `python3 -B tests/syntax_stress.py build/syntax-local/14 build/syntax-local/14-stress.json`。12 個略大於 1 MiB 的樣本不回填 01。CMake、Makefile 首屏各 103.023、121.171 ms，捲動 P95 各 13.518、7.296 ms。長管線、長型別分別為 22.124、24.035 ms。最慢互動 P95 為 C++ 檔首跨行註解復原 101.469 ms。

14 量測快照為 `6fdb6f9`。審查後修正舊語法設定繼承、Makefile 主檔名回退、JSONC 摺疊及 Git Ignore 行首處理。依一次量測時程，修正後的版本納入 19。

複審後，只有原本使用既有語法的對應檔案會繼承其編輯偏好。以實檔驗證 Makefile、.mak、CMakeLists.txt、tsconfig.json 與原為純文字的 .mk、GNUmakefile、.cmake、.jsonc 在相反的縮排和清理設定下均符合預期。
