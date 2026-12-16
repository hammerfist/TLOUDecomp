"""Apply the optional diagnostic in memory and exercise actual Unicorn results."""
from types import SimpleNamespace as NS
from unittest.mock import patch
import unittest
from pathlib import Path
from importlib.util import find_spec
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tlou_re import emu as m
try:
    import unicorn
except ImportError:
    unicorn = None


def exercise(left,right,kind=('bool',)):
    h=object.__new__(m.Harness)
    h.seeds=8
    h.seed_offset=0
    h.abi=NS(analyze=lambda *args:None)
    h.assert_funcs=set()
    h.names=None
    h.image=NS()
    h.globals_of=lambda *a:[]
    start=0x1000
    # Short synthetic leaf function. Only AL varies.
    emit=lambda x:bytes([0xb0,x,0xc3])
    h.screen=lambda *a:([],[(start,2),(start+2,1)])
    body=NS(code=[],unresolved=[],entry=m.OBJ_BASE,lo=m.OBJ_BASE,hi=m.OBJ_BASE+3,
            func_end=m.OBJ_BASE+3,blob=emit(right))
    real_side=m.Side
    def side(*args):
        s=real_side(*args)
        if s.is_orig:
            s.uc.mem_map(m.BASE+start,m.PAGE)
            s.uc.mem_write(m.BASE+start,emit(left))
        return s
    f=dict(addr=start,size=3,kind='func',signature='',source_file=None)
    plan=m.ParamPlan([],[],kind,'',0,0)
    with patch.multiple(m,load_object=lambda *args:body,startup_entry=lambda *args:False,
                        Side=side,make_plan=lambda *args:plan):
        r=m.Result(start,'test','')
        return h._test(f,r,True,True)

@unittest.skipUnless(unicorn and find_spec("capstone"), "requires Unicorn and Capstone")
class BooleanReturns(unittest.TestCase):
    def test_stricter_boolean_gate(self):
        for left,right in ((1,1),(255,255),(1,2),(3,1)):
            with self.subTest(left=left,right=right):
                result=exercise(left,right)
                self.assertTrue(m.fully_returned(result))
                self.assertEqual(result.invalid_bool_reference,8*int(left>1))
                self.assertEqual(result.invalid_bool_object,8*int(right>1))
                self.assertEqual(m.fully_returned_with_bool_check(result),max(left,right)<=1)

    def test_non_bool_and_truth_difference(self):
        result=exercise(2,2,('int',8))
        self.assertTrue(m.fully_returned_with_bool_check(result))
        result=exercise(1,2,('int',8))
        self.assertEqual(result.verdict,'fail')
        self.assertEqual(result.invalid_bool_object,0)
        result=exercise(0,2)
        self.assertEqual(result.verdict,'fail')
        self.assertEqual(result.invalid_bool_object,1)
        self.assertEqual(result.first_difference,0)

if __name__=='__main__':
    unittest.main()
