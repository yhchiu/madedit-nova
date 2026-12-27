# 圖解實作 · 重新命名函式並檢查差異

使用全新的[範例專案](70-examples.md)副本。開啟 demo.mad-project 和 src/report.py。以下是 Linux 上實際執行 MadEdit Nova 的英文介面。無須安裝建置工具。練習途中先不儲存。

## 準備畫面

在 Tools → Options → Performance 勾選 Automatic code folding analysis、Syntax-colored minimap 和 Incremental Diff。按 OK。在「檢視 → 外觀」開啟文件縮圖並隱藏側欄。在「檢視 → 行號與標記」開啟行號並隱藏空白字元和每行結尾符號。選「檢視 → 變更追蹤 → 與磁碟上的檔案比對」。

![自訂效能頁開啟自動摺疊分析、彩色縮圖和增量差異](../images/performance.png)

## 用鍵盤找符號

按 Ctrl+Shift+P，輸入 goto。右側顯示已配置的按鍵。選擇 Goto Anything... 並按 Enter。

![指令面板以 goto 篩選，第一項為 Goto Anything](../images/palette.png)

輸入 @report。第 10 行是定義，第 18 行是候選引用。用上下鍵切換，停在定義按 Enter 前往，或按 Esc 回原位。

![符號面板列出 report 的定義和引用](../images/symbol.png)

## 同時修改兩處名稱

按 Ctrl+G 到第 6 行，點小寫的 total 字內。按兩次 Ctrl+D。主要選取會移到第 14 行。輸入 subtotal 後按 Esc。確認定義和呼叫兩處都改了，引號內大寫開頭的 Total 保持原樣。

![主要選取移到第 14 行呼叫 total 的位置](../images/selections.png)

## 分割視圖檢查同一份文件

開啟「檢視 → 自動折行 → 依視窗寬度折行」和「檢視 → 外觀 → 深色主題」，按 Ctrl+Alt+2。跳到第 10 行並按 Ctrl+Alt+[。兩邊的行號都從 10 跳到 15，藍線表示內容已摺疊，分頁星號表示內容尚未儲存。

![深色雙欄共同摺疊 report 函式，右方顯示縮圖](../images/split.png)

按 Ctrl+Alt+] 展開，Ctrl+Alt+1 回單一視圖。關閉 Dark Theme，選 No Wrap。依序按 Ctrl+Home、F8、Alt+F8。上方 Disk 是 total，下方 Current Buffer 是 subtotal。Close 會保留編輯。Revert Change 只會還原這一塊，另一處仍會保留修改，本次請選 Close。

![差異預覽比對儲存前後的函式名稱](../images/change.png)

## 一次改四處再整批復原

按 Ctrl+Home，再按 Ctrl+F。搜尋 items，各核取方塊保持空白。等到出現 4 筆結果，選 Find All 或按 Ctrl+Enter。

![搜尋視窗顯示四筆 items 和 Find All 按鈕](../images/search.png)

只輸入一個 r。檢查第 6、7、13、14 行。按一次 Ctrl+Z，四處 items 都會復原，先前改的 subtotal 還在。按 Esc 離開多游標。

![四處 items 一起變成 r，行號旁有藍色變更標記](../images/batch.png)

## 檢查原始位元組

按 Alt+3 再按 Ctrl+Home。第一列起始有三個 22，代表開頭三個雙引號。每列 16 位元組。使用 LF 換行的範例改名後共 418 位元組。Tab 切換區域，Alt+1 回到文字模式。

![Hex 模式顯示修改後的 Python 原始碼，左邊是位移](../images/hex.png)

關閉練習副本並放棄修改即可取消改名。最後還原開始時調整過的偏好。
