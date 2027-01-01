# 製作安裝套件與可攜版

[文件目錄](../README.md) · [English](../en/packaging.md)

先準備[建置所需工具](build.md)，並在專案根目錄執行下列指令。程式「關於」視窗、macOS 應用程式套件與下載檔名都使用 [VERSION](../../VERSION) 的版號。要變更版號或試做測試版，請見[發布版本](releases.md)。

[封裝腳本](../../scripts/package.py)每次會用 CMake 安裝到全新的暫存目錄，避免把個人設定打包。正式建置的安裝檔與可攜版都會輸出到 `dist/release/`。[封裝測試](../../tests/package.sh)會比對安裝版與可攜版，檢查 GPLv2 全文、手冊、翻譯和語法定義。

封裝前會檢查版本資料、CMake 快取、建置模式和實際安裝的程式。若檢查失敗，先執行 `python3 scripts/version.py check`，再以相同環境重新建置和封裝。

只有可攜版壓縮檔會在執行檔旁放入空白標記檔 `madedit-nova.portable`。macOS 會在可攜版應用程式簽章前，將標記放入 `Contents/Resources`。安裝套件及直接用 CMake 安裝的程式會使用[個人設定目錄](upgrading.md)。

## Linux x86-64

在 Debian 安裝 `dpkg-dev` 與 `rpm`，讓測試可以核對 DEB 與 RPM 的完整版本。下載檔名使用軟體版號，例如 `0.2.10`。DEB 的 `Version` 欄位另含 Debian 修訂號，例如 `0.2.10-1`。RPM 的 `Release` 取自 [madedit-nova-static.spec](../../madedit-nova-static.spec)。

```sh
./scripts/build.sh linux
python3 scripts/package.py linux-x86_64
./tests/package.sh linux-x86_64 "$(python3 scripts/version.py get --build)"
```

`.deb` 與 `.rpm` 會加入桌面啟動器及 `/usr/bin/madedit-nova`。`.deb` 適用於 Debian 和 Ubuntu，`.rpm` 適用於 Fedora、RHEL 與相容發行版。可攜版 `.tar.gz` 內含 `MadEditNova/madedit-nova`。

## 在 Linux 製作 Windows x64 版

安裝支援 `amd64-unicode` 目標的 NSIS，已測試版本為 NSIS 3.11。測試會在 Xvfb 下使用暫時的 Wine 環境，執行安裝和解除安裝。

```sh
./scripts/build.sh windows
python3 scripts/package.py windows-x86_64
./tests/package.sh windows-x86_64 "$(python3 scripts/version.py get --build)"
```

安裝程式未簽章，會安裝到目前使用者的 `%LOCALAPPDATA%\Programs\MadEdit Nova`。可攜版 ZIP 內含 `MadEditNova\MadEditNova.exe`。

## macOS

請在 Mac 上使用原生封裝工具。Intel 版請將封裝和測試指令中的 `arm64` 改成 `x86_64`。

```sh
./scripts/build.sh macos
python3 scripts/package.py macos-arm64
./tests/package.sh macos-arm64 "$(python3 scripts/version.py get --build)"
```

PKG 會安裝到 `/Applications`，ZIP 內含 `MadEdit Nova.app`。應用程式僅有臨時簽章，下載檔未經 Developer ID 簽章與公證。

四種目標的自動化流程請見[發布版本](releases.md)。
