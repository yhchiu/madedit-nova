# 07 獨立 TypeScript 規則與相容性

[工作單與進度](../map.md) · [效能限制與共同驗收](../spec.md) · [停止與通知](../spec.md#停止與通知)

直接前置為 06。

加入 TypeScript 的 `.ts`、`.mts`、`.cts`，涵蓋 `.d.ts`。補基本型別、`type`、`interface`、`keyof`、`readonly`、`infer`、`satisfies` 等。記錄 `.tsx` 過渡期的規則與限制，JSX 和 TSX 的真正混合上色由 22 處理。

## 驗收

- [ ] 驗證現有 JavaScript 個人配色、語言偏好、情境快捷鍵及片段在語法拆分後的相容處理。保留既有檔案與舊鍵，禁止靜默覆寫。檢查 `MadSymbolNavigation`、`MadSymbolIndex`、`MadFolding`、`MadCompletion` 使用的語法名稱與副檔名。
- [ ] 開啟同一組 JS 與 TS 檔，驗證手動切換、既有跨檔符號查找與摺疊。與原 JavaScript 規則比對泛型、長型別宣告及編輯延遲。
- [ ] 核對固定成本與功能相容性，效能樣本併入 [工作單 14 的本機量測](../spec.md#本輪適用方式)。
