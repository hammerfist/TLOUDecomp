"""Minimal loader for PS4 (SCE/Orbis) ELF images.

PS4 executables are ELF64 x86-64 files with no section headers.  All linking
metadata lives in the PT_SCE_DYNLIBDATA segment and is addressed by SCE-specific
dynamic tags whose values are offsets relative to that segment's file offset.

Everything here is read-only: the image is never modified.
"""
from __future__ import annotations

import bisect
import struct
from dataclasses import dataclass, field

PT_NAMES = {
    0: "NULL", 1: "LOAD", 2: "DYNAMIC", 3: "INTERP", 4: "NOTE", 6: "PHDR", 7: "TLS",
    0x6474E550: "GNU_EH_FRAME", 0x6474E551: "GNU_STACK", 0x6474E552: "GNU_RELRO",
    0x61000000: "SCE_DYNLIBDATA", 0x61000001: "SCE_PROCPARAM", 0x61000002: "SCE_MODULE_PARAM",
    0x61000010: "SCE_RELRO", 0x6FFFFF00: "SCE_COMMENT", 0x6FFFFF01: "SCE_LIBVERSION",
}

DT_NAMES = {
    0: "NULL", 1: "NEEDED", 2: "PLTRELSZ", 3: "PLTGOT", 4: "HASH", 5: "STRTAB", 6: "SYMTAB",
    7: "RELA", 8: "RELASZ", 9: "RELAENT", 10: "STRSZ", 11: "SYMENT", 12: "INIT", 13: "FINI",
    14: "SONAME", 15: "RPATH", 16: "SYMBOLIC", 20: "PLTREL", 21: "DEBUG", 22: "TEXTREL",
    23: "JMPREL", 24: "BIND_NOW", 25: "INIT_ARRAY", 26: "FINI_ARRAY", 27: "INIT_ARRAYSZ",
    28: "FINI_ARRAYSZ", 30: "FLAGS", 32: "PREINIT_ARRAY", 33: "PREINIT_ARRAYSZ",
    0x61000007: "SCE_FINGERPRINT", 0x61000009: "SCE_ORIGINAL_FILENAME",
    0x6100000D: "SCE_MODULE_INFO", 0x6100000F: "SCE_NEEDED_MODULE",
    0x61000011: "SCE_MODULE_ATTR", 0x61000013: "SCE_EXPORT_LIB", 0x61000015: "SCE_IMPORT_LIB",
    0x61000017: "SCE_EXPORT_LIB_ATTR", 0x61000019: "SCE_IMPORT_LIB_ATTR",
    0x61000025: "SCE_HASH", 0x61000027: "SCE_PLTGOT", 0x61000029: "SCE_JMPREL",
    0x6100002B: "SCE_PLTREL", 0x6100002D: "SCE_PLTRELSZ", 0x6100002F: "SCE_RELA",
    0x61000031: "SCE_RELASZ", 0x61000033: "SCE_RELAENT", 0x61000035: "SCE_STRTAB",
    0x61000037: "SCE_STRSZ", 0x61000039: "SCE_SYMTAB", 0x6100003B: "SCE_SYMENT",
    0x6100003D: "SCE_HASHSZ", 0x6100003F: "SCE_SYMTABSZ",
}
DT = {v: k for k, v in DT_NAMES.items()}

R_X86_64 = {0: "NONE", 1: "64", 6: "GLOB_DAT", 7: "JUMP_SLOT", 8: "RELATIVE",
            16: "DTPMOD64", 17: "DTPOFF64", 18: "TPOFF64"}

# NID suffix alphabet used to encode library/module ids in symbol names.
_B64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+-"


def decode_id(s: str) -> int:
    v = 0
    for c in s:
        v = v * 64 + _B64.index(c)
    return v


@dataclass
class Segment:
    index: int
    type: int
    flags: int
    offset: int
    vaddr: int
    filesz: int
    memsz: int
    align: int

    @property
    def name(self) -> str:
        return PT_NAMES.get(self.type, hex(self.type))

    @property
    def perms(self) -> str:
        return ("r" if self.flags & 4 else "-") + ("w" if self.flags & 2 else "-") + ("x" if self.flags & 1 else "-")


@dataclass
class Symbol:
    index: int
    raw_name: str
    value: int
    size: int
    info: int
    shndx: int
    nid: str = ""
    lib_id: int = -1
    mod_id: int = -1

    @property
    def bind(self) -> int:
        return self.info >> 4

    @property
    def type(self) -> int:
        return self.info & 0xF


@dataclass
class Reloc:
    offset: int
    type: int
    sym: int
    addend: int


@dataclass
class SceElf:
    path: str
    data: bytes = field(repr=False, default=b"")

    def __post_init__(self):
        if not self.data:
            with open(self.path, "rb") as fh:
                self.data = fh.read()
        d = self.data
        if d[:4] != b"\x7fELF" or d[4] != 2 or d[5] != 1:
            raise ValueError("not a little-endian ELF64 image")
        (self.e_type, self.e_machine, _ver, self.entry, self.phoff, self.shoff, _fl, _eh,
         self.phentsize, self.phnum, _she, self.shnum, _shs) = struct.unpack_from("<HHIQQQIHHHHHH", d, 16)
        self.segments: list[Segment] = []
        for i in range(self.phnum):
            t, fl, off, va, _pa, fsz, msz, al = struct.unpack_from("<IIQQQQQQ", d, self.phoff + i * self.phentsize)
            self.segments.append(Segment(i, t, fl, off, va, fsz, msz, al))
        # Address map: LOAD + SCE_RELRO carry mapped bytes.
        self._maps = sorted((s for s in self.segments if s.type in (1, 0x61000010)), key=lambda s: s.vaddr)
        self._map_starts = [s.vaddr for s in self._maps]
        self._parse_dynamic()

    # ---- address translation -------------------------------------------------
    def seg(self, type_: int) -> Segment | None:
        for s in self.segments:
            if s.type == type_:
                return s
        return None

    def seg_for(self, vaddr: int) -> Segment | None:
        i = bisect.bisect_right(self._map_starts, vaddr) - 1
        if i < 0:
            return None
        s = self._maps[i]
        return s if vaddr < s.vaddr + s.memsz else None

    def v2o(self, vaddr: int) -> int | None:
        s = self.seg_for(vaddr)
        if s is None or vaddr >= s.vaddr + s.filesz:
            return None
        return s.offset + (vaddr - s.vaddr)

    def read(self, vaddr: int, n: int) -> bytes:
        o = self.v2o(vaddr)
        if o is None:
            return b""
        s = self.seg_for(vaddr)
        n = min(n, s.vaddr + s.filesz - vaddr)
        return self.data[o:o + n]

    def u64(self, vaddr: int) -> int:
        return struct.unpack("<Q", self.read(vaddr, 8))[0]

    def u32(self, vaddr: int) -> int:
        return struct.unpack("<I", self.read(vaddr, 4))[0]

    def cstr(self, vaddr: int, maxlen: int = 4096) -> bytes:
        o = self.v2o(vaddr)
        if o is None:
            return b""
        end = self.data.find(b"\0", o, o + maxlen)
        return self.data[o:end if end >= 0 else o + maxlen]

    @property
    def text(self) -> Segment:
        return next(s for s in self.segments if s.type == 1 and s.flags & 1)

    # ---- dynamic linking metadata -------------------------------------------
    def _parse_dynamic(self):
        self.dynamic: list[tuple[int, int]] = []
        self.dyn: dict[int, list[int]] = {}
        dseg = self.seg(2)
        self.dynlib = self.seg(0x61000000)
        if dseg is None:
            return
        for i in range(dseg.filesz // 16):
            tag, val = struct.unpack_from("<QQ", self.data, dseg.offset + i * 16)
            if tag == 0:
                break
            self.dynamic.append((tag, val))
            self.dyn.setdefault(tag, []).append(val)

    def _d1(self, name: str) -> int | None:
        v = self.dyn.get(DT[name])
        return v[0] if v else None

    def dynstr(self, off: int) -> str:
        base = self.dynlib.offset + self._d1("SCE_STRTAB") + off
        end = self.data.find(b"\0", base)
        return self.data[base:end].decode("latin-1")

    def needed(self) -> list[str]:
        return [self.dynstr(v) for v in self.dyn.get(DT["NEEDED"], [])]

    def _mods(self, tag: str) -> dict[int, tuple[str, int]]:
        out = {}
        for v in self.dyn.get(DT[tag], []):
            out[v >> 48] = (self.dynstr(v & 0xFFFFFFFF), (v >> 32) & 0xFFFF)
        return out

    def import_modules(self):
        return self._mods("SCE_NEEDED_MODULE")

    def import_libs(self):
        return self._mods("SCE_IMPORT_LIB")

    def export_libs(self):
        return self._mods("SCE_EXPORT_LIB")

    def module_info(self):
        return self._mods("SCE_MODULE_INFO")

    def symbols(self) -> list[Symbol]:
        off = self._d1("SCE_SYMTAB")
        size = self._d1("SCE_SYMTABSZ")
        if off is None:
            return []
        base = self.dynlib.offset + off
        out = []
        for i in range(size // 24):
            name, info, _other, shndx, value, sz = struct.unpack_from("<IBBHQQ", self.data, base + i * 24)
            raw = self.dynstr(name) if name else ""
            s = Symbol(i, raw, value, sz, info, shndx)
            parts = raw.split("#")
            if len(parts) == 3:
                s.nid = parts[0]
                try:
                    s.lib_id, s.mod_id = decode_id(parts[1]), decode_id(parts[2])
                except ValueError:
                    pass
            out.append(s)
        return out

    def _relocs(self, off_tag: str, size_tag: str) -> list[Reloc]:
        off, size = self._d1(off_tag), self._d1(size_tag)
        if off is None or size is None:
            return []
        base = self.dynlib.offset + off
        out = []
        for i in range(size // 24):
            r_off, r_info, r_add = struct.unpack_from("<QQq", self.data, base + i * 24)
            out.append(Reloc(r_off, r_info & 0xFFFFFFFF, r_info >> 32, r_add))
        return out

    def rela(self) -> list[Reloc]:
        return self._relocs("SCE_RELA", "SCE_RELASZ")

    def jmprel(self) -> list[Reloc]:
        return self._relocs("SCE_JMPREL", "SCE_PLTRELSZ")
