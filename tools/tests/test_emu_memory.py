"""Synthetic negative controls for independent memory accounting."""
from pathlib import Path
import struct
import sys
from types import SimpleNamespace as NS
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tlou_re import emu, emu_memory as check


class Readback(unittest.TestCase):
    def test_equal_and_changed(self):
        before = bytes(514)
        after = bytearray(before)
        after[255] = after[256] = after[513] = 9
        self.assertEqual(check.unobserved(3, before, after, {258}), 2)
        self.assertEqual(check.unobserved(3, before, after, {258, 259, 516}), 0)
        self.assertEqual(check.unobserved(3, before, before, set()), 0)
        with self.assertRaises(ValueError):
            check.unobserved(0, before, after[:-1], set())

    def test_randomized_overlaps_cross_pages(self):
        scratch = bytes(range(251)) * (emu.SCR_SIZE // 251 + 1)
        env = NS(globals_mode=True, scratch=scratch, seed=7)
        side = NS(mapped={emu.BASE, emu.BASE + emu.PAGE}, image=NS(page=lambda p: bytes(emu.PAGE)))
        globs = [emu.PAGE - 17, emu.PAGE - 13]
        expected = bytearray(2 * emu.PAGE)
        for g in globs:
            offset = (7 * g + 64 * 7) % (emu.SCR_SIZE - 256)
            expected[g:g+256] = scratch[offset:offset+256]
        self.assertEqual(b"".join(v for _, v in sorted(check.initial_pages(side, env, globs))), expected)
        side.mapped.remove(emu.BASE)
        with self.assertRaises(ValueError):
            list(check.initial_pages(side, env, globs))

    def test_missing_hook_on_each_region(self):
        env = NS(globals_mode=False, scratch=bytes(emu.SCR_SIZE), stack_args=[9])
        auto = emu.WILD_LO
        stack = struct.pack("<QQ", emu.SENTINEL, 9)
        addresses = [emu.SCR_BASE, emu.SCR_BASE + emu.SCR_SIZE, emu.ENTRY_RSP, emu.BASE, emu.OBJ_BASE, auto]
        self.assertEqual(len(set(addresses)), 6)

        def read(p, size):
            data = bytearray((stack if p == emu.ENTRY_RSP else b"").ljust(size, b"\0"))
            data[-1] = 1
            changed.add(p + size - 1)
            return data

        changed = set()
        side = NS(uc=NS(mem_read=read), auto={auto}, obj=NS(blob=b""), obj_pages=emu.PAGE,
                  mapped={emu.BASE}, image=NS(page=lambda p: bytes(emu.PAGE)))
        self.assertEqual(check.missed_changes(side, env, [], set()), 6)
        self.assertEqual(check.missed_changes(side, env, [], set(changed)), 0)
