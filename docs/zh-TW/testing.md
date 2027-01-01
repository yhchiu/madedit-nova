# 測試 MadEdit Nova

[文件目錄](../README.md) · [English](../en/testing.md)

請在專案根目錄執行下列檢查。工具鏈設定請見[自行編譯](build.md)，安裝包檢查請見[封裝指南](packaging.md)。

## 編譯前檢查

```sh
python3 tests/manual.py
./tests/build-script.sh
python3 scripts/version.py check
python3 tests/version.py
python3 tests/release.py
```

[手冊檢查](manual.md)使用 Python 3.8 以上。建置腳本測試在 Linux 上以模擬工具執行。發行測試需要 PyYAML，會在本機模擬發布流程，不會連線到 GitHub。

版號檢查會比對 `VERSION`、`configure`、兩份 RPM 規格檔和 Debian 最新一筆紀錄。`tests/version.py` 需要 CMake，會在暫存副本測試升版、錯誤的標籤和過期的建置。有 `dpkg-deb` 與 `rpmbuild` 時也會驗證測試套件的輸出位置。

## 編譯後檢查

在 Linux 上依照已建置的目標執行對應指令。

```sh
ctest --test-dir build/linux-debian10-x86_64 --output-on-failure
ctest --test-dir build/windows-x86_64 --output-on-failure
```

圖形介面測試需要 Xvfb、xauth、xdotool 和 GNU coreutils。版本庫測試需要 Git，Windows 版測試需要在 x86-64 Linux 上安裝 Wine。若缺少工具，請確認哪些測試遭到略過。

- Linux 的 `paths` 測試在暫存家目錄驗證 XDG 變數、可攜版隔離、移轉衝突與中斷後續傳。Hot Exit 測試會重啟編輯器，檢查匯入的草稿。
- Linux 測試涵蓋編輯、搜尋、符號、比較、Git、工作階段和行程控制。桌面測試會分別使用主機的 GTK 與 Buster 的 GTK 3.24.5。Buster 測試的每條 Compose 規則只輸出一個字元，並在 Xvfb 停用 OpenGL。
- Windows 建置會檢查作業系統和圖形子系統的版本是否為 6.1，並以 [Windows 7 清單](../../tests/windows7-imports.txt)核對直接匯入的函式。更新清單前，請先在 Windows 7 SP1 x64 確認新增的函式可用。較新的選用 API 請動態載入，並提供替代作法。
- Wine 分別使用 Windows 7 SP1 與 Windows 8 模式，兩種模式都可能提供較新的 API。發行前也請在原生 Windows 7 SP1 和具備圖形桌面的 Windows Server 2012 上驗證。
