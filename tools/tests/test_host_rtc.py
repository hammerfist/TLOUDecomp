"""Independent date vectors and deterministic Linux clock responses."""
from datetime import datetime, timedelta, timezone
from email.utils import format_datetime
from pathlib import Path
import random
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import test_runtime_parsing as probes


class RTC(unittest.TestCase):
    def test_isolated(self):
        epoch = datetime(1970, 1, 1, tzinfo=timezone.utc)
        limit = 253402300800000000
        values = [0, 999999, limit-1, 2147483648*1000000]
        for year in (1972, 2000, 2100, 2400, 9999):
            march = datetime(year, 3, 1, tzinfo=timezone.utc)
            tick = (march-epoch).days * 86400000000
            values.extend((tick-1, tick))
        rng = random.Random(7731)
        values.extend(rng.randrange(limit) for _ in range(128))
        clock = [None, (-1, 0), (253402300800, 0), (0, 1000000000),
                 (4294967296, 123456789)]

        def observe(cpu):
            from unicorn import UC_HOOK_INTR, UC_HOOK_INSN
            from unicorn.x86_const import (UC_X86_INS_SYSCALL, UC_X86_REG_RAX,
                                           UC_X86_REG_RDI, UC_X86_REG_RSI)

            def syscall(uc, _):
                self.assertEqual(uc.reg_read(UC_X86_REG_RAX), 228)
                self.assertEqual(uc.reg_read(UC_X86_REG_RDI), 0)
                stamp = clock.pop(0)
                if stamp:
                    uc.mem_write(uc.reg_read(UC_X86_REG_RSI), struct.pack("<qq", *stamp))
                uc.reg_write(UC_X86_REG_RAX, 0 if stamp else -5)

            def feed(uc, number, _):
                self.assertEqual(number, 0x7f)
                ptr = uc.reg_read(UC_X86_REG_RDI)
                if not values:
                    uc.mem_write(ptr+8, b"\0")
                    return
                tick = values.pop(0)
                dt = epoch + timedelta(microseconds=tick)
                utc = format_datetime(dt, usegmt=True)
                numeric = format_datetime(dt)
                uc.mem_write(ptr, struct.pack("<Q32s30s", tick, numeric.encode(), utc.encode()))

            cpu.hook_add(UC_HOOK_INTR, feed)
            cpu.hook_add(UC_HOOK_INSN, syscall, None, 1, 0, UC_X86_INS_SYSCALL)

        probes.Parsing.probe(self, ("memory", "strings"), None, "host_rtc.cpp", observe,
                             linux_units=("linux_rtc",))
        self.assertFalse(values)
        self.assertFalse(clock)


if __name__ == "__main__":
    unittest.main()
