"""PS4 NID resolution by dictionary hashing.

A NID is base64(reverse(sha1(symbol_name + KEY)[:8])) with the '+-' alphabet and
padding stripped.  The hash is one-way, so names are recovered by hashing
candidate names and comparing.  A hit is cryptographically verified evidence
(name_source = 'nid-hash'); a miss tells us nothing.

Candidate sources:
  * tools/data/nid_candidates*.txt   - one symbol name per line ('#' comments)
  * identifier-like strings found in the local ELF images
"""
from __future__ import annotations

import base64
import glob
import hashlib
import os
import re

from . import db as dbm

KEY = bytes.fromhex("518D64A635DED8C1E6B039B1C3E55230")
DATA_DIR = os.path.join(dbm.ROOT, "tools", "data")
_IDENT = re.compile(rb"[A-Za-z_][A-Za-z0-9_]{2,63}")


def nid(name: str) -> str:
    d = hashlib.sha1(name.encode("latin-1") + KEY).digest()
    return base64.b64encode(d[:8][::-1], b"+-").decode().rstrip("=")


def candidates_from_files() -> dict[str, str]:
    out: dict[str, str] = {}
    for p in sorted(glob.glob(os.path.join(DATA_DIR, "nid_candidates*.txt"))):
        src = os.path.basename(p)
        with open(p, encoding="utf-8") as fh:
            for line in fh:
                line = line.split("#", 1)[0].strip()
                if line:
                    out.setdefault(line, src)
    return out


def candidates_from_images() -> dict[str, str]:
    out: dict[str, str] = {}
    game = os.path.join(dbm.ROOT, "CUSA00552")
    for rel in ("eboot.elf", "sce_module/libc.elf", "sce_module/libSceFios2.elf"):
        p = os.path.join(game, rel)
        if not os.path.exists(p):
            continue
        with open(p, "rb") as fh:
            blob = fh.read()
        for m in _IDENT.finditer(blob):
            out.setdefault(m.group().decode("latin-1"), "image-string:" + rel)
    return out


def resolve(con, verbose: bool = True) -> tuple[int, int]:
    wanted = {r[0] for r in con.execute("SELECT nid FROM imports UNION SELECT nid FROM data_imports "
                                        "UNION SELECT nid FROM exports")}
    known = {r[0] for r in con.execute("SELECT nid FROM nid_names")}
    cands = candidates_from_images()
    cands.update(candidates_from_files())   # explicit lists win as the recorded source
    new = 0
    for name, src in cands.items():
        n = nid(name)
        if n in wanted and n not in known:
            con.execute("INSERT INTO nid_names VALUES (?,?,?)", (n, name, src))
            known.add(n)
            new += 1
    con.commit()
    if verbose:
        print("candidates hashed: %d; newly resolved: %d; resolved %d / %d NIDs" %
              (len(cands), new, len(known & wanted), len(wanted)))
    return len(known & wanted), len(wanted)
