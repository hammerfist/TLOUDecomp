"""Synthetic ET_REL cases. No reference executable is needed."""
from pathlib import Path
import sqlite3
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tlou_re import objdiff as od


class Image:
    def __init__(self, value):
        self.value = value

    def read(self, address, count):
        return self.value[:count] if address == 0x1000 else b""


def section(index, code):
    return od.Section(index, ".text", 1, 6, 0, len(code), 0, 0, 1, 0, code)


def branch(destination):
    return b"\xe8" + struct.pack("<i", destination - 0x1005)


class ByteBounds(unittest.TestCase):
    def compare(self, original, body, original_size=None, object_size=None, mode=None):
        obj = object.__new__(od.ElfObject)
        obj.sections = [None, section(1, body), section(2, b"\xc3"*16)]
        size = len(body) if object_size is None else object_size
        obj.symbols = [od.Sym(0, "", 0, 0, 0, 0), od.Sym(1, "caller", 2, 1, 0, size),
                       od.Sym(2, "first", 2, 2, 0, 8), od.Sym(3, "second", 2, 2, 8, 8),
                       od.Sym(4, ".text", 3, 2, 0, 0), od.Sym(5, "unresolved", 0, 0, 0, 0)]
        obj.relocs = {}
        if mode:
            index, addend = {"symbol": (3, -4), "section": (4, 4), "unknown": (5, -4)}[mode]
            obj.relocs[1] = [od.Rela(1, od.R_PC32, index, addend)]
        con = sqlite3.connect(":memory:")
        self.addCleanup(con.close)
        con.execute("create table functions(addr integer, size integer)")
        con.execute("insert into functions values(4096, ?)",
                    (len(original) if original_size is None else original_size,))
        checker = od.Comparer(obj, Image(original), od.Resolver(), con)
        checker.map_symbols({"caller": 0x1000, "first": 0x3000, "second": 0x4000})
        return checker.compare(obj.symbols[1], 0x1000).status

    def test_literal_and_masked_are_different(self):
        self.assertEqual(self.compare(b"\xc3", b"\xc3"), "MATCH")
        self.assertEqual(self.compare(b"\xc3", b"\x90"), "MISMATCH")
        code = branch(0x1005)
        self.assertNotEqual(code, branch(0x4000))
        self.assertEqual(self.compare(branch(0x4000), code, mode="symbol"), "MATCH")
        self.assertEqual(self.compare(branch(0x3000), code, mode="symbol"), "MISMATCH")
        self.assertEqual(self.compare(branch(0x4000), code, mode="unknown"), "MATCH*")

    def test_truncated_reference(self):
        self.assertEqual(self.compare(b"\xc3", b"\xc3", original_size=2), "MISMATCH")

    def test_oversized_symbol(self):
        self.assertEqual(self.compare(b"\xc3", b"\xc3", object_size=2), "MISMATCH")

    def test_no_empty_match(self):
        self.assertEqual(self.compare(b"", b""), "MISMATCH")

    def test_section_call_to_second_symbol(self):
        self.assertEqual(self.compare(branch(0x4000), branch(0x1005), mode="section"), "MATCH")

    def test_section_addend_cannot_assume_original_adjacency(self):
        self.assertEqual(self.compare(branch(0x3008), branch(0x1005), mode="section"), "MISMATCH")


if __name__ == "__main__":
    unittest.main()
