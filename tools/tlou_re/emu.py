"""Emulation-based differential testing (`tlou.py emu`).

For one reconstructed function this runs, under unicorn, both

* the ORIGINAL machine code, read from the user's own CUSA00552/eboot.elf (never
  copied anywhere: pages are mapped lazily into the emulator from the file), and
* the RECOMPILED function, from an object that this module compiles from the current
  source with the project clang flags (`build.CLANG_FLAGS`) and links in memory,

on the same inputs, and compares what can be observed from outside the function.
See docs/emulation.md for the full design; in short:

Memory layout (identical on both sides)
    BASE + v      the original image (all LOAD segments, RELATIVE relocations applied
                  for load address BASE); pages are mapped on first touch
    OBJ_BASE      the recompiled object's sections (only those reachable from the
                  function under test), relocated so that every symbol that stands
                  for something in the original (placeholder names, database names,
                  `@func` markers, imports) resolves to BASE + its original address
    SCR_BASE      scratch buffers (argument pointees, stub return pointers), filled
                  from a seeded generator
    IMP_BASE      one small slot per imported data symbol / GOT entry
    UNRES_BASE    placeholder targets for object symbols that could not be resolved
    stack         1 MiB; entry rsp points at a return address SENTINEL

Inputs: argument registers from the prototype (the source's own definition, else the
database signature) plus `abi` evidence for pointer-ness; pointer arguments point into
the scratch buffers; every other register gets a fixed pattern.  Several seeds also
overwrite the bss/data globals the original function refers to with scratch patterns.

Calls: whenever execution reaches an address outside the function under test (the
original byte range, or the object region on the recompiled side), the call is answered
by a stub: callee (canonicalised to an original address) and its argument registers are
recorded, rax/rdx/xmm0 get a deterministic value that depends on (seed, call index),
caller-saved registers get a fixed pattern, and execution resumes at the return address.
memcpy/memmove/memset/strlen/strcmp/strncmp/memcmp/strcpy/strncpy imports are executed
(not recorded), so inlined and out-of-line copies compare equal.  `int 0x41` (the assert
trap) is recorded and execution continues; other traps, faults, invalid instructions,
returns into nowhere and the instruction limit end the run with a recorded event.
RDTSC uses a deterministic per-seed clock. Read count and order participate
in trace comparisons. RDTSCP remains unsupported. A few checked call contracts
also model writes to output arguments and the width of return registers.

Observables compared per seed: how the run ended, the return value (width and register
from the prototype), callee-saved registers and rsp, the ordered list of calls with their
canonicalised arguments, and the final contents of every byte written outside the
function's own stack frame.  Pointers into string literals are compared by content,
pointers into the function's own stack frame are compared as "stack".

Coverage: the block hook records which instructions of the original function executed;
docs/verification.md requires every instruction (= every basic block) to be covered
before a function may be recorded as `emulation-tested`.
"""
from __future__ import annotations

import bisect
import csv
import glob
import json
import os
from functools import lru_cache
import random
import re
import struct
import sys
import time
from dataclasses import dataclass, field

from . import db as dbm
from . import emu_data

BASE = 0x40_0000_0000
IMP_BASE = 0x48_0000_0000
SCR_BASE = 0x50_0000_0000
SCR_BUF = 0x4000
SCR_N = 16
SCR_PTR_OFF = 0x200                      # argument pointers point this far into their buffer
SCR_SIZE = SCR_BUF * SCR_N
OBJ_BASE = BASE + 0x4000_0000          # within +-2 GiB of the image (PC32 relocations)
UNRES_BASE = BASE + 0x7000_0000
STACK_BASE = 0x7ff0_0000_0000
STACK_SIZE = 0x10_0000
ENTRY_RSP = STACK_BASE + STACK_SIZE - 0x2000 - 8          # rsp % 16 == 8 at entry, as after a call
SENTINEL = 0x7fe0_0000_0000
PAGE = 0x1000
WILD_LO, WILD_HI, WILD_MAX = 0x10000, 0x8000_0000_0000, 64   # wild pointers get a generated page (null stays a fault)
INSN_LIMIT = 200_000
CALL_LIMIT = 1000                       # calls per run; more counts as running into the limit
TIME_BUDGET = 60.0                      # seconds per function; remaining seeds are skipped
DEFAULT_SEEDS = 64

REPORT_DIR = os.path.join(dbm.ROOT, "build", "emu")
OBJ_DIR = os.path.join(REPORT_DIR, "obj")

INT_REGS = ("rdi", "rsi", "rdx", "rcx", "r8", "r9")
CALLEE_SAVED = ("rbx", "rbp", "r12", "r13", "r14", "r15")
BUILTINS = ("memcpy", "memmove", "memset", "strlen", "strcmp", "strncmp", "memcmp", "strcpy", "strncpy")


def _pagedown(a):
    return a & ~(PAGE - 1)


class Unsupported(Exception):
    """The function cannot be tested by this harness (reason in the message)."""


# ---- the original image ---------------------------------------------------------------
class Image:
    """Original image pages for load address BASE (relocations applied), plus import maps."""

    def __init__(self, con, elf):
        self.con, self.elf = con, elf
        self.end = max(s.vaddr + s.memsz for s in elf._maps)
        segs = sorted((s for s in elf._maps), key=lambda s: s.vaddr)
        self.segs = segs
        # imports: GOT slot / data slot -> plt address of the same symbol
        self.plt_of_sym = {}
        self.imp_name = {}           # plt address -> import name (nid name or nid_...)
        for r in con.execute("SELECT i.plt_addr, i.got_addr, i.sym_index, i.nid, n.name FROM imports i "
                             "LEFT JOIN nid_names n ON n.nid = i.nid"):
            self.plt_of_sym[r[2]] = r[0]
            self.imp_name[r[0]] = r[4] or "nid_" + r[3]
        # This build's CRT walks .ctors in reverse, bounded by the -1
        # sentinel and the last pointer (see docs/toolchain.md).
        self.ctors = set()
        self.patches: dict[int, list] = {}
        for rel in elf.rela():
            if rel.type == 8:
                if 0x1554410 <= rel.offset <= 0x1555e18 and rel.offset % 8 == 0:
                    self.ctors.add(rel.addend)
                val = BASE + rel.addend
            elif rel.type == 1:
                if rel.sym in self.plt_of_sym:
                    val = BASE + self.plt_of_sym[rel.sym] + rel.addend
                else:
                    val = IMP_BASE + rel.sym * 0x40 + rel.addend
            else:
                continue
            self.patches.setdefault(_pagedown(rel.offset), []).append((rel.offset, val))
        for rel in elf.jmprel():
            if rel.type == 7:
                val = BASE + self.plt_of_sym.get(rel.sym, 0) if rel.sym in self.plt_of_sym \
                    else IMP_BASE + rel.sym * 0x40
                self.patches.setdefault(_pagedown(rel.offset), []).append((rel.offset, val))
        self.plt_lo, self.plt_hi = 0, 0
        r = con.execute("SELECT start, end FROM regions WHERE name = 'plt'").fetchone()
        if r:
            self.plt_lo, self.plt_hi = r[0], r[1]
        self.ro = [(r[0], r[1]) for r in con.execute("SELECT start, end FROM regions WHERE name IN ('rodata','relro')")]
        self.writable = [(r[0], r[1]) for r in con.execute(
            "SELECT start, end FROM regions WHERE name IN ('data','bss')")]
        self.thunks = {r[0]: r[1] for r in con.execute(
            "SELECT addr, thunk_target FROM functions WHERE kind = 'thunk' AND thunk_target IS NOT NULL")}
        self._cache: dict[int, bytes] = {}
        self.tables, self.vptrs = table_identities(self)

    def page(self, v: int) -> bytes:
        """Contents of the image page at original address v (page aligned)."""
        p = self._cache.get(v)
        if p is not None:
            return p
        buf = bytearray(PAGE)
        for s in self.segs:
            lo, hi = max(v, s.vaddr), min(v + PAGE, s.vaddr + s.filesz)
            if lo < hi:
                o = s.offset + (lo - s.vaddr)
                buf[lo - v:hi - v] = self.elf.data[o:o + (hi - lo)]
        for off, val in self.patches.get(v, ()):
            if off + 8 <= v + PAGE:
                struct.pack_into("<Q", buf, off - v, val & 0xFFFFFFFFFFFFFFFF)
        p = bytes(buf)
        if len(self._cache) < 4096:
            self._cache[v] = p
        return p

    def in_image(self, a: int) -> bool:
        return BASE <= a < BASE + self.end

    def is_writable(self, v: int) -> bool:
        return any(lo <= v < hi for lo, hi in self.writable)

    def is_rodata(self, v: int) -> bool:
        return any(lo <= v < hi for lo, hi in self.ro)


# ---- name resolution ------------------------------------------------------------------
def table_identities(image):
    """Index complete relocated primary tables. Equal candidates are ambiguous."""
    path = os.path.join(dbm.ROOT, "db", "curated", "vtables.csv")
    entries, addresses = {}, {}
    with open(path, newline="", encoding="utf8") as src:
        for row in csv.DictReader(src):
            start = int(row["addr"], 16)
            count = int(row["n_slots"])
            if row["region"] != "relro" or count < 1:
                continue
            length = (count + 2)*8
            if length > 65536 or not any(lo <= start and start + length <= hi for lo, hi in image.ro):
                continue
            first = _pagedown(start)
            pages = b"".join(image.page(p) for p in range(first, start+length, PAGE))
            data = pages[start-first:start-first+length]
            if len(data) != length or data[:16] != bytes(16):
                continue
            value = BASE + start + 16
            addresses[value] = data
            entries[data] = value if entries.get(data, value) == value else None
    return entries, addresses


def process_state_slots(obj, sec_addr, blob, image):
    """Identify the three empty virtuals by role in the base table.

    The linker folded each into an existing return instruction. Require
    the exact seven-slot base layout, named local definition and a single
    RET on both sides. These identities are for table comparison only.
    """
    base = image.vptrs.get(BASE + 0x14edf80)
    if base is None or len(base) != 72:
        return {}
    slots = struct.unpack_from("<7Q", base, 16)
    if tuple(x - BASE for x in slots[:3] + slots[6:]) != (
            0xa7d4a0, 0xa7d4b0, 0xa7d4c0, 0xa7d4d0):
        return {}
    roles = {"_ZN19Unk_ProcessStateObj5EnterEv": 3,
             "_ZN19Unk_ProcessStateObj4ExitEv": 4,
             "_ZN19Unk_ProcessStateObj6UpdateEv": 5}
    verified = {}
    for symbol in obj.symbols:
        index = roles.get(symbol.name)
        if index is None or symbol.shndx not in sec_addr or symbol.type != 2 or symbol.size != 1:
            continue
        location = sec_addr[symbol.shndx] + symbol.value
        offset = location - OBJ_BASE
        target = slots[index]
        if (0 <= offset < len(blob) and blob[offset] == 0xc3
                and image.elf.read(target - BASE, 1) == b"\xc3"):
            verified[index, location] = target
    return verified


def table_aliases(obj, sec_addr, blob, entries, folded=None):
    """Preserve object bytes. Only recognize exact whole-table identity for comparison."""
    found, locations = {}, {}
    for symbol in obj.symbols:
        if (symbol.shndx not in sec_addr or not symbol.name.startswith("_ZTV")
                or symbol.type != 1 or symbol.size < 24 or symbol.size % 8):
            continue
        section = obj.sections[symbol.shndx]
        if (section.flags & 6) != 2 or symbol.value + symbol.size > section.size:
            continue
        start = sec_addr[symbol.shndx] + symbol.value
        offset = start - OBJ_BASE
        if offset < 0 or offset + symbol.size > len(blob):
            continue
        table = bytes(blob[offset:offset+symbol.size])
        target = entries.get(table)
        if target is None and folded and len(table) == 72:
            # Compare a temporary key. Keep the actual local bytes for
            # mutation checks and leave the executed object untouched.
            key = bytearray(table)
            for i in (3, 4, 5):
                pos = 16 + 8*i
                local = struct.unpack_from("<Q", table, pos)[0]
                if (i, local) in folded:
                    struct.pack_into("<Q", key, pos, folded[i, local])
            target = entries.get(bytes(key))
        if target is not None:
            found[start+16] = (target, table)
            locations.setdefault(target, set()).add(start)
    return {p: pair for p, pair in found.items() if len(locations[pair[0]]) == 1}


def reviewed_symbols(functions):
    """Use only the original targets of reviewed call-site bindings.

    Thunks keep their own addresses. Never substitute a body solely because
    it has the same code hash, and never override explicit marker evidence.
    """
    folder = os.path.dirname(__file__)
    table = {}
    for filename, column in (("internal_symbols.csv", "reference"),
                             ("link_symbols.csv", "symbol"),
                             ("provider_symbols.csv", "reference")):
        path = os.path.join(folder, filename)
        with open(path, newline="", encoding="utf8") as src:
            for row in csv.DictReader(src):
                sym, address = row[column], int(row["address"], 16)
                if address not in functions:
                    continue
                if table.setdefault(sym, address) != address:
                    raise ValueError(f"conflicting reviewed targets for {sym}")
    # Global allocation overloads in memory-new-malloc-ps4.cpp. The standard
    # marker parser does not extract unqualified names containing a space.
    for name, addr in (("_Znwm", 0xc81010), ("_Znam", 0xc81030),
                       ("_ZdlPv", 0xc81050), ("_ZdaPv", 0xc81070)):
        if addr in functions and table.setdefault(name, addr) != addr:
            raise ValueError(f"conflicting allocation target for {name}")
    return table


def complete_constructors(markers, elf):
    """Match reviewed complete constructors using independent direct calls.

    Do not infer identity between arbitrary C1 and C2 variants.
    Require all direct call witnesses to confirm the same overload.
    """
    from .emu_variants import CONSTRUCTORS
    result = {}
    for symbol, pcs in CONSTRUCTORS.items():
        sites = markers.get(symbol.replace("C1E", "C2E"), ())
        if symbol in markers or len(sites) != 1 or not pcs:
            continue
        target = next(iter(sites))[1]
        for pc in pcs:
            instruction = elf.read(pc, 5)
            if (len(instruction) != 5 or instruction[0] != 0xe8
                    or pc + 5 + struct.unpack_from("<i", instruction, 1)[0] != target):
                break
        else:
            result[symbol] = target
    return result


def complete_destructors(markers, pointers, functions):
    """Use the Itanium complete/deleting pair only with two explicit anchors.

    Require a single primary table containing the marked base and deleting
    destructors as adjacent slots. Exclude ambiguous tables and pairs. The
    compiler's complete destructor may have its own section or a different
    body, so code similarity alone cannot establish this binding.
    """
    pairs = {}
    for pointer, table in pointers.items():
        slots = [v - BASE for v, in struct.iter_unpack("<Q", table[16:])]
        for first, second in zip(slots, slots[1:]):
            pairs.setdefault(second, []).append(first)
    found = {}
    for name, sites in markers.items():
        if not (name.startswith("_ZN") and name.endswith("D0Ev") and len(sites) == 1):
            continue
        path, deleting = next(iter(sites))
        complete = name[:-4] + "D1Ev"
        base = name[:-4] + "D2Ev"
        candidates = pairs.get(deleting, [])
        if len(candidates) != 1 or complete in markers:
            continue
        address = candidates[0]
        if (address != deleting and address in functions
                and markers.get(base) == {(path, address)}):
            found[complete] = address
    return found


class Names:
    """Object symbol name -> original address."""

    _PH = re.compile(r"(?:^|::)(?:sub|g|vt|loc|off|unk|str|tbl)_([0-9a-fA-F]{6,8})$")

    def __init__(self, con):
        from . import build, objdiff
        self.res = objdiff.Resolver(con)
        self.funcs = {r[0]: r[1] for r in con.execute("SELECT addr, kind FROM functions")}
        self.reviewed = reviewed_symbols(self.funcs)
        self.by_sym, self.by_name = {}, {}
        self.marker_sites = {}
        for path in glob.glob(os.path.join(build.SRC, "**", "*.cpp"), recursive=True):
            try:
                for addr, name in build.markers(path):
                    if name.startswith("sym="):
                        self.by_sym[name[4:]] = addr
                        self.marker_sites.setdefault(name[4:], set()).add((path, addr))
                    elif "::" in name:
                        self.by_name.setdefault(name, set()).add(addr)
            except OSError:
                pass
        self.complete = {}
        self.constructors = {}
        self._dm = {}

    def demangle(self, names):
        from . import build
        todo = [n for n in names if n not in self._dm]
        if todo:
            self._dm.update(build.demangle(todo))
        return {n: self._dm.get(n, n) for n in names}

    def lookup(self, raw: str, want_func: bool | None = None) -> int | None:
        if raw in self.by_sym:
            return self.by_sym[raw]
        if want_func is not False and raw in getattr(self, "constructors", {}):
            return self.constructors[raw]
        c = self.res(raw)
        if c:
            a = self._pick(c, want_func)
            if a is not None:
                return a
        if want_func is not False and raw in self.reviewed:
            return self.reviewed[raw]
        if want_func is not False and raw in self.complete:
            return self.complete[raw]
        dm = self.demangle([raw])[raw]
        base = re.sub(r"\s+", "", dm.split("(")[0]) if "(" in dm else dm
        m = self._PH.search(base)
        if m:
            return int(m.group(1), 16)
        for cand in (self.res.names.get(base), self.by_name.get(base)):
            if cand:
                a = self._pick(cand, want_func)
                if a is not None:
                    return a
        return None

    def _pick(self, cands, want_func):
        cands = set(cands)
        if len(cands) == 1:
            return next(iter(cands))
        fn = sorted(a for a in cands if a in self.funcs)
        if want_func is not False and len(fn) == 1:
            return fn[0]
        return None


# ---- the recompiled object ------------------------------------------------------------
@dataclass
class Loaded:
    blob: bytearray
    entry: int                       # absolute address of the function under test
    lo: int
    hi: int
    func_end: int                    # end of the function's own section (noreturn detection)
    strings: list                    # [(lo, hi)] of string-literal sections (absolute)
    sections: dict                   # section index -> absolute address
    unresolved: list
    notes: list
    ends: set = field(default_factory=set)    # end addresses of every placed function / code section
    code: list = field(default_factory=list)  # [(lo, hi)] of placed code sections
    vptrs: dict = field(default_factory=dict)


def relocated_initializer(obj, symbol, addr, layout):
    """Prove a local initializer using only self links and exact table identities.

    Keep the object-local copy if an address cannot be derived independently
    from the compiled object. The caller still compares all bytes to the image.
    """
    from . import objdiff as od
    if layout is None:
        return None
    sec_addr, blob, tables = layout
    if symbol.shndx not in sec_addr:
        return None
    start = sec_addr[symbol.shndx] + symbol.value
    offset = start - OBJ_BASE
    if offset < 0 or offset + symbol.size > len(blob):
        return None
    data = bytearray(blob[offset:offset+symbol.size])
    seen = set()
    for rel in obj.relocs.get(symbol.shndx, ()):
        # Restrict to a single, fully understood initialized object.
        pos = rel.offset - symbol.value
        if (rel.type != od.R_64 or pos < 0 or pos + 8 > symbol.size
                or pos % 8 or pos in seen):
            return None
        seen.add(pos)
        pointer = struct.unpack_from("<Q", data, pos)[0]
        if start <= pointer < start + symbol.size:
            canonical = BASE + addr + pointer - start
        elif pointer in tables:
            canonical = tables[pointer][0]
        else:
            return None
        struct.pack_into("<Q", data, pos, canonical)
    return bytes(data)


def local_data_targets(obj, section, image, aliases=None, layout=None):
    """Translate RIP references to unambiguous, address-labelled writable objects.

    For initialized storage require equality of the entire object before
    varying its contents. A static that differs at startup must remain local.
    Require a reviewed binding and complete relocation proof for linked objects.

    A section relocation points to section + addend + distance from the
    displacement to next RIP. That distance also includes any immediate.
    Keep the local copy if the instruction or the exact object is unknown.
    """
    from . import abi, data_layout, objdiff as od
    if not obj.sections[section].flags & od.SHF_EXECINSTR:
        return {}
    relocs = {}
    for rel in obj.relocs.get(section, []):
        sym = obj.symbols[rel.sym]
        if (rel.type == od.R_PC32 and sym.type == od.STT_SECTION
                and 0 < sym.shndx < len(obj.sections)
                and obj.sections[sym.shndx].type in (1, od.SHT_NOBITS)
                and (obj.sections[sym.shndx].flags == 3 or
                     (aliases and obj.sections[sym.shndx].flags == 2))):
            relocs[rel.offset] = (rel, sym)
    if not relocs:
        return {}
    from capstone.x86_const import X86_OP_MEM, X86_REG_RIP
    sections = {sym.shndx for _, sym in relocs.values()}
    objects = {}
    for s in obj.symbols:
        if s.shndx in sections and s.type == od.STT_OBJECT and s.size:
            objects.setdefault(s.shndx, []).append(s)
    result = {}
    for ins in abi.make_decoder().disasm(obj.sections[section].data, 0):
        off = ins.address + ins.disp_offset
        if ins.disp_size != 4 or off not in relocs:
            continue
        rel, sym = relocs[off]
        within = sym.value + rel.addend + ins.address + ins.size - off
        candidates = [s for s in objects.get(sym.shndx, []) if s.value <= within < s.value+s.size]
        if len(candidates) != 1:
            continue
        s = candidates[0]
        label = re.fullmatch(r"_ZL([0-9]+)(g_([0-9a-fA-F]{6,8}))", s.name)
        if s.value + s.size > obj.sections[s.shndx].size:
            continue
        if aliases and s.index in aliases:
            addr = aliases[s.index]
        elif label and int(label[1]) == len(label[2]) and s.bind == 0:
            addr = int(label[3], 16)
        else:
            continue
        storage = obj.sections[s.shndx]
        if storage.flags == 2:
            # The alias validator has checked the complete read-only array.
            if not aliases or s.index not in aliases or ins.mnemonic != "lea":
                continue
        elif not any(lo <= addr and addr + s.size <= hi for lo, hi in image.writable):
            continue
        elif storage.type == od.SHT_NOBITS:
            if not data_layout.BSS_START <= addr < addr + s.size <= data_layout.BSS_END:
                continue
        else:
            if addr + s.size > data_layout.BSS_START or s.size > 65536:
                continue
            candidate = storage.data[s.value:s.value+s.size]
            if obj.relocs.get(s.shndx):
                if not aliases or s.index not in aliases:
                    continue
                candidate = relocated_initializer(obj, s, addr, layout)
                if candidate is None:
                    continue
            first = _pagedown(addr)
            pages = b"".join(image.page(p) for p in range(first, addr + s.size, PAGE))
            initial = pages[addr-first:addr-first+s.size]
            if len(initial) != s.size or candidate != initial:
                continue
        memory = [o for o in ins.operands if o.type == X86_OP_MEM and o.mem.base == X86_REG_RIP]
        # LEA forms an address without accessing a destination-width
        # memory operand. The unique containing object was checked above.
        if len(memory) != 1 or (ins.mnemonic != "lea" and within + memory[0].size > s.value + s.size):
            continue
        result[off] = addr - s.value + sym.value
    return result


def plain_marker_targets(marks, functions, demangled, mapping):
    """Only unambiguous, plain free-function markers in this object."""
    from collections import Counter
    labels = Counter(name for _, name in marks)
    bases = {raw: pretty.split("(")[0].strip() for raw, pretty in demangled.items()}
    names = Counter(bases[s.name].rsplit("::", 1)[-1] for s in functions)
    markers = dict(marks)
    result = {}
    for symbol in functions:
        name = bases[symbol.name]
        addr = mapping.get(symbol.name)
        if (symbol.bind == 1 and symbol.shndx and symbol.size and re.fullmatch(r"[a-zA-Z_]\w*", name)
                and labels[name] == names[name] == 1 and markers.get(addr) == name):
            result[symbol.index] = addr
    return result


def confirmed_tail_target(obj, wrapper, target, caller):
    """Resolve a sole direct terminal jump when its marker and recorded edge agree."""
    from . import objdiff as od
    if caller is None or wrapper.shndx == target.shndx:
        return None
    addr = getattr(obj, "_plain_markers", {}).get(target.index)
    relocs = obj.relocs.get(wrapper.shndx, ())
    if addr is None or len(relocs) != 1:
        return None
    con, start, size = caller
    section = obj.sections[wrapper.shndx]
    r = relocs[0]
    if (r.sym != target.index or r.type != od.R_PLT32 or r.addend != -4
            or wrapper.value != 0 or wrapper.size != size or size != section.size or size < 5
            or r.offset != size-4 or section.data[-5] != 0xe9):
        return None
    edges = con.execute("SELECT src_addr,dst FROM xrefs WHERE src_func=? AND kind='tail'",
                        (start,)).fetchall()
    if len(edges) == 1 and tuple(edges[0]) == (start+size-5, addr):
        return addr
    return None


def load_object(obj, fsym, names: Names, image: Image, source=None, caller=None) -> Loaded:
    """Place the sections reachable from `fsym` at OBJ_BASE and apply their relocations."""
    from . import objdiff as od
    aliases = emu_data.aliases(obj, image, source)
    secs = obj.sections
    syms = obj.symbols

    def resolve_global(s):
        """Original address for a symbol that stands for something in the image, else None."""
        if s.index == fsym.index:
            return None
        if s.type == od.STT_SECTION or not s.name or s.name.startswith(".L"):
            return None
        if s.shndx == 0:
            return names.lookup(s.name, want_func=None)
        if s.index in aliases and s.bind == 1:
            return aliases[s.index]
        if s.bind == 0 and s.type != od.STT_FUNC:
            return None              # local data (string tables, statics): keep the object's copy
        address = names.lookup(s.name, want_func=s.type == od.STT_FUNC or None)
        if address is None and s.type == od.STT_FUNC:
            return confirmed_tail_target(obj, fsym, s, caller)
        return address

    target_of = {}                   # symbol index -> ('orig', addr) | ('local', shndx, value) | ('unres', name)
    need = [fsym.shndx]
    placed = {}
    order = []
    unresolved = []
    while need:
        si = need.pop()
        if si in placed or not (0 < si < len(secs)):
            continue
        placed[si] = None
        order.append(si)
        for r in obj.relocs.get(si, []):
            s = syms[r.sym]
            if r.sym in target_of:
                t = target_of[r.sym]
            else:
                a = resolve_global(s)
                if a is not None:
                    t = ("orig", a)
                elif s.shndx not in (0, 0xFFF1, 0xFFF2) and s.shndx < len(secs):
                    t = ("local", s.shndx, s.value)
                else:
                    t = ("unres", s.name)
                    unresolved.append(s.name)
                target_of[r.sym] = t
            if t[0] == "local":
                need.append(t[1])
    # layout
    addr = OBJ_BASE
    blob = bytearray()
    sec_addr = {}
    for si in order:
        s = secs[si]
        if not s.flags & od.SHF_ALLOC:
            continue
        al = max(s.align, 16)
        while (OBJ_BASE + len(blob)) % al:
            blob.append(0xCC if s.flags & od.SHF_EXECINSTR else 0)
        sec_addr[si] = OBJ_BASE + len(blob)
        blob += s.data if s.type != od.SHT_NOBITS else b"\0" * s.size
    got_base = OBJ_BASE + ((len(blob) + 15) & ~15)
    blob += b"\0" * ((got_base - OBJ_BASE) - len(blob))
    got = {}
    unres_slot = {}

    def abs_target(t):
        if t[0] == "orig":
            return BASE + t[1]
        if t[0] == "local":
            return sec_addr.get(t[1], UNRES_BASE) + t[2]
        if t[1] not in unres_slot:
            unres_slot[t[1]] = UNRES_BASE + 0x100 * (len(unres_slot) + 1)
        return unres_slot[t[1]]

    def got_slot(t, S):
        nonlocal blob
        if t[0] == "orig" and (t[1] in image._got_like):
            return BASE + t[1]                   # the original GOT / data-import slot itself
        key = S
        if key not in got:
            got[key] = OBJ_BASE + len(blob)
            blob += struct.pack("<Q", S & 0xFFFFFFFFFFFFFFFF)
        return got[key]

    notes = []
    for si in order:
        if si not in sec_addr:
            continue
        base = sec_addr[si]
        for r in obj.relocs.get(si, []):
            t = target_of[r.sym]
            S = abs_target(t)
            if t[0] == "orig" and r.type in (od.R_PC32, od.R_PLT32, od.R_64, od.R_32S, od.R_32) \
                    and t[1] in image._data_slot:
                S = struct.unpack_from("<Q", image.page(_pagedown(t[1])), t[1] - _pagedown(t[1]))[0]
            P = base + r.offset
            off = P - OBJ_BASE
            if r.type in (od.R_PC32, od.R_PLT32):
                v = S + r.addend - P
                if not -2**31 <= v < 2**31:
                    raise Unsupported("PC32 relocation out of range")
                struct.pack_into("<i", blob, off, v)
            elif r.type in (od.R_GOTPCREL, 41, 42):
                G = got_slot(t, S)
                struct.pack_into("<i", blob, off, G + r.addend - P)
            elif r.type == od.R_64:
                struct.pack_into("<Q", blob, off, (S + r.addend) & 0xFFFFFFFFFFFFFFFF)
            elif r.type == od.R_PC64:
                struct.pack_into("<q", blob, off, S + r.addend - P)
            elif r.type in (od.R_32, od.R_32S):
                raise Unsupported("absolute 32-bit relocation (non-PIC code)")
            else:
                raise Unsupported("relocation type %s not supported (TLS?)" % od.rname(r.type))
    # Defer verified local storage until data and virtual tables are relocated.
    folded = process_state_slots(obj, sec_addr, blob, image)
    tables = table_aliases(obj, sec_addr, blob, image.tables, folded)
    for si, base in sec_addr.items():
        writable = local_data_targets(obj, si, image, aliases, (sec_addr, blob, tables))
        if not writable:
            continue
        for r in obj.relocs.get(si, ()):
            if r.type != od.R_PC32 or r.offset not in writable:
                continue
            pc = base + r.offset
            value = BASE + writable[r.offset] + r.addend - pc
            if not -2**31 <= value < 2**31:
                raise Unsupported("data relocation out of range")
            struct.pack_into("<i", blob, pc - OBJ_BASE, value)
    fsec = sec_addr[fsym.shndx]
    ends, code = set(), []
    for si, a in sec_addr.items():
        if secs[si].flags & od.SHF_EXECINSTR:
            ends.add(a + secs[si].size)
            code.append((a, a + secs[si].size))
    for s in obj.functions():
        if s.shndx in sec_addr:
            ends.add(sec_addr[s.shndx] + s.value + s.size)
    strings = [(sec_addr[si], sec_addr[si] + secs[si].size) for si in sec_addr
               if secs[si].flags & od.SHF_STRINGS or secs[si].name.startswith(".rodata.str")]
    return Loaded(blob, fsec + fsym.value, OBJ_BASE, OBJ_BASE + len(blob), fsec + fsym.value + fsym.size,
                  strings, sec_addr, sorted(set(unresolved)), notes, ends, code,
                  tables)


# ---- one emulated side ------------------------------------------------------------------
@dataclass
class Outcome:
    end: tuple = ()
    ret: object = None
    regs: tuple = ()
    calls: list = field(default_factory=list)
    traps: list = field(default_factory=list)
    mem: dict = field(default_factory=dict)
    written: set = field(default_factory=set)
    timeout: bool = False
    invalid_bool: bool = False


def handle_output(side, destination, pack):
    """Output contract of 0x898520, including store-before-read on aliasing.

    Preserve the call in both traces. If the harness cannot access a
    required byte, leave the case undecided rather than inventing a value.
    """
    if not side.write(destination, b"\xff" * 4):
        return False
    if not pack:
        return True
    payload = side.read(pack + 12, 4)
    return payload is not None and len(payload) == 4 and side.write(destination, payload)


def body_handle_output(side, destination, body):
    """0xa6dec0 reads the body before assigning the two handle fields."""
    slot = identity = 0
    if body:
        packed = side.read(body + 0x50, 8)
        if packed is None or len(packed) != 8:
            return False
        identity = int.from_bytes(packed[:4], "little")
        if identity:
            index = int.from_bytes(packed[4:6], "little")
            if index >= 0x2000:  # assertion path, not a valid table lookup
                return False
            base = side.read(BASE + 0x1513018, 8)
            if base is None or len(base) != 8:
                return False
            slot = (int.from_bytes(base, "little") + index * 8) & ((1 << 64) - 1)
    return side.write(destination, struct.pack("<QI", slot, identity))


class Side:
    def __init__(self, image: Image, lo: int, hi: int, func_end: int, obj: Loaded | None, is_orig: bool, vectors=(), counters=()):
        import unicorn as U
        from unicorn import x86_const as X
        self.U, self.X = U, X
        self.image = image
        self.lo, self.hi, self.func_end = lo, hi, func_end
        self.obj = obj
        self.is_orig = is_orig
        self.vectors = vectors
        self.counters = counters
        self.cov = set() if is_orig else None
        self.ctx = None
        self.make()

    def make(self):
        """(Re)create the emulator.  Needed after a CPU exception: unicorn keeps exception state."""
        U, X, obj = self.U, self.X, self.obj
        uc = U.Uc(U.UC_ARCH_X86, U.UC_MODE_64)
        self.uc = uc
        self.initial_flags = uc.reg_read(X.UC_X86_REG_EFLAGS)
        self.initial_mxcsr = uc.reg_read(X.UC_X86_REG_MXCSR)
        A = U.UC_PROT_ALL
        uc.mem_map(STACK_BASE, STACK_SIZE, A)
        uc.mem_map(SENTINEL, PAGE, A)
        uc.mem_write(SENTINEL, b"\xf4" * PAGE)
        if getattr(self.image, "split_scratch", False):
            # Opt-in control for missing write hooks observed on Unicorn 2.1.4
            # after unaligned stores. Preserve addresses and the extra tail page.
            for page in range(SCR_BASE, SCR_BASE + SCR_SIZE + PAGE, PAGE):
                uc.mem_map(page, PAGE, A)
        else:
            uc.mem_map(SCR_BASE, SCR_SIZE + PAGE, A)
        uc.mem_map(IMP_BASE, 0x10_0000, A)
        uc.mem_map(UNRES_BASE, 0x10_0000, A)
        self.obj_pages = 0
        if obj is not None:
            n = (len(obj.blob) + PAGE - 1) & ~(PAGE - 1)
            uc.mem_map(OBJ_BASE, max(n, PAGE), A)
            uc.mem_write(OBJ_BASE, bytes(obj.blob))
            self.obj_pages = max(n, PAGE)
        self.mapped = set()
        self.dirty = set()
        self.auto = set()
        self.R = {n: getattr(X, "UC_X86_REG_" + n.upper()) for n in
                  ("rax", "rbx", "rcx", "rdx", "rsi", "rdi", "rbp", "rsp", "r8", "r9", "r10", "r11", "r12", "r13",
                   "r14", "r15", "rip")}
        self.XMM = [getattr(X, "UC_X86_REG_XMM%d" % i) for i in range(16)]
        self.YMM = [getattr(X, "UC_X86_REG_YMM%d" % i) for i in range(16)]
        uc.hook_add(U.UC_HOOK_MEM_UNMAPPED, self._unmapped)
        uc.hook_add(U.UC_HOOK_MEM_WRITE, self._write)
        # calls: any block outside the function; coverage: blocks inside it (original side only)
        if self.lo > 0:
            uc.hook_add(U.UC_HOOK_BLOCK, self._outside, None, 0, self.lo - 1)
        uc.hook_add(U.UC_HOOK_BLOCK, self._outside, None, self.hi, 0xFFFFFFFFFFFFFFFF)
        if self.cov is not None:
            uc.hook_add(U.UC_HOOK_BLOCK, self._inside, None, self.lo, self.hi - 1)
        uc.hook_add(U.UC_HOOK_INTR, self._intr)
        from . import vex, wide
        wide.install(self)
        for address, length, mnemonic, operands in self.vectors:
            if mnemonic in wide.BOTH_WIDTHS:
                continue
            choice = vex.candidate(mnemonic, operands)
            if choice:
                uc.hook_add(U.UC_HOOK_CODE, vex.execute, (self, mnemonic, choice, length), address, address)
        for address, length in self.counters:
            uc.hook_add(U.UC_HOOK_CODE, self._counter, length, address, address)
        self.lane_cache = {}
        uc.hook_add(U.UC_HOOK_INSN_INVALID, self._invalid)
        self.stale = False

    def _counter(self, uc, address, size, length):
        """Use a replayable virtual clock and observe every read in order."""
        ctx = self.ctx
        if length != 2 or self.read(address, length) != b"\x0f\x31":
            ctx.end = ("unemulated", "rdtsc")
            uc.emu_stop()
            return
        if ctx.ticks >= CALL_LIMIT:
            ctx.end = ("limit",)
            uc.emu_stop()
            return
        seed = ctx.env.seed
        # Include low-word rollover cases. The stride varies between seeds.
        tick = ((seed + 1) << 32) + (0xfffffff0 if seed % 2 else 12345)
        tick += (17 + seed % 4096) * ctx.ticks
        # Unequal intervals expose code that subtracts the wrong pair of reads.
        tick += ctx.ticks * (ctx.ticks - 1) // 2
        ctx.calls.append(("rdtsc", ctx.ticks))
        ctx.ticks += 1
        uc.reg_write(self.R["rax"], tick & 0xffffffff)
        uc.reg_write(self.R["rdx"], (tick >> 32) & 0xffffffff)
        uc.reg_write(self.R["rip"], address + length)

    # -- memory
    def ensure(self, a: int, n: int) -> bool:
        """Map image pages covering [a, a+n); False if some part is outside every mapped area."""
        p = _pagedown(a)
        while p < a + n:
            if p not in self.mapped:
                if not self.image.in_image(p):
                    try:
                        self.uc.mem_read(p, 1)
                    except self.U.UcError:
                        return False
                    p += PAGE
                    continue
                self.uc.mem_map(p, PAGE, self.U.UC_PROT_ALL)
                self.uc.mem_write(p, self.image.page(p - BASE))
                self.mapped.add(p)
            p += PAGE
        return True

    def read(self, a, n):
        if not self.ensure(a, n):
            return None
        try:
            return bytes(self.uc.mem_read(a, n))
        except self.U.UcError:
            return None

    def write(self, a, data):
        if not self.ensure(a, len(data)):
            return False
        self.uc.mem_write(a, bytes(data))
        for p in range(_pagedown(a), a + len(data), PAGE):
            self.dirty.add(p)
        if self.ctx is not None:
            self.ctx.written.update(x for x in range(a, a + len(data)) if not STACK_BASE <= x < ENTRY_RSP)
        return True

    def reset(self):
        # A previous trial can set sticky exception flags or change rounding.
        self.uc.reg_write(self.X.UC_X86_REG_EFLAGS, self.initial_flags)
        self.uc.reg_write(self.X.UC_X86_REG_MXCSR, self.initial_mxcsr)
        for p in self.auto:
            self.uc.mem_unmap(p, PAGE)
            self.dirty.discard(p)
        self.auto.clear()
        for p in self.dirty:
            if p in self.mapped:
                self.uc.mem_write(p, self.image.page(p - BASE))
            elif self.obj is not None and OBJ_BASE <= p < OBJ_BASE + self.obj_pages:
                chunk = bytes(self.obj.blob[p - OBJ_BASE:p - OBJ_BASE + PAGE])
                self.uc.mem_write(p, chunk + b"\0" * (PAGE - len(chunk)) if len(chunk) < PAGE else chunk)
            elif p == SENTINEL:
                self.uc.mem_write(p, b"\xf4" * PAGE)
            elif (STACK_BASE <= p < STACK_BASE + STACK_SIZE or p == SCR_BASE + SCR_SIZE
                  or IMP_BASE <= p < IMP_BASE + 0x10_0000 or UNRES_BASE <= p < UNRES_BASE + 0x10_0000):
                self.uc.mem_write(p, b"\0" * PAGE)
        self.dirty.clear()

    # -- hooks
    def _invalid(self, uc, _ud):
        from . import abi, lanes
        rip = uc.reg_read(self.R["rip"])
        if not self.internal(rip):
            return False
        if rip not in self.lane_cache:
            code = self.read(rip, min(15, self.hi - rip)) or b""
            ins = next(abi.make_decoder().disasm(code, rip), None)
            self.lane_cache[rip] = (code, ins)
        code, ins = self.lane_cache[rip]
        if ins is None or self.read(rip, ins.size) != code[:ins.size]:
            return False
        if rip in self.wide and ("ymm" in ins.op_str or ins.mnemonic.startswith("vzero")):
            from . import wide
            wide.execute(uc, rip, ins.size, self)
            return self.ctx.end is None
        if not lanes.apply(self, ins):
            return False
        if self.cov is not None:
            self.cov.add((rip, ins.size))
        return True

    def _unmapped(self, uc, access, address, size, value, _ud):
        if self.image.in_image(address) and _pagedown(address) not in self.mapped:
            self.ensure(address, max(size, 1))
            return True
        p = _pagedown(address)
        if WILD_LO <= p < WILD_HI and len(self.auto) < WILD_MAX and self.ctx is not None:
            # a pointer that came from generated data: give it a deterministic page (same on both sides)
            k = (p * 0x9E3779B97F4A7C15 >> 40) % (SCR_SIZE // PAGE)
            uc.mem_map(p, PAGE, self.U.UC_PROT_ALL)
            uc.mem_write(p, self.ctx.env.scratch[k * PAGE:(k + 1) * PAGE])
            self.auto.add(p)
            if _pagedown(address + max(size, 1) - 1) != p:
                return self._unmapped(uc, access, p + PAGE, 1, value, _ud)
            return True
        kind = {19: "read", 20: "write", 21: "fetch"}.get(access, str(access))
        if address < WILD_LO:
            self.ctx.end = ("fault", "null-page")     # which field of a null object is touched first is not compared
        elif address >= WILD_HI:
            self.ctx.end = ("fault", "non-canonical")  # a generated 64-bit value used as a pointer
        else:
            self.ctx.end = ("fault", kind, self.canon(address))
        return False

    def _write(self, uc, access, address, size, value, _ud):
        ctx = self.ctx
        if ctx is None:
            return
        self.dirty.add(_pagedown(address))
        if _pagedown(address + size - 1) != _pagedown(address):
            self.dirty.add(_pagedown(address + size - 1))
        if STACK_BASE <= address < ENTRY_RSP:
            return                                   # the function's own frame (and below)
        ctx.written.update(range(address, address + size))

    def _intr(self, uc, intno, _ud):
        ctx = self.ctx
        if intno == 0x41:
            ctx.traps.append(len(ctx.calls))
            ctx.calls.append(("trap", 0x41))
            return
        ctx.end = ("trap", intno)
        uc.emu_stop()

    def internal(self, a):
        return self.lo <= a < self.hi

    def _inside(self, uc, address, size, _ud):
        self.cov.add((address, size))

    def _outside(self, uc, address, size, _ud):
        if address == SENTINEL or self.ctx is None:
            return
        self.stub(address)

    # -- calls
    def canon_callee(self, a):
        im = self.image
        if im.in_image(a):
            v = a - BASE
            seen = 0
            while v in im.thunks and seen < 4:
                v = im.thunks[v]
                seen += 1
            return v
        if IMP_BASE <= a < IMP_BASE + 0x10_0000:
            return ("imp", (a - IMP_BASE) // 0x40)
        if SCR_BASE <= a < SCR_BASE + SCR_SIZE + PAGE:
            return ("scratch", a - SCR_BASE)
        if UNRES_BASE <= a < UNRES_BASE + 0x10_0000:
            return ("unresolved", a - UNRES_BASE)
        return ("addr", a)

    def stub(self, address):
        uc, R, ctx = self.uc, self.R, self.ctx
        rsp = uc.reg_read(R["rsp"])
        raw = self.read(rsp, 8)
        if raw is None:
            ctx.end = ("bad-stack-at-call", self.canon_callee(address))
            uc.emu_stop()
            return
        ret = struct.unpack("<Q", raw)[0]
        callee = self.canon_callee(address)
        name = self.image.imp_name.get(callee) if isinstance(callee, int) else None
        if name in BUILTINS:
            ok = self.builtin(name)
            if not ok:
                return
        else:
            iw, sw = ctx.arg_counts(callee)
            args = tuple(self.canon(uc.reg_read(R[r])) if w == 64 else uc.reg_read(R[r]) & ((1 << w) - 1)
                         for r, w in zip(INT_REGS, iw))
            fargs = tuple(uc.reg_read(self.XMM[i]) & ((1 << w) - 1) for i, w in enumerate(sw))
            k = ctx.ncalls                     # builtins and traps do not shift the stub results
            ctx.ncalls += 1
            if k >= CALL_LIMIT:
                ctx.end = ("limit",)
                uc.emu_stop()
                return
            ctx.calls.append(("call", callee, args, fargs))
            rv, fv = ctx.env.stub_value(k)
            if callee == 0x898520:
                if not handle_output(self, uc.reg_read(R["rdi"]), uc.reg_read(R["rsi"])):
                    ctx.end = ("unemulated", "handle output")
                    uc.emu_stop()
                    return
            elif callee == 0xa6dec0:
                if not body_handle_output(self, uc.reg_read(R["rdi"]), uc.reg_read(R["rsi"])):
                    ctx.end = ("unemulated", "body handle output")
                    uc.emu_stop()
                    return
            rv = stub_integer_result(rv, callee, self.image.bool_returns)
            uc.reg_write(R["rax"], rv)
            uc.reg_write(R["rdx"], ctx.env.clobber[0])
            uc.reg_write(self.YMM[0], fv)
            for i, r in enumerate(("rcx", "rsi", "rdi", "r8", "r9", "r10", "r11")):
                uc.reg_write(R[r], ctx.env.clobber[i + 1])
            for i in range(1, 16):
                uc.reg_write(self.YMM[i], ctx.env.xclobber)
        uc.reg_write(R["rsp"], rsp + 8)
        if ret == SENTINEL:
            uc.reg_write(R["rip"], SENTINEL)
            return
        if not self.internal(ret):
            ctx.end = ("return-to-outside", callee)
            uc.emu_stop()
            return
        nxt = self.read(ret, 2)
        at_end = ret >= self.func_end if self.obj is None else ret in self.obj.ends
        if at_end or nxt == b"\x0f\x0b" or (nxt or b"")[:1] == b"\xcc":
            ctx.end = ("noreturn", callee)
            uc.emu_stop()
            return
        uc.reg_write(R["rip"], ret)

    def builtin(self, name) -> bool:
        uc, R, ctx = self.uc, self.R, self.ctx
        a0, a1, a2 = (uc.reg_read(R[r]) for r in ("rdi", "rsi", "rdx"))

        def fail(what):
            if what == "range" and min(a0, a1) < WILD_LO:
                ctx.end = ("fault", "null-page")
            elif what == "range" and max(a0, a1) >= WILD_HI:
                ctx.end = ("fault", "non-canonical")
            else:
                ctx.end = ("builtin-fault", name, what)
            uc.emu_stop()
            return False

        def cstr(a, limit=4096):
            out = bytearray()
            while len(out) < limit:
                b = self.read(a + len(out), 1)
                if b is None:
                    return None
                if b == b"\0":
                    return bytes(out)
                out += b
            return None
        if name in ("memcpy", "memmove", "memset", "memcmp", "strncmp", "strncpy") and a2 > 1 << 16:
            return fail("size")
        rv = a0
        if name in ("memcpy", "memmove"):
            d = self.read(a1, a2) if a2 else b""
            if d is None or not self.write(a0, d):
                return fail("range")
        elif name == "memset":
            if a2 and not self.write(a0, bytes([a1 & 0xFF]) * a2):
                return fail("range")
        elif name == "strlen":
            s = cstr(a0)
            if s is None:
                return fail("range")
            rv = len(s)
        elif name in ("strcmp", "strncmp"):
            s, t = cstr(a0), cstr(a1)
            if s is None or t is None:
                return fail("range")
            if name == "strncmp":
                s, t = s[:a2], t[:a2]
            rv = 0
            for x, y in zip(s + b"\0", t + b"\0"):
                if x != y:
                    rv = (x - y) & 0xFFFFFFFFFFFFFFFF
                    break
        elif name == "memcmp":
            s, t = self.read(a0, a2), self.read(a1, a2)
            if s is None or t is None:
                return fail("range")
            rv = 0
            for x, y in zip(s, t):
                if x != y:
                    rv = (x - y) & 0xFFFFFFFFFFFFFFFF
                    break
        elif name == "strcpy":
            s = cstr(a1)
            if s is None or not self.write(a0, s + b"\0"):
                return fail("range")
        elif name == "strncpy":
            s = cstr(a1)
            if s is None:
                return fail("range")
            s = (s + b"\0" * a2)[:a2]
            if a2 and not self.write(a0, s):
                return fail("range")
        uc.reg_write(R["rax"], rv)
        ctx.calls.append(("builtin", name))
        return True

    # -- values
    def canon(self, v):
        """Value -> comparable form (stack frame pointers and string-literal pointers abstracted)."""
        if STACK_BASE <= v < ENTRY_RSP:
            return ("stack",)
        if v in self.image.vptrs:
            table = self.image.vptrs[v]
            if self.read(v-16, len(table)) == table:
                return ("vtable", v-BASE)
            return ("modified-vtable", v-BASE)
        if self.obj is not None and v in self.obj.vptrs:
            target, table = self.obj.vptrs[v]
            if self.read(v-16, len(table)) == table:
                return ("vtable", target-BASE)
        is_str = False
        if self.image.in_image(v) and self.image.is_rodata(v - BASE):
            if any(v - BASE in array for array in emu_data.NUMERIC_ARRAYS):
                return v
            is_str = True
        elif self.obj is not None and OBJ_BASE <= v < OBJ_BASE + len(self.obj.blob):
            if any(lo <= v < hi for lo, hi in self.obj.strings):
                is_str = True
            else:
                return ("objdata", v - OBJ_BASE)
        if is_str:
            # A literal can end just before the last mapped page ends.
            # Do not require the following page when the NUL is in this one.
            first = min(256, PAGE - v % PAGE)
            s = self.read(v, first)
            if s is not None and b"\0" not in s and first < 256:
                tail = self.read(v + first, 256 - first)
                s = s + tail if tail is not None else None
            if s is not None and b"\0" in s:
                t = s[:s.index(b"\0")]
                return ("str", t)           # literal sections: any NUL-terminated bytes (colour codes too)
        return v


# ---- inputs -------------------------------------------------------------------------------
@dataclass
class ParamPlan:
    int_kinds: list          # per int register: ('ptr', nullable) | ('int', bits, signed) | ('bool',)
    sse_bits: list           # per xmm register 32 / 64
    ret: tuple               # ('void',) | ('int', bits) | ('sse', bits) | ('unknown',)
    proto_text: str
    int_used: int
    sse_used: int


class Env:
    """Everything one seed decides: scratch contents, argument values, stub results."""

    def __init__(self, seed: int, plan: ParamPlan):
        self.seed = seed
        rng = random.Random(0x5EED0000 + seed)
        self.mode = seed % 4                                   # 0 zero, 1 pointer-rich, 2 random, 3 small ints
        self.scratch, state = self._seed_data(seed)
        rng.setstate(state)
        self.globals_mode = (seed % 8) >= 4                    # also randomise referenced globals
        self.int_args = []
        for i, k in enumerate(plan.int_kinds):
            if k[0] == "ptr":
                if k[1] and rng.random() < 0.12:
                    self.int_args.append(0)
                else:
                    self.int_args.append(SCR_BASE + i * SCR_BUF + SCR_PTR_OFF)
            else:
                if k[0] == "bool":
                    # Preserve the seed stream and unspecified high register bits.
                    value = self._int(rng, 8, False)
                    self.int_args.append(value & ~0xFE)
                else:
                    self.int_args.append(self._int(rng, k[1], k[2]))
        self.sse_args = [self._float(rng, b) for b in plan.sse_bits]
        self.stack_args = [self._qword(rng) for _ in range(16)]
        self.clobber = [0xC1C1C1C100000000 | (i * 0x1111) for i in range(8)]
        self.xclobber = 0x7FF8DEAD7FC0BEEF
        self._rng_seed = rng.getrandbits(32)

    @classmethod
    @lru_cache(maxsize=64)
    def _seed_data(cls, seed):
        # The scratch pattern is independent of the prototype. Cache immutable
        # bytes and the RNG position, never a mutable generator or a harness.
        rng = random.Random(0x5EED0000 + seed)
        data = cls._scratch(rng, seed)
        return data, rng.getstate()

    @staticmethod
    def _qword(rng):
        r = rng.random()
        if r < 0.4:
            return SCR_BASE + rng.randrange(SCR_N) * SCR_BUF + SCR_PTR_OFF
        if r < 0.7:
            return rng.randrange(0, 17)
        return rng.getrandbits(64)

    @classmethod
    def _scratch(cls, rng, seed) -> bytes:
        mode = seed % 4
        n = SCR_SIZE // 8
        if mode == 0:
            return bytes(SCR_SIZE)
        if mode == 2:
            return rng.randbytes(SCR_SIZE)
        out = bytearray(SCR_SIZE)
        if mode == 1:
            for i in range(n):
                struct.pack_into("<Q", out, i * 8, cls._qword(rng))
        elif (seed // 4) % 2 == 0:
            # every dword the same small value (1..8 across seeds): type tags, counts, flags
            fav = (seed // 8) % 8 + 1
            out[:] = struct.pack("<I", fav) * (SCR_SIZE // 4)
        else:
            vals = (0, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 16, 0xFFFFFFFF)
            for i in range(SCR_SIZE // 4):
                struct.pack_into("<I", out, i * 4, vals[rng.randrange(len(vals))])
        return bytes(out)

    def _int(self, rng, bits, signed):
        if bits == 8 and not signed:
            v = rng.randrange(2) if rng.random() < 0.5 else rng.getrandbits(8)
        else:
            v = rng.choice((0, 1, 2, 3, 7, 8, 15, 16, 31, 32, 63, 64, 100, 255, 256, 4096, -1, -2,
                            0x7FFFFFFF, 0x80000000, 0xFFFF, rng.randrange(0, 64), rng.randrange(0, 64),
                            rng.getrandbits(bits), rng.getrandbits(min(bits, 16))))
        v &= (1 << bits) - 1
        if bits < 32:
            if signed and v >> (bits - 1):
                v |= (0xFFFFFFFF << bits) & 0xFFFFFFFF
        if bits < 64:
            v |= rng.getrandbits(32) << 32 if bits <= 32 else 0
        return v & 0xFFFFFFFFFFFFFFFF

    def _float(self, rng, bits):
        vals = (0.0, 1.0, -1.0, 0.5, 2.0, 100.0, -0.25, 1e-6, 3.5, rng.uniform(-1000, 1000), rng.uniform(0, 1))
        x = rng.choice(vals)
        if bits == 64:
            return struct.unpack("<Q", struct.pack("<d", x))[0]
        return struct.unpack("<I", struct.pack("<f", x))[0] | (0x3F800000 << 32)

    def stub_value(self, k: int):
        r = random.Random((self._rng_seed << 16) ^ (k * 0x9E3779B1))
        x = r.random()
        if x < 0.25:
            rv = 0
        elif x < 0.40:
            rv = 1
        elif x < 0.75:
            rv = SCR_BASE + r.randrange(SCR_N) * SCR_BUF + SCR_PTR_OFF
        elif x < 0.90:
            rv = r.randrange(2, 64)
        else:
            rv = 0xFFFFFFFFFFFFFFFF
        fv = struct.unpack("<I", struct.pack("<f", r.choice((0.0, 1.0, 0.5, -2.0, 10.0))))[0]
        return rv, fv


class RunCtx:
    def __init__(self, env: Env, arg_counts):
        self.env = env
        self.arg_counts = arg_counts
        self.calls = []
        self.ncalls = 0
        self.ticks = 0
        self.traps = []
        self.written = set()
        self.end = None


# ---- prototypes ----------------------------------------------------------------------
_COMMENT = re.compile(r"//[^\n]*|/\*.*?\*/", re.S)


def stub_integer_result(value, callee, bool_returns):
    """Preserve the bits actually defined on all normal return paths."""
    if callee == 0x278fe0:  # single return after mov al, 1
        return (value & ~0xff) | 1
    if callee == 0x817b80:  # common exit at 0x817df1 writes EAX
        return value & 0xffffffff
    return bool_result(value, callee) if callee in bool_returns else value


def sse_result(read, registers, bits):
    if bits == 96:
        # SysV returns a three-float aggregate in two SSE eightbytes.
        xy = read(registers[0]) & ((1 << 64) - 1)
        return xy | ((read(registers[1]) & 0xffffffff) << 64)
    return read(registers[0]) & ((1 << bits) - 1)


def bool_result(value, callee=None):
    """A C++ bool in AL must be 0 or 1. Leave unspecified high bits alone."""
    bit = int(bool(value & 0xff))
    # Every exit of the dictionary erase helper writes EAX as zero or one.
    return bit if callee == 0x158b0 else (value & ~0xff) | bit


def declared_bool_results(directory, aliases=None):
    """Accept unambiguous declarations of address-named callees only."""
    from pathlib import Path
    decl = re.compile(
        r"^[ \t]*(?:(?:static|inline|extern|virtual)[ \t]+)*"
        r"([a-zA-Z_][\w:]*(?:[ \t]*[*&]+)?)[ \t]+sub_([a-fA-F0-9]{6,8})\s*\(",
        re.M)
    types = {}
    alias = re.compile(
        r'\b(sub_([a-fA-F0-9]{6,8}))\s*\([^;{}()]*\)\s*'
        r'__asm__\s*\(\s*"([a-zA-Z_]\w*)"\s*\)\s*;')
    for path in Path(directory).rglob("*.h"):
        text = _COMMENT.sub(" ", path.read_text(encoding="utf-8", errors="replace"))
        if aliases is not None:
            for name, label, symbol in alias.findall(text):
                aliases.setdefault(int(label, 16), set()).add((name, symbol))
        for result, label in decl.findall(text):
            if result != "return":
                types.setdefault(int(label, 16), set()).add(result)
    return {a for a, kinds in types.items() if kinds == {"bool"}}


def source_prototype(path: str, addr: int) -> str | None:
    """Text of the definition header that follows `// @func addr` in a source file."""
    try:
        lines = open(path, encoding="utf-8", errors="replace").read().splitlines()
    except OSError:
        return None
    pat = re.compile(r"^\s*//\s*@func\s+0x0*%x\b" % addr, re.I)
    for i, ln in enumerate(lines):
        if pat.match(ln):
            buf = []
            for nxt in lines[i + 1:i + 30]:
                s = nxt.strip()
                if not buf and (not s or s.startswith(("//", "/*", "*", "#", "template"))):
                    continue
                buf.append(nxt)
                if "{" in nxt or nxt.rstrip().endswith(";"):
                    break
            text = _COMMENT.sub(" ", "\n".join(buf))
            text = text.split("{")[0]
            # constructor initialiser lists: cut at the ':' that follows the parameter list
            depth, cut = 0, len(text)
            for j, ch in enumerate(text):
                if ch == "(":
                    depth += 1
                elif ch == ")":
                    depth -= 1
                    if depth == 0:
                        rest = text[j + 1:]
                        m = re.match(r"\s*(const\s*)?(noexcept\s*)?(override\s*)?:", rest)
                        if m and not rest.lstrip().startswith("::"):
                            cut = j + 1 + rest.index(":")
                        break
            return " ".join(text[:cut].split())
    return None


_TYPEWORDS = {"bool", "void", "int", "char", "short", "long", "float", "double", "unsigned", "signed", "const"}


def parse_sig(text: str):
    """abi.parse_prototype, tolerant of database signatures without a name (`static bool (char* b, ...)`)
    and with alternatives (`void (A*) / void (B*)`: the first one is used)."""
    from . import abi
    if not text:
        return None
    t = text.split(" / ")[0].strip()
    m = re.match(r"^([^()]*?)\s*\(", t)
    if m:
        head = m.group(1).strip()
        last = re.split(r"[\s*&]+", head)[-1] if head else ""
        if not head or head.endswith(("*", "&")) or last in _TYPEWORDS \
                or re.fullmatch(r"[uUiIsS](8|16|32|64)|u?int\d+_t|size_t", last):
            t = head + " __f" + t[len(m.group(1)):].lstrip()
    try:
        return abi.parse_prototype(t)
    except ValueError:
        return None


def make_plan(proto_text: str | None, db_sig: str, ev, expect: str = "",
              alias: str = "") -> ParamPlan:
    proto = None
    if proto_text:
        # Parse a source-declared void constructor as its named function.
        # This does not infer a CRT slot or change the name check below.
        proto_text = re.sub(
            r"^\s*__attribute__\s*\(\(\s*always_inline\s*\)\)\s+", "", proto_text)
        proto_text = re.sub(
            r"^\s*__attribute__\s*\(\(\s*constructor\s*\)\)\s+(?=void\s+)",
            "", proto_text)
        proto = parse_sig(re.sub(
            r"^(\s*(?:static\s+)?void\s+)__attribute__\s*"
            r"\(\(\s*constructor(?:\s*,\s*used)?\s*\)\)\s+",
            r"\1", proto_text))
        # A header may also expose an ordinary C++ constructor through a
        # free function alias. Keep the qualified definition and its receiver.
        if (proto is not None and expect and proto.name != alias
                and proto.name.split("::")[-1] != expect.split("::")[-1]):
            proto = None                     # the text after the marker is not this function's header
    if proto is None and db_sig:
        proto = parse_sig(db_sig)
    ints, sses = [], []
    ret = ("unknown",)
    if proto is not None:
        if proto.qualified and not proto.static and not re.search(r"\bstatic\b", proto.text):
            ints.append(("ptr", False))
        if proto.ret.cls == "int" and proto.ret.bits > 64 or proto.ret.cls == "x87":
            raise Unsupported("return type %r not modelled" % proto.ret.text)
        for p in proto.params:
            if p.cls == "x87":
                raise Unsupported("long double parameter")
            if p.cls == "sse":
                if p.bits > 64:
                    raise Unsupported("vector parameter %r" % p.text)
                sses.append(p.bits)
            elif p.ptr:
                ints.append(("ptr", "&" not in p.text))
            elif p.cls == "int":
                if p.bits > 64:
                    raise Unsupported("128-bit parameter")
                signed = not re.search(r"\bunsigned\b|\b[Uu](8|16|32|64)\b|uint|size_t|\bbool\b", p.text)
                if p.bits == 8 and re.search(r"\bbool\b", p.text):
                    ints.append(("bool",))
                else:
                    ints.append(("int", p.bits, signed))
            else:
                ints.append(("int", 64, True))     # unknown class (struct by value, typedef): one eightbyte
        if proto.ret.cls == "void":
            ret = ("void",)
        elif proto.ret.cls == "int":
            ret = ("bool",) if re.search(r"\bbool\b", proto.ret.text) and not proto.ret.ptr \
                else ("int", proto.ret.bits)
        elif proto.ret.cls == "sse":
            if proto.ret.bits > 64:
                raise Unsupported("vector return")
            ret = ("sse", proto.ret.bits)
        elif proto.ret.text == "Unk_Vec3f":
            ret = ("sse", 96)
        elif proto.ret.text in ("Unk_Vec2", "Unk_HudVec2"):
            # Two floats occupy the low eightbyte of XMM0 under SysV.
            ret = ("sse", 64)
        elif not proto.ret.text:
            ret = ("void",)                          # constructor / destructor
    used_i, used_s = len(ints), len(sses)
    # registers the original reads beyond the prototype: still give them values
    if ev is not None:
        derefs = {r for r, v in ev.arg_reads.items() if v.get("deref")}
    else:
        derefs = set()
    while len(ints) < 6:
        ints.append(("int", 64, True))
    while len(sses) < 8:
        sses.append(32)
    for i, r in enumerate(INT_REGS):
        if r in derefs and ints[i][0] != "ptr":
            ints[i] = ("ptr", True)
    if proto is None:
        # no prototype at all: return width from what the original writes before `ret`
        if ev is not None and ev.rets and all(x["rax"] == "entry" for x in ev.rets):
            ret = ("void",)
        elif ev is not None and ev.rets:
            bits = max((b for x in ev.rets for b in x["rax_bits"]), default=64)
            ret = ("int", bits)
        used_i = ev.int_lb if ev is not None else 6
        used_s = ev.sse_lb if ev is not None else 0
    return ParamPlan(ints, sses, ret, proto.text if proto else "", used_i, used_s)


# ---- the harness -------------------------------------------------------------------------
@dataclass
class Result:
    addr: int
    name: str
    file: str
    verdict: str = ""            # pass | agree-partial | fail | unsupported | error
    reason: str = ""
    seeds: int = 0
    conclusive: int = 0
    returned: int = 0
    coverage: float = 0.0
    uncovered: list = field(default_factory=list)
    divergence: str = ""
    category: str = ""
    normal_coverage: float = 0.0
    attempted: int = 0
    first_difference: int | None = None
    budget: int = 0              # seeds run before the time budget ran out (0: not hit)
    invalid_bool_reference: int = 0
    invalid_bool_object: int = 0
    memory_trials: int = 0
    missed_reference: int = 0
    missed_object: int = 0


def fully_returned_with_bool_check(r: Result) -> bool:
    """Extra evidence gate. Noncanonical AL may come from a synthetic callback."""
    return fully_returned(r) and not (r.invalid_bool_reference or r.invalid_bool_object)


def fully_returned(r: Result) -> bool:
    """All requested trials returned on both sides with complete measured coverage."""
    return (r.verdict == "pass" and not r.budget and r.first_difference is None
            and r.seeds > 0 and r.seeds == r.attempted == r.conclusive == r.returned
            and r.coverage == r.normal_coverage == 1.0)


def startup_entry(obj, fsym, image, addr):
    """Require both the CRT slot and a relocation to this exact object entry."""
    from . import objdiff as od
    if addr not in image.ctors or not fsym.name.startswith("_GLOBAL__sub_I_"):
        return False
    for section in obj.sections:
        if section.name not in (".ctors", ".init_array"):
            continue
        for rel in obj.relocs.get(section.index, ()):
            if rel.type != od.R_64 or rel.offset % 8 or rel.offset + 8 > section.size:
                continue
            sym = obj.symbols[rel.sym]
            if sym.shndx == fsym.shndx and sym.value + rel.addend == fsym.value:
                return True
    return False


class Harness:
    seed_offset = 0

    def __init__(self, con, elf=None, seeds: int = DEFAULT_SEEDS, verbose: bool = False):
        from . import abi
        from .sceelf import SceElf
        self.con = con
        self.elf = elf or SceElf(dbm.ELF_PATH)
        self.image = Image(con, self.elf)
        self.source_aliases = {}
        self.image.bool_returns = declared_bool_results(
            os.path.join(dbm.ROOT, "src", "include"), self.source_aliases)
        self.image._got_like = {r[0] for r in con.execute("SELECT got_addr FROM imports")} | \
                               {r[0] for r in con.execute("SELECT addr FROM data_imports")}
        self.image._data_slot = {r[0] for r in con.execute("SELECT addr FROM data_imports")}
        self.names = Names(con)
        self.names.constructors = complete_constructors(self.names.marker_sites, self.elf)
        self.names.complete = complete_destructors(self.names.marker_sites, self.image.vptrs, self.names.funcs)
        self.seeds = seeds
        self.verbose = verbose
        self.abi = abi.Context(con, self.elf, depth=1)
        self.md = abi.make_decoder()
        self._sigs = {}
        self._objs = {}
        self.assert_funcs = {r[0] for r in con.execute("SELECT addr FROM curation WHERE name LIKE '%Assert%'")}

    # -- callee argument counts
    def arg_counts(self, callee):
        """(widths of the INTEGER-class argument registers, widths of the SSE ones) the callee takes."""
        if not isinstance(callee, int):
            return ((64,), ()) if callee and callee[0] == "scratch" else ((), ())
        if callee in self._sigs:
            return self._sigs[callee]
        out = None
        r = self.con.execute("SELECT signature FROM curation WHERE addr = ?", (callee,)).fetchone()
        p = parse_sig(r[0]) if r and r[0] else None
        if p is not None and p.ret.text:
            if not p.ret.ptr and re.fullmatch(r"(?:const\s+)?bool", p.ret.text.strip()):
                self.image.bool_returns.add(callee)
            else:
                self.image.bool_returns.discard(callee)
        if p is not None and not p.variadic:
            iw = [64 if (x.ptr or x.cls != "int") else max(x.bits, 8) for x in p.params if x.cls != "sse"]
            sw = [x.bits for x in p.params if x.cls == "sse"]
            if p.qualified and not p.static:
                ev = self.abi.analyze(callee, 0)
                if ev is None or ev.int_lb > len(iw):
                    iw.insert(0, 64)
            if callee == 0xc6e230 and p.ret.text == "Unk_Vec4" and iw == [64, 64, 8]:
                # Hidden result in RDI, two references in RSI/RDX, keepA
                # in CL. The wrapper saves RDI and returns it in RAX.
                iw.insert(0, 64)
            out = (tuple(iw[:6]), tuple(sw[:8]))
        if out is None:
            ev = self.abi.analyze(callee, 0) if self.names.funcs.get(callee) not in (None, "plt") else None
            if ev is not None and not ev.variadic_callee:
                iw = tuple(max(ev.arg_reads.get(r, {}).get("bits") or {64}) for r in INT_REGS[:ev.int_lb])
                sw = tuple(64 for _ in range(ev.sse_lb))
                if callee in (0x7c4da0, 0x84b610, 0x786e20) and ev.sse_lb == 1:
                    # Spline distance, channel delta and curve parameter are floats.
                    # Each consumes only the low dword of XMM0.
                    sw = (32,)
                out = (iw, sw)
            else:
                out = ((), ())
        self._sigs[callee] = out
        return out

    # -- object for a source file
    def object_for(self, src_rel: str, obj_override=None):
        from . import build, objdiff
        if obj_override is not None:
            return obj_override
        if src_rel in self._objs:
            return self._objs[src_rel]
        clang = build.find_tool("clang++")
        if not clang:
            raise Unsupported("clang++ not found")
        src = os.path.join(dbm.ROOT, src_rel)
        out = os.path.join(OBJ_DIR, src_rel.replace("/", "_").replace("\\", "_")[:-4] + ".o")
        ok, err = build.compile_one(clang, src, out)
        if not ok:
            self._objs[src_rel] = None
            raise Unsupported("does not compile: " + " ".join(l for l in err.splitlines() if "error" in l)[:200])
        return self.index_object(src_rel, out)

    def index_object(self, src_rel, out):
        from . import build, objdiff
        obj = objdiff.ElfObject.load(out)
        marks = build.markers(os.path.join(dbm.ROOT, src_rel))
        fsyms = [s for s in obj.functions()]
        dm = self.names.demangle([s.name for s in fsyms])
        self.names.demangle([s.name for s in obj.symbols if s.name and not s.shndx])
        explicit = build.marker_map(marks, dm)
        obj._plain_markers = plain_marker_targets(marks, fsyms, dm, explicit)
        bymark = {explicit[s.name]: s for s in fsyms if s.name in explicit}
        self._objs[src_rel] = (obj, bymark)
        return self._objs[src_rel]

    # -- static screening of the original
    def screen(self, addr: int, size: int):
        code = self.elf.read(addr, size)
        tables = [r[0] for r in self.con.execute("SELECT addr FROM jumptables WHERE addr > ? AND addr < ?",
                                                 (addr, addr + size))]
        code_len = (min(tables) - addr) if tables else size
        insns = []
        for ins in self.md.disasm(code[:code_len], addr):
            insns.append((ins.address, ins.size, ins.mnemonic, ins.op_str))
        from . import wide
        for a, n, m, o in insns:
            if "fs:" in o or "gs:" in o:
                raise Unsupported("thread-local (fs:) access")
            if m in ("syscall", "sysenter", "rdtscp", "cpuid", "xgetbv", "rdrand"):
                raise Unsupported("%s instruction" % m)
            wide.check(m, o)
            if m.startswith("lock") or m in ("xchg", "cmpxchg", "xadd", "mfence", "pause", "lfence", "sfence"):
                pass
        cov_insns = [(a, n) for a, n, m, o in insns if m not in ("nop", "int3") and not m.startswith("nop")]
        return insns, cov_insns

    def globals_of(self, addr: int):
        out = []
        for r in self.con.execute("SELECT DISTINCT dst FROM xrefs WHERE src_func = ? AND kind IN "
                                  "('lea_bss','lea_data','mem_bss','mem_data')", (addr,)):
            if self.image.is_writable(r[0]):
                out.append(r[0] & ~7)
        return sorted(set(out))

    # -- one function
    def test(self, addr: int, obj_override=None, sym_override=None) -> Result:
        f = self.con.execute("SELECT f.addr, f.size, f.kind, v.name, v.signature, v.source_file FROM functions f "
                             "JOIN v_functions v ON v.addr = f.addr WHERE f.addr = ?", (addr,)).fetchone()
        if f is None:
            return Result(addr, "", "", "error", "not a function start")
        res = Result(addr, f["name"] or "sub_%07x" % addr, f["source_file"] or "")
        try:
            return self._test(f, res, obj_override, sym_override)
        except Unsupported as e:
            res.verdict, res.reason = "unsupported", str(e)
            return res

    def _test(self, f, res: Result, obj_override, sym_override) -> Result:
        from . import abi
        addr, size = f["addr"], f["size"]
        if f["kind"] not in ("func", "thunk"):
            raise Unsupported("kind %s" % f["kind"])
        insns, cov_insns = self.screen(addr, size)
        if obj_override is not None:
            obj, fsym = obj_override, sym_override
            proto_text = None
        else:
            src_rel = f["source_file"]
            if not src_rel or not src_rel.startswith("src/") or not os.path.exists(os.path.join(dbm.ROOT, src_rel)):
                raise Unsupported("no source file")
            got = self.object_for(src_rel)
            if got is None:
                raise Unsupported("source file does not compile")
            obj, bymark = got
            fsym = bymark.get(addr)
            if fsym is None:
                raise Unsupported("marker not mapped to an object symbol")
            proto_text = source_prototype(os.path.join(dbm.ROOT, src_rel), addr)
        loaded = load_object(obj, fsym, self.names, self.image,
                             f["source_file"] if obj_override is None else None,
                             (self.con, addr, size) if obj_override is None else None)
        if loaded.unresolved:
            raise Unsupported("unresolved symbol(s): " + ", ".join(loaded.unresolved[:4]))
        from capstone import Cs, CS_ARCH_X86, CS_MODE_64
        md = Cs(CS_ARCH_X86, CS_MODE_64)
        from . import wide
        obj_vectors = []
        obj_counters = []
        for lo, hi in loaded.code:
            for ins in md.disasm(bytes(loaded.blob[lo - OBJ_BASE:hi - OBJ_BASE]), lo):
                if ins.mnemonic == "rdtsc":
                    obj_counters.append((ins.address, ins.size))
                if ins.mnemonic.startswith("v"):
                    obj_vectors.append((ins.address, ins.size, ins.mnemonic, ins.op_str))
                if "fs:" in ins.op_str:
                    raise Unsupported("recompiled code uses fs:")
                wide.check(ins.mnemonic, ins.op_str)
        ev = self.abi.analyze(addr, 0)
        expect = alias = ""
        if obj_override is None:
            dmn = self.names.demangle([fsym.name])[fsym.name]
            expect = re.sub(r"\s+", "", dmn.split("(")[0]) if "(" in dmn else dmn
            # A free function can export an explicit class-method symbol.
            # Require a unique header alias matching both the marker address
            # and the object symbol. make_plan still checks the source name.
            aliases = self.source_aliases.get(addr, ())
            if len(aliases) == 1:
                name, symbol = next(iter(aliases))
                if fsym.name == symbol:
                    alias = name
        if startup_entry(obj, fsym, self.image, addr):
            # The ABI of a static initializer is void(). Scratch RAX is
            # not a result even when the last instruction happens to set it.
            plan = make_plan("void startup()", "", ev)
        else:
            plan = make_plan(proto_text, f["signature"], ev, expect, alias)
        res.reason = plan.proto_text
        vectors = [(BASE+a, n, m, o) for a, n, m, o in insns if m.startswith("v")]
        counters = [(BASE+a, n) for a, n, m, o in insns if m == "rdtsc"]
        orig = Side(self.image, BASE + addr, BASE + addr + size, BASE + addr + size,
                    None, True, vectors, counters)
        reco = Side(self.image, loaded.lo, loaded.hi, loaded.func_end,
                    loaded, False, obj_vectors, obj_counters)
        globs = self.globals_of(addr)
        res.seeds = self.seeds
        first_div = None
        conclusive_blocks = set()
        normal_blocks = set()
        t0 = time.monotonic()
        for seed in range(self.seeds):
            if time.monotonic() - t0 > TIME_BUDGET and seed:
                res.budget = seed
                break
            orig.cov.clear()
            res.attempted += 1
            env = Env(self.seed_offset + seed, plan)
            o1 = self.run(orig, BASE + addr, env, plan, globs)
            o2 = self.run(reco, loaded.entry, env, plan, globs)
            if getattr(self, "verify_memory", False):
                from .emu_memory import missed_changes
                missed1 = missed_changes(orig, env, globs, o1.written)
                missed2 = missed_changes(reco, env, globs, o2.written)
                res.memory_trials += 1
                res.missed_reference += missed1
                res.missed_object += missed2
                # A lost event can leave a clean-looking page modified across trials.
                if missed1 or missed2:
                    orig.stale = reco.stale = True
            res.invalid_bool_reference += int(o1.invalid_bool)
            res.invalid_bool_object += int(o2.invalid_bool)
            for o in (o1, o2):
                if o.end and o.end[0] == "unemulated":
                    raise Unsupported("instruction %s not emulated by unicorn" % o.end[1])
            if o1.timeout or o2.timeout:
                if seed >= 7 and res.conclusive == 0:
                    break                                # loops forever on generated inputs: give up early
                continue
            res.conclusive += 1
            conclusive_blocks.update(orig.cov)
            if o1.end == o2.end == ("ret",):
                res.returned += 1
                normal_blocks.update(orig.cov)
            d = self.compare(o1, o2, plan, orig, reco)
            if d and first_div is None:
                res.first_difference = self.seed_offset + seed
                first_div = "seed %d: %s" % (res.first_difference, d)
                res.category = self.inlining(f, *self.last_calls)
                break
        covered = set()
        for a, n in conclusive_blocks:
            covered.update(range(a - BASE, a - BASE + n))
        todo = [a for a, n in cov_insns]
        hit = [a for a in todo if a in covered]
        res.coverage = len(hit) / len(todo) if todo else 1.0
        res.uncovered = [a for a in todo if a not in covered][:8]
        if todo:
            if normal_blocks == conclusive_blocks:
                res.normal_coverage = res.coverage
            else:
                covered.clear()
                for a, n in normal_blocks:
                    covered.update(range(a - BASE, a - BASE + n))
                res.normal_coverage = sum(a in covered for a in todo) / len(todo)
        if first_div:
            res.verdict, res.divergence = "fail", first_div
            res.category = res.category or categorize(first_div)
            if res.category in ("call sequence differs", "different callee", "different termination") and (
                    "trap, 0x41" in first_div or any("%#x" % x in first_div for x in self.assert_funcs)):
                res.category = "assert path differs"
        elif res.budget:
            res.verdict = "unsupported"
            res.reason = res.divergence = "time budget reached after %d of %d seeds" % (res.budget, self.seeds)
        elif res.conclusive < max(1, (self.seeds * 3 + 3) // 4):
            res.verdict, res.divergence = "unsupported", "only %d of %d seeds ended within %d instructions" % (
                res.conclusive, self.seeds, INSN_LIMIT)
            res.reason = res.divergence
        elif res.coverage >= 1.0 and res.returned > 0:
            res.verdict = "pass"
        else:
            res.verdict = "agree-partial"
        return res

    def inlining(self, f, c1, c2) -> str:
        """Category when one side calls a reconstructed function the other side never calls (it was inlined)."""
        t1 = {c[1] for c in c1 if c[0] == "call" and isinstance(c[1], int)}
        t2 = {c[1] for c in c2 if c[0] == "call" and isinstance(c[1], int)}
        for only, side in ((t1 - t2, "original calls, recompiled inlines"),
                           (t2 - t1, "recompiled calls, original inlines")):
            for a in sorted(only):
                r = self.con.execute("SELECT source_file FROM v_functions WHERE addr = ?", (a,)).fetchone()
                if r and r[0] and r[0] == f["source_file"]:      # same TU: the compiler could inline it
                    return "inlining: %s a function of the same TU" % side
        return ""

    def run(self, side: Side, entry: int, env: Env, plan: ParamPlan, globs) -> Outcome:
        if side.stale:
            side.make()
        uc, R = side.uc, side.R
        side.reset()
        ctx = RunCtx(env, self.arg_counts)
        side.ctx = None
        uc.mem_write(SCR_BASE, env.scratch)
        uc.mem_write(STACK_BASE + STACK_SIZE - 0x10000, b"\0" * 0x10000)
        if env.globals_mode:
            for g in globs:
                side.ensure(BASE + g, 256)
                off = (g * 7 + env.seed * 64) % (SCR_SIZE - 256)
                uc.mem_write(BASE + g, env.scratch[off:off + 256])
                side.dirty.update({_pagedown(BASE + g), _pagedown(BASE + g + 255)})
        # stack: return address + stack-passed arguments
        frame = struct.pack("<Q", SENTINEL) + b"".join(struct.pack("<Q", q) for q in env.stack_args)
        uc.mem_write(ENTRY_RSP, frame)
        side.dirty.add(_pagedown(ENTRY_RSP))
        # rax = al = vector-register count for variadic functions: 0 or 8 alternately
        regs = {"rax": 8 if env.seed % 2 else 0, "rbx": 0xB0B0B0B0B0B00001, "rbp": 0xB0B0B0B0B0B00002,
                "r12": 0xB0B0B0B0B0B00003,
                "r13": 0xB0B0B0B0B0B00004, "r14": 0xB0B0B0B0B0B00005, "r15": 0xB0B0B0B0B0B00006,
                "r10": 0xA0A0A0A0A0A00010, "r11": 0xA0A0A0A0A0A00011, "rsp": ENTRY_RSP}
        for r, v in zip(INT_REGS, env.int_args):
            regs[r] = v
        for r, v in regs.items():
            uc.reg_write(R[r], v)
        for i in range(16):
            uc.reg_write(side.YMM[i], env.sse_args[i] if i < len(env.sse_args) else 0)
        side.ctx = ctx
        try:
            uc.emu_start(entry, SENTINEL, count=INSN_LIMIT)
        except side.U.UcError as e:
            if ctx.end is None:
                rip = uc.reg_read(R["rip"])
                ctx.end = ("error", str(e).split(" (")[0], side.canon(rip) if not side.internal(rip) else "internal")
                if e.errno in (side.U.UC_ERR_READ_UNMAPPED, side.U.UC_ERR_WRITE_UNMAPPED, side.U.UC_ERR_FETCH_UNMAPPED):
                    ctx.end = ("fault", "unmapped")      # e.g. more generated pages than WILD_MAX
                if e.errno == side.U.UC_ERR_INSN_INVALID and side.internal(rip):
                    code = side.read(rip, 15) or b""
                    ins = next(self.md.disasm(code, rip), None)
                    if ins is not None and ins.mnemonic not in ("ud2", "ud1", "ud0"):
                        ctx.end = ("unemulated", ins.mnemonic)
        out = Outcome()
        out.calls = ctx.calls
        out.written = ctx.written
        rip = uc.reg_read(R["rip"])
        if ctx.end == ("limit",):
            out.timeout = True
        if ctx.end is None:
            if rip == SENTINEL:
                ctx.end = ("ret",)
            else:
                out.timeout = True
                ctx.end = ("limit",)
        out.end = ctx.end
        if ctx.end[0] not in ("ret", "noreturn"):
            side.stale = True
        if ctx.end == ("ret",):
            out.regs = tuple(uc.reg_read(R[r]) for r in CALLEE_SAVED) + (uc.reg_read(R["rsp"]),)
            k = plan.ret
            if k[0] == "bool":
                al = uc.reg_read(R["rax"]) & 0xFF
                out.invalid_bool = al > 1
                out.ret = int(al != 0)     # keep the existing truth comparison
            elif k[0] == "int":
                out.ret = side.canon(uc.reg_read(R["rax"]) & ((1 << k[1]) - 1)) if k[1] == 64 else \
                    uc.reg_read(R["rax"]) & ((1 << k[1]) - 1)
            elif k[0] == "sse":
                out.ret = sse_result(uc.reg_read, side.XMM, k[1])
            elif k[0] == "unknown":
                out.ret = side.canon(uc.reg_read(R["rax"]))
        side.ctx = None
        # final memory state of everything written outside the frame
        mem = {}
        addrs = sorted(ctx.written)
        i = 0
        while i < len(addrs):
            j = i
            while j + 1 < len(addrs) and addrs[j + 1] == addrs[j] + 1 and addrs[j + 1] & (PAGE - 1):
                j += 1
            blob = side.read(addrs[i], j - i + 1)
            for k in range(i, j + 1):
                mem[addrs[k]] = blob[k - i] if blob else None
            i = j + 1
        out.mem = mem
        out.side = side
        return out

    def compare(self, o1: Outcome, o2: Outcome, plan, s1: Side, s2: Side) -> str:
        c1 = [c for c in o1.calls if c[0] != "builtin"]      # builtins: only their effects are compared
        c2 = [c for c in o2.calls if c[0] != "builtin"]
        self.last_calls = (c1, c2)
        for i, (x, y) in enumerate(zip(c1, c2)):
            if x != y:
                return "call #%d: original %s, recompiled %s" % (i, fmt(x), fmt(y))
        if len(c1) != len(c2):
            extra = c1[len(c2)] if len(c1) > len(c2) else c2[len(c1)]
            return "call count: original %d, recompiled %d (first extra: %s %s; ends: %s / %s)" % (
                len(c1), len(c2), "original" if len(c1) > len(c2) else "recompiled", fmt(extra),
                fmt(o1.end), fmt(o2.end))
        if o1.end != o2.end:
            return "end: original %s, recompiled %s" % (fmt(o1.end), fmt(o2.end))
        if o1.end[0] not in ("ret", "noreturn"):
            return ""        # same crash, same calls before it: memory left behind by a crash is not compared
        if o1.ret != o2.ret:
            return "return value: original %s, recompiled %s" % (fmt(o1.ret), fmt(o2.ret))
        if o1.regs != o2.regs:
            names = CALLEE_SAVED + ("rsp",)
            bad = [n for n, a, b in zip(names, o1.regs, o2.regs) if a != b]
            return "callee-saved register(s) differ: %s" % ",".join(bad)
        addrs = sorted(set(o1.mem) | set(o2.mem))
        diffs = []
        for a in addrs:
            v1 = o1.mem.get(a) if a in o1.mem else (s1.read(a, 1) or b"?")[0]
            v2 = o2.mem.get(a) if a in o2.mem else (s2.read(a, 1) or b"?")[0]
            if v1 != v2:
                diffs.append((a, v1, v2))
        if diffs:
            # try pointer-level comparison for 8-byte aligned groups (string literals, stack pointers)
            real = []
            groups = sorted({a & ~7 for a, _, _ in diffs})
            for g in groups:
                b1, b2 = s1.read(g, 8), s2.read(g, 8)
                if b1 is not None and b2 is not None:
                    q1, q2 = struct.unpack("<Q", b1)[0], struct.unpack("<Q", b2)[0]
                    if s1.canon(q1) == s2.canon(q2) and s1.canon(q1) != q1:
                        continue
                real.append(g)
            if real:
                g = real[0]
                b2 = s2.read(g, 8)
                tag = ""
                c2 = s2.canon(struct.unpack("<Q", b2)[0]) if b2 is not None else None
                if isinstance(c2, tuple) and c2[0] == "objdata":
                    tag = " [recompiled stores a pointer to object-local data]"
                return "memory at %s: original %s, recompiled %s (%d differing qword(s))%s" % (
                    where(g), (s1.read(g, 8) or b"").hex(), (b2 or b"").hex(), len(real), tag)
        return ""


def where(a):
    if OBJ_BASE <= a < OBJ_BASE + 0x1000_0000:
        return "object data +%#x" % (a - OBJ_BASE)
    if BASE <= a < IMP_BASE:
        return "image %#x" % (a - BASE)
    if SCR_BASE <= a < SCR_BASE + SCR_SIZE:
        k = (a - SCR_BASE) // SCR_BUF
        return "arg/scratch buffer %d +%#x" % (k, (a - SCR_BASE) % SCR_BUF - SCR_PTR_OFF)
    if STACK_BASE <= a < STACK_BASE + STACK_SIZE:
        return "stack entry%+#x" % (a - ENTRY_RSP)
    return "%#x" % a


def fmt(x):
    if isinstance(x, int):
        if BASE <= x < BASE + 0x1000_0000:
            return "img:%#x" % (x - BASE)
        return "%#x" % x
    if isinstance(x, tuple):
        if x and x[0] == "str":
            return "str%r" % (x[1][:40],)
        return "(" + ", ".join(fmt(y) for y in x) + ")"
    if isinstance(x, bytes):
        return repr(x[:40])
    return str(x)


def categorize(d: str) -> str:
    d = re.sub(r"^seed \d+: ", "", d)
    if d.startswith("end:"):
        if "fault" in d:
            return "different fault/termination"
        if "noreturn" in d:
            return "noreturn handling differs"
        return "different termination"
    if d.startswith("call count") or d.startswith("call #"):
        if "unresolved" in d:
            return "unresolved callee"
        if "objdata" in d:
            return "object-local data passed to callee"
        if re.search(r"call #\d+: original \(call, (img:)?\S+, ", d) \
                and re.search(r"recompiled \(call, (img:)?\S+, ", d):
            a = re.search(r"original \(call, (\S+?),", d).group(1)
            b = re.search(r"recompiled \(call, (\S+?),", d).group(1)
            return "call arguments differ" if a == b else "different callee"
        return "call sequence differs"
    if d.startswith("return value"):
        return "return value differs"
    if d.startswith("callee-saved"):
        return "callee-saved registers"
    if "objdata" in d or "object-local data" in d:
        return "object-local data (symbol not mapped to the original)"
    if d.startswith("memory"):
        if "object data" in d:
            return "writes object-local data"
        return "memory writes differ"
    return "other"


# ---- target selection, reporting, recording --------------------------------------------
def pilot_targets(con, tus=None, file_filter=None, include_all_status=False):
    q = ("SELECT v.addr, v.source_file, v.tu FROM v_functions v LEFT JOIN tus t ON t.id = v.tu "
         "WHERE v.kind = 'func' AND v.status = 'reconstructed' AND v.verification = 'compiles'")
    p = []
    if file_filter:
        q += " AND v.source_file LIKE ?"
        p.append("%" + file_filter + "%")
    elif tus:
        q += " AND v.tu BETWEEN ? AND ?"
        p += list(tus)
    else:
        q += " AND ((v.tu BETWEEN 1472 AND 1530) OR t.source_path LIKE '%/ndlib/util/%')"
    q += " ORDER BY v.addr"
    return [(r[0], r[1], r[2]) for r in con.execute(q, p)]


def area_of(con, tu, src):
    r = con.execute("SELECT source_path FROM tus WHERE id = ?", (tu,)).fetchone() if tu is not None else None
    path = (r[0] if r and r[0] else "") or ""
    for key in ("corelib", "ndlib/util", "ndlib", "gamelib"):
        if "/%s/" % key in path:
            return key
    if 1472 <= (tu or 0) <= 1530:
        return "corelib(tu 1472-1530)"
    return "other"


def eligible_for_record(r: Result) -> bool:
    """Short surveys may measure full coverage without meeting the recording minimum."""
    return (r.seeds >= 64 and fully_returned_with_bool_check(r)
            and r.memory_trials == r.seeds and not (r.missed_reference or r.missed_object))


def record(con, results, agent="emu") -> int:
    n = 0
    skipped = []
    con.execute("BEGIN IMMEDIATE")
    for r in results:
        if not eligible_for_record(r):
            continue
        cur = con.execute("SELECT status, verification FROM curation WHERE addr = ?", (r.addr,)).fetchone()
        if not cur or cur["status"] in ("unanalyzed", "matched"):
            continue
        held = con.execute("SELECT agent FROM claims WHERE addr = ?", (r.addr,)).fetchone()
        if held and held[0] != agent:
            skipped.append((r.addr, held[0]))
            continue
        if cur["verification"] in ("none", "asm-reviewed", "compiles"):
            con.execute("UPDATE curation SET verification = 'emulation-tested', updated_at = ? WHERE addr = ?",
                        (dbm.now(), r.addr))
            dbm.log(con, agent, "verify", r.addr, "emulation-tested (%d seeds, %d returned, coverage %.0f%%)"
                    % (r.conclusive, r.returned, 100 * r.coverage))
            n += 1
    con.commit()
    dbm.export_curated(con)
    for addr, who in skipped:
        print("not recorded: %#x is claimed by %s" % (addr, who))
    return n


def write_report(results, path, con):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    lines = []
    for r in results:
        cov = "%5.1f%%" % (100 * r.coverage) if r.verdict in ("pass", "agree-partial", "fail") else "    - "
        detail = r.divergence if r.verdict == "fail" else (r.reason if r.verdict == "unsupported" else
                                                           ("uncovered " + " ".join("%#x" % a for a in r.uncovered)
                                                            if r.verdict == "agree-partial" else ""))
        lines.append("%07x %-13s %s %-28s %-40s %s" % (r.addr, r.verdict, cov, r.category or "-", r.name[:40], detail))
    with open(path, "w", encoding="utf-8") as fh:
        fh.write("\n".join(lines) + "\n")
    with open(path[:-4] + ".json", "w", encoding="utf-8") as fh:
        json.dump([r.__dict__ for r in results], fh, indent=1, default=str)


def summarize(con, results, out=print):
    from collections import Counter, defaultdict
    by = defaultdict(Counter)
    for r in results:
        tu = con.execute("SELECT tu FROM functions WHERE addr = ?", (r.addr,)).fetchone()[0]
        by[area_of(con, tu, r.file)][r.verdict] += 1
    out("emu: %d function(s): %s" % (len(results), ", ".join("%s %d" % kv for kv in
                                                              sorted(Counter(r.verdict for r in results).items()))))
    for area, c in sorted(by.items()):
        out("  %-22s %s" % (area, ", ".join("%s %d" % kv for kv in sorted(c.items()))))
    cats = Counter(r.category for r in results if r.verdict == "fail")
    if cats:
        out("failure categories:")
        for k, v in cats.most_common():
            out("  %4d  %s" % (v, k))
    uns = Counter(re.sub(r"[:(].*", "", r.reason).strip() for r in results if r.verdict == "unsupported")
    if uns:
        out("unsupported reasons:")
        for k, v in uns.most_common():
            out("  %4d  %s" % (v, k))


# ---- self-test ---------------------------------------------------------------------------
def selftest(con=None, verbose=True) -> int:
    """mkobj objects (original bytes, re-relocated) must pass; a flipped branch must fail;
    a byte-matched compiled function must pass."""
    from . import cli, objdiff
    con = con or cli._con()
    h = Harness(con, seeds=16)
    bad = 0

    def say(*a):
        if verbose:
            print(*a)
    # 1. original code re-linked through the object loader must agree with itself
    picks = [r[0] for r in con.execute(
        "SELECT f.addr FROM functions f JOIN v_functions v ON v.addr = f.addr WHERE f.kind = 'func' AND "
        "v.status IN ('matched','reconstructed') AND f.tu BETWEEN 1472 AND 1530 AND f.n_ijmp = 0 "
        "AND f.size BETWEEN 40 AND 400 ORDER BY f.addr LIMIT 40")]
    tested = flipped = 0
    for a in picks:
        try:
            blob, _info = objdiff.build_object(con, h.elf, [a])
        except objdiff.ObjError:
            continue
        obj = objdiff.ElfObject(blob)
        fsym = obj.functions()[0]
        r = h.test(a, obj, fsym)
        if r.verdict == "unsupported":
            continue
        tested += 1
        ok = r.verdict in ("pass", "agree-partial")
        say("  %-6s identity  %#x %-30s %s %s" % ("ok" if ok else "FAIL", a, r.name[:30], r.verdict, r.divergence))
        bad += not ok
        # 2. flip the first conditional branch: must be detected
        sec = obj.sections[fsym.shndx]
        code = bytearray(sec.data)
        md = objdiff._md()
        pos = None
        for ins in md.disasm(bytes(code[fsym.value:fsym.value + fsym.size]), 0):
            if ins.mnemonic.startswith("j") and ins.mnemonic != "jmp":
                pos = ins.address + (1 if ins.bytes[0] == 0x0F else 0)
                break
        if pos is None or r.verdict != "pass":
            continue                     # a mutation is only certain to show where every block was executed
        saved = sec.data
        code[fsym.value + pos] ^= 1
        sec.data = bytes(code)
        r2 = h.test(a, obj, fsym)
        sec.data = saved
        caught = r2.verdict == "fail"
        say("  %-6s mutation  %#x %-30s %s %s" % ("ok" if caught else "FAIL", a, r.name[:30], r2.verdict,
                                                   r2.divergence[:90]))
        bad += not caught
        flipped += 1
        if tested >= 8 and flipped >= 6:
            break
    # 3. byte-matched functions compiled by clang must pass
    matched = [r[0] for r in con.execute(
        "SELECT v.addr FROM v_functions v WHERE v.status = 'matched' AND v.kind = 'func' AND v.source_file != '' "
        "AND v.tu BETWEEN 1472 AND 1530 ORDER BY v.addr LIMIT 12")]
    n3 = 0
    for a in matched:
        r = h.test(a)
        if r.verdict == "unsupported":
            continue
        ok = r.verdict in ("pass", "agree-partial")
        say("  %-6s matched   %#x %-30s %s %s" % ("ok" if ok else "FAIL", a, r.name[:30], r.verdict, r.divergence))
        bad += not ok
        n3 += 1
    print("emu selftest: %d identity, %d mutation, %d byte-matched checks; %d failure(s)" % (tested, flipped, n3, bad))
    if tested == 0 or flipped == 0 or n3 == 0:
        print("emu selftest: not enough testable samples")
        return 1
    return 1 if bad else 0


# ---- command ------------------------------------------------------------------------------
def cmd(a) -> None:
    from . import cli
    if a.selftest:
        sys.exit(selftest())
    con = cli._con()
    if a.addrs:
        targets = []
        for x in a.addrs:
            r = con.execute("SELECT source_file, tu FROM v_functions WHERE addr = ?", (x,)).fetchone()
            targets.append((x, r[0] if r else "", r[1] if r else None))
    else:
        tus = None
        if a.tu:
            lo, _, hi = a.tu.partition(":")
            tus = (int(lo), int(hi or lo))
        targets = pilot_targets(con, tus, a.file)
    if a.limit:
        targets = targets[:a.limit]
    h = Harness(con, seeds=a.seeds, verbose=a.verbose)
    h.verify_memory = a.record or a.verify_memory
    h.image.split_scratch = a.split_scratch
    results = []
    t0 = time.time()
    for i, (addr, _src, _tu) in enumerate(targets):
        t1 = time.time()
        try:
            r = h.test(addr)
        except Exception as e:                       # harness bug: report, keep going
            r = Result(addr, "sub_%07x" % addr, _src or "", "error", "%s: %s" % (type(e).__name__, e))
        results.append(r)
        if a.verbose or len(targets) <= 20:
            print("%07x %-13s cov %5.1f%% %5.1fs %-26s %s %s" % (r.addr, r.verdict, 100 * r.coverage,
                                                                 time.time() - t1, r.name[:26], r.category,
                                                                 r.divergence or r.reason), flush=True)
        elif (i + 1) % 25 == 0:
            print("  ... %d/%d (%.0fs)" % (i + 1, len(targets), time.time() - t0), flush=True)
    path = a.report or os.path.join(REPORT_DIR, "emu-report.txt")
    write_report(results, path, con)
    summarize(con, results)
    print("report: %s" % os.path.relpath(path, dbm.ROOT).replace("\\", "/"))
    if a.record or a.verify_memory:
        for r in results:
            if r.missed_reference or r.missed_object:
                print("held %#x for unobserved changes (reference %d, object %d)"
                      % (r.addr, r.missed_reference, r.missed_object))
    if a.record:
        held = [r for r in results if fully_returned(r) and not fully_returned_with_bool_check(r)]
        for r in held:
            print("held %#x for noncanonical Boolean returns (reference %d, object %d)"
                  % (r.addr, r.invalid_bool_reference, r.invalid_bool_object))
        if a.seeds < 64:
            raise SystemExit("--record requires at least 64 seeds")
        n = record(con, results)
        print("recorded verification=emulation-tested for %d function(s) (status unchanged)" % n)
    sys.exit(1 if any(r.verdict == "fail" for r in results) else 0)
