# Create installers and portable archives

[Documentation](../README.md) · [繁體中文](../zh-TW/packaging.md)

Start with the [build prerequisites](build.md) and run the commands below at the source root. The About dialog, macOS bundle and download filenames use [VERSION](../../VERSION). See [Release versions](releases.md) to update the version or try a test build.

[The packaging script](../../scripts/package.py) starts from a fresh CMake install to keep local settings out of the archives. It writes the release installers and portable archives to `dist/release/`. The [package tests](../../tests/package.sh) compare the installed and portable files, including the GPLv2 text, help, translations and syntax definitions.

Packaging checks the source metadata, CMake cache, build mode and installed application. If a version check fails, run `python3 scripts/version.py check`, then rebuild and package in the same environment.

Only portable archives include the empty `madedit-nova.portable` marker beside the executable. On macOS the marker goes inside `Contents/Resources` before signing the portable app. Installers and plain CMake installs use the [per-user settings directory](upgrading.md).

## Linux x86-64

Install `dpkg-dev` and `rpm` on Debian so the test can compare the full DEB and RPM versions. The filename uses the upstream version, such as `0.2.10`. The DEB version includes the Debian revision, such as `0.2.10-1`. The RPM `Release` comes from [madedit-nova-static.spec](../../madedit-nova-static.spec).

```sh
./scripts/build.sh linux
python3 scripts/package.py linux-x86_64
./tests/package.sh linux-x86_64 "$(python3 scripts/version.py get --build)"
```

The `.deb` and `.rpm` add a desktop launcher and `/usr/bin/madedit-nova`. The `.deb` is for Debian and Ubuntu. The `.rpm` is for Fedora, RHEL and compatible distributions. The portable `.tar.gz` contains `MadEditNova/madedit-nova`.

## Windows x64 from Linux

Install NSIS with the `amd64-unicode` target (tested with NSIS 3.11). The test runs the installer and uninstaller in a temporary Wine prefix under Xvfb.

```sh
./scripts/build.sh windows
python3 scripts/package.py windows-x86_64
./tests/package.sh windows-x86_64 "$(python3 scripts/version.py get --build)"
```

The unsigned installer targets `%LOCALAPPDATA%\Programs\MadEdit Nova` for the current user. The portable ZIP contains `MadEditNova\MadEditNova.exe`.

## macOS

Use native packaging tools on a Mac. For Intel, replace `arm64` with `x86_64` in the package and test commands.

```sh
./scripts/build.sh macos
python3 scripts/package.py macos-arm64
./tests/package.sh macos-arm64 "$(python3 scripts/version.py get --build)"
```

The PKG installs into `/Applications`. The ZIP contains `MadEdit Nova.app`. The app has an ad hoc signature. These downloads lack Developer ID signing and notarization.

See [Publishing a release](releases.md) for the four-target workflow.
