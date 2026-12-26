# Publish a release

[Documentation](../README.md) · [繁體中文](../zh-TW/releases.md)

The [desktop release workflow](../../.github/workflows/release.yml) builds and tests [both package formats](packaging.md) on Linux x86-64, Windows x64, macOS Apple Silicon and macOS Intel. Enable GitHub Actions and allow the publish job to write repository contents.

## Test without publishing

- Run `python3 tests/release.py` with PyYAML installed to test version selection, missing packages and tag changes locally.
- On GitHub choose **Actions → MadEdit Nova desktop release → Run workflow**. A manual run uses version `0.0.0` and retains artifacts for seven days, even if you select a tag.

## Publish a new tag

Only a newly pushed `vMAJOR.MINOR.PATCH` tag triggers publication. Branch pushes, tag deletions and prerelease tags do not publish. Check the commit and remote first. For example, if `origin` is the intended repository and `v0.2.10` is unused, run

```sh
git tag v0.2.10
git push origin v0.2.10
```

The workflow takes the version from the tag. Once all four builds pass, it checks that the tag still points to the built commit and publishes eight packages with `SHA256SUMS` on [GitHub Releases](https://github.com/yhchiu/madedit-nova/releases).

## Verify a download

On Linux, put a package and `SHA256SUMS` from the same release in one directory. Run the following command there and check for `OK` next to the downloaded filename.

```sh
sha256sum --check --ignore-missing SHA256SUMS
```
