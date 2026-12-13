#!/usr/bin/env python3
from __future__ import annotations

import csv
import pathlib
import re
import sys

REPO_ROOT = pathlib.Path(__file__).resolve().parents[1]
SOURCE_ROOT = REPO_ROOT / "Source"
OUTPUT_PATH = REPO_ROOT / "docs" / "comment_line_map.csv"

LINE_COMMENT = re.compile(r"//(.*)$")
BLOCK_START = re.compile(r"/\*(.*)")
BLOCK_END = re.compile(r"(.*?)\*/")


def iter_code_files() -> list[pathlib.Path]:
    exts = {".h", ".hpp", ".cpp", ".cc", ".c"}
    files = [p for p in SOURCE_ROOT.rglob("*") if p.is_file() and p.suffix.lower() in exts]
    return sorted(files)


def extract_comments(path: pathlib.Path) -> list[tuple[str, int, str]]:
    rows: list[tuple[str, int, str]] = []
    in_block = False
    block_start_line = 0
    block_chunks: list[str] = []

    content = path.read_text(encoding="utf-8", errors="replace").splitlines()
    rel_path = str(path.relative_to(REPO_ROOT))

    for line_no, line in enumerate(content, start=1):
        if in_block:
            end_match = BLOCK_END.search(line)
            if end_match:
                block_chunks.append(end_match.group(1).strip())
                text = " ".join([part for part in block_chunks if part]).strip()
                if text:
                    rows.append((rel_path, block_start_line, text))
                in_block = False
                block_chunks = []
            else:
                block_chunks.append(line.strip(" *\t"))
            continue

        line_match = LINE_COMMENT.search(line)
        if line_match:
            text = line_match.group(1).strip()
            if text:
                rows.append((rel_path, line_no, text))
            continue

        block_match = BLOCK_START.search(line)
        if block_match:
            block_start_line = line_no
            maybe_text = block_match.group(1)
            end_match = BLOCK_END.search(maybe_text)
            if end_match:
                text = end_match.group(1).strip()
                if text:
                    rows.append((rel_path, line_no, text))
            else:
                in_block = True
                block_chunks = [maybe_text.strip(" *\t")]

    return rows


def main() -> int:
    rows: list[tuple[str, int, str]] = []
    for file_path in iter_code_files():
        rows.extend(extract_comments(file_path))

    OUTPUT_PATH.parent.mkdir(parents=True, exist_ok=True)
    with OUTPUT_PATH.open("w", encoding="utf-8", newline="") as handle:
        writer = csv.writer(handle)
        writer.writerow(["file", "line", "comment"])
        for row in rows:
            writer.writerow(row)

    return 0


if __name__ == "__main__":
    sys.exit(main())
