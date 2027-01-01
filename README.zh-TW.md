<img src="images/256x256/madedit-nova.png" width="96" height="96" alt="" align="right">

# MadEdit Nova

[English](README.md) · 繁體中文 · [下載](https://github.com/yhchiu/madedit-nova/releases) · [使用手冊](docs/manual/README.md) · [GPLv2](LICENSE)

MadEdit Nova 是支援 **Windows、Linux 與 macOS** 的文字與十六進位編輯器。你可以在同一個分頁編輯原始碼、整欄修改資料，或直接檢查檔案的位元組。

## 特色

- **[三種編輯模式](docs/manual/zh-TW/20-edit.md)** — 按 `Alt+1` 編輯文字、`Alt+2` 選取矩形區塊、`Alt+3` 切換到十六進位模式。
- **[多游標編輯](docs/manual/zh-TW/30-search.md)** — 逐一選取重複的字詞，或用正規表示式選取所有符合項目，一次修改多處。
- **[程式碼編輯](docs/manual/zh-TW/35-automation.md)** — 補全字詞、插入程式碼片段、摺疊區塊，或把重複的編輯動作錄成巨集。
- **[編碼與文字轉換](docs/manual/zh-TW/25-format.md)** — 偵測及轉換檔案編碼、變更換行格式，或在繁體與簡體中文之間轉換。
- **[專案導覽](docs/manual/zh-TW/40-workspace.md)** — 跨資料夾搜尋、跳到符號的定義或引用位置，也能[分割視圖](docs/manual/zh-TW/50-display.md)對照同一檔案的不同段落。
- **[檢查變更](docs/manual/zh-TW/45-compare.md)** — 將編輯中的內容與磁碟檔案、Git HEAD 或暫存區比對，逐段預覽或還原修改。

![MadEdit Nova 繁中介面使用深色主題，藍色標記指出將 total 改為 subtotal 的兩行](docs/images/edit-zh-TW.png)

## 安裝

建議前往 **[GitHub Releases](https://github.com/yhchiu/madedit-nova/releases)** 下載 MadEdit Nova。若尚未提供套件，也可以參考[自行編譯指南](docs/zh-TW/build.md)。

在 **Assets** 選擇符合系統與處理器的檔案。檔名以 `MadEditNova-<版本號>-` 開頭，後面接下表的名稱。

| 平台 | 安裝版 | 可攜版 |
| --- | --- | --- |
| Windows x64 | `windows-x86_64-setup.exe` | `windows-x86_64-portable.zip` |
| Linux x86-64 搭配 GTK 3 | `linux-x86_64.deb` 或 `linux-x86_64.rpm` | `linux-x86_64-portable.tar.gz` |
| macOS Apple Silicon | `macos-arm64.pkg` | `macos-arm64-portable.zip` |
| macOS Intel | `macos-x86_64.pkg` | `macos-x86_64-portable.zip` |

下載安裝版後，請執行對應的安裝程式。`.deb` 適用於 Debian 和 Ubuntu，`.rpm` 適用於 Fedora、RHEL 與相容發行版。Windows 安裝程式未簽章，macOS 套件未經 Developer ID 簽章與公證。

使用可攜版時，請將整個壓縮檔解壓至可寫入的資料夾。Windows 執行 `MadEditNova.exe`，Linux 執行 `./madedit-nova`，macOS 開啟 `MadEdit Nova.app`。可攜版的設定與草稿會保存在執行檔或應用程式旁的 `data/madedit-nova/`，搬移或升級時請保留 `data` 資料夾。

[系統需求](docs/manual/zh-TW/00-start.md) · [設定位置與升級](docs/zh-TW/upgrading.md)

## 使用方法

用[範例專案](docs/manual/zh-TW/70-examples.md)試做上圖的修改，無須安裝 Python。若要顯示藍色的變更標記，請開啟「檢視 → 行號與標記 → 顯示行號」及「檢視 → 變更追蹤 → 增量差異比對」。

1. 按 **Ctrl+O** 開啟 [report.py](docs/manual/examples/src/report.py) 的副本。離線手冊的 `help/examples/src/` 也有這個檔案。
2. 把游標放在第 6 行的 `total` 字內。按一次 **Ctrl+D** 選取函式名稱，再按一次，連第 14 行的 `total` 也一起選取。
3. 輸入 `subtotal`，再按 **Esc**。兩處函式名稱會一起改變，引號內的 `Total` 維持原樣。
4. 按 **Alt+3**，再按 **Ctrl+Home**。開頭三個位元組 `22 22 22` 正好對應原始碼開頭的三個雙引號。按 **Tab** 可在十六進位區與文字區之間切換，按 **Alt+1** 回到文字模式。

![繁中介面的十六進位模式同時反白 report.py 開頭三個位元組和右側對應的雙引號](docs/images/hex-zh-TW.png)

按 **Ctrl+Shift+P** 可依名稱搜尋指令，按 **F1** 開啟離線使用手冊。

[圖解實作](docs/manual/zh-TW/05-tour.md) · [快捷鍵對照表](docs/manual/zh-TW/90-keys.md) · [疑難排解](docs/manual/zh-TW/80-faq.md) · [專案文件](docs/README.md) · [專案沿革與授權](docs/zh-TW/credits.md) · [版本紀錄](docs/zh-TW/history.md)
