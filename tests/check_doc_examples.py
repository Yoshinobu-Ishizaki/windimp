"""Check that every documented command is covered by the regression tests.

Fenced blocks whose info string is ``console`` may contain lines starting with
"$ ".  Each such command must appear (character for character) in the command
column of tests/cases.tsv, so `make check` really runs every example shown in
the documentation.  Blocks fenced as ``text`` or ``sh`` are not checked.

usage: check_doc_examples.py [DOC.md ...]   (default: README*.md docs/**/*.md)
"""
import glob
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)


def test_commands():
    cmds = set()
    with open(os.path.join(HERE, "cases.tsv"), encoding="utf-8") as f:
        for line in f:
            if not line.strip() or line.startswith("#"):
                continue
            cols = line.rstrip("\n").split("\t")
            if len(cols) >= 2:
                cmds.add(cols[1])
    return cmds


def doc_commands(path):
    in_console = False
    with open(path, encoding="utf-8") as f:
        for n, line in enumerate(f, 1):
            s = line.rstrip("\n")
            if s.startswith("```"):
                in_console = (not in_console) and s.strip() == "```console"
                continue
            if in_console and s.startswith("$ "):
                yield n, s[2:].strip()


def main(argv):
    files = argv[1:] or sorted(
        glob.glob(os.path.join(ROOT, "README*.md"))
        + glob.glob(os.path.join(ROOT, "docs", "**", "*.md"), recursive=True))
    known = test_commands()
    checked = bad = 0
    for path in files:
        for n, cmd in doc_commands(path):
            checked += 1
            if cmd not in known:
                bad += 1
                print(f"{os.path.relpath(path, ROOT)}:{n}: not in tests/cases.tsv: {cmd}")
    print(f"documented examples checked: {checked}, not covered: {bad}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
