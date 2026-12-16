"""Synthetic write-accounting, stale-state and silent-equality regressions."""
from pathlib import Path
from types import SimpleNamespace
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tlou_re import emu
try:
    import unicorn
except ImportError:
    unicorn = None


def exercise(split, marker=1, displacement=12, pointer=520, original=True):
    """Run a pair of small stores in a loop and then a completely separate store."""
    address = 0x102b0
    data = emu.SCR_BASE + pointer
    flag = emu.BASE + 0x23020
    # MOV [RDI+disp8],RAX / MOV [RDI],RAX / ADD RDI,32 / DEC ECX / JNZ loop
    body = b"\x48\x89\x47" + bytes([displacement]) + bytes.fromhex("4889074883c720ffc9")
    code = body + b"\x75" + bytes([256 - len(body) - 2]) + b"\xc6\x06" + bytes([marker]) + b"\xc3"
    text = bytearray(emu.PAGE)
    offset = address % emu.PAGE
    text[offset:offset+len(code)] = code
    image = SimpleNamespace(
        vptrs={},
        page=lambda a: bytes(text) if a == address - offset else bytes(emu.PAGE),
        in_image=lambda a: emu.BASE <= a < emu.BASE + 0x30000,
    )
    if split is not None:
        image.split_scratch = split
    begin = emu.BASE + address
    end = begin + len(code)
    side = emu.Side(image, begin, end, end, None, original)
    harness = object.__new__(emu.Harness)
    plan = emu.ParamPlan([("int", 64, True)] * 6, [], ("void",), "", 4, 0)
    env = emu.Env(2, plan)
    env.int_args[0], env.int_args[1], env.int_args[3] = data, flag, 16
    result = harness.run(side, begin, env, plan, [])
    expected = {data + i*32 + d + j for i in range(16) for d in (0, displacement) for j in range(8)}
    expected.add(flag)
    return harness, plan, side, result, expected, flag


@unittest.skipIf(unicorn is None, "requires Unicorn")
class TestSplitScratch(unittest.TestCase):
    def test_following_write_and_reset(self):
        for pointer in (520, emu.PAGE + 520, emu.PAGE - 5):
            with self.subTest(pointer=pointer):
                _, _, side, out, expected, flag = exercise(True, pointer=pointer)
                self.assertEqual(out.end, ("ret",))
                self.assertEqual(out.written, expected)
                self.assertEqual(set(out.mem), expected)
                self.assertEqual(out.mem[flag], 1)
                self.assertEqual(bytes(side.uc.mem_read(flag, 1)), b"\x01")
                side.reset()
                self.assertEqual(bytes(side.uc.mem_read(flag, 1)), b"\x00")

    def test_aligned_control(self):
        for split in (None, False, True):
            with self.subTest(split=split):
                _, _, _, out, expected, _ = exercise(split, displacement=16)
                self.assertEqual(out.end, ("ret",))
                self.assertEqual(out.written, expected)

    def test_unequal_marker_is_detected(self):
        h, plan, a, left, _, _ = exercise(True, marker=1)
        _, _, b, right, _, _ = exercise(True, marker=2, original=False)
        self.assertIn("memory at ", h.compare(left, right, plan, a, b))

    def test_scratch_extent_and_recreation(self):
        for split in (None, False, True):
            _, _, side, _, _, _ = exercise(split, displacement=16)
            for _ in range(2):
                start, end = emu.SCR_BASE, emu.SCR_BASE + emu.SCR_SIZE + emu.PAGE
                regions = [(lo, hi + 1) for lo, hi, _ in side.uc.mem_regions() if lo < end and start <= hi]
                self.assertEqual(sum(hi-lo for lo, hi in regions), end-start)
                self.assertEqual(len(regions), (end-start)//emu.PAGE if split else 1)
                side.uc.mem_write(end - 1, b"\x56")
                self.assertEqual(bytes(side.uc.mem_read(end - 1, 1)), b"\x56")
                with self.assertRaises(unicorn.UcError):
                    side.uc.mem_read(end, 1)
                side.make()


if __name__ == "__main__":
    unittest.main()
