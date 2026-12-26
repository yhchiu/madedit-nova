# 資料夾、專案與側欄

## 從一個資料夾開始

File → Open Folder... 選根目錄。View → Side Bar 顯示或隱藏清單，Focus Side Bar 將焦點移入。方向鍵展開或收合，空白鍵唯讀預覽前 50 行、每行最多 256 字元，Enter 開檔，Esc 返回。也可在 Goto Anything 輸入部分相對路徑。

預設開啟時掃描一次。File → Refresh Folder 立即重讀。Watch Workspace 每兩秒在背景比對路徑、大小和修改時間。若工具保留大小及時間請手動更新。已開分頁保留修改。清單不跟隨連結。個人 [MadEdit] 的 WorkspaceExclude 以分號分隔名稱樣式，預設排除 .git、.svn、.hg、node_modules。

## 共用多個目錄

File → Save Project As... 將清單存為 UTF-8 的 .mad-project。Add Folder to Project... 擴增根目錄後依提示儲存。Open Project... 開啟定義。可自行編輯後儲存再 Refresh Folder。另存時相對路徑會重算並保留其他區段。專案開啟時不自動執行建置。

```
[Folders]
app=src
checks=tests
[Project]
Exclude=generated;*.tmp
```

用唯一標籤指定相對專案檔的路徑或絕對路徑。最多 64 個根、定義 256 KiB。清單與索引用標籤和路徑辨識，同一檔案歸最內層根目錄。缺失根仍保留，全部不可用時保留原工作區。路徑恢復後重新整理。

Ctrl+Alt+P（Switch Workspace...）切換最近 12 筆，保留分頁和修改。側欄狀態、仍開啟的作用中分頁及配置保存在本機。不要把草稿或個人設定當作專案共享。跨根查找見[搜尋](30-search.md)，設定優先序見[偏好](60-settings.md)。
