# 動手做一個小專案

## 建置庫存報表

把 help 內整個 examples 資料夾複製到可寫入的位置，保持 [demo.mad-project](../examples/demo.mad-project)、[src/report.py](../examples/src/report.py) 和 [data/stock.json](../examples/data/stock.json) 的結構。用 File → Open Project... 開啟副本，側欄應有 app 和 samples。開啟 report.py 後用 Editing Settings 確認 Tab 寬度來自專案且為 4。

兩個選用目標需另裝 Python 3.6 或更新版本。如果 PATH 上的名稱是 python，把兩行 Command 和下方個人命令的 python3 都改為 python。變更專案檔後記得存檔並 Refresh Folder。

- 用 Tools → Build... 檢查預設目標，工作目錄應以 src 結尾。執行後會讀取磁碟內容，顯示 Total 和 8。把 stock.json 第二筆數量從 5 改成 6，儲存再建置，應得到 9。改回 5 再存檔。
- 停在 stock.json 分頁選 Check JSON，最後一個引數應是它的完整路徑。建置會輸出排版好的 JSON，原檔不變。若預覽指向別檔就取消。

## 分開加入個人設定

[personal.ini](../examples/personal.ini) 是設定片段。先關閉 MadEdit Nova 並備份設定檔，只把需要的項目併入同名區段。重開 report.py，從 Insert Snippet... 插入 trace。在第一欄輸入 items，兩處應同步更新。復原測試編輯。

接著啟用 External text commands，把 [commands.txt](../examples/commands.txt) 貼入 Configure External Commands...。Ctrl-K 沒有被使用時，把 [keys.txt](../examples/keys.txt) 加進 Context Shortcuts。回 stock.json 全選，按 Ctrl+K 再按 Ctrl+J。檢查預覽再執行。新開的未存文件會顯示排版後的選取文字，原檔不變。在專案文字檔用 Ctrl+K 再 Ctrl+B 可開建置。移除命令前先刪規則。若要還原全部個人設定，關閉程式後放回備份。
