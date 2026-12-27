# 文字、區塊與十六進位編輯

## 三種模式

- Alt+1（Text Mode）適合連續文字。Insert 在插入與覆寫間切換。Shift 配方向鍵延伸選取，Ctrl+A 全選，Ctrl+X、Ctrl+C、Ctrl+V 剪下、複製、貼上。Backspace 刪左側，Delete 刪選取或右側字元。Ctrl+Z 復原，Ctrl+Shift+Z 重做。
- Alt+2（Column Mode，區塊模式）適合直欄。例如讓三行開頭都是兩位代號，從第一行代號左緣拖到第三行代號右緣，確認只框住兩欄，再輸入或貼上多行資料。先關折行並檢查 Tab 寬度。按 Alt+1 回到一般文字。
- Alt+3（Hex Mode）依位移檢查原始位元組。按 Tab 切換十六進位與文字區。用一份開頭為 ABC 的副本，在位移 0 的十六進位區輸入 48，回到文字模式可看到 HBC。Hex 下 Delete 需先選取。刪除或貼上不同長度的內容會改變後續位移，請另存後再驗證。

選取後用 Edit → Advanced → Copy As Hex String 複製連續十六進位數字，或用 Copy As Hex String with Space 加入間隔。搜尋位元組見[搜尋章](30-search.md)。

## 選取多處並一起修改

「編輯 → 多重選取」提供下列操作。在可寫文字分頁，Ctrl+D 選目前單字，再按一次加入下一個完全相符處。Ctrl+Alt+J 跳過目前這筆，「移除主要選區」取消目前這筆選取，「按行分割選區」把連續選區按邏輯行拆開，略過換行。也可按住 Ctrl 點擊增減游標或拖曳加入範圍。

輸入、貼上、Backspace 或 Delete 一起處理所有位置。復原或重做會整批還原選區與文字。無法用目前編碼表示時整批拒絕。按 Esc 保留主要游標，回到單一選區才能使用需要連續範圍的指令。

## 行、縮排及註解

在「編輯 → 整行操作」可剪下整行（Ctrl+Shift+L）、刪除整行（Ctrl+L）、複製整行到下方（Ctrl+Shift+D）或上下移動整行。「合併多行」（Ctrl+J）接合所選行或下一行。可先選連續數行。Linux 的 Ctrl+Y 也會刪行，Windows 的 Ctrl+Y 是重做。

選多行按 Tab 增排、Shift+Tab 減排。Advanced 裡也有 Increase Indent 和 Decrease Indent。「編輯 → 插入 → 插入定位(Tab)字元」可強制插入 Tab。語法已定義行註解時，用 Ctrl+M 加上、Ctrl+Shift+M 移除、Ctrl+/ 切換。F7 依「選項 → 輸入與剪貼簿」的格式插入目前日期與時間。

開啟「自動縮排」時，按 Enter 會延續行首縮排。按 Shift+Enter 可只略過這一次。若只想改目前的檔案，到「編輯 → 縮排與 Tab（僅此分頁）」切換自動縮排、以空格代替 Tab，或調整兩項寬度。「縮排設定沿用上層」只移除這四項分頁覆寫，保留字元配對和儲存時刪除行尾空格的設定。要改個人預設值，請到「工具 → 選項 → 編輯」。目前分頁仍有不同時，可查閱[設定來源](60-settings.md)。

## 清理與排序

在 Edit → Advanced 對選取內容轉大寫、轉小寫、反轉大小寫，或轉全形、半形。兩個 by Options... 版本可選字元類別。Tab Chars To Space Chars 和反向指令會改動選取內容。Trim Trailing Spaces 清除整份文件行尾的空格與 Tab。也可以在[編輯選項](60-settings.md)設定儲存時自動清理。

用 Edit → Sort 選升冪或降冪，另有區分大小寫的版本。只排序部分內容要先選行，否則會整理全檔。Sort Options... 可設定方向、大小寫、數值排序和移除重複。Sort Lines by Current Options 再套用。先用副本檢查標題列、數字次序與重複列。

Tools → Word Count 統計選取文字或全檔，可看字詞、含及不含空白字元數、半形與全形、行數和字元明細。
