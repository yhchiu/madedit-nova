# 70 選單和快捷鍵對照

[工作單地圖](../map.md) · [驗收規格](../spec.md)

直接前置為69。

列出所有選單、編輯指令、別名鍵、兩平台、可選配置及局部按鍵。

## 驗收

- [x] 程式比對 CommandTable、AddDefaultBindings、navigationKeys 和繁中語系，檢查命令數、平台差異與鍵位衝突。

scripts/manual-keys.py --check 及 tests/manual.py 通過。核對 Windows 331、Linux 330 個可派送指令，各 132 組預設鍵、13 組可選覆寫。另查各視窗事件與滑鼠操作。
