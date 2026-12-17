"""Command-line front end for the project database and analysis tools."""
from __future__ import annotations

import argparse
import os
import sqlite3
import sys

from . import db as dbm


def _addr(s: str) -> int:
    return int(s, 16)


def _con() -> sqlite3.Connection:
    if not os.path.exists(dbm.DB_PATH):
        sys.exit("database missing - run: python tools/tlou.py db build")
    return dbm.connect()


def _func_at(con, addr: int):
    """Row of the function containing addr (or starting at it)."""
    return con.execute("SELECT * FROM v_functions WHERE addr <= ? AND addr + size > ? ORDER BY addr DESC LIMIT 1",
                       (addr, addr)).fetchone()


class Namer:
    """Best available label for an address (curated name > import > sub_XXXXXXX)."""

    def __init__(self, con):
        self.con = con
        self.names = {r[0]: r[1] for r in con.execute("SELECT addr, name FROM curation WHERE name != ''")}
        self.imports = {}
        for r in con.execute("SELECT i.plt_addr, i.got_addr, i.nid, i.library, n.name FROM imports i "
                             "LEFT JOIN nid_names n ON n.nid = i.nid"):
            label = "%s::%s" % (r["library"], r["name"] or "nid_" + r["nid"])
            self.imports[r["plt_addr"]] = label
            self.imports[r["got_addr"]] = label
        for r in con.execute("SELECT d.addr, d.nid, d.library, n.name FROM data_imports d "
                             "LEFT JOIN nid_names n ON n.nid = d.nid"):
            self.imports[r["addr"]] = "%s::%s" % (r["library"], r["name"] or "nid_" + r["nid"])

    def __call__(self, addr: int) -> str:
        if addr in self.names:
            return self.names[addr]
        if addr in self.imports:
            return self.imports[addr]
        return "sub_%07x" % addr


# ---- commands ----------------------------------------------------------------
def cmd_db_build(a):
    from . import analyze
    analyze.build(jobs=a.jobs)
    con = dbm.connect()
    dbm.export_curated(con)


def cmd_db_export(a):
    con = _con()
    dbm.export_curated(con)
    print("curated tables written to", os.path.relpath(dbm.CURATED_DIR, dbm.ROOT))


def cmd_stats(a):
    con = _con()
    print("== image ==")
    for r in con.execute("SELECT key, value FROM meta ORDER BY key"):
        print("  %-16s %s" % (r[0], r[1]))
    print("== regions ==")
    for r in con.execute("SELECT * FROM regions ORDER BY start"):
        print("  %-13s %#9x..%#9x  %9d bytes  %s" % (r["name"], r["start"], r["end"], r["end"] - r["start"], r["note"]))
    print("== functions by kind ==")
    for r in con.execute("SELECT kind, COUNT(*), SUM(size) FROM functions GROUP BY kind ORDER BY 2 DESC"):
        print("  %-8s %7d funcs %10d bytes" % tuple(r))
    print("== reconstruction status (functions / bytes) ==")
    tot = con.execute("SELECT COUNT(*), SUM(size) FROM functions WHERE kind != 'plt'").fetchone()
    for r in con.execute("SELECT status, verification, COUNT(*), SUM(size) FROM v_functions WHERE kind != 'plt' "
                         "GROUP BY status, verification ORDER BY 3 DESC"):
        print("  %-14s %-17s %7d (%6.3f%%) %10d bytes (%6.3f%%)" %
              (r[0], r[1], r[2], 100.0 * r[2] / tot[0], r[3], 100.0 * r[3] / tot[1]))
    n = con.execute("SELECT COUNT(*) FROM claims").fetchone()[0]
    print("== claims: %d active ==" % n)
    for r in con.execute("SELECT agent, COUNT(*) FROM claims GROUP BY agent ORDER BY 2 DESC"):
        print("  %-24s %d" % tuple(r))


def cmd_func(a):
    con = _con()
    f = _func_at(con, a.addr)
    if f is None:
        sys.exit("no function contains %#x" % a.addr)
    nm = Namer(con)
    print("function %s @ %#x  size %d  kind %s  tu %s" % (nm(f["addr"]), f["addr"], f["size"], f["kind"], f["tu"]))
    for k in ("name", "name_source", "signature", "module", "source_file", "status", "verification", "confidence",
              "owner", "claimed_by", "notes"):
        if f[k]:
            print("  %-13s %s" % (k, f[k]))
    print("  insns %d  calls %d  indirect-calls %d  callers %d  ends-with %s  hash %s" %
          (f["n_insn"], f["n_call"], f["n_icall"], f["n_callers"], f["terminator"], f["code_hash"]))
    dup = con.execute("SELECT COUNT(*) FROM functions WHERE code_hash = ? AND addr != ?",
                      (f["code_hash"], f["addr"])).fetchone()[0]
    if dup and f["code_hash"]:
        print("  %d other function(s) share this normalised code hash" % dup)
    if f["tu"] is not None:
        t = con.execute("SELECT * FROM tus WHERE id = ?", (f["tu"],)).fetchone()
        print("  TU %d: %d functions %#x..%#x  source=%s (%s)" %
              (t["id"], t["n_live"], t["first_addr"], t["last_end"], t["source_path"], t["path_evidence"]))
    lim = a.limit
    rows = con.execute("SELECT DISTINCT dst, kind FROM xrefs WHERE src_func = ? AND kind IN "
                       "('call','tail','call_mem','jmp_mem','fptr') ORDER BY dst LIMIT ?", (f["addr"], lim)).fetchall()
    print("  -- callees/code refs (%d shown)" % len(rows))
    for r in rows:
        print("     %-8s %#9x %s" % (r["kind"], r["dst"], nm(r["dst"])))
    rows = con.execute("SELECT DISTINCT src_func, kind FROM xrefs WHERE dst = ? AND kind IN ('call','tail','fptr') "
                       "ORDER BY src_func LIMIT ?", (f["addr"], lim)).fetchall()
    print("  -- callers (%d shown)" % len(rows))
    for r in rows:
        print("     %-8s %#9x %s" % (r["kind"], r["src_func"], nm(r["src_func"])))
    rows = con.execute("SELECT addr FROM relptrs WHERE target = ? LIMIT ?", (f["addr"], lim)).fetchall()
    if rows:
        print("  -- pointer slots holding this address (vtables / tables): " + " ".join("%#x" % r[0] for r in rows))
    rows = con.execute("SELECT DISTINCT s.addr, s.text FROM xrefs x JOIN strings s ON s.addr = x.dst "
                       "WHERE x.src_func = ? AND x.kind = 'str' LIMIT ?", (f["addr"], lim)).fetchall()
    print("  -- strings (%d shown)" % len(rows))
    for r in rows:
        print("     %#9x %r" % (r["addr"], r["text"][:140]))


def cmd_disasm(a):
    import capstone
    from .sceelf import SceElf
    con = _con()
    f = _func_at(con, a.addr)
    if f is None and not a.size:
        sys.exit("no function contains %#x (pass --size to disassemble raw bytes)" % a.addr)
    start, size = (a.addr, a.size) if a.size else (f["addr"], f["size"])
    elf = SceElf(dbm.ELF_PATH)
    nm = Namer(con)
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
    xr = {}
    for r in con.execute("SELECT src_addr, dst, kind FROM xrefs WHERE src_func = ?", (start,)):
        xr[r["src_addr"]] = (r["dst"], r["kind"])
    strs = {r[0]: r[1] for r in con.execute(
        "SELECT s.addr, s.text FROM xrefs x JOIN strings s ON s.addr = x.dst WHERE x.src_func = ?", (start,))}
    if f is not None and not a.size:
        print("; %s @ %#x size %d  tu %s  status %s" % (nm(start), start, size, f["tu"], f["status"]))
    for ins in md.disasm(elf.read(start, size), start):
        note = ""
        if ins.address in xr:
            dst, kind = xr[ins.address]
            if kind == "str":
                note = "  ; %r" % strs.get(dst, "")[:100]
            elif kind in ("call", "tail", "fptr", "call_mem", "jmp_mem"):
                note = "  ; %s %s" % (kind, nm(dst))
            else:
                note = "  ; %s %#x" % (kind, dst)
        b = ins.bytes.hex() if a.bytes else ""
        print("%8x: %-24s%-8s %s%s" % (ins.address, b, ins.mnemonic, ins.op_str, note) if a.bytes else
              "%8x: %-8s %s%s" % (ins.address, ins.mnemonic, ins.op_str, note))


def cmd_list(a):
    con = _con()
    q = "SELECT * FROM v_functions WHERE 1=1"
    p = []
    if a.tu is not None:
        q += " AND tu = ?"
        p.append(a.tu)
    if a.status:
        q += " AND status = ?"
        p.append(a.status)
    if a.kind:
        q += " AND kind = ?"
        p.append(a.kind)
    if a.unclaimed:
        q += " AND claimed_by IS NULL AND status = 'unanalyzed'"
    if a.range:
        lo, hi = a.range.split(":")
        q += " AND addr >= ? AND addr < ?"
        p += [int(lo, 16), int(hi, 16)]
    if a.min_size is not None:
        q += " AND size >= ?"
        p.append(a.min_size)
    if a.max_size is not None:
        q += " AND size <= ?"
        p.append(a.max_size)
    q += " ORDER BY addr LIMIT ?"
    p.append(a.limit)
    print("addr      size  kind  tu    callers status        verif         claimed   name / source")
    for r in con.execute(q, p):
        print("%07x %6d %-5s %-5s %6d %-13s %-13s %-9s %s  %s" %
              (r["addr"], r["size"], r["kind"], r["tu"] if r["tu"] is not None else "-", r["n_callers"], r["status"],
               r["verification"], r["claimed_by"] or "-", r["name"], r["source_file"] or ""))


def cmd_claim(a):
    con = _con()
    ok, busy = [], []
    con.execute("BEGIN IMMEDIATE")
    for addr in a.addrs:
        if con.execute("SELECT 1 FROM functions WHERE addr = ?", (addr,)).fetchone() is None:
            con.rollback()
            sys.exit("%#x is not a function start" % addr)
        row = con.execute("SELECT agent FROM claims WHERE addr = ?", (addr,)).fetchone()
        if row and row[0] != a.agent:
            busy.append((addr, row[0]))
            continue
        con.execute("INSERT OR REPLACE INTO claims VALUES (?,?,?,?)", (addr, a.agent, dbm.now(), a.note or ""))
        dbm.log(con, a.agent, "claim", addr, a.note or "")
        ok.append(addr)
    con.commit()
    dbm.export_curated(con)
    print("claimed:", " ".join("%#x" % x for x in ok) or "(none)")
    for addr, who in busy:
        print("ALREADY CLAIMED %#x by %s - skip it" % (addr, who))
    if busy:
        sys.exit(2)


def cmd_next(a):
    """Atomically claim the next N unclaimed, unanalyzed functions matching the filters."""
    con = _con()
    con.execute("BEGIN IMMEDIATE")
    q = ("SELECT addr, size FROM v_functions WHERE claimed_by IS NULL AND status = 'unanalyzed' "
         "AND kind IN ('func','nofde','thunk')")
    p = []
    if a.tu is not None:
        q += " AND tu = ?"
        p.append(a.tu)
    if a.range:
        lo, hi = a.range.split(":")
        q += " AND addr >= ? AND addr < ?"
        p += [int(lo, 16), int(hi, 16)]
    if a.max_size is not None:
        q += " AND size <= ?"
        p.append(a.max_size)
    q += " ORDER BY addr LIMIT ?"
    p.append(a.count)
    rows = con.execute(q, p).fetchall()
    for r in rows:
        con.execute("INSERT INTO claims VALUES (?,?,?,?)", (r["addr"], a.agent, dbm.now(), a.note or ""))
        dbm.log(con, a.agent, "claim", r["addr"], a.note or "")
    con.commit()
    dbm.export_curated(con)
    for r in rows:
        print("%#x %d" % (r["addr"], r["size"]))


def cmd_release(a):
    con = _con()
    con.execute("BEGIN IMMEDIATE")
    for addr in a.addrs:
        row = con.execute("SELECT agent FROM claims WHERE addr = ?", (addr,)).fetchone()
        if row and row[0] != a.agent and not a.force:
            con.rollback()
            sys.exit("%#x is claimed by %s, not %s (use --force as lead)" % (addr, row[0], a.agent))
        con.execute("DELETE FROM claims WHERE addr = ?", (addr,))
        dbm.log(con, a.agent, "release", addr)
    con.commit()
    dbm.export_curated(con)


def cmd_set(a):
    con = _con()
    if a.status and a.status not in dbm.STATUSES:
        sys.exit("status must be one of %s" % (dbm.STATUSES,))
    if a.verification and a.verification not in dbm.VERIFICATIONS:
        sys.exit("verification must be one of %s" % (dbm.VERIFICATIONS,))
    if a.confidence and a.confidence not in dbm.CONFIDENCES:
        sys.exit("confidence must be one of %s" % (dbm.CONFIDENCES,))
    if a.name_source and a.name_source not in dbm.NAME_SOURCES:
        sys.exit("name-source must be one of %s" % (dbm.NAME_SOURCES,))
    con.execute("BEGIN IMMEDIATE")
    for addr in a.addrs:
        if con.execute("SELECT 1 FROM functions WHERE addr = ?", (addr,)).fetchone() is None:
            con.rollback()
            sys.exit("%#x is not a function start" % addr)
        row = con.execute("SELECT agent FROM claims WHERE addr = ?", (addr,)).fetchone()
        if row and row[0] != a.agent and not a.force:
            con.rollback()
            sys.exit("%#x is claimed by %s - refusing to edit as %s" % (addr, row[0], a.agent))
        con.execute("INSERT OR IGNORE INTO curation(addr) VALUES (?)", (addr,))
        cur = con.execute("SELECT * FROM curation WHERE addr = ?", (addr,)).fetchone()
        new = dict(cur)
        for k in ("name", "name_source", "signature", "module", "source_file", "status", "verification",
                  "confidence", "notes"):
            v = getattr(a, k)
            if v is not None:
                new[k] = v
        # Integrity rules: a status may not claim more than its evidence supports.
        if new["name"] and not new["name_source"]:
            con.rollback()
            sys.exit("a name requires --name-source (how do we know it?)")
        if new["status"] == "matched" and new["verification"] != "byte-matched":
            con.rollback()
            sys.exit("status 'matched' requires verification 'byte-matched'")
        if new["status"] == "equivalent" and new["verification"] not in ("emulation-tested", "byte-matched"):
            con.rollback()
            sys.exit("status 'equivalent' requires verification 'emulation-tested'")
        if new["status"] == "reconstructed" and new["verification"] not in ("compiles", "emulation-tested", "byte-matched"):
            con.rollback()
            sys.exit("status 'reconstructed' requires verification 'compiles' or higher")
        if new["status"] in ("decompiled", "reconstructed", "equivalent", "matched") and not new["source_file"]:
            con.rollback()
            sys.exit("status '%s' requires --source-file (path of the reconstructed source)" % new["status"])
        new["owner"] = a.agent
        new["updated_at"] = dbm.now()
        cols = [k for k in new if k != "addr"]
        con.execute("UPDATE curation SET %s WHERE addr = ?" % ",".join(k + "=?" for k in cols),
                    [new[k] for k in cols] + [addr])
        dbm.log(con, a.agent, "set", addr, ";".join("%s=%s" % (k, new[k]) for k in cols if new[k] != cur[k]))
    con.commit()
    dbm.export_curated(con)


def cmd_nids(a):
    from . import nids
    con = _con()
    nids.resolve(con)
    dbm.export_curated(con)
    if a.missing:
        for r in con.execute("SELECT library, nid, 'func' FROM imports WHERE nid NOT IN (SELECT nid FROM nid_names) "
                             "UNION SELECT library, nid, 'data' FROM data_imports WHERE nid NOT IN "
                             "(SELECT nid FROM nid_names) ORDER BY 1, 2"):
            print("%-28s %s %s" % tuple(r))
    else:
        for r in con.execute("SELECT i.library, COUNT(*), SUM(n.name IS NOT NULL) FROM imports i "
                             "LEFT JOIN nid_names n ON n.nid = i.nid GROUP BY i.library ORDER BY 2 DESC"):
            print("  %-28s %3d imports, %3d named" % tuple(r))


def cmd_sql(a):
    con = sqlite3.connect("file:%s?mode=ro" % dbm.DB_PATH.replace("\\", "/"), uri=True)
    cur = con.execute(a.query)
    if cur.description:
        print("\t".join(d[0] for d in cur.description))
    for i, r in enumerate(cur):
        if i >= a.limit:
            print("... (limit %d reached)" % a.limit)
            break
        print("\t".join("" if v is None else str(v) for v in r))


# ---- verification tools (implemented in their own modules, imported on demand) ----
def cmd_abi(a):
    from . import abi
    abi.cmd(a)


def cmd_check(a):
    from . import check
    check.cmd(a)


def cmd_progress(a):
    from . import progress
    progress.cmd(a)


def cmd_link_audit(a):
    from . import link_audit
    sys.exit(link_audit.run(a))


def cmd_objdiff(a):
    from . import objdiff
    objdiff.cmd_objdiff(a)


def cmd_build(a):
    from . import build
    sys.exit(build.run(record=a.record, only=a.only, verbose=a.verbose, cc=a.cc, jobs=a.jobs))


def cmd_emu_scan(a):
    from . import emu_scan
    emu_scan.cmd(a)


def cmd_emu(a):
    from . import emu
    emu.cmd(a)


def cmd_mkobj(a):
    from . import objdiff
    objdiff.cmd_mkobj(a)


def cmd_ghidra(a):
    from . import ghidra
    ghidra.cmd(a)


def main(argv=None):
    ap = argparse.ArgumentParser(prog="tlou.py", description=__doc__)
    sub = ap.add_subparsers(dest="cmd", required=True)

    p = sub.add_parser("db", help="database maintenance")
    s2 = p.add_subparsers(dest="sub", required=True)
    b = s2.add_parser("build", help="(re)generate analysis tables from CUSA00552/eboot.elf; curated data is kept")
    b.add_argument("--jobs", type=int)
    b.set_defaults(fn=cmd_db_build)
    s2.add_parser("export", help="write curated tables to db/curated/*.csv").set_defaults(fn=cmd_db_export)

    sub.add_parser("stats", help="image + progress summary").set_defaults(fn=cmd_stats)

    p = sub.add_parser("func", help="show everything known about the function containing ADDR")
    p.add_argument("addr", type=_addr)
    p.add_argument("--limit", type=int, default=60)
    p.set_defaults(fn=cmd_func)

    p = sub.add_parser("disasm", help="annotated disassembly of the function containing ADDR")
    p.add_argument("addr", type=_addr)
    p.add_argument("--size", type=_addr, help="raw mode: disassemble SIZE (hex) bytes at ADDR")
    p.add_argument("--bytes", action="store_true", help="show instruction bytes")
    p.set_defaults(fn=cmd_disasm)

    p = sub.add_parser("list", help="list functions")
    p.add_argument("--tu", type=int)
    p.add_argument("--status")
    p.add_argument("--kind")
    p.add_argument("--range", help="LO:HI (hex)")
    p.add_argument("--min-size", type=int)
    p.add_argument("--max-size", type=int)
    p.add_argument("--unclaimed", action="store_true")
    p.add_argument("--limit", type=int, default=100)
    p.set_defaults(fn=cmd_list)

    p = sub.add_parser("claim", help="claim functions for an agent (fails if someone else holds them)")
    p.add_argument("addrs", type=_addr, nargs="+")
    p.add_argument("--agent", required=True)
    p.add_argument("--note")
    p.set_defaults(fn=cmd_claim)

    p = sub.add_parser("next", help="atomically claim the next N unclaimed functions")
    p.add_argument("--agent", required=True)
    p.add_argument("--count", type=int, default=10)
    p.add_argument("--tu", type=int)
    p.add_argument("--range", help="LO:HI (hex)")
    p.add_argument("--max-size", type=int)
    p.add_argument("--note")
    p.set_defaults(fn=cmd_next)

    p = sub.add_parser("release", help="drop claims")
    p.add_argument("addrs", type=_addr, nargs="+")
    p.add_argument("--agent", required=True)
    p.add_argument("--force", action="store_true")
    p.set_defaults(fn=cmd_release)

    p = sub.add_parser("set", help="record curated knowledge about functions")
    p.add_argument("addrs", type=_addr, nargs="+")
    p.add_argument("--agent", required=True)
    p.add_argument("--name")
    p.add_argument("--name-source", dest="name_source")
    p.add_argument("--signature")
    p.add_argument("--module")
    p.add_argument("--source-file", dest="source_file")
    p.add_argument("--status")
    p.add_argument("--verification")
    p.add_argument("--confidence")
    p.add_argument("--notes")
    p.add_argument("--force", action="store_true")
    p.set_defaults(fn=cmd_set)

    p = sub.add_parser("build", help="compile src/ with clang (x86_64-scei-ps4) and compare against the original")
    p.add_argument("--record", action="store_true", help="raise verification to 'compiles' for compiled functions")
    p.add_argument("--only", help="substring filter on source paths")
    p.add_argument("-v", "--verbose", action="store_true")
    p.add_argument("--cc", help="alternative clang++ to compile with (output under build/cc-<version>/)")
    p.add_argument("--jobs", type=int, help="parallel compiler processes (default: CPU count)")
    p.set_defaults(fn=cmd_build)

    p = sub.add_parser("nids", help="resolve import NIDs by hashing candidate names")
    p.add_argument("--missing", action="store_true", help="list unresolved NIDs")
    p.set_defaults(fn=cmd_nids)

    p = sub.add_parser("sql", help="run a read-only SQL query against the database")
    p.add_argument("query")
    p.add_argument("--limit", type=int, default=200)
    p.set_defaults(fn=cmd_sql)

    p = sub.add_parser("abi", help="static calling-convention evidence for functions (argument/return registers)")
    p.add_argument("addrs", type=_addr, nargs="*")
    p.add_argument("--check", metavar="SIGNATURE", help="C prototype to test against the evidence (one ADDR)")
    p.add_argument("--check-db", action="store_true",
                   help="test the signature recorded in the database (all recorded signatures when no ADDR is given)")
    p.add_argument("--depth", type=int, default=2, help="follow direct calls this many levels (default 2)")
    p.add_argument("--json", action="store_true", help="machine-readable output")
    p.add_argument("--selftest", action="store_true", help="run the built-in tests on synthetic code")
    p.set_defaults(fn=cmd_abi)

    p = sub.add_parser("check", help="consistency linter: src/ markers vs database, statuses, names, stale claims")
    p.add_argument("--src", help="source tree to scan (default: src/)")
    p.add_argument("--stale-hours", type=float, default=24.0, help="claims older than this are reported (default 24)")
    p.add_argument("--strict", action="store_true", help="exit non-zero on warnings too")
    p.add_argument("--selftest", action="store_true", help="run the built-in tests on a temporary tree")
    p.add_argument("--staged", action="store_true",
                   help="check the tree staged for commit (src/, db/curated/) and fail only on errors it adds "
                        "over HEAD; used by the pre-commit hook in tools/hooks/")
    p.set_defaults(fn=cmd_check)

    p = sub.add_parser("progress", help="write docs/PROGRESS.md (functions/bytes by status, verification, module)")
    p.add_argument("-o", "--output", help="output path (default docs/PROGRESS.md)")
    p.add_argument("--stdout", action="store_true", help="print instead of writing the file")
    p.add_argument("--selftest", action="store_true")
    p.set_defaults(fn=cmd_progress)

    p = sub.add_parser("link-audit", help="compile all sources and check ELF linking with LLD")
    p.add_argument("--cc", help="clang++ path")
    p.add_argument("--jobs", type=int, default=4)
    p.add_argument("--image", help="also check relocations using this local original ELF")
    p.add_argument("--check-components", action="store_true",
                   help="rank dependencies and separately link independent code without startup")
    p.add_argument("--linux-components", action="store_true",
                   help="add isolated x86-64 Linux host services and private memory streams")
    p.add_argument("--no-runtime", action="store_true",
                   help="omit the independent freestanding runtime when testing external providers")
    p.add_argument("--provider", action="append", default=[], metavar="FILE.o",
                   help="link an independently supplied x86-64 ELF provider object (repeatable)")
    p.add_argument("--selftest", action="store_true")
    p.set_defaults(fn=cmd_link_audit)

    p = sub.add_parser("objdiff", help="compare functions of a compiled ELF .o with the original bytes "
                                       "(relocation-aware)")
    p.add_argument("object", nargs="?", help="ELF64 x86-64 relocatable object")
    p.add_argument("--func", action="append", metavar="NAME=ADDR", help="map a function symbol to an original address")
    p.add_argument("--sym", action="append", metavar="NAME=ADDR", help="address of a symbol referenced by relocations")
    p.add_argument("--map", metavar="FILE", help="file of `NAME ADDR` lines (same meaning as --sym)")
    p.add_argument("--max-diffs", type=int, default=8, help="differences shown per function (default 8)")
    p.add_argument("-v", "--verbose", action="store_true", help="list every relocation check")
    p.add_argument("--selftest", action="store_true", help="mkobj a sample, expect 100%% match, then corrupt it")
    p.set_defaults(fn=cmd_objdiff)

    p = sub.add_parser("mkobj", help="write a relocatable object made of ORIGINAL function bytes (under build/ only)")
    p.add_argument("addrs", type=_addr, nargs="+")
    p.add_argument("-o", "--output", required=True, help="output file, must be inside build/")
    p.add_argument("--function-sections", action="store_true", help="one .text.NAME section per function")
    p.set_defaults(fn=cmd_mkobj)

    p = sub.add_parser("emu-scan", help="read-only differential survey of reconstructed functions")
    p.add_argument("audit", help="directory produced by link-audit for the current sources")
    p.add_argument("addrs", type=_addr, nargs="*", help="optional function addresses")
    p.add_argument("--file", help="source path substring")
    p.add_argument("--image", help="path to the local original ELF")
    p.add_argument("--jobs", type=int, default=2)
    p.add_argument("--seeds", type=int, default=8)
    p.add_argument("--limit", type=int, default=0, help="cap the number of functions")
    p.add_argument("--all-reconstructed", action="store_true",
                   help="include functions and thunks at every verification level")
    p.add_argument("--seed-offset", type=int, default=0, help="first input seed (default 0)")
    p.add_argument("--verify-memory", action="store_true",
                   help="independently check for changed bytes missing from write tracking")
    p.add_argument("--split-scratch", action="store_true",
                   help="map scratch one page at a time for write-hook diagnostics")
    p.set_defaults(fn=cmd_emu_scan)

    p = sub.add_parser("emu", help="differential test: run original and recompiled code under unicorn on the same "
                                   "inputs and compare (see docs/emulation.md)")
    p.add_argument("addrs", type=_addr, nargs="*", help="functions to test (default: the pilot set)")
    p.add_argument("--tu", help="TU id or LO:HI range instead of the pilot set")
    p.add_argument("--file", help="substring of the source path instead of the pilot set")
    p.add_argument("--seeds", type=int, default=64, help="input sets per function (default 64)")
    p.add_argument("--limit", type=int, default=0, help="test at most this many functions")
    p.add_argument("--report", help="report path (default build/emu/emu-report.txt)")
    p.add_argument("--record", action="store_true",
                   help="record full normal coverage and agreement on at least 64 normal returns")
    p.add_argument("-v", "--verbose", action="store_true", help="one line per function")
    p.add_argument("--selftest", action="store_true", help="identity / mutation / byte-matched checks")
    p.add_argument("--verify-memory", action="store_true",
                   help="independently check for changed bytes missing from write tracking")
    p.add_argument("--split-scratch", action="store_true",
                   help="map scratch one page at a time for write-hook diagnostics")
    p.set_defaults(fn=cmd_emu)

    p = sub.add_parser("ghidra", help="print Ghidra's exported machine decompilation of the function containing "
                                      "ADDR (second opinion, not verified source; see docs/ghidra.md)")
    p.add_argument("addr", type=_addr, nargs="?")
    p.add_argument("--status", action="store_true", help="export coverage summary")
    p.set_defaults(fn=cmd_ghidra)

    a = ap.parse_args(argv)
    a.fn(a)
