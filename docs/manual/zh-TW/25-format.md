# 編碼、換行與語法配色

## 讀對原文再轉碼

先用 View → Encoding → All Encodings 指定原始編碼，也可從最近清單選擇。這會重新解讀位元組。若舊檔顯示亂碼，先確認原文可讀，再從 Tools → Convert File Encoding... 選目的編碼，額外文字轉換不需要時選 None。另存並重開核對標點、罕用字和檔頭。舊編碼可能無法表示所有字元。General 的預設編碼用於新檔及偵測不出編碼時。

Tools → Has Unicode BOM (Byte-Order Mark) → Add/Remove BOM 可切換適用 Unicode 檔的位元組順序記號。用 Hex 檢查 UTF-8 開頭是否有 EF BB BF。依接收程式要求保留或移除。

Tools → Convert Chinese Char 可對檔案或剪貼簿分別做簡轉繁、繁轉簡、日文漢字轉繁或簡、中文轉日文漢字。先用剪貼簿測試少量文字。字形對應可能多對一，請人工核對名稱和語意。

## 折行與換行

「檢視 → 自動折行」提供不使用折行（Ctrl+Q）、依視窗寬度折行（Ctrl+W）和依最大長度折行（Ctrl+E）。固定欄數由 Options → Edit 決定。「檢視 → 行號與標記 → 顯示每行結尾符號」可顯示真正的換行。

- 要改現有檔案，從 Tools → NewLine Char (File Format) 選 CRLF（DOS，0D0A）、LF（UNIX，0A）或 CR（MAC，0D）。
- 要控制下一次按 Enter 插入什麼，改 Tools → Press Enter to Insert NewLine Char。
- 要把版面上的折行寫進文字，先調好視窗寬度或欄數，再選 Edit → Advanced → WordWraps To NewLine Chars。可先選部分，未選時作用於全檔。反向的 NewLine Chars To WordWraps 需選取，會移除相鄰非空行之間的換行，注意字詞是否連在一起。

## 語法與色彩

開檔依副檔名、首行、檔名辨識，找不到時用一般文字。View → Syntax Type 可手動切換，例如 Markdown、JSON、YAML、Python 或 C/C++。TypeScript 適用於 .ts、.d.ts、.mts 和 .cts。未另指定時沿用 JavaScript 的配色、情境快捷鍵和片段。.ts 也保留 JavaScript 的編輯偏好。JSX（.jsx）與 TSX（.tsx）分別搭配 JavaScript 和 TypeScript 規則標示標籤和表達式。兩者未另設定時都保留 JavaScript 的偏好。語法也影響括號、註解與片段。

Tools → Syntax Highlighting Settings... 選語法和項目，調前景、背景、粗體、斜體、底線。Other Color 可選其他顏色。Load 載入配色，Save 用新名稱儲存，Delete 刪除自訂配色。帶星號方案受保護。按 OK 套用。syntax 目錄的 .syn 定義語法，.sch 保存配色，extension.list、firstline.list、filename.list 提供辨識規則。更改前先備份，重啟後以樣本確認。
