#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Check the shipped kernel's embedded configuration against the P281 fragment."""

import argparse
from pathlib import Path
import re
import zlib


def settings(text):
    values = {}
    for line in text.splitlines():
        enabled = re.fullmatch(r"(CONFIG_[A-Z0-9_]+)=(.+)", line.strip())
        disabled = re.fullmatch(r"# (CONFIG_[A-Z0-9_]+) is not set", line.strip())
        if enabled:
            values[enabled[1]] = enabled[2]
        elif disabled:
            values[disabled[1]] = "n"
    return values


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("kernel", type=Path)
    parser.add_argument("fragment", type=Path)
    parser.add_argument("--config", action="store_true", help="check a generated .config before compilation")
    args = parser.parse_args()
    if args.config:
        actual = settings(args.kernel.read_text())
    else:
        image = args.kernel.read_bytes()
        marker = image.find(b"IKCFG_ST")
        if marker < 0:
            parser.exit(1, "P281 kernel has no embedded IKCONFIG to verify\n")
        try:
            actual = settings(zlib.decompress(image[marker + 8:], 31).decode())
        except (zlib.error, UnicodeDecodeError) as error:
            parser.exit(1, f"Cannot read P281 kernel IKCONFIG: {error}\n")
    required = settings(args.fragment.read_text())
    failures = [f"{key}: requested {value}, built {actual.get(key, 'absent')}"
                for key, value in required.items() if actual.get(key, "n") != value]
    if failures:
        parser.exit(1, "P281 kernel configuration mismatch:\n" + "\n".join(failures) + "\n")
    print(f"Verified all {len(required)} P281 kernel fragment settings")


if __name__ == "__main__":
    main()
