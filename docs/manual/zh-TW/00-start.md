# MadEdit Nova 使用手冊

從目錄跳到想做的工作，或用瀏覽器的「尋找」查整本手冊的選單、按鍵和指令代號。頁首可切換語言。閱讀、列印與搜尋都能離線完成。

## 先用副本練習

按 Ctrl+O 開啟文字檔。從檔案選單選擇另存新檔，給副本一個新名稱。輸入一個字，按 Ctrl+Z 復原，再按 Ctrl+S 儲存。分頁上的星號表示還有修改沒存。文字看似亂碼時，先確認編碼再存檔。

手冊保留英文介面名稱，方便與操作圖、指令表對照。名稱後的三點表示還有選擇或對話框。按鍵以新設定為準。按 Ctrl+Shift+P 輸入部分指令名稱，按 Enter 執行，按 Esc 取消。

## 安裝、啟動與求助

macOS 請依處理器選擇 Apple Silicon 或 Intel 版本，開啟 MadEdit Nova.app。若從舊版升級，請先關閉舊版，並閱讀[設定與復原](60-settings.md)。

Windows x64 請用 Windows 7 SP1、Windows Server 2012 含圖形桌面或相容環境，執行 MadEditNova.exe。Linux x86-64 的 DEB 與 RPM 以 GTK 3.24、glibc 2.28、X11 為基準，安裝後執行 madedit-nova。可攜版執行 ./madedit-nova。解壓時保留 syntax、locale、help 的相對位置。可攜版請解壓到可寫入的目錄，並保留 madedit-nova.portable 標記。

可把多個檔名作為命令列參數，含空白的路徑各自加引號。也可以從檔案管理員拖入檔案。Tools → Options → General 可切換介面語言及 Single Instance，重新啟動後生效。單一執行個體會把後續開檔要求交給原視窗。

主視窗按 F1 或選「求助 → 使用手冊」（Help → User Manual）。繁中介面優先讀繁中，其他語系或缺繁中頁時讀英文。Help → About MadEdit Nova... 可查版本。在[快捷鍵表](90-keys.md)依指令代號查繁中介面實際標籤，尚無翻譯者沿用英文。個人配置見[局部按鍵](89-input.md)。
