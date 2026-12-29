# 13 Dockerfile、Dotenv 與 Git Ignore

[工作單與進度](../map.md) · [效能限制與共同驗收](../spec.md) · [停止與通知](../spec.md#停止與通知)

直接前置為 06。

建立 Dockerfile、Dotenv、Git Ignore 三份規則。涵蓋 `Dockerfile`、`Containerfile`、`Dockerfile.dev`、`.env`、`.env.local`、`.env.production`、`.gitignore`，並檢查 `.dockerignore` 可共用的語法範圍。

## 驗收

- [x] 分別測指令、續行、鍵值、引號內的 `#`、否定樣式及跳脫。測試資料由程式在隔離目錄生成，僅用合成值。不得讀取真實環境設定或提交環境檔。
- [x] 測試相似名稱與 `.env.json` 的衝突優先序。確認正常檔案開啟不受影響，僅依文字分色，不展開變數或執行命令。
- [x] 核對固定成本與功能相容性，效能樣本併入 [工作單 14 的本機量測](../spec.md#本輪適用方式)。

## 驗證紀錄

僅表列完整名稱套用專用規則，已知副檔名仍優先。使用隔離合成文字驗證 Docker 指令與續行、引號內井字號、註解、跳脫與否定。Dotenv 的鍵為普通文字。dockerignore 僅共用註解、否定和分隔符，不判斷忽略規則。
