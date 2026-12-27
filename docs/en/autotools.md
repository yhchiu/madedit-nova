# Native Linux builds with Autotools

[Documentation](../README.md) · [繁體中文](../zh-TW/autotools.md)

Use this route to link against your installed libraries. The [release build](build.md) uses a Debian 10 sysroot on Linux x86-64. A native build may require newer libraries at runtime.

Source archives include `configure` and build without Git. Maintainers should use the [version tool](releases.md) to keep [VERSION](../../VERSION) and `configure` in sync. Run `configure` and `make` again after a version change. Configuration stops if the embedded version, `VERSION` or an exported `MADEDIT_VERSION` disagree.

## Use the system wxWidgets

Install a C++17 compiler, GNU Make, gettext, pkg-config, Python 3.8 or later, Boost headers including Xpressive, GTK 3 development files and wxGTK 3.4.0 or later with AUI, core, net, base and IPC enabled. From the source root run

```sh
wx-config --version
mkdir -p build/native
cd build/native
../../configure
make
make check
./madedit-nova
```

If Boost lives elsewhere, pass `--with-boost=PATH` to `configure`. The path must contain `boost/`. For GUI test dependencies see [Testing](testing.md).

## Build wxWidgets locally

If your distribution has an older wxWidgets, install CMake and Ninja and unpack the official wxWidgets 3.4.0 release next to the MadEdit Nova source directory. Start from the MadEdit Nova root with a fresh build directory.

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

Keep the wxWidgets build tree available while using its shared libraries. The macOS and MSYS2 MinGW makefiles under `makefiles/` accept `WXCONFIG`. The Dev-C++ and Visual Studio 2003/2005 projects are historical.

## Installed resources

Autotools installs syntax files and offline help under `share/madedit-nova/` and `madedit-nova.mo` catalogs under `share/locale/`. Run `make -C po update-po` from the configured build directory to refresh translations.
