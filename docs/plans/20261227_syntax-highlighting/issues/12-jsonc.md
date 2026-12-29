# 12 JSONC 與特定 JSON 檔名

[工作單與進度](../map.md) · [效能限制與共同驗收](../spec.md) · [停止與通知](../spec.md#停止與通知)

直接前置為 06。

獨立支援 `.jsonc` 的行與區塊註解。僅對可明確辨識的設定檔名稱套用例外，列出清單與優先順序。一般 `.json` 和 JSON Lines 保持 JSON 規則。

## 驗收

- [x] 測試 `tsconfig.json`、普通 `settings.json`、`package.json`、含斜線的字串、跳脫符號、跨行註解與數值。不得將所有 `.json` 一律視為 JSONC。
- [x] 比較大型 JSON、JSONC 的開檔及輸入，驗證命名例外不會讓普通檔案多做內容掃描。
- [ ] 核對固定成本與功能相容性，效能樣本併入 [工作單 14 的本機量測](../spec.md#本輪適用方式)。

## 驗證紀錄

只有完整檔名 tsconfig.json、jsconfig.json（不分大小寫）優先使用 JSONC。個人 json 副檔名表優先，即使仍指定 JSON。其餘 JSON、JSON Lines 維持原狀。不掃描內容，已測斜線、跳脫、跨行註解、指數與反例。
