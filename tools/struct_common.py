#!/usr/bin/env python3
"""Shared helpers for the structures-agent scanners (scan_vtables / scan_callargs /
scan_registrations / scan_hierarchy).  Read-only on the image and on the database.

Intermediate caches are kept OUTSIDE the repository (system temp dir, override with
the TLOU_STRUCT_CACHE environment variable) so that the scanners only ever write
their documented output files.
"""
from __future__ import annotations

import csv
import os
import sqlite3
import struct
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
from tlou_re.sceelf import SceElf  # noqa: E402

import capstone  # noqa: E402
from capstone import x86 as X  # noqa: E402

CACHE = os.environ.get("TLOU_STRUCT_CACHE") or os.path.join(tempfile.gettempdir(), "tlou_struct_cache")

# ---- facts verified on the image (see docs/structures/type-system.md) ------------
PURE_NID = "zr094EQ39Ww"       # nid("__cxa_pure_virtual"), NID-hash verified
SID_FUNC = 0xBE85E0            # u32 StringId(const char*, bool)  -> CRC-32/MPEG-2-style hash, init 0
SID_HASH_IMPL = 0xC687B0       # the hash loop (table at 0x1196bf0)
SID_TABLE = 0x1196BF0
ALLOC_NEW = 0xC81010           # operator-new-like wrapper: alloc(size, align 16, "UNKNOWN")
ALLOC_DELETE = 0xC81050        # operator-delete-like wrapper (called from deleting destructors)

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
for _i in range(8):
    _fam(X.X86_REG_R8 + _i, X.X86_REG_R8D + _i, X.X86_REG_R8W + _i, X.X86_REG_R8B + _i)
PARENT = _PARENT
FULL = {X.X86_REG_EAX, X.X86_REG_EBX, X.X86_REG_ECX, X.X86_REG_EDX, X.X86_REG_ESI, X.X86_REG_EDI} | \
       {X.X86_REG_R8D + i for i in range(8)} | set(_PARENT.values())
CALLER_SAVED = (X.X86_REG_RAX, X.X86_REG_RCX, X.X86_REG_RDX, X.X86_REG_RSI, X.X86_REG_RDI,
                X.X86_REG_R8, X.X86_REG_R9, X.X86_REG_R10, X.X86_REG_R11)
ARGS = (X.X86_REG_RDI, X.X86_REG_RSI, X.X86_REG_RDX, X.X86_REG_RCX, X.X86_REG_R8, X.X86_REG_R9)


class Image:
    def __init__(self):
        self.elf = SceElf(os.path.join(ROOT, "CUSA00552", "eboot.elf"))
        dbp = os.path.join(ROOT, "db", "tlou.sqlite").replace("\\", "/")
        self.con = sqlite3.connect("file:%s?mode=ro" % dbp, uri=True)
        c = self.con
        self.regions = {n: (s, e) for n, s, e in c.execute("SELECT name,start,end FROM regions")}
        self.funcs = {a: sz for a, sz in c.execute("SELECT addr,size FROM functions")}
        self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
        self.md.detail = True
        self._vt = None
        self._insn_cache = {}

    def region_of(self, a):
        for n, (s, e) in self.regions.items():
            if s <= a < e:
                return n
        return "?"

    def q(self, a):
        b = self.elf.read(a, 8)
        return struct.unpack("<Q", b)[0] if len(b) == 8 else 0

    def cstr(self, a, maxlen=256):
        return self.elf.cstr(a, maxlen).decode("latin-1")

    def is_text(self, a):
        return self.regions["text"][0] <= a < self.regions["plt"][1]

    def is_ro(self, a):
        return self.regions["rodata"][0] <= a < self.regions["rodata"][1]

    def insns(self, fa):
        r = self._insn_cache.get(fa)
        if r is None:
            code = self.elf.read(fa, self.funcs.get(fa, 0))
            r = list(self.md.disasm(code, fa)) if code else []
            if len(self._insn_cache) > 4000:
                self._insn_cache.clear()
            self._insn_cache[fa] = r
        return r

    # vtables as found by scan_vtables.py: {vtable_addr: [slots]}, group map
    def vtables(self):
        if self._vt is None:
            vt = {}
            p = os.path.join(ROOT, "analysis", "structures", "vtable_slots.csv")
            with open(p, newline="") as fh:
                for r in csv.DictReader(fh):
                    a = int(r["vtable_addr"], 16)
                    vt.setdefault(a, []).append(r["func_addr"] if r["func_addr"] == "pure"
                                                else int(r["func_addr"], 16))
            self._vt = vt
        return self._vt


def sid_table(img):
    return struct.unpack("<256I", img.elf.read(SID_TABLE, 1024))


def make_sid(img):
    t = sid_table(img)

    def sid(s, h=0):
        if isinstance(s, str):
            s = s.encode("latin-1")
        for c in s:
            h = ((h << 8) & 0xFFFFFFFF) ^ t[(h >> 24) ^ c]
        return h
    return sid


# -------------------------------------------------------------------------------
# Symbolic walk of one function.
#   value := (kind, a, off)
#     ('this',0,off)  entry rdi + off          ('arg1',0,off) entry rsi + off
#     ('ret',call_addr,off) result of a call   ('stk',0,disp) address of a stack slot (rbp/rsp based)
#     ('abs',addr,0)  image address            ('imm',v,0)
#     ('vt',addr,0)   address value == vtable 'addr' + 0x10 (points at slot 0 of vtable `addr`)
#     ('sid',straddr,0) StringId of a known string
# Linear (no CFG merge); good for constructors, factories and static initialisers.
# -------------------------------------------------------------------------------
class Facts:
    __slots__ = ("func", "vstores", "calls", "abs_stores", "stores", "ret_val")

    def __init__(self, func):
        self.func = func
        self.vstores = []      # (insn_addr, base_value, disp_total, vtable_addr)
        self.calls = []        # (insn_addr, callee|None, [6 arg values], is_tail)
        self.abs_stores = {}   # abs addr -> (value, size, insn_addr)
        self.stores = []       # (insn_addr, base_value, disp_total, size, value|None)  (this/arg1/ret bases)
        self.ret_val = None


def analyze(img: Image, fa: int, vt_groups) -> Facts:
    """vt_groups: {group_symbol_addr: {offset_of_vtable_start_within_group,...}} -> identify vtable values."""
    f = Facts(fa)
    insns = img.insns(fa)
    if not insns:
        return f
    fend = fa + img.funcs[fa]
    regs = {X.X86_REG_RDI: ("this", 0, 0), X.X86_REG_RSI: ("arg1", 0, 0)}
    slots = {}

    def add_off(v, d, at):
        k, a, off = v
        if k in ("this", "arg1", "ret"):
            return (k, a, off + d)
        if k == "stk":
            return (k, a, off + d)
        if k == "abs":
            if a in vt_groups and (d - 16) in vt_groups[a]:
                return ("vt", a + d - 16, 0)
            return ("abs", a + d, 0)
        if k == "vtg":      # raw group symbol, pending add
            if (off + d - 16) in vt_groups.get(a, ()):
                return ("vt", a + off + d - 16, 0)
            return ("vtg", a, off + d)
        if k == "vt":       # vt + extra -> secondary vtable in the same group?
            return ("vtg2", a, d)
        return None

    def memaddr(m, ins):
        """absolute address or (base_value, disp) for a memory operand"""
        if m.index != 0:
            return None
        if m.base == X.X86_REG_RIP:
            return ("abs", ins.address + ins.size + m.disp, 0)
        b = PARENT.get(m.base)
        if b in (X.X86_REG_RBP, X.X86_REG_RSP):
            return ("stk", b, m.disp)
        v = regs.get(b)
        if not v:
            return None
        k, a, off = v
        if k == "abs":
            return ("abs", a + m.disp, 0)
        if k == "vtg":
            return ("abs", a + off + m.disp, 0)
        if k in ("this", "arg1", "ret"):
            return (k, a, off + m.disp)
        if k == "stk":
            return ("stk", a, off + m.disp)
        return None

    for ins in insns:
        ops = ins.operands
        iid = ins.id
        if iid == X.X86_INS_CALL or (iid == X.X86_INS_JMP and ops[0].type == X.X86_OP_IMM
                                     and not (fa <= ops[0].imm < fend)):
            target = ops[0].imm if ops[0].type == X.X86_OP_IMM else None
            args = []
            for r in ARGS:
                v = regs.get(r)
                if v and v[0] == "stk":
                    v = ("stk", v[1], v[2], slots.get((v[1], v[2])))
                args.append(v)
            f.calls.append((ins.address, target, args, iid != X.X86_INS_CALL))
            if iid == X.X86_INS_CALL:
                a0 = regs.get(X.X86_REG_RDI)
                for r in CALLER_SAVED:
                    regs.pop(r, None)
                if target == SID_FUNC and a0 and a0[0] == "abs" and img.is_ro(a0[1]):
                    regs[X.X86_REG_RAX] = ("sid", a0[1], 0)
                else:
                    regs[X.X86_REG_RAX] = ("ret", ins.address, 0)
            continue
        if iid == X.X86_INS_RET:
            f.ret_val = regs.get(X.X86_REG_RAX, f.ret_val)
            continue
        handled = False
        if len(ops) == 2 and ops[0].type == X.X86_OP_REG and ops[0].reg in FULL:
            dst = PARENT[ops[0].reg]
            src = ops[1]
            if iid == X.X86_INS_LEA and src.type == X.X86_OP_MEM:
                m = src.mem
                if m.base == X.X86_REG_RIP and m.index == 0:
                    a = ins.address + ins.size + m.disp
                    regs[dst] = ("vtg", a, 0) if a in vt_groups else ("abs", a, 0)
                    handled = True
                elif m.index == 0:
                    b = PARENT.get(m.base)
                    if b in (X.X86_REG_RBP, X.X86_REG_RSP):
                        regs[dst] = ("stk", b, m.disp)
                        handled = True
                    elif regs.get(b):
                        nv = add_off(regs[b], m.disp, ins.address)
                        if nv:
                            regs[dst] = nv
                        else:
                            regs.pop(dst, None)
                        handled = True
            elif iid == X.X86_INS_ADD and src.type == X.X86_OP_IMM and regs.get(dst):
                nv = add_off(regs[dst], src.imm, ins.address)
                if nv:
                    regs[dst] = nv
                else:
                    regs.pop(dst, None)
                handled = True
            elif iid == X.X86_INS_SUB and src.type == X.X86_OP_IMM and regs.get(dst):
                nv = add_off(regs[dst], -src.imm, ins.address)   # `sub rcx,-0x80` idiom
                if nv:
                    regs[dst] = nv
                else:
                    regs.pop(dst, None)
                handled = True
            elif iid in (X.X86_INS_MOV, X.X86_INS_MOVABS):
                if src.type == X.X86_OP_IMM:
                    regs[dst] = ("imm", src.imm & 0xFFFFFFFFFFFFFFFF, 0)
                    handled = True
                elif src.type == X.X86_OP_REG and src.reg in FULL:
                    v = regs.get(PARENT[src.reg])
                    if v:
                        regs[dst] = v
                    else:
                        regs.pop(dst, None)
                    handled = True
                elif src.type == X.X86_OP_MEM:
                    ma = memaddr(src.mem, ins)
                    v = None
                    if ma and ma[0] == "stk":
                        v = slots.get((ma[1], ma[2]))
                    if v:
                        regs[dst] = v
                    else:
                        regs.pop(dst, None)
                    handled = True
            elif iid == X.X86_INS_XOR and src.type == X.X86_OP_REG and src.reg == ops[0].reg:
                regs[dst] = ("imm", 0, 0)
                handled = True
        elif len(ops) == 2 and ops[0].type == X.X86_OP_MEM and iid == X.X86_INS_MOV:
            ma = memaddr(ops[0].mem, ins)
            src = ops[1]
            val = None
            if src.type == X.X86_OP_REG and src.reg in FULL:
                val = regs.get(PARENT[src.reg])
            elif src.type == X.X86_OP_REG:
                val = None
            elif src.type == X.X86_OP_IMM:
                val = ("imm", src.imm & 0xFFFFFFFFFFFFFFFF, 0)
            if ma:
                size = ops[0].size
                if ma[0] == "stk":
                    key = (ma[1], ma[2])
                    if val:
                        slots[key] = val
                    else:
                        slots.pop(key, None)
                    if val and val[0] == "vt":
                        f.vstores.append((ins.address, ("stk", ma[1], 0), ma[2], val[1]))
                elif ma[0] == "abs":
                    f.abs_stores[ma[1]] = (val, size, ins.address)
                    if val and val[0] == "vt":
                        f.vstores.append((ins.address, ("abs", ma[1], 0), 0, val[1]))
                else:
                    base = (ma[0], ma[1], 0)
                    if val and val[0] == "vt":
                        f.vstores.append((ins.address, base, ma[2], val[1]))
                    f.stores.append((ins.address, base, ma[2], size, val))
            handled = True
        if not handled:
            if len(ops) >= 1 and ops[0].type == X.X86_OP_MEM:
                # non-mov store (vmovups, mov byte, and so on): record field touch for layout recovery
                ma = memaddr(ops[0].mem, ins)
                if ma and ma[0] in ("this", "arg1", "ret"):
                    f.stores.append((ins.address, (ma[0], ma[1], 0), ma[2], ops[0].size, None))
                elif ma and ma[0] == "abs" and len(ops) == 2 and ops[1].type == X.X86_OP_IMM:
                    f.abs_stores[ma[1]] = (("imm", ops[1].imm & 0xFFFFFFFFFFFFFFFF, 0), ops[0].size, ins.address)
                elif ma and ma[0] == "stk":
                    slots.pop((ma[1], ma[2]), None)
            try:
                _, wr = ins.regs_access()
            except capstone.CsError:
                wr = ()
            for r in wr:
                p = PARENT.get(r)
                if p is not None:
                    regs.pop(p, None)
    return f


def load_vt_groups():
    """{group_symbol_addr: set(offsets of member vtables)} from db/curated/vtables.csv"""
    groups = {}
    with open(os.path.join(ROOT, "db", "curated", "vtables.csv"), newline="", encoding="utf-8") as fh:
        for r in csv.DictReader(fh):
            a = int(r["addr"], 16)
            g = a
            n = r["notes"]
            i = n.find("secondary vtable of group 0x")
            if i >= 0:
                g = int(n[i + 28:i + 35], 16)
            groups.setdefault(g, set()).add(a - g)
    return groups
