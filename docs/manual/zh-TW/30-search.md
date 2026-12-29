# 尋找、取代與跳轉

## 單一文件

Ctrl+F 開啟搜尋，輸入文字後看標示及目前筆數。可選 Case Sensitive、Whole Word Only 或 Use Regular Expressions。正規表示式使用 Boost.Xpressive。試用 `item([0-9]+)` 尋找 item12，取代成 `part$1` 可沿用編號。先用 Count 檢查筆數，F3 往後找、Ctrl+F3 往前找。Move Focus to Editor Window 可讓焦點回編輯區。

只改一段時先選取，再勾 Search In Selection，確認 From、To 範圍。Ctrl+H 開取代視窗，先 Find Next 核對，再逐筆 Replace 或 Replace All。要找原始位元組則勾 Find Hex String，輸入 BE 00 3A 或 BE003A，取代欄同樣用十六進位。先在副本測試。

可寫文字模式下，Ctrl+Enter（Find All）將這次全部結果轉成選區，相鄰符合各自保留，零長符合成為插入點。已巡覽的目前筆或首筆為主要選區。輸入後可一次 Ctrl+Z。只想瀏覽時用 Find Next 即可。查詢或文字改變後請等待新結果。

## 跨檔搜尋

Ctrl+Shift+F 開 Find/Replace in Files。選擇來源，輸入查詢，先用 Find。List the First Found Item Only 每檔僅列首筆。Ctrl+Shift+R 切換結果面板，雙擊結果前往位置。來源改變後請重新查詢。

| 來源 | 行為與風險 |
| --- | --- |
| Opened Files in Editor | 查開啟中的內容。勾 Enable Replace 後可取代，確認各分頁再存檔。 |
| Selected Directory | 指定目錄、是否 Include Subdirectories、File Filters（例如 *.cpp;*.h）、Exclude Filters 及編碼。取代時，未開啟的檔案會直接寫回磁碟。務必先備份。取消不會回滾已寫入檔案。 |
| Current workspace (search only) | 等清單就緒才執行。跨所有根，套用工作區排除，檔名篩選和目錄排除。優先用已開啟的編輯內容，其餘依自動偵測或指定編碼讀取。僅搜尋。取消會清除部分結果。 |

工作區文字搜尋略過二進位或 Hex 視圖。找位元組改用 Hex。兩種查詢都會略過超限檔案。留意狀態列的略過及截斷提示。

## 快速抵達與返回

- Ctrl+G 輸入從 1 起算的行號，Ctrl+Shift+G 輸入從 0 起算的位元組位置，兩者都接受 0x 前綴。Ctrl+[、Ctrl+] 跳左、右括號，加 Shift 延伸選取。括號規則由語法提供。
- Search → Goto Anything... 模糊比對分頁、最近檔案及工作區路徑。試輸入 `:42`、`main.cpp:42`、`#total`（檔內文字）或 `@calculate`（目前文件符號）。上下預覽，Esc 取消，Enter 前往。預設 Ctrl+P 是列印，選用 Sublime 配置才改為快速跳轉。
- 用 Navigate Back 與 Navigate Forward 走訪已確認的位置。Toggle Bookmark 切換目前行書籤，Next Bookmark、Previous Bookmark 逐一巡覽，Clear Bookmarks 清除目前文件的書籤。預設沒有綁定 F2。
- Goto Symbol in Project... 查專案符號。在識別字上按 F12 找定義、Shift+F12 找引用。多個候選時用面板核對。可用 Cancel Symbol Indexing 中止索引。關閉背景索引仍可手動查詢，關閉面板後暫時索引會釋放。

符號分析支援 C/C++、Python、JavaScript、TypeScript、JSX 與 TSX，後四者可互查。結果依 ASCII 識別字及詞法規則產生。匯入、動態型別、插值或複雜表達式可能有遺漏，必要時用跨檔文字搜尋交叉檢查。
