# 發布版本

[文件目錄](../README.md) · [English](../en/releases.md)

[桌面版發行工作流程](../../.github/workflows/release.yml)會為 Linux x86-64、Windows x64、macOS Apple Silicon 和 macOS Intel 建置並測試[安裝檔與可攜版](packaging.md)。請先啟用 GitHub Actions，並允許發布工作寫入版本庫內容。

## 管理版號

[VERSION](../../VERSION) 是軟體版號的唯一來源。下載原始碼包後，即使沒有 Git 也可以查詢。版號採用 `主版號.次版號.修訂號` 三段數字，每段為 0 到 65535，不補前導零。Windows 檔案和產品版本會再補一段 `.0`，安裝程式顯示原本的三段版號。

在專案根目錄執行[版號工具](../../scripts/version.py)。下表的升版範例各自從 `0.2.9` 開始，每次只需選一種。

| 操作 | 指令 | 結果 |
| --- | --- | --- |
| 查詢 | `python3 scripts/version.py get` | `0.2.9` |
| 指定版本 | `python3 scripts/version.py set 0.2.10` | `0.2.10` |
| 修正錯誤 | `python3 scripts/version.py bump patch` | `0.2.10` |
| 新增相容功能 | `python3 scripts/version.py bump minor` | `0.3.0` |
| 不相容變更 | `python3 scripts/version.py bump major` | `1.0.0` |

`set` 和 `bump` 會同步更新 `VERSION`、隨附的 `configure` 版本欄位及兩份 RPM 規格檔的 `Version`，並保留各自的 `Release`。若 Debian 最新一筆的軟體版號不同，工具會在 [debian/changelog](../../debian/changelog) 開頭新增修訂號為 `1` 的 `UNRELEASED` 紀錄。請審閱變更說明，保留歷史紀錄。

只修正封裝時，維持軟體版號，按需要增加對應 RPM 的 `Release` 或新增 Debian 修訂紀錄。正式 DEB 使用最新紀錄的完整版本。正式 RPM 使用 `madedit-nova-static.spec` 的 `Release`。執行 `python3 scripts/version.py check` 驗證一致性，再重新建置和[測試套件](packaging.md)。

## 試跑流程

若要測試其他版號，可在子 Shell 中設定環境變數。下例使用 Linux。測試模式預設為 `0.0.0`，也可另設 `MADEDIT_VERSION`。建置、封裝和驗證三個步驟都要使用同一組環境變數。

```sh
(
  set -e
  export MADEDIT_TEST_BUILD=1 MADEDIT_VERSION=0.0.0
  ./scripts/build.sh linux
  python3 scripts/package.py linux-x86_64
  ./tests/package.sh linux-x86_64 "$(python3 scripts/version.py get --build)"
)
```

測試套件會寫入 `dist/test-release/`。測試版號與軟體版號不同時，測試 DEB 與 RPM 使用修訂號 `1`。測試和正式建置共用編譯目錄，離開子 Shell 後請重新執行一般建置，再製作正式套件。

在 GitHub 選擇 **Actions → MadEdit Nova desktop release → Run workflow**。手動執行固定使用測試版號 `0.0.0`，產出檔保留七天，即使選擇標籤也不會發布。也可依[測試指南](testing.md)在本機模擬發布。

## 推送新標籤

先審查並提交版號相關變更，確認工作目錄乾淨、`origin` 正確，而且標籤尚未使用。下列指令會建立附註標籤並觸發正式發布。

```sh
version=$(python3 scripts/version.py check) &&
git tag -a "v$version" -m "MadEdit Nova $version" &&
git push origin "v$version"
```

只有新推送的 `vMAJOR.MINOR.PATCH` 標籤會觸發發布。工作流程會在取出原始碼後執行 `python3 scripts/version.py check --tag "$GITHUB_REF_NAME"`。標籤必須和該提交的 `VERSION` 完全相符。四個目標都通過測試後，流程會確認標籤仍指向建置時的提交，再把九個套件和 `SHA256SUMS` 一起發布到 [GitHub Releases](https://github.com/yhchiu/madedit-nova/releases)。

## 驗證下載檔

在 Linux 上將下載的套件和同一版本的 `SHA256SUMS` 放在同一個目錄。於該目錄執行下列指令，確認套件檔名旁顯示 `OK`。

```sh
sha256sum --check --ignore-missing SHA256SUMS
```
