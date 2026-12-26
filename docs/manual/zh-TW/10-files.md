# 檔案、分頁與列印

## 開啟與確認狀態

File → New File（Ctrl+N）建立未命名分頁。Open File... 可開已有檔案，Recent Files 叫回最近的路徑。開啟資料夾建立的是瀏覽清單。工具列可快速開檔、儲存或搜尋，編輯區右鍵可叫出編輯選單。

文字模式狀態列顯示行號與總行數、折行後的子列和欄號。CharPos 顯示位元組位置及檔案大小，SelSize 是選取大小。中文字在 UTF-8 中可能佔數個位元組，不能直接以欄號當作檔案位移。再看右側的編碼、唯讀與插入或覆寫狀態。

Window → Toggle Window（Ctrl+Tab）回上一個作用中的分頁。F5、F6 按順序往前或往後選視窗。要同時對照文件可用[分組與分割](50-display.md)。

## 何時改動磁碟

- Ctrl+S 儲存目前內容，Ctrl+Shift+S 儲存全部。未命名文件先選路徑。Save As... 可改名另存。存檔前確認編碼、換行及目標位置。
- 外部程式更改檔案後，先把需要保留的編輯另存。File → Reload File（Ctrl+R）重讀磁碟。若想先看差異，用 Compare Versions... 比對 Current Buffer 和 Disk。
- Ctrl+F4 關閉檔案，Close All 關閉全部，Exit 離開程式。有未存變更時請逐份判斷儲存、放棄或取消。整個程式正常結束時可另外使用[工作階段還原](60-settings.md)。

## 紙張與頁碼

先用 File → Page Setup... 選紙張、方向及邊界。Tools → Options → Print 可勾語法著色、行號、行尾、Tab、空白。Hex 的位移標頭可設為無、僅首頁或每頁。勾選頁首或頁尾後，分別填入左、中、右欄。

用 %f 表示檔名、%p 表示路徑、%n 表示當前頁、%s 表示總頁數、%d 表示日期、%t 表示時間。例如右上欄填 %n/%s。分享前檢查有無私人路徑。File → Print Preview... 確認折行和分頁，Print...（預設 Ctrl+P）選印表機。
