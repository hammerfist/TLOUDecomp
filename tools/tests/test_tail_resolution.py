"""Synthetic tests for a same-object tail reference. No game input."""
from types import SimpleNamespace as NS
from pathlib import Path
import sqlite3
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tlou_re import emu, objdiff as od


class Tail(unittest.TestCase):
    def setUp(self):
        self.con = sqlite3.connect(':memory:')
        self.addCleanup(self.con.close)
        self.con.execute('CREATE TABLE xrefs(src_func,src_addr,dst,kind)')
        self.con.execute("INSERT INTO xrefs VALUES (256,256,512,'tail')")
        self.caller = self.con, 256, 5
        self.wrapper = NS(shndx=1, value=0, size=5, index=1)
        self.target = NS(name='raw', shndx=2, size=1, bind=1, index=2)
        self.jump = NS(sym=2, type=od.R_PLT32, addend=-4, offset=1)
        self.mark = [(512, 'helper')]
        self.functions = [self.target]
        self.dm = {'raw': 'helper(int)'}
        self.obj = NS(sections=[None, NS(size=5, data=b'\xe9\0\0\0\0')], relocs={1: [self.jump]})

    def resolve(self):
        self.obj._plain_markers = emu.plain_marker_targets(
            self.mark, self.functions, self.dm, {'raw': 512})
        return emu.confirmed_tail_target(self.obj, self.wrapper, self.target, self.caller)

    def test_exact(self):
        self.assertEqual(self.resolve(), 512)

    def test_overload(self):
        self.functions.append(NS(name='other', shndx=3, size=1, bind=1, index=3))
        self.dm['other'] = 'helper(double)'
        self.assertIsNone(self.resolve())

    def test_duplicate_marker(self):
        self.mark.append((768, 'helper'))
        self.assertIsNone(self.resolve())

    def test_hidden_local(self):
        self.target.bind = 0
        self.assertIsNone(self.resolve())

    def test_multiple_edges(self):
        self.con.execute("INSERT INTO xrefs VALUES (256,256,513,'tail')")
        self.assertIsNone(self.resolve())

    def test_disagreeing_address(self):
        self.con.execute('UPDATE xrefs SET dst=513')
        self.assertIsNone(self.resolve())

    def test_call_not_jump(self):
        self.obj.sections[1].data = b'\xe8\0\0\0\0'
        self.assertIsNone(self.resolve())

    def test_nonzero_target_offset(self):
        self.jump.addend = 0
        self.assertIsNone(self.resolve())

    def test_extra_relocation(self):
        self.obj.relocs[1].append(self.jump)
        self.assertIsNone(self.resolve())

    def test_no_context(self):
        self.caller = None
        self.assertIsNone(self.resolve())
