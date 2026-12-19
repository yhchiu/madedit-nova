# 02 共用選單、快捷鍵與指令面板的執行入口

[工作地圖](../map.md) · [共用規格](../spec.md)

可直接開始。

從 `CommandTable`、`MadKeyBindings` 取得穩定識別、翻譯名稱、現行鍵位和可執行狀態。讓新指令沿用既有選單事件或編輯命令，先處理導覽相關的鍵位覆寫。

## 驗收條件

- [x] 同一指令從選單與鍵盤執行一次，無文件或不適用的編輯模式會停用相關項目。辨識及執行不依賴顯示語言。
- [x] 預設保留 MadEdit 和使用者鍵位。可選用 Sublime 導覽鍵位，套用前列出衝突，可還原。新功能就緒時才加入相應按鍵。

## 測試

單元測試檢查重複識別、覆寫順序與停用狀態。整合測試確認預設 Ctrl+P 保留列印，自訂鍵位在切換配置及重開後仍保留。

Linux wxGTK 的 `wxgtk-integration` 已檢查指令識別唯一性、編輯器與選單執行、覆寫優先序、無文件及 Hex 模式。安裝版 `wxgtk-smoke` 已用自訂 Ctrl+W 測試取消、套用、重啟和還原，並核對 Ctrl+P 仍對應列印。從 Tools 選取 Sublime Navigation Shortcuts，可用 Ctrl+W 關閉、Ctrl+PgUp / Ctrl+PgDn 切換分頁。個人設定仍由原本的鍵位編輯器管理。

審查追加的整合測試已核對 Word Count 與 Convert File Encoding 原名、唯讀及無選取的停用狀態，以及非空 Hex 文件中可使用 Tab、選取刪除，且不提供文字換行轉換、退格及切換插入模式。
