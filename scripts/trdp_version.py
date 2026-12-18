#!/usr/bin/env python3
#
# $Id: trdp_version.py 2525 2026-12-18 12:47:00Z b-scherer $
#
# Determine the TRDP build version.
#
# Release/tag:
#   Use the values from trdp_private.h unchanged.
#   No compiler definitions are written to stdout.
#
# Trunk:
#   TRDP_EVOLUTION == 255 marks a development/trunk build.
#   The SVN revision is determined using svnversion or SubWCRev.
#   The revision is split into UPDATE and EVOLUTION.
#
# Example:
#   SVN revision 2507 -> TRDP version 3.0.25.7
#
# If no SVN tool/revision is available, no definitions are written.
# The build can then fall back to trdp_private.h (e.g. 3.0.0.255).
#
# This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. 
# If a copy of the MPL was not distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
# Copyright Alstom SA or its subsidiaries and others, 2013-2026. All rights reserved.

import argparse
import re
import shutil
import subprocess
import sys
from pathlib import Path
from typing import Dict, Optional, Tuple


TRUNK_SENTINEL = 255

#
# Repository layout:
#
#   <repo>/
#       scripts/
#           trdp_version.py
#       src/
#           common/
#               trdp_private.h
#
SCRIPT_DIR = Path(__file__).resolve().parent
REPO_ROOT = SCRIPT_DIR.parent

DEFAULT_HEADER = REPO_ROOT / "src" / "common" / "trdp_private.h"
DEFAULT_REPO = REPO_ROOT


def read_defines(header: Path) -> Dict[str, int]:
    """Read the four numeric TRDP version defines from trdp_private.h."""

    text = header.read_text(encoding="utf-8")

    names = (
        "TRDP_VERSION",
        "TRDP_RELEASE",
        "TRDP_UPDATE",
        "TRDP_EVOLUTION",
    )

    values = {}

    for name in names:
        match = re.search(
            rf"^\s*#\s*define\s+{name}\s+(\d+)\b",
            text,
            re.MULTILINE,
        )

        if not match:
            raise RuntimeError(f"{name} not found in {header}")

        values[name] = int(match.group(1), 10)

    return values


def parse_svnversion(value: str) -> Optional[int]:
    """
    Parse output from svnversion -c.

    Typical examples:
        2507
        2490:2507
        2507M
        2490:2507M
        2507S
        2490:2507MSP
    """

    value = value.strip()

    match = re.fullmatch(
        r"(?:\d+:)?(\d+)[A-Z]*",
        value,
    )

    if not match:
        return None

    return int(match.group(1), 10)


def get_revision_svnversion(repo: Path, exe: str) -> Optional[int]:
    """Determine the working-copy revision using svnversion."""

    try:
        result = subprocess.run(
            [exe, "-c", str(repo)],
            check=True,
            universal_newlines=True,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
        )
    except (OSError, subprocess.CalledProcessError):
        return None

    return parse_svnversion(result.stdout)


def get_revision_subwcrev(repo: Path, exe: str) -> Optional[int]:
    """Determine the working-copy revision using TortoiseSVN SubWCRev."""

    try:
        result = subprocess.run(
            [exe, str(repo)],
            check=True,
            universal_newlines=True,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
        )
    except (OSError, subprocess.CalledProcessError):
        return None

    match = re.search(
        r"Last committed at revision\s+(\d+)",
        result.stdout,
        re.IGNORECASE,
    )

    if not match:
        return None

    return int(match.group(1), 10)


def get_revision(repo: Path) -> Tuple[Optional[int], Optional[str]]:
    """
    Determine the SVN revision using an available command-line tool.

    svnversion is preferred.
    SubWCRev is used as fallback.
    """

    svnversion = shutil.which("svnversion")

    if svnversion:
        revision = get_revision_svnversion(repo, svnversion)

        if revision is not None:
            return revision, "svnversion"

    subwcrev = shutil.which("SubWCRev")

    if subwcrev:
        revision = get_revision_subwcrev(repo, subwcrev)

        if revision is not None:
            return revision, "SubWCRev"

    return None, None


def make_defines(values: Dict[str, int], compiler: str) -> str:
    """Create compiler command-line definitions."""

    if compiler == "gcc":
        prefix = "-D"
    elif compiler == "msvc":
        prefix = "/D"
    else:
        raise ValueError(f"Unsupported compiler: {compiler}")

    names = (
        "TRDP_VERSION",
        "TRDP_RELEASE",
        "TRDP_UPDATE",
        "TRDP_EVOLUTION",
    )

    return " ".join(
        f"{prefix}{name}={values[name]}"
        for name in names
    )


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Determine the TRDP build version."
    )

    parser.add_argument(
        "--compiler",
        choices=("gcc", "msvc"),
        required=True,
        help="Compiler syntax to use for generated definitions.",
    )

    parser.add_argument(
        "--header",
        type=Path,
        default=DEFAULT_HEADER,
        help=f"TRDP private header (default: {DEFAULT_HEADER}).",
    )

    parser.add_argument(
        "--repo",
        type=Path,
        default=DEFAULT_REPO,
        help=f"SVN working-copy root (default: {DEFAULT_REPO}).",
    )

    parser.add_argument(
        "--verbose",
        action="store_true",
        help="Write diagnostic information to stderr.",
    )

    args = parser.parse_args()

    try:
        version = read_defines(args.header)
    except (OSError, RuntimeError) as exc:
        print(f"trdp-version: error: {exc}", file=sys.stderr)
        return 1

    #
    # Release/tag:
    # An evolution value other than 255 is an explicit version.
    # Do not override the values from trdp_private.h.
    #
    if version["TRDP_EVOLUTION"] != TRUNK_SENTINEL:
        if args.verbose:
            print(
                "trdp-version: release/tag: "
                f"{version['TRDP_VERSION']}."
                f"{version['TRDP_RELEASE']}."
                f"{version['TRDP_UPDATE']}."
                f"{version['TRDP_EVOLUTION']}",
                file=sys.stderr,
            )

        return 0

    #
    # TRDP_EVOLUTION == 255 denotes trunk/development.
    #
    revision, tool = get_revision(args.repo)

    if revision is None:
        print(
            "trdp-version: warning: trunk detected but SVN revision "
            "could not be determined; using version from header",
            file=sys.stderr,
        )

        # Intentional fallback to e.g. 3.0.0.255.
        return 0

    update = revision // 100
    evolution = revision % 100

    # 255 is reserved as the development sentinel.
    if update >= TRUNK_SENTINEL:
        print(
            f"trdp-version: error: SVN revision {revision} cannot be "
            "represented by the TRDP version fields",
            file=sys.stderr,
        )
        return 1

    build_version = {
        "TRDP_VERSION": version["TRDP_VERSION"],
        "TRDP_RELEASE": version["TRDP_RELEASE"],
        "TRDP_UPDATE": update,
        "TRDP_EVOLUTION": evolution,
    }

    if args.verbose:
        print(
            f"trdp-version: trunk r{revision} ({tool}) -> "
            f"{build_version['TRDP_VERSION']}."
            f"{build_version['TRDP_RELEASE']}."
            f"{build_version['TRDP_UPDATE']}."
            f"{build_version['TRDP_EVOLUTION']}",
            file=sys.stderr,
        )

    # stdout contains only compiler arguments.
    print(make_defines(build_version, args.compiler))

    return 0


if __name__ == "__main__":
    sys.exit(main())
