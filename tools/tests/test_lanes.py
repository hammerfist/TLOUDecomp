"""Exercise the VEX.128 fallback with synthetic code and data only."""
from pathlib import Path
import struct
import sys
import tempfile
from types import SimpleNamespace
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tlou_re import abi, build, data_layout, emu, lanes, objdiff


def packed(*words):
    return int.from_bytes(struct.pack("<4I", *words), "little")


class Vectors(unittest.TestCase):
    def test_selectors(self):
        value = packed(0, 0x80000000, 0x7f800001, 0xffffffff)
        parts = (0, 0x80000000, 0x7f800001, 0xffffffff)
        for mask in range(256):
            expect = packed(*(parts[(mask >> shift) & 3] for shift in (0, 2, 4, 6)))
            self.assertEqual(lanes.permute(value, mask, 32, True), expect)
            selectors = packed(*((mask >> shift) | 0xfffffffc for shift in (0, 2, 4, 6)))
            self.assertEqual(lanes.permute(value, selectors, 32, False), expect)
        self.assertEqual(lanes.permute(value, 1, 64, True), packed(*parts[2:], *parts[:2]))
        self.assertEqual(lanes.permute(value, packed(3, 0, 1, 0), 64, False),
                         packed(*parts[2:], *parts[:2]))
        self.assertEqual(lanes.blend(value, packed(1, 2, 3, 4), packed(1, 0x80000000, 0, 0xffffffff)),
                         packed(0, 2, 0x7f800001, 4))

    def test_three_operand_sources(self):
        try:
            import unicorn
        except ImportError:
            self.skipTest("requires Unicorn")
        from tlou_re import vex
        if not build.find_tool("clang++"):
            self.skipTest("requires clang++")
        with tempfile.TemporaryDirectory() as root:
            path = Path(root) / "sources.o"
            data_layout.assemble("""
.text
vshufps $0x14,%xmm0,%xmm1,%xmm0
vmovss %xmm0,%xmm1,%xmm0
vpaddd %xmm1,%xmm0,%xmm3
vsubps %xmm8,%xmm9,%xmm8
vaddps (%rax),%xmm9,%xmm10
vcmpltps %xmm10,%xmm9,%xmm10
ret
""", path)
            code = next(s.data for s in objdiff.ElfObject.load(str(path)).sections if s.name == ".text")
        start = emu.SCR_BASE
        end = start + len(code) - 1
        instructions = list(abi.make_decoder().disasm_lite(code, start))
        image = SimpleNamespace(in_image=lambda a: False)
        side = emu.Side(image, start, end+1, end+1, None, True, instructions)
        self.assertIsNone(vex.candidate("vfmadd132ps", "xmm0, xmm1, xmm0"))
        self.assertIsNone(vex.candidate("vpermilps", "xmm0, xmm1, xmm0"))
        for _ in range(2):
            uc = side.uc
            uc.mem_write(start, code)
            uc.mem_write(start+128, struct.pack("<4f", 1, -1, 0, 3))
            uc.reg_write(side.R["rax"], start+128)
            uc.reg_write(side.XMM[0], packed(1, 2, 3, 4))
            uc.reg_write(side.XMM[1], packed(5, 6, 7, 8))
            for n in (8, 9):
                uc.reg_write(side.XMM[n], int.from_bytes(struct.pack("<4f", *([float(n)]*4)), "little"))
            uc.emu_start(start, end, count=20)
            self.assertEqual(uc.reg_read(side.R["rip"]), end)
            self.assertEqual(uc.reg_read(side.XMM[0]), packed(5, 6, 7, 8))
            self.assertEqual(uc.reg_read(side.XMM[3]), packed(10, 12, 14, 16))
            self.assertEqual(uc.reg_read(side.XMM[8]), packed(*([0x3f800000]*4)))
            self.assertEqual(uc.reg_read(side.XMM[10]), packed(0xffffffff, 0, 0, 0xffffffff))
            side.make()

    def test_hook(self):
        try:
            import unicorn
        except ImportError:
            self.skipTest("requires Unicorn")
        if not build.find_tool("clang++"):
            self.skipTest("requires clang++")
        with tempfile.TemporaryDirectory() as root:
            path = Path(root) / "lanes.o"
            data_layout.assemble("""
.text
vpermilps $27,%xmm0,%xmm1
vbroadcastss 4(%rax,%rcx,4),%xmm2
vblendvps %xmm2,%xmm1,%xmm0,%xmm3
vpermilpd $1,%xmm1,%xmm4
vpermilps %xmm0,%xmm1,%xmm5
vbroadcastss literal(%rip),%xmm6
ret
literal: .long 0x7fc08011
vpermilps $27,%ymm0,%ymm1
""", path)
            code = next(s.data for s in objdiff.ElfObject.load(str(path)).sections if s.name == ".text")
        start = emu.SCR_BASE
        end = start + code.index(b"\xc3\x11\x80\xc0\x7f")
        image = SimpleNamespace(in_image=lambda a: False)
        side = emu.Side(image, start, start+len(code), end, None, True)
        uc = side.uc
        uc.mem_write(start, code)
        uc.mem_write(start+128, struct.pack("<I", 0x80000000))
        uc.reg_write(side.R["rax"], start+116)
        uc.reg_write(side.R["rcx"], 2)
        uc.reg_write(side.XMM[0], packed(1, 2, 3, 4))
        uc.reg_write(side.X.UC_X86_REG_YMM1, (1 << 256)-1)
        uc.emu_start(start, end, count=16)
        self.assertEqual(uc.reg_read(side.R["rip"]), end)
        self.assertEqual(uc.reg_read(side.X.UC_X86_REG_YMM1), packed(4, 3, 2, 1))
        self.assertEqual(uc.reg_read(side.XMM[2]), packed(*([0x80000000]*4)))
        self.assertEqual(uc.reg_read(side.XMM[3]), packed(4, 3, 2, 1))
        self.assertEqual(uc.reg_read(side.XMM[4]), packed(2, 1, 4, 3))
        self.assertEqual(uc.reg_read(side.XMM[5]), packed(3, 2, 1, 4))
        self.assertEqual(uc.reg_read(side.XMM[6]), packed(*([0x7fc08011]*4)))
        decoder = abi.make_decoder()
        wide = next(decoder.disasm(code[end-start+5:], end+5))
        self.assertFalse(lanes.apply(side, wide))
        ins = list(decoder.disasm(code, start))[1]
        uc.reg_write(side.R["rax"], 0)
        self.assertFalse(lanes.apply(side, ins))
        self.assertEqual(uc.reg_read(side.R["rip"]), end)


if __name__ == "__main__":
    unittest.main()
