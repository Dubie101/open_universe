#!/usr/bin/env python3
from __future__ import annotations

import csv
import pathlib
import subprocess
import sys

REPO_ROOT = pathlib.Path(__file__).resolve().parents[1]
COMMENT_MAP = REPO_ROOT / "docs" / "comment_line_map.csv"


def load_rows(path: pathlib.Path) -> list[list[str]]:
    with path.open("r", encoding="utf-8", newline="") as handle:
        return list(csv.reader(handle))


def main() -> int:
    if not COMMENT_MAP.exists():
        print("comment map is missing; run tools/generate_comment_map.py and commit docs/comment_line_map.csv")
        return 1

    committed_rows = load_rows(COMMENT_MAP)
    subprocess.check_call([sys.executable, str(REPO_ROOT / "tools" / "generate_comment_map.py")])
    generated_rows = load_rows(COMMENT_MAP)

    if generated_rows != committed_rows:
        print("comment map is out of sync; run tools/generate_comment_map.py and commit docs/comment_line_map.csv")
        return 1

    return 0


if __name__ == "__main__":
    sys.exit(main())
