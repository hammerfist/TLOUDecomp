"""Synthetic tests for VEX.128 integer shift and insertion operands."""
from pathlib import Path
import struct
import sys
import tempfile
from types import SimpleNamespace
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tlou_re import abi, build, data_layout, emu, objdiff, vex


class VexOperands(unittest.TestCase):
    def execute(self, body):
        try:
            import unicorn
        except ImportError:
            self.skipTest("requires Unicorn")
        if not build.find_tool("clang++"):
            self.skipTest("requires clang++")
        with tempfile.TemporaryDirectory() as root:
            path = Path(root) / "operands.o"
            data_layout.assemble(".text\n" + body + "\nret\n", path)
            binary = objdiff.ElfObject.load(str(path))
            code = next(s.data for s in binary.sections if s.name == ".text")

        start = emu.SCR_BASE
        end = start + len(code) - 1
        instructions = list(abi.make_decoder().disasm_lite(code, start))
        image = SimpleNamespace(in_image=lambda a: False)
        side = emu.Side(image, start, end + 1, end + 1, None, True, instructions)
        side.ctx = SimpleNamespace(end=None)
        uc = side.uc
        uc.mem_write(start, code)
        uc.mem_write(start + 256, struct.pack("<I", 0x11223344))
        uc.reg_write(side.R["rax"], start + 256)
        uc.reg_write(side.R["rdx"], 0x123456789abcdef0)
        source = 0xff778899aabbccdd8000000101020304
        for reg in side.YMM:
            uc.reg_write(reg, (1 << 256) - 1)
        uc.reg_write(side.XMM[9], source)
        uc.reg_write(side.XMM[1], 4)
        uc.emu_start(start, end, count=64)
        self.assertIsNone(side.ctx.end)
        self.assertEqual(uc.reg_read(side.R["rip"]), end)
        self.assertEqual(uc.reg_read(side.XMM[9]), source)
        return [uc.reg_read(reg) for reg in side.YMM]

    def test_byte_alignment(self):
        regs = self.execute("""
vpalignr $8, %xmm1, %xmm9, %xmm0
vpalignr $0, %xmm1, %xmm9, %xmm2
vpalignr $16, %xmm1, %xmm9, %xmm3
vpalignr $32, %xmm1, %xmm9, %xmm4
vpalignr $8, %xmm1, %xmm9, %xmm1
""")
        expected = 0x80000001010203040000000000000000
        self.assertEqual(regs[0], expected)
        self.assertEqual(regs[1], expected)
        self.assertEqual(regs[2], 4)
        self.assertEqual(regs[3], 0xff778899aabbccdd8000000101020304)
        self.assertEqual(regs[4], 0)

    def test_packed_shifts(self):
        regs = self.execute("""
vpslld $13, %xmm9, %xmm0
vpsrlq $32, %xmm9, %xmm10
vpsrld $1, %xmm9, %xmm2
vpsrad $255, %xmm9, %xmm3
vpsllw $16, %xmm9, %xmm4
vpsrldq $12, %xmm9, %xmm5
vpslldq $8, %xmm9, %xmm6
vpsrlw %xmm1, %xmm9, %xmm1
""")
        self.assertEqual(regs[0], 0xf1132000799ba0000000200040608000)
        self.assertEqual(regs[10], 0x00000000ff7788990000000080000001)
        self.assertEqual(regs[2], 0x7fbbc44c555de66e4000000000810182)
        self.assertEqual(regs[3], 0xffffffffffffffffffffffff00000000)
        self.assertEqual(regs[4], 0)
        self.assertEqual(regs[5], 0xff778899)
        self.assertEqual(regs[6], 0x80000001010203040000000000000000)
        self.assertEqual(regs[1], 0x0ff708890aab0ccd0800000000100030)

    def test_insert(self):
        regs = self.execute("""
vpinsrd $1, %edx, %xmm9, %xmm0
vpinsrd $2, (%rax), %xmm9, %xmm12
vpinsrb $15, %edx, %xmm9, %xmm3
vpinsrw $0, %edx, %xmm9, %xmm4
vpinsrq $1, %rdx, %xmm9, %xmm5
""")
        self.assertEqual(regs[0], 0xff778899aabbccdd9abcdef001020304)
        self.assertEqual(regs[12], 0xff778899112233448000000101020304)
        self.assertEqual(regs[3], 0xf0778899aabbccdd8000000101020304)
        self.assertEqual(regs[4], 0xff778899aabbccdd800000010102def0)
        self.assertEqual(regs[5], 0x123456789abcdef08000000101020304)

    def test_unrelated(self):
        self.assertIsNone(vex.candidate("vpslld", "ymm1, ymm2, 1"))
        self.assertIsNone(vex.candidate("vpsllvd", "xmm1, xmm2, xmm3"))
        self.assertIsNone(vex.candidate("vpshufd", "xmm1, xmm2, 1"))


if __name__ == "__main__":
    unittest.main()
