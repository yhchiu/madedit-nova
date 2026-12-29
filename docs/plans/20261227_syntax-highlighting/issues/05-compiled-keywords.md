# 05 更新 C/C++、Java 與 C#

[工作單與進度](../map.md) · [效能限制與共同驗收](../spec.md) · [停止與通知](../spec.md#停止與通知)

直接前置為 02。

補 C++ 的 `constexpr`、`nullptr`、`decltype`、`noexcept`、概念與協程，Java 的 `enum`、`record`、`sealed`、`permits`、模組，以及 C# 的 `var`、`async`、`await`、`record`、`required`、`nameof`。保留既有共用 C/C++ 定義。

## 驗收

- [x] 整合測試覆蓋前置處理、多行註解、字串、泛型及相近識別字。分辨保留字和有條件使用的詞彙，列出無法精確區分的情況。
- [ ] 比較大型原始碼的首次載入、局部修改及註解跨行重算，檢查 C/C++ 導覽、摺疊及舊配色。
- [ ] 核對固定成本與功能相容性，效能樣本併入 [工作單 14 的本機量測](../spec.md#本輪適用方式)。

## 驗證紀錄

預處理、跨行註解、字串、泛型與相近名稱通過安裝測試。保留 C/C++ 共用標題與第一配色群。Java 的 record、sealed、模組詞及 C# 的 var、required 等按詞形標示，不能判定宣告位置。symbols 與 wxgtk-integration 通過，涵蓋導覽及摺疊。
獨立審查後驗證 Java open、yield 沿用方法配色。
