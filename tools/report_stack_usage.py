#!/usr/bin/env python3
"""Summarize GCC -fstack-usage records from an RP2040 build."""
from __future__ import annotations
import argparse
from pathlib import Path

def records(root: Path):
    for path in sorted(root.rglob("*.su")):
        for line in path.read_text(errors="replace").splitlines():
            fields = line.rsplit("\t", 2)
            if len(fields) != 3:
                continue
            try:
                size = int(fields[1])
            except ValueError:
                continue
            yield size, fields[2], fields[0], path.relative_to(root)

def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("build", type=Path)
    parser.add_argument("--limit", type=int, default=40)
    args = parser.parse_args()
    found = sorted(records(args.build), reverse=True)
    if not found:
        parser.error(f"no .su files under {args.build}")
    print("bytes\tqualifier\tfunction\tobject")
    for size, qualifier, function, path in found[: args.limit]:
        print(f"{size}\t{qualifier}\t{function}\t{path}")
    print(f"records={len(found)} maximum={found[0][0]}")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
