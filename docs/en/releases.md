# Publish a release

[Documentation](../README.md) · [繁體中文](../zh-TW/releases.md)

The [desktop release workflow](../../.github/workflows/release.yml) builds and tests the [installers and portable archives](packaging.md) on Linux x86-64, Windows x64, macOS Apple Silicon and macOS Intel. Enable GitHub Actions and allow the publish job to write repository contents.

## Manage the version

[VERSION](../../VERSION) is the source of the application version, even in a source archive without Git. Use `MAJOR.MINOR.PATCH` with three integers from 0 through 65535 and no leading zeros. Windows file and product versions append `.0`. The installer displays the three-part version.

Run the [version tool](../../scripts/version.py) from the source root. Each example starts at `0.2.9`. Choose one command when changing the version.

| Operation | Command | Result |
| --- | --- | --- |
| Read the version | `python3 scripts/version.py get` | `0.2.9` |
| Set an exact version | `python3 scripts/version.py set 0.2.10` | `0.2.10` |
| Fix a bug | `python3 scripts/version.py bump patch` | `0.2.10` |
| Add a compatible feature | `python3 scripts/version.py bump minor` | `0.3.0` |
| Introduce a breaking change | `python3 scripts/version.py bump major` | `1.0.0` |

Both `set` and `bump` update `VERSION`, the version fields in the distributed `configure` script and the `Version` in both RPM specs. Each RPM keeps its own `Release`. If the latest Debian entry has a different upstream version, the tool prepends an `UNRELEASED` entry at revision `1` to [debian/changelog](../../debian/changelog). Review the new entry and keep the history intact.

For packaging fixes alone, keep the upstream version and increment the affected RPM `Release` or add a Debian revision. Release DEBs use the full version from the newest entry. Release RPMs use the `Release` from `madedit-nova-static.spec`. Run `python3 scripts/version.py check` to verify consistency, then rebuild and [test the packages](packaging.md).

## Test without publishing

To try a different version, set the environment in a subshell. This Linux example uses the test default of `0.0.0`. Set `MADEDIT_VERSION` to try another value. Keep the same environment for the build, packaging and verification steps.

```sh
(
  set -e
  export MADEDIT_TEST_BUILD=1 MADEDIT_VERSION=0.0.0
  ./scripts/build.sh linux
  python3 scripts/package.py linux-x86_64
  ./tests/package.sh linux-x86_64 "$(python3 scripts/version.py get --build)"
)
```

Test packages go to `dist/test-release/`. A test DEB or RPM with a different upstream version uses revision `1`. Test and release builds share the compiler output directory. After leaving the subshell, run a normal build again before creating release packages.

On GitHub choose **Actions → MadEdit Nova desktop release → Run workflow**. Manual runs use test version `0.0.0` and keep artifacts for seven days. They never publish, even when you select a tag. The [testing guide](testing.md) also covers local release simulations.

## Publish a new tag

Review and commit the version changes. Check that the working tree is clean, `origin` is the intended repository and the tag is unused. The following commands create an annotated tag and trigger publication.

```sh
version=$(python3 scripts/version.py check) &&
git tag -a "v$version" -m "MadEdit Nova $version" &&
git push origin "v$version"
```

Only newly pushed `vMAJOR.MINOR.PATCH` tags trigger publication. After checkout the workflow runs `python3 scripts/version.py check --tag "$GITHUB_REF_NAME"`. The tag must match the committed `VERSION` exactly. Once all four builds pass, the workflow checks that the tag still points to the built commit and publishes nine packages with `SHA256SUMS` on [GitHub Releases](https://github.com/yhchiu/madedit-nova/releases).

## Verify a download

On Linux, put a package and `SHA256SUMS` from the same release in one directory. Run the following command there and check for `OK` next to the downloaded filename.

```sh
sha256sum --check --ignore-missing SHA256SUMS
```
