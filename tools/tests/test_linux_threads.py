"""Synthetic Linux x86-64 component tests. Never invoke live host syscalls."""
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import test_runtime_parsing as probes


class Threads(unittest.TestCase):
    def exercise(self, name, units):
        live = {}
        events = []
        next_page = [0x800000]
        clock = [0]

        def observe(cpu):
            from unicorn import UC_HOOK_INSN, UC_HOOK_INTR
            from unicorn.x86_const import (UC_X86_INS_SYSCALL, UC_X86_REG_FS_BASE,
                                           UC_X86_REG_RAX, UC_X86_REG_RDI, UC_X86_REG_RSI)

            def switch(uc, number, _):
                self.assertEqual(number, 0x7f)
                uc.reg_write(UC_X86_REG_FS_BASE, uc.reg_read(UC_X86_REG_FS_BASE) ^ 0x10000)
                events.append("switch")

            def syscall(uc, _):
                nr, first, second = map(uc.reg_read, (UC_X86_REG_RAX, UC_X86_REG_RDI, UC_X86_REG_RSI))
                events.append(nr)
                result = 0
                if nr == 9:
                    self.assertLessEqual(second, 4096)
                    result = next_page[0]
                    next_page[0] += 4096
                    uc.mem_map(result, 4096)
                    live[result] = second
                elif nr == 11:
                    self.assertEqual(live.pop(first), second)
                    uc.mem_unmap(first, 4096)
                elif nr == 24:
                    pass
                elif nr == 228:
                    import struct
                    self.assertEqual(first, 1)
                    uc.mem_write(second, struct.pack("<qq", 1, clock[0]))
                    clock[0] += 1000
                elif nr == 202:
                    self.assertIn(second, (128, 129))
                    if second == 128:
                        result = -110
                else:
                    self.fail(f"unexpected system call {nr}")
                uc.reg_write(UC_X86_REG_RAX, result)

            cpu.hook_add(UC_HOOK_INTR, switch)
            cpu.hook_add(UC_HOOK_INSN, syscall, None, 1, 0, UC_X86_INS_SYSCALL)

        probes.Parsing.probe(self, ("memory",), None, name + ".cpp", observe, linux_units=units)
        self.assertFalse(live)
        return events

    def test_mutex_and_condition(self):
        events = self.exercise("linux_sync", ("linux_threads", "linux_sync"))
        self.assertEqual(events.count(202), 2)
        self.assertEqual(events.count("switch"), 2)

    def test_events(self):
        events = self.exercise("linux_events", ("linux_threads", "linux_sync", "linux_events"))
        self.assertEqual(events.count(202), 1)

    def test_self(self):
        events = self.exercise("linux_threads", ("linux_threads",))
        self.assertEqual(events.count(24), 1)
        self.assertEqual(events.count("switch"), 2)


if __name__ == "__main__":
    unittest.main()
