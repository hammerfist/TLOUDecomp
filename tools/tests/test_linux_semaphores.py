"""Two synthetic CPUs and deterministic monotonic time, no actual threads or image."""
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import test_runtime_parsing as probes


class SemaphoreProbe(unittest.TestCase):
    def test_wait_and_signal(self):
        times = [(100, 900000000), (101, 100000000), (101, 300000000),
                 (101, 400000000), (102, 399999001), (205, 501000000), None]
        waits, wakes = [], []
        sender = []

        def observe(cpu):
            from unicorn import Uc, UC_ARCH_X86, UC_MODE_64, UC_HOOK_INTR, UC_HOOK_INSN
            from unicorn.x86_const import (UC_X86_INS_SYSCALL, UC_X86_REG_RAX,
                                           UC_X86_REG_RDI, UC_X86_REG_RSI, UC_X86_REG_RDX,
                                           UC_X86_REG_R10, UC_X86_REG_R9, UC_X86_REG_RSP,
                                           UC_X86_REG_RIP)

            def register(uc, number, _):
                self.assertEqual(number, 0x7f)
                sender.extend([uc.reg_read(UC_X86_REG_RDI), uc.reg_read(UC_X86_REG_RSI)])

            def post(uc, word, fail=False):
                # Clone the paused waiter's component into a second machine and
                # execute the actual signal/delete entry points with a fresh stack.
                entry, handle = sender
                other = Uc(UC_ARCH_X86, UC_MODE_64)
                other.mem_map(0x100000, 0x500000)
                other.mem_write(0x200000, bytes(uc.mem_read(0x200000, 0x100000)))
                stack, stop = 0x5ffff8, 0x101000
                other.reg_write(UC_X86_REG_RSP, stack)
                other.mem_write(stack, struct.pack("<Q", stop))
                other.reg_write(UC_X86_REG_RDI, handle)
                other.reg_write(UC_X86_REG_RSI, 0x80020016 if fail else 0)

                def wake(machine, _):
                    regs = (UC_X86_REG_RAX, UC_X86_REG_RDI, UC_X86_REG_RSI, UC_X86_REG_RDX)
                    self.assertEqual(tuple(map(machine.reg_read, regs)), (202, word, 129, 0x7fffffff))
                    wakes.append(fail)
                    machine.reg_write(UC_X86_REG_RAX, -22 if fail else 1)

                other.hook_add(UC_HOOK_INSN, wake, None, 1, 0, UC_X86_INS_SYSCALL)
                other.emu_start(entry, stop, count=50000)
                self.assertEqual(other.reg_read(UC_X86_REG_RIP), stop)
                self.assertEqual(other.reg_read(UC_X86_REG_RAX), 0, "signaler failed at C++ line")
                # Only the count may have changed across the completed call.
                uc.mem_write(word, bytes(other.mem_read(word, 4)))

            def syscall(uc, _):
                nr, first, second = map(uc.reg_read, (UC_X86_REG_RAX, UC_X86_REG_RDI,
                                                        UC_X86_REG_RSI))
                if nr == 228:
                    self.assertEqual(first, 1)
                    stamp = times.pop(0)
                    if stamp:
                        uc.mem_write(second, struct.pack("<qq", *stamp))
                    rc = 0 if stamp else -22
                else:
                    self.assertEqual((nr, second, first % 4), (202, 137, 0))
                    self.assertEqual(uc.reg_read(UC_X86_REG_R9), 0xffffffff)
                    self.assertEqual(uc.reg_read(UC_X86_REG_RDX),
                                     struct.unpack("<i", uc.mem_read(first, 4))[0])
                    end = uc.reg_read(UC_X86_REG_R10)
                    n = len(waits)
                    waits.append(struct.unpack("<qq", uc.mem_read(end, 16)) if end else None)
                    if n in (2, 3):
                        post(uc, first)
                    if n == 5:
                        post(uc, first, fail=True)
                        post(uc, first)
                    rc = [-4, 0, -11, 0, -110, 0, -22][n]
                uc.reg_write(UC_X86_REG_RAX, rc)

            cpu.hook_add(UC_HOOK_INTR, register)
            cpu.hook_add(UC_HOOK_INSN, syscall, None, 1, 0, UC_X86_INS_SYSCALL)

        probes.Parsing.probe(self, (), None, "linux_semaphores.cpp", observe,
                             linux_units=("linux_semaphores",))
        self.assertEqual(times, [])
        self.assertEqual(waits, [(103, 400000000)] * 4 + [(205, 511000000), None, None])
        self.assertEqual(wakes, [False, False, True, False])


if __name__ == "__main__":
    unittest.main()
