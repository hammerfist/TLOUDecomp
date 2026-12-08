#!/usr/bin/env python3
"""Vtable scanner (structures agent).  Standalone, read-only on the image and DB.

Method (Itanium C++ ABI as emitted by orbis-clang, verified on this image):

  _ZTV<class>:   [ offset-to-top (plain qword) ][ typeinfo ptr (plain qword) ][ slot0 ][ slot1 ] ...

  * every slot is either an R_X86_64_RELATIVE pointer to a function start (table
    `relptrs`, target_region 'text') or an R_X86_64_64 against the libc import
    `__cxa_pure_virtual` (NID zr094EQ39Ww, verified by NID hash; table `data_imports`);
  * constructors/destructors reference the *symbol* address (the offset-to-top slot):
        lea reg, [rip + _ZTV];  add reg, 0x10;  mov [this], reg
    so a primary vtable starts at an 8-aligned address A with two non-relocated
    zero qwords at A and A+8 followed by a function slot at A+0x10;
  * secondary vtables (multiple inheritance) follow in the same group with a
    negative offset-to-top and are addressed as _ZTV + k from the same LEA.

Outputs:
  db/curated/vtables.csv                  addr,n_slots,region,n_code_refs,class_name,name_source,confidence,notes
  analysis/structures/vtable_slots.csv    vtable_addr,slot,func_addr     (func_addr 'pure' = __cxa_pure_virtual)

Class names are merged from <cache>/vtable_names.csv when present
(addr,class_name,name_source,confidence,notes) - produced by scan_registrations.py from the
engine's own registration records; this scanner itself never invents a name.  The cache
directory lives outside the repository (see struct_common.CACHE).

Pipeline:  scan_vtables.py -> scan_callargs.py -> scan_registrations.py -> scan_vtables.py (merges names)

Usage: python tools/scan_vtables.py [--no-write]
"""
from __future__ import annotations

import csv
import os
import sqlite3
import struct
import sys
from collections import Counter, defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
from tlou_re.sceelf import SceElf  # noqa: E402

PURE_NID = "zr094EQ39Ww"          # nid("__cxa_pure_virtual")
REF_KINDS = ("lea_relro", "lea_data", "lea_ro", "mem_relro", "mem_data", "mem_ro")


class Image:
    def __init__(self):
        self.elf = SceElf(os.path.join(ROOT, "CUSA00552", "eboot.elf"))
        self.con = sqlite3.connect("file:%s?mode=ro" % os.path.join(ROOT, "db", "tlou.sqlite").replace("\\", "/"),
                                   uri=True)
        c = self.con
        self.regions = {n: (s, e) for n, s, e in c.execute("SELECT name,start,end FROM regions")}
        self.rel = {a: (t, tr) for a, t, tr in c.execute("SELECT addr,target,target_region FROM relptrs")}
        self.funcs = {a: sz for a, sz in c.execute("SELECT addr,size FROM functions")}
        self.pure = {a for (a,) in c.execute("SELECT addr FROM data_imports WHERE nid=?", (PURE_NID,))}
        self.dimp = {a for (a,) in c.execute("SELECT addr FROM data_imports")}
        self.refs = defaultdict(list)
        q = "SELECT dst,src_func,src_addr,kind FROM xrefs WHERE kind IN (%s)" % ",".join("?" * len(REF_KINDS))
        for d, sf, sa, k in c.execute(q, REF_KINDS):
            self.refs[d].append((sf, sa, k))
        self._blobs = {}

    def region_of(self, a):
        for n, (s, e) in self.regions.items():
            if s <= a < e:
                return n
        return "?"

    def q(self, a):
        b = self.elf.read(a, 8)
        return struct.unpack("<Q", b)[0] if len(b) == 8 else 0

    def is_reloc(self, a):
        return a in self.rel or a in self.dimp

    def slot(self, a):
        """function slot value: int func addr, 'pure', or None"""
        if a in self.pure:
            return "pure"
        r = self.rel.get(a)
        if r and r[1] == "text" and r[0] in self.funcs:
            return r[0]
        return None


def scan(img: Image):
    """Return list of vtable dicts."""
    out = []
    for region in ("relro", "data"):
        lo, hi = img.regions[region]
        lo = (lo + 7) & ~7
        a = lo
        while a < hi - 24:
            if (not img.is_reloc(a) and not img.is_reloc(a + 8) and img.q(a) == 0 and img.q(a + 8) == 0
                    and img.slot(a + 16) is not None):
                group = a
                cur = a
                ott = 0
                while True:
                    slots = []
                    p = cur + 16
                    while True:
                        s = img.slot(p)
                        if s is None:
                            break
                        # a code LEA into the middle of a run starts a different object
                        if slots and p != cur + 16 and any(k.startswith("lea") for _, _, k in img.refs.get(p, ())):
                            break
                        slots.append(s)
                        p += 8
                    out.append(dict(addr=cur, group=group, slots=slots, region=region, ott=ott, end=p))
                    # secondary vtable: negative offset-to-top, null typeinfo, function slot
                    v = img.q(p)
                    if (not img.is_reloc(p) and not img.is_reloc(p + 8) and v >= 1 << 63 and img.q(p + 8) == 0
                            and (1 << 64) - v < 0x100000 and img.slot(p + 16) is not None
                            and not any(k.startswith("lea") for _, _, k in img.refs.get(p, ()))):
                        cur = p
                        ott = v - (1 << 64)
                        continue
                    break
                a = p
                continue
            a += 8
    return out


def install_sites(img: Image, vts):
    """For each lea of a vtable-group symbol find the `add reg, imm` / `lea r2,[reg+imm]`
    that forms the actual vptr value.  Returns rows (func, insn, group, imm)."""
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
    md.detail = True
    from capstone import x86 as X
    rows = []
    groups = {v["group"] for v in vts}
    for g in sorted(groups):
        for sf, sa, k in img.refs.get(g, ()):
            if not k.startswith("lea"):
                continue
            fend = sf + img.funcs.get(sf, 0)
            reg = None
            found = []
            pc, count, hops, done = sa, 0, 0, False
            while not done and count <= 40:
                code = img.elf.read(pc, min(200, max(8, fend - pc)))
                nxt = None
                for ins in md.disasm(code, pc):
                    count += 1
                    if reg is None:
                        if ins.id != X.X86_INS_LEA:
                            done = True
                            break
                        reg = ins.operands[0].reg
                        continue
                    if count > 40:
                        done = True
                        break
                    ops = ins.operands
                    if ins.id == X.X86_INS_ADD and len(ops) == 2 and ops[0].type == X.X86_OP_REG and                             ops[0].reg == reg and ops[1].type == X.X86_OP_IMM:
                        found.append(ops[1].imm)
                        done = True
                        break
                    if ins.id == X.X86_INS_LEA and ops[1].type == X.X86_OP_MEM and ops[1].mem.base == reg                             and ops[1].mem.index == 0:
                        found.append(ops[1].mem.disp)
                        if ops[0].reg == reg:
                            done = True
                            break
                        continue
                    if ins.id == X.X86_INS_JMP and ops[0].type == X.X86_OP_IMM and hops < 3                             and sf <= ops[0].imm < fend:
                        nxt = ops[0].imm      # follow direct jumps to a shared tail (factory switch arms)
                        hops += 1
                        break
                    if ins.id in (X.X86_INS_RET, X.X86_INS_JMP, X.X86_INS_CALL):
                        done = True
                        break
                    _, wr = ins.regs_access()
                    if reg in wr:
                        done = True
                        break
                else:
                    done = True
                if nxt is None:
                    done = True
                else:
                    pc = nxt
            if not found:
                rows.append((sf, sa, g, ""))
            for imm in found:
                rows.append((sf, sa, g, imm))
    return rows


def main():
    write = "--no-write" not in sys.argv
    img = Image()
    vts = scan(img)
    by_addr = {v["addr"]: v for v in vts}

    names = {}
    from struct_common import CACHE
    npath = os.path.join(CACHE, "vtable_names.csv")
    if os.path.exists(npath):
        with open(npath, newline="", encoding="utf-8") as fh:
            for r in csv.DictReader(fh):
                names[int(r["addr"], 16)] = r

    inst = install_sites(img, vts)
    add_by_group = defaultdict(Counter)
    for sf, sa, g, imm in inst:
        add_by_group[g][imm] += 1
    # .data is writable: a 0,0,fnptr pattern there is a vtable only if a vptr install is proven
    dropped = [v for v in vts if v["region"] == "data" and not add_by_group.get(v["group"], {}).get(16)]
    vts = [v for v in vts if not (v["region"] == "data" and not add_by_group.get(v["group"], {}).get(16))]
    by_addr = {v["addr"]: v for v in vts}
    inst = [i for i in inst if i[2] in {v["group"] for v in vts}]
    print("dropped %d vtable-shaped candidates in .data without a proven vptr install" % len(dropped))

    # objects with a constant-initialised vptr: relocated slots whose value is vtable+0x10
    static_inst = defaultdict(list)
    for sa, (t, tr) in img.rel.items():
        if tr == "relro" and (t - 16) in by_addr:
            static_inst[t].append(sa)

    rows = []
    for v in vts:
        a = v["addr"]
        nref = 0
        for p in range(a, v["end"], 8):
            nref += len(img.refs.get(p, ()))
        v["n_code_refs"] = nref
        notes = []
        npure = sum(1 for s in v["slots"] if s == "pure")
        if npure:
            notes.append("%d pure-virtual slot(s): abstract" % npure)
        if v["ott"]:
            notes.append("secondary vtable of group 0x%07x, offset-to-top %d" % (v["group"], v["ott"]))
            want = a - v["group"] + 16
            n_sec = add_by_group[v["group"]].get(want, 0)
            v["n_code_refs"] += n_sec
            if n_sec:
                notes.append("%d install site(s) via group+0x%x" % (n_sec, want))
        else:
            adds = add_by_group.get(a)
            if adds:
                if adds.get(16):
                    notes.append("vptr install (lea;add 0x10) seen at %d site(s)" % adds[16])
            if nref == 0:
                notes.append("no code reference (constructor fully inlined/elided or dead)")
        # confidence in the *vtable identification*, not in a name
        if v["ott"] == 0 and add_by_group.get(a, {}).get(16):
            conf = "high"
        elif v["ott"] != 0 and any("install site" in n for n in notes):
            conf = "high"
        elif npure or v["ott"] != 0 or v["n_code_refs"]:
            conf = "medium"
        else:
            conf = "medium" if len(v["slots"]) >= 2 else "low"
        ninst = static_inst.get(a + 16, [])
        if ninst:
            notes.append("%d statically initialised instance(s) in .data/.relro (vptr slot at %s)" % (
                len(ninst), ",".join("0x%x" % x for x in ninst[:3])))
            if conf != "high":
                conf = "medium"
        nm = names.get(a, {})
        if nm.get("notes"):
            notes.append(nm["notes"])
        rows.append(("0x%07x" % a, len(v["slots"]), v["region"], v["n_code_refs"], nm.get("class_name", ""),
                     nm.get("name_source", ""), nm.get("confidence", "") if nm.get("class_name") else conf,
                     "; ".join(notes)))

    # ---- report ---------------------------------------------------------
    prim = [v for v in vts if v["ott"] == 0]
    sec = [v for v in vts if v["ott"] != 0]
    print("vtables: %d  (primary %d, secondary %d)" % (len(vts), len(prim), len(sec)))
    print("  by region:", dict(Counter(v["region"] for v in vts)))
    print("  primary with >=1 code ref: %d ; without: %d" % (sum(1 for v in prim if v["n_code_refs"]),
                                                             sum(1 for v in prim if not v["n_code_refs"])))
    print("  with pure-virtual slots: %d" % sum(1 for v in vts if "pure" in v["slots"]))
    nsl = sum(len(v["slots"]) for v in vts)
    fs = {s for v in vts for s in v["slots"] if s != "pure"}
    print("  total slots: %d ; distinct functions in slots: %d ; pure slots: %d" % (
        nsl, len(fs), sum(1 for v in vts for s in v["slots"] if s == "pure")))
    buckets = [(1, 1), (2, 2), (3, 4), (5, 8), (9, 16), (17, 32), (33, 64), (65, 128), (129, 256), (257, 100000)]
    print("  size distribution (slots: count):")
    for lo, hi in buckets:
        n = sum(1 for v in vts if lo <= len(v["slots"]) <= hi)
        print("    %4d..%-6s %5d" % (lo, hi if hi < 100000 else "", n))
    big = sorted(vts, key=lambda v: -len(v["slots"]))[:10]
    print("  largest:", ", ".join("0x%x(%d)" % (v["addr"], len(v["slots"])) for v in big))
    # RTTI verdict data
    ti = 0
    for region in ("relro", "data"):
        lo, hi = img.regions[region]
        for a in range((lo + 7) & ~7, hi - 24, 8):
            if (not img.is_reloc(a) and img.q(a) == 0 and img.is_reloc(a + 8) and img.slot(a + 8) is None
                    and img.slot(a + 16) is not None
                    and any(k.startswith("lea") for _, _, k in img.refs.get(a, ()))):
                ti += 1
    print("  RTTI: vtable-shaped objects with a relocated typeinfo slot and a code LEA: %d" % ti)
    print("  RTTI: all %d vtables have typeinfo slot == 0" % len(vts))
    print("  install sites: %d (lea of group symbol); add-imm histogram: %s" % (
        len(inst), dict(Counter(i[3] for i in inst).most_common(8))))

    if write:
        os.makedirs(os.path.join(ROOT, "analysis", "structures"), exist_ok=True)
        with open(os.path.join(ROOT, "db", "curated", "vtables.csv"), "w", newline="", encoding="utf-8") as fh:
            w = csv.writer(fh, lineterminator="\n")
            w.writerow(["addr", "n_slots", "region", "n_code_refs", "class_name", "name_source", "confidence", "notes"])
            w.writerows(rows)
        with open(os.path.join(ROOT, "analysis", "structures", "vtable_slots.csv"), "w", newline="",
                  encoding="utf-8") as fh:
            w = csv.writer(fh, lineterminator="\n")
            w.writerow(["vtable_addr", "slot", "func_addr"])
            for v in vts:
                for i, s in enumerate(v["slots"]):
                    w.writerow(["0x%07x" % v["addr"], i, s if s == "pure" else "0x%07x" % s])
        print("wrote db/curated/vtables.csv, analysis/structures/vtable_slots.csv (%d named)" % sum(1 for r in rows if r[4]))


if __name__ == "__main__":
    main()
