""".eh_frame / .eh_frame_hdr parser.

The PS4 ABI requires unwind tables for every function, so the FDE list is the
most reliable source of function boundaries in a stripped SCE ELF: each FDE
gives an exact [pc_begin, pc_begin + pc_range) interval emitted by the compiler.
"""
from __future__ import annotations

import struct
from dataclasses import dataclass

from .sceelf import SceElf

PT_GNU_EH_FRAME = 0x6474E550


@dataclass
class Cie:
    addr: int
    version: int
    augmentation: str
    code_align: int
    data_align: int
    ra_reg: int
    fde_enc: int = 0
    lsda_enc: int = 0xFF
    personality: int = 0
    signal: bool = False


@dataclass
class Fde:
    addr: int
    cie: Cie
    pc_begin: int
    pc_range: int
    lsda: int = 0

    @property
    def pc_end(self) -> int:
        return self.pc_begin + self.pc_range


class _Reader:
    def __init__(self, elf: SceElf, vaddr: int):
        self.elf, self.d = elf, elf.data
        self.va = vaddr
        self.o = elf.v2o(vaddr)

    def _adv(self, n):
        self.o += n
        self.va += n

    def u8(self):
        v = self.d[self.o]
        self._adv(1)
        return v

    def fmt(self, f, n):
        v = struct.unpack_from(f, self.d, self.o)[0]
        self._adv(n)
        return v

    def uleb(self):
        v = s = 0
        while True:
            b = self.u8()
            v |= (b & 0x7F) << s
            s += 7
            if not b & 0x80:
                return v

    def sleb(self):
        v = s = 0
        while True:
            b = self.u8()
            v |= (b & 0x7F) << s
            s += 7
            if not b & 0x80:
                if b & 0x40:
                    v -= 1 << s
                return v

    def cstr(self):
        end = self.d.index(b"\0", self.o)
        s = self.d[self.o:end].decode("latin-1")
        self._adv(end - self.o + 1)
        return s

    def encoded(self, enc: int, value_only: bool = False) -> int:
        if enc == 0xFF:
            return 0
        here = self.va
        f = enc & 0x0F
        if f == 0x00:
            v = self.fmt("<Q", 8)
        elif f == 0x01:
            v = self.uleb()
        elif f == 0x02:
            v = self.fmt("<H", 2)
        elif f == 0x03:
            v = self.fmt("<I", 4)
        elif f == 0x04:
            v = self.fmt("<Q", 8)
        elif f == 0x09:
            v = self.sleb()
        elif f == 0x0A:
            v = self.fmt("<h", 2)
        elif f == 0x0B:
            v = self.fmt("<i", 4)
        elif f == 0x0C:
            v = self.fmt("<q", 8)
        else:
            raise ValueError(f"unsupported DW_EH_PE format {enc:#x}")
        if value_only or v == 0:
            return v
        if enc & 0x70 == 0x10:
            v += here
        if enc & 0x80:  # indirect
            v = self.elf.u64(v) if self.elf.v2o(v) is not None else v
        return v & 0xFFFFFFFFFFFFFFFF


def eh_frame_hdr(elf: SceElf):
    """Return (eh_frame_vaddr, [(func_start, fde_addr), ...]) from .eh_frame_hdr."""
    seg = elf.seg(PT_GNU_EH_FRAME)
    r = _Reader(elf, seg.vaddr)
    ver, ehp_enc, cnt_enc, tab_enc = r.u8(), r.u8(), r.u8(), r.u8()
    assert ver == 1
    eh_frame = r.encoded(ehp_enc)
    count = r.encoded(cnt_enc, value_only=True)
    assert tab_enc == 0x3B, "expected datarel|sdata4 table"
    table = []
    for _ in range(count):
        a = r.fmt("<i", 4) + seg.vaddr
        b = r.fmt("<i", 4) + seg.vaddr
        table.append((a, b))
    return eh_frame, table


def parse_eh_frame(elf: SceElf) -> tuple[list[Cie], list[Fde]]:
    seg = elf.seg(PT_GNU_EH_FRAME)
    start, _table = eh_frame_hdr(elf)
    end = seg.vaddr
    cies: dict[int, Cie] = {}
    fdes: list[Fde] = []
    pos = start
    while pos < end:
        r = _Reader(elf, pos)
        length = r.fmt("<I", 4)
        if length == 0:
            break
        assert length != 0xFFFFFFFF, "64-bit DWARF not expected"
        body = r.va
        nxt = body + length
        cie_id = r.fmt("<I", 4)
        if cie_id == 0:
            ver = r.u8()
            aug = r.cstr()
            ca, da = r.uleb(), r.sleb()
            ra = r.u8() if ver == 1 else r.uleb()
            c = Cie(pos, ver, aug, ca, da, ra)
            if aug.startswith("z"):
                r.uleb()
                for ch in aug[1:]:
                    if ch == "R":
                        c.fde_enc = r.u8()
                    elif ch == "P":
                        c.personality = r.encoded(r.u8())
                    elif ch == "L":
                        c.lsda_enc = r.u8()
                    elif ch == "S":
                        c.signal = True
            cies[pos] = c
        else:
            c = cies[body - cie_id]
            begin = r.encoded(c.fde_enc)
            rng = r.encoded(c.fde_enc & 0x0F, value_only=True)
            lsda = 0
            if c.augmentation.startswith("z"):
                alen = r.uleb()
                if alen and c.lsda_enc != 0xFF:
                    lsda = r.encoded(c.lsda_enc)
            fdes.append(Fde(pos, c, begin, rng, lsda))
        pos = nxt
    fdes.sort(key=lambda f: f.pc_begin)
    return list(cies.values()), fdes
