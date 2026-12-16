"""VEX.256 lane permutation semantics, including zero masks and aliasing."""
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import test_wide as probes


class PermuteHalves(unittest.TestCase):
    def test_controls(self):
        # The input address straddles a page. Rotate the destination to cover
        # register aliasing with both sources as well as independent registers.
        a, b = probes.PATTERN[32:], probes.PATTERN[:32]
        halves = [a[:16], a[16:], b[:16], b[16:]]
        for op in ("vperm2f128", "vperm2i128"):
            for src in ("%ymm12", "-12(%rsi,%rdx,4)"):
                body = "\n".join(f"{op} $" + f"{n}, {src}, %ymm9, %ymm{(9, 12, 15)[n%3]}"
                                 for n in range(256))
                side, stop = probes.Wide.program(self, body)
                self.assertLess(stop, probes.INPUT)
                self.assertEqual(len(side.wide), 256)
                uc = side.uc
                for n, (pc, (length, mnemonic)) in enumerate(sorted(side.wide.items())):
                    with self.subTest(op=op, src=src, control=n):
                        self.assertEqual(mnemonic, op)
                        uc.reg_write(side.YMM[9], int.from_bytes(a, "little"))
                        uc.reg_write(side.YMM[12], int.from_bytes(b, "little"))
                        uc.reg_write(side.YMM[15], (1 << 256) - 1)
                        uc.reg_write(side.X.UC_X86_REG_EFLAGS, 0x8d7)
                        uc.emu_start(pc, pc+length, count=2)
                        self.assertIsNone(side.ctx.end)
                        self.assertEqual(uc.reg_read(side.R["rip"]), pc+length)
                        self.assertEqual(uc.reg_read(side.X.UC_X86_REG_EFLAGS) & 0x8d5, 0x8d5)
                        selectors = (n % 16, n // 16)
                        expected = b"".join(bytes(16) if i >= 8 else halves[i % 4] for i in selectors)
                        dest = (9, 12, 15)[n%3]
                        self.assertEqual(uc.reg_read(side.YMM[dest]).to_bytes(32, "little"), expected)
                        self.assertIn((pc, length), side.cov)
                self.assertFalse(side.ctx.written)

    def test_alias_both(self):
        side = probes.Wide().execute("""
vmovups (%rsi), %ymm3
vperm2f128 $1, %ymm3, %ymm3, %ymm3
vperm2i128 $51, %ymm3, %ymm3, %ymm3
""")
        self.assertEqual(side.uc.reg_read(side.YMM[3]).to_bytes(32, "little"), probes.PATTERN[:16]*2)

    def test_fault_before_zero(self):
        for op in ("vperm2f128", "vperm2i128"):
            side, end = probes.Wide.program(self, f"{op} $136, (%rax), %ymm8, %ymm8")
            side.uc.reg_write(side.YMM[8], 123)
            side.uc.emu_start(probes.START, end, count=5)
            self.assertEqual(side.ctx.end, ("fault", "null-page"))
            self.assertEqual(side.uc.reg_read(side.YMM[8]), 123)
            self.assertFalse(side.ctx.written)


if __name__ == "__main__":
    unittest.main()
