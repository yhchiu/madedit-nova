# 發布版本

[文件目錄](../README.md) · [English](../en/releases.md)

[桌面版發行工作流程](../../.github/workflows/release.yml)會為 Linux x86-64、Windows x64、macOS Apple Silicon 和 macOS Intel 建置並測試[兩種封裝格式](packaging.md)。請先啟用 GitHub Actions，並允許發布工作寫入版本庫內容。

## 試跑流程

- 安裝 PyYAML 後執行 `python3 tests/release.py`，可在本機測試版本選擇、套件缺漏和標籤異動等情況。
- 在 GitHub 選擇 **Actions → MadEdit Nova desktop release → Run workflow**。手動執行一律使用版本 `0.0.0`，產出檔保留七天，即使選擇標籤也不會發布。

## 推送新標籤

只有新推送的 `vMAJOR.MINOR.PATCH` 標籤會觸發發布。推送分支、刪除標籤和預發行標籤都不會發布。請先確認提交內容和遠端版本庫。若 `origin` 是預定的版本庫且 `v0.2.10` 尚未使用，可執行下列指令。

```sh
git tag v0.2.10
git push origin v0.2.10
```

工作流程會從標籤取得版本號。四個目標都通過測試後，流程會確認標籤仍指向建置時的提交，再把八個套件和 `SHA256SUMS` 一起發布到 [GitHub Releases](https://github.com/yhchiu/madedit-nova/releases)。

## 驗證下載檔

在 Linux 上將下載的套件和同一版本的 `SHA256SUMS` 放在同一個目錄。於該目錄執行下列指令，確認套件檔名旁顯示 `OK`。

```sh
sha256sum --check --ignore-missing SHA256SUMS
```
