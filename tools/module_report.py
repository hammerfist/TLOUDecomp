#!/usr/bin/env python3
"""Print the statistics used in docs/subsystems/overview.md from db/curated/tu_modules.csv.

Read-only.  Usage:

    python tools/module_report.py tree        # module tree with TU / function / byte counts
    python tools/module_report.py ranges      # contiguous address ranges of third-party / SDK code
    python tools/module_report.py share       # game/engine vs third-party byte share
    python tools/module_report.py calls [N]   # call edges aggregated by module group (top N callees per group)
    python tools/module_report.py libmatrix   # call edges between top-level libraries
    python tools/module_report.py imports     # system libraries called per module group
    python tools/module_report.py top [N]     # N most-called functions with context
"""
from __future__ import annotations

import collections
import csv
import os
import sqlite3
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
DB = os.path.join(ROOT, "db", "tlou.sqlite")
CSV = os.path.join(ROOT, "db", "curated", "tu_modules.csv")

ENGINE_TOPS = ("game", "common", "ailib", "gamelib", "ndlib", "corelib")


def load():
    rows = list(csv.DictReader(open(CSV, encoding="utf-8")))
    for r in rows:
        r["tu"] = int(r["tu"])
        r["n_funcs"] = int(r["n_funcs"])
        r["code_bytes"] = int(r["code_bytes"])
    return rows


def group(mod: str, depth: int = 2) -> str:
    parts = mod.split("/")
    return "/".join(parts[:depth])


def lib_of(mod: str) -> str:
    parts = mod.split("/")
    if parts[0] in ("thirdparty", "sdk"):
        return "/".join(parts[:2])
    return parts[0]


def category(mod: str) -> str:
    top = mod.split("/")[0]
    if top in ENGINE_TOPS:
        return "game/engine (Naughty Dog)"
    if top == "orbisanim":
        return "orbisanim (SCE animation runtime in shared/src)"
    if top == "thirdparty":
        return "third-party middleware"
    if top == "sdk":
        return "platform SDK static code"
    return "unknown"


def connect():
    return sqlite3.connect("file:%s?mode=ro" % DB.replace(chr(92), "/"), uri=True)


def cmd_tree(rows):
    for depth in (1, 2, 99):
        agg = collections.defaultdict(lambda: [0, 0, 0, 0])
        for r in rows:
            g = lib_of(r["module"]) if depth == 1 else (r["module"] if depth == 99 else group(r["module"], 2 if r["module"].split("/")[0] not in ("thirdparty", "sdk") else 3))
            a = agg[g]
            a[0] += 1
            a[1] += r["n_funcs"]
            a[2] += r["code_bytes"]
            a[3] += 1 if r["evidence"] == "unique-cpp-path" else 0
        print("\n## depth %s\n" % ("full" if depth == 99 else depth))
        print("| module | TUs | with .cpp path | functions | code bytes |")
        print("|---|---:|---:|---:|---:|")
        for g in sorted(agg):
            a = agg[g]
            print("| %s | %d | %d | %d | %d |" % (g, a[0], a[3], a[1], a[2]))


def cmd_ranges(rows):
    cur = None
    out = []
    for r in rows:
        lib = lib_of(r["module"])
        third = r["module"].split("/")[0] in ("thirdparty", "sdk", "orbisanim", "unknown")
        key = lib if third else None
        if cur and cur["key"] == key:
            cur["last"] = r
            cur["n"] += 1
            cur["bytes"] += r["code_bytes"]
            cur["funcs"] += r["n_funcs"]
        else:
            cur = {"key": key, "first": r, "last": r, "n": 1, "bytes": r["code_bytes"], "funcs": r["n_funcs"]}
            out.append(cur)
    print("| TUs | address range | module | TUs | functions | code bytes |")
    print("|---|---|---|---:|---:|---:|")
    for c in out:
        if c["key"] is None:
            continue
        print("| %d-%d | %s-%s | %s | %d | %d | %d |" % (
            c["first"]["tu"], c["last"]["tu"], c["first"]["first_addr"], c["last"]["last_end"], c["key"],
            c["n"], c["funcs"], c["bytes"]))


def cmd_share(rows):
    tot = sum(r["code_bytes"] for r in rows)
    agg = collections.Counter()
    lib = collections.Counter()
    conf = collections.defaultdict(collections.Counter)
    for r in rows:
        agg[category(r["module"])] += r["code_bytes"]
        lib[lib_of(r["module"])] += r["code_bytes"]
        conf[category(r["module"])][r["confidence"]] += r["code_bytes"]
    print("total code bytes in TUs:", tot)
    for k, v in agg.most_common():
        print("| %s | %d | %.1f%% | %s |" % (k, v, 100.0 * v / tot, dict(conf[k])))
    print()
    for k, v in lib.most_common():
        print("| %s | %d | %.2f%% |" % (k, v, 100.0 * v / tot))


def edge_table(rows, keyfn):
    con = connect()
    tu_mod = {r["tu"]: r["module"] for r in rows}
    f2tu = dict(con.execute("SELECT addr, tu FROM functions"))
    edges = collections.Counter()
    seen = set()
    for src, dst in con.execute("SELECT src_func, dst FROM xrefs WHERE kind IN ('call', 'tail')"):
        if (src, dst) in seen:
            continue
        seen.add((src, dst))
        a, b = f2tu.get(src), f2tu.get(dst)
        if a is None or b is None or a not in tu_mod or b not in tu_mod:
            continue
        ga, gb = keyfn(tu_mod[a]), keyfn(tu_mod[b])
        edges[(ga, gb)] += 1
    return edges


def cmd_calls(rows, n=8):
    g2 = lambda m: group(m, 3 if m.split("/")[0] in ("thirdparty", "sdk") and False else 2)
    edges = edge_table(rows, g2)
    out = collections.defaultdict(collections.Counter)
    inn = collections.Counter()
    for (a, b), v in edges.items():
        if a != b:
            out[a][b] += v
            inn[b] += v
    print("| module group | distinct outgoing call edges | called by (edges in) | main callees |")
    print("|---|---:|---:|---|")
    for a in sorted(set(list(out) + list(inn))):
        tot = sum(out[a].values())
        print("| %s | %d | %d | %s |" % (a, tot, inn[a], ", ".join("%s (%d)" % kv for kv in out[a].most_common(n))))


def cmd_libmatrix(rows):
    edges = edge_table(rows, lib_of)
    libs = sorted({a for a, _ in edges} | {b for _, b in edges})
    print("| caller \\ callee | " + " | ".join(libs) + " |")
    print("|---|" + "---:|" * len(libs))
    for a in libs:
        print("| %s | " % a + " | ".join(str(edges.get((a, b), 0)) if edges.get((a, b), 0) else "." for b in libs) + " |")


def cmd_imports(rows):
    con = connect()
    tu_mod = {r["tu"]: r["module"] for r in rows}
    f2tu = dict(con.execute("SELECT addr, tu FROM functions"))
    imp = {a: lib for a, lib in con.execute("SELECT plt_addr, library FROM imports")}
    agg = collections.defaultdict(collections.Counter)
    for src, dst in con.execute("SELECT DISTINCT src_func, dst FROM xrefs WHERE kind IN ('call', 'tail')"):
        if dst not in imp:
            continue
        t = f2tu.get(src)
        if t is None or t not in tu_mod:
            continue
        agg[group(tu_mod[t], 2)][imp[dst]] += 1
    print("| module group | system libraries (distinct caller->import edges) |")
    print("|---|---|")
    for g in sorted(agg):
        print("| %s | %s |" % (g, ", ".join("%s %d" % kv for kv in agg[g].most_common())))


def cmd_top(rows, n=45):
    con = connect()
    tu_mod = {r["tu"]: r for r in rows}
    nid = dict(con.execute("SELECT nid, name FROM nid_names"))
    imp = {a: (nid.get(n_, n_), lib) for a, n_, lib in con.execute("SELECT plt_addr, nid, library FROM imports")}
    for addr, size, kind, tu, n_insn, n_call, n_callers, tt in con.execute(
            "SELECT addr, size, kind, tu, n_insn, n_call, n_callers, thunk_target FROM functions "
            "WHERE kind != 'plt' ORDER BY n_callers DESC LIMIT ?", (n,)).fetchall():
        m = tu_mod.get(tu, {})
        strs = [r[0] for r in con.execute(
            "SELECT DISTINCT s.text FROM xrefs x JOIN strings s ON s.addr = x.dst WHERE x.src_func = ? AND x.kind = 'str'", (addr,))]
        callees = [r[0] for r in con.execute(
            "SELECT DISTINCT dst FROM xrefs WHERE src_func = ? AND kind IN ('call', 'tail')", (addr,))]
        cs = ["%s" % imp[c][0] if c in imp else "sub_%07x" % c for c in callees]
        print("0x%07x size=%d kind=%s insn=%s calls=%s callers=%d tu=%s %s (%s) thunk=%s" % (
            addr, size, kind, n_insn, n_call, n_callers, tu, m.get("module"), m.get("source_path", ""),
            ("0x%x" % tt) if tt else ""))
        if strs:
            print("    strings:", " ## ".join(s[:70].replace("\n", " ") for s in strs[:5]))
        if cs:
            print("    callees:", ", ".join(cs[:10]))


def main():
    rows = load()
    cmd = sys.argv[1] if len(sys.argv) > 1 else "tree"
    arg = int(sys.argv[2]) if len(sys.argv) > 2 else None
    if cmd == "tree":
        cmd_tree(rows)
    elif cmd == "ranges":
        cmd_ranges(rows)
    elif cmd == "share":
        cmd_share(rows)
    elif cmd == "calls":
        cmd_calls(rows, arg or 8)
    elif cmd == "libmatrix":
        cmd_libmatrix(rows)
    elif cmd == "imports":
        cmd_imports(rows)
    elif cmd == "top":
        cmd_top(rows, arg or 45)
    else:
        raise SystemExit(__doc__)


if __name__ == "__main__":
    main()
