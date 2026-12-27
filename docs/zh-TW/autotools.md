# 使用 Autotools 在 Linux 原生編譯

[文件目錄](../README.md) · [English](../en/autotools.md)

希望連結系統已安裝的函式庫時，可以使用 Autotools。Linux x86-64 的[發行版建置流程](build.md)使用 Debian 10 系統根目錄。原生編譯的執行檔可能需要較新的函式庫。

原始碼包已附上 `configure`，離線編譯不需要 Git。維護者請用[版號工具](releases.md)同步更新 [VERSION](../../VERSION) 和 `configure`。變更版號後，請重新執行 `configure` 和 `make`。若 `configure` 內的版本、`VERSION` 或已設定的 `MADEDIT_VERSION` 互相衝突，設定程序會停止。

## 使用系統的 wxWidgets

請安裝 C++17 編譯器、GNU Make、gettext、pkg-config、Python 3.8 以上、含 Xpressive 的 Boost 標頭檔、GTK 3 開發套件，以及已啟用 AUI、core、net、base 和 IPC 的 wxGTK 3.4.0 以上版本。在原始碼根目錄執行下列指令。

```sh
wx-config --version
mkdir -p build/native
cd build/native
../../configure
make
make check
./madedit-nova
```

若 Boost 安裝在別處，執行 `configure` 時加上 `--with-boost=PATH`，路徑須包含 `boost/`。圖形介面測試所需工具請見[測試指南](testing.md)。

## 在本機編譯 wxWidgets

若發行版提供的 wxWidgets 太舊，請安裝 CMake 和 Ninja，將官方 wxWidgets 3.4.0 原始碼解壓到 MadEdit Nova 原始碼目錄的上一層。回到 MadEdit Nova 根目錄，使用新的建置目錄執行下列指令。

```sh
cmake -S ../wxWidgets-3.4.0 -B ../wx-build -G Ninja \
    -DCMAKE_BUILD_TYPE=Release -DwxUSE_WEBVIEW=OFF -DwxUSE_STC=OFF
nice -n 15 cmake --build ../wx-build --target wxaui wxnet -j1
mkdir -p build/local-wx
cd build/local-wx
../../configure --with-wx-config="$PWD/../../../wx-build/wx-config"
make
make check
```

使用這些共享函式庫期間，請保留 wxWidgets 建置目錄。`makefiles/` 內的 macOS 和 MSYS2 MinGW 建置檔可用 `WXCONFIG` 指定工具。Dev-C++ 和 Visual Studio 2003/2005 專案僅供歷史參考。

## 安裝後的資源

Autotools 會把語法檔和離線手冊安裝到 `share/madedit-nova/`，`madedit-nova.mo` 翻譯檔則位於 `share/locale/`。要更新翻譯來源，請在已設定好的建置目錄執行 `make -C po update-po`。
