# 13 Dockerfile、Dotenv 與 Git Ignore

[工作單與進度](../map.md) · [效能限制與共同驗收](../spec.md) · [停止與通知](../spec.md#停止與通知)

直接前置為 06。

建立 Dockerfile、Dotenv、Git Ignore 三份規則。涵蓋 `Dockerfile`、`Containerfile`、`Dockerfile.dev`、`.env`、`.env.local`、`.env.production`、`.gitignore`，並檢查 `.dockerignore` 可共用的語法範圍。

## 驗收

- [ ] 分別測指令、續行、鍵值、引號內的 `#`、否定樣式及跳脫。測試資料由程式在隔離目錄生成，僅用合成值。不得讀取真實環境設定或提交環境檔。
- [ ] 測試相似名稱與 `.env.json` 的衝突優先序。確認正常檔案開啟不受影響，僅依文字分色，不展開變數或執行命令。
- [ ] 依共同規格記錄功能與效能比較。若無法維持或確認效能，立即停下並通知使用者。
