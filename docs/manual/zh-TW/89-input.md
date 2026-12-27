# 局部按鍵、滑鼠與個人快捷鍵

## 先確認焦點在哪裡

| 焦點 | 按鍵與效果 |
| --- | --- |
| 快速面板 | 上下鍵移動，Enter 確定，Esc 取消預覽。 |
| 搜尋欄 | Enter 找下一筆，可編輯文字用 Ctrl+Enter 選取所有符合處。向下鍵叫出歷史，Esc 隱藏。 |
| 取代欄位 | Enter 執行取代，向下鍵叫出各欄歷史，Esc 關閉。 |
| 側欄 | 方向鍵移動及展開或收合，空白鍵預覽，Enter 開啟，選單鍵或 Shift+F10 開啟快顯選單，Esc 回編輯區。 |
| 比較視窗 | F7 下一處，Shift+F7 上一處，Esc 關閉。編輯區的 F7 會插入日期時間。 |
| 建置輸出 | Enter 或雙擊前往診斷位置。F8 用於增量差異。 |
| 片段欄位 | Tab 下一欄，Shift+Tab 上一欄，Esc 結束欄位巡覽。 |
| 即時建議 | 上下鍵選擇，Enter 或 Tab 接受，Esc 取消。 |
| 編輯區 | Esc 先結束片段或多游標，再離開專注或全螢幕。Hex 用 Tab 切換兩區，文字選取多行後用 Tab 增加縮排。 |

Ctrl+滾輪調整字級。雙擊選字。在文字模式按 Ctrl 點擊增減游標，按 Ctrl 拖曳加入範圍。在「選項 → 輸入與剪貼簿」可設定選取自動複製、是否搭配 Ctrl 和中鍵貼上。支援主要選取區的系統上，中鍵貼上與 Ctrl+V 的內容可能不同。

## 變更單鍵

到 Tools → Options → Keys，展開 Menu 或 Editor 選指令，先看 Assigned Keys。在 New Key 欄按組合鍵，確認原用途後用 Add Key 加入。選取既有鍵後可用 Delete Key 移除或 Show the Key in Menu 指定選單顯示的鍵。按 OK 套用。指令面板反映目前配置。Ctrl+Space、Ctrl+Shift+U 等可能被桌面或輸入法攔截。

[對照表](90-keys.md)列出出廠配置。Tools → Sublime Navigation Shortcuts 會先列出變更，遇到衝突可先關閉。重設全部按鍵須重新啟動，離開時若儲存設定也會清除情境規則。

## 同一組鍵在不同模式執行不同指令

在 Tools → Context Shortcuts 每行填一條規則。最後一欄可用 Insert command ID 插入。以下連按兩鍵在文字模式複製行，Hex 模式回到文字模式。

```
text | Ctrl-K Ctrl-D | menuDuplicateLines
hex | Ctrl-K Ctrl-D | menuTextMode
```

不限情境用 any，或用逗號連接必須同時符合的條件。text、column、hex 最多選一個。selection 需有選取，split 需分割視圖，project 需檔案在專案內，syntax=Python 要精確符合語法名稱。每次用 Ctrl 或 Ctrl-Shift 搭 A–Z 或 0–9，共一至兩次。Ctrl-Shift-U 保留給輸入法。只有第二鍵可重用一般配置。情境重疊時單鍵不可兼作前綴。

按 Esc、焦點離開或經過 1.5 秒會取消前綴。第二鍵不符合就按原方式處理。之後一般鍵位有衝突時優先，重開視窗可查出問題行。清空並確定即可停用。個人設定最多保存 256 條、共 65,536 字元。
