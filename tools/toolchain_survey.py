#!/usr/bin/env python3
"""Code-generation survey of the executable (read-only; evidence for docs/toolchain.md).

Disassembles every FDE-covered function once and records, per function, the
code-generation features that identify the compiler and its settings
(prologue form, VEX vs legacy SSE, ISA extensions, stack protector, red zone,
setcc idioms, jump-table forms, tail calls ...).  Nothing in the project
database or the game directory is modified; results go to a JSON file given
on the command line (default: stdout summary only).

    python tools/toolchain_survey.py [--out survey.json] [--jobs N]

The per-function rows are compact feature dicts keyed by address so that the
figures quoted in docs/toolchain.md can be regenerated and re-queried.
"""
from __future__ import annotations

import argparse
import json
import os
import re
import sqlite3
import sys
from collections import Counter
from multiprocessing import Pool

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from tlou_re.sceelf import SceElf  # noqa: E402

ROOT = os.path.dirname(HERE)
ELF = os.path.join(ROOT, "CUSA00552", "eboot.elf")
DB = os.path.join(ROOT, "db", "tlou.sqlite")

BMI1 = {"andn", "blsr", "blsi", "blsmsk", "bextr", "tzcnt"}
BMI2 = {"pdep", "pext", "bzhi", "mulx", "rorx", "sarx", "shlx", "shrx"}
SETCC = re.compile(r"^set[a-z]+$")
REG8_TO_32 = {"al": "eax", "bl": "ebx", "cl": "ecx", "dl": "edx", "sil": "esi", "dil": "edi",
              "r8b": "r8d", "r9b": "r9d", "r10b": "r10d", "r11b": "r11d", "r12b": "r12d",
              "r13b": "r13d", "r14b": "r14d", "r15b": "r15d", "bpl": "ebp", "spl": "esp"}
LOW8 = set(REG8_TO_32)
CALLEE_SAVED = {"rbx", "r12", "r13", "r14", "r15"}

_elf = None
_md = None
_guard = None


def _init(guard_slots):
    global _elf, _md, _guard
    import capstone
    _elf = SceElf(ELF)
    _md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
    _guard = set(guard_slots)


def _rip_target(addr, size, ops):
    m = re.search(r"\[rip ([+-]) (0x[0-9a-f]+|\d+)\]", ops)
    if not m:
        return None
    d = int(m.group(2), 0)
    return addr + size + (d if m.group(1) == "+" else -d)


def _work(chunk):
    rows = []
    mn_all = Counter()
    for start, size in chunk:
        code = _elf.read(start, size)
        ins = list(_md.disasm_lite(code, start))
        f = Counter()
        n = len(ins)
        f["n"] = n
        # ---- prologue ---------------------------------------------------------
        if code[:4] == b"\x55\x48\x89\xe5":
            f["fp_first"] = 1
        else:
            for i, (a, sz, mn, ops) in enumerate(ins):
                if mn == "push" and ops == "rbp" and i + 1 < n and ins[i + 1][2] == "mov" and ins[i + 1][3] == "rbp, rsp":
                    f["fp_late"] = 1
                    f["fp_late_idx"] = i
                    break
            else:
                f["fp_none"] = 1
        # prologue stack-adjust style (first 12 insns)
        for i, (a, sz, mn, ops) in enumerate(ins[:12]):
            if mn == "push" and ops == "rax":
                f["pro_push_rax"] = 1
            if mn == "sub" and ops.startswith("rsp, "):
                f["pro_sub_rsp"] = 1
                if ops == "rsp, 8":
                    f["pro_sub_rsp8"] = 1
            if mn == "and" and ops.startswith("rsp, "):
                f["pro_and_rsp"] = 1
        has_sub_rsp = has_push_other = False
        neg_rbp = neg_rsp = False
        ncall = 0
        prev = ("", "")
        for i, (a, sz, mn, ops) in enumerate(ins):
            mn_all[mn] += 1
            if "xmm" in ops or "ymm" in ops:
                if mn[0] == "v":
                    f["vex"] += 1
                    if "ymm" in ops:
                        f["ymm"] += 1
                else:
                    f["legacy_sse"] += 1
            elif mn[0] == "v" and mn not in ("verr", "verw"):
                f["vex"] += 1          # vzeroupper etc.
            if mn in BMI1:
                f["bmi1"] += 1
            elif mn in BMI2:
                f["bmi2"] += 1
            elif mn == "lzcnt":
                f["lzcnt"] += 1
            elif mn == "popcnt":
                f["popcnt"] += 1
            elif mn == "movbe":
                f["movbe"] += 1
            elif mn in ("bsf", "bsr"):
                f[mn] += 1
            elif mn == "bswap":
                f["bswap"] += 1
            elif mn.startswith("vfm") or mn.startswith("vfnm"):
                f["fma"] += 1
            elif mn in ("vcvtph2ps", "vcvtps2ph"):
                f["f16c"] += 1
            elif mn.startswith("prefetch"):
                f["prefetch"] += 1
            elif mn in ("ud2",):
                f["ud2"] += 1
            elif mn == "int3":
                f["int3"] += 1
            elif mn.startswith("rep") or mn.startswith("repne"):
                f["rep"] += 1
            elif mn.startswith("cmov"):
                f["cmov"] += 1
            elif mn.startswith("lock"):
                f["lock"] += 1
            elif mn in ("fld", "fstp", "fild", "fistp", "fadd", "fmul", "faddp", "fmulp", "fxch", "fld1", "fldz"):
                f["x87"] += 1
            elif mn in ("shld", "shrd"):
                f["shld"] += 1
            elif mn == "nop":
                f["nop"] += 1
                f["nop_bytes"] += sz
                if sz > f["nop_max"]:
                    f["nop_max"] = sz
            elif mn == "movabs":
                f["movabs"] += 1
            if "fs:" in ops:
                f["fs"] += 1
            # ---- stack use ----------------------------------------------------
            if mn == "sub" and ops.startswith("rsp,"):
                has_sub_rsp = True
            elif mn == "push" and ops != "rbp":
                has_push_other = True
            if "[rbp - " in ops:
                neg_rbp = True
            if "[rsp - " in ops:
                neg_rsp = True
                f["rsp_neg"] += 1
            # ---- calls / jumps ------------------------------------------------
            if mn == "call":
                ncall += 1
                if ops.startswith("qword ptr [r") and "rip" not in ops:
                    f["call_mem"] += 1
                elif not ops.startswith("0x"):
                    f["call_reg"] += 1
                # varargs marker immediately before the call
                p_mn, p_ops = prev
                if p_mn == "xor" and p_ops in ("eax, eax", "al, al"):
                    f["call_after_xor_eax"] += 1
                    if p_ops == "al, al":
                        f["call_after_xor_al"] += 1
                elif p_mn == "mov" and p_ops.startswith("al, ") and p_ops[4:].isdigit():
                    f["call_after_mov_al"] += 1
            elif mn == "jmp":
                if ops.startswith("qword ptr [") and "rip" not in ops:
                    if "*8" in ops:
                        f["jmp_abs_table"] += 1
                    else:
                        f["jmp_mem_tail"] += 1
                elif not ops.startswith("0x") and "ptr" not in ops:
                    f["jmp_reg"] += 1
                    # PIC jump table: movsxd r, [base + idx*4]; add r, base; jmp r
                    w = ins[max(0, i - 4):i]
                    if any(m2 == "movsxd" and "*4]" in o2 for _, _, m2, o2 in w):
                        f["jt_pic32"] += 1
            elif SETCC.match(mn) and ops in LOW8:
                f["setcc_reg"] += 1
                r32 = REG8_TO_32[ops]
                # zero-extension style
                nxt = ins[i + 1] if i + 1 < n else None
                if nxt and nxt[2] == "movzx" and nxt[3].endswith(", " + ops):
                    f["setcc_movzx"] += 1
                w = ins[max(0, i - 4):i]
                if any(m2 == "xor" and o2 == "%s, %s" % (r32, r32) for _, _, m2, o2 in w):
                    f["setcc_xor"] += 1
            # byte loads: partial-register mov vs movzx
            if mn == "mov" and "byte ptr" in ops and ops.split(",")[0] in LOW8:
                f["mov_r8_mem"] += 1
            elif mn == "movzx" and "byte ptr" in ops:
                f["movzx_mem8"] += 1
            # stack protector
            if "rip" in ops and _guard:
                t = _rip_target(a, sz, ops)
                if t in _guard:
                    f["guard_ref"] += 1
            prev = (mn, ops)
        f["ncall"] = ncall
        if neg_rbp and not has_sub_rsp and not has_push_other and f.get("fp_first"):
            f["redzone_rbp"] = 1
        if neg_rsp:
            f["redzone_rsp"] = 1
        last = ins[-1] if ins else None
        if last:
            f["last_" + last[2]] = 1
        rows.append((start, dict(f)))
    return rows, mn_all


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--out")
    ap.add_argument("--jobs", type=int, default=max(1, (os.cpu_count() or 2) - 1))
    args = ap.parse_args()

    con = sqlite3.connect("file:%s?mode=ro" % DB.replace("\\", "/"), uri=True)
    funcs = con.execute("SELECT addr, size FROM functions WHERE kind IN ('func','nofde') ORDER BY addr").fetchall()
    guard = [r[0] for r in con.execute(
        "SELECT d.addr FROM data_imports d WHERE d.nid = 'f7uOxY9mM1U'")]
    chunks = [funcs[i:i + 400] for i in range(0, len(funcs), 400)]
    rows = {}
    mn_all = Counter()
    with Pool(args.jobs, initializer=_init, initargs=(guard,)) as pool:
        for part, mns in pool.imap_unordered(_work, chunks):
            for a, f in part:
                rows[a] = f
            mn_all.update(mns)
    tot = Counter()
    nfunc = Counter()
    for a, f in rows.items():
        for k, v in f.items():
            tot[k] += v
            nfunc[k] += 1 if v else 0
    print("functions surveyed: %d   instructions: %d   guard slots: %s" % (len(rows), tot["n"], [hex(g) for g in guard]))
    print("%-22s %12s %12s" % ("feature", "instances", "functions"))
    for k in sorted(tot):
        print("%-22s %12d %12d" % (k, tot[k], nfunc[k]))
    if args.out:
        with open(args.out, "w") as fh:
            json.dump({"functions": {"%x" % a: f for a, f in sorted(rows.items())},
                       "mnemonics": dict(mn_all.most_common())}, fh)
        print("wrote", args.out)


if __name__ == "__main__":
    main()
