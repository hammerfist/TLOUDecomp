#!/usr/bin/env python3
"""Test for `tlou.py check --staged` (the pre-commit hook in tools/hooks/).

Builds a throw-away git repository with a tiny src/ tree, curated CSVs and a function database,
then checks that staged-mode reports exactly the errors a commit would add:
  * a curated row staged without its source file is reported (E-SOURCE-MISSING),
  * the same row staged together with the file is clean,
  * unstaged working-tree files do not hide a missing staged file,
  * an error already present in HEAD is not reported.
Never touches the real repository or database.

    python tools/tests/test_check_staged.py
"""
import csv
import os
import sqlite3
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))

from tlou_re import check, db as dbm  # noqa: E402

FAILS = 0


def git(root, *args):
    subprocess.run(("git",) + args, cwd=root, check=True, capture_output=True)


def write(root, rel, text):
    path = os.path.join(root, rel)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", newline="", encoding="utf-8") as fh:
        fh.write(text)


def write_curation(root, rows):
    cols = dbm.CURATED_TABLES["curation"]
    path = os.path.join(root, "db", "curated", "curation.csv")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", newline="", encoding="utf-8") as fh:
        w = csv.writer(fh, lineterminator="\n")
        w.writerow(cols)
        for addr, src in rows:
            w.writerow(["0x%07x" % addr, "", "", "", "", src, "decompiled", "asm-reviewed", "medium", "t", "",
                        "2026-01-01T00:00:00"])


def expect(label, got, want):
    global FAILS
    codes = sorted(c for _s, c, _m in got)
    if codes != sorted(want):
        FAILS += 1
        print("  FAIL %-40s got %s, expected %s" % (label, codes, sorted(want)))
    else:
        print("  ok   %s" % label)


def main() -> int:
    with tempfile.TemporaryDirectory() as tmp:
        root = os.path.join(tmp, "repo")
        os.makedirs(root)
        funcs = os.path.join(tmp, "funcs.sqlite")
        con = sqlite3.connect(funcs)
        con.execute("CREATE TABLE functions(addr INTEGER PRIMARY KEY, size INTEGER)")
        con.executemany("INSERT INTO functions VALUES (?, 0x80)", [(0x1000,), (0x1100,), (0x1200,)])
        con.commit()
        con.close()

        git(root, "init", "-q")
        git(root, "config", "user.email", "test@example.invalid")
        git(root, "config", "user.name", "test")
        git(root, "config", "core.autocrlf", "false")
        write(root, "src/a.cpp", "// @func 0x000001000\nvoid A() {}\n")
        write_curation(root, [(0x1000, "src/a.cpp")])
        git(root, "add", "-A")
        git(root, "commit", "-q", "-m", "base")
        now = None

        added, old = check.staged_new_errors(root, funcs, now)
        expect("nothing staged", added, [])

        # the row for b.cpp is staged, the file exists only in the working tree
        write(root, "src/b.cpp", "// @func 0x000001100\nvoid B() {}\n")
        write_curation(root, [(0x1000, "src/a.cpp"), (0x1100, "src/b.cpp")])
        git(root, "add", "db/curated/curation.csv")
        added, old = check.staged_new_errors(root, funcs, now)
        expect("row staged without its file", added, ["E-SOURCE-MISSING"])

        git(root, "add", "src/b.cpp")
        added, old = check.staged_new_errors(root, funcs, now)
        expect("row staged with its file", added, [])
        git(root, "commit", "-q", "-m", "b")

        # HEAD now gains an error; a later commit that does not add one must pass
        write_curation(root, [(0x1000, "src/a.cpp"), (0x1100, "src/b.cpp"), (0x1200, "src/c.cpp")])
        git(root, "add", "db/curated/curation.csv")
        git(root, "commit", "-q", "--no-verify", "-m", "broken")
        write(root, "src/a.cpp", "// @func 0x000001000\nvoid A() { }\n")
        git(root, "add", "src/a.cpp")
        added, old = check.staged_new_errors(root, funcs, now)
        expect("error already in HEAD is not reported", added, [])
        if old != 1:
            global FAILS
            FAILS += 1
            print("  FAIL HEAD error count: got %d, expected 1" % old)
    print("test_check_staged: %s" % ("FAILED (%d)" % FAILS if FAILS else "ok"))
    return 1 if FAILS else 0


if __name__ == "__main__":
    sys.exit(main())
