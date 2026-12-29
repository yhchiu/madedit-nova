# 25 完整回歸、手冊與發行驗收

[工作單與進度](../map.md) · [效能限制與共同驗收](../spec.md) · [停止與通知](../spec.md#停止與通知)

直接前置為 22、23、24。

依[專案測試說明](../../../zh-TW/testing.md)執行 Linux 及 Windows 目標的完整 CTest，核對 CMake、Autotools、安裝版與可攜版。確認每份語法均隨套件安裝，個人語法及配色升級後仍可使用。檢查選單項目及指令範圍，包括使用者額外定義。

## 驗收

- [x] 更新[繁中](../../../manual/zh-TW/25-format.md)與[英文](../../../manual/en/25-format.md)手冊，列出新類型、沿用規則、檔名例外、切換方式及已知限制。執行 `python3 tests/manual.py` 和 `python3 scripts/manual-keys.py --check`。
- [x] 比較四次本機量測及各類型最差差值，記明未測限制。Wine 與原生 Windows 結果分列。不自動發布。
- [x] 核對固定成本與功能相容性，效能樣本併入 [工作單 25 的本機量測](../spec.md#本輪適用方式)。

## 驗證紀錄

- Linux x86-64 Release 的 CTest 21/21，含 Debian 10 執行環境、安裝目錄與可攜設定、個人語法、配色、選單、Hot Exit 及一般編輯。另加巢狀標籤和大圍欄案例後重跑語法與整合測試均通過。145 份合成個人定義讓清單超過 200 項，驗證所有標題與 ID 唯一，切換第 199、200 及最後一項。超過保留範圍的項目用 wxWidgets 自動配置指令 ID。
- Windows x86-64 MinSizeRel 交叉編譯，CTest 4/4。Wine 的 Windows 7 SP1 與 Windows 8 模式分別檢查安裝版的 PowerShell 自動辨識及選單切換，另驗證可攜設定與舊設定匯入。未在原生 Windows 或 macOS 實測。
- Autotools 獨立建置、make check、暫存安裝及 make dist 通過。首次圖形檢查在沙箱內無法連線，改用私有 Xvfb 通過。核對兩個 CMake 安裝目錄、Autotools 安裝與原始碼封裝的 70 份定義、3 份清單和 3 份配色，均與來源逐位元組相同。已補齊原始碼封裝中的語法測試檔。
- 在獨立建置目錄執行封裝與 tests/package.sh。Linux DEB 與可攜 tar.gz、Windows NSIS 安裝程式與可攜 ZIP 均通過。Wine 另驗證覆蓋安裝和移除時保留使用者設定與個人語法。未發布或取代現有發行檔。
- 雙語手冊、按鍵、建置腳本、版本、模擬發布與效能工具自測均通過。四份報表的快照身分、共同樣本、10,496 項讀值都通過比較器驗證。25 另有 36 個壓力樣本及 16 組額外互動。完整結果見下方。

[四輪比較與補充量測](../performance.md)
