# 01 RPM 套件

Linux 發行建置已靜態連結 wxWidgets。RPM 與現有 DEB 使用同一份 CMake 安裝內容：`/usr/lib/madedit-nova`、`/usr/bin/madedit-nova` 捷徑、桌面啟動器與圖示。下載檔名為 `MadEditNova-<版本>-linux-x86_64.rpm`。套件 `Release` 取自 [madedit-nova-static.spec](../../../../madedit-nova-static.spec)。測試版號與軟體版號不同時，修訂號為 `1`。

相依條件對齊 DEB：glibc 2.28、GTK 3 與相同的 X11／字型函式庫。RPM 使用函式庫 soname，方便 Fedora、RHEL 與相容發行版安裝。

## 驗收

- [x] `python3 scripts/package.py linux-x86_64` 同時產出 `.deb`、`.rpm` 與可攜版 `.tar.gz`
- [x] `tests/package.sh` 核對 RPM 名稱、版本、架構，並確認內容與 DEB 相同、不含可攜標記
- [x] 測試套件隔離檢查涵蓋 RPM
- [x] 更新中英文封裝說明，列出製作 RPM 所需的 `rpm` 工具

本機已用 Linux x86-64 建置產出 `MadEditNova-0.2.9-linux-x86_64.rpm`，`tests/package.sh linux-x86_64` 與 `tests/version.py` 通過。
