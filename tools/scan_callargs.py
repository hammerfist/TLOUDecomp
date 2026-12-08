#!/usr/bin/env python3
"""Constant-argument recovery at call sites (structures agent).  Standalone, read-only.

A light forward register tracker (no control-flow merging) that records, for every
direct call / tail call, which of the six integer argument registers hold a
compile-time constant: a string address, a function address, a data address, an
immediate, or the result of the string-id function (sub_0be85e0) applied to a
known string.  Values stored to a stack slot and passed by address
(`mov [rbp-0x70], rax; lea rsi, [rbp-0x70]`) are resolved one level.

Each record carries a 'join' flag: set when a branch target lies between the
earliest argument definition and the call (the value may then come from a
different path); consumers treat such records as lower confidence.

Output: <cache>/callargs.pkl  (list of dicts; consumed by scan_registrations.py).  The cache
directory is outside the repository (struct_common.CACHE); nothing in the repo is written.
Usage:  python tools/scan_callargs.py
"""
from __future__ import annotations

import os
import pickle
import sqlite3
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
from tlou_re.sceelf import SceElf  # noqa: E402

import capstone  # noqa: E402
from capstone import x86 as X  # noqa: E402

SID_FUNC = 0xBE85E0      # StringId intern/hash wrapper: eax = hash(rdi)  (see docs/structures/type-system.md)
ARGS = (X.X86_REG_RDI, X.X86_REG_RSI, X.X86_REG_RDX, X.X86_REG_RCX, X.X86_REG_R8, X.X86_REG_R9)
CALLER_SAVED = (X.X86_REG_RAX, X.X86_REG_RCX, X.X86_REG_RDX, X.X86_REG_RSI, X.X86_REG_RDI,
                X.X86_REG_R8, X.X86_REG_R9, X.X86_REG_R10, X.X86_REG_R11)

_PARENT = {}
def _fam(r64, r32, r16, r8, r8h=None):
    for r in (r64, r32, r16, r8):
        _PARENT[r] = r64
    if r8h:
        _PARENT[r8h] = r64
_fam(X.X86_REG_RAX, X.X86_REG_EAX, X.X86_REG_AX, X.X86_REG_AL, X.X86_REG_AH)
_fam(X.X86_REG_RBX, X.X86_REG_EBX, X.X86_REG_BX, X.X86_REG_BL, X.X86_REG_BH)
_fam(X.X86_REG_RCX, X.X86_REG_ECX, X.X86_REG_CX, X.X86_REG_CL, X.X86_REG_CH)
_fam(X.X86_REG_RDX, X.X86_REG_EDX, X.X86_REG_DX, X.X86_REG_DL, X.X86_REG_DH)
_fam(X.X86_REG_RSI, X.X86_REG_ESI, X.X86_REG_SI, X.X86_REG_SIL)
_fam(X.X86_REG_RDI, X.X86_REG_EDI, X.X86_REG_DI, X.X86_REG_DIL)
_fam(X.X86_REG_RBP, X.X86_REG_EBP, X.X86_REG_BP, X.X86_REG_BPL)
_fam(X.X86_REG_RSP, X.X86_REG_ESP, X.X86_REG_SP, X.X86_REG_SPL)
for i in range(8):
    _fam(X.X86_REG_R8 + i, X.X86_REG_R8D + i, X.X86_REG_R8W + i, X.X86_REG_R8B + i)
_FULL = {X.X86_REG_EAX, X.X86_REG_EBX, X.X86_REG_ECX, X.X86_REG_EDX, X.X86_REG_ESI, X.X86_REG_EDI} | \
        {X.X86_REG_R8D + i for i in range(8)} | set(v for v in _PARENT.values())


def main():
    elf = SceElf(os.path.join(ROOT, "CUSA00552", "eboot.elf"))
    con = sqlite3.connect(os.path.join(ROOT, "db", "tlou.sqlite"))
    regions = {n: (s, e) for n, s, e in con.execute("SELECT name,start,end FROM regions")}
    funcs = {a: sz for a, sz, k in con.execute("SELECT addr,size,kind FROM functions")}
    plain = [a for a, sz, k in con.execute("SELECT addr,size,kind FROM functions WHERE kind IN ('func','nofde') "
                                           "ORDER BY addr")]
    t0, t1 = regions["text"]
    r0, r1 = regions["rodata"]

    def classify(addr, at):
        if t0 <= addr < t1 or regions["plt"][0] <= addr < regions["plt"][1]:
            return ("fptr", addr, at) if addr in funcs else ("code", addr, at)
        if r0 <= addr < r1:
            return ("ro", addr, at)
        return ("addr", addr, at)

    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
    md.detail = True
    out = []
    n_ins = 0
    for fa in plain:
        size = funcs[fa]
        code = elf.read(fa, size)
        if not code:
            continue
        insns = list(md.disasm(code, fa))
        n_ins += len(insns)
        fend = fa + size
        joins = set()
        for ins in insns:
            if X.X86_INS_JAE <= ins.id <= X.X86_INS_JS or ins.id == X.X86_INS_JMP:
                op = ins.operands[0]
                if op.type == X.X86_OP_IMM and fa <= op.imm < fend:
                    joins.add(op.imm)
        joins = sorted(joins)
        regs = {}
        slots = {}

        def crossed(lo, hi):
            for j in joins:
                if lo < j <= hi:
                    return True
            return False

        for ins in insns:
            ops = ins.operands
            iid = ins.id
            is_call = iid == X.X86_INS_CALL
            is_tail = (iid == X.X86_INS_JMP and ops[0].type == X.X86_OP_IMM and not (fa <= ops[0].imm < fend)
                       and ops[0].imm in funcs)
            if is_call or is_tail:
                target = ops[0].imm if ops[0].type == X.X86_OP_IMM else None
                if target is not None:
                    args = []
                    lo = ins.address
                    for r in ARGS:
                        v = regs.get(r)
                        if v and v[0] == "stk":
                            sv = slots.get(v[1])
                            v = ("stk", v[1], v[2], sv)
                            if sv:
                                lo = min(lo, sv[2])
                        if v:
                            lo = min(lo, v[2])
                        args.append(v)
                    if any(a and a[0] in ("ro", "fptr", "sid") or (a and a[0] == "stk" and a[3]) for a in args):
                        out.append(dict(func=fa, at=ins.address, callee=target, tail=is_tail, args=args,
                                        join=crossed(lo, ins.address)))
                    if is_call:
                        ret = None
                        if target == SID_FUNC:
                            a0 = regs.get(X.X86_REG_RDI)
                            if a0 and a0[0] == "ro":
                                ret = ("sid", a0[1], ins.address)
                        for r in CALLER_SAVED:
                            regs.pop(r, None)
                        if ret:
                            regs[X.X86_REG_RAX] = ret
                else:
                    # indirect call: keep it when >=2 string constants are passed (assert/log handlers
                    # receive expression, file and __FUNCTION__ strings)
                    args = [regs.get(r) for r in ARGS]
                    if sum(1 for a in args if a and a[0] == "ro") >= 2:
                        lo = min([a[2] for a in args if a] + [ins.address])
                        out.append(dict(func=fa, at=ins.address, callee=None, tail=False, args=args,
                                        join=crossed(lo, ins.address)))
                    if is_call:
                        for r in CALLER_SAVED:
                            regs.pop(r, None)
                continue
            # --- data movement we understand
            handled = False
            if len(ops) == 2 and ops[0].type == X.X86_OP_REG and ops[0].reg in _FULL:
                dst = _PARENT.get(ops[0].reg)
                src = ops[1]
                if iid == X.X86_INS_LEA and src.type == X.X86_OP_MEM:
                    m = src.mem
                    if m.base == X.X86_REG_RIP and m.index == 0:
                        regs[dst] = classify(ins.address + ins.size + m.disp, ins.address)
                        handled = True
                    elif m.base in (X.X86_REG_RBP, X.X86_REG_RSP) and m.index == 0:
                        regs[dst] = ("stk", (m.base, m.disp), ins.address)
                        handled = True
                elif iid in (X.X86_INS_MOV, X.X86_INS_MOVABS):
                    if src.type == X.X86_OP_IMM:
                        regs[dst] = ("imm", src.imm & 0xFFFFFFFFFFFFFFFF, ins.address)
                        handled = True
                    elif src.type == X.X86_OP_REG and src.reg in _FULL:
                        v = regs.get(_PARENT.get(src.reg))
                        if v:
                            regs[dst] = v
                        else:
                            regs.pop(dst, None)
                        handled = True
                    elif src.type == X.X86_OP_MEM and src.mem.base in (X.X86_REG_RBP, X.X86_REG_RSP) \
                            and src.mem.index == 0:
                        v = slots.get((src.mem.base, src.mem.disp))
                        if v:
                            regs[dst] = v
                        else:
                            regs.pop(dst, None)
                        handled = True
                elif iid == X.X86_INS_XOR and src.type == X.X86_OP_REG and src.reg == ops[0].reg:
                    regs[dst] = ("imm", 0, ins.address)
                    handled = True
            elif len(ops) == 2 and ops[0].type == X.X86_OP_MEM and iid == X.X86_INS_MOV:
                m = ops[0].mem
                if m.base in (X.X86_REG_RBP, X.X86_REG_RSP) and m.index == 0:
                    key = (m.base, m.disp)
                    src = ops[1]
                    if src.type == X.X86_OP_REG and src.reg in _FULL and regs.get(_PARENT.get(src.reg)):
                        slots[key] = regs[_PARENT[src.reg]]
                    elif src.type == X.X86_OP_IMM:
                        slots[key] = ("imm", src.imm & 0xFFFFFFFFFFFFFFFF, ins.address)
                    else:
                        slots.pop(key, None)
                handled = True
            if not handled:
                try:
                    _, wr = ins.regs_access()
                except capstone.CsError:
                    wr = ()
                for r in wr:
                    p = _PARENT.get(r)
                    if p is not None:
                        regs.pop(p, None)
                if iid in (X.X86_INS_PUSH, X.X86_INS_POP):
                    pass
    from struct_common import CACHE
    os.makedirs(CACHE, exist_ok=True)
    with open(os.path.join(CACHE, "callargs.pkl"), "wb") as fh:
        pickle.dump(out, fh)
    print("instructions %d, call sites with constant string/function args: %d" % (n_ins, len(out)))


if __name__ == "__main__":
    main()
