"""Check source format coverage and run an isolated target-ABI parser test."""
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tlou_re import build


class Parsing(unittest.TestCase):
    def test_format_coverage(self):
        patterns = {
            "sscanf": (r'\bsscanf\s*\([^,;]+,\s*"([^"]*)"', r"%(?:%|i|d|x|s|f|lf|lld)"),
            "strftime": (r'\bstrftime\s*\([^,;]+,[^,;]+,\s*"([^"]*)"', r"%[%YmdHMSjw]"),
        }
        for path in Path(build.SRC).rglob("*.cpp"):
            text = path.read_text(encoding="utf8", errors="replace")
            for name, (pattern, allowed) in patterns.items():
                for match in re.finditer(r"\b" + name + r"\s*\(", text):
                    line = text[text.rfind("\n", 0, match.start())+1:match.start()]
                    if "//" in line or re.search(r"\b(?:size_t|int)\s+$", line):
                        continue
                    literal = re.compile(pattern).match(text, match.start())
                    self.assertIsNotNone(literal, f"review nonliteral format in {path}")
                    self.assertNotIn("%", re.sub(allowed, "", literal[1]), str(path))

    def test_target(self):
        self.probe(("scan", "integer", "memory", "strings", "calendar", "address"),
                   "shared/ndlib/text/parser.cpp", "runtime_parsing.cpp")

    def test_output(self):
        self.probe(("format", "print", "strings", "memory", "trig"),
                   "shared/corelib/system/platform/socket-ps4.cpp", "runtime_output.cpp")

    def test_memory_files(self):
        live = {}
        next_page = [0x800000]

        def observe(cpu):
            from unicorn import UC_HOOK_INSN
            from unicorn.x86_const import (UC_X86_INS_SYSCALL, UC_X86_REG_RAX,
                                           UC_X86_REG_RDI, UC_X86_REG_RSI)

            def syscall(uc, _):
                nr, first, size = map(uc.reg_read, (UC_X86_REG_RAX, UC_X86_REG_RDI, UC_X86_REG_RSI))
                if nr == 228:
                    self.assertEqual(first, 0)
                    uc.mem_write(size, struct.pack("<qq", 123456, 0))
                    result = 0
                elif nr == 9:
                    if size == 16 + 4 + 1777:
                        result = -12
                    else:
                        self.assertLessEqual(size, 4096)
                        result = next_page[0]
                        next_page[0] += 4096
                        uc.mem_map(result, 4096)
                        live[result] = size
                else:
                    self.assertEqual(nr, 11)
                    self.assertEqual(live.pop(first), size)
                    uc.mem_unmap(first, 4096)
                    result = 0
                uc.reg_write(UC_X86_REG_RAX, result)

            cpu.hook_add(UC_HOOK_INSN, syscall, None, 1, 0, UC_X86_INS_SYSCALL)

        self.probe(("memory", "print", "strings", "format", "../memory_files"),
                   None, "memory_files.cpp", observe)
        self.assertFalse(live)

    def test_linux_exit(self):
        allocations, released, exits, waits = [], [], [], []

        def observe(cpu):
            from unicorn import UC_HOOK_INSN
            from unicorn.x86_const import (UC_X86_INS_SYSCALL, UC_X86_REG_RAX,
                                          UC_X86_REG_RDI, UC_X86_REG_FS_BASE)

            def syscall(uc, _):
                nr = uc.reg_read(UC_X86_REG_RAX)
                first = uc.reg_read(UC_X86_REG_RDI)
                result = 0
                if nr == 35:
                    waits.append(struct.unpack("<qq", uc.mem_read(first, 16)))
                    base = uc.reg_read(UC_X86_REG_FS_BASE)
                    uc.reg_write(UC_X86_REG_FS_BASE, base ^ 0x10000)
                elif nr == 9:
                    result = 0x700000 + 4096*len(allocations) if allocations else -12
                    allocations.append(result)
                    if result > 0:
                        uc.mem_map(result, 4096)
                elif nr == 11:
                    released.append(first)
                    uc.mem_unmap(first, 4096)
                else:
                    self.assertEqual(nr, 231)
                    exits.append(first)
                    uc.emu_stop()
                uc.reg_write(UC_X86_REG_RAX, result)

            cpu.hook_add(UC_HOOK_INSN, syscall, None, 1, 0, UC_X86_INS_SYSCALL)

        self.probe((), None, "host_exit.cpp", observe, expect_exit=True)
        self.assertEqual(exits, [37])
        self.assertEqual(waits, [(0, 100000), (0, 200000), (0, 300000)])
        self.assertEqual(allocations[0], -12)
        self.assertCountEqual(released, allocations[1:])

    def test_linux_services(self):
        times = [4294967300, -2, None]
        waits, allocations, released = [], [], []

        def observe(cpu):
            from unicorn import UC_HOOK_INSN
            from unicorn.x86_const import (UC_X86_INS_SYSCALL, UC_X86_REG_RAX,
                                          UC_X86_REG_RDI, UC_X86_REG_RSI)

            def syscall(uc, _):
                nr, first, second = map(uc.reg_read, (UC_X86_REG_RAX, UC_X86_REG_RDI, UC_X86_REG_RSI))
                result = 0
                if nr == 228:
                    self.assertEqual(first, 0)
                    seconds = times.pop(0)
                    if seconds is None:
                        result = -22
                    else:
                        uc.mem_write(second, struct.pack("<qq", seconds, 12))
                elif nr == 35:
                    waits.append(struct.unpack("<qq", uc.mem_read(first, 16)))
                    result = 0 if len(waits) == 1 else -4
                elif nr == 9:
                    allocations.append(second)
                    if second == 39:
                        result = -12
                    else:
                        result = 0x700000 + len(allocations)*0x10000
                        uc.mem_map(result, (second+4095) & ~4095)
                else:
                    self.assertEqual(nr, 11)
                    released.append(second)
                    uc.mem_unmap(first, (second+4095) & ~4095)
                uc.reg_write(UC_X86_REG_RAX, result)

            cpu.hook_add(UC_HOOK_INSN, syscall, None, 1, 0, UC_X86_INS_SYSCALL)

        self.probe((), None, "host_services.cpp", observe)
        self.assertFalse(times)
        self.assertEqual(waits, [(0, 250000), (0, 1000)])
        self.assertEqual(allocations, [17, 4113, 39])
        self.assertEqual(released, [17, 4113])

    def test_linux_sleep(self):
        calls = []

        def observe(cpu):
            from unicorn import UC_HOOK_INSN
            from unicorn.x86_const import (UC_X86_INS_SYSCALL, UC_X86_REG_RAX,
                                          UC_X86_REG_RDI, UC_X86_REG_RSI)

            def syscall(uc, _):
                ptr = uc.reg_read(UC_X86_REG_RDI)
                calls.append((uc.reg_read(UC_X86_REG_RAX), uc.reg_read(UC_X86_REG_RSI),
                              *struct.unpack("<qq", uc.mem_read(ptr, 16))))
                uc.reg_write(UC_X86_REG_RAX, -4 if len(calls) == 6 else 0)

            cpu.hook_add(UC_HOOK_INSN, syscall, None, 1, 0, UC_X86_INS_SYSCALL)

        self.probe((), "shared/corelib/system/platform/thread-ps4.cpp", "host_sleep.cpp", observe)
        self.assertEqual(calls, [(35, 0, s, ns) for s, ns in
                                [(0, 0), (0, 1000), (1, 234000000),
                                 (5, 0), (4294, 967295000), (1, 0)]])

    def test_linux_output(self):
        output, allocations, released = bytearray(), [], []
        interrupted = []

        def observe(cpu):
            from unicorn import UC_HOOK_INSN
            from unicorn.x86_const import (UC_X86_INS_SYSCALL, UC_X86_REG_RAX,
                                          UC_X86_REG_RDI, UC_X86_REG_RSI, UC_X86_REG_RDX,
                                          UC_X86_REG_R10, UC_X86_REG_R8, UC_X86_REG_R9)
            base = 0x700000

            def syscall(uc, _):
                nr, first, second, third = map(uc.reg_read, (UC_X86_REG_RAX, UC_X86_REG_RDI,
                                                            UC_X86_REG_RSI, UC_X86_REG_RDX))
                if nr == 9:
                    self.assertEqual((first, third, uc.reg_read(UC_X86_REG_R10),
                                      uc.reg_read(UC_X86_REG_R8), uc.reg_read(UC_X86_REG_R9)),
                                     (0, 3, 0x22, (1 << 64)-1, 0))
                    allocations.append(second)
                    if second == 2050:
                        result = -12
                    else:
                        uc.mem_map(base, 4096)
                        result = base
                elif nr == 11:
                    self.assertEqual(first, base)
                    released.append(second)
                    uc.mem_unmap(base, 4096)
                    result = 0
                else:
                    self.assertEqual((nr, first), (1, 1))
                    if not interrupted:
                        interrupted.append(True)
                        result = -4
                    elif third == 2050:
                        result = -5
                    elif uc.mem_read(second, min(third, 4)) == b"stop":
                        result = 0
                    else:
                        result = min(117, third)
                        output.extend(uc.mem_read(second, result))
                uc.reg_write(UC_X86_REG_RAX, result)

            cpu.hook_add(UC_HOOK_INSN, syscall, None, 1, 0, UC_X86_INS_SYSCALL)

        self.probe(("memory", "print", "strings", "format"), None, "host_output.cpp", observe)
        self.assertEqual(output, b"27 \x00 0.5" + b" "*2046 + b"3" + b"0"*2047 + b"4line\n\n")
        self.assertEqual(allocations, [2049, 2050, 2051])
        self.assertEqual(released, [2049, 2051])

    def probe(self, units, project_source, fixture, observe=None, expect_exit=False, linux_units=()):
        try:
            from unicorn import Uc, UC_ARCH_X86, UC_MODE_64
            from unicorn.x86_const import UC_X86_REG_RSP, UC_X86_REG_RAX, UC_X86_REG_RIP
        except ImportError:
            self.skipTest("requires the project's optional Unicorn dependency")
        cc = os.environ.get("TLOU_TEST_CC") or build.find_tool("clang++")
        linker = build.find_tool("ld.lld")
        if not cc or not linker:
            self.skipTest("requires clang++ and ld.lld")
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        root = Path(tmp.name)
        runtime = Path(build.__file__).parent / "runtime"
        inputs = [runtime / (n + ".cpp") for n in units]
        if project_source:
            inputs.append(Path(build.SRC) / project_source)
        inputs.append(Path(__file__).with_name(fixture))
        # Unicorn does not implement all the target's AVX encodings.
        flags = build.flags_for(build.clang_version(cc)[1]) + ["-mno-avx"]
        objects = []
        for src in inputs:
            obj = root / (str(len(objects)) + "-" + src.stem + ".o")
            ok, err = build.compile_one(cc, str(src), str(obj), flags)
            self.assertTrue(ok, err)
            objects.append(str(obj))
        for name in (("linux_host",) if observe else ()) + linux_units:
            host = root / (name + ".o")
            subprocess.run([cc, "-target", "x86_64-unknown-linux-gnu", "-O2", "-std=c++11", "-ffreestanding", "-fno-exceptions", "-ffunction-sections",
                            "-c", str(runtime.parent / (name + ".cpp")), "-o", str(host)], check=True)
            objects.append(str(host))
        path = root / "probe.elf"
        subprocess.run([linker, "--gc-sections", "-e", "probe", "-Ttext=0x200000", *objects, "-o", str(path)],
                       check=True)
        data = path.read_bytes()
        entry, ph = struct.unpack_from("<QQ", data, 24)
        count, = struct.unpack_from("<H", data, 56)
        cpu = Uc(UC_ARCH_X86, UC_MODE_64)
        cpu.mem_map(0x100000, 0x500000)
        for i in range(count):
            kind, _, offset, va, _, size, _, _ = struct.unpack_from("<IIQQQQQQ", data, ph+56*i)
            if kind == 1 and size:
                cpu.mem_write(va, data[offset:offset+size])
        stack, stop = 0x5ffff8, 0x101000
        cpu.reg_write(UC_X86_REG_RSP, stack)
        cpu.mem_write(stack, struct.pack("<Q", stop))
        if observe:
            from unicorn.x86_const import UC_X86_REG_FS_BASE
            # Variant II TLS. FS:0 points to the thread control block.
            for base in (0x580000, 0x590000):
                cpu.mem_write(base, struct.pack("<Q", base))
            cpu.reg_write(UC_X86_REG_FS_BASE, 0x580000)
            observe(cpu)
        cpu.emu_start(entry, stop, count=5000000)
        if expect_exit:
            self.assertNotEqual(cpu.reg_read(UC_X86_REG_RIP), stop,
                                f"unexpected return at C++ line {cpu.reg_read(UC_X86_REG_RAX)}")
            return
        self.assertEqual(cpu.reg_read(UC_X86_REG_RIP), stop)
        self.assertEqual(cpu.reg_read(UC_X86_REG_RAX), 0, "return value is the failing C++ line")


if __name__ == "__main__":
    unittest.main()
