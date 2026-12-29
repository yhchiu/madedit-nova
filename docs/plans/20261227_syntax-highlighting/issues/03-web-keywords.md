# 03 更新 JavaScript、HTML 與 CSS

[工作單與進度](../map.md) · [效能限制與共同驗收](../spec.md) · [停止與通知](../spec.md#停止與通知)

直接前置為 02。

補 JavaScript 的 `let`、`async`、`await`、`yield`、`export`，HTML 的 `main`、`nav`、`article`、`video`、`canvas`，以及 CSS 的 Flexbox、Grid、`gap` 和常用計算函式。同步檢查 JavaScript in HTML 的共用詞彙。

## 驗收

- [x] 在 `.js`、`.mjs`、`.cjs`、HTML 和 CSS 樣本核對新舊詞彙、屬性值、識別字邊界、註解和字串，保留既有配色群組編號。
- [x] 比較較大關鍵字表的啟動、首次開檔與重繪。反引號插值與內嵌語言另由第四階段驗證。
- [x] 核對固定成本與功能相容性，效能樣本併入 [工作單 14 的本機量測](../spec.md#本輪適用方式)。

## 驗證紀錄

安裝樣本驗證 JS 三種副檔名、HTML、CSS 及個人對應的 JavaScript in HTML。沿用既有群組，CSS 啟用引號，`repeat` 保留原值群組，`flex` 視為屬性。樣板插值另評估。
獨立審查後，CSS 設定反斜線跳脫並驗證下一行。var 維持第一群組，帶單位數字整體視為數字。只有 CSS 啟用既有的引號掃描。HTML summary 保留屬性配色。
