# 42 建立可重跑的效能基準

[階段 13 前置](../map.md) · [共用規格與回歸標準](../README.md)

直接前置為 11、16、26、30。

以隔離資料量測啟動、閒置、輸入延遲、檔案清單、手動補全及工作階段寫入。測試與正式套件分離，保留可比較的彙總數字。

## 驗收

- [x] 重跑相同合成資料，區分中位數、P95、常駐記憶體與 CPU，驗證比較工具會指出人為退化，檢查結果無檔名或內容。

Linux Release，使用 Debian 10 目標及 Xvfb。建置 madedit-performance 後執行 `xvfb-run -a python3 tests/performance.py build/linux-debian10-x86_64 > build/baseline.json`，重測加上 `--baseline build/baseline.json`。單跑 `python3 tests/performance.py --self-test` 檢查四種人為退化。超標傳回非零，耗時計算只含應用程式內部操作。

變更預設前首次啟動 149.26 ms，後九次全新設定 OnInit 至首次事件處理中位數 150.75 ms。無法控制 OS 檔案快取，首次值不代表清空快取。RSS 98.05 MiB，閒置 3.4 秒單核 CPU 2.07%（含事件泵）。100 次輸入及復原含更新 P95 12.05 ms。暖機後七次中位數為萬檔掃描 73.45 ms、4,001 行補全 25.55 ms、16 MiB 快照 108.64 ms。第二輪四項門檻均通過，輸出只有指標。
