# 補全、片段、摺疊與巨集

## 從附近文字完成單字

打出前幾個字母後按 Ctrl+Space（Edit → Complete Word...），從附近文字選一個候選。手動補全最多往前後各找 2,000 行，字元預算 256 Ki。Tools → Options → Performance 的 Live completion 可在輸入至少兩個單字字元、停頓 180 毫秒後顯示，搜尋附近 16 Ki 字元。繼續輸入可縮小範圍。上下鍵選擇，Tab 或 Enter 接受，Esc 關閉。

Cross-file completion 可獨立啟用。從前 64 個分頁找最多 8 個同語法分頁，每頁取附近 4 Ki 字元。工作區檔案在背景索引已就緒時可加入最多 512 個索引檔的同語言定義，排除已開啟者。分頁超過 64 個時只用記憶體中的候選。補全本身不啟動專案掃描。

## 展開及連動欄位

在可寫文字分頁輸入 if，選 Edit → Insert Snippet... 再選 if。相符前綴會被替換。內建另有 for、def、fn。Tab 前進、Shift+Tab 後退、Esc 離開欄位，復原可回到展開前。個人範本放在設定檔的 [Snippets]，同名的 [Snippets/Python] 優先。語法名稱內 % 寫成 %25，/ 寫成 %2F，例如 C%2FC++。

```
[Snippets/Python]
trace=print("${1:value}", ${1})$0
```

第一欄預填 value，隔開後重用相同編號可同步編輯。依正整數走訪，$0 是最後停留位置。最多 256 個欄位出現處。變數 `${TM_FILENAME}`、`${TM_FILENAME_BASE}`、`${TM_DIRECTORY}`、`${TM_LINE_NUMBER}`、`${TM_LANGUAGE}`、`${CURRENT_YEAR}` 插入檔名、主檔名、目錄、行號、語法和年份。範本只插入文字。

## 收起區塊

游標放縮排區塊標頭或先選多行，按 Ctrl+Alt+[（Fold Block）。第一行保留，藍線標示隱藏範圍。上下鍵會跳過。Ctrl+Alt+] 展開該區，Unfold All 全部展開。跳入、編輯、改折行或切換模式可能展開區塊。儲存與列印仍含完整內容。

Performance 的 Automatic code folding analysis 在行號邊提示候選。以縮排為主，C/C++、Java、C#、JavaScript、TypeScript 和 JSON 也分析括號並略過一般字串及 C 類註解。複雜常值可能誤判。關閉分析仍能手動摺疊。

## 重播重複編輯

在可寫文字分頁用單一游標按 Ctrl+Alt+M 開始，輸入文字、鍵盤移動、選取、刪除、縮排或換大小寫，再按一次結束。移到下一處按 Ctrl+Shift+Q 重播。每步保留自己的復原行為。滑鼠、對話框、剪貼簿和檔案操作不錄製。一次最多 8,192 步，重新錄製或離開會清掉暫存的錄製內容。

Edit → Save Macro... 保存最近錄製內容，名稱最多 64 個字母、數字、空格、連字號或底線。用 Run Saved Macro... 選擇執行，Delete Saved Macro... 移除。輸入過的字也會存在個人 [Macros]，請勿錄製機密。專案無法提供或啟動巨集。
