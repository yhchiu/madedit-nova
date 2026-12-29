# 07 獨立 TypeScript 規則與相容性

[工作單與進度](../map.md) · [效能限制與共同驗收](../spec.md) · [停止與通知](../spec.md#停止與通知)

直接前置為 06。

加入 TypeScript 的 `.ts`、`.mts`、`.cts`，涵蓋 `.d.ts`。補基本型別、`type`、`interface`、`keyof`、`readonly`、`infer`、`satisfies` 等。記錄 `.tsx` 過渡期的規則與限制，JSX 和 TSX 的真正混合上色由 22 處理。

## 驗收

- [x] 驗證現有 JavaScript 個人配色、語言偏好、情境快捷鍵及片段在語法拆分後的相容處理。保留既有檔案與舊鍵，禁止靜默覆寫。檢查 `MadSymbolNavigation`、`MadSymbolIndex`、`MadFolding`、`MadCompletion` 使用的語法名稱與副檔名。
- [x] 開啟同一組 JS 與 TS 檔，驗證手動切換、既有跨檔符號查找與摺疊。與原 JavaScript 規則比對泛型、長型別宣告及編輯延遲。
- [x] 核對固定成本與功能相容性，效能樣本併入 [工作單 14 的本機量測](../spec.md#本輪適用方式)。

## 驗證紀錄

TypeScript 的前四群沿用 JavaScript 配色，未設定時讀取舊屬性、各欄偏好、快捷鍵與片段，寫入仍用新標題。保留跨分頁補全與符號索引，新增 mts、cts。`.tsx` 暫用 JavaScript。Release 的 symbols、syntax-resources、wxgtk-syntax、wxgtk-integration 通過，含 JS 查 TS 定義、回查及個人設定。長型別壓力樣本併入 14。

獨立審查後分離 JavaScript 繼承值與 TypeScript 覆寫。重設儲存清理時會預覽並警告繼承的全文清理，能明確保留與舊值相同的設定。補測 object 型別、跨語法補全與兩種摺疊。整合測試首次逾時，直接執行與原 CTest 複查均通過。雙語手冊與按鍵檢查通過。

25 審查後補測開啟中的 TypeScript、JSX、TSX、Markdown 及 Vue。變更 JavaScript 配色時同步預覽各個沿用者，已儲存的個人配色及同一對話框中的明確覆寫優先。儲存和取消後依實際設定還原，確認開啟中的配色與重開一致。

複審後另驗證先瀏覽子語法、修改後復原至原值、再更新父語法。清除未修改草稿的過期預覽，確認重新選取子語法及單獨儲存數字樣式不會帶回舊字串色。
