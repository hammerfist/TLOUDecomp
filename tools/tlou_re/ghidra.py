"""`tlou.py ghidra`: show the exported Ghidra decompilation of a function (second opinion only).

The export lives in analysis/ghidra/decomp/<aaa>/<addr7>.c (and .err for failures); it is produced by
tools/ghidra/ghidra_run.py (see docs/ghidra.md).  This module only reads files.
"""
from __future__ import annotations

import os
import sys

from . import db as dbm

DECOMP = os.path.join(dbm.ROOT, "analysis", "ghidra", "decomp")
GAME_TU_MAX = 1584
GAME_END = 0xCD1D90
BANNER = ("// NOTE: machine decompilation by Ghidra - NOT verified source. Treat it as evidence to check\n"
          "// against `tlou.py disasm`; never take names, types or signatures from it.")


def _path(addr: int, ext: str) -> str:
    h = "%07x" % addr
    return os.path.join(DECOMP, h[:3], h + ext)


def _status(con) -> None:
    rows = con.execute("SELECT addr, tu, kind FROM functions WHERE kind != 'plt'").fetchall()
    groups = {"game (TU 0-%d)" % GAME_TU_MAX: [], "corelib (TU 1472-1530)": [], "libraries (not targeted)": []}
    for r in rows:
        game = (r["tu"] is not None and 0 <= r["tu"] <= GAME_TU_MAX) or (r["tu"] is None and r["addr"] < GAME_END)
        if game:
            groups["game (TU 0-%d)" % GAME_TU_MAX].append(r["addr"])
            if r["tu"] is not None and 1472 <= r["tu"] <= 1530:
                groups["corelib (TU 1472-1530)"].append(r["addr"])
        else:
            groups["libraries (not targeted)"].append(r["addr"])
    if not os.path.isdir(DECOMP):
        print("no Ghidra export yet (analysis/ghidra/decomp missing); see docs/ghidra.md")
        return
    present_c, present_err = set(), set()
    for d in os.listdir(DECOMP):
        dd = os.path.join(DECOMP, d)
        if os.path.isdir(dd):
            for fn in os.listdir(dd):
                if fn.endswith(".c"):
                    present_c.add(int(fn[:-2], 16))
                elif fn.endswith(".err"):
                    present_err.add(int(fn[:-4], 16))
    print("Ghidra decompilation export (analysis/ghidra/decomp):")
    for k, addrs in groups.items():
        n = len(addrs)
        ok = sum(a in present_c for a in addrs)
        bad = sum(a in present_err and a not in present_c for a in addrs)
        print("  %-26s %6d functions  %6d exported (%5.1f%%)  %5d failed  %6d not attempted" %
              (k, n, ok, 100.0 * ok / max(n, 1), bad, n - ok - bad))
    if present_err:
        print("  failures: `tlou.py ghidra ADDR` shows the message; retry with "
              "`python tools/ghidra/ghidra_run.py decomp --game --retry-failed --timeout 300`")


def cmd(a) -> None:
    con = dbm.connect()
    if a.status:
        _status(con)
        return
    if a.addr is None:
        sys.exit("give ADDR or --status")
    f = con.execute("SELECT addr, size, tu FROM functions WHERE addr <= ? AND addr + size > ? "
                    "ORDER BY addr DESC LIMIT 1", (a.addr, a.addr)).fetchone()
    if f is None:
        sys.exit("no function contains %#x" % a.addr)
    start = f["addr"]
    c, err = _path(start, ".c"), _path(start, ".err")
    if os.path.exists(c):
        print(BANNER)
        with open(c, encoding="utf-8", errors="replace") as fh:
            sys.stdout.write(fh.read())
        return
    if os.path.exists(err):
        with open(err, encoding="utf-8", errors="replace") as fh:
            msg = fh.read().strip()
        sys.exit("Ghidra failed on %#x: %s\n(retry: python tools/ghidra/ghidra_run.py decomp %x --retry-failed "
                 "--timeout 600)" % (start, msg, start))
    sys.exit("function %#x (tu %s) has not been exported; run: python tools/ghidra/ghidra_run.py decomp %x "
             "(only one Ghidra run at a time; see docs/ghidra.md)" % (start, f["tu"], start))
