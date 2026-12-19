# 07 統一跳行與跨檔導覽歷史

[工作地圖](../map.md) · [共用規格](../spec.md)

直接前置為[02](02-commands.md)、[06](06-regions.md)。

整合 `OnSearchGoToLine`、`GoToLine`、`SetCaretPosition` 與跨檔搜尋結果跳轉。區分預覽、確認及歷史重訪，記錄文件與定位點。將後退、前進放進指令清單。

## 驗收條件

- [x] Ctrl+G 保留從 1 起算的邏輯行、十進位與 `0x` 輸入及越界處理。保留原本按位元組位置跳轉的獨立指令。
- [x] 跨檔 A → B → C 可依序後退與前進。從 B 跳往 D 會清除舊的前進分支。略過無法重開的目標。預覽、重訪和一般游標移動不新增歷史。

## 測試

單元測試歷史分支、相同位置去重及關閉文件。GUI 測試啟閉 `RecordCaretMovements`，確認後退不會復原文字，取消預覽不污染 Undo 或歷史。

Linux CTest 3/3 通過。以安裝版驗證 Ctrl+G 輸入 0x2 後在第二行編輯、復原及 Ctrl+Shift+G。另以四份草稿測試跨檔歷史，涵蓋 RecordCaretMovements 開啟與關閉。
