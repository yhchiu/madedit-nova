# 檔案比較、Git 與還原差異

## 不同檔案

File → Diff Files... 分別選左右分頁或磁碟檔案，也可在側欄選兩檔後從快顯選單比較。已開啟的檔案以編輯內容為準。唯讀結果顯示兩邊編碼、行號和變更行尾。用 F7、Shift+F7 巡覽。停在一行選 Go to Left 或 Go to Right 跳回來源，Navigate Back 返回原位。來源變動後按 Recompare，Esc 關閉。

## 儲存庫狀態

系統能從 PATH 找到 Git 時，File → Git Status 開啟背景查詢，約每三秒更新。用 Refresh Git Status 立即查。狀態列顯示分支或分離的提交、變更路徑數與目前檔案狀態。追蹤檔的兩碼依序表示暫存區和工作樹，點表示未變。分頁星號另指未存修改。

側欄 A 新增、M 修改、D 刪除、? 未追蹤、i 忽略、! 衝突。已刪除項目只能參考。重新命名按刪除和新增計，忽略項和子模組變化不列入總數。背景查詢停用外部 clean 與 process 過濾器，結果可能與終端機不同。

## 同一文件的版本

具名文字分頁用 File → Compare Versions...。左右可各選 Disk（磁碟）、Git HEAD（提交）、Git Index（暫存區）或 Current Buffer（編輯中）。Git 原始內容依目前編碼解讀。讀取 Git 內容需支援 --no-lazy-fetch 的版本。版本不可用時先確認是否已追蹤並有對應內容。跳轉到可用的目前編輯內容，不會儲存或暫存修改。

View → Incremental Diff 開啟增量差異，選 Diff Against Disk（預設）、Diff Against Git HEAD 或 Diff Against Git Index。開啟行號看綠色新增、藍色修改、紅色刪除標記。比較計入換行，略過 BOM。F8、Shift+F8 前後移動，Alt+F8 預覽游標所在區塊。確認基準後用 Edit → Revert Change 還原該區塊。套用前會再次核對基準。此動作只改編輯內容，可一次復原，尚未寫入磁碟或 Git 暫存區。
