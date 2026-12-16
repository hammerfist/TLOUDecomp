"""Independent formatting contracts and deterministic decimal checks."""
import math
from pathlib import Path
import random
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import test_runtime_parsing as probes


def vectors():
    # Probe transitions from fixed to scientific notation after rounding,
    # halfway values, signed zero, subnormals and both ends of binary64.
    for value in (0., -0., 0.125, -0.375, 0.000099999, 0.0000099999, 99.5, 999.5,
                  math.ldexp(1., -1074), sys.float_info.min, sys.float_info.max):
        for spec in (".0g", "#.3g", "+.17E", "020.2f"):
            yield value, spec
    rng = random.Random(0x5D71)
    for i in range(72):
        value = math.ldexp(rng.uniform(-1, 1), rng.randrange(-90, 91))
        flags = ("+", " #", "0", "#", "")[i % 5]
        yield value, flags + "24." + str(i % 20) + "fEgG"[i % 4]


class FormatEdges(unittest.TestCase):
    def test_contract(self):
        cases = list(vectors())
        current = []

        def observe(cpu):
            from unicorn import UC_HOOK_INTR
            from unicorn.x86_const import UC_X86_REG_RDI

            def feed(uc, number, _):
                self.assertEqual(number, 0x7f)
                address = uc.reg_read(UC_X86_REG_RDI)
                if not cases:
                    uc.mem_write(address + 8, b"\0")
                    return
                value, spec = cases.pop(0)
                current[:] = [value, spec]
                expected = format(value, spec)
                self.assertLess(len(expected), 512)
                uc.mem_write(address, struct.pack("<d32s512s", value,
                                                  ("%"+spec).encode(), expected.encode()))

            cpu.hook_add(UC_HOOK_INTR, feed)

        try:
            probes.Parsing.probe(self, ("memory", "print", "strings", "format"),
                                 None, "format_edges.cpp", observe)
        except AssertionError as exc:
            self.fail(f"{exc} during {current or 'static contracts'}")
        self.assertFalse(cases)


if __name__ == "__main__":
    unittest.main()
