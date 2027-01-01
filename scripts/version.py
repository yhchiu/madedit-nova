#!/usr/bin/env python3
"""Manage the upstream version and the copies shipped with source archives."""

import argparse
from datetime import datetime, timezone
from email.utils import format_datetime
import os
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
SPECS = ("madedit-nova.spec", "madedit-nova-static.spec")
NUMBER = r"(?:0|[1-9][0-9]*)"
TRIPLE = rf"{NUMBER}\.{NUMBER}\.{NUMBER}"
PARTS = ("major", "minor", "patch")


def validate(value):
    if not re.fullmatch(TRIPLE, value) or any(int(n) > 65535 for n in value.split(".")):
        raise ValueError(f"Expected X.Y.Z with each number in 0..65535, got {value!r}")
    return value


def read_version():
    return validate((ROOT / "VERSION").read_text(encoding="ascii").rstrip("\n"))


def build_version():
    upstream = read_version()
    requested = os.environ.get("MADEDIT_VERSION")
    testing = os.environ.get("MADEDIT_TEST_BUILD", "0")
    if testing == "1":
        return validate(requested or "0.0.0")
    if testing != "0":
        raise ValueError("MADEDIT_TEST_BUILD must be 0 or 1")
    if requested and requested != upstream:
        raise ValueError(f"MADEDIT_VERSION={requested} conflicts with VERSION ({upstream})")
    return upstream


def bump(value, part):
    numbers = list(map(int, value.split(".")))
    index = PARTS.index(part)
    numbers[index] += 1
    numbers[index + 1:] = [0] * (2 - index)
    return validate(".".join(map(str, numbers)))


def debian_version(changelog):
    match = re.match(rf"madedit-nova \(({TRIPLE})-([1-9][0-9]*)\) ", changelog)
    if not match:
        raise ValueError("Expected madedit-nova (X.Y.Z-N) at the top of debian/changelog")
    return match.groups()


def rpm_release(spec):
    match = re.search(r"^%define release ([1-9][0-9]*)$", spec, re.M)
    if not match:
        raise ValueError("Expected %define release N in the RPM spec")
    return match.group(1)


def updated_files(version):
    """Prepare all changes before writing. Never rewrite historical changelog entries."""
    files = {"VERSION": version + "\n"}
    for name in SPECS:
        spec = (ROOT / name).read_text(encoding="utf-8")
        pattern = rf"^%define version {TRIPLE}$"
        if len(re.findall(pattern, spec, re.M)) != 1 or not re.search(
                r"^%define release [1-9][0-9]*$", spec, re.M):
            raise ValueError(f"Invalid version or release in {name}")
        files[name] = re.sub(pattern, f"%define version {version}", spec, flags=re.M)

    name = "debian/changelog"
    changelog = (ROOT / name).read_text(encoding="utf-8")
    upstream, _ = debian_version(changelog)
    if version != upstream:
        date = format_datetime(datetime.now(timezone.utc))
        files[name] = (f"madedit-nova ({version}-1) UNRELEASED; urgency=low\n\n"
                       f"  * New upstream release {version}.\n\n"
                       f" -- MadEdit Nova maintainers <packages@madedit-nova.example>  {date}\n\n"
                       + changelog)

    # Refresh only AC_INIT's version stamps in the distributed Autoconf 2.61
    # script. This keeps version bumps independent of the host Autoconf version.
    configure = (ROOT / "configure").read_text(encoding="utf-8")
    for prefix in (r"^PACKAGE_VERSION='", r"^ VERSION='",
                   r"madedit-nova (?:(?:configure|config\.status|\$as_me) )?"):
        configure, count = re.subn(f"({prefix}){TRIPLE}\\b", rf"\g<1>{version}",
                                   configure, flags=re.M)
        if not count:
            raise ValueError("Missing Autoconf version stamp in configure")
    files["configure"] = configure
    return files


def sync(version, check=False):
    changes = {name: text for name, text in updated_files(version).items()
               if (ROOT / name).read_text(encoding="utf-8") != text}
    if check and changes:
        raise ValueError(f"Version mismatch with VERSION ({version}) in {', '.join(changes)}")
    for name, text in changes.items():
        (ROOT / name).write_text(text, encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("get").add_argument("--build", action="store_true",
                                            help="Resolve the CMake build environment")
    commands.add_parser("set").add_argument("version")
    commands.add_parser("bump").add_argument("part", choices=PARTS)
    commands.add_parser("check").add_argument("--tag", help="Require this exact vX.Y.Z tag")
    args = parser.parse_args()
    try:
        if args.command == "get":
            print(build_version() if args.build else read_version())
            return
        version = read_version()
        if args.command == "check":
            if args.tag is not None and args.tag != "v" + version:
                raise ValueError(f"Expected tag v{version} from VERSION, got {args.tag!r}")
            sync(version, check=True)
        else:
            version = validate(args.version) if args.command == "set" else bump(version, args.part)
            sync(version)
        print(version)
    except (ValueError, OSError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
