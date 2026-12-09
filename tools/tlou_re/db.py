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


# ---- safe file output (several agents run the tools in parallel) --------------------
REPLACE_TIMEOUT = 10.0      # seconds to keep retrying a blocked os.replace (Windows sharing violations)
EXPORT_LOCK_TIMEOUT = 30.0  # seconds to wait for another exporter before exporting without the lock
STALE_TMP_SECONDS = 3600    # leftover *.tmp files of crashed exporters older than this are swept


def tmp_path(dst: str) -> str:
    """A temp name next to DST that is unique per process and thread (never shared between agents)."""
    import threading
    import uuid
    return "%s.%d.%d.%s.tmp" % (dst, os.getpid(), threading.get_ident(), uuid.uuid4().hex[:8])


def replace_retry(src: str, dst: str, timeout: float = REPLACE_TIMEOUT) -> None:
    """os.replace with short backoff: on Windows the replace fails with PermissionError while another
    process has DST (or SRC) open.  Raises the last error after TIMEOUT seconds."""
    deadline = time.monotonic() + timeout
    delay = 0.01
    while True:
        try:
            os.replace(src, dst)
            return
        except OSError:
            if time.monotonic() >= deadline:
                raise
            time.sleep(delay)
            delay = min(delay * 2, 0.05)


def write_atomic(dst: str, write) -> None:
    """Call WRITE(fh) on a private temp file, fsync it, then atomically move it over DST.  Readers see
    either the old or the new complete file, never a truncated or interleaved one."""
    tmp = tmp_path(dst)
    try:
        with open(tmp, "w", newline="", encoding="utf-8") as fh:
            write(fh)
            fh.flush()
            os.fsync(fh.fileno())
        replace_retry(tmp, dst)
    except BaseException:
        try:
            os.remove(tmp)
        except OSError:
            pass
        raise


class _ExportLock:
    """Inter-process lock on <dir>/.export.lock (an OS byte-range lock, not a marker file): the OS drops
    it when the holder exits or crashes, so a stale lock cannot block anyone.  If it cannot be taken in
    TIMEOUT seconds the export goes ahead unlocked (still safe: every file is replaced atomically)."""

    def __init__(self, directory: str, timeout: float = EXPORT_LOCK_TIMEOUT):
        self.path = os.path.join(directory, ".export.lock")
        self.timeout = timeout
        self.fh = None
        self.locked = False

    def __enter__(self):
        self.fh = open(self.path, "a+b")
        deadline = time.monotonic() + self.timeout
        while True:
            try:
                self._lock()
                self.locked = True
                break
            except OSError:
                if time.monotonic() >= deadline:
                    import sys
                    print("warning: %s is busy; exporting without the lock" % self.path, file=sys.stderr)
                    break
                time.sleep(0.05)
        return self

    def _lock(self):
        if os.name == "nt":
            import msvcrt
            self.fh.seek(0)
            msvcrt.locking(self.fh.fileno(), msvcrt.LK_NBLCK, 1)
        else:
            import fcntl
            fcntl.flock(self.fh.fileno(), fcntl.LOCK_EX | fcntl.LOCK_NB)

    def __exit__(self, *exc):
        try:
            if self.locked:
                if os.name == "nt":
                    import msvcrt
                    self.fh.seek(0)
                    msvcrt.locking(self.fh.fileno(), msvcrt.LK_UNLCK, 1)
                else:
                    import fcntl
                    fcntl.flock(self.fh.fileno(), fcntl.LOCK_UN)
        finally:
            self.fh.close()
        return False


def _sweep_stale_tmp(directory: str) -> None:
    cutoff = time.time() - STALE_TMP_SECONDS
    for table in CURATED_TABLES:
        prefix = table + ".csv."
        for fn in os.listdir(directory):
            if fn.startswith(prefix) and fn.endswith(".tmp"):
                p = os.path.join(directory, fn)
                try:
                    if os.path.getmtime(p) < cutoff:
                        os.remove(p)
                except OSError:
                    pass


def export_curated(con: sqlite3.Connection, out_dir: str | None = None) -> None:
    """Write curated tables to db/curated/*.csv (the git-tracked source of truth).

    Safe with concurrent exporters: exports are serialised by an OS lock, the rows are read *inside* the
    lock (so the last exporter writes the newest committed state: last complete export wins), each CSV is
    written to a private temp file and moved into place atomically, retrying while Windows reports the
    target busy."""
    out_dir = out_dir or CURATED_DIR
    os.makedirs(out_dir, exist_ok=True)
    requested = time.time_ns()   # the caller committed before calling us
    stamp = os.path.join(out_dir, ".export.stamp")
    with _ExportLock(out_dir) as lk:
        if lk.locked:
            # Coalesce: if another exporter started reading the DB after our request, its CSVs already
            # contain our committed changes and a second export would write the same thing again.
            try:
                with open(stamp, encoding="ascii") as fh:
                    if int(fh.read().strip() or 0) > requested:
                        return
            except (OSError, ValueError):
                pass
            _write_stamp(stamp, time.time_ns())   # before reading: the stamp never post-dates the read
        try:
            for table, cols in CURATED_TABLES.items():
                rows = con.execute(f"SELECT {','.join(cols)} FROM {table} ORDER BY 1").fetchall()

                def write(fh, cols=cols, rows=rows):
                    w = csv.writer(fh, lineterminator="\n")
                    w.writerow(cols)
                    for r in rows:
                        r = list(r)
                        if cols[0] == "addr":
                            r[0] = f"0x{r[0]:07x}"
                        w.writerow(r)
                write_atomic(os.path.join(out_dir, table + ".csv"), write)
        except BaseException:
            if lk.locked:
                _write_stamp(stamp, 0)   # incomplete: nobody may coalesce onto this export
            raise
        _sweep_stale_tmp(out_dir)


def _write_stamp(path: str, ns: int) -> None:
    try:
        with open(path, "w", encoding="ascii") as fh:
            fh.write(str(ns))
    except OSError:
        pass


def import_curated(con: sqlite3.Connection, in_dir: str | None = None) -> None:
    """Load db/curated/*.csv (or in_dir/*.csv) into an empty database (fresh clone / lost sqlite file)."""
    for table, cols in CURATED_TABLES.items():
        p = os.path.join(in_dir or CURATED_DIR, table + ".csv")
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
