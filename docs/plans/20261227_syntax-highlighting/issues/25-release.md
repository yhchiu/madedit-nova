# 25 完整回歸、手冊與發行驗收

[工作單與進度](../map.md) · [效能限制與共同驗收](../spec.md) · [停止與通知](../spec.md#停止與通知)

直接前置為 22、23、24。

依[專案測試說明](../../../zh-TW/testing.md)執行 Linux 及 Windows 目標的完整 CTest，核對 CMake、Autotools、安裝版與可攜版。確認每份語法均隨套件安裝，個人語法及配色升級後仍可使用。檢查選單項目及指令範圍，包括使用者額外定義。

## 驗收

- [ ] 更新[繁中](../../../manual/zh-TW/25-format.md)與[英文](../../../manual/en/25-format.md)手冊，列出新類型、沿用規則、檔名例外、切換方式及已知限制。執行 `python3 tests/manual.py` 和 `python3 scripts/manual-keys.py --check`。
- [ ] 比較四次本機量測及各類型最差差值，記明未測限制。Wine 與原生 Windows 結果分列。不自動發布。
- [ ] 核對固定成本與功能相容性，效能樣本併入 [工作單 25 的本機量測](../spec.md#本輪適用方式)。
