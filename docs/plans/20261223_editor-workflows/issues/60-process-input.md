# 60 外部程序文字輸入

[階段 17A](../map.md) · [產品定位與回歸標準](../README.md)

直接前置為 59。

共用 MadProcess，新增可選的標準輸入。讀寫可同時進行，沿用既有程序群組、取消、輸出限制及字面參數，不寫入暫存檔。

## 驗收

- [x] 測試大量雙向資料、空輸入、提前退出、取消與輸出超限。保留建置和 Git 行為，驗證 Linux 及 Windows 目標。

## 驗證紀錄

使用記憶體內的雙向傳輸。工具先輸出 128 KiB，再回送 512 KiB 及中文，另測無資料、忽略標準錯誤、提前退出、輸出消費者中止及子程序不讀取時取消。Linux 的本機 socket pair 需要允許本機通訊，隔離沙箱中無法建立，改在一般測試環境通過。

Linux Debian 10 目標的 process、git、wxgtk-integration、debian10-runtime 4/4 通過。Windows 7 匯入檢查及 Wine Win7、NT 6.2 共 3/3 通過，兩種 Wine 設定均執行程序測試。未使用原生 Windows。
