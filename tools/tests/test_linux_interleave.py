"""Deterministically schedule isolated Linux adapter calls. No live system calls."""
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import test_runtime_parsing as probes


class Interleave(unittest.TestCase):
    def test_waiters(self):
        try:
            from unicorn import UC_HOOK_INSN, UC_HOOK_INTR
            from unicorn.x86_const import (UC_X86_INS_SYSCALL, UC_X86_REG_FS_BASE as FS,
                                           UC_X86_REG_RIP as IP, UC_X86_REG_RSP as SP,
                                           UC_X86_REG_RAX as AX, UC_X86_REG_RDI as DI,
                                           UC_X86_REG_RSI as SI, UC_X86_REG_RDX as DX,
                                           UC_X86_REG_R10 as R10)
        except ImportError:
            self.skipTest("requires Unicorn")

        busy, denied, timeout = 0x80020010, 0x80020001, 0x8002003c
        stop = 0x101000
        tls = [0x580000, 0x590000, 0x5a0000]
        stacks = [0x4ffff8, 0x50fff8, 0x51fff8]
        live, saved, sleeping = {}, {}, {}
        intervals, wakes, entries, missed = [], [], [], []
        page = 0x800000
        clock = 1999990000  # exercise nanosecond carry and borrow
        running = cpu = None
        pause_clock = set()

        def syscall(uc, _):
            nonlocal page
            nr, first, second, third, fourth = map(uc.reg_read, (AX, DI, SI, DX, R10))
            result = 0
            if nr == 9:
                self.assertLessEqual(second, 4096)
                result = page
                uc.mem_map(page, 4096)
                live[page] = second
                page += 4096
            elif nr == 11:
                self.assertEqual(live.pop(first), second)
                uc.mem_unmap(first, 4096)
            elif nr == 228:
                self.assertEqual(first, 1)
                uc.mem_write(second, struct.pack("<qq", *divmod(clock, 1000000000)))
                if running in pause_clock:
                    uc.emu_stop()
            elif nr == 202:
                self.assertEqual(first % 4, 0)
                if second == 128:
                    self.assertEqual(third, 0)
                    self.assertTrue(stacks[running] - 65536 < first < stacks[running])
                    self.assertEqual(bytes(uc.mem_read(first, 4)), bytes(4))
                    self.assertNotIn(first, sleeping.values())
                    sleeping[running] = first
                    duration = struct.unpack("<qq", uc.mem_read(fourth, 16)) if fourth else None
                    intervals.append(duration)
                    uc.emu_stop()
                else:
                    self.assertEqual((second, third), (129, 1))
                    self.assertEqual(bytes(uc.mem_read(first, 4)), struct.pack("<I", 1))
                    owners = [t for t, word in sleeping.items() if word == first]
                    self.assertLessEqual(len(owners), 1)
                    result = len(owners)
                    if owners:
                        wakes.append(owners[0])
                        del sleeping[owners[0]]
                    else:
                        missed.append(first)
            else:
                self.fail(f"unexpected system call {nr}")
            uc.reg_write(AX, result)

        def observe(uc):
            nonlocal cpu
            cpu = uc

            def interrupt(uc, number, _):
                self.assertEqual(number, 0x7f)
                entries.append(uc.reg_read(AX))
                uc.emu_stop()

            uc.hook_add(UC_HOOK_INTR, interrupt)
            uc.hook_add(UC_HOOK_INSN, syscall, None, 1, 0, UC_X86_INS_SYSCALL)

        probes.Parsing.probe(self, ("memory",), None, "linux_interleave.cpp", observe,
                             expect_exit=True, linux_units=("linux_threads", "linux_sync"))
        entry, = entries
        for t in range(3):
            cpu.mem_write(tls[t], struct.pack("<Q", tls[t]))
            cpu.reg_write(FS, tls[t])
            saved[t] = cpu.context_save()

        pending = set()

        def step(t, op=None, expect=0, status=0):
            """Start a call, or resume a suspended futex with an injected result."""
            nonlocal running
            running = t
            cpu.context_restore(saved[t])
            self.assertEqual(cpu.reg_read(FS), tls[t])
            if op is not None:
                self.assertNotIn(t, pending)
                cpu.reg_write(SP, stacks[t])
                cpu.mem_write(stacks[t], struct.pack("<Q", stop))
                cpu.reg_write(DI, ord(op))
                cpu.reg_write(SI, t)
                pc = entry
            else:
                pending.remove(t)
                if status and t in sleeping:
                    sleeping.pop(t)
                self.assertNotIn(t, sleeping)
                cpu.reg_write(AX, status)
                pc = cpu.reg_read(IP)
            cpu.emu_start(pc, stop, count=100000)
            saved[t] = cpu.context_save()
            if expect is None:
                if t in pause_clock:
                    pause_clock.remove(t)
                else:
                    self.assertIn(t, sleeping)
                self.assertNotEqual(cpu.reg_read(IP), stop)
                pending.add(t)
            else:
                self.assertNotIn(t, sleeping)
                self.assertEqual(cpu.reg_read(IP), stop, "stalled in adapter")
                self.assertEqual(cpu.reg_read(AX) & 0xffffffff, expect, (t, op))
                self.assertEqual(cpu.reg_read(SP), stacks[t] + 8)

        step(0, 'M')
        step(0, 'C')
        step(0, 'L')
        step(1, 'A', busy)
        step(2, 'U', denied)
        step(1, 'T', None)
        clock += 25000
        step(1, expect=None, status=-4)  # EINTR must not extend the deadline
        clock += 20000
        step(1, expect=None, status=-11)
        self.assertEqual(intervals, [(0, 100000), (0, 75000), (0, 55000)])
        step(2, 'L', None)
        clock += 55000
        step(1, expect=timeout, status=-110)
        step(0, 'U')
        self.assertEqual(wakes, [2])  # expired head unlinked
        step(0, 'm', busy)
        step(2)
        step(2, 'U')

        # One signal wakes exactly one waiter. It cannot return before reacquiring.
        step(0, 'L')
        step(0, 'W', None)
        step(1, 'L')
        step(1, 'W', None)
        step(2, 'c', busy)
        step(2, 'm', busy)
        step(2, 'L')
        step(2, 'S')
        self.assertEqual(wakes, [2, 0])
        step(0, expect=None)
        step(2, 'U')
        step(0)
        step(0, 'U')
        step(2, 'S')
        step(1)
        step(1, 'U')

        # Reverse the wake order after broadcast. Both contend for the same mutex.
        step(0, 'L')
        step(0, 'W', None)
        step(1, 'L')
        step(1, 'W', None)
        step(2, 'L')
        step(2, 'B')
        self.assertEqual(wakes[-2:], [0, 1])
        step(1, expect=None)
        step(0, expect=None)
        step(2, 'U')
        step(1)
        step(1, 'U')
        step(0)
        step(0, 'U')

        # A timed wait must reacquire even when the condition expired.
        step(0, 'L')
        step(0, 'D', None)
        step(1, 'L')
        clock += 100000
        step(0, expect=None, status=-110)
        self.assertIsNone(intervals[-1])
        step(1, 'U')
        step(0, expect=timeout)
        step(1, 'A', busy)
        step(0, 'U')

        # Model preemption between leaving the gate and entering FUTEX_WAIT.
        # Signal observes an empty kernel queue but sets the private word.
        step(0, 'L')
        step(0, 'W', None)
        word = sleeping.pop(0)
        step(1, 'S')
        self.assertEqual(missed, [word])
        step(0, status=-11)  # kernel comparison returned EAGAIN
        step(2, 'A', busy)
        step(0, 'U')

        # A newly arriving thread may acquire before the scheduled waiter.
        step(0, 'L')
        step(1, 'L', None)
        step(0, 'U')
        step(2, 'A')
        step(1, expect=None)
        step(2, 'U')
        step(1)
        step(1, 'U')
        # Destruction while a timed operation is still reading the clock.
        # Storage for the handle itself remains live in the fixture.
        invalid = 0x80020016
        step(0, 'L')
        pause_clock.add(0)
        step(0, 'D', None)
        step(2, 'c')
        step(0, expect=invalid)
        step(0, 'U')
        pause_clock.add(1)
        step(1, 'T', None)
        step(2, 'm')
        step(1, expect=invalid)
        self.assertFalse(live or pending or sleeping)


if __name__ == "__main__":
    unittest.main()
