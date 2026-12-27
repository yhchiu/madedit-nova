# 從原始碼編譯 MadEdit Nova

[文件目錄](../README.md) · [English](../en/build.md)

若只想使用編輯器，可到 [GitHub Releases](https://github.com/yhchiu/madedit-nova/releases) 下載。要自行編譯，請在包含 `CMakeLists.txt` 的專案根目錄操作。若已解壓原始碼或取得專案副本，可略過下列下載步驟。

```sh
git clone https://github.com/yhchiu/madedit-nova.git
cd madedit-nova
```

[建置腳本](../../scripts/build.sh)需要 Bash、CMake 3.22 以上、Ninja、Python 3.8 以上、`file` 和 `nice`。腳本會用 `curl` 下載 wxWidgets 3.4.0，驗證後再解壓縮。請依目標平台選擇下列步驟。搬移時請保留整個輸出目錄，包含 `syntax`、`locale` 和 `help`。

一般建置從根目錄的 [VERSION](../../VERSION) 取得版號。執行 `python3 scripts/version.py get` 即可查看。若先前設定過環境變數，請執行 `unset MADEDIT_VERSION MADEDIT_TEST_BUILD` 再建置。一般建置遇到不同的 `MADEDIT_VERSION` 會停止。要改版或試用其他版號，請見[發布版本](releases.md)。

## 在 x86-64 Linux 上建置 Linux 版

在 Debian 安裝建置工具後，指定 Linux 目標。完成後可在 GTK 3 桌面啟動編輯器。

```sh
sudo apt install ca-certificates cmake ninja-build curl file util-linux python3 dpkg binutils pkg-config
./scripts/build.sh linux
./dist/linux-x86_64/madedit-nova
```

第一次建置除了 wxWidgets，還會下載約 104 MiB 的 Debian 套件。腳本會驗證指定的 Debian 10 套件索引及各套件的 SHA-256，再將 GCC 8、Boost 和 GTK 系統根目錄解壓到 `build/deps/`，不會安裝到主機系統。安裝程式檔案前，Buster 載入器會檢查啟動所需的函式庫和符號。

此版本以 glibc 2.28、GTK 3.24 和 X11 為基準，靜態連結 wxWidgets、libstdc++ 和 libgcc。其他 Linux 架構使用主機的 C++17 編譯器、Boost 標頭檔和 GTK 3 開發套件。若要用系統已安裝的 wxWidgets 原生編譯，請見 [Autotools](autotools.md)。

## 在 Linux 上交叉編譯 Windows x64 版

除了上述共用工具，還需要 MinGW-w64 和含 Xpressive 的 Boost 標頭檔。在 Debian 執行下列指令。

```sh
sudo apt install libboost-dev g++-mingw-w64-x86-64-posix binutils-mingw-w64-x86-64
./scripts/build.sh windows
```

把整個 `dist/windows-x86_64/` 複製到 Windows，再執行 `MadEditNova.exe`。此建置使用安裝版的設定目錄。腳本會靜態連結 wxWidgets 和 MinGW 執行階段，安裝前會檢查 [Windows 相容性](testing.md)。

## macOS

在 Mac 上安裝 Xcode 命令列工具、CMake、Ninja 和 Boost，接著為本機處理器編譯。使用 Homebrew 安裝 Boost 時，必要時可將 `BOOST_INCLUDE_DIR` 設為 `"$(brew --prefix boost)/include"`。

```sh
./scripts/build.sh macos
open "dist/macos-$(uname -m)/MadEdit Nova.app"
```

若從 Linux 交叉編譯，請準備 OSXCross 和有權使用且包含 AppKit 標頭檔的 macOS SDK。將 `target/bin` 加入 `PATH`，或把 `OSXCROSS_CMAKE` 設為對應的 `*-apple-darwin*-cmake` 啟動器路徑。Linux 主機預設編譯 Apple Silicon 版。Intel 版請執行 `MACOS_ARCH=x86_64 ./scripts/build.sh macos`。安裝套件需在 Mac 上製作。

## 重複建置與離線編譯

- 可用 `./scripts/build.sh linux windows` 一次指定多個目標。在 Linux 省略參數或指定 `all` 時，腳本會依序建置 Linux、Windows 和 macOS。遇到錯誤就停止，已完成的版本會保留在 `dist/`。
- CMake 重複使用 `build/<platform>-<architecture>/`。Buster 另用 `build/linux-debian10-x86_64/`。暫存檔放在 `build/tmp/`。
- 離線建置前，將 `wxWidgets-3.4.0.tar.bz2` 放入 `build/deps/`，或將 `WX_SOURCE_DIR` 指向已解壓的發行版。編譯 Linux x86-64 版還要從已完成的建置複製 `build/deps/debian10-cache/`。`BOOST_INCLUDE_DIR` 應指向包含 `boost/` 的目錄。
- 腳本以單一工作和 `nice -n 15` 執行。在 Linux 會鎖定專案目錄，並在設定和編譯前確認有 2 GiB 可用記憶體。若有 systemd 使用者管理程式，會限制在單一 CPU 的 75% 和 1536 MiB 記憶體，否則限制每個行程的虛擬記憶體為 1536 MiB。

接著可[執行測試](testing.md)或[製作安裝套件與可攜版](packaging.md)。
