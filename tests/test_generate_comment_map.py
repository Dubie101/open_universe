from pathlib import Path
import unittest

from tools.generate_comment_map import extract_comments


REPO_ROOT = Path(__file__).resolve().parents[1]
FIXTURE = REPO_ROOT / "tests" / "fixtures" / "comment_lexer.cpp"


class ExtractCommentsTests(unittest.TestCase):
    def test_lexes_cpp_comments_and_normalizes_paths(self) -> None:
        rows = extract_comments(FIXTURE)

        self.assertEqual(
            rows,
            [
                ("tests/fixtures/comment_lexer.cpp", 8, "block with // marker"),
                ("tests/fixtures/comment_lexer.cpp", 8, "real line"),
                ("tests/fixtures/comment_lexer.cpp", 9, "multi line"),
                ("tests/fixtures/comment_lexer.cpp", 11, "another"),
                ("tests/fixtures/comment_lexer.cpp", 11, "final"),
                ("tests/fixtures/comment_lexer.cpp", 12, "only line"),
                ("tests/fixtures/comment_lexer.cpp", 14, "trailing comment"),
                (
                    "tests/fixtures/comment_lexer.cpp",
                    15,
                    "continued comment still comment",
                ),
                ("tests/fixtures/comment_lexer.cpp", 18, "decimal digit separator"),
                (
                    "tests/fixtures/comment_lexer.cpp",
                    19,
                    "hexadecimal digit separator",
                ),
                (
                    "tests/fixtures/comment_lexer.cpp",
                    20,
                    "prefixed character literal",
                ),
                ("tests/fixtures/comment_lexer.cpp", 23, "after raw string"),
            ],
        )
        self.assertTrue(all("\\" not in file_name for file_name, _, _ in rows))


if __name__ == "__main__":
    unittest.main()
