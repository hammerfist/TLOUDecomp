#!/usr/bin/env python3
"""Concurrency test for db.export_curated (db/curated/*.csv).

Runs several exporter processes, a DB writer and a CSV reader (which keeps the CSV open, provoking the
Windows sharing violations seen in parallel agent runs) against a temporary copy of the curated tables,
then checks that every exporter succeeded, the final CSVs parse with the right row counts and match the
database, and no temp files were left behind.  Never touches db/curated/ or db/tlou.sqlite (only reads
the latter, if present).

    python tools/tests/test_export_concurrency.py [--exporters 6] [--rounds 15]
"""
import argparse
import csv
import multiprocessing as mp
import os
import shutil
import sqlite3
import sys
import tempfile
import time
import traceback

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))

from tlou_re import db as dbm  # noqa: E402


def make_db(path: str) -> int:
    """Copy the curated tables of the real DB (read-only) into PATH, or synthesise them."""
    con = sqlite3.connect(path)
    con.execute("PRAGMA journal_mode=WAL")   # as db/tlou.sqlite (switching modes needs exclusive access)
    con.executescript(dbm.CURATED_SCHEMA)
    src = None
    if os.path.exists(dbm.DB_PATH):
        try:
            src = sqlite3.connect("file:%s?mode=ro" % dbm.DB_PATH.replace("\\", "/"), uri=True, timeout=60)
        except sqlite3.Error:
            src = None
    for table, cols in dbm.CURATED_TABLES.items():
        q = "INSERT INTO %s(%s) VALUES (%s)" % (table, ",".join(cols), ",".join("?" * len(cols)))
        if src is not None:
            con.executemany(q, src.execute("SELECT %s FROM %s" % (",".join(cols), table)))
    if src is None or con.execute("SELECT COUNT(*) FROM curation").fetchone()[0] < 1000:
        con.executemany("INSERT OR REPLACE INTO curation(addr, name, notes) VALUES (?,?,?)",
                        [(0x100000 + 16 * i, "", "row %d, with \"quotes\", commas\nand a newline" % i)
                         for i in range(20000)])
    con.commit()
    n = con.execute("SELECT COUNT(*) FROM curation").fetchone()[0]
    con.close()
    if src is not None:
        src.close()
    return n


def exporter(db_path, out_dir, rounds, q):
    try:
        con = dbm.connect(db_path)
        for _ in range(rounds):
            dbm.export_curated(con, out_dir=out_dir)
        q.put(("ok", os.getpid(), ""))
    except BaseException:
        q.put(("fail", os.getpid(), traceback.format_exc()))


def writer(db_path, stop, q):
    """Keep changing curation.notes (row count stays fixed) the way `tlou.py set` does."""
    try:
        con = dbm.connect(db_path)
        i = 0
        while not stop.is_set():
            con.execute("BEGIN IMMEDIATE")
            con.execute("UPDATE curation SET notes = ?, updated_at = ? WHERE addr = "
                        "(SELECT addr FROM curation ORDER BY addr LIMIT 1 OFFSET ?)",
                        ("writer %d" % i, dbm.now(), i % 500))
            con.commit()
            i += 1
            time.sleep(0.005)
        q.put(("ok", os.getpid(), "writer %d updates" % i))
    except BaseException:
        q.put(("fail", os.getpid(), traceback.format_exc()))


def reader(out_dir, stop, q):
    """Hold curation.csv open for a moment, repeatedly (like an editor, git or another tool reading it)."""
    p = os.path.join(out_dir, "curation.csv")
    n = 0
    try:
        while not stop.is_set():
            try:
                with open(p, newline="", encoding="utf-8") as fh:
                    fh.read(4096)
                    time.sleep(0.02)
                n += 1
            except FileNotFoundError:
                pass
            except PermissionError:   # caught mid-replace on Windows; harmless for a reader
                pass
            time.sleep(0.02)
        q.put(("ok", os.getpid(), "reader %d opens" % n))
    except BaseException:
        q.put(("fail", os.getpid(), traceback.format_exc()))


def parse(path):
    with open(path, newline="", encoding="utf-8") as fh:
        return list(csv.reader(fh))


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--exporters", type=int, default=6)
    ap.add_argument("--rounds", type=int, default=15)
    a = ap.parse_args()

    root = tempfile.mkdtemp(prefix="tlou_export_test_%d_" % os.getpid())
    fails = 0
    try:
        db_path = os.path.join(root, "t.sqlite")
        out_dir = os.path.join(root, "curated")
        n_rows = make_db(db_path)
        print("test db: %d curation rows" % n_rows)

        q = mp.Queue()
        stop = mp.Event()
        aux = [mp.Process(target=writer, args=(db_path, stop, q)),
               mp.Process(target=reader, args=(out_dir, stop, q))]
        exp = [mp.Process(target=exporter, args=(db_path, out_dir, a.rounds, q)) for _ in range(a.exporters)]
        t0 = time.time()
        for p in aux + exp:
            p.start()
        for p in exp:
            p.join(300)
        stop.set()
        for p in aux:
            p.join(60)
        dt = time.time() - t0
        results = [q.get(timeout=10) for _ in aux + exp]
        for st, pid, msg in results:
            if st != "ok":
                fails += 1
                print("FAIL pid %d:\n%s" % (pid, msg))
            elif msg:
                print("  %s" % msg)
        print("%d exporters x %d rounds in %.1f s" % (a.exporters, a.rounds, dt))

        con = dbm.connect(db_path)
        for table, cols in dbm.CURATED_TABLES.items():
            rows = parse(os.path.join(out_dir, table + ".csv"))
            want = con.execute("SELECT COUNT(*) FROM %s" % table).fetchone()[0]
            if rows[0] != cols or len(rows) - 1 != want or any(len(r) != len(cols) for r in rows):
                fails += 1
                print("FAIL %s.csv: header %s, %d data rows (want %d)" % (table, rows[0], len(rows) - 1, want))
        # one more export after the writer stopped must reproduce the DB exactly
        before = parse(os.path.join(out_dir, "curation.csv"))
        dbm.export_curated(con, out_dir=out_dir)
        after = parse(os.path.join(out_dir, "curation.csv"))
        cols_cur = dbm.CURATED_TABLES["curation"]
        db_notes = {"0x%07x" % r[0]: r[1] for r in con.execute("SELECT addr, notes FROM curation")}
        if any(db_notes.get(r[0]) != r[cols_cur.index("notes")] for r in after[1:]) or len(after) != len(before):
            fails += 1
            print("FAIL final export does not match the database")
        con.close()
        left = [f for f in os.listdir(out_dir) if f.endswith(".tmp")]
        if left:
            fails += 1
            print("FAIL temp files left behind: %s" % left)
    finally:
        shutil.rmtree(root, ignore_errors=True)
    print("export concurrency test: %d failure(s)" % fails)
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
