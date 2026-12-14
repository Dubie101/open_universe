#!/usr/bin/env python3
from __future__ import annotations

import csv
import pathlib
import sys

REPO_ROOT = pathlib.Path(__file__).resolve().parents[1]
SOURCE_ROOT = REPO_ROOT / "Source"
OUTPUT_PATH = REPO_ROOT / "docs" / "comment_line_map.csv"


def _line_numbers(source: str) -> list[int]:
    line_numbers: list[int] = []
    line_no = 1
    for character in source:
        line_numbers.append(line_no)
        if character == "\n":
            line_no += 1
    return line_numbers


def _line_splice_end(source: str, index: int) -> int | None:
    if source.startswith("\\\r\n", index):
        return index + 3
    if source.startswith("\\\n", index):
        return index + 2
    return None


def _skip_splices(source: str, index: int) -> int:
    while index < len(source):
        splice_end = _line_splice_end(source, index)
        if splice_end is None:
            break
        index = splice_end
    return index


def _block_comment_text(body: str) -> str:
    lines = (line.strip(" *\t\r") for line in body.splitlines())
    return " ".join(line for line in lines if line).strip()


def _raw_string_end(source: str, index: int) -> tuple[str, int] | None:
    """Return a raw string's closing token and body start, or None if malformed."""
    if not source.startswith('R"', index):
        return None

    delimiter_start = index + 2
    opening_paren = source.find("(", delimiter_start, delimiter_start + 17)
    if opening_paren == -1:
        return None

    delimiter = source[delimiter_start:opening_paren]
    if len(delimiter) > 16 or any(
        character in ' ()\\\t\v\f\n\r' for character in delimiter
    ):
        return None

    return f"){delimiter}\"", opening_paren + 1


def _raw_string_start(source: str, index: int) -> int | None:
    for prefix in ("u8R", "uR", "UR", "LR", "R"):
        if source.startswith(f'{prefix}"', index):
            return index + len(prefix) - 1
    return None


def _quoted_string_end(source: str, index: int) -> int:
    quote = source[index]
    index += 1
    while index < len(source):
        splice_end = _line_splice_end(source, index)
        if splice_end is not None:
            index = splice_end
        elif source[index] == "\\":
            index += 2
        elif source[index] == quote:
            return index + 1
        elif source[index] == "\n":
            return index
        else:
            index += 1
    return index


def _number_end(source: str, index: int) -> int:
    """Skip a preprocessing number so digit separators aren't treated as quotes."""
    while index < len(source):
        character = source[index]
        if character.isalnum() or character in "_.'":
            index += 1
        elif (
            character in "+-"
            and index > 0
            and source[index - 1] in "eEpP"
        ):
            index += 1
        else:
            break
    return index


def extract_comments(path: pathlib.Path) -> list[tuple[str, int, str]]:
    rows: list[tuple[str, int, str]] = []
    source = path.read_text(encoding="utf-8", errors="replace")
    line_numbers = _line_numbers(source)
    rel_path = path.relative_to(REPO_ROOT).as_posix()
    index = 0

    while index < len(source):
        splice_end = _line_splice_end(source, index)
        if splice_end is not None:
            index = splice_end
            continue

        if source[index] == "/" and index + 1 < len(source):
            comment_line_start = index
            comment_start = _skip_splices(source, index + 1)
            if source[comment_start : comment_start + 1] == "/":
                body: list[str] = []
                index = comment_start + 1
                while index < len(source):
                    splice_end = _line_splice_end(source, index)
                    if splice_end is not None:
                        index = splice_end
                    elif source[index] == "\n":
                        break
                    else:
                        body.append(source[index])
                        index += 1
                text = "".join(body).strip()
                if text:
                    rows.append((rel_path, line_numbers[comment_line_start], text))
                continue

            if source[comment_start : comment_start + 1] == "*":
                body = []
                index = comment_start + 1
                end = None
                while index < len(source):
                    splice_end = _line_splice_end(source, index)
                    if splice_end is not None:
                        index = splice_end
                        continue
                    if source[index] == "*":
                        closing_slash = _skip_splices(source, index + 1)
                        if source[closing_slash : closing_slash + 1] == "/":
                            end = closing_slash
                            break
                    body.append(source[index])
                    index += 1
                if end is None:
                    break
                text = _block_comment_text("".join(body))
                if text:
                    rows.append((rel_path, line_numbers[comment_line_start], text))
                index = end + 1
                continue

        raw_start = _raw_string_start(source, index)
        if raw_start is not None:
            raw_end = _raw_string_end(source, raw_start)
            if raw_end is not None:
                closing_token, body_start = raw_end
                end = source.find(closing_token, body_start)
                index = len(source) if end == -1 else end + len(closing_token)
                continue

        if source[index].isdigit() or (
            source[index] == "."
            and index + 1 < len(source)
            and source[index + 1].isdigit()
        ):
            index = _number_end(source, index + 1)
            continue

        if source[index] in {'"', "'"}:
            index = _quoted_string_end(source, index)
            continue

        index += 1

    return rows


def iter_code_files() -> list[pathlib.Path]:
    exts = {".h", ".hpp", ".cpp", ".cc", ".c"}
    files = [p for p in SOURCE_ROOT.rglob("*") if p.is_file() and p.suffix.lower() in exts]
    return sorted(files)


def main() -> int:
    rows: list[tuple[str, int, str]] = []
    for file_path in iter_code_files():
        rows.extend(extract_comments(file_path))

    OUTPUT_PATH.parent.mkdir(parents=True, exist_ok=True)
    with OUTPUT_PATH.open("w", encoding="utf-8", newline="") as handle:
        writer = csv.writer(handle)
        writer.writerow(["file", "line", "comment"])
        writer.writerows(rows)

    return 0


if __name__ == "__main__":
    sys.exit(main())
