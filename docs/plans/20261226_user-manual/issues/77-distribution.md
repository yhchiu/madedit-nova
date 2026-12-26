# 77 發行與離線安裝

[工作單地圖](../map.md) · [驗收規格](../spec.md)

直接前置為75、76。

接入 CMake、Autotools、資源與 README，整包可搬移，記錄建置及維護方式。

## 驗收

- [x] 驗證安裝後兩語言、圖片、範例、離線入口與源碼發行。檢查 Linux 和 Windows 裝載與桌面測試。

scripts/build.sh linux windows、建置腳本測試、Debian 10 執行階段及 Windows 7 匯入檢查通過。兩平台 help 完全相同。Linux 安裝版 F1 測試及 Wine 兩模式缺件提示通過。Autotools 可重建、安裝、移除手冊，make dist 解壓後重建相同內容。獨立 makefile 僅乾跑，macOS 未建置。
