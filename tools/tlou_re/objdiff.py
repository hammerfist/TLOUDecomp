"""Byte-matching verifier (`tlou.py objdiff`) and reference-object writer (`tlou.py mkobj`).

objdiff reads an ELF64 x86-64 *relocatable* object (what `clang -c` writes),
finds its function symbols, maps them to original addresses and compares bytes:

* bytes covered by a relocation in the object are wildcards (the linker fills
  them in), every other byte must be identical and the sizes must be equal;
* for each relocation the *target* is checked where it can be resolved: the
  original field value v at address P implies a target  v + P - addend  (PC-relative
  types) or  v - addend  (absolute types), which must be an address the object's
  symbol is known to stand for (database name, `sub_/g_/loc_XXXXXXX` placeholder,
  import name, `--func/--sym NAME=ADDR`, `--map FILE`);
* relocations against a local string section (SHF_STRINGS) are checked by content;
* direct calls/jumps between functions of the same section that the assembler
  already resolved (no relocation) are treated as implicit relocations.

Outcomes per function: MATCH, MATCH* (bytes identical but some relocation targets
could not be resolved - not yet proof of a match) and MISMATCH (with an
instruction-level side-by-side diff of the first differences).

What a MATCH proves: the compiled function is byte-identical to the original up
to link-time addresses, and every *resolved* reference points at the same thing.
What it does not prove: anything about unresolved references (MATCH*), about data
the function refers to (initialisers, vtables, jump tables in .rodata), or about
bytes the linker may rewrite (GOTPCRELX `mov`->`lea` relaxation is tolerated and
reported; TLS relaxations are not modelled and show up as mismatches).

mkobj synthesises such an object from the ORIGINAL bytes of chosen functions, with
PLT32/PC32/GOTPCREL relocations re-created for direct calls and RIP-relative
references.  It exists to test objdiff without a compiler (it must report 100%)
and as a reference for what a matching object looks like.  Its output contains
original code: it is only ever written under build/ (git-ignored).
"""
from __future__ import annotations

import difflib
import os
import re
import struct
import sys
from dataclasses import dataclass, field

from . import db as dbm

BUILD_DIR = os.path.join(dbm.ROOT, "build")

SHT_SYMTAB, SHT_STRTAB, SHT_RELA, SHT_NOBITS, SHT_REL = 2, 3, 4, 8, 9
SHF_ALLOC, SHF_EXECINSTR, SHF_STRINGS, SHF_INFO_LINK = 0x2, 0x4, 0x20, 0x40
STT_NOTYPE, STT_OBJECT, STT_FUNC, STT_SECTION = 0, 1, 2, 3
R_NAMES = {0: "NONE", 1: "64", 2: "PC32", 3: "GOT32", 4: "PLT32", 9: "GOTPCREL", 10: "32", 11: "32S", 12: "16",
           13: "PC16", 14: "8", 15: "PC8", 16: "DTPMOD64", 17: "DTPOFF64", 18: "TPOFF64", 19: "TLSGD", 20: "TLSLD",
           21: "DTPOFF32", 22: "GOTTPOFF", 23: "TPOFF32", 24: "PC64", 25: "GOTOFF64", 26: "GOTPC32",
           41: "GOTPCRELX", 42: "REX_GOTPCRELX"}
R_64, R_PC32, R_PLT32, R_GOTPCREL, R_32, R_32S, R_PC8, R_PC64 = 1, 2, 4, 9, 10, 11, 15, 24
R_WIDTH = {1: 8, 2: 4, 3: 4, 4: 4, 9: 4, 10: 4, 11: 4, 12: 2, 13: 2, 14: 1, 15: 1, 17: 8, 18: 8, 19: 4, 20: 4,
           21: 4, 22: 4, 23: 4, 24: 8, 25: 8, 26: 4, 41: 4, 42: 4}
R_PCREL = {2, 4, 13, 15, 24}
R_ABS = {1, 10, 11, 12, 14}
R_GOT = {9, 41, 42}
R_IMPLICIT = -1          # same-section branch resolved by the assembler (no relocation record)


def rname(t: int) -> str:
    return "local-branch" if t == R_IMPLICIT else "R_X86_64_" + R_NAMES.get(t, str(t))


# ---- ELF relocatable reader -----------------------------------------------------
@dataclass
class Section:
    index: int
    name: str
    type: int
    flags: int
    offset: int
    size: int
    link: int
    info: int
    align: int
    entsize: int
    data: bytes = field(repr=False, default=b"")


@dataclass
class Sym:
    index: int
    name: str
    info: int
    shndx: int
    value: int
    size: int

    @property
    def type(self):
        return self.info & 0xF

    @property
    def bind(self):
        return self.info >> 4


@dataclass
class Rela:
    offset: int
    type: int
    sym: int
    addend: int


class ObjError(Exception):
    pass


class ElfObject:
    def __init__(self, data: bytes, path: str = "<memory>"):
        self.path = path
        self.data = data
        if len(data) < 64 or data[:4] != b"\x7fELF":
            raise ObjError("%s: not an ELF file" % path)
        if data[4] != 2 or data[5] != 1:
            raise ObjError("%s: not a little-endian ELF64 file" % path)
        (e_type, e_machine, _v, _entry, _phoff, shoff, _fl, _ehsz, _phes, _phn, shentsize, shnum,
         shstrndx) = struct.unpack_from("<HHIQQQIHHHHHH", data, 16)
        if e_machine != 62:
            raise ObjError("%s: machine %d is not x86-64" % (path, e_machine))
        if e_type != 1:
            raise ObjError("%s: e_type %d is not ET_REL (a relocatable .o is required)" % (path, e_type))
        if shoff == 0 or shentsize != 64:
            raise ObjError("%s: no section header table" % path)
        raw = []
        if shnum == 0:      # extended numbering: real count in section 0's sh_size
            shnum = struct.unpack_from("<IIQQQQIIQQ", data, shoff)[5]
        for i in range(shnum):
            if shoff + (i + 1) * 64 > len(data):
                raise ObjError("%s: section header table is truncated" % path)
            raw.append(struct.unpack_from("<IIQQQQIIQQ", data, shoff + i * 64))
        if shstrndx == 0xFFFF:
            shstrndx = raw[0][6]
        if shstrndx >= len(raw):
            raise ObjError("%s: bad e_shstrndx" % path)
        so, ss = raw[shstrndx][4], raw[shstrndx][5]
        shstr = data[so:so + ss]

        def cstr(tab, off):
            end = tab.find(b"\0", off)
            return tab[off:end if end >= 0 else len(tab)].decode("utf-8", "replace")

        self.sections: list[Section] = []
        for i, (name, typ, flags, _addr, off, size, link, info, align, entsize) in enumerate(raw):
            body = b"" if typ == SHT_NOBITS else data[off:off + size]
            if typ != SHT_NOBITS and len(body) != size:
                raise ObjError("%s: section %d extends past the end of the file" % (path, i))
            self.sections.append(Section(i, cstr(shstr, name), typ, flags, off, size, link, info, align, entsize, body))
        self.symbols: list[Sym] = []
        for s in self.sections:
            if s.type == SHT_SYMTAB:
                strtab = self.sections[s.link].data
                for k in range(s.size // 24):
                    name, info, _other, shndx, value, size = struct.unpack_from("<IBBHQQ", s.data, k * 24)
                    nm = cstr(strtab, name)
                    if (info & 0xF) == STT_SECTION and not nm and shndx < len(self.sections):
                        nm = self.sections[shndx].name
                    self.symbols.append(Sym(k, nm, info, shndx, value, size))
                break
        self.relocs: dict[int, list[Rela]] = {}
        for s in self.sections:
            if s.type == SHT_RELA:
                lst = self.relocs.setdefault(s.info, [])
                for k in range(s.size // 24):
                    off, info, add = struct.unpack_from("<QQq", s.data, k * 24)
                    lst.append(Rela(off, info & 0xFFFFFFFF, info >> 32, add))
            elif s.type == SHT_REL and s.info < len(self.sections) and self.sections[s.info].flags & SHF_EXECINSTR:
                raise ObjError("%s: SHT_REL relocations for code are not supported (x86-64 uses RELA)" % path)
        for lst in self.relocs.values():
            lst.sort(key=lambda r: r.offset)

    @classmethod
    def load(cls, path: str) -> "ElfObject":
        with open(path, "rb") as fh:
            return cls(fh.read(), path)

    def functions(self) -> list[Sym]:
        out = []
        for s in self.symbols:
            if s.type == STT_FUNC and 0 < s.shndx < len(self.sections) and self.sections[s.shndx].flags & SHF_EXECINSTR:
                out.append(s)
        out.sort(key=lambda s: (s.shndx, s.value, s.name))
        # A zero st_size (hand-written assembly) extends to the next symbol or the section end.
        for i, s in enumerate(out):
            if s.size == 0:
                nxt = [t.value for t in out if t.shndx == s.shndx and t.value > s.value]
                s.size = (min(nxt) if nxt else self.sections[s.shndx].size) - s.value
        return out

    def func_at(self, shndx: int, off: int) -> Sym | None:
        for s in self.functions():
            if s.shndx == shndx and s.value <= off < s.value + max(s.size, 1):
                return s
        return None


# ---- symbol name -> original address -------------------------------------------
_PLACEHOLDER = re.compile(r"^(?:sub|g|loc|vt|off|unk|str|tbl)_([0-9a-fA-F]+)$")
# internal-linkage data keeps its source name inside the mangling: `static T g_X;` is _ZL<n>g_X, a
# function-local `static T g_X;` is _ZZ<function>E<n>g_X (optionally _<discriminator>).
_INTERNAL_DATA = re.compile(r"^(?:_ZL|_ZZ.*E)(\d+)((?:g|tbl|str|off|unk)_[0-9a-fA-F]+)(?:_\d+_?)?$")


def _internal_placeholder(name: str):
    m = _INTERNAL_DATA.match(name)
    if m and int(m.group(1)) == len(m.group(2)):
        return _PLACEHOLDER.match(m.group(2))
    return None


class Resolver:
    """Maps a symbol name to the set of original addresses it may legitimately stand for."""

    def __init__(self, con=None, extra: dict | None = None):
        self.names: dict[str, set] = {}
        self.extra = {k: {v} for k, v in (extra or {}).items()}
        if con is not None:
            for addr, name in con.execute("SELECT addr, name FROM curation WHERE name != ''"):
                self.names.setdefault(name, set()).add(addr)
            for r in con.execute("SELECT i.plt_addr, i.got_addr, i.nid, i.library, n.name FROM imports i "
                                 "LEFT JOIN nid_names n ON n.nid = i.nid"):
                base = r[4] or "nid_" + r[2]
                for nm in ("%s::%s" % (r[3], base), base):
                    self.names.setdefault(nm, set()).update((r[0], r[1]))
            for r in con.execute("SELECT d.addr, d.nid, d.library, n.name FROM data_imports d "
                                 "LEFT JOIN nid_names n ON n.nid = d.nid"):
                base = r[3] or "nid_" + r[1]
                for nm in ("%s::%s" % (r[2], base), base):
                    self.names.setdefault(nm, set()).add(r[0])

    def __call__(self, name: str) -> set | None:
        if name in self.extra:
            return self.extra[name]
        m = _PLACEHOLDER.match(name) or _internal_placeholder(name)
        if m:
            return {int(m.group(1), 16)}
        return self.names.get(name)

    def func_addr(self, name: str, is_func) -> int | None:
        c = self(name)
        if not c:
            return None
        c = sorted(a for a in c if is_func(a))
        return c[0] if len(c) == 1 else None


# ---- comparison -------------------------------------------------------------------
@dataclass
class RelocCheck:
    offset: int          # offset inside the function
    type: int
    symbol: str
    addend: int
    verdict: str         # ok | mismatch | unresolved | unchecked
    detail: str = ""


@dataclass
class FuncResult:
    name: str
    addr: int
    obj_size: int
    orig_size: int
    status: str = ""                 # MATCH | MATCH* | MISMATCH
    byte_diffs: int = 0
    relocs: list = field(default_factory=list)
    relaxed: int = 0
    diff_lines: list = field(default_factory=list)

    def count(self, verdict):
        return sum(1 for r in self.relocs if r.verdict == verdict)


def _md():
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
    md.detail = True
    return md


def _branch_fields(md, code: bytes, base: int):
    """Yield (insn offset, field offset, field size, target) for direct call/jmp/jcc instructions."""
    from capstone import x86 as X
    for ins in md.disasm(code, base):
        if ins.mnemonic == "call" or ins.mnemonic.startswith("j") or ins.mnemonic.startswith("loop"):
            ops = ins.operands
            if ops and ops[0].type == X.X86_OP_IMM and ins.imm_size in (1, 4):
                yield ins.address - base, ins.address - base + ins.imm_offset, ins.imm_size, ops[0].imm


class Comparer:
    def __init__(self, obj: ElfObject, elf, resolver: Resolver, con=None, namer=None, max_diffs: int = 8):
        self.obj, self.elf, self.res, self.con = obj, elf, resolver, con
        self.namer = namer or (lambda a: "sub_%07x" % a)
        self.max_diffs = max_diffs
        self.md = _md()
        self.funcs = obj.functions()
        self.mapping: dict[int, int] = {}       # symbol index -> original address
        self._orig_funcs = None
        self._vtables: dict = {}                # (object, symbol index, original address) -> (verdict, detail)
        self.vtable_defs: dict = {}             # vtable symbol -> path of an object that defines it

    # -- helpers
    def orig_size(self, addr: int) -> int | None:
        if self.con is None:
            return None
        r = self.con.execute("SELECT size FROM functions WHERE addr = ?", (addr,)).fetchone()
        return r[0] if r else None

    def is_func(self, addr: int) -> bool:
        return self.orig_size(addr) is not None

    def code_len(self, addr: int, size: int) -> int:
        """Length of the instruction part (jump tables emitted inside the function are data)."""
        if self.con is None:
            return size
        try:
            r = self.con.execute("SELECT MIN(addr) FROM jumptables WHERE addr > ? AND addr < ?",
                                 (addr, addr + size)).fetchone()
        except Exception:
            return size
        return (r[0] - addr) if r and r[0] is not None else size

    def map_symbols(self, explicit: dict):
        unmapped = []
        for s in self.funcs:
            if s.name in explicit:
                self.mapping[s.index] = explicit[s.name]
                continue
            a = self.res.func_addr(s.name, self.is_func)
            if a is not None:
                self.mapping[s.index] = a
            else:
                unmapped.append(s)
        return unmapped

    def _sym_targets(self, sym: Sym, addend_extra: int = 0):
        """Original addresses a relocation against `sym` may refer to, or None when unknown."""
        if sym.type == STT_SECTION or (sym.shndx not in (0, 0xFFF1, 0xFFF2) and sym.index not in self.mapping
                                       and sym.type != STT_FUNC and self.res(sym.name) is None):
            return None
        if sym.index in self.mapping:
            return {self.mapping[sym.index]}
        return self.res(sym.name)

    def _check_reloc(self, sec: Section, fsym: Sym, r: Rela, og: bytes, ob: bytes, orig_addr: int, relaxed: bool):
        """Verify one relocation's target against the original bytes."""
        off = r.offset - fsym.value
        w = R_WIDTH.get(r.type)
        if r.type == R_IMPLICIT:
            # r.sym carries the object-side target offset within the section, r.addend is unused
            v = struct.unpack_from("<i", og, off)[0]
            implied = orig_addr + off + 4 + v
            tsym = self.obj.func_at(sec.index, r.sym)
            if tsym is None or tsym.index not in self.mapping:
                return RelocCheck(off, r.type, tsym.name if tsym else "%s+%#x" % (sec.name, r.sym), 0, "unresolved",
                                  "original goes to %s" % self.namer(implied))
            want = self.mapping[tsym.index] + (r.sym - tsym.value)
            ok = implied == want
            return RelocCheck(off, r.type, tsym.name, 0, "ok" if ok else "mismatch",
                              "" if ok else "object branches to %s (%#x), original to %s (%#x)"
                              % (tsym.name, want, self.namer(implied), implied))
        sym = self.obj.symbols[r.sym] if r.sym < len(self.obj.symbols) else None
        sname = sym.name if sym else "?"
        if w is None or sym is None or off + w > len(og):
            return RelocCheck(off, r.type, sname, r.addend, "unchecked", "relocation type not modelled")
        if w == 8:
            v = struct.unpack_from("<q", og, off)[0]
        elif w == 4:
            v = struct.unpack_from("<i", og, off)[0]
        elif w == 2:
            v = struct.unpack_from("<h", og, off)[0]
        else:
            v = struct.unpack_from("<b", og, off)[0]
        P = orig_addr + off
        if r.type in R_PCREL or r.type in R_GOT:
            implied = v + P - r.addend
        elif r.type in R_ABS:
            implied = v - r.addend
        else:
            return RelocCheck(off, r.type, sname, r.addend, "unchecked", "TLS/GOT-offset relocation not modelled")
        if r.type in R_ABS and w < 8:
            implied &= (1 << (8 * w)) - 1 if r.type != 11 else 0xFFFFFFFFFFFFFFFF
        # local symbol inside this object: section symbol or defined local
        if sym.shndx not in (0, 0xFFF1, 0xFFF2) and sym.shndx < len(self.obj.sections) and sym.index not in self.mapping:
            tsec = self.obj.sections[sym.shndx]
            toff = sym.value     # address the relocation resolves to is  toff + addend  (+P bias handled above)
            if tsec.flags & SHF_EXECINSTR:
                # reference into code of this object: translate through the function mapping
                if r.type in R_PCREL:
                    # implied = original address standing for (tsec, toff); object-side position of that is toff
                    # A direct rel32 call/jump to a section + addend may
                    # target a later function. Map the destination itself:
                    # original functions need not retain the object's spacing.
                    if (sym.type == STT_SECTION and r.type in (R_PC32, R_PLT32)
                            and any(field == off and width == 4 for _, field, width, _
                                    in _branch_fields(self.md, ob, fsym.value))):
                        dest = toff + r.addend + 4
                        target = self.obj.func_at(tsec.index, dest)
                        if target is None or target.index not in self.mapping:
                            return RelocCheck(off, r.type, sname, r.addend, "unresolved",
                                              "section branch target has no original mapping")
                        want = self.mapping[target.index] + dest - target.value
                        actual = P + v + 4
                        return RelocCheck(off, r.type, target.name, r.addend,
                                          "ok" if actual == want else "mismatch",
                                          "" if actual == want else
                                          "original goes to %#x, expected %#x" % (actual, want))
                    tf = self.obj.func_at(tsec.index, toff)
                    if tf is None:
                        # section symbol + addend: the addend selects the function
                        return self._section_code_ref(tsec, sym, r, og, off, P, sname)
                    if tf.index in self.mapping:
                        want = self.mapping[tf.index] + (toff - tf.value)
                        ok = implied == want
                        return RelocCheck(off, r.type, sname, r.addend, "ok" if ok else "mismatch",
                                          "" if ok else "object refers to %s (%#x), original to %s (%#x)"
                                          % (tf.name, want, self.namer(implied), implied))
                return RelocCheck(off, r.type, sname, r.addend, "unresolved",
                                  "original refers to %s" % self.namer(implied))
            if tsec.flags & SHF_STRINGS and tsec.entsize in (0, 1) and r.type in R_PCREL | R_ABS:
                # string literal: implied is the address of (section start + sym.value); compare contents
                # at the place the instruction actually points to.
                pc_bias = 0
                want_off = None
                # displacement d = S + A - P; the instruction addresses  S + A + (end_of_field_bias) ; the bias is
                # -A' where A' is the distance from the field to the next instruction, unknown here, so take the
                # string that starts at the nearest plausible offset: A + k for k in 4..8 (field + immediate).
                for k in (4, 5, 6, 8, 0):
                    cand = sym.value + r.addend + (k if r.type in R_PCREL else 0)
                    if 0 <= cand < tsec.size and (cand == 0 or tsec.data[cand - 1:cand] == b"\0"):
                        want_off, pc_bias = cand, k
                        break
                if want_off is None:
                    return RelocCheck(off, r.type, sname, r.addend, "unresolved", "cannot locate the string start")
                end = tsec.data.find(b"\0", want_off)
                lit = tsec.data[want_off:end if end >= 0 else tsec.size]
                oaddr = (v + P + pc_bias) if r.type in R_PCREL else v
                got = self.elf.read(oaddr, len(lit) + 1)
                ok = got == lit + b"\0"
                return RelocCheck(off, r.type, "%s+%#x" % (sname, want_off), r.addend, "ok" if ok else "mismatch",
                                  "" if ok else "string literal differs: object %r, original %r at %#x"
                                  % (lit[:40], got[:40].split(b"\0")[0], oaddr))
            if (sym.type == STT_SECTION and not (tsec.flags & SHF_STRINGS)
                    and (r.type in R_PCREL | R_ABS or (r.type in R_GOT and relaxed))):
                # section symbol + addend into data: `implied` is the original address of the section start
                # (exact, whatever the instruction encoding), so a symbol at sym.value + k sits at implied + k.
                # Which symbol the instruction addresses depends on the field-to-end distance; take it only
                # when every plausible distance lands in the same symbol.
                biases = (0,) if r.type in R_ABS else (4, 5, 6, 8)
                hits = {t.index: t for b in biases for t in [self._data_sym_at(sym.shndx, r.addend + b)]
                        if t is not None}
                if len(hits) == 1:
                    t = next(iter(hits.values()))
                    v_, why = self._data_symbol_check(t, tsec, implied + t.value)
                    if v_:
                        return RelocCheck(off, r.type, "%s(%s)" % (sname, t.name), r.addend, v_, why)
            if sym.type not in (STT_SECTION,) and not sym.name.startswith("_ZTV") and not self.res(sym.name) \
                    and not (tsec.flags & SHF_STRINGS) and (r.type not in R_GOT or relaxed):
                v_, why = self._data_symbol_check(sym, tsec, implied)
                if v_:
                    return RelocCheck(off, r.type, sname, r.addend, v_, why)
            if sym.type != STT_SECTION and not sym.name.startswith("_ZTV") and not (tsec.flags & SHF_STRINGS):
                # data this object defines under a name that places it (g_XXXXXXX placeholder, a database
                # name, or a name passed in): the original must refer to that address
                cands = self.res(sym.name)
                if cands:
                    ok = implied in cands
                    if not ok and r.type in R_GOT and not relaxed and self.con is not None:
                        row = self.con.execute("SELECT target FROM relptrs WHERE addr = ?", (implied,)).fetchone()
                        ok = bool(row and row[0] in cands)
                    return RelocCheck(off, r.type, sname, r.addend, "ok" if ok else "mismatch",
                                      "" if ok else "object refers to %s (%s), original to %s (%#x)"
                                      % (sname, "/".join("%#x" % c for c in sorted(cands)), self.namer(implied), implied))
            if (sym.name.startswith("_ZTV") and sym.type == STT_OBJECT and sym.size
                    and (r.type in R_PCREL | R_ABS or (r.type in R_GOT and relaxed))):
                # a vtable this object emits: `implied` is the original address of the symbol itself (exact for
                # a named symbol, whatever the instruction's field-to-end distance); accept it when the
                # vtable's contents verify there, slot by slot.
                verdict, why = self._vtable_at(self.obj, sym, implied)
                return RelocCheck(off, r.type, sname, r.addend, verdict,
                                  why if verdict != "ok" else "")
            if (tsec.name.startswith(".rodata.cst") and tsec.entsize in (4, 8, 16, 32) and sym.type != STT_SECTION
                    and r.type in R_PCREL | R_ABS and 0 <= sym.value and sym.value + tsec.entsize <= tsec.size):
                # constant-pool entry (.LCPI label): the instruction addresses the label itself, so `implied`
                # is the original constant; the code uses only the constant's bytes, so compare them.
                want = tsec.data[sym.value:sym.value + tsec.entsize]
                got = self.elf.read(implied, tsec.entsize)
                ok = got == want
                return RelocCheck(off, r.type, sname, r.addend, "ok" if ok else "mismatch",
                                  "" if ok else "constant differs: object %s, original %s at %#x"
                                  % (want.hex(), (got or b"").hex(), implied))
            return RelocCheck(off, r.type, sname, r.addend, "unresolved",
                              "local data in %s; original refers to %s" % (tsec.name, self.namer(implied)))
        cands = self._sym_targets(sym)
        if (not cands and sym.shndx == 0 and sym.name in self.vtable_defs
                and (r.type in R_PCREL | R_ABS or (r.type in R_GOT and relaxed))):
            # a vtable another source file emits: verify its contents at the address the original uses
            other = _load_obj(self.vtable_defs[sym.name])
            osym = next((t for t in other.symbols if t.name == sym.name and t.shndx not in (0, 0xFFF1, 0xFFF2)
                         and t.type == STT_OBJECT and t.size), None) if other else None
            if osym is not None:
                verdict, why = self._vtable_at(other, osym, implied)
                return RelocCheck(off, r.type, sname, r.addend, verdict, why if verdict != "ok" else "")
        if not cands:
            return RelocCheck(off, r.type, sname, r.addend, "unresolved",
                              "no address known for %r; original refers to %s (%#x)" % (sname, self.namer(implied), implied))
        if r.type in R_GOT and not relaxed:
            # through the GOT: the original slot must belong to the same import, or hold the symbol's address
            ok = implied in cands
            if not ok and self.con is not None:
                row = self.con.execute("SELECT target FROM relptrs WHERE addr = ?", (implied,)).fetchone()
                ok = bool(row and row[0] in cands)
        else:
            ok = implied in cands
        return RelocCheck(off, r.type, sname, r.addend, "ok" if ok else "mismatch",
                          "" if ok else "object refers to %s (%s), original to %s (%#x)"
                          % (sname, "/".join("%#x" % c for c in sorted(cands)), self.namer(implied), implied))

    def _data_sym_at(self, shndx: int, off: int):
        """The named data symbol of this object's section `shndx` that contains offset `off`."""
        best = None
        for t in self.obj.symbols:
            if (t.shndx == shndx and t.type in (STT_OBJECT, STT_NOTYPE) and t.name and not t.name.startswith(".L")
                    and t.value <= off < t.value + max(t.size, 1)):
                if best is None or t.size < best.size:
                    best = t
        return best

    def _data_symbol_check(self, t: Sym, tsec, addr: int):
        """(verdict, detail) for data symbol `t` of this object placed at original `addr`, or (None, "")
        when nothing can be said: a name that places it must name `addr`; read-only data without
        relocations must hold the same bytes there."""
        cands = self.res(t.name)
        if cands:
            ok = addr in cands
            return ("ok" if ok else "mismatch",
                    "" if ok else "%s is %s, original refers to %#x" % (t.name, "/".join("%#x" % c for c in sorted(cands)), addr))
        if tsec.flags & 0x1 or tsec.type == SHT_NOBITS or not t.size:        # SHF_WRITE / .bss: identity unknown
            return None, ""
        if any(t.value <= rr.offset < t.value + t.size for rr in self.obj.relocs.get(t.shndx, [])):
            return None, ""
        want = tsec.data[t.value:t.value + t.size]
        got = self.elf.read(addr, t.size)
        ok = got == want
        return ("ok" if ok else "mismatch",
                "" if ok else "read-only data %s differs from the original at %#x" % (t.name, addr))

    def _vtable_at(self, obj, sym: Sym, addr: int):
        """Verify the object's vtable `sym` against original memory at `addr`: every relocated slot must
        resolve to the address the original slot points to, every other byte must be equal.  An
        original vtable may be longer than the object's (fewer virtuals declared): the object's
        vtable is checked as a prefix."""
        key = (id(obj), sym.index, addr)
        if key in self._vtables:
            return self._vtables[key]
        own = obj is self.obj
        tsec = obj.sections[sym.shndx]
        lo, size = sym.value, sym.size
        body = tsec.data[lo:lo + size]
        orig = self.elf.read(addr, size)
        res = None
        if not body or len(orig) != size:
            res = ("unresolved", "vtable %s: original %#x is not readable" % (sym.name, addr))
        covered = set()
        for rr in obj.relocs.get(sym.shndx, []) if res is None else []:
            if not lo <= rr.offset < lo + size:
                continue
            o = rr.offset - lo
            ts = obj.symbols[rr.sym] if rr.sym < len(obj.symbols) else None
            if rr.type != R_64 or ts is None or o + 8 > size:
                res = ("unresolved", "vtable %s +%#x: relocation not modelled" % (sym.name, o))
                break
            covered.update(range(o, o + 8))
            row = self.con.execute("SELECT target FROM relptrs WHERE addr = ?", (addr + o,)).fetchone() \
                if self.con is not None else None
            have = row[0] if row else struct.unpack_from("<q", orig, o)[0]
            if own and ts.index in self.mapping:
                cands = {self.mapping[ts.index]}
            elif ts.shndx not in (0, 0xFFF1, 0xFFF2) and ts.type != STT_FUNC:
                cands = None             # local data or a section: not modelled
            else:
                cands = self.res(ts.name)
            if not cands:
                res = ("unresolved", "vtable %s +%#x: no address known for %r; original slot holds %s"
                       % (sym.name, o, ts.name, self.namer(have)))
                break
            if have - rr.addend not in cands:
                res = ("mismatch", "vtable %s +%#x: object slot %s (%s), original %s (%#x)"
                       % (sym.name, o, ts.name, "/".join("%#x" % c for c in sorted(cands)), self.namer(have), have))
                break
        if res is None:
            for i in range(size):
                if i not in covered and body[i] != orig[i]:
                    res = ("mismatch", "vtable %s: byte +%#x differs from the original at %#x" % (sym.name, i, addr))
                    break
        res = res or ("ok", "")
        self._vtables[key] = res
        return res

    def _section_code_ref(self, tsec, sym, r, og, off, P, sname):
        v = struct.unpack_from("<i", og, off)[0]
        for bias in (4, 5, 6, 8):                      # field-to-next-instruction distance
            toff = sym.value + r.addend + bias
            tf = self.obj.func_at(tsec.index, toff)
            if tf is not None and tf.index in self.mapping:
                want = self.mapping[tf.index] + (toff - tf.value)
                if v + P + bias == want:
                    return RelocCheck(off, r.type, "%s+%#x" % (sname, toff), r.addend, "ok")
        return RelocCheck(off, r.type, sname, r.addend, "unresolved",
                          "section-relative code reference; original refers to %s" % self.namer(v + P + 4))

    # -- one function
    def compare(self, fsym: Sym, orig_addr: int) -> FuncResult:
        sec = self.obj.sections[fsym.shndx]
        ob = sec.data[fsym.value:fsym.value + fsym.size]
        osz = self.orig_size(orig_addr)
        if osz is None:
            c = self.con.execute("SELECT addr, size FROM functions WHERE addr <= ? AND addr + size > ? ORDER BY addr "
                                 "DESC LIMIT 1", (orig_addr, orig_addr)).fetchone() if self.con is not None else None
            res = FuncResult(fsym.name, orig_addr, len(ob), 0, "MISMATCH")
            res.diff_lines.append("    %#x is not a function start in the original%s"
                                  % (orig_addr, " (inside %#x)" % c[0] if c else ""))
            return res
        og = self.elf.read(orig_addr, osz)
        res = FuncResult(fsym.name, orig_addr, fsym.size, osz)
        if osz <= 0 or fsym.size <= 0 or len(ob) != fsym.size or len(og) != osz:
            res.status = "MISMATCH"
            res.diff_lines.append("    invalid or incomplete function extent: "
                                  "object %d/%d, reference %d/%d"
                                  % (len(ob), fsym.size, len(og), osz))
            return res
        lo, hi = fsym.value, fsym.value + fsym.size
        relocs = [r for r in self.obj.relocs.get(sec.index, []) if lo <= r.offset < hi]
        mask = bytearray(len(ob))
        for r in relocs:
            w = R_WIDTH.get(r.type, 4)
            for i in range(r.offset - lo, min(r.offset - lo + w, len(ob))):
                mask[i] = 1
        # implicit relocations: same-section branches the assembler resolved
        ocl = self.code_len(orig_addr, osz) if len(ob) == len(og) else len(ob)
        implicit = []
        for _io, fo, fs, tgt in _branch_fields(self.md, ob[:ocl], lo):
            if fs == 4 and not (lo <= tgt < hi) and not any(mask[fo:fo + 4]) and 0 <= tgt < sec.size:
                implicit.append(Rela(lo + fo, R_IMPLICIT, tgt, 0))
                for i in range(fo, fo + 4):
                    mask[i] = 1
        relaxed_at = set()
        if len(ob) == len(og):
            for r in relocs:
                o = r.offset - lo
                if r.type in R_GOT and o >= 2 and ob[o - 2] == 0x8B and og[o - 2] == 0x8D:
                    mask[o - 2] = 1                    # linker relaxed  mov r,[rip+got]  ->  lea r,[rip+sym]
                    relaxed_at.add(r.offset)
            res.relaxed = len(relaxed_at)
            diffs = [i for i in range(len(ob)) if not mask[i] and ob[i] != og[i]]
            res.byte_diffs = len(diffs)
            if not diffs:
                for r in relocs + implicit:
                    res.relocs.append(self._check_reloc(sec, fsym, r, og, ob, orig_addr, r.offset in relaxed_at))
        else:
            diffs = None
        bad = [r for r in res.relocs if r.verdict == "mismatch"]
        if diffs is None or diffs or bad:
            res.status = "MISMATCH"
            if diffs is None:
                res.diff_lines.append("    size differs: object %d bytes, original %d bytes" % (len(ob), len(og)))
            if diffs is None or diffs:
                res.diff_lines += self._diff(ob, og, fsym, orig_addr, relocs, mask, osz)
            for r in bad:
                res.diff_lines.append("    reloc +%#x %s %s%+d: %s" % (r.offset, rname(r.type), r.symbol, r.addend, r.detail))
        elif any(r.verdict in ("unresolved", "unchecked") for r in res.relocs):
            res.status = "MATCH*"
        else:
            res.status = "MATCH"
        return res

    # -- diff rendering
    def _insns(self, code: bytes, base: int, func_lo: int, func_hi: int, reloc_at: dict):
        """[(offset, bytes, text, key)]; key ignores link-time fields so that both sides align."""
        out = []
        for ins in self.md.disasm(code, base):
            b = bytearray(ins.bytes)
            text = "%s %s" % (ins.mnemonic, ins.op_str)
            off = ins.address - base
            is_branch = ins.mnemonic == "call" or ins.mnemonic[0] == "j" or ins.mnemonic.startswith("loop")
            if is_branch and ins.imm_size:
                for i in range(ins.imm_offset, ins.imm_offset + ins.imm_size):
                    b[i] = 0
            if ins.disp_size == 4 and "rip" in ins.op_str:
                for i in range(ins.disp_offset, ins.disp_offset + 4):
                    b[i] = 0
            note = ""
            for i in range(ins.size):
                if off + i in reloc_at:
                    note = "  ; " + reloc_at[off + i]
                    w = 4
                    for j in range(i, min(i + w, ins.size)):
                        b[j] = 0
                    break
            out.append((off, bytes(ins.bytes), text.strip() + note, bytes(b)))
        used = sum(len(x[1]) for x in out)
        if used < len(code):
            out.append((used, code[used:used + 16], "(%d bytes not decoded / data)" % (len(code) - used), code[used:]))
        return out

    def _diff(self, ob, og, fsym, orig_addr, relocs, mask, osz):
        reloc_at = {}
        for r in relocs:
            sym = self.obj.symbols[r.sym] if r.sym < len(self.obj.symbols) else None
            reloc_at[r.offset - fsym.value] = "%s %s%+d" % (R_NAMES.get(r.type, str(r.type)), sym.name if sym else "?",
                                                          r.addend)
        a = self._insns(og, orig_addr, orig_addr, orig_addr + len(og), {})
        b = self._insns(ob, orig_addr, orig_addr, orig_addr + len(ob), reloc_at)
        sm = difflib.SequenceMatcher(None, [x[3] for x in a], [x[3] for x in b], autojunk=False)
        lines = []
        hunks = 0

        def fmt(side, x):
            if x is None:
                return "%-52s" % ""
            pos = "%8x" % (orig_addr + x[0]) if side == "o" else "+%#06x" % x[0]
            return "%s: %-20s %-22s" % (pos, x[1][:9].hex(), x[2][:44])

        for tag, i1, i2, j1, j2 in sm.get_opcodes():
            if tag == "equal":
                # same normalised instructions; raw bytes may still differ (branch distances)
                for k in range(i2 - i1):
                    x, y = a[i1 + k], b[j1 + k]
                    if len(ob) == len(og) and x[0] == y[0] and any(
                            not mask[y[0] + n] and x[1][n] != y[1][n] for n in range(min(len(x[1]), len(y[1])))):
                        if hunks < self.max_diffs:
                            lines.append("  ! %s | %s" % (fmt("o", x), fmt("b", y)))
                        hunks += 1
                continue
            hunks += 1
            if hunks > self.max_diffs:
                continue
            if i1 > 0 and tag != "equal":
                lines.append("    %s | %s" % (fmt("o", a[i1 - 1]), fmt("b", b[j1 - 1]) if j1 > 0 else ""))
            n = max(i2 - i1, j2 - j1)
            for k in range(min(n, 6)):
                x = a[i1 + k] if i1 + k < i2 else None
                y = b[j1 + k] if j1 + k < j2 else None
                mark = "!" if x and y else ("<" if x else ">")
                lines.append("  %s %s | %s" % (mark, fmt("o", x), fmt("b", y)))
            if n > 6:
                lines.append("      ... %d more differing instruction(s) in this hunk" % (n - 6))
        if hunks > self.max_diffs:
            lines.append("    ... %d further difference(s) not shown (--max-diffs)" % (hunks - self.max_diffs))
        if lines:
            lines.insert(0, "    %-52s | %s" % ("original", "object"))
        return lines


_obj_cache: dict = {}


def _load_obj(path: str):
    if path not in _obj_cache:
        try:
            _obj_cache[path] = ElfObject.load(path)
        except (OSError, ObjError):
            _obj_cache[path] = None
    return _obj_cache[path]


def run(obj: ElfObject, con, elf, explicit: dict, extra_syms: dict, max_diffs: int = 8, only_mapped=None,
        vtable_defs: dict | None = None):
    """vtable_defs: vtable symbol -> object file that defines it, to verify vtables of other files."""
    from . import cli
    nm = cli.Namer(con)
    cmp_ = Comparer(obj, elf, Resolver(con, extra_syms), con, nm, max_diffs)
    cmp_.vtable_defs = vtable_defs or {}
    unmapped = cmp_.map_symbols(explicit)
    missing = [n for n in explicit if not any(s.name == n for s in cmp_.funcs)]
    results = []
    for s in cmp_.funcs:
        if s.index in cmp_.mapping:
            results.append(cmp_.compare(s, cmp_.mapping[s.index]))
    return results, unmapped, missing


def report(results, unmapped, missing, verbose=False, out=print) -> int:
    for r in results:
        nrel = len(r.relocs)
        if r.status == "MISMATCH":
            out("MISMATCH %-40s %#9x  object %d bytes, original %d bytes, %d differing byte(s)"
                % (r.name, r.addr, r.obj_size, r.orig_size, r.byte_diffs))
            for line in r.diff_lines:
                out(line)
        else:
            extra = ""
            if r.relaxed:
                extra += ", %d GOT load(s) relaxed by the linker" % r.relaxed
            out("%-8s %-40s %#9x  %d bytes, %d relocation(s): %d verified, %d unresolved, %d unchecked%s"
                % (r.status, r.name, r.addr, r.obj_size, nrel, r.count("ok"), r.count("unresolved"),
                   r.count("unchecked"), extra))
            if r.status == "MATCH*" or verbose:
                for c in r.relocs:
                    if c.verdict != "ok" or verbose:
                        out("    reloc +%#x %s %s%+d: %s %s" % (c.offset, rname(c.type), c.symbol, c.addend, c.verdict,
                                                              c.detail))
    for s in unmapped:
        out("UNMAPPED %-40s no original address known (use --func NAME=ADDR or record the name)" % s.name)
    for n in missing:
        out("MISSING  %-40s named with --func but not a function symbol in the object" % n)
    n = len(results)
    m = sum(1 for r in results if r.status == "MATCH")
    u = sum(1 for r in results if r.status == "MATCH*")
    x = sum(1 for r in results if r.status == "MISMATCH")
    nb = sum(r.orig_size for r in results)
    mb = sum(r.orig_size for r in results if r.status == "MATCH")
    out("objdiff: %d function(s) compared: %d matched (%s of %d bytes), %d matched with unverified relocation "
        "targets, %d mismatched; %d unmapped symbol(s)"
        % (n, m, "%.1f%%" % (100.0 * mb / nb) if nb else "-", nb, u, x, len(unmapped)))
    if x or missing or n == 0:
        return 1
    return 0


# ---- mkobj: reference object from original bytes ------------------------------------
def _sym_name(label: str) -> str:
    """Namer label -> ELF symbol name (imports lose their `lib::` prefix, as in a compiled object)."""
    if "::" in label and not label.startswith("sub_"):
        lib, _, base = label.partition("::")
        if lib.startswith("lib") or lib in ("?",):
            return base
    return label


def build_object(con, elf, addrs: list[int], function_sections: bool = False) -> tuple[bytes, list]:
    """Returns (ELF bytes, [(symbol name, address, size, n_relocs)])."""
    from capstone import x86 as X
    from . import cli
    nm = cli.Namer(con)
    md = _md()
    func_starts = {r[0]: r[1] for r in con.execute("SELECT addr, size FROM functions")}
    got_like = {r[0] for r in con.execute("SELECT got_addr FROM imports")} | \
               {r[0] for r in con.execute("SELECT addr FROM data_imports")}
    try:
        tables = [r[0] for r in con.execute("SELECT addr FROM jumptables ORDER BY addr")]
    except Exception:
        tables = []
    import bisect
    starts_sorted = sorted(func_starts)

    def containing(a):
        i = bisect.bisect_right(starts_sorted, a) - 1
        if i >= 0 and a < starts_sorted[i] + func_starts[starts_sorted[i]]:
            return starts_sorted[i]
        return None

    def target_symbol(t: int, data: bool):
        """(symbol name, extra addend, is function)"""
        if t in func_starts:
            return _sym_name(nm(t)), 0, True
        if t in got_like:
            return _sym_name(nm(t)), 0, False
        c = containing(t)
        if c is not None:
            return _sym_name(nm(c)), t - c, True
        return ("g_%07x" if data else "loc_%07x") % t, 0, False

    funcs = []
    for a in addrs:
        if a not in func_starts:
            raise ObjError("%#x is not a function start" % a)
        size = func_starts[a]
        code = bytearray(elf.read(a, size))
        if len(code) != size:
            raise ObjError("%#x: cannot read %d bytes from the image" % (a, size))
        i = bisect.bisect_right(tables, a)
        code_len = (tables[i] - a) if i < len(tables) and tables[i] < a + size else size
        rels = []          # (offset in function, type, symbol name, addend)
        for ins in md.disasm(bytes(code[:code_len]), a):
            off = ins.address - a
            ops = ins.operands
            mn = ins.mnemonic
            if (mn == "call" or mn[0] == "j" or mn.startswith("loop")) and ops and ops[0].type == X.X86_OP_IMM:
                t = ops[0].imm
                if a <= t < a + size and t != a:
                    continue                           # branch inside the function: position independent
                if a <= t < a + size and mn != "call":
                    continue
                sym, extra, _ = target_symbol(t, False)
                if ins.imm_size == 4:
                    rels.append((off + ins.imm_offset, R_PLT32, sym, extra - 4))
                elif ins.imm_size == 1:
                    rels.append((off + ins.imm_offset, R_PC8, sym, extra - 1))
                continue
            for op in ops:
                if op.type == X.X86_OP_MEM and op.mem.base == X.X86_REG_RIP and ins.disp_size == 4:
                    t = ins.address + ins.size + op.mem.disp
                    if a <= t < a + size:
                        break                          # reference to the function's own bytes (jump table)
                    sym, extra, _ = target_symbol(t, True)
                    typ = R_GOTPCREL if t in got_like else R_PC32
                    rels.append((off + ins.disp_offset, typ, sym, extra - (ins.size - ins.disp_offset)))
                    break
        for off, typ, _s, _a in rels:
            w = R_WIDTH[typ]
            code[off:off + w] = b"\0" * w
        funcs.append((a, _sym_name(nm(a)), bytes(code), rels))

    # ---- layout -----------------------------------------------------------------
    shstr = bytearray(b"\0")
    strtab = bytearray(b"\0")

    def add(tab, s):
        off = len(tab)
        tab += s.encode("utf-8") + b"\0"
        return off

    sections = []       # dict(name, type, flags, data, link, info, align, entsize)

    def new_section(name, typ, flags, data=b"", link=0, info=0, align=1, entsize=0):
        sections.append(dict(name=add(shstr, name), type=typ, flags=flags, data=bytes(data), link=link, info=info,
                             align=align, entsize=entsize))
        return len(sections)        # index (section 0 is the null section)

    text_of = {}        # function address -> (section index, offset)
    text_secs = []      # (section index, bytearray, [(offset, type, symname, addend)])
    if function_sections:
        for a, name, code, rels in funcs:
            idx = new_section(".text." + name, 1, SHF_ALLOC | SHF_EXECINSTR, code, align=16)
            text_of[a] = (idx, 0)
            text_secs.append((idx, code, rels))
    else:
        blob = bytearray()
        allrels = []
        for a, name, code, rels in funcs:
            while len(blob) % 16:
                blob.append(0xCC)
            text_of[a] = (1, len(blob))
            allrels += [(len(blob) + o, t, s, ad) for o, t, s, ad in rels]
            blob += code
        idx = new_section(".text", 1, SHF_ALLOC | SHF_EXECINSTR, blob, align=16)
        text_secs.append((idx, blob, allrels))

    # symbols: null, section symbols (local), defined functions (global), undefined (global)
    syms = [(0, 0, 0, 0, 0)]                                    # name, info, shndx, value, size
    for idx, _d, _r in text_secs:
        syms.append((0, STT_SECTION, idx, 0, 0))
    first_global = len(syms)
    sym_index = {}
    for a, name, code, _r in funcs:
        if name in sym_index:
            raise ObjError("two functions would share the symbol name %r" % name)
        sym_index[name] = len(syms)
        idx, off = text_of[a]
        syms.append((add(strtab, name), (1 << 4) | STT_FUNC, idx, off, len(code)))
    for _idx, _d, rels in text_secs:
        for _o, _t, sname, _a in rels:
            if sname not in sym_index:
                sym_index[sname] = len(syms)
                syms.append((add(strtab, sname), (1 << 4) | STT_NOTYPE, 0, 0, 0))
    rela_secs = []
    for idx, _d, rels in text_secs:
        if rels:
            body = b"".join(struct.pack("<QQq", o, (sym_index[s] << 32) | t, ad) for o, t, s, ad in sorted(rels))
            rela_secs.append((idx, body))
    n_before = len(sections)
    symtab_idx = n_before + len(rela_secs) + 1
    strtab_idx = symtab_idx + 1
    for idx, body in rela_secs:
        tname = bytes(shstr[sections[idx - 1]["name"]:]).split(b"\0")[0].decode()
        new_section(".rela" + tname, SHT_RELA, SHF_INFO_LINK, body, link=symtab_idx, info=idx, align=8, entsize=24)
    symdata = b"".join(struct.pack("<IBBHQQ", n, info, 0, shndx, value, size) for n, info, shndx, value, size in syms)
    assert new_section(".symtab", SHT_SYMTAB, 0, symdata, link=strtab_idx, info=first_global, align=8, entsize=24) == symtab_idx
    assert new_section(".strtab", SHT_STRTAB, 0, strtab) == strtab_idx
    new_section(".note.GNU-stack", 1, 0, b"")
    shstr_name = add(shstr, ".shstrtab")
    sections.append(dict(name=shstr_name, type=SHT_STRTAB, flags=0, data=bytes(shstr), link=0, info=0, align=1, entsize=0))
    shstrndx = len(sections)

    out = bytearray(64)
    offs = []
    for s in sections:
        while len(out) % max(s["align"], 1):
            out.append(0)
        offs.append(len(out))
        out += s["data"]
    while len(out) % 8:
        out.append(0)
    shoff = len(out)
    out += struct.pack("<IIQQQQIIQQ", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0)
    for s, o in zip(sections, offs):
        out += struct.pack("<IIQQQQIIQQ", s["name"], s["type"], s["flags"], 0, o, len(s["data"]), s["link"], s["info"],
                           s["align"], s["entsize"])
    ident = b"\x7fELF" + bytes([2, 1, 1, 9, 0]) + b"\0" * 7       # ELF64, LSB, v1, FreeBSD ABI (as orbis-clang)
    struct.pack_into("<16sHHIQQQIHHHHHH", out, 0, ident, 1, 62, 1, 0, 0, shoff, 0, 64, 0, 0, 64, len(sections) + 1,
                     shstrndx)
    return bytes(out), [(name, a, len(code), len(rels)) for a, name, code, rels in funcs]


def safe_build_path(path: str) -> str:
    """mkobj output contains original code: only allow paths inside build/."""
    full = os.path.abspath(path if os.path.isabs(path) or os.path.dirname(path) else os.path.join(BUILD_DIR, path))
    root = os.path.abspath(BUILD_DIR)
    if os.path.commonpath([full, root]) != root:
        raise ObjError("mkobj writes original code bytes: the output must be under %s (git-ignored), not %s"
                       % (os.path.relpath(root, dbm.ROOT), path))
    return full


# ---- self-test ---------------------------------------------------------------------
def selftest(n_random: int = 20, seed: int = 552) -> int:
    import io
    import random
    from . import cli
    from .sceelf import SceElf
    con = cli._con()
    elf = SceElf(dbm.ELF_PATH)
    fails = 0

    def expect(label, cond, detail=""):
        nonlocal fails
        print("  %-4s %s%s" % ("ok" if cond else "FAIL", label, (": " + detail) if detail and not cond else ""))
        if not cond:
            fails += 1

    rows = [r[0] for r in con.execute("SELECT addr FROM functions WHERE kind IN ('func','thunk') AND size >= 5 ORDER BY addr")]
    rnd = random.Random(seed)
    addrs = [0x6D1E10, 0x10D40] + rnd.sample(rows, n_random)
    with_tables = [r[0] for r in con.execute(
        "SELECT DISTINCT j.func FROM jumptables j JOIN functions f ON f.addr = j.func AND j.addr < f.addr + f.size "
        "ORDER BY j.func LIMIT 2")] if con.execute(
        "SELECT 1 FROM sqlite_master WHERE name = 'jumptables'").fetchone() else []
    addrs = sorted(set(addrs + with_tables))
    quiet = io.StringIO()

    def say(*a):
        quiet.write(" ".join(str(x) for x in a) + "\n")

    for fsec in (False, True):
        blob, info = build_object(con, elf, addrs, function_sections=fsec)
        out = safe_build_path(os.path.join(BUILD_DIR, "selftest", str(os.getpid()), "orig_fsec.o" if fsec else "orig.o"))
        os.makedirs(os.path.dirname(out), exist_ok=True)
        with open(out, "wb") as fh:
            fh.write(blob)
        obj = ElfObject.load(out)
        results, unmapped, missing = run(obj, con, elf, {}, {})
        rc = report(results, unmapped, missing, out=say)
        nrel = sum(len(r.relocs) for r in results)
        nok = sum(r.count("ok") for r in results)
        expect("%s: %d functions, all MATCH, %d/%d relocation targets verified"
               % (os.path.relpath(out, dbm.ROOT).replace("\\", "/"), len(results), nok, nrel),
               rc == 0 and len(results) == len(addrs) and all(r.status == "MATCH" for r in results) and nok == nrel
               and not unmapped, quiet.getvalue()[-2000:])
    expect("relocations were exercised (count > 0)", nrel > 0)
    rz = Resolver()
    expect("internal-linkage placeholders place their data (_ZL / _ZZ forms, length-checked)",
           rz("_ZL11g_001566c30") == {0x1566c30} and rz("_ZZ18ProcessAllRequestsPvE9g_1566df8") == {0x1566df8}
           and rz("_ZL10g_1566728") is None and rz("_ZL7g_1234x") is None)

    # ---- corruptions (in memory; nothing but the two objects above is written) -----
    base, info = build_object(con, elf, addrs, function_sections=False)
    obj = ElfObject(base)
    text = next(s for s in obj.sections if s.name == ".text")
    rela = next(s for s in obj.sections if s.name == ".rela.text")
    symtab = next(s for s in obj.sections if s.type == SHT_SYMTAB)
    fsyms = obj.functions()
    rl = obj.relocs[text.index]

    def result_of(blob):
        o = ElfObject(blob)
        results, unmapped, missing = run(o, con, elf, {}, {})
        return {r.name: r for r in results}, results

    # (a) flip one byte that no relocation covers
    victim = next(s for s in fsyms if s.size > 8)
    covered = set()
    for r in rl:
        covered.update(range(r.offset, r.offset + R_WIDTH[r.type]))
    pos = next(o for o in range(victim.value, victim.value + victim.size) if o not in covered)
    b = bytearray(base)
    b[text.offset + pos] ^= 0x01
    by, res = result_of(bytes(b))
    others_ok = all(r.status == "MATCH" for r in res if r.name != victim.name)
    expect("flipped opcode byte in %s -> MISMATCH there only" % victim.name,
           by[victim.name].status == "MISMATCH" and by[victim.name].byte_diffs == 1 and others_ok
           and bool(by[victim.name].diff_lines))
    # (b) retarget a call relocation to a different symbol
    calls = [(k, r) for k, r in enumerate(rl) if r.type == R_PLT32]
    k, r = calls[0]
    other = next(q.sym for _k, q in calls if q.sym != r.sym)
    b = bytearray(base)
    struct.pack_into("<Q", b, rela.offset + 24 * k + 8, (other << 32) | r.type)
    owner = obj.func_at(text.index, r.offset)
    by, res = result_of(bytes(b))
    expect("call retargeted to another symbol in %s -> MISMATCH (relocation target)" % owner.name,
           by[owner.name].status == "MISMATCH" and by[owner.name].byte_diffs == 0 and by[owner.name].count("mismatch") == 1)
    # (c) wrong addend
    b = bytearray(base)
    struct.pack_into("<q", b, rela.offset + 24 * k + 16, r.addend + 1)
    by, res = result_of(bytes(b))
    expect("addend off by one in %s -> MISMATCH" % owner.name, by[owner.name].status == "MISMATCH")
    # (d) wrong symbol size
    b = bytearray(base)
    struct.pack_into("<Q", b, symtab.offset + 24 * victim.index + 16, victim.size - 1)
    by, res = result_of(bytes(b))
    expect("symbol size shortened for %s -> MISMATCH (size)" % victim.name, by[victim.name].status == "MISMATCH")
    # (e) drop a relocation record -> its zeroed field no longer matches
    b = bytearray(base)
    struct.pack_into("<QQq", b, rela.offset + 24 * k, r.offset, 0, 0)        # R_X86_64_NONE against symbol 0
    by, res = result_of(bytes(b))
    expect("relocation replaced by R_X86_64_NONE in %s -> not MATCH" % owner.name, by[owner.name].status != "MATCH")
    # (f) symbol unknown to the database -> MATCH*, never MATCH
    strsec = obj.sections[symtab.link]
    tsym = obj.symbols[r.sym]
    noff = strsec.data.find(tsym.name.encode() + b"\0")
    b = bytearray(base)
    b[strsec.offset + noff] = ord("Z")
    by, res = result_of(bytes(b))
    expect("unknown symbol name for a call target -> MATCH* (unverified), not MATCH",
           by[owner.name].status in ("MATCH*", "MISMATCH") and by[owner.name].status != "MATCH")
    # (g) --func mapping to the wrong address
    o = ElfObject(base)
    results, unmapped, missing = run(o, con, elf, {victim.name: addrs[0] if addrs[0] != by[victim.name].addr else addrs[1]}, {})
    expect("--func pointing %s at another function -> MISMATCH" % victim.name,
           next(x for x in results if x.name == victim.name).status == "MISMATCH")
    # (h) not an object
    try:
        ElfObject(b"MZ" + b"\0" * 100)
        expect("non-ELF input rejected", False)
    except ObjError:
        expect("non-ELF input rejected", True)
    try:
        safe_build_path(os.path.join(dbm.ROOT, "src", "x.o"))
        expect("mkobj refuses to write outside build/", False)
    except ObjError:
        expect("mkobj refuses to write outside build/", True)
    print("objdiff self-test: %d failure(s)" % fails)
    return fails


# ---- CLI --------------------------------------------------------------------------
def _pairs(items, what):
    out = {}
    for it in items or []:
        if "=" not in it:
            sys.exit("%s expects NAME=ADDR, got %r" % (what, it))
        k, v = it.rsplit("=", 1)
        out[k] = int(v, 16)
    return out


def cmd_objdiff(a) -> None:
    if a.selftest:
        sys.exit(1 if selftest() else 0)
    if not a.object:
        sys.exit("give an OBJECT file (or --selftest)")
    from . import cli
    from .sceelf import SceElf
    con = cli._con()
    explicit = _pairs(a.func, "--func")
    extra = _pairs(a.sym, "--sym")
    if a.map:
        with open(a.map, encoding="utf-8") as fh:
            for line in fh:
                parts = line.split("#")[0].split()
                if len(parts) == 2:
                    extra[parts[0]] = int(parts[1], 16)
    extra.update(explicit)
    try:
        obj = ElfObject.load(a.object)
    except (ObjError, OSError) as e:
        sys.exit("objdiff: %s" % e)
    results, unmapped, missing = run(obj, con, SceElf(dbm.ELF_PATH), explicit, extra, a.max_diffs)
    sys.exit(report(results, unmapped, missing, verbose=a.verbose))


def cmd_mkobj(a) -> None:
    from . import cli
    from .sceelf import SceElf
    con = cli._con()
    try:
        out = safe_build_path(a.output)
        blob, info = build_object(con, SceElf(dbm.ELF_PATH), a.addrs, function_sections=a.function_sections)
    except ObjError as e:
        sys.exit("mkobj: %s" % e)
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(out, "wb") as fh:
        fh.write(blob)
    for name, addr, size, nrel in info:
        print("  %-40s %#9x %6d bytes %4d relocation(s)" % (name, addr, size, nrel))
    print("wrote %s (%d bytes, %d function(s)) - contains original code, keep it out of git"
          % (os.path.relpath(out, dbm.ROOT).replace("\\", "/"), len(blob), len(info)))
