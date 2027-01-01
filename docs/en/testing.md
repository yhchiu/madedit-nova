# Test MadEdit Nova

[Documentation](../README.md) · [繁體中文](../zh-TW/testing.md)

Run these checks from the checkout root. See [Building from source](build.md) for the toolchains and [Packaging](packaging.md) for installer checks.

## Checks before compilation

```sh
python3 tests/manual.py
./tests/build-script.sh
python3 scripts/version.py check
python3 tests/version.py
python3 tests/release.py
```

The [manual checks](manual.md) use Python 3.8 or later. The build script test runs on Linux with stub tools. The release test requires PyYAML and simulates publication locally without contacting GitHub.

The version check compares `VERSION`, `configure`, both RPM specs and the newest Debian entry. With CMake installed, `tests/version.py` tests version changes, incorrect tags and stale builds in temporary copies. It also checks test package isolation when `dpkg-deb` and `rpmbuild` are available.

## Checks after compilation

On Linux run the command for each target you built.

```sh
ctest --test-dir build/linux-debian10-x86_64 --output-on-failure
ctest --test-dir build/windows-x86_64 --output-on-failure
```

Use Xvfb, xauth, xdotool and GNU coreutils for GUI checks. Install Git for repository tests and Wine on x86-64 Linux for Windows checks. Review skipped tests when a tool is missing.

- The Linux `paths` test uses a temporary home to check XDG overrides, portable isolation, migration conflicts and interrupted imports. The Hot Exit test restarts the editor to check migrated drafts.
- Linux tests cover editing, search, symbols, comparison, Git, sessions and process handling. Desktop checks exercise the host GTK and Buster's GTK 3.24.5. The Buster run uses single-character Compose rules and disables OpenGL in Xvfb.
- The Windows build checks OS and GUI subsystem version 6.1 and validates direct imports against [the Windows 7 list](../../tests/windows7-imports.txt). Verify new imports on Windows 7 SP1 x64 before updating the list. Load optional newer APIs dynamically and provide a fallback.
- Wine runs in Windows 7 SP1 and Windows 8 modes. It can expose newer APIs in both. Before releasing, also check native Windows 7 SP1 and Windows Server 2012 with a graphical desktop.
