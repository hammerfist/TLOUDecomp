"""Lead-side integration of name proposals written by analysis agents.

Agents never bulk-edit the curated tables themselves.  They write
db/curated/name_proposals_<track>.csv (addr,name,name_source,confidence,evidence)
and the lead applies them here after review.  Conflicts are reported, never
silently resolved in favour of the later file.
"""
from __future__ import annotations

import csv
import glob
import os
import re

from . import db as dbm

HEADER = ["addr", "name", "name_source", "confidence", "evidence"]
RANK = {"nid-hash": 6, "sdk-known": 5, "library-match": 5, "rtti": 5, "string-evidence": 4, "inferred": 1}
CONF = {"high": 3, "medium": 2, "low": 1, "": 0}
_NAME = re.compile(r"^[A-Za-z_~$][A-Za-z0-9_:~<>, *&\[\]\-=!+/|^%().?$]*$")


def load(paths=None):
    paths = paths or sorted(glob.glob(os.path.join(dbm.CURATED_DIR, "name_proposals_*.csv")))
    rows, errors = [], []
    for p in paths:
        with open(p, newline="", encoding="utf-8") as fh:
            rd = csv.reader(fh)
            header = next(rd, None)
            if header != HEADER:
                errors.append("%s: header must be %s" % (os.path.basename(p), ",".join(HEADER)))
                continue
            for ln, r in enumerate(rd, 2):
                if not r or not any(r):
                    continue
                if len(r) != 5:
                    errors.append("%s:%d: expected 5 columns" % (os.path.basename(p), ln))
                    continue
                try:
                    addr = int(r[0], 16)
                except ValueError:
                    errors.append("%s:%d: bad address %r" % (os.path.basename(p), ln, r[0]))
                    continue
                rows.append({"addr": addr, "name": r[1].strip(), "name_source": r[2].strip(),
                             "confidence": r[3].strip(), "evidence": r[4].strip(),
                             "file": os.path.basename(p), "line": ln})
    return rows, errors


def apply(con, rows, agent="lead", dry_run=False):
    """Validate and apply proposals.  Returns (applied, skipped, problems)."""
    funcs = {r[0] for r in con.execute("SELECT addr FROM functions")}
    current = {r["addr"]: dict(r) for r in con.execute("SELECT * FROM curation")}
    name_owner = {c["name"]: a for a, c in current.items() if c["name"]}
    best: dict[int, dict] = {}
    problems = []
    for r in rows:
        where = "%s:%d" % (r["file"], r["line"])
        if r["addr"] not in funcs:
            problems.append("%s: %#x is not a function start" % (where, r["addr"]))
            continue
        if r["name_source"] not in RANK:
            problems.append("%s: invalid name_source %r" % (where, r["name_source"]))
            continue
        if r["confidence"] not in ("high", "medium", "low"):
            problems.append("%s: invalid confidence %r" % (where, r["confidence"]))
            continue
        if not r["name"] or not _NAME.match(r["name"]) or not r["evidence"]:
            problems.append("%s: missing/odd name or empty evidence (%r)" % (where, r["name"]))
            continue
        key = (RANK[r["name_source"]], CONF[r["confidence"]])
        prev = best.get(r["addr"])
        if prev is not None and prev["name"] != r["name"]:
            pk = (RANK[prev["name_source"]], CONF[prev["confidence"]])
            problems.append("CONFLICT %#x: %r (%s, %s:%d) vs %r (%s, %s) - kept the stronger evidence" %
                            (r["addr"], prev["name"], prev["name_source"], prev["file"], prev["line"],
                             r["name"], r["name_source"], where))
            if key <= pk:
                continue
        best[r["addr"]] = r
    applied = skipped = 0
    seen_names = dict(name_owner)
    for addr, r in sorted(best.items()):
        cur = current.get(addr)
        if cur and cur["name"]:
            if cur["name"] != r["name"]:
                problems.append("KEPT existing name %r at %#x over proposal %r (%s:%d)" %
                                (cur["name"], addr, r["name"], r["file"], r["line"]))
            skipped += 1
            continue
        if seen_names.get(r["name"], addr) != addr:
            problems.append("DUPLICATE name %r proposed for %#x but already used at %#x (%s:%d)" %
                            (r["name"], addr, seen_names[r["name"]], r["file"], r["line"]))
            skipped += 1
            continue
        seen_names[r["name"]] = addr
        applied += 1
        if dry_run:
            continue
        con.execute("INSERT OR IGNORE INTO curation(addr) VALUES (?)", (addr,))
        status = cur["status"] if cur and cur["status"] != "unanalyzed" else "named"
        note = ((cur["notes"] + " | ") if cur and cur["notes"] else "") + "evidence: " + r["evidence"]
        con.execute("UPDATE curation SET name=?, name_source=?, confidence=CASE WHEN confidence='' THEN ? ELSE confidence END, "
                    "status=?, notes=?, owner=CASE WHEN owner='' THEN ? ELSE owner END, updated_at=? WHERE addr=?",
                    (r["name"], r["name_source"], r["confidence"], status, note[:2000], agent, dbm.now(), addr))
        dbm.log(con, agent, "proposal", addr, "%s <- %s" % (r["name"], r["file"]))
    if not dry_run:
        con.commit()
        dbm.export_curated(con)
    return applied, skipped, problems
