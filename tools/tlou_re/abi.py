"""Static calling-convention evidence from machine code (`tlou.py abi`).

For one function the analysis disassembles its byte range, builds a control-flow
graph and runs a conservative forward dataflow over the System V AMD64 argument
and return registers.  Every tracked register carries a set of *tags* describing
where its current value may come from:

    E        still the value the register had on function entry
    C@addr   left behind by the call at addr (return value or clobber)
    W@addr   written by the instruction at addr and not read since
    R@addr   written by the instruction at addr and read at least once since
    P@addr   loaded by a `pop` (stack adjustment idiom)

What is derived from the tags

* argument evidence - a register that is *read* while it may still hold `E` was
  read before being written on some path from entry.  Arguments are assigned to
  rdi, rsi, rdx, rcx, r8, r9 / xmm0-7 strictly in order, so the highest such
  register gives a LOWER BOUND on the number of INTEGER / SSE class argument
  eightbytes.  It is a bound on eightbytes, not on C parameters: a 16-byte struct
  passed by value uses two registers, `this` and a hidden struct-return pointer
  use one each, and unused parameters leave no trace at all.
* return evidence - at every `ret`, `W` on rax/xmm0 means the last write is dead
  unless it is the return value (strong hint of a non-void function); `E` on rax
  means a path reaches `ret` without ever writing rax (strong hint of `void`, or
  of a value returned only in xmm0); `C` means the function returns whatever its
  last callee returned, or nothing.  All of this is suggestive only.
* variadic call sites - rax is caller-saved, so a `W` value of rax reaching a
  call is dead unless it is the vector-register count in `al` that the ABI
  requires for calls to variadic (or unprototyped) functions.
* variadic callee - `test al, al` on the entry value of rax is the va_start
  register save area prologue; register reads in such a function are spills, so
  the argument lower bounds are reported but flagged as unreliable.

False positives that are handled

* `push reg` is a save (or, for `push rax`, a stack alignment), never an argument read.
* zeroing / dependency-breaking idioms (`xor r,r`, `sub r,r`, `sbb r,r`,
  `pxor/xorps/xorpd x,x`, `vxorps x,y,y`, `pcmpeq x,x`) write without reading.
* scalar SSE/AVX merges (`movss x,y`, `cvtsi2ss`, `vcvtsi2ss x,x,r` ...) do not
  count as a read of the destination's old value.
* `test`/`cmp`/`bt` read their operands and write only flags.
* multi-byte `nop [rax+rax]` reads nothing.
* reads after a call see `C`, not `E`: a callee's result in rax/rdx/xmm0 is never
  mistaken for an argument.

Limits (also see docs/verification.md)

* Path-insensitive: a read that is only reachable on an infeasible path still counts.
* Indirect jumps: PIC jump tables (`lea r,[rip+T]; movsxd; add; jmp r`) are decoded
  from the image; when that fails, blocks with no other predecessor are assumed to be
  the targets (flagged in the output).  Edges that are missed can only hide evidence.
* Indirect calls and calls to imports are opaque: argument registers that still hold
  their entry value at a call are listed as "possibly forwarded" but not counted.
  Direct calls to analysed functions are followed `--depth` levels deep.
* Arguments passed on the stack are only seen through `[rbp+0x10...]` accesses in
  functions that keep a frame pointer.
* Partial-register writes (al, di ...) are treated as full writes; this can hide a
  read (the bound stays valid) but never invents one.
* Hand-written assembly (kind `nofde`) need not follow the ABI at all.
"""
from __future__ import annotations

import re
import struct
import sys
from dataclasses import dataclass, field

INT_ARGS = ("rdi", "rsi", "rdx", "rcx", "r8", "r9")
SSE_ARGS = tuple("xmm%d" % i for i in range(8))
CALLEE_SAVED = ("rbx", "rbp", "r12", "r13", "r14", "r15")
CALLER_SAVED = ("rax", "rcx", "rdx", "rsi", "rdi", "r8", "r9", "r10", "r11") + tuple("xmm%d" % i for i in range(16))
TRACKED = INT_ARGS + SSE_ARGS + ("rax", "r10")
_TRACKED_SET = frozenset(TRACKED)
_CLOBBER = tuple(r for r in CALLER_SAVED if r in _TRACKED_SET)

_E = ("E", 0)
_ENTRY = frozenset([_E])


def _build_regmap():
    m = {}
    legacy = {"rax": ("eax", "ax", "al", "ah"), "rbx": ("ebx", "bx", "bl", "bh"), "rcx": ("ecx", "cx", "cl", "ch"),
              "rdx": ("edx", "dx", "dl", "dh"), "rsi": ("esi", "si", "sil", None), "rdi": ("edi", "di", "dil", None),
              "rbp": ("ebp", "bp", "bpl", None), "rsp": ("esp", "sp", "spl", None)}
    for full, (e, w, lo, hi) in legacy.items():
        m[full] = (full, 64)
        m[e] = (full, 32)
        m[w] = (full, 16)
        m[lo] = (full, 8)
        if hi:
            m[hi] = (full, 8)
    for i in range(8, 16):
        full = "r%d" % i
        m[full] = (full, 64)
        m[full + "d"] = (full, 32)
        m[full + "w"] = (full, 16)
        m[full + "b"] = (full, 8)
    for i in range(32):
        m["xmm%d" % i] = ("xmm%d" % i, 128)
        m["ymm%d" % i] = ("xmm%d" % i, 256)
        m["zmm%d" % i] = ("xmm%d" % i, 512)
    return m


REGMAP = _build_regmap()

_ZERO2 = frozenset("xor sub sbb pxor xorps xorpd pcmpeqb pcmpeqw pcmpeqd pcmpeqq psubb psubw psubd psubq "
                   "pandn andnps andnpd".split())
_ZERO3 = frozenset("vxorps vxorpd vpxor vpcmpeqb vpcmpeqw vpcmpeqd vpcmpeqq vpsubb vpsubw vpsubd vpsubq".split())
# Scalar operations whose destination keeps its upper bits: capstone reports the
# destination as read, which is a false dependency, not a use of the old value.
_MERGE2 = frozenset("movss movsd cvtsi2ss cvtsi2sd cvtss2sd cvtsd2ss sqrtss sqrtsd rsqrtss rcpss roundss roundsd".split())
_MERGE3 = frozenset("v" + m for m in _MERGE2)
_NO_WRITE = frozenset("test cmp bt comiss comisd ucomiss ucomisd vcomiss vcomisd vucomiss vucomisd ptest vptest".split())
_JCC = frozenset("jo jno jb jae je jne jbe ja js jns jp jnp jl jge jle jg jrcxz jecxz loop loope loopne".split())
_TRAPS = frozenset(("ud2", "int3", "hlt", "ud0", "ud1"))


@dataclass
class Insn:
    addr: int
    size: int
    mnem: str
    ops: str
    reads: tuple = ()        # (reg, bits, kind)   kind: val | deref | addr
    writes: tuple = ()       # (reg, bits)
    flow: str = ""           # call | ret | jmp | jcc | trap | ""
    target: int | None = None        # direct branch/call target
    mem_target: int | None = None    # rip-relative slot for `call/jmp [rip+x]`
    push: str | None = None
    pop: str | None = None
    const: int | None = None         # constant written to rax, if known
    stack_arg: int | None = None     # disp of a [rbp+disp>=0x10] operand
    is_lea_rip: tuple | None = None  # (dest reg, target) for lea r, [rip+x]


@dataclass
class Evidence:
    addr: int
    size: int
    n_insn: int = 0
    n_blocks: int = 0
    # argument evidence: reg -> {"at": addr, "bits": set, "deref": bool, "via": str}
    arg_reads: dict = field(default_factory=dict)
    forwarded: dict = field(default_factory=dict)      # reg -> first call/tail address where it still held E
    stack_args: list = field(default_factory=list)     # sorted [rbp+disp] displacements
    variadic_callee: bool = False
    odd_entry_reads: dict = field(default_factory=dict)  # rax/r10 read on entry (non-ABI)
    # exits
    rets: list = field(default_factory=list)           # {"at", "rax": cls, "xmm0": cls, "rax_bits": set}
    tails: list = field(default_factory=list)          # {"at", "target", "cond"}
    # call sites
    n_calls: int = 0
    n_icalls: int = 0
    variadic_calls: list = field(default_factory=list)  # {"at", "target", "al", "partial"}
    # prologue
    frame_pointer: bool = False
    pushes: list = field(default_factory=list)
    saved: list = field(default_factory=list)
    sub_rsp: int = 0
    realign: int = 0
    dynamic_stack: bool = False
    prologue_at_entry: bool = True
    # quality flags
    notes: list = field(default_factory=list)
    undecoded_at: int | None = None
    n_ijmp: int = 0
    n_ijmp_resolved: int = 0
    unreachable_blocks: int = 0

    # ---- derived ---------------------------------------------------------
    @property
    def int_lb(self) -> int:
        return max((INT_ARGS.index(r) + 1 for r in self.arg_reads if r in INT_ARGS), default=0)

    @property
    def sse_lb(self) -> int:
        return max((SSE_ARGS.index(r) + 1 for r in self.arg_reads if r in SSE_ARGS), default=0)

    @property
    def leaf(self) -> bool:
        return self.n_calls == 0 and self.n_icalls == 0 and not self.tails

    @property
    def frame_size(self) -> int:
        return 8 * len(self.pushes) + self.sub_rsp

    def ret_classes(self, reg: str) -> dict:
        out = {}
        for r in self.rets:
            out[r[reg]] = out.get(r[reg], 0) + 1
        return out

    def to_dict(self) -> dict:
        d = {k: getattr(self, k) for k in self.__dataclass_fields__}
        d["arg_reads"] = {r: {"at": v["at"], "bits": sorted(v["bits"]), "deref": v["deref"], "via": v["via"]}
                          for r, v in self.arg_reads.items()}
        d["rets"] = [{**r, "rax_bits": sorted(r["rax_bits"])} for r in self.rets]
        d.update(int_lower_bound=self.int_lb, sse_lower_bound=self.sse_lb, leaf=self.leaf, frame_size=self.frame_size)
        return d


# ---- instruction decoding -----------------------------------------------------
def make_decoder():
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
    md.detail = True
    return md


def decode(md, code: bytes, addr: int) -> tuple[list[Insn], int]:
    """Linear decode.  Returns (instructions, bytes consumed)."""
    from capstone import x86 as X
    out = []
    consumed = 0
    for ins in md.disasm(code, addr):
        consumed += ins.size
        mn = ins.mnemonic
        base_mn = mn.split()[-1]             # drop rep/lock/bnd/notrack prefixes
        d = Insn(ins.address, ins.size, mn, ins.op_str)
        ops = ins.operands
        if base_mn == "nop" or base_mn.startswith("prefetch"):
            out.append(d)
            continue
        rd, wr = ins.regs_access()
        reads: dict[str, list] = {}
        writes: dict[str, int] = {}
        for rid in rd:
            m = REGMAP.get(ins.reg_name(rid))
            if m:
                cur = reads.get(m[0])
                if cur is None or m[1] > cur[0]:
                    reads[m[0]] = [m[1], "val"]
        for rid in wr:
            m = REGMAP.get(ins.reg_name(rid))
            if m:
                writes[m[0]] = max(writes.get(m[0], 0), m[1])
        is_lea = base_mn == "lea"
        regops = []
        for i, op in enumerate(ops):
            if op.type == X.X86_OP_REG:
                m = REGMAP.get(ins.reg_name(op.reg))
                regops.append(m[0] if m else None)
            else:
                regops.append(None)
            if op.type == X.X86_OP_MEM:
                b = ins.reg_name(op.mem.base) if op.mem.base else None
                x = ins.reg_name(op.mem.index) if op.mem.index else None
                for r in (b, x):
                    m = REGMAP.get(r) if r else None
                    if m:
                        if is_lea:
                            reads[m[0]] = [ops[0].size * 8, "addr"]
                        else:
                            reads[m[0]] = [64, "deref"]
                if b == "rip":
                    tgt = ins.address + ins.size + op.mem.disp
                    if base_mn in ("call", "jmp"):
                        d.mem_target = tgt
                    elif is_lea and regops and regops[0]:
                        d.is_lea_rip = (regops[0], tgt)
                if b == "rbp" and x is None and op.mem.disp >= 0x10:
                    d.stack_arg = op.mem.disp
        # --- idioms and corrections -------------------------------------------
        if base_mn in _NO_WRITE:
            writes = {k: v for k, v in writes.items() if k in ("rsp",)}
        if base_mn in _ZERO2 and len(ops) == 2 and regops[0] and regops[0] == regops[1]:
            reads.pop(regops[0], None)
            if regops[0] == "rax" and base_mn in ("xor", "sub"):
                d.const = 0
        elif base_mn in _ZERO3 and len(ops) == 3 and regops[1] and regops[1] == regops[2]:
            reads.pop(regops[1], None)
        elif base_mn in _MERGE2 and len(ops) >= 2 and regops[0] and regops[0] not in regops[1:]:
            reads.pop(regops[0], None)      # an xmm destination can never be a memory base, so this is safe
        elif base_mn in _MERGE3 and len(ops) == 3 and regops[0] and regops[0] == regops[1] and regops[2] != regops[0]:
            reads.pop(regops[0], None)
        if base_mn == "push":
            if regops and regops[0]:
                d.push = regops[0]
                reads.pop(regops[0], None)
        elif base_mn == "pop":
            if regops and regops[0]:
                d.pop = regops[0]
        elif base_mn == "mov" and len(ops) == 2 and regops[0] == "rax" and ops[1].type == X.X86_OP_IMM:
            d.const = ops[1].imm
        # --- control flow -------------------------------------------------------
        if base_mn == "call":
            d.flow = "call"
            if ops and ops[0].type == X.X86_OP_IMM:
                d.target = ops[0].imm
        elif base_mn in ("ret", "retf", "retfq", "iretq"):
            d.flow = "ret"
        elif base_mn == "jmp":
            d.flow = "jmp"
            if ops and ops[0].type == X.X86_OP_IMM:
                d.target = ops[0].imm
        elif base_mn in _JCC:
            d.flow = "jcc"
            if ops and ops[0].type == X.X86_OP_IMM:
                d.target = ops[0].imm
        elif base_mn in _TRAPS:
            d.flow = "trap"
        for k in ("rsp", "rip"):
            reads.pop(k, None)
        d.reads = tuple((r, v[0], v[1]) for r, v in reads.items())
        d.writes = tuple(writes.items())
        out.append(d)
    return out, consumed


# ---- jump tables ---------------------------------------------------------------
def _jump_table(insns, k, lo, hi, starts, read_mem, table_addrs):
    """(table address, targets) of the `jmp reg` at index k when it is a PIC jump table, else None.

    orbis-clang emits `lea r, [rip+T]; movsxd x, [r+i*4]; add x, r; jmp x` with 32-bit
    table-relative entries.  T is usually in .rodata but may sit inside the function's
    own range, after its last instruction."""
    if read_mem is None:
        return None
    table = None
    bound = None
    saw_movsxd = False
    for j in range(k - 1, max(-1, k - 16), -1):
        p = insns[j]
        if p.flow in ("jmp", "ret", "trap"):
            break
        if p.mnem == "movsxd":
            saw_movsxd = True
        if table is None and p.is_lea_rip:
            table = p.is_lea_rip[1]
        if bound is None and p.flow == "jcc" and p.mnem == "ja" and j > 0 and insns[j - 1].mnem == "cmp":
            m = re.search(r",\s*(0x[0-9a-f]+|\d+)$", insns[j - 1].ops)
            if m:
                bound = int(m.group(1), 0) + 1
        if table is not None and bound is not None:
            break
    if table is None or not saw_movsxd:
        return None
    limit = bound if bound is not None else 1024
    targets = []
    for i in range(limit):
        ea = table + 4 * i
        if bound is None and i and ea in table_addrs:
            break
        raw = read_mem(ea, 4)
        if len(raw) < 4:
            break
        t = table + struct.unpack("<i", raw)[0]
        if not (lo <= t < hi) or t not in starts or (lo <= table < hi and t >= table):
            if bound is None:
                break
            return None
        targets.append(t)
    return (table, sorted(set(targets))) if targets else None


# ---- the dataflow ----------------------------------------------------------------
def _classify(tags) -> str:
    kinds = {t[0] for t in tags}
    if not kinds:
        return "?"
    if kinds == {"W"}:
        return "set"
    if kinds <= {"W", "R"}:
        return "set+used"
    if kinds == {"C"}:
        return "call"
    if kinds == {"E"}:
        return "entry"
    if kinds == {"P"}:
        return "pop"
    return "mixed(" + "".join(sorted(kinds)) + ")"


def analyze_code(code: bytes, addr: int, *, md=None, read_mem=None, callee=None, size: int | None = None,
                 known_tables=()) -> Evidence:
    """Analyse one function body.

    read_mem(vaddr, n) -> bytes   lets jump tables be decoded (optional)
    callee(target)     -> set of argument registers the callee reads before writing,
                          or None when unknown (optional; enables forwarding evidence)
    known_tables       -> [(address, n_entries)] of int32 table-relative jump tables that
                          belong to this function (database table `jumptables`); the ones
                          inside the function's byte range are data and are never decoded
    """
    md = md or make_decoder()
    size = len(code) if size is None else size
    ev = Evidence(addr, size)
    lo, hi = addr, addr + size
    known_in_text = [t for t, _n in known_tables if lo < t < hi]
    code_len = (min(known_in_text) - lo) if known_in_text else size
    insns, consumed = decode(md, code[:code_len], addr)
    if known_in_text:
        if consumed == code_len:
            consumed = size
        ev.notes.append("jump table data inside the function range from %#x (%d bytes not treated as code)"
                        % (lo + code_len, size - code_len))
    known_targets = set()
    if known_tables and read_mem is not None:
        valid = {i.addr for i in insns}
        for t, n in known_tables:
            raw = read_mem(t, 4 * n)
            for j in range(len(raw) // 4):
                tgt = t + struct.unpack_from("<i", raw, 4 * j)[0]
                if tgt in valid:
                    known_targets.add(tgt)
    starts = {i.addr for i in insns}
    table_addrs = {i.is_lea_rip[1] for i in insns if i.is_lea_rip}
    # Jump tables first: one that lives inside the function's own range is data, and
    # whatever the linear sweep decoded from it has to be discarded.
    tables: dict[int, tuple] = {}
    for k, i in enumerate(insns):
        if i.flow == "jmp" and i.target is None and i.mem_target is None and "ptr" not in i.ops:
            jt = _jump_table(insns, k, lo, hi, starts, read_mem, table_addrs)
            if jt:
                tables[i.addr] = jt
    in_text = [t for t, _ in tables.values() if lo < t < hi]
    if in_text:
        cut = min(in_text)
        insns = [i for i in insns if i.addr + i.size <= cut]
        if not known_in_text:
            ev.notes.append("jump table data inside the function range at %#x (%d bytes not treated as code)"
                            % (cut, hi - cut))
        consumed = size
    ev.n_insn = len(insns)
    if consumed != size:
        ev.undecoded_at = addr + consumed
        ev.notes.append("decoding stopped at %#x (+%#x of %#x bytes): evidence covers the decoded part only"
                        % (addr + consumed, consumed, size))
    if not insns:
        return ev
    index = {i.addr: k for k, i in enumerate(insns)}
    starts = set(index)

    # ---- prologue ------------------------------------------------------------
    k = 0
    while k < len(insns):
        i = insns[k]
        if i.push:
            ev.pushes.append(i.push)
        elif i.mnem == "mov" and i.ops == "rbp, rsp":
            ev.frame_pointer = True
        elif i.mnem == "sub" and i.ops.startswith("rsp, ") and i.ops[5:6].isdigit():
            ev.sub_rsp += int(i.ops[5:], 0)
        elif i.mnem == "and" and i.ops.startswith("rsp, "):
            ev.realign = (-int(i.ops[5:], 0)) & 0xFFFFFFFFFFFFFFFF
        else:
            break
        k += 1
    if not ev.pushes and not ev.sub_rsp:
        later = [i.push for i in insns if i.push in CALLEE_SAVED]
        if later:
            ev.prologue_at_entry = False
            ev.pushes = [i.push for i in insns if i.push]
            ev.notes.append("no prologue at entry; pushes found later in the body (shrink-wrapped or hand-written)")
    ev.saved = [r for r in ev.pushes if r in CALLEE_SAVED]
    for i in insns:
        if i.mnem == "sub" and i.ops.startswith("rsp, ") and not i.ops[5:6].isdigit():
            ev.dynamic_stack = True
        if i.stack_arg is not None and ev.frame_pointer:
            ev.stack_args.append(i.stack_arg)
    ev.stack_args = sorted(set(ev.stack_args))

    # ---- control-flow graph ----------------------------------------------------
    leaders = {insns[0].addr}
    ijmp_succ: dict[int, list] = {}
    for k, i in enumerate(insns):
        nxt = insns[k + 1].addr if k + 1 < len(insns) else None
        if i.flow in ("jmp", "jcc"):
            if i.target is not None and lo <= i.target < hi and i.target in starts:
                leaders.add(i.target)
            if nxt is not None:
                leaders.add(nxt)
        elif i.flow in ("ret", "trap") and nxt is not None:
            leaders.add(nxt)
        if i.flow == "jmp" and i.target is None and i.mem_target is None:
            ev.n_ijmp += 1
            is_mem = "ptr" in i.ops
            tg = [t for t in tables[i.addr][1] if t in starts] if i.addr in tables else None
            if not tg and not is_mem and known_targets:
                prev = insns[k - 1] if k else None
                if not (prev is not None and (prev.pop or prev.mnem == "leave")):
                    tg = sorted(known_targets)      # table base not found nearby: use every table of the function
            if tg:
                ev.n_ijmp_resolved += 1
                ijmp_succ[i.addr] = tg
                leaders.update(tg)
            elif not is_mem:
                prev = insns[k - 1] if k else None
                epilogue = prev is not None and (prev.pop or prev.mnem == "leave" or
                                                 (prev.mnem == "add" and prev.ops.startswith("rsp")))
                ijmp_succ[i.addr] = "tail" if epilogue else "orphans"
            else:
                ijmp_succ[i.addr] = "tail"
    order = sorted(leaders)
    blocks = []          # (first index, last index)
    for n, a in enumerate(order):
        s = index[a]
        e = index[order[n + 1]] - 1 if n + 1 < len(order) else len(insns) - 1
        blocks.append((s, e))
    ev.n_blocks = len(blocks)
    bidx = {insns[s].addr: n for n, (s, e) in enumerate(blocks)}
    succs: list[list[int]] = [[] for _ in blocks]
    has_pred = [False] * len(blocks)
    has_pred[0] = True
    pending_orphans = []
    for n, (s, e) in enumerate(blocks):
        last = insns[e]
        ft = n + 1 if n + 1 < len(blocks) else None
        if last.flow == "jcc":
            if last.target in bidx:
                succs[n].append(bidx[last.target])
            if ft is not None:
                succs[n].append(ft)
        elif last.flow == "jmp":
            if last.target is not None:
                if last.target in bidx:
                    succs[n].append(bidx[last.target])
            elif last.addr in ijmp_succ:
                v = ijmp_succ[last.addr]
                if isinstance(v, list):
                    succs[n].extend(bidx[t] for t in v)
                elif v == "orphans":
                    pending_orphans.append(n)
        elif last.flow in ("ret", "trap"):
            pass
        elif ft is not None:
            succs[n].append(ft)
        for t in succs[n]:
            has_pred[t] = True
    if pending_orphans:
        orphans = [n for n in range(len(blocks)) if not has_pred[n]]
        for n in pending_orphans:
            last = insns[blocks[n][1]]
            if orphans:
                succs[n].extend(orphans)
                ev.notes.append("indirect jump at %#x: jump table not decoded, %d predecessor-less block(s) assumed "
                                "to be its targets" % (last.addr, len(orphans)))
            else:
                ijmp_succ[last.addr] = "tail"

    # ---- fixpoint ----------------------------------------------------------------
    def transfer(state: dict, i: Insn, rec):
        for reg, bits, kind in i.reads:
            tags = state.get(reg)
            if tags is None:
                continue
            if _E in tags and rec is not None:
                rec("read", i, reg, bits, kind)
            if any(t[0] == "W" for t in tags):
                state[reg] = frozenset(("R", t[1]) if t[0] == "W" else t for t in tags)
        if i.flow == "call":
            if rec is not None:
                rec("call", i, state)
            c = frozenset([("C", i.addr)])
            for reg in _CLOBBER:
                state[reg] = c
            return
        if i.flow == "ret":
            if rec is not None:
                rec("ret", i, state)
            return
        if i.flow in ("jmp", "jcc"):
            out_direct = i.target is not None and not (lo <= i.target < hi)
            out_mem = i.flow == "jmp" and i.target is None and (i.mem_target is not None
                                                                 or ijmp_succ.get(i.addr) == "tail")
            if (out_direct or out_mem) and rec is not None:
                rec("tail", i, state)
        for reg, bits in i.writes:
            if reg in state:
                state[reg] = frozenset([("P" if i.pop == reg else "W", i.addr)])

    in_state: list[dict | None] = [None] * len(blocks)
    in_state[0] = {r: _ENTRY for r in TRACKED}
    work = [0]
    queued = {0}
    while work:
        n = work.pop()
        queued.discard(n)
        st = dict(in_state[n])
        s, e = blocks[n]
        for k in range(s, e + 1):
            transfer(st, insns[k], None)
        for t in succs[n]:
            cur = in_state[t]
            if cur is None:
                in_state[t] = dict(st)
                changed = True
            else:
                changed = False
                for reg, tags in st.items():
                    if not tags <= cur[reg]:
                        cur[reg] = cur[reg] | tags
                        changed = True
            if changed and t not in queued:
                queued.add(t)
                work.append(t)
    ev.unreachable_blocks = sum(1 for n, st in enumerate(in_state) if st is None and any(
        insns[k].mnem.split()[-1] not in ("nop", "int3") for k in range(blocks[n][0], blocks[n][1] + 1)))
    if ev.unreachable_blocks:
        ev.notes.append("%d block(s) not reached from entry (unresolved indirect jump targets, or code after a "
                        "no-return call); they were not analysed" % ev.unreachable_blocks)

    # ---- evidence pass -----------------------------------------------------------
    widths = {i.addr: dict(i.writes) for i in insns}
    consts = {i.addr: i.const for i in insns if i.const is not None}

    def note_read(reg, at, bits, kind, via=""):
        if reg in ("rax", "r10"):
            if reg == "rax" and bits == 8 and kind == "val":
                ev.variadic_callee = True
            else:
                ev.odd_entry_reads.setdefault(reg, at)
            return
        cur = ev.arg_reads.get(reg)
        if cur is None:
            cur = ev.arg_reads[reg] = {"at": at, "bits": set(), "deref": False, "via": via}
        elif not via:                       # a direct read outranks one inferred through a callee
            if cur["via"]:
                cur["via"], cur["at"] = "", at
            elif at < cur["at"]:
                cur["at"] = at
        if kind == "deref":
            cur["deref"] = True
        if bits:
            cur["bits"].add(bits)

    def forward(i: Insn, state, target):
        held = [r for r in INT_ARGS + SSE_ARGS if _E in state[r]]
        known = callee(target) if (callee is not None and target is not None) else None
        for r in held:
            if known is None:               # opaque callee: indirect, import, variadic or beyond --depth
                ev.forwarded.setdefault(r, i.addr)
            elif r in known:
                note_read(r, i.addr, 0, "val", via="%#x" % target)

    def rec(what, i, *a):
        if what == "read":
            reg, bits, kind = a
            note_read(reg, i.addr, bits, kind)
        elif what == "call":
            state = a[0]
            if i.target is not None:
                ev.n_calls += 1
            else:
                ev.n_icalls += 1
            tgt = i.target if i.target is not None else i.mem_target
            rax = state["rax"]
            ws = [t for t in rax if t[0] == "W"]
            if ws:
                vals = {consts.get(t[1]) for t in ws}
                ev.variadic_calls.append({"at": i.addr, "target": tgt, "indirect": i.target is None,
                                          "al": vals.pop() if len(vals) == 1 else None,
                                          "partial": len(ws) != len(rax)})
            forward(i, state, i.target)
        elif what == "ret":
            state = a[0]
            rax = state["rax"]
            bits = {widths[t[1]].get("rax", 0) for t in rax if t[0] in ("W", "R")}
            ev.rets.append({"at": i.addr, "rax": _classify(rax), "xmm0": _classify(state["xmm0"]),
                            "rdx": _classify(state["rdx"]), "rax_bits": bits - {0}, "rax_unwritten": _E in rax})
        elif what == "tail":
            state = a[0]
            tgt = i.target if i.target is not None else i.mem_target
            ev.tails.append({"at": i.addr, "target": tgt, "cond": i.flow == "jcc"})
            forward(i, state, i.target)

    for n, (s, e) in enumerate(blocks):
        if in_state[n] is None:
            continue
        st = dict(in_state[n])
        for k in range(s, e + 1):
            transfer(st, insns[k], rec)
    ev.rets.sort(key=lambda r: r["at"])
    ev.tails.sort(key=lambda r: r["at"])
    ev.variadic_calls.sort(key=lambda r: r["at"])
    if ev.variadic_callee:
        ev.notes.append("`test al, al` on entry: variadic function (va_start register save area); register reads "
                        "are spills, argument lower bounds are unreliable")
    if ev.odd_entry_reads:
        ev.notes.append("reads %s before writing: not a System V argument register (hand-written or special "
                        "convention?)" % ", ".join("%s at %#x" % kv for kv in sorted(ev.odd_entry_reads.items())))
    if not ev.frame_pointer and not ev.leaf:
        ev.notes.append("no frame pointer set up at entry: stack-passed arguments cannot be detected")
    return ev


# ---- database-backed driver ---------------------------------------------------
class Context:
    """Analyses functions of the original image, following direct calls `depth` levels."""

    def __init__(self, con, elf=None, depth: int = 2):
        from . import db as dbm
        from .sceelf import SceElf
        self.con = con
        self.elf = elf or SceElf(dbm.ELF_PATH)
        self.md = make_decoder()
        self.depth = depth
        self.memo: dict[tuple[int, int], Evidence | None] = {}
        self._funcs = None

    def func_row(self, addr: int):
        return self.con.execute("SELECT addr, size, kind FROM functions WHERE addr = ?", (addr,)).fetchone()

    def containing(self, addr: int):
        return self.con.execute("SELECT addr, size, kind FROM functions WHERE addr <= ? AND addr + size > ? "
                                "ORDER BY addr DESC LIMIT 1", (addr, addr)).fetchone()

    def analyze(self, addr: int, depth: int | None = None) -> Evidence | None:
        depth = self.depth if depth is None else depth
        key = (addr, depth)
        if key in self.memo:
            return self.memo[key]
        row = self.func_row(addr)
        if row is None or row[2] == "plt":
            self.memo[key] = None
            return None
        self.memo[key] = None       # recursion guard: a cycle contributes nothing
        code = self.elf.read(row[0], row[1])

        def callee(target):
            if depth <= 0:
                return None
            sub = self.analyze(target, depth - 1)
            if sub is None or sub.variadic_callee:
                return None
            return set(sub.arg_reads)

        try:
            kt = [(r[0], r[1]) for r in self.con.execute(
                "SELECT addr, n_entries FROM jumptables WHERE func = ? ORDER BY addr", (row[0],))]
        except Exception:               # database built before the jumptables table existed
            kt = []
        ev = analyze_code(code, row[0], md=self.md, read_mem=self.elf.read, callee=callee, size=row[1],
                          known_tables=kt)
        self.memo[key] = ev
        return ev


# ---- prototype parsing ----------------------------------------------------------
_QUALS = frozenset("const volatile restrict __restrict __restrict__ struct class union enum register static inline "
                   "extern virtual constexpr noexcept override final typename __attribute__ _Noreturn".split())
_INT_WORDS = {"bool": 8, "_Bool": 8, "char": 8, "short": 16, "int": 32, "long": 64, "signed": 32, "unsigned": 32,
              "wchar_t": 32, "char16_t": 16, "char32_t": 32, "char8_t": 8,
              "size_t": 64, "ssize_t": 64, "intptr_t": 64, "uintptr_t": 64, "ptrdiff_t": 64, "off_t": 64,
              "time_t": 64, "nullptr_t": 64, "va_list": 64, "__int64": 64, "__int128": 128,
              "uint": 32, "ulong": 64, "ushort": 16, "uchar": 8, "byte": 8, "BOOL": 32, "DWORD": 32,
              "SceUID": 32, "ScePthread": 64, "SceKernelModule": 32, "SceSize": 64, "StringId32": 32, "StringId64": 64}
_FIXED = re.compile(r"^(?:u?int|[usiUSI])(8|16|32|64)(?:_t)?$")
_SSE_WORDS = {"float": 32, "double": 64, "f32": 32, "f64": 64, "F32": 32, "F64": 64, "float32_t": 32,
              "float64_t": 64, "__m128": 128, "__m128i": 128, "__m128d": 128, "__m256": 256, "__m256i": 256,
              "__m256d": 256}


@dataclass
class CType:
    text: str
    cls: str          # void | int | sse | x87 | unknown
    bits: int = 0
    ptr: bool = False


@dataclass
class Proto:
    text: str
    name: str
    ret: CType
    params: list
    variadic: bool
    qualified: bool    # name contains `::` - may be a member function with a hidden `this`
    static: bool


def _split_top(s: str, sep: str = ",") -> list[str]:
    out, depth, cur = [], 0, []
    for ch in s:
        if ch in "(<[{":
            depth += 1
        elif ch in ")>]}":
            depth -= 1
        if ch == sep and depth == 0:
            out.append("".join(cur))
            cur = []
        else:
            cur.append(ch)
    out.append("".join(cur))
    return [x.strip() for x in out]


def classify_type(text: str, *, is_param: bool) -> CType:
    """Classify a C/C++ type (optionally followed by a parameter name)."""
    t = text.strip()
    if not t:
        return CType(t, "unknown")
    if "(" in t or "*" in t or "&" in t or "[" in t:      # pointer, reference, array, function pointer
        return CType(t, "int", 64, True)
    t = re.sub(r"<[^<>]*(?:<[^<>]*>[^<>]*)*>", "<>", t)      # collapse template arguments
    toks = [x for x in re.findall(r"[A-Za-z_][A-Za-z_0-9:<>]*", t) if x not in _QUALS]
    if not toks:
        return CType(t, "unknown")

    def known(w):
        return w in _INT_WORDS or w in _SSE_WORDS or w == "void" or _FIXED.match(w) is not None

    # A trailing identifier that is not itself a type keyword is the parameter name.
    if is_param and len(toks) >= 2 and not known(toks[-1]):
        toks = toks[:-1]
    if toks == ["void"]:
        return CType(t, "void")
    if toks == ["long", "double"]:
        return CType(t, "x87", 80)
    if any(w in _SSE_WORDS for w in toks):
        if len(toks) == 1:
            return CType(t, "sse", _SSE_WORDS[toks[0]])
        return CType(t, "unknown")
    if all(known(w) for w in toks):
        if len(toks) == 1:
            m = _FIXED.match(toks[0])
            return CType(t, "int", int(m.group(1)) if m else _INT_WORDS[toks[0]])
        words = set(toks)
        if "char" in words:
            bits = 8
        elif "short" in words:
            bits = 16
        elif "long" in words:
            bits = 64
        else:
            bits = 32
        return CType(t, "int", bits)
    if "enum" in re.findall(r"[A-Za-z_]+", text):
        return CType(t, "int", 32)
    return CType(t, "unknown")


def parse_prototype(sig: str) -> Proto:
    s = sig.strip().rstrip(";").strip()
    s = re.sub(r"\s*\[[^\[\]]*\]\s*$", "", s)        # trailing annotation such as `[deleting]`
    s = re.sub(r"\)\s*(const|noexcept|override|final|volatile|\s)*$", ")", s)
    if not s.endswith(")"):
        raise ValueError("prototype must end with a parameter list: %r" % sig)
    depth = 0
    for pos in range(len(s) - 1, -1, -1):
        if s[pos] == ")":
            depth += 1
        elif s[pos] == "(":
            depth -= 1
            if depth == 0:
                break
    else:
        raise ValueError("unbalanced parentheses in prototype: %r" % sig)
    head, plist = s[:pos].strip(), s[pos + 1:-1].strip()
    m = re.search(r"((?:[A-Za-z_~][A-Za-z_0-9]*(?:<[^()]*>)?\s*::\s*)*(?:operator\s*[^\s(]+|~?[A-Za-z_][A-Za-z_0-9]*))$", head)
    if not m:
        raise ValueError("cannot find the function name in prototype: %r" % sig)
    name = re.sub(r"\s+", "", m.group(1))
    ret_text = head[:m.start()].strip()
    static = bool(re.search(r"\bstatic\b", ret_text))
    ret_text = re.sub(r"\b(static|inline|extern|virtual|constexpr)\b", " ", ret_text).strip()
    if not ret_text:
        ret = CType("", "unknown")      # constructor / destructor / missing return type
    else:
        ret = classify_type(ret_text, is_param=False)
    params, variadic = [], False
    if plist and plist != "void":
        for p in _split_top(plist):
            if p == "...":
                variadic = True
            elif p:
                p = p.split("=")[0].strip() if "=" in p and "(" not in p else p
                params.append(classify_type(p, is_param=True))
    return Proto(sig.strip(), name, ret, params, variadic, "::" in name, static)


def check_prototype(ev: Evidence, proto: Proto) -> list[tuple[str, str]]:
    """Compare a prototype with the evidence.  Returns (level, message); level is
    CONTRADICTION (the prototype cannot be right as written), WARNING (suggestive
    evidence disagrees) or NOTE."""
    out = []
    n_int = sum(1 for p in proto.params if p.cls == "int")
    n_sse = sum(1 for p in proto.params if p.cls == "sse")
    n_unk = sum(1 for p in proto.params if p.cls in ("unknown", "x87"))
    slack = []
    extra_int = 0
    if proto.qualified and not proto.static:
        extra_int += 1
        slack.append("a hidden `this` if %s is a non-static member" % proto.name)
    if proto.ret.cls == "unknown":
        extra_int += 1
        slack.append("a hidden struct-return pointer if `%s` is returned in memory" % (proto.ret.text or "the result"))
    if n_unk:
        slack.append("%d parameter(s) of unrecognised by-value type" % n_unk)
    int_lb, sse_lb = ev.int_lb, ev.sse_lb
    unreliable = ev.variadic_callee

    def reg_list(regs, order):
        return ", ".join("%s@%#x" % (r, ev.arg_reads[r]["at"]) + (" via " + ev.arg_reads[r]["via"]
                                                                  if ev.arg_reads[r]["via"] else "")
                         for r in order if r in regs)

    if ev.variadic_callee and not proto.variadic:
        out.append(("CONTRADICTION", "function spills the register save area (`test al, al` on entry) but the "
                                     "prototype is not variadic"))
    if proto.variadic and not ev.variadic_callee:
        out.append(("NOTE", "prototype is variadic but there is no va_start register save area "
                            "(possible only if va_start is never used)"))
    if not unreliable and not proto.variadic:
        over = [r for r in INT_ARGS[n_int:] if r in ev.arg_reads]
        if over:
            msg = ("prototype has %d INTEGER-class argument(s) but %s read before being written (evidence: >= %d)"
                   % (n_int, reg_list(over, INT_ARGS) + (" is" if len(over) == 1 else " are"), int_lb))
            hard_limit = n_int + extra_int
            if n_unk == 0 and int_lb > hard_limit:
                out.append(("CONTRADICTION", msg))
            elif n_unk == 0 and extra_int and int_lb > n_int:
                out.append(("WARNING", msg + "; consistent only with " + " or ".join(slack)))
            else:
                out.append(("WARNING", msg + "; could be explained by " + " / ".join(slack)))
        over = [r for r in SSE_ARGS[n_sse:] if r in ev.arg_reads]
        if over:
            msg = ("prototype has %d SSE-class argument(s) but %s read before being written (evidence: >= %d)"
                   % (n_sse, reg_list(over, SSE_ARGS) + (" is" if len(over) == 1 else " are"), sse_lb))
            if n_unk == 0:
                out.append(("CONTRADICTION", msg))
            else:
                out.append(("WARNING", msg + "; could be explained by %d parameter(s) of unrecognised type" % n_unk))
        if n_int > int_lb:
            out.append(("NOTE", "prototype has %d INTEGER-class argument(s), code reads only %d register(s): the "
                                "rest are unused, forwarded untouched, or do not exist" % (n_int, int_lb)))
        if n_sse > sse_lb:
            out.append(("NOTE", "prototype has %d SSE-class argument(s), code reads only %d register(s)"
                        % (n_sse, sse_lb)))
        # per-parameter width / pointer checks (positional, so only when the layout is unambiguous)
        if not extra_int and not n_unk:
            ints = [p for p in proto.params if p.cls == "int"]
            for p, reg in zip(ints, INT_ARGS):
                r = ev.arg_reads.get(reg)
                if r is None or r["via"]:
                    continue
                if not p.ptr and p.bits <= 32 and r["deref"]:
                    out.append(("WARNING", "parameter `%s` (%d-bit integer, %s) is dereferenced as a pointer at/after %#x"
                                % (p.text, p.bits, reg, r["at"])))
                elif p.ptr and r["bits"] and max(r["bits"]) <= 32 and not r["deref"]:
                    out.append(("NOTE", "parameter `%s` is a pointer but only the low %d bits of %s are read"
                                % (p.text, max(r["bits"]), reg)))
        if ev.stack_args and n_int <= 6 and n_sse <= 8 and n_unk == 0:
            out.append(("WARNING", "code reads stack-passed argument slots [rbp+%#x..%#x] but the prototype has no "
                                   "argument that would be passed in memory" % (ev.stack_args[0], ev.stack_args[-1] + 8)))
        if n_int > 6 and not ev.stack_args and ev.frame_pointer:
            out.append(("NOTE", "prototype needs stack-passed arguments but no [rbp+0x10...] access was seen"))
    # ---- return value ------------------------------------------------------
    rets = ev.rets
    if rets:
        rax = [r["rax"] for r in rets]
        xmm = [r["xmm0"] for r in rets]
        if proto.ret.cls == "void":
            if all(c == "set" for c in rax):
                out.append(("WARNING", "prototype returns void but rax is written and left unread before every "
                                       "`ret` (%d of %d) - a dead store unless it is a return value"
                                       % (len(rax), len(rax))))
            elif all(c == "set" for c in xmm):
                out.append(("WARNING", "prototype returns void but xmm0 is written and left unread before every `ret`"))
        elif proto.ret.cls == "int":
            bad = [r for r in rets if r["rax_unwritten"]]
            if bad:
                out.append(("CONTRADICTION" if all(r["rax"] == "entry" for r in rets) else "WARNING",
                            "prototype returns `%s` but rax can reach `ret` at %s without ever being written"
                            % (proto.ret.text, ", ".join("%#x" % r["at"] for r in bad[:4]))))
            bits = set().union(*[r["rax_bits"] for r in rets]) if rets else set()
            if bits and not proto.ret.ptr and proto.ret.bits and max(bits) < min(proto.ret.bits, 32):
                out.append(("NOTE", "prototype returns %d bits but only %s-bit writes to rax reach `ret`"
                            % (proto.ret.bits, "/".join(str(b) for b in sorted(bits)))))
            if proto.ret.ptr and bits and max(bits) <= 16:
                out.append(("WARNING", "prototype returns a pointer but only %d-bit writes to rax reach `ret`"
                            % max(bits)))
        elif proto.ret.cls == "sse":
            if all(c == "set" for c in rax) and not any(c in ("set", "set+used") for c in xmm):
                out.append(("WARNING", "prototype returns `%s` in xmm0 but it is rax that is written and left unread "
                                       "before every `ret`" % proto.ret.text))
            elif all(c == "call" for c in xmm):
                out.append(("NOTE", "xmm0 at every `ret` is whatever the last callee left there"))
    elif not ev.tails and proto.ret.cls not in ("void", "unknown"):
        out.append(("NOTE", "function has no `ret` and no tail call (does not return?)"))
    return out


# ---- reporting --------------------------------------------------------------------
def format_evidence(ev: Evidence, name: str = "", label=None) -> str:
    label = label or (lambda a: "%#x" % a)
    L = []
    L.append("%s @ %#x  size %d  insns %d  blocks %d" % (name or "sub_%07x" % ev.addr, ev.addr, ev.size, ev.n_insn,
                                                         ev.n_blocks))

    def regs(order):
        parts = []
        for r in order:
            a = ev.arg_reads.get(r)
            if a is None:
                continue
            if a["via"]:
                parts.append("%s(via %s)" % (r, label(int(a["via"], 16))))
            else:
                w = "/".join(str(b) for b in sorted(a["bits"]))
                parts.append("%s(%s%s)" % (r, w, ",deref" if a["deref"] else ""))
        return " ".join(parts) or "-"

    unread = [r for r in INT_ARGS[:ev.int_lb] if r not in ev.arg_reads]
    L.append("  int args   : >= %d   read before written: %s%s" %
             (ev.int_lb, regs(INT_ARGS), "   (below the bound but never read: %s)" % " ".join(unread) if unread else ""))
    unread = [r for r in SSE_ARGS[:ev.sse_lb] if r not in ev.arg_reads]
    L.append("  float args : >= %d   read before written: %s%s" %
             (ev.sse_lb, regs(SSE_ARGS), "   (below the bound but never read: %s)" % " ".join(unread) if unread else ""))
    if ev.forwarded:
        fi = [r for r in INT_ARGS if r in ev.forwarded and r not in ev.arg_reads]
        fx = [r for r in SSE_ARGS if r in ev.forwarded and r not in ev.arg_reads]
        if len(fx) > 2 and [SSE_ARGS.index(r) for r in fx] == list(range(SSE_ARGS.index(fx[0]), SSE_ARGS.index(fx[-1]) + 1)):
            fx = ["%s-%s" % (fx[0], fx[-1][3:])]
        if fi or fx:
            L.append("  forwarded? : %s untouched at an opaque call (first at %#x): may be passed through, not counted"
                     % (" ".join(fi + fx), min(ev.forwarded.values())))
    if ev.stack_args:
        L.append("  stack args : reads [rbp+%#x..%#x) -> >= %d stack eightbyte(s) (7th+ integer arg or by-value struct)"
                 % (ev.stack_args[0], ev.stack_args[-1] + 8, (ev.stack_args[-1] - 0x10) // 8 + 1))
    if ev.variadic_callee:
        L.append("  variadic   : yes - `test al, al` on entry (va_start register save area)")
    # returns
    if ev.rets:
        def summ(reg):
            c = ev.ret_classes(reg)
            return ", ".join("%s x%d" % (k, v) for k, v in sorted(c.items()))
        rax = ev.ret_classes("rax")
        bits = sorted(set().union(*[r["rax_bits"] for r in ev.rets]))
        n = len(ev.rets)
        if rax.get("set", 0) == n:
            verdict = "integer/pointer return value likely (%s-bit writes; dead stores otherwise)" % "/".join(map(str, bits))
        elif rax.get("entry", 0) == n:
            verdict = "rax never written -> void, or value returned only in xmm0"
        elif rax.get("call", 0) == n:
            verdict = "returns its last callee's rax, or void"
        elif any(r["rax_unwritten"] for r in ev.rets):
            verdict = "rax reaches %d of %d `ret` unwritten on some path -> void likely" % (
                sum(1 for r in ev.rets if r["rax_unwritten"]), n)
        elif all(k in ("set", "set+used") for k in rax):
            verdict = "integer/pointer return value possible (rax also used as a temporary)"
        else:
            verdict = "mixed; non-void possible"
        L.append("  return rax : %s  => %s" % (summ("rax"), verdict))
        x = ev.ret_classes("xmm0")
        if x.get("set", 0) == n:
            xv = "float/vector return value likely"
        elif any(k.startswith("set") or (k.startswith("mixed") and ("W" in k[5:] or "R" in k[5:])) for k in x):
            xv = "float return possible"
        else:
            xv = "no evidence of a float return"
        L.append("  return xmm0: %s  => %s" % (summ("xmm0"), xv))
        if ev.ret_classes("rdx").get("set", 0) == n and rax.get("set", 0) == n:
            L.append("  return rdx : set x%d  => possible 16-byte (rdx:rax) return value" % n)
    else:
        L.append("  return     : no `ret` instruction" + (" (exits by tail call)" if ev.tails else " (does not return?)"))
    if ev.tails:
        t = ev.tails
        L.append("  tail calls : %d  %s%s  (return value follows the callee)" %
                 (len(t), " ".join("%#x->%s" % (x["at"], label(x["target"]) if x["target"] is not None else "indirect")
                                   for x in t[:4]), " ..." if len(t) > 4 else ""))
    if ev.variadic_calls:
        vc = ev.variadic_calls
        L.append("  al set before call (callee variadic/unprototyped): " +
                 ", ".join("%#x->%s al=%s%s" % (v["at"], (label(v["target"]) if v["target"] is not None else "indirect"),
                                               "?" if v["al"] is None else v["al"] & 0xFF,
                                               " (some paths)" if v["partial"] else "") for v in vc[:6]) +
                 (" ... (%d total)" % len(vc) if len(vc) > 6 else ""))
    pro = []
    pro.append("frame pointer" if ev.frame_pointer else "no frame pointer")
    pro.append("saves " + (" ".join(r for r in ev.saved if r != "rbp") or "nothing else")
               if ev.frame_pointer else "saves " + (" ".join(ev.saved) or "nothing"))
    other = [r for r in ev.pushes if r not in CALLEE_SAVED]
    if other:
        pro.append("push %s (alignment/scratch)" % " ".join(other))
    pro.append("sub rsp %#x" % ev.sub_rsp if ev.sub_rsp else "no sub rsp")
    if ev.realign:
        pro.append("realigned to %d" % ev.realign)
    if ev.dynamic_stack:
        pro.append("dynamic allocation")
    L.append("  prologue   : %s  => frame %#x bytes below the return address%s"
             % ("; ".join(pro), ev.frame_size, "" if ev.prologue_at_entry else " (not at entry)"))
    if ev.leaf:
        L.append("  leaf       : yes")
    else:
        L.append("  leaf       : no (%d direct call(s), %d indirect, %d tail)" % (ev.n_calls, ev.n_icalls, len(ev.tails)))
    if ev.n_ijmp:
        L.append("  ind. jumps : %d (%d decoded as jump tables)" % (ev.n_ijmp, ev.n_ijmp_resolved))
    for n in ev.notes:
        L.append("  note       : " + n)
    return "\n".join(L)


# ---- self-test ----------------------------------------------------------------------
_TESTS = [
    # name, hex, expectations
    ("add2", "8d0437 c3",                                   # lea eax,[rdi+rsi]; ret
     dict(int_lb=2, sse_lb=0, leaf=True, rax=["set"], reads={"rdi", "rsi"})),
    ("zero-idiom", "31ff 89f0 c3",                          # xor edi,edi; mov eax,esi; ret
     dict(int_lb=2, reads={"rsi"}, rax=["set"])),
    ("write-then-read", "be05000000 89f0 c3",               # mov esi,5; mov eax,esi; ret
     dict(int_lb=0, reads=set(), rax=["set"])),
    ("void-store", "c70700000000 c3",                       # mov dword [rdi],0; ret
     dict(int_lb=1, rax=["entry"], deref={"rdi"})),
    ("float-add", "f30f58c1 c3",                            # addss xmm0,xmm1; ret
     dict(sse_lb=2, int_lb=0, xmm0=["set"], rax=["entry"])),
    ("float-zero", "0f57c0 c3",                             # xorps xmm0,xmm0; ret
     dict(sse_lb=0, xmm0=["set"])),
    ("vex-merge", "c5fa2ac7 c3",                            # vcvtsi2ss xmm0,xmm0,edi; ret
     dict(sse_lb=0, int_lb=1, xmm0=["set"])),
    ("push-is-not-read", "55 4889e5 53 50 4889fb 4889d8 4883c408 5b 5d c3",
     # push rbp; mov rbp,rsp; push rbx; push rax; mov rbx,rdi; mov rax,rbx; add rsp,8; pop rbx; pop rbp; ret
     dict(int_lb=1, reads={"rdi"}, frame_pointer=True, saved=["rbp", "rbx"], frame=0x18, rax=["set"], odd=False)),
    ("branch-one-path", "85ff 7403 89c8 c3 31c0 c3",        # test edi,edi; je +3; mov eax,ecx; ret; xor eax,eax; ret
     dict(int_lb=4, reads={"rdi", "rcx"}, rax=["set", "set"], n_rets=2)),
    ("cmp-reads", "4839f7 0f94c0 c3",                       # cmp rdi,rsi; sete al; ret
     dict(int_lb=2, rax=["set"], rax_bits={8})),
    ("nop-is-not-read", "0f1f440000 31c0 c3",               # nop [rax+rax]; xor eax,eax; ret
     dict(int_lb=0, odd=False, rax=["set"])),
    ("variadic-call", "55 4889e5 31c0 e800000000 5d c3",    # push rbp; mov rbp,rsp; xor eax,eax; call +0; pop rbp; ret
     dict(vcalls=1, al=0, rax=["call"], leaf=False, forwarded={"rdi", "rsi", "rdx", "rcx", "r8", "r9"})),
    ("call-kills-args", "e800000000 89f8 c3",               # call +0; mov eax,edi; ret
     dict(int_lb=0, reads=set(), vcalls=0)),
    ("variadic-callee", "55 4889e5 4883ec50 84c0 7404 0f2945d0 48897db0 c9 c3",
     # push rbp; mov rbp,rsp; sub rsp,0x50; test al,al; je +4; movaps [rbp-0x30],xmm0; mov [rbp-0x50],rdi; leave; ret
     dict(variadic_callee=True)),
    ("stack-arg", "55 4889e5 8b4510 5d c3",                 # push rbp; mov rbp,rsp; mov eax,[rbp+0x10]; pop rbp; ret
     dict(stack_args=[0x10], int_lb=0, rax=["set"])),
    ("tail-jump", "e9fbffff7f",                             # jmp far outside
     dict(tails=1, n_rets=0, leaf=False)),
    ("rep-movs", "4889d1 f3a4 c3",                          # mov rcx,rdx; rep movsb; ret
     dict(int_lb=3, reads={"rdi", "rsi", "rdx"}, deref={"rdi", "rsi"})),
    ("scratch-rax", "488b07 488b4808 48890e c3",            # mov rax,[rdi]; mov rcx,[rax+8]; mov [rsi],rcx; ret
     dict(int_lb=2, rax=["set+used"])),
]

_PROTO_TESTS = [
    ("int main(int argc, char **argv)", dict(name="main", ret="int", n_int=2, n_sse=0)),
    ("void sub_0010d40(void)", dict(ret="void", n_int=0)),
    ("float Lerp(float a, float b, float t)", dict(ret="sse", n_sse=3, n_int=0)),
    ("const char *Foo::GetName() const", dict(name="Foo::GetName", ret="int", qualified=True, n_int=0)),
    ("int printf(const char *fmt, ...)", dict(variadic=True, n_int=1)),
    ("void qsort(void *base, size_t n, size_t sz, int (*cmp)(const void *, const void *))", dict(n_int=4)),
    ("uint64_t Hash(const uint8_t data[16], unsigned long long seed, double scale)", dict(n_int=2, n_sse=1)),
    ("Vec4 Cross(Vec4 a, Vec4 b)", dict(ret="unknown", n_unk=2)),
    ("static bool ns::Mgr::IsReady(unsigned)", dict(qualified=True, static=True, n_int=1, ret="int")),
]


def selftest(verbose: bool = True) -> int:
    md = make_decoder()
    fails = 0

    def expect(name, what, got, want):
        nonlocal fails
        if got != want:
            fails += 1
            print("  FAIL %-18s %-12s got %r, expected %r" % (name, what, got, want))

    for name, hexs, exp in _TESTS:
        code = bytes.fromhex(hexs.replace(" ", ""))
        ev = analyze_code(code, 0x1000, md=md)
        if ev.undecoded_at is not None:
            fails += 1
            print("  FAIL %-18s test bytes do not decode completely" % name)
            continue
        for k, v in exp.items():
            if k in ("int_lb", "sse_lb", "leaf", "frame_pointer", "saved", "variadic_callee", "stack_args"):
                expect(name, k, getattr(ev, k), v)
            elif k == "reads":
                expect(name, k, {r for r in ev.arg_reads}, v)
            elif k == "deref":
                expect(name, k, {r for r, a in ev.arg_reads.items() if a["deref"]}, v)
            elif k in ("rax", "xmm0"):
                expect(name, k, [r[k] for r in ev.rets], v)
            elif k == "rax_bits":
                expect(name, k, set().union(*[r["rax_bits"] for r in ev.rets]), v)
            elif k == "n_rets":
                expect(name, k, len(ev.rets), v)
            elif k == "frame":
                expect(name, k, ev.frame_size, v)
            elif k == "odd":
                expect(name, k, bool(ev.odd_entry_reads), v)
            elif k == "vcalls":
                expect(name, k, len(ev.variadic_calls), v)
            elif k == "al":
                expect(name, k, ev.variadic_calls[0]["al"], v)
            elif k == "forwarded":
                expect(name, k, {r for r in ev.forwarded if r in INT_ARGS}, v)
            elif k == "tails":
                expect(name, k, len(ev.tails), v)
            else:
                raise KeyError(k)
    for sig, exp in _PROTO_TESTS:
        p = parse_prototype(sig)
        got = dict(name=p.name, ret=p.ret.cls, variadic=p.variadic, qualified=p.qualified, static=p.static,
                   n_int=sum(1 for x in p.params if x.cls == "int"), n_sse=sum(1 for x in p.params if x.cls == "sse"),
                   n_unk=sum(1 for x in p.params if x.cls == "unknown"))
        for k, v in exp.items():
            expect(sig[:18], k, got[k], v)

    # --check verdicts on synthetic code
    def levels(hexs, sig):
        ev = analyze_code(bytes.fromhex(hexs.replace(" ", "")), 0x1000, md=md)
        return [lv for lv, _ in check_prototype(ev, parse_prototype(sig))]

    checks = [
        ("85ff 7403 89c8 c3 31c0 c3", "int f(int a, int b)", "CONTRADICTION"),        # rcx read, 2 int args
        ("85ff 7403 89c8 c3 31c0 c3", "int f(int a, int b, int c, int d)", None),
        ("8d0437 c3", "void f(int a, int b)", "WARNING"),                              # rax set, void
        ("c70700000000 c3", "int f(int *p)", "CONTRADICTION"),                         # rax never written
        ("c70700000000 c3", "void f(int v)", "WARNING"),                               # int dereferenced
        ("c70700000000 c3", "void f(int *p)", None),
        ("f30f58c1 c3", "float f(float a)", "CONTRADICTION"),                          # xmm1 read
        ("f30f58c1 c3", "float f(float a, float b)", None),
        ("8d0437 c3", "int C::f(int a)", "WARNING"),                                   # ok only with `this`
        ("55 4889e5 8b4510 5d c3", "int f(int a)", "WARNING"),                         # stack arg read
    ]
    for hexs, sig, want in checks:
        lv = levels(hexs, sig)
        worst = "CONTRADICTION" if "CONTRADICTION" in lv else "WARNING" if "WARNING" in lv else None
        expect(sig, "check", worst, want)
    n = len(_TESTS) + len(_PROTO_TESTS) + len(checks)
    if verbose:
        print("abi self-test: %d cases, %d failure(s)" % (n, fails))
    return fails


# ---- CLI --------------------------------------------------------------------------
def cmd(a) -> None:
    if a.selftest:
        sys.exit(1 if selftest() else 0)
    from . import cli
    con = cli._con()
    ctx = Context(con, depth=a.depth)
    nm = cli.Namer(con)
    addrs = list(a.addrs)
    if a.check and len(addrs) != 1:
        sys.exit("--check takes exactly one ADDR")
    if a.check_db and not addrs:
        addrs = [r[0] for r in con.execute("SELECT addr FROM curation WHERE signature != '' ORDER BY addr")]
        if not addrs:
            print("no signatures recorded in the database yet")
            return
    if not addrs:
        sys.exit("give at least one ADDR (or --selftest / --check-db)")
    worst = 0
    out_json = []
    for addr in addrs:
        row = ctx.containing(addr)
        if row is None:
            print("%#x: no function contains this address" % addr)
            worst = max(worst, 2)
            continue
        if row[2] == "plt":
            print("%s @ %#x: import stub (PLT) - nothing to analyse" % (nm(row[0]), row[0]))
            continue
        ev = ctx.analyze(row[0])
        if a.json:
            d = ev.to_dict()
            d["name"] = nm(row[0])
            out_json.append(d)
        else:
            print(format_evidence(ev, nm(row[0]), label=nm))
            if row[2] == "nofde":
                print("  note       : no unwind info for this range (hand-written assembly?) - the ABI may not apply")
        sig = a.check
        if a.check_db:
            r = con.execute("SELECT signature FROM curation WHERE addr = ?", (row[0],)).fetchone()
            sig = r[0] if r and r[0] else None
            if sig is None and not a.json:
                print("  check      : no signature recorded")
        if sig:
            try:
                proto = parse_prototype(sig)
            except ValueError as e:
                print("  check      : cannot parse prototype: %s" % e)
                worst = max(worst, 2)
                continue
            res = check_prototype(ev, proto)
            n_int = sum(1 for p in proto.params if p.cls == "int")
            n_sse = sum(1 for p in proto.params if p.cls == "sse")
            n_unk = len(proto.params) - n_int - n_sse
            if not a.json:
                print("  check      : `%s`" % proto.text)
                print("               parsed as: returns %s; %d INTEGER, %d SSE, %d other%s%s" %
                      (proto.ret.cls, n_int, n_sse, n_unk, ", variadic" if proto.variadic else "",
                       ", possibly a member function" if proto.qualified and not proto.static else ""))
                for lv, msg in res:
                    print("    %-13s %s" % (lv, msg))
                if not any(lv != "NOTE" for lv, _ in res):
                    print("    OK            no contradiction with the static evidence (this is not proof)")
            else:
                out_json[-1]["check"] = [{"level": lv, "message": m} for lv, m in res]
            if any(lv == "CONTRADICTION" for lv, _ in res):
                worst = max(worst, 1)
        if not a.json and len(addrs) > 1:
            print()
    if a.json:
        import json

        def default(o):
            if isinstance(o, (set, frozenset)):
                return sorted(o)
            raise TypeError(type(o))
        print(json.dumps(out_json, indent=1, default=default))
    if worst:
        sys.exit(worst)
