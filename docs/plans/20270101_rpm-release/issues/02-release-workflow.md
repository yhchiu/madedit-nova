# 02 發行工作流程

沿用現有 [release.yml](../../../../.github/workflows/release.yml)。Linux 工作安裝 `rpm`，封裝後上傳 RPM。發布工作在四個目標都通過後，把 RPM 與其他套件、`SHA256SUMS` 一起放到 GitHub Release。

## 驗收

- [x] Linux 工作安裝 RPM 建置與查詢工具
- [x] 發布清單包含 `MadEditNova-<版本>-linux-x86_64.rpm`，缺檔時不發布
- [x] `tests/release.py` 改為核對九個套件
- [x] 更新 README 與中英文發行說明，列出 RPM 下載檔

`tests/release.py` 與 `tests/manual.py` 已通過。
