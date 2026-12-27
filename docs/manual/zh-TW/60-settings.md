# 選項、偏好層級與復原

## 個人設定

安裝版和可攜版各自保存設定，兩者都沿用 [MadEdit] 區段。

| 安裝版平台 | 設定檔 |
| --- | --- |
| Windows | `%LOCALAPPDATA%\madedit-nova\madedit-nova.cfg` |
| Linux | `~/.madedit-nova/madedit-nova.cfg` |
| macOS | `~/Library/Application Support/madedit-nova/madedit-nova.cfg` |

可攜版壓縮檔內有 `madedit-nova.portable` 標記，位於執行檔旁，macOS 則在應用程式的 Contents/Resources 內。程式會在執行檔或 .app 旁建立 `data/madedit-nova/madedit-nova.cfg`。搬移時請帶著 data 資料夾，並妥善保管。

升級前請先用舊版另存需要的草稿，關閉程式並備份設定。若新設定檔不存在，安裝版會複製舊設定。可攜版只會匯入 Windows 執行檔旁的舊 MadEdit.cfg。舊草稿保留在原處。

Tools → Options 按 OK 套用。FontWidth.dat 是字寬快取。手動改設定請先結束程式並備份。若用 MadEdit Nova 自己改，勾 General 當次不儲存設定，避免離開時覆蓋手動變更。這會一併略過當次 Hot Exit 和定期救援。

- General 管理語言、單一執行個體、把游標移動記入復原清單、載入與文字大小上限、預設編碼、重開檔案、Hot Exit 和還原游標。若 Ctrl+Z 只移動游標，可檢查記錄游標的選項。
- Edit 設定強制折行前的最長行長（重啟生效）、指定欄折行的寬度、Tab 與縮排欄數、空白代替 Tab、自動縮排、字元配對、滑鼠複製和中鍵貼上。日期格式可用選單插入代碼，例如 %Y-%m-%d %H:%M:%S，或選用英文名稱。
- Print 見[列印](10-files.md)，Keys 見[個人快捷鍵](89-input.md)。Performance 預設輕量，各項高成本工作關閉。Python plugins 僅保留偏好，本版未提供執行功能。
- Windows 專用的 Tools → File Type Associations... 可從預定義類型加入，或用 Add Custom File Type 指定副檔名。Remove 移出關聯後按 OK。系統權限與預設應用程式政策會影響結果。

## 找出設定來源

Tools → Editing Settings... 顯示目前分頁的實際值及來源。後層優先，順序為 Default → User → Language → Project → Document。只處理 TabColumns、IndentColumns（1 至 80）、InsertSpacesInsteadOfTab、AutoIndent、AutoCompletePair（true、false、1、0）。

選層級後變更，Inherit 撤銷一項覆寫，Reset this layer 一次清掉該層五項。按 OK 後驗證來源。Language 依語法名稱，Document 隨分頁關閉失效。具名專案下的檔案才適用 Project，修改會寫入共用 .mad-project 的 [Settings]。若有人改過專案，先 Refresh Folder。View → Tab Column 通常改個人偏好，已有較高層覆寫時只改此分頁。

## 退出與救援是兩項開關

General → Hot Exit 預設關閉。勾選後正常退出會嘗試保存未存修改及未命名草稿。未修改的具名檔是否重開另由 Reload files previously open on startup 決定。只關閉一個修改過的分頁仍會詢問。整批最多 1,024 頁、64 MiB，另受文字與記憶體設定限制。依賴磁碟區塊的修改或無法驗證的快照會回到逐檔詢問。

Performance → Periodic crash recovery 預設關閉。停止編輯約兩秒後逐份寫入並驗證修改過的文字，每份文件共用一份草稿。突然中止仍可能失去最後數秒。每份最多 4 MiB，總計 64 MiB、1,024 份。Hex、二進位、磁碟支援的內容及更小的使用者門檻會限制救援。停用會停止後續寫入。已完成的草稿會保留，存檔或明確放棄才移除對應草稿。

兩者分別在目前設定目錄下的 session、recovery 子目錄保存未加密內容。請勿分享。磁碟原檔已改變或遺失時，先將復原副本另存再比較。無法讀取的資料會保留，先退出並私下備份，再移開有問題的目錄。
