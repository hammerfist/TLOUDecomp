"""Exercise 256-bit loads, stores and dataflow using synthetic programs."""
from pathlib import Path
import sys
import tempfile
from types import SimpleNamespace
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tlou_re import abi, build, data_layout, emu, objdiff, wide

START = emu.SCR_BASE
INPUT = START + 0xff8
OUTPUT = START + 0x3008
PATTERN = bytes((i * 43 + 19) & 255 for i in range(64))


class Wide(unittest.TestCase):
    def program(self, body):
        try:
            import unicorn
        except ImportError:
            self.skipTest("requires Unicorn")
        if not build.find_tool("clang++"):
            self.skipTest("requires clang++")
        with tempfile.TemporaryDirectory() as root:
            path = Path(root) / "probe.o"
            data_layout.assemble(".text\n" + body + "\nret\n", path)
            obj = objdiff.ElfObject.load(str(path))
            code = next(s.data for s in obj.sections if s.name == ".text")
        insns = list(abi.make_decoder().disasm_lite(code, START))
        image = SimpleNamespace(in_image=lambda a: False)
        side = emu.Side(image, START, START+len(code), START+len(code), None, True, insns)
        side.ctx = SimpleNamespace(written=set(), end=None, env=SimpleNamespace(scratch=bytes(emu.SCR_SIZE)))
        side.uc.mem_write(START, code)
        side.uc.mem_write(INPUT, PATTERN)
        side.uc.reg_write(side.R["rsi"], INPUT)
        side.uc.reg_write(side.R["rdi"], OUTPUT)
        side.uc.reg_write(side.R["rdx"], 3)
        return side, START+len(code)-1

    def execute(self, body):
        side, end = self.program(body)
        side.uc.emu_start(START, end, count=100)
        self.assertIsNone(side.ctx.end)
        self.assertEqual(side.uc.reg_read(side.R["rip"]), end)
        return side

    def test_broadcast_without_wide_register(self):
        side = self.execute("vbroadcastss 1(%rsi), %xmm7")
        self.assertEqual(side.uc.reg_read(side.YMM[7]).to_bytes(32, "little"),
                         PATTERN[1:5] * 4 + bytes(16))

    def test_broadcast(self):
        side = self.execute("""
vbroadcastss -8(%rsi,%rdx,4), %ymm1
vbroadcastsd (%rsi), %ymm2
vbroadcastf128 (%rsi), %ymm3
vbroadcastss %xmm1, %xmm1
vbroadcastsd %xmm3, %ymm4
""")
        for idx, expected in ((1, PATTERN[4:8] * 4 + bytes(16)), (2, PATTERN[:8] * 4),
                              (3, PATTERN[:16] * 2), (4, PATTERN[:8] * 4)):
            self.assertEqual(side.uc.reg_read(side.YMM[idx]).to_bytes(32, "little"), expected)

    def test_blend_signs(self):
        for name, lane in (("vblendvps", 4), ("vblendvpd", 8), ("vpblendvb", 1)):
            for width, reg in ((16, "xmm"), (32, "ymm")):
                side, end = self.program(f"""
vmovups (%rsi), %{reg}1
vmovups 32(%rsi), %{reg}2
{name} %{reg}2, %{reg}1, %{reg}2, %{reg}2
""")
                mask = bytes(255 if (i // lane) % 2 else 1 for i in range(width))
                side.uc.mem_write(INPUT+32, mask)
                side.uc.emu_start(START, end, count=10)
                expected = bytes(PATTERN[i] if (i // lane) % 2 else 1 for i in range(width))
                self.assertIsNone(side.ctx.end)
                actual = side.uc.reg_read(side.YMM[2]).to_bytes(32, "little")
                self.assertEqual(actual, expected + bytes(32-width))

    def test_vector_flags(self):
        for name, width, lane in (("vtestps", 16, 32), ("vtestpd", 32, 64), ("vptest", 32, 1)):
            reg = "ymm" if width == 32 else "xmm"
            code = f"{name} %{reg}1, %{reg}0"
            side, end = self.program(code)
            bit = 1 << (lane-1)
            for x, y, expected in ((0, 0, 0x41), (bit, bit, 1), (0, bit, 0x40),
                                   (bit, bit | (1 << (width*8-1)), 0),
                                   (1, 1, 1 if lane == 1 else 0x41)):
                side.uc.reg_write(side.YMM[0], x)
                side.uc.reg_write(side.YMM[1], y)
                side.uc.reg_write(side.X.UC_X86_REG_EFLAGS, 0x8d7)
                side.uc.emu_start(START, end, count=5)
                self.assertIsNone(side.ctx.end)
                flags = side.uc.reg_read(side.X.UC_X86_REG_EFLAGS)
                self.assertEqual(flags & 0x8d5, expected)

    def test_reset_restores_fp_controls(self):
        side, _ = self.program("vpxor %xmm0, %xmm0, %xmm0")
        reg = side.X.UC_X86_REG_MXCSR
        initial = side.uc.reg_read(reg)
        side.uc.reg_write(reg, initial ^ 0x2001)
        side.reset()
        self.assertEqual(side.uc.reg_read(reg), initial)

    def test_constant_compare(self):
        side, end = self.program("""
vcmptrueps %ymm0, %ymm0, %ymm0
vcmpfalseps %xmm0, %xmm0, %xmm1
""")
        side.uc.reg_write(side.X.UC_X86_REG_MXCSR, 0x1f80)
        side.uc.reg_write(side.YMM[0], 0x7f800001 << 192)
        side.uc.reg_write(side.YMM[1], (1 << 256) - 1)
        side.uc.emu_start(START, end, count=10)
        self.assertIsNone(side.ctx.end)
        self.assertEqual(side.uc.reg_read(side.YMM[0]), (1 << 256) - 1)
        self.assertEqual(side.uc.reg_read(side.YMM[1]), 0)
        self.assertEqual(side.uc.reg_read(side.X.UC_X86_REG_MXCSR), 0x1f81)

    def test_align_bytes(self):
        for width, reg in ((16, "xmm"), (32, "ymm")):
            side = self.execute(f"""
vmovups 32(%rsi), %{reg}9
vmovups (%rsi), %{reg}1
vpalignr $1, (%rsi), %{reg}9, %{reg}0
vpalignr $17, %{reg}1, %{reg}9, %{reg}1
vpalignr $32, (%rsi), %{reg}9, %{reg}2
vpalignr $8, (%rsi), %{reg}9, %{reg}9
""")
            for idx, count in ((0, 1), (1, 17), (2, 32), (9, 8)):
                expected = bytearray(32)
                for pos in range(0, width, 16):
                    pair = PATTERN[pos:pos+16] + PATTERN[pos+32:pos+48] + bytes(16)
                    expected[pos:pos+16] = pair[count:count+16]
                self.assertEqual(side.uc.reg_read(side.YMM[idx]).to_bytes(32, "little"), expected)

    def test_align_bytes_reads_even_when_zero(self):
        side, end = self.program("vpalignr $32, (%rax), %xmm1, %xmm0")
        side.uc.reg_write(side.YMM[0], 123)
        side.uc.emu_start(START, end, count=10)
        self.assertEqual(side.ctx.end, ("fault", "null-page"))
        self.assertEqual(side.uc.reg_read(side.YMM[0]), 123)

    def test_move(self):
        side = self.execute("""
vmovups -12(%rsi,%rdx,4), %ymm13
vmovdqu %ymm13, (%rdi)
vxorps %ymm13, %ymm13, %ymm11
vmovupd %ymm11, 32(%rdi)
""")
        self.assertEqual(side.read(OUTPUT, 64), PATTERN[:32] + bytes(32))
        self.assertEqual(side.ctx.written, set(range(OUTPUT, OUTPUT+64)))
        self.assertEqual(side.uc.reg_read(side.YMM[13]), int.from_bytes(PATTERN[:32], "little"))

    def test_alias_and_logical(self):
        side = self.execute("""
vmovups (%rsi), %ymm0
vmovups 32(%rsi), %ymm1
vandnps %ymm0, %ymm1, %ymm0
vorps 32(%rsi), %ymm0, %ymm2
vmovups %ymm0, (%rdi)
vmovups %ymm2, 32(%rdi)
""")
        pairs = list(zip(PATTERN[:32], PATTERN[32:]))
        self.assertEqual(side.read(OUTPUT, 32), bytes(a & ~b for a, b in pairs))
        self.assertEqual(side.read(OUTPUT+32, 32), bytes(a | b for a, b in pairs))

    def test_halves(self):
        side = self.execute("""
vmovups (%rsi), %ymm0
vinsertf128 $1, 32(%rsi), %ymm0, %ymm0
vextractf128 $1, %ymm0, (%rdi)
vextracti128 $0, %ymm0, %xmm1
vinserti128 $0, %xmm1, %ymm0, %ymm1
vmovups %ymm1, 16(%rdi)
vzeroupper
vmovups %ymm1, 48(%rdi)
""")
        self.assertEqual(side.read(OUTPUT, 80),
                         PATTERN[32:48] + PATTERN[:16] + PATTERN[32:48] + PATTERN[:16] + bytes(16))

    def test_narrow_write(self):
        side = self.execute("""
vmovups (%rsi), %ymm1
vmovups 32(%rsi), %xmm1
vmovups %ymm1, (%rdi)
vmovups (%rsi), %ymm1
movups 32(%rsi), %xmm1
vmovups %ymm1, 32(%rdi)
""")
        self.assertEqual(side.read(OUTPUT, 64), PATTERN[32:48]+bytes(16)+PATTERN[32:48]+PATTERN[16:32])

    def test_faults(self):
        for body, reason in (("vmovaps (%rsi), %ymm1", ("trap", 13)),
                             ("vmovups %ymm2, (%rax)", ("fault", "null-page"))):
            side, end = self.program(body)
            side.uc.emu_start(START, end, count=10)
            self.assertEqual(side.ctx.end, reason)
            self.assertFalse(side.ctx.written)

    def test_unsupported(self):
        for m, args in [("vmulps", "ymm1, ymm2, ymm0"), ("vmovups", "zmm0, [rax]")]:
            with self.assertRaises(emu.Unsupported):
                wide.check(m, args)


if __name__ == "__main__":
    unittest.main()
