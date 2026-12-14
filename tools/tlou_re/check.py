"""Repository consistency linter (`tlou.py check`).

Cross-checks the reconstructed sources under src/ against the project database.
It proves nothing about the *correctness* of any source: it only makes sure the
bookkeeping (markers, statuses, claims, names) is coherent, so that the progress
numbers can be trusted to mean what docs/WORKFLOW.md says they mean.

Errors (exit status 1)
  E-MARKER-NOFUNC    a `// @func` marker whose address is not a function start
  E-MARKER-DUP       the same address has more than one marker
  E-NO-SOURCE        status >= decompiled but no source_file recorded
  E-SOURCE-MISSING   the recorded source_file does not exist
  E-SOURCE-NOMARKER  the recorded source_file has no marker for the function
  E-NAME-DUP         two functions share a curated name
  E-NAME-PLACEHOLDER a sub_XXXXXXX placeholder name that points at another address
  E-NAME-NOSOURCE    a name without name_source evidence
  E-STATUS-PAIR      status/verification pair forbidden by docs/WORKFLOW.md
  E-ENUM             a status/verification/confidence/name_source value outside the vocabulary
  E-CURATION-NOFUNC  curated row or claim for an address that is not a function start

Warnings (exit status 0 unless --strict)
  W-MARKER-UNTRACKED marker for a function the database still calls unanalyzed/named
  W-MARKER-ELSEWHERE marker lives in a different file than the recorded source_file
  W-MARKER-MALFORMED a comment that starts with @func but does not parse as a marker
  W-MARKER-DANGLING  a marker without sym= that is not followed by code (stacked sym= markers
                     and comments may sit between them; a sym= marker names its symbol and
                     is mapped by the build instead)
  W-STALE-CLAIM      a claim older than --stale-hours
  W-STATUS-PAIR      pair accepted by the CLI but weaker than the workflow text asks for
  W-SOURCE-PATH      source_file is not a relative path under src/
"""
from __future__ import annotations

import os
import re
import sys
import time

from . import db as dbm

SRC_EXT = (".c", ".cc", ".cpp", ".cxx", ".h", ".hh", ".hpp", ".hxx", ".inl", ".inc", ".s", ".S", ".asm")
MARKER = re.compile(r"^\s*//\s*@func\s+0[xX]([0-9a-fA-F]+)\b")
LOOSE = re.compile(r"^\s*//\s*@func\b")   # a comment that begins with @func; prose mentions are ignored
SYM = re.compile(r"^\s*//\s*@func\s+0[xX][0-9a-fA-F]+\s+sym=\S+")
PLACEHOLDER = re.compile(r"^sub_([0-9a-fA-F]+)$")
HAS_SOURCE = ("decompiled", "reconstructed", "equivalent", "matched")


def scan_markers(src_dir: str, root: str):
    """Returns ({addr: [(relpath, line)]}, [(relpath, line, text)] malformed, [(relpath, line, addr)] dangling)."""
    markers: dict[int, list] = {}
    malformed, dangling = [], []
    if not os.path.isdir(src_dir):
        return markers, malformed, dangling
    for dp, dns, fns in os.walk(src_dir):
        dns.sort()
        for fn in sorted(fns):
            if not fn.endswith(SRC_EXT):
                continue
            path = os.path.join(dp, fn)
            rel = os.path.relpath(path, root).replace("\\", "/")
            with open(path, encoding="utf-8", errors="replace") as fh:
                lines = fh.read().splitlines()
            for n, line in enumerate(lines, 1):
                m = MARKER.match(line)
                if m:
                    addr = int(m.group(1), 16)
                    markers.setdefault(addr, []).append((rel, n))
                    if SYM.match(line):
                        continue
                    # Skip blank lines, comments and stacked sym= markers (D0 next to D1/D2,
                    # C1 next to C2); code must follow before another plain marker or EOF.
                    nxt = next((x.strip() for x in lines[n:]
                                if x.strip() and not SYM.match(x)
                                and (MARKER.match(x) or not x.strip().startswith("//"))), "")
                    if not nxt or MARKER.match(nxt):
                        dangling.append((rel, n, addr))
                elif LOOSE.search(line):
                    malformed.append((rel, n, line.strip()))
    return markers, malformed, dangling


def _norm_source(path: str, root: str, src_dir: str):
    """Resolve a curated source_file to (relative display path, absolute path or None)."""
    p = path.replace("\\", "/").strip()
    for base in (root, src_dir):
        full = os.path.normpath(os.path.join(base, p))
        if os.path.isfile(full):
            return os.path.relpath(full, root).replace("\\", "/"), full
    return p, None


def run_checks(con, root: str = dbm.ROOT, src_dir: str | None = None, stale_hours: float = 24.0,
               now: float | None = None):
    """Returns a sorted list of (severity, code, message)."""
    src_dir = src_dir or os.path.join(root, "src")
    now = time.time() if now is None else now
    out = []
    E = lambda code, msg: out.append(("error", code, msg))      # noqa: E731
    W = lambda code, msg: out.append(("warning", code, msg))    # noqa: E731

    funcs = {r[0]: r[1] for r in con.execute("SELECT addr, size FROM functions")}
    starts = sorted(funcs)
    cur = {r["addr"]: r for r in con.execute("SELECT * FROM curation")}
    markers, malformed, dangling = scan_markers(src_dir, root)

    def where(addr):
        import bisect
        i = bisect.bisect_right(starts, addr) - 1
        if i >= 0 and addr < starts[i] + funcs[starts[i]]:
            return "it is inside the function at %#x (+%#x)" % (starts[i], addr - starts[i])
        return "no function contains it"

    # ---- markers ------------------------------------------------------------
    for addr, locs in sorted(markers.items()):
        loc = ", ".join("%s:%d" % l for l in locs)
        if addr not in funcs:
            E("E-MARKER-NOFUNC", "%s: marker %#x is not a function start; %s" % (loc, addr, where(addr)))
            continue
        if len(locs) > 1:
            E("E-MARKER-DUP", "function %#x has %d markers: %s" % (addr, len(locs), loc))
        c = cur.get(addr)
        status = c["status"] if c else "unanalyzed"
        if status not in HAS_SOURCE:
            W("W-MARKER-UNTRACKED", "%s: source exists for %#x but the database status is still '%s'"
              % (loc, addr, status))
    for rel, n, text in malformed:
        W("W-MARKER-MALFORMED", "%s:%d: looks like a marker but does not parse (want `// @func 0x00XXXXXXX`): %s"
          % (rel, n, text[:80]))
    for rel, n, addr in dangling:
        W("W-MARKER-DANGLING", "%s:%d: marker %#x is not followed by a function" % (rel, n, addr))

    # ---- curation -----------------------------------------------------------
    names: dict[str, list] = {}
    for addr, c in sorted(cur.items()):
        tag = "%#x" % addr
        if addr not in funcs:
            if any(c[k] for k in ("name", "signature", "source_file", "notes")) or c["status"] != "unanalyzed":
                E("E-CURATION-NOFUNC", "%s has curated data but is not a function start; %s" % (tag, where(addr)))
            continue
        st, ver = c["status"], c["verification"]
        for field, vocab in (("status", dbm.STATUSES), ("verification", dbm.VERIFICATIONS),
                             ("confidence", dbm.CONFIDENCES), ("name_source", dbm.NAME_SOURCES)):
            if c[field] not in vocab:
                E("E-ENUM", "%s: %s = %r is not one of %s" % (tag, field, c[field], "/".join(v or "''" for v in vocab)))
        if c["name"]:
            names.setdefault(c["name"], []).append(addr)
            if not c["name_source"]:
                E("E-NAME-NOSOURCE", "%s: name %r has no name_source" % (tag, c["name"]))
            m = PLACEHOLDER.match(c["name"])
            if m and int(m.group(1), 16) != addr:
                E("E-NAME-PLACEHOLDER", "%s is named %r, the placeholder of another address" % (tag, c["name"]))
        if st in dbm.STATUSES and ver in dbm.VERIFICATIONS:
            if st == "matched" and ver != "byte-matched":
                E("E-STATUS-PAIR", "%s: status 'matched' requires verification 'byte-matched' (is '%s')" % (tag, ver))
            elif st == "equivalent" and ver not in ("emulation-tested", "byte-matched"):
                E("E-STATUS-PAIR", "%s: status 'equivalent' requires verification 'emulation-tested' (is '%s')"
                  % (tag, ver))
            elif st == "reconstructed" and ver == "none":
                E("E-STATUS-PAIR", "%s: status 'reconstructed' requires verification >= 'compiles' (is 'none')" % tag)
            elif st == "reconstructed" and ver == "asm-reviewed":
                W("W-STATUS-PAIR", "%s: 'reconstructed' means the source compiles (WORKFLOW.md asks for "
                                   "verification >= 'compiles'), but it is only 'asm-reviewed'" % tag)
            elif st == "decompiled" and ver == "none":
                W("W-STATUS-PAIR", "%s: 'decompiled' means reviewed against the disassembly, but verification "
                                   "is 'none' (expected 'asm-reviewed')" % tag)
            elif st in ("unanalyzed", "named") and ver != "none":
                W("W-STATUS-PAIR", "%s: verification '%s' recorded for a function whose status is only '%s'"
                  % (tag, ver, st))
        if st in HAS_SOURCE:
            if not c["source_file"]:
                E("E-NO-SOURCE", "%s: status '%s' but no source_file recorded" % (tag, st))
                continue
            rel, full = _norm_source(c["source_file"], root, src_dir)
            if os.path.isabs(c["source_file"]) or not rel.startswith("src/"):
                W("W-SOURCE-PATH", "%s: source_file %r should be a relative path under src/" % (tag, c["source_file"]))
            if full is None:
                E("E-SOURCE-MISSING", "%s: source_file %r does not exist" % (tag, c["source_file"]))
                continue
            locs = markers.get(addr, [])
            if not any(l[0] == rel for l in locs):
                if locs:
                    W("W-MARKER-ELSEWHERE", "%s: marker is in %s, not in the recorded source_file" %
                      (tag, ", ".join("%s:%d" % l for l in locs)))
                E("E-SOURCE-NOMARKER", "%s: %s has no `// @func 0x%09x` marker" % (tag, rel, addr))
    for name, addrs in sorted(names.items()):
        if len(addrs) > 1:
            E("E-NAME-DUP", "name %r is used by %d functions: %s" % (name, len(addrs),
                                                                    ", ".join("%#x" % a for a in addrs)))

    # ---- claims -----------------------------------------------------------------
    for r in con.execute("SELECT addr, agent, claimed_at FROM claims ORDER BY addr"):
        if r["addr"] not in funcs:
            E("E-CURATION-NOFUNC", "claim by %s on %#x, which is not a function start" % (r["agent"], r["addr"]))
        try:
            age = (now - time.mktime(time.strptime(r["claimed_at"], "%Y-%m-%dT%H:%M:%S"))) / 3600.0
        except ValueError:
            W("W-STALE-CLAIM", "claim on %#x by %s has an unreadable timestamp %r" % (r["addr"], r["agent"],
                                                                                    r["claimed_at"]))
            continue
        if age > stale_hours:
            W("W-STALE-CLAIM", "claim on %#x by %s is %.1f h old (limit %.1f h)" % (r["addr"], r["agent"], age,
                                                                                  stale_hours))
    out.sort(key=lambda x: (x[0] != "error", x[1], x[2]))
    return out, {"markers": sum(len(v) for v in markers.values()), "curated": len(cur)}


# ---- self-test ---------------------------------------------------------------------
def selftest() -> int:
    import sqlite3
    import tempfile
    fails = 0
    with tempfile.TemporaryDirectory() as root:
        con = sqlite3.connect(":memory:")
        con.row_factory = sqlite3.Row
        con.executescript(dbm.CURATED_SCHEMA)
        con.execute("CREATE TABLE functions(addr INTEGER PRIMARY KEY, size INTEGER, kind TEXT)")
        con.executemany("INSERT INTO functions VALUES (?,?,'func')", [(0x1000 + 0x100 * i, 0x80) for i in range(12)])
        src = os.path.join(root, "src")
        os.makedirs(os.path.join(src, "game"))
        t_now = time.mktime(time.strptime("2026-01-10T00:00:00", "%Y-%m-%dT%H:%M:%S"))

        def codes():
            res, _ = run_checks(con, root=root, src_dir=src, stale_hours=24, now=t_now)
            return sorted({c for _s, c, _m in res}), res

        def expect(label, want):
            nonlocal fails
            got, res = codes()
            if got != sorted(want):
                fails += 1
                print("  FAIL %-28s got %s, expected %s" % (label, got, sorted(want)))
                for r in res:
                    print("       ", r)

        expect("empty src", [])

        def write(rel, text):
            with open(os.path.join(root, rel), "w", encoding="utf-8") as fh:
                fh.write(text)

        def cur(addr, **kw):
            con.execute("INSERT OR IGNORE INTO curation(addr) VALUES (?)", (addr,))
            for k, v in kw.items():
                con.execute("UPDATE curation SET %s = ? WHERE addr = ?" % k, (v, addr))

        # a clean, fully consistent state
        write("src/game/a.cpp", "// @func 0x000001000\nint A() { return 1; }\n\n// @func 0x000001100\nvoid B() {}\n")
        cur(0x1000, name="A", name_source="inferred", status="decompiled", verification="asm-reviewed",
            source_file="src/game/a.cpp")
        cur(0x1100, status="matched", verification="byte-matched", source_file="src/game/a.cpp")
        cur(0x1200, name="C", name_source="nid-hash", status="named")
        con.execute("INSERT INTO claims VALUES (?,?,?,?)", (0x1300, "agent-x", "2026-01-09T20:00:00", ""))
        expect("clean", [])

        con.execute("UPDATE claims SET claimed_at = '2026-01-01T00:00:00'")
        expect("stale claim", ["W-STALE-CLAIM"])
        con.execute("DELETE FROM claims")

        write("src/game/b.cpp", "// @func 0x000001000\nint A2() { return 1; }\n")
        expect("duplicate marker", ["E-MARKER-DUP"])
        write("src/game/b.cpp", "// @func 0x000001010\nint X() { return 1; }\n")
        expect("marker inside function", ["E-MARKER-NOFUNC"])
        write("src/game/b.cpp", "// @func 0x000001300\nint X() { return 1; }\n")
        expect("marker for unanalyzed", ["W-MARKER-UNTRACKED"])
        write("src/game/b.cpp", "// @func 1300\nint X() { return 1; }\n// @func 0x000001300\n")
        expect("malformed + dangling", ["W-MARKER-MALFORMED", "W-MARKER-DANGLING", "W-MARKER-UNTRACKED"])
        # stacked markers: D2 and D0 over one destructor, and a plain marker over a comment and a
        # sym= marker, are fine; a prose mention of @func inside a comment is not a marker
        cur(0x1300, status="decompiled", verification="asm-reviewed", source_file="src/game/b.cpp")
        cur(0x1b00, status="decompiled", verification="asm-reviewed", source_file="src/game/b.cpp")
        write("src/game/b.cpp", "// @func 0x000001300 sym=_ZN1XD2Ev\n// @func 0x000001b00 sym=_ZN1XD0Ev\n"
              "X::~X() {}\n// see the @func markers in a.cpp\n")
        expect("stacked sym markers, prose mention", [])
        write("src/game/b.cpp", "// @func 0x000001300\n// comment\n// @func 0x000001b00 sym=_ZN1XD0Ev\n"
              "X::~X() {}\n")
        expect("plain marker over a sym= marker", [])
        write("src/game/b.cpp", "// @func 0x000001300 sym=_GLOBAL__sub_I_b.cpp\n// @func 0x000001b00 sym=_ZN1XD0Ev\n")
        expect("sym= marker without a body", [])
        write("src/game/b.cpp", "// @func 0x000001300\n// @func 0x000001b00 sym=_ZN1XD0Ev\n")
        expect("plain marker over only sym= markers", ["W-MARKER-DANGLING"])
        write("src/game/b.cpp", "// @func 0x000001300\n// @func 0x000001b00\nint X() { return 1; }\n")
        expect("two plain markers over one body", ["W-MARKER-DANGLING"])
        con.execute("DELETE FROM curation WHERE addr IN (0x1300, 0x1b00)")
        os.remove(os.path.join(root, "src/game/b.cpp"))

        cur(0x1400, status="decompiled", verification="asm-reviewed", source_file="src/game/missing.cpp")
        expect("missing source", ["E-SOURCE-MISSING"])
        cur(0x1400, source_file="src/game/a.cpp")
        expect("source without marker", ["E-SOURCE-NOMARKER"])
        cur(0x1400, source_file="")
        expect("no source_file", ["E-NO-SOURCE"])
        con.execute("DELETE FROM curation WHERE addr = 0x1400")

        cur(0x1500, name="A", name_source="inferred", status="named")
        expect("duplicate name", ["E-NAME-DUP"])
        cur(0x1500, name="sub_0001600")
        expect("foreign placeholder", ["E-NAME-PLACEHOLDER"])
        cur(0x1500, name="D", name_source="")
        expect("name without source", ["E-NAME-NOSOURCE"])
        cur(0x1500, name="", status="bogus")
        expect("bad enum", ["E-ENUM"])
        con.execute("DELETE FROM curation WHERE addr = 0x1500")

        cur(0x1100, verification="compiles")
        expect("matched without byte-match", ["E-STATUS-PAIR"])
        cur(0x1100, status="equivalent", verification="asm-reviewed")
        expect("equivalent without test", ["E-STATUS-PAIR"])
        cur(0x1100, status="reconstructed", verification="none")
        expect("reconstructed/none", ["E-STATUS-PAIR"])
        cur(0x1100, status="reconstructed", verification="asm-reviewed")
        expect("reconstructed/asm-reviewed", ["W-STATUS-PAIR"])
        cur(0x1100, status="matched", verification="byte-matched")

        cur(0x1234, name="E", name_source="inferred", status="named")
        expect("curation off a function", ["E-CURATION-NOFUNC"])
        con.execute("DELETE FROM curation WHERE addr = 0x1234")
        expect("clean again", [])
    print("check self-test: %d failure(s)" % fails)
    return fails


# ---- staged mode (pre-commit hook) -------------------------------------------------
# A commit must not add check errors to the tree it records.  The working tree is not that
# tree: other agents' rows and files may be present but unstaged.  So the staged src/ and
# db/curated/ are written to a temporary folder and checked against the local `functions`
# table; the same is done for HEAD, and only errors HEAD does not have are reported.
STAGED_PATHS = ("src", "db/curated")


def _git(root: str, *args: str, data: bytes | None = None) -> bytes:
    import subprocess
    r = subprocess.run(("git",) + args, cwd=root, input=data, capture_output=True)
    if r.returncode:
        raise RuntimeError("git %s: %s" % (" ".join(args), r.stderr.decode("utf-8", "replace").strip()))
    return r.stdout


def write_tree(root: str, dest: str, rev: str | None = None) -> None:
    """Write src/ and db/curated/ as staged (rev None) or as in commit `rev` under dest."""
    if rev is None:
        names = _git(root, "ls-files", "-z", "--", *STAGED_PATHS)
        if names:
            _git(root, "checkout-index", "-z", "--stdin", "--prefix=%s/" % dest.replace("\\", "/"), data=names)
        return
    import io
    import tarfile
    data = _git(root, "archive", "--format=tar", rev, "--", *STAGED_PATHS)
    with tarfile.open(fileobj=io.BytesIO(data)) as tf:
        if hasattr(tarfile, "data_filter"):
            tf.extractall(dest, filter="data")
        else:
            tf.extractall(dest)


def tree_errors(funcs_db: str, tree: str, now: float | None = None) -> list:
    """Errors of `check` for the tree at `tree`, with function bounds from the database funcs_db."""
    import sqlite3
    con = sqlite3.connect(":memory:")
    con.row_factory = sqlite3.Row
    con.executescript(dbm.CURATED_SCHEMA)
    con.execute("ATTACH DATABASE ? AS m", (funcs_db,))
    con.execute("CREATE TABLE functions AS SELECT addr, size FROM m.functions")
    con.commit()
    con.execute("DETACH DATABASE m")
    dbm.import_curated(con, os.path.join(tree, "db", "curated"))
    res, _ = run_checks(con, root=tree, now=now)
    con.close()
    return [r for r in res if r[0] == "error"]


def staged_new_errors(root: str, funcs_db: str, now: float | None = None):
    """(errors the staged tree adds over HEAD, number of errors already in HEAD)."""
    import tempfile
    with tempfile.TemporaryDirectory(prefix="tlou-staged-") as tmp:
        idx, head = os.path.join(tmp, "index"), os.path.join(tmp, "head")
        os.makedirs(idx)
        os.makedirs(head)
        write_tree(root, idx)
        new = tree_errors(funcs_db, idx, now)
        try:
            _git(root, "rev-parse", "-q", "--verify", "HEAD^{commit}")
            has_head = True
        except RuntimeError:
            has_head = False
        old = []
        if has_head:
            write_tree(root, head, "HEAD")
            old = tree_errors(funcs_db, head, now)
    known = {(c, m) for _s, c, m in old}
    return [r for r in new if (r[1], r[2]) not in known], len(old)


def cmd_staged() -> None:
    root = dbm.ROOT
    if not _git(root, "diff", "--cached", "--name-only", "--", *STAGED_PATHS).strip():
        return                                  # the commit touches neither src/ nor db/curated/
    if not os.path.exists(dbm.DB_PATH):
        print("check --staged: skipped, no database (run: python tools/tlou.py db build)")
        return
    added, n_old = staged_new_errors(root, dbm.DB_PATH)
    for sev, code, msg in added:
        print("%-7s %-18s %s" % (sev, code, msg))
    note = " (%d already in HEAD, not blocking)" % n_old if n_old else ""
    print("check --staged: %d error(s) added by the staged changes%s" % (len(added), note))
    if any(code == "E-SOURCE-MISSING" for _s, code, _m in added):
        print("Stage the source files these rows point at, or leave the rows out of this commit.")
    if added:
        sys.exit(1)


def cmd(a) -> None:
    if a.selftest:
        sys.exit(1 if selftest() else 0)
    if getattr(a, "staged", False):
        cmd_staged()
        return
    from . import cli
    con = cli._con()
    src = os.path.abspath(a.src) if a.src else os.path.join(dbm.ROOT, "src")
    res, info = run_checks(con, root=dbm.ROOT, src_dir=src, stale_hours=a.stale_hours)
    n_err = sum(1 for r in res if r[0] == "error")
    n_warn = len(res) - n_err
    for sev, code, msg in res:
        print("%-7s %-18s %s" % (sev, code, msg))
    print("check: %d marker(s) in %s, %d curated function(s): %d error(s), %d warning(s)"
          % (info["markers"], os.path.relpath(src, dbm.ROOT).replace("\\", "/"), info["curated"], n_err, n_warn))
    if n_err or (a.strict and n_warn):
        sys.exit(1)
