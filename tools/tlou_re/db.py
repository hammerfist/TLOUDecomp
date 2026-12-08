"""Project database (SQLite).

Two classes of tables:

* generated  - rebuilt from the user's own copy of the executable by `tlou.py db build`
               (functions, xrefs, imports, strings, relocs, tus, gaps ...).
* curated    - human/agent knowledge that must survive rebuilds
               (curation, claims, journal).  Mirrored to db/curated/*.csv for git.
"""
from __future__ import annotations

import csv
import os
import sqlite3
import time

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
DB_PATH = os.path.join(ROOT, "db", "tlou.sqlite")
CURATED_DIR = os.path.join(ROOT, "db", "curated")
ELF_PATH = os.path.join(ROOT, "CUSA00552", "eboot.elf")

STATUSES = ("unanalyzed", "named", "decompiled", "reconstructed", "equivalent", "matched")
VERIFICATIONS = ("none", "asm-reviewed", "compiles", "emulation-tested", "byte-matched")
CONFIDENCES = ("", "low", "medium", "high")
NAME_SOURCES = ("", "nid-hash", "sdk-known", "string-evidence", "rtti", "library-match", "inferred")

GENERATED_SCHEMA = """
DROP TABLE IF EXISTS meta;      CREATE TABLE meta(key TEXT PRIMARY KEY, value TEXT);
DROP TABLE IF EXISTS segments;  CREATE TABLE segments(idx INTEGER PRIMARY KEY, type TEXT, perms TEXT,
    offset INTEGER, vaddr INTEGER, filesz INTEGER, memsz INTEGER);
DROP TABLE IF EXISTS regions;   CREATE TABLE regions(name TEXT PRIMARY KEY, start INTEGER, end INTEGER, note TEXT);
DROP TABLE IF EXISTS tus;       CREATE TABLE tus(id INTEGER PRIMARY KEY, cie_addr INTEGER, n_fde INTEGER,
    n_live INTEGER, first_addr INTEGER, last_end INTEGER, code_bytes INTEGER,
    source_path TEXT, path_evidence TEXT);
DROP TABLE IF EXISTS tu_paths;  CREATE TABLE tu_paths(tu INTEGER, path TEXT, n_refs INTEGER, n_funcs INTEGER);
DROP TABLE IF EXISTS functions; CREATE TABLE functions(
    addr INTEGER PRIMARY KEY, size INTEGER, kind TEXT, discovered_by TEXT, tu INTEGER,
    n_insn INTEGER, n_call INTEGER, n_icall INTEGER, n_tail INTEGER, n_ijmp INTEGER,
    terminator TEXT, thunk_target INTEGER, code_hash TEXT, n_callers INTEGER DEFAULT 0);
DROP TABLE IF EXISTS xrefs;     CREATE TABLE xrefs(src_func INTEGER, src_addr INTEGER, dst INTEGER, kind TEXT);
DROP TABLE IF EXISTS imports;   CREATE TABLE imports(plt_addr INTEGER PRIMARY KEY, got_addr INTEGER,
    sym_index INTEGER, nid TEXT, library TEXT, module TEXT, sym_type TEXT);
DROP TABLE IF EXISTS data_imports; CREATE TABLE data_imports(addr INTEGER PRIMARY KEY, sym_index INTEGER,
    nid TEXT, library TEXT, module TEXT, sym_type TEXT, addend INTEGER);
DROP TABLE IF EXISTS exports;   CREATE TABLE exports(addr INTEGER, size INTEGER, nid TEXT, library TEXT, sym_type TEXT);
DROP TABLE IF EXISTS strings;   CREATE TABLE strings(addr INTEGER PRIMARY KEY, len INTEGER, text TEXT);
DROP TABLE IF EXISTS relptrs;   CREATE TABLE relptrs(addr INTEGER PRIMARY KEY, target INTEGER, target_region TEXT);
DROP TABLE IF EXISTS jumptables; CREATE TABLE jumptables(func INTEGER, addr INTEGER PRIMARY KEY, n_entries INTEGER);
DROP TABLE IF EXISTS gaps;      CREATE TABLE gaps(addr INTEGER PRIMARY KEY, size INTEGER, kind TEXT);
"""

GENERATED_INDEXES = """
CREATE INDEX xrefs_src ON xrefs(src_func);
CREATE INDEX xrefs_dst ON xrefs(dst, kind);
CREATE INDEX functions_tu ON functions(tu);
CREATE INDEX functions_hash ON functions(code_hash);
CREATE INDEX relptrs_target ON relptrs(target);
"""

CURATED_SCHEMA = """
CREATE TABLE IF NOT EXISTS curation(
    addr INTEGER PRIMARY KEY,
    name TEXT DEFAULT '', name_source TEXT DEFAULT '',
    signature TEXT DEFAULT '', module TEXT DEFAULT '', source_file TEXT DEFAULT '',
    status TEXT DEFAULT 'unanalyzed', verification TEXT DEFAULT 'none', confidence TEXT DEFAULT '',
    owner TEXT DEFAULT '', notes TEXT DEFAULT '', updated_at TEXT DEFAULT '');
CREATE TABLE IF NOT EXISTS claims(
    addr INTEGER PRIMARY KEY, agent TEXT NOT NULL, claimed_at TEXT NOT NULL, note TEXT DEFAULT '');
CREATE TABLE IF NOT EXISTS nid_names(
    nid TEXT PRIMARY KEY, name TEXT NOT NULL, source TEXT NOT NULL);
CREATE TABLE IF NOT EXISTS journal(
    id INTEGER PRIMARY KEY AUTOINCREMENT, ts TEXT, agent TEXT, action TEXT, addr INTEGER, detail TEXT);
"""

VIEW = """
DROP VIEW IF EXISTS v_functions;
CREATE VIEW v_functions AS
SELECT f.addr, printf('%07x', f.addr) AS hex, f.size, f.kind, f.tu, f.n_insn, f.n_call, f.n_icall,
       f.n_callers, f.terminator, f.thunk_target, f.code_hash,
       COALESCE(c.name, '') AS name, COALESCE(c.name_source, '') AS name_source,
       COALESCE(c.signature, '') AS signature,
       COALESCE(NULLIF(c.module, ''), '') AS module,
       COALESCE(NULLIF(c.source_file, ''), t.source_path, '') AS source_file,
       COALESCE(c.status, 'unanalyzed') AS status, COALESCE(c.verification, 'none') AS verification,
       COALESCE(c.confidence, '') AS confidence, COALESCE(c.owner, '') AS owner,
       COALESCE(c.notes, '') AS notes, cl.agent AS claimed_by
FROM functions f
LEFT JOIN curation c ON c.addr = f.addr
LEFT JOIN tus t ON t.id = f.tu
LEFT JOIN claims cl ON cl.addr = f.addr;
"""

CURATED_TABLES = {
    "curation": ["addr", "name", "name_source", "signature", "module", "source_file", "status",
                 "verification", "confidence", "owner", "notes", "updated_at"],
    "claims": ["addr", "agent", "claimed_at", "note"],
    "nid_names": ["nid", "name", "source"],
}


def now() -> str:
    return time.strftime("%Y-%m-%dT%H:%M:%S")


def connect(path: str = DB_PATH) -> sqlite3.Connection:
    os.makedirs(os.path.dirname(path), exist_ok=True)
    fresh = not os.path.exists(path)
    con = sqlite3.connect(path, timeout=60)
    con.row_factory = sqlite3.Row
    con.execute("PRAGMA journal_mode=WAL")
    con.execute("PRAGMA busy_timeout=60000")
    con.executescript(CURATED_SCHEMA)
    if fresh:
        import_curated(con)
    return con


def export_curated(con: sqlite3.Connection) -> None:
    """Write curated tables to db/curated/*.csv (the git-tracked source of truth)."""
    os.makedirs(CURATED_DIR, exist_ok=True)
    for table, cols in CURATED_TABLES.items():
        rows = con.execute(f"SELECT {','.join(cols)} FROM {table} ORDER BY 1").fetchall()
        tmp = os.path.join(CURATED_DIR, "%s.csv.%d.tmp" % (table, os.getpid()))
        with open(tmp, "w", newline="", encoding="utf-8") as fh:
            w = csv.writer(fh, lineterminator="\n")
            w.writerow(cols)
            for r in rows:
                r = list(r)
                if cols[0] == "addr":
                    r[0] = f"0x{r[0]:07x}"
                w.writerow(r)
        os.replace(tmp, os.path.join(CURATED_DIR, table + ".csv"))


def import_curated(con: sqlite3.Connection) -> None:
    """Load db/curated/*.csv into an empty database (fresh clone / lost sqlite file)."""
    for table, cols in CURATED_TABLES.items():
        p = os.path.join(CURATED_DIR, table + ".csv")
        if not os.path.exists(p):
            continue
        with open(p, newline="", encoding="utf-8") as fh:
            rd = csv.reader(fh)
            header = next(rd, None)
            if header != cols:
                raise SystemExit(f"{p}: unexpected header {header}")
            rows = []
            for r in rd:
                if cols[0] == "addr":
                    r[0] = int(r[0], 16)
                rows.append(r)
        con.executemany(f"INSERT OR REPLACE INTO {table}({','.join(cols)}) VALUES ({','.join('?' * len(cols))})", rows)
    con.commit()


def log(con: sqlite3.Connection, agent: str, action: str, addr: int | None, detail: str = "") -> None:
    con.execute("INSERT INTO journal(ts, agent, action, addr, detail) VALUES (?,?,?,?,?)",
                (now(), agent, action, addr, detail))
