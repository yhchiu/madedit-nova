# MadEdit 與 Sublime Text 3.2.2 功能比較

比較基準為 2026-12-20 的 MadEdit 0.2.9（`1f41f27`）及 [Sublime Text 3.2.2，Build 3211](https://www.sublimetext.com/3)（2019-10-01）。本文保留規劃起點，後續進度由工作單追蹤。

依據 MadEdit 原始碼、套件內容及 Sublime Text 3 的版本紀錄整理。Sublime 欄列出當時內建的操作，另行註明外部工具。排除第三方套件與 Sublime Text 4 新增的功能。未逐項在兩套程式上實測。「未見」表示在此版 MadEdit 找不到對應的完整操作。**粗體**為優先需求。

## 導覽與專案

| Sublime Text 3.2.2 的操作 | MadEdit 現況 | 需要補上的部分 |
| --- | --- | --- |
| Command Palette | 已有指令表、選單和快捷鍵編輯器 | 即時篩選、顯示快捷鍵、從面板執行可用指令 |
| **Goto Anything** | 可切換分頁及開啟最近檔案 | 模糊搜尋路徑、組合行號和符號、預覽及取消 |
| **跳至指定行** | 已有 Ctrl+G，能輸入十進位或 `0x` 行號。另有按位置跳轉 | 在快速面板接受 `:42`、`file:42`，沿用原有定位規則 |
| **Bookmarks** | 有 `aeBookmark` 配色欄位，未見書籤操作 | 切換、前後跳轉、清除與跟隨編輯移動 |
| **導覽歷史前進、後退** | 能切換分頁，可選擇把游標移動寫入復原紀錄 | 獨立記錄跨檔跳轉，略過預覽與一般游標移動 |
| **專案檔案樹（Side Bar）** | 跨檔搜尋可遍歷目錄，開檔入口會拒絕目錄 | Open Folder、共用檔案清單、檔案樹與選取預覽 |
| Goto Symbol、Goto Symbol in Project | 有語法上色和括號定位 | 擷取當前文件及專案符號，支援 `@名稱` |
| **Goto Definition** | 未見定義索引 | 找到定義，遇到同名候選可挑選 |
| **Goto References** | 可跨檔查字串 | 依符號與語法找出引用候選，列出檔案、行號及上下文 |
| Project、Workspace | 可記住上次開啟的檔案 | 專案目錄、排除條件、個人工作狀態與快速切換 |
| 分頁、分割編輯及同檔多視圖 | 有多分頁及拖曳分割。開啟相同檔案會啟用既有分頁 | 同一份內容可在不同視圖保有獨立游標及捲動位置 |

MadEdit 入口可查 [指令表與開檔、分頁處理](../../../src/MadEditFrame.cpp)、[跳行與游標定位](../../../src/MadEdit/MadEditBasic.cpp)、[快捷鍵編輯器](../../../src/MadOptionsDialog.cpp) 及 [書籤配色](../../../src/MadEdit/MadSyntax.h)。Sublime 的 [Goto Anything 操作](https://www.sublimetext.com/blog/articles/sublime-text-2-public-alpha) 延續至 3.x，[ST3 索引說明](https://www.sublimetext.com/blog/articles/file-indexing) 與 [索引導覽指令](https://www.sublimetext.com/docs/indexing.html) 說明了定義及引用的來源。這類索引不保證能辨識同名符號的所有語意差異。

## 搜尋與文字編輯

| Sublime Text 3.2.2 的操作 | MadEdit 現況 | 需要補上的部分 |
| --- | --- | --- |
| 搜尋取代、正規表示式、選取範圍內搜尋 | 已有搜尋、取代、計數、大小寫及全字比對 | 保留既有條件，增加即時搜尋列 |
| Find in Files | 可搜尋及取代已開檔案或目錄，可遞迴、篩選及排除檔名，結果可跳轉 | 採用工作區範圍與目錄排除規則 |
| **同時標示所有符合文字** | `FindTextAll` 可回傳多組起訖位置 | 在編輯區顯示全部結果，區分目前項目與其他結果 |
| **搜尋結果轉成多重選取** | 可批次取代，編輯器只保有一組主要選取端點 | Find All 建立多個可編輯選區，一次復原整批修改 |
| 多游標、選下一個相符詞、逐行拆分選取 | 有矩形欄位編輯 | 支援任意位置及長度的選區、跳過及取消選取 |
| 單字自動完成、Snippets | 已有括號配對、自動補齊成對字元及自動縮排 | 單字候選、片段展開、可跳轉的參數欄位 |
| 行操作、註解、排序、大小寫轉換 | 有剪下或刪除整行、註解及取消註解、排序、大小寫轉換 | 補齊複製、上下移動、合併行與切換註解 |
| 程式碼摺疊、巨集 | 未見完整操作 | 隱藏及展開範圍、指令錄製與重播 |

底層可參考 [FindTextAll](../../../src/MadEdit/MadEditBasic.cpp)、[跨檔搜尋](../../../src/MadFindInFilesDialog.cpp)、[編輯區與批次覆寫](../../../src/MadEdit/MadEdit.cpp) 及 [復原紀錄](../../../src/MadEdit/MadUndo.h)。後者可包含多筆修改，但只保存一個操作前後的游標位置。可對照 [Sublime 多重選取操作](https://www.sublimetext.com/docs/multiple_selection_with_the_keyboard.html) 及 [補全與片段](https://www.sublimetext.com/docs/completions.html)。

## 工作階段、比較與開發工具

| Sublime Text 3.2.2 的操作 | MadEdit 現況 | 需要補上的部分 |
| --- | --- | --- |
| 重開檔案、恢復游標 | 已保存檔名清單，能還原位置、編碼與字型 | 沿用既有設定並避免重複還原分頁 |
| **Hot Exit 恢復未儲存的編輯內容** | 關閉時詢問是否儲存，重開依賴磁碟檔 | 保存修改內容，還原時處理磁碟版本改變 |
| **恢復未命名的暫存文件** | 未命名分頁沒有可重開的路徑 | 每份草稿有獨立識別及內容，重啟後仍可另存 |
| **兩個檔案 Diff** | 有 `syntax_diff.syn` 可上色既有補丁 | 選兩份檔案，計算、顯示及跳轉差異 |
| Incremental Diff | 未見即時差異標記 | 對照儲存版本或 Git 基準，在行號旁標示、導覽及還原變更 |
| Git 狀態 | 未見整合 | 分支、檔案狀態及忽略項目。歷史及 blame 等操作在 ST3 可交給外部 Sublime Merge |
| Build System | 未見編輯器內的建置指令 | 執行建置、顯示輸出、跳至錯誤位置 |
| Python 外掛及套件擴充 | 有外掛介面草稿和範例，載入範例已被註解 | 可用的外掛 API 與生命週期。ST3 提供安裝 Package Control 的入口，套件管理器須另裝 |

[工作區文件](https://www.sublimetext.com/docs/projects.html) 說明專案設定與個人工作狀態的分工。[ST3 兩檔比較操作紀錄](https://forum.sublimetext.com/t/how-to-diff-in-sublime-3/25335) 描述從資料夾樹選兩檔執行 Diff Files。[3.2 發布說明](https://www.sublimetext.com/blog/articles/sublime-text-3-point-2) 則介紹單一文件的增量差異與 Git 整合。MadEdit 可查 [啟動還原](../../../src/MadEditApp.cpp)、[關閉流程及外掛載入範例](../../../src/MadEditFrame.cpp) 和 [Diff 上色規則](../../../syntax/syntax_diff.syn)。

## 語法、外觀與偏好設定

| Sublime Text 3.2.2 的操作 | MadEdit 現況 | 需要補上的部分 |
| --- | --- | --- |
| **Markdown、JSON、YAML 語法支援** | 有 36 個 `.syn` 檔，未附這三種專用規則 | 副檔名辨識、基本上色、中英文範例與套件安裝驗證 |
| 語法配色與介面主題 | 已有可自訂語法配色及深色編輯區配色 | 完整深色視窗、面板與主題切換 |
| Minimap、全螢幕與專注編輯 | 已有行號、顯示空白及自動換行選項 | 縮圖導覽與專注模式 |
| 自訂鍵盤操作 | 同一指令可有多組快捷鍵 | 連續按鍵組合、可切換鍵位配置與衝突提示 |
| 語言及專案偏好 | 有全域選項、語法規則及個別檔案屬性 | 分層覆寫與設定來源查詢 |

可查 [語法檔清單](../../../syntax/Makefile.am)、[副檔名對照](../../../syntax/extension.list) 與 [Sublime Text 3.0 功能介紹](https://www.sublimetext.com/blog/articles/sublime-text-3-point-0)。

### 常用快捷鍵的衝突

以下以 Windows、Linux 的典型操作比較。對照 [選單設定](../../../src/MadEditFrame.cpp) 及 [編輯指令預設鍵](../../../src/MadEdit/MadEditCommand.cpp)，平台間有部分差異。沿用使用者自訂配置，提供可選的 Sublime 鍵位。

| 按鍵 | MadEdit 原有用途 | Sublime Text 用途 |
| --- | --- | --- |
| Ctrl+P | 列印 | Goto Anything |
| Ctrl+R | 重新載入 | Goto Symbol |
| Ctrl+Shift+R | 切換跨檔搜尋結果 | Goto Symbol in Project |
| Ctrl+W | 依視窗寬度換行 | 關閉分頁 |
| Ctrl+L | 刪除整行的編輯鍵之一 | 選取整行 |
| Ctrl+Shift+L | 剪下整行 | 拆成逐行選區 |
| Ctrl+U | 轉大寫 | 復原選取 |
| Ctrl+M | 註解 | 跳至配對括號 |
| Ctrl+Shift+↑ 或 ↓ | 捲動 | 上下移動整行 |

## MadEdit 應保留的能力

- 文字、欄位、Hex 模式及十六進位搜尋取代。新增的文字操作需區分字元邊界與檔案位元組位置。
- 大型檔案可分段讀取，有整檔載入及文字模式的大小設定。預覽、索引及比較需尊重使用者的資源設定。
- 字元編碼偵測、Big5、GBK、Shift-JIS、Unicode BOM、CRLF、LF、CR 及編碼轉換。
- 繁簡與日文漢字轉換、全半形轉換、正體中文介面與既有翻譯資源。

相關實作見 [檔案載入](../../../src/MadEdit/MadLines.cpp)、[編碼處理](../../../src/MadEdit/MadEncoding.cpp)、[文字轉換](../../../src/MadEdit/MadEditAdvanced.cpp) 與 [桌面套件設定](../../../CMakeLists.txt)。
