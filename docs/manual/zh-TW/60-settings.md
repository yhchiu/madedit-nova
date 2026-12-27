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

Tools → Options 按 OK 套用。FontWidth.dat 是字寬快取。手動改設定請先結束程式並備份。若用 MadEdit Nova 自己改，勾 General 當次不儲存設定，避免離開時覆蓋手動變更。這會一併略過當次 Hot Exit 和定期救援。

- General 管理語言、單一執行個體、把游標移動記入復原清單、載入與文字大小上限、預設編碼、重開檔案、Hot Exit 和還原游標。若 Ctrl+Z 只移動游標，可檢查記錄游標的選項。
- Edit 設定強制折行前的最長行長（重啟生效）、指定欄折行的寬度、Tab 與縮排欄數、空白代替 Tab、自動縮排、字元配對、滑鼠複製和中鍵貼上。日期格式可用選單插入代碼，例如 %Y-%m-%d %H:%M:%S，或選用英文名稱。
- Print 見[列印](10-files.md)，Keys 見[個人快捷鍵](89-input.md)。Performance 預設輕量，各項高成本工作關閉。Python plugins 僅保留偏好，本版未提供執行功能。
- Windows 專用的 Tools → File Type Associations... 可從預定義類型加入，或用 Add Custom File Type 指定副檔名。Remove 移出關聯後按 OK。系統權限與預設應用程式政策會影響結果。

## 儲存時刪除行尾空格

在「工具 → 選項 → 編輯」勾選「儲存時刪除行尾空格」，選擇範圍後按「確定」。這個選項預設關閉。

- 「僅限修改過的行」從啟用時開始記錄編輯範圍。成功儲存後重新記錄。若在編輯途中才啟用，先前的修改不會列入。
- 「整份文件」也會清除未編輯行的行尾空格與 Tab。若只想清理一次，可直接用「編輯 → 進階 → 刪除行尾空格」。

儲存、另存新檔及全部儲存寫入文字檔前會套用這項設定。唯讀、二進位和十六進位模式會略過。每份文件的清理可一次復原。若要把空格存回檔案，請先停用清理。

Markdown 的行尾雙空格可用來換行。要保留這些空格，請開啟一份 Markdown 文件，到「工具 → 編輯設定」選「語言（Markdown）」，將「儲存時刪除行尾空格」設為「關閉」。若專案另有設定，可在「文件」層級關閉。

## 找出設定來源

Tools → Editing Settings... 顯示目前分頁的實際值及來源。後層優先，順序為 Default → User → Language → Project → Document。可設定 TabColumns、IndentColumns（1 至 80）、InsertSpacesInsteadOfTab、AutoIndent、AutoCompletePair（true、false、1、0）和 TrimTrailingSpacesOnSave（0 關閉、1 僅限修改過的行、2 整份文件）。

選層級後變更，Inherit 撤銷一項覆寫，Reset this layer 一次清掉該層所有覆寫。按 OK 後驗證來源。Language 依語法名稱，Document 隨分頁關閉失效。具名專案下的檔案才適用 Project，修改會寫入共用 .mad-project 的 [Settings]。若有人改過專案，先 Refresh Folder。View → Tab Column 通常改個人偏好，已有較高層覆寫時只改此分頁。

## 退出與救援是兩項開關

General → Hot Exit 預設關閉。勾選後正常退出會嘗試保存未存修改及未命名草稿。未修改的具名檔是否重開另由 Reload files previously open on startup 決定。只關閉一個修改過的分頁仍會詢問。整批最多 1,024 頁、64 MiB，另受文字與記憶體設定限制。依賴磁碟區塊的修改或無法驗證的快照會回到逐檔詢問。

Performance → Periodic crash recovery 預設關閉。停止編輯約兩秒後逐份寫入並驗證修改過的文字，每份文件共用一份草稿。突然中止仍可能失去最後數秒。每份最多 4 MiB，總計 64 MiB、1,024 份。Hex、二進位、磁碟支援的內容及更小的使用者門檻會限制救援。停用會停止後續寫入。已完成的草稿會保留，存檔或明確放棄才移除對應草稿。

兩者分別在上列 `session/` 和 `recovery/` 目錄保存未加密內容。請勿分享。磁碟原檔已改變或遺失時，先將復原副本另存再比較。無法讀取的資料會保留，先退出並私下備份，再移開有問題的目錄。
