# 製作安裝套件與可攜版

[文件目錄](../README.md) · [English](../en/packaging.md)

先準備[建置所需工具](build.md)。編譯時將 `MADEDIT_VERSION` 設為以點分隔的三段數字。版本會顯示在「關於」視窗、macOS 應用程式套件和檔名中。以下以 `0.2.10` 為例。

[封裝腳本](../../scripts/package.py)每次會用 CMake 安裝到全新的暫存目錄，避免把個人設定打包。兩種格式都會輸出到 `dist/release/`。[封裝測試](../../tests/package.sh)會比對安裝版與可攜版，檢查 GPLv2 全文、手冊、翻譯和語法定義。

## Linux x86-64

```sh
MADEDIT_VERSION=0.2.10 ./scripts/build.sh linux
python3 scripts/package.py linux-x86_64
./tests/package.sh linux-x86_64 0.2.10
```

`.deb` 會加入桌面啟動器及 `/usr/bin/madedit-nova`。可攜版 `.tar.gz` 內含 `MadEditNova/madedit-nova`。

## 在 Linux 製作 Windows x64 版

安裝支援 `amd64-unicode` 目標的 NSIS，已測試版本為 NSIS 3.11。測試會在 Xvfb 下使用暫時的 Wine 環境，執行安裝和解除安裝。

```sh
MADEDIT_VERSION=0.2.10 ./scripts/build.sh windows
python3 scripts/package.py windows-x86_64
./tests/package.sh windows-x86_64 0.2.10
```

安裝程式未簽章，會安裝到目前使用者的 `%LOCALAPPDATA%\Programs\MadEdit Nova`。可攜版 ZIP 內含 `MadEditNova\MadEditNova.exe`。

## macOS

請在 Mac 上使用原生封裝工具。Intel 版請將封裝和測試指令中的 `arm64` 改成 `x86_64`。

```sh
MADEDIT_VERSION=0.2.10 ./scripts/build.sh macos
python3 scripts/package.py macos-arm64
./tests/package.sh macos-arm64 0.2.10
```

PKG 會安裝到 `/Applications`，ZIP 內含 `MadEdit Nova.app`。應用程式僅有臨時簽章，下載檔未經 Developer ID 簽章與公證。

四種目標的自動化流程請見[發布版本](releases.md)。
