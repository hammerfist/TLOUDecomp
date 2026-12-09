#!/usr/bin/env python3
"""Prepare the Ghidra inputs from the project database (read-only on the DB and on CUSA00552/).

Writes, under analysis/ghidra/ (git-ignored):

  eboot_ghidra.elf        converted copy of CUSA00552/eboot.elf that Ghidra's stock ELF loader accepts:
                          * e_type 0xFE10 (ET_SCE_DYNEXEC) -> 2 (ET_EXEC), so addresses stay absolute (base 0)
                          * program headers: LOAD r-x, SCE_RELRO (retyped PT_LOAD r--), LOAD rw- kept;
                            every other header (DYNAMIC, INTERP, TLS, SCE_*, GNU_EH_FRAME) -> PT_NULL, so the
                            loader does not try to parse the SCE dynamic tables (they live in a non-loaded
                            SCE_DYNLIBDATA segment with segment-relative offsets)
                          * data-import slots (R_X86_64_64/GLOB_DAT against an imported function) are filled
                            with the address of that import's PLT stub, so vtable slots such as
                            __cxa_pure_virtual resolve to a named function.  RELATIVE relocations need no
                            patching: the file already holds the relocated values (checked: 72645/72645).
                          Nothing else in the file changes.
  db_export/functions.tsv addr size kind tu label noreturn comment   (every DB function start)
  db_export/pointers.tsv  slot target                               (RELATIVE relocations)
  db_export/strings.tsv   addr                                      (C strings found by the DB build)
  db_export/labels.tsv    addr label comment                        (GOT / data-import slots)
  db_export/meta.tsv      key value

Run: python tools/ghidra/prepare.py   (seconds; safe while other agents work)
"""
from __future__ import annotations

import os
import re
import sqlite3
import struct
import sys
import time

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
DB = os.path.join(ROOT, "db", "tlou.sqlite")
ELF = os.path.join(ROOT, "CUSA00552", "eboot.elf")
OUT = os.path.join(ROOT, "analysis", "ghidra")
EXP = os.path.join(OUT, "db_export")

PT_NULL, PT_LOAD = 0, 1
PT_SCE_RELRO = 0x61000010

# Imports known not to return (C/C++ runtime); internal noreturn functions are found by the
# `call X; ud2` pattern (the PS4 target emits ud2 after every call to a noreturn function).
NORETURN_IMPORTS = {"exit", "_exit", "abort", "__stack_chk_fail", "scePthreadExit", "pthread_exit",
                    "__cxa_pure_virtual", "_ZSt11_Xbad_allocv", "_ZSt14_Xlength_errorPKc",
                    "_ZSt14_Xout_of_rangePKc", "_ZSt16_Xoverflow_errorPKc", "_ZSt18_Xinvalid_argumentPKc",
                    "_ZSt10_Rng_abortPKc", "__assert", "__assert_fail", "sceKernelDebugRaiseException"}


def sanitize(name: str) -> str:
    s = re.sub(r"[^A-Za-z0-9_]", "_", name)
    if not s or s[0].isdigit():
        s = "_" + s
    return s[:200]


def clean(s: str) -> str:
    return (s or "").replace("\t", " ").replace("\r", " ").replace("\n", " | ")


def main() -> int:
    t0 = time.time()
    os.makedirs(EXP, exist_ok=True)
    con = sqlite3.connect("file:%s?mode=ro" % DB.replace("\\", "/"), uri=True, timeout=60)
    con.row_factory = sqlite3.Row
    img = bytearray(open(ELF, "rb").read())

    # ---- ELF conversion -------------------------------------------------------------------
    (e_type,) = struct.unpack_from("<H", img, 16)
    if e_type != 0xFE10:
        sys.exit("unexpected e_type %#x" % e_type)
    phoff, = struct.unpack_from("<Q", img, 32)
    phentsize, phnum = struct.unpack_from("<HH", img, 54)
    struct.pack_into("<H", img, 16, 2)  # ET_EXEC
    segs = []
    for i in range(phnum):
        o = phoff + i * phentsize
        p_type, p_flags, p_offset, p_vaddr, p_paddr, p_filesz, p_memsz, p_align = struct.unpack_from("<IIQQQQQQ", img, o)
        if p_type == PT_LOAD or p_type == PT_SCE_RELRO:
            # SCE_RELRO is mapped like a LOAD; alignment 0x4000 matches its vaddr/offset.
            struct.pack_into("<IIQQQQQQ", img, o, PT_LOAD, p_flags, p_offset, p_vaddr, p_vaddr, p_filesz, p_memsz,
                             p_align)
            segs.append((p_offset, p_vaddr, p_filesz))
        else:
            struct.pack_into("<IIQQQQQQ", img, o, PT_NULL, 0, 0, 0, 0, 0, 0, 0)

    def foff(a):
        for o, v, s in segs:
            if v <= a < v + s:
                return o + a - v
        return None

    # import names
    imp = {}  # plt -> (label, comment, nid)
    nid_plt = {}
    labels = []
    for r in con.execute("SELECT i.plt_addr, i.got_addr, i.nid, i.library, n.name FROM imports i "
                         "LEFT JOIN nid_names n ON n.nid = i.nid"):
        nm = r["name"] or "nid_" + r["nid"]
        imp[r["plt_addr"]] = (sanitize(nm), "import %s::%s (NID %s)" % (r["library"], nm, r["nid"]), nm)
        nid_plt[r["nid"]] = r["plt_addr"]
        labels.append((r["got_addr"], "__got_" + sanitize(nm), "GOT slot of %s::%s" % (r["library"], nm)))
    patched = 0
    for r in con.execute("SELECT d.addr, d.nid, d.library, d.sym_type, d.addend, n.name FROM data_imports d "
                         "LEFT JOIN nid_names n ON n.nid = d.nid"):
        nm = r["name"] or "nid_" + r["nid"]
        labels.append((r["addr"], "__imp_" + sanitize(nm),
                       "data import %s::%s (NID %s, addend %s)" % (r["library"], nm, r["nid"], r["addend"])))
        plt = nid_plt.get(r["nid"])
        o = foff(r["addr"])
        if plt is not None and o is not None and not r["addend"]:
            struct.pack_into("<Q", img, o, plt)
            patched += 1
    # project-convention placeholder labels for referenced globals (g_XXXXXXX), so the decompiler prints
    # g_1aa4910 instead of iRam0000000001aa4910 / DAT_01aa4910.  Never real names.
    taken = {a for a, _, _ in labels}
    for (t,) in con.execute("SELECT DISTINCT dst FROM xrefs WHERE kind IN "
                            "('lea_bss','mem_bss','lea_data','mem_data','lea_relro','mem_relro')"):
        if t not in taken:
            labels.append((t, "g_%07x" % t, ""))
            taken.add(t)
    dst = os.path.join(OUT, "eboot_ghidra.elf")
    tmp = "%s.%d.tmp" % (dst, os.getpid())
    with open(tmp, "wb") as fh:
        fh.write(img)
    os.replace(tmp, dst)

    # ---- noreturn detection ------------------------------------------------------------------
    noret = {plt for plt, v in imp.items() if v[2] in NORETURN_IMPORTS}
    funcs = con.execute("SELECT addr FROM functions").fetchall()
    fset = {r[0] for r in funcs}
    for r in con.execute("SELECT src_addr, dst FROM xrefs WHERE kind = 'call'"):
        o = foff(r["src_addr"])
        if o is not None and img[o] == 0xE8 and img[o + 5:o + 7] == b"\x0f\x0b" and r["dst"] in fset:
            noret.add(r["dst"])

    # ---- functions ---------------------------------------------------------------------------
    cur = {r["addr"]: r for r in con.execute("SELECT addr, name, name_source FROM curation WHERE name != ''")}
    n = 0
    with open(os.path.join(EXP, "functions.tsv"), "w", encoding="utf-8", newline="\n") as fh:
        for r in con.execute("SELECT addr, size, kind, tu FROM functions ORDER BY addr"):
            a = r["addr"]
            comment = []
            if a in cur:
                label = sanitize(cur[a]["name"])
                comment.append("db name: %s [%s]" % (cur[a]["name"], cur[a]["name_source"] or "?"))
            elif a in imp:
                label = imp[a][0]
            else:
                label = "sub_%07x" % a
            if a in imp:
                comment.append(imp[a][1])
            fh.write("%x\t%d\t%s\t%s\t%s\t%d\t%s\n" % (a, r["size"], r["kind"], "" if r["tu"] is None else r["tu"],
                                                    label, 1 if a in noret else 0, clean("; ".join(comment))))
            n += 1
    with open(os.path.join(EXP, "pointers.tsv"), "w", encoding="utf-8", newline="\n") as fh:
        for r in con.execute("SELECT addr, target FROM relptrs ORDER BY addr"):
            fh.write("%x\t%x\n" % (r[0], r[1]))
    # strings: the DB's C strings, plus empty strings "" (a NUL directly after another string's NUL that
    # code takes the address of with lea and never loads from; e.g. the 4th assert-handler argument)
    strs = {r[0] for r in con.execute("SELECT addr FROM strings")}
    loaded = {r[0] for r in con.execute("SELECT DISTINCT dst FROM xrefs WHERE kind = 'mem_ro'")}
    n_empty = 0
    for (t,) in con.execute("SELECT DISTINCT dst FROM xrefs WHERE kind = 'lea_ro'"):
        o = foff(t)
        if t in strs or t in loaded or o is None:
            continue
        if img[o] == 0 and img[o - 1] == 0 and (t - 1 in strs or any(t - 1 - k in strs for k in range(1, 256))):
            strs.add(t)
            n_empty += 1
    with open(os.path.join(EXP, "strings.tsv"), "w", encoding="utf-8", newline="\n") as fh:
        for a in sorted(strs):
            fh.write("%x\n" % a)
    with open(os.path.join(EXP, "labels.tsv"), "w", encoding="utf-8", newline="\n") as fh:
        for a, l, c in sorted(labels):
            fh.write("%x\t%s\t%s\n" % (a, l, clean(c)))
    with open(os.path.join(EXP, "meta.tsv"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write("exported_at\t%s\nfunctions\t%d\ncurated_names\t%d\nnoreturn\t%d\ndata_import_slots_patched\t%d\n"
                 "empty_strings\t%d\nlabels\t%d\n"
                 % (time.strftime("%Y-%m-%dT%H:%M:%S"), n, len(cur), len(noret), patched, n_empty, len(labels)))
    print("wrote %s and db_export/ (%d functions, %d curated names, %d noreturn, %d data-import slots) in %.1fs"
          % (os.path.relpath(dst, ROOT), n, len(cur), len(noret), patched, time.time() - t0))
    return 0


if __name__ == "__main__":
    sys.exit(main())
