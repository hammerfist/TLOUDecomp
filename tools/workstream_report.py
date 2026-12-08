#!/usr/bin/env python3
"""Regenerate a workstream tracking file from the database.

Usage: python tools/workstream_report.py corelib-cleanup

A workstream is a named set of functions selected by SQL; its Markdown file in
docs/workstreams/ shows the live status of every member.
"""
import os
import sqlite3
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))

WORKSTREAMS = {
    "corelib-cleanup": {
        "title": "corelib cleanup",
        "owner": "recon-mem",
        "intro": ("Leftovers of Phase 3a: corelib functions (TUs 1472-1530) that were not "
                  "reconstructed. Done when every row is `reconstructed` or better, or carries "
                  "a documented reason it cannot be (e.g. compiler-generated code with no "
                  "source form)."),
        # Membership is fixed at creation so finished rows stay visible.
        "members_sql": ("SELECT f.addr FROM functions f LEFT JOIN curation c ON c.addr = f.addr "
                        "WHERE f.tu BETWEEN 1472 AND 1530 AND f.kind != 'plt' "
                        "AND COALESCE(c.status, 'unanalyzed') IN ('unanalyzed', 'named')"),
    },
}


def main():
    key = sys.argv[1] if len(sys.argv) > 1 else "corelib-cleanup"
    ws = WORKSTREAMS[key]
    con = sqlite3.connect(os.path.join(ROOT, "db", "tlou.sqlite"))
    con.row_factory = sqlite3.Row
    path = os.path.join(ROOT, "docs", "workstreams", key + ".md")
    members = []
    if os.path.exists(path):        # keep the original membership list
        for line in open(path, encoding="utf-8"):
            if line.startswith("| `"):
                members.append(int(line.split("`")[1], 16))
    if not members:
        members = [r[0] for r in con.execute(ws["members_sql"])]
    rows = []
    for a in sorted(members):
        r = con.execute(
            "SELECT f.addr, f.size, f.tu, COALESCE(c.status,'unanalyzed') st, "
            "COALESCE(c.verification,'none') vf, COALESCE(c.name,'') nm, "
            "COALESCE(c.notes,'') nt, COALESCE(c.source_file,'') sf "
            "FROM functions f LEFT JOIN curation c ON c.addr = f.addr WHERE f.addr = ?", (a,)).fetchone()
        rows.append(r)
    done = sum(1 for r in rows if r["st"] in ("reconstructed", "equivalent", "matched"))
    out = ["# Workstream: " + ws["title"], "",
           ws["intro"], "",
           "Owner: `%s`. Regenerate: `python tools/workstream_report.py %s`." % (ws["owner"], key), "",
           "**%d / %d done** (%d bytes in total)." % (done, len(rows), sum(r["size"] for r in rows)), "",
           "| addr | size | TU | status | verification | name | note |",
           "|---|---|---|---|---|---|---|"]
    for r in rows:
        note = " ".join(r["nt"].split())[:120].replace("|", "/")
        out.append("| `%07x` | %d | %d | %s | %s | %s | %s |" % (
            r["addr"], r["size"], r["tu"], r["st"], r["vf"], r["nm"].replace("|", "/"), note))
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as fh:
        fh.write("\n".join(out) + "\n")
    print("%s: %d/%d done -> %s" % (key, done, len(rows), os.path.relpath(path, ROOT)))


if __name__ == "__main__":
    main()
