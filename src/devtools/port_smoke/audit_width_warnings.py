#!/usr/bin/env python3
"""Print unique compiler diagnostics relevant to a 32-bit to LP64 port."""

import argparse
import re
from pathlib import Path

DIAGNOSTIC = re.compile(r"^(.+?:\d+:\d+): (?:warning|error): (.*)")
WIDTH = re.compile(r"\[-W(?:shorten-64-to-32|pointer-to-int-cast|int-to-pointer-cast|"
                  r"void-pointer-to-int-cast|int-to-void-pointer-cast|format[^\]]*)\]"
                  r"|cast from pointer to smaller type|loses precision")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("logs", type=Path, nargs="+")
    args = parser.parse_args()
    findings = set()
    for path in args.logs:
        with path.open(errors="replace") as log:
            for line in log:
                match = DIAGNOSTIC.match(line)
                if match and WIDTH.search(match[2]):
                    findings.add(match.groups())
    for location, message in sorted(findings):
        print(f"{location}: {message}")


if __name__ == "__main__":
    main()
