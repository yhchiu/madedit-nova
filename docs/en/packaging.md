# Create installers and portable archives

[Documentation](../README.md) · [繁體中文](../zh-TW/packaging.md)

Start with the [build prerequisites](build.md). Set `MADEDIT_VERSION` to three numbers separated by dots when compiling. The version appears in the About dialog, macOS bundle and filenames. The examples use `0.2.10`.

[The packaging script](../../scripts/package.py) starts from a fresh CMake install to keep local settings out of the archives. It writes both formats to `dist/release/`. The [package tests](../../tests/package.sh) compare the installed and portable files, including the GPLv2 text, help, translations and syntax definitions.

## Linux x86-64

```sh
MADEDIT_VERSION=0.2.10 ./scripts/build.sh linux
python3 scripts/package.py linux-x86_64
./tests/package.sh linux-x86_64 0.2.10
```

The `.deb` adds a desktop launcher and `/usr/bin/madedit-nova`. The portable `.tar.gz` contains `MadEditNova/madedit-nova`.

## Windows x64 from Linux

Install NSIS with the `amd64-unicode` target (tested with NSIS 3.11). The test runs the installer and uninstaller in a temporary Wine prefix under Xvfb.

```sh
MADEDIT_VERSION=0.2.10 ./scripts/build.sh windows
python3 scripts/package.py windows-x86_64
./tests/package.sh windows-x86_64 0.2.10
```

The unsigned installer targets `%LOCALAPPDATA%\Programs\MadEdit Nova` for the current user. The portable ZIP contains `MadEditNova\MadEditNova.exe`.

## macOS

Use native packaging tools on a Mac. For Intel, replace `arm64` with `x86_64` in the package and test commands.

```sh
MADEDIT_VERSION=0.2.10 ./scripts/build.sh macos
python3 scripts/package.py macos-arm64
./tests/package.sh macos-arm64 0.2.10
```

The PKG installs into `/Applications`. The ZIP contains `MadEdit Nova.app`. The app has an ad hoc signature. These downloads lack Developer ID signing and notarization.

See [Publishing a release](releases.md) for the four-target workflow.
