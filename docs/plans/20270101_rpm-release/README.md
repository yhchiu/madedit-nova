# Linux RPM 與發行流程

2027-01-01 規劃。GitHub 倉庫已有 [桌面版發行工作流程](../../../.github/workflows/release.yml)，會發布 Windows、macOS 與 Linux DEB／可攜版。Linux 安裝檔目前只有 DEB。本輪補上與 DEB 相同內容的 RPM，並讓發行流程一併發布。

## 順序

| 工作單 | 交付 |
| --- | --- |
| [01 RPM 套件](issues/01-rpm-package.md) | `package.py` 產出 RPM，測試核對內容與版本 |
| [02 發行工作流程](issues/02-release-workflow.md) | Release workflow 安裝 RPM 工具並發布 RPM |

## 提交

1. `feat: package a Linux RPM with the DEB and portable archive`
2. `ci: publish the Linux RPM from the desktop release workflow`

完成各單測試後再提交，然後才開始下一單。

01 與 02 的本機檢查已通過。推送到 GitHub 後，發行流程才會在遠端生效。
