# 選項、偏好層級與復原

## 個人設定

安裝版和可攜版各自保存設定，都沿用 `[MadEdit]` 區段。備份時請一併保留設定、自訂語法與草稿。字寬快取可重建。

| 安裝版平台 | 預設設定檔 | 快取 |
| --- | --- | --- |
| Windows | `%LOCALAPPDATA%\madedit-nova\madedit-nova.cfg` | `%LOCALAPPDATA%\madedit-nova\cache\` |
| Linux | `~/.config/madedit-nova/madedit-nova.cfg` | `~/.cache/madedit-nova/` |
| macOS | `~/Library/Application Support/madedit-nova/madedit-nova.cfg` | `~/Library/Caches/example.madedit.MadEditNova/` |

Windows 與 macOS 的 `syntax/`、`session/` 和 `recovery/` 都在設定檔所在目錄。Linux 安裝版另使用下列位置。

| 用途 | 預設位置 |
| --- | --- |
| 自訂語法 | `~/.local/share/madedit-nova/syntax/` |
| Hot Exit 工作階段 | `~/.local/state/madedit-nova/session/` |
| 救援草稿 | `~/.local/state/madedit-nova/recovery/` |
| 鎖定檔與通訊端 | `$XDG_RUNTIME_DIR/madedit-nova/` |

要調整 Linux 基底目錄，請在啟動前將 `XDG_CONFIG_HOME`、`XDG_DATA_HOME`、`XDG_STATE_HOME` 或 `XDG_CACHE_HOME` 設為絕對路徑。程式會在各路徑下加上 `madedit-nova/`。若執行階段目錄無法使用，程式會嘗試使用私人暫存目錄。

可攜版的 `madedit-nova.portable` 標記位於執行檔旁，macOS 則在 `MadEdit Nova.app/Contents/Resources` 內。程式在執行檔或應用程式旁建立 `data/madedit-nova/madedit-nova.cfg`，`syntax/`、`session/`、`recovery/` 和 `cache/` 都在這份設定檔所在目錄。搬移時請帶著整個 `data` 資料夾。可攜版與安裝版的資料互相獨立。

升級前請先另存草稿，關閉程式並備份舊目錄。Linux 安裝版會先找 `~/.madedit-nova/`，再找 `~/.madedit/`。程式只複製缺少的設定和語法檔，原檔會保留。新目錄沒有工作階段也沒有救援草稿時，才會從同一個舊目錄成組匯入兩者。

手動改設定請先結束程式並備份。若用 MadEdit Nova 自己改，請在「一般」勾選當次不儲存設定，避免離開時覆蓋手動變更。這會一併略過當次 Hot Exit 和定期救援。

## 尋找與套用設定

開啟「工具 → 選項」，按 Ctrl+F 搜尋名稱或設定鍵，例如「換行」、「行尾空白」、`AutoIndent` 或 `TrimTrailingSpacesOnSave`。用上下鍵預覽結果，按 Enter 將焦點移到該設定。清空搜尋欄可回到分類清單。在編輯區也可以按 Ctrl+Shift+P，選擇「選項 ›」開頭的結果，直接跳到該項目，原值會保留。

按「套用」會儲存變更並留在選項視窗。「確定」會儲存並關閉。「取消」只會放棄上次套用之後的變更。「套用變更並開啟」下方的按鈕會先儲存選項，再開啟專用對話框。

| 分類 | 可調整的項目 |
| --- | --- |
| 一般 | 介面語言、單一執行個體、離開時是否儲存設定 |
| [外觀與顯示](50-display.md) | 主題、側欄、文件縮圖、檢視選單套用範圍及分頁覆寫 |
| [編輯](20-edit.md) | Tab 和縮排寬度、以空格代替 Tab、自動縮排、字元配對、儲存時刪除行尾空格、指定欄折行及每行最大長度（重啟生效） |
| 輸入與剪貼簿 | 滑鼠選取自動複製、中鍵貼上、日期格式（例如 %Y-%m-%d %H:%M:%S）。若 Ctrl+Z 只移動游標，可在此檢查是否記錄游標移動。 |
| 檔案與編碼 | 檔案大小上限及預設編碼 |
| 工作階段與復原 | 重開檔案、還原游標、Hot Exit 及定期救援 |
| 工作區與 Git | 監看資料夾、Git 狀態、增量差異及比較基準 |
| 字型與工具 | 字型與語法設定、外部命令、Windows 檔案關聯 |
| [效能](75-performance.md) | 效能模式及選用功能。與其他分類共用的開關在兩處同步，單獨調整會切換到自訂模式。 |
| [列印](10-files.md) | 顏色、行號、頁首及頁尾 |
| [按鍵](89-input.md) | 指令快捷鍵、導覽及情境快捷鍵 |

Windows 專用的 Tools → File Type Associations... 可從預定義類型加入，或用 Add Custom File Type 指定副檔名。Remove 移出關聯後按 OK。系統權限與預設應用程式政策會影響結果。

## 儲存時刪除行尾空格

在「工具 → 選項 → 編輯」勾選「儲存時刪除行尾空格」，選擇範圍後按「確定」。這個選項預設關閉。

- 「僅限修改過的行」從啟用時開始記錄編輯範圍。成功儲存後重新記錄。若在編輯途中才啟用，先前的修改不會列入。
- 「整份文件」也會清除未編輯行的行尾空格與 Tab。若只想清理一次，可直接用「編輯 → 進階 → 刪除行尾空格」。

儲存、另存新檔及全部儲存寫入文字檔前會套用這項設定。唯讀、二進位和十六進位模式會略過。每份文件的清理可一次復原。若要把空格存回檔案，請先停用清理。

Markdown 的行尾雙空格可用來換行。要保留這些空格，請開啟一份 Markdown 文件，到「工具 → 編輯設定」選「語言（Markdown）」，將「儲存時刪除行尾空格」設為「關閉」。若專案另有設定，可在「文件」層級關閉。

## 找出設定來源

「選項 → 編輯」顯示個人預設值。若語言、專案或文件另有指定，頁面上方會列出該項的實際值與來源。「重設編輯預設值」只清除下列六項的使用者覆寫，保留折行設定及其他層級。

按這一頁的「編輯設定…」可切換層級。內層按「確定」後，回到「選項」按「套用」或「確定」才會儲存。從「工具 → 編輯設定」直接開啟時，按「確定」就會儲存。兩個入口都會列出目前分頁的實際值與來源。

優先順序由低到高為「預設 → 使用者 → 語言 → 專案 → 文件」。可設定 TabColumns、IndentColumns（1 至 80）、InsertSpacesInsteadOfTab、AutoIndent、AutoCompletePair（true、false、1、0）和 TrimTrailingSpacesOnSave（0 關閉、1 僅限修改過的行、2 整份文件）。

「沿用上層」撤銷一項覆寫，「重設此層」清除該層全部覆寫。「語言」依語法名稱套用，「文件」隨分頁關閉失效。具名專案根目錄下的檔案才適用「專案」，修改會寫入共用的 `.mad-project` 檔案的 `[Settings]` 區段。若有人改過專案，請先重新整理資料夾。

## 退出與救援是兩項開關

「工作階段與復原」中的 Hot Exit 預設關閉。勾選後正常退出會嘗試保存未存修改及未命名草稿。未修改的具名檔是否重開另由 Reload files previously open on startup 決定。只關閉一個修改過的分頁仍會詢問。整批最多 1,024 頁、64 MiB，另受文字與記憶體設定限制。依賴磁碟區塊的修改或無法驗證的快照會回到逐檔詢問。

同一頁的定期救援（Periodic crash recovery）預設關閉。停止編輯約兩秒後逐份寫入並驗證修改過的文字，每份文件共用一份草稿。突然中止仍可能失去最後數秒。每份最多 4 MiB，總計 64 MiB、1,024 份。Hex、二進位、磁碟支援的內容及更小的使用者門檻會限制救援。停用會停止後續寫入。已完成的草稿會保留，存檔或明確放棄才移除對應草稿。

兩者分別在上列 `session/` 和 `recovery/` 目錄保存未加密內容。請勿分享。磁碟原檔已改變或遺失時，先將復原副本另存再比較。無法讀取的資料會保留，先退出並私下備份，再移開有問題的目錄。
