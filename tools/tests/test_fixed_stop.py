"""Synthetic tests of scratch lifecycle and single-instruction execution."""
from pathlib import Path
import sys
import unittest
from types import SimpleNamespace

sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from tlou_re import vex


class ScratchStop(unittest.TestCase):
    def setUp(self):
        try:
            import unicorn as u
            from unicorn import x86_const as x
        except ImportError:
            self.skipTest("requires Unicorn")
        self.clean()
        self.addCleanup(self.clean)
        self.side=SimpleNamespace(U=u,X=x,uc=u.Uc(u.UC_ARCH_X86,u.UC_MODE_64))
        self.side.uc.reg_write(x.UC_X86_REG_MXCSR,0x1f80)

    @staticmethod
    def clean():
        for key in ("uc","programs"):
            if hasattr(vex._local,key):
                delattr(vex._local,key)

    def test_last_slot(self):
        # Model a populated cache without generating thousands of instructions.
        scratch=self.side.U.Uc(self.side.U.UC_ARCH_X86,self.side.U.UC_MODE_64)
        scratch.mem_map(0x10000,0x10000)
        vex._local.uc=scratch
        vex._local.programs={i.to_bytes(2,"little"):0x10000+i*16 for i in range(4095)}
        code=b"\x66\x0f\xef\xc1"
        self.assertEqual(vex.evaluate(self.side,code,21,17),4)
        self.assertEqual(vex._local.programs[code],0x1fff0)
        self.assertIs(vex.evaluate(self.side,b"\x66\x0f\xdb\xc1",21,17),False)
        self.assertEqual(vex.evaluate(self.side,code,21,17),4)

    def test_reuse_and_flags(self):
        for i in range(256):
            value=(i+1)*0x101010101010101
            mxcsr=0x1f80|(i&31)
            self.side.uc.reg_write(self.side.X.UC_X86_REG_MXCSR,mxcsr)
            for code,expected in ((b"\x66\x0f\xef\xc1",value^i),(b"\x66\x0f\xdb\xc1",value&i)):
                result=vex.evaluate(self.side,code,value,i)
                self.assertIsNot(result,False)
                self.assertEqual(result,expected)
                self.assertEqual(self.side.uc.reg_read(self.side.X.UC_X86_REG_MXCSR),mxcsr)
                self.assertEqual(vex._local.uc.reg_read(self.side.X.UC_X86_REG_RIP),
                                 vex._local.programs[code]+len(code))
        self.assertEqual(len(vex._local.programs),2)

    def test_isolated_programs(self):
        first=vex.evaluate(self.side,b"\x66\x0f\xef\xc1",123,77)
        self.clean()
        second=vex.evaluate(self.side,b"\x66\x0f\xdb\xc1",123,77)
        self.assertEqual(first,123^77)
        self.assertEqual(second,123&77)
        self.assertEqual(len(vex._local.programs),1)


if __name__=="__main__":
    unittest.main()
