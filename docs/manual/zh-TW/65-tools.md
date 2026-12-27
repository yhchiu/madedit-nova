# 專案建置與外部文字命令

## 建置磁碟上的程式

在具名專案定義加入 [Build] 或 [Build:檢查]，Command 填程式和引數。Root 可指定 [Folders] 標籤，省略時基準是專案檔所在目錄。WorkingDir 可用絕對或相對基準的路徑。儲存專案後選 File → Refresh Folder，切回具名原始碼分頁並存檔。

Command 與 WorkingDir 可用 `${root}` 表示選定基準，`${project_dir}` 表示專案目錄。具名分頁另提供 `${file}` 完整檔名、`${file_dir}` 目錄、`${file_name}` 檔名及 `${file_base_name}` 去掉最後一個副檔名的名稱。最多 64 個目標、512 個引數項、展開後命令 32 KiB。

Tools → Build... 選目標，核對工作目錄、程式與引數後才按 Build。需自行安裝工具，使用 PATH 或可執行檔路徑。含空白的引數用單引號或雙引號包住，反斜線保留。變數代入保留引數邊界。沒有自動命令殼層、重導向、萬用字元展開或互動輸入。程式以你的權限執行，只確認可信任的命令。

Tools → Show Build Output 重看合併的標準輸出和錯誤，建議輸出 UTF-8，顯示最多 256 KiB 或 4,096 行。雙擊診斷或用 Next Build Error、Previous Build Error 跳轉。辨識 `file:line:column:`、`file:line:`、`file(line,column):`、`file(line):`。相對路徑依工作目錄，行與字元欄從 1 起算。Cancel Build 停止工作，切換工作區或重讀定義也會停止並清空結果。

## 處理未存的選取內容

先在 Performance 啟用 External text commands，再到 Tools → Configure External Commands... 填個人定義。每段以 [Command:名稱] 開始，名稱唯一。Executable 直接填可執行檔名稱或路徑，外面不加引號。Arguments 可省略，含空白的引數各自加引號。指令的工作目錄是 `syntax/` 的上層[使用者資料目錄](60-settings.md)，Linux 安裝版預設為 `~/.local/share/madedit-nova/`。沒有自動殼層或專案變數代入。

在文字模式單選一段內容，Tools → Run External Command... 選工具，或從指令面板找 External 下的名稱。先確認程式、引數與目的，再按 Run。選取內容會送到該程式的標準輸入。工具可存取帳號有權讀寫的檔案。專案不能供應個人命令或自行啟動。

Input 固定 Selection，Encoding 固定 UTF-8。Output 必填。NewDocument 開未存 UTF-8 分頁，OutputPanel 顯示唯讀結果（Show Command Output 可重開），ReplaceSelection 依原編碼取代，可一次復原。首次測試建議用 NewDocument。

一次一項，Cancel External Command 可停止。Timeout 為 1 到 60000 毫秒，預設 5000。原選區、UTF-8 輸入和輸出各限 256 KiB。工具須正常結束，標準輸出需為非空、不含 NUL 的 UTF-8，標準錯誤不計入。等待時改了文件、游標或選區會捨棄結果。轉換失敗不寫回。切換工作區或停用時會取消並移除輸出頁。
