# Build MadEdit Nova from source

[Documentation](../README.md) · [繁體中文](../zh-TW/build.md)

Use [GitHub Releases](https://github.com/yhchiu/madedit-nova/releases) for ready-to-run packages. To compile the editor, start in the directory containing `CMakeLists.txt`. If you already have a source archive or checkout, skip the clone step.

```sh
git clone https://github.com/yhchiu/madedit-nova.git
cd madedit-nova
```

[The build script](../../scripts/build.sh) uses Bash, CMake 3.22 or later, Ninja, Python 3.8 or later, `file` and `nice`. It downloads wxWidgets 3.4.0 with `curl` and verifies the archive before extracting it. Choose one target below. Keep the whole output directory together, including `syntax`, `locale` and `help`.

Normal builds read [VERSION](../../VERSION) at the source root. Run `python3 scripts/version.py get` to see it. If you previously exported overrides, run `unset MADEDIT_VERSION MADEDIT_TEST_BUILD` before building. A conflicting `MADEDIT_VERSION` stops a normal build. See [Release versions](releases.md) to change or test a version.

## Linux on x86-64

On Debian, install the build tools and run the Linux target. Start the resulting program on a GTK 3 desktop.

```sh
sudo apt install ca-certificates cmake ninja-build curl file util-linux python3 dpkg binutils pkg-config
./scripts/build.sh linux
./dist/linux-x86_64/madedit-nova
```

The first build downloads about 104 MiB of Debian packages in addition to wxWidgets. The script checks the pinned Debian 10 index and each package's SHA-256, then extracts GCC 8, Boost and a GTK sysroot under `build/deps/`. These packages stay local to the build. The Buster loader checks startup dependencies and symbols before installation.

This build targets glibc 2.28, GTK 3.24 and X11. It links wxWidgets, libstdc++ and libgcc statically. Other Linux architectures use the host C++17 compiler, Boost headers and GTK 3 development files. For a native build with an installed wxWidgets, see [Autotools](autotools.md).

## Windows x64 from Linux

Install the common tools above plus MinGW-w64 and Boost headers with Xpressive. On Debian run

```sh
sudo apt install libboost-dev g++-mingw-w64-x86-64-posix binutils-mingw-w64-x86-64
./scripts/build.sh windows
```

Copy `dist/windows-x86_64/` to Windows and run `MadEditNova.exe`. This build uses the installed settings location. The script links wxWidgets and the MinGW runtime statically and checks [Windows compatibility](testing.md) before installing.

## macOS

On a Mac with the Xcode command line tools, CMake, Ninja and Boost, build for the host processor. For Homebrew Boost, set `BOOST_INCLUDE_DIR` to `"$(brew --prefix boost)/include"` if needed.

```sh
./scripts/build.sh macos
open "dist/macos-$(uname -m)/MadEdit Nova.app"
```

From Linux, use OSXCross and a macOS SDK you are authorized to use, including AppKit headers. Add `target/bin` to `PATH` or set `OSXCROSS_CMAKE` to the appropriate `*-apple-darwin*-cmake` launcher. The Linux host defaults to Apple Silicon. For Intel use `MACOS_ARCH=x86_64 ./scripts/build.sh macos`. Create installers on a Mac.

## Rebuild or work offline

- Combine targets with `./scripts/build.sh linux windows`. On Linux, no arguments or `all` requests Linux, Windows and macOS in that order. The first failure stops the script. Completed builds remain in `dist/`.
- CMake reuses `build/<platform>-<architecture>/`, with `build/linux-debian10-x86_64/` reserved for Buster. Temporary files go in `build/tmp/`.
- For offline builds, put `wxWidgets-3.4.0.tar.bz2` in `build/deps/` or point `WX_SOURCE_DIR` at an unpacked release. For Linux x86-64, also copy `build/deps/debian10-cache/` from a completed build. `BOOST_INCLUDE_DIR` should contain the `boost/` directory.
- The script uses one job and `nice -n 15`. On Linux it locks the checkout and checks for 2 GiB of available RAM before configuring and compiling. A systemd user manager limits the build to 75% of one CPU and 1536 MiB of RAM. Otherwise the script limits each process to 1536 MiB of virtual memory.

Next, [run the tests](testing.md) or [create installers and portable archives](packaging.md).
