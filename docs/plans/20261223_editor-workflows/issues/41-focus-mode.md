# 41 專注編輯模式

[階段 11](../map.md)

用 Shift+F11 進入專注編輯，暫時隱藏周邊介面，保留文件狀態，退出時恢復原來的顯示模式。

## 驗收

- [x] 測試一般與全螢幕下切換、快捷鍵、配置和文件狀態還原。

Linux CTest 9/9 與 Windows x64 Wine 1/1 通過。另以 Xvfb 確認置中、命令面板與兩種視窗配置還原。建置腳本測試、Autotools 主要物件編譯及兩份手動 Makefile 試跑通過。缺少 OSXCross 與 macOS SDK，未實機驗證 macOS。
