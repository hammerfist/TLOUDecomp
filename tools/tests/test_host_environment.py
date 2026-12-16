"""Host policy tests with synthetic ELF TLS and no external image."""
import json
from pathlib import Path
import re
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import test_runtime_parsing as probes
from tlou_re.initializers.diagnostics import DIAGNOSTICS


class HostEnvironment(unittest.TestCase):
    def test_vocabulary(self):
        path = Path(__file__).resolve().parents[1] / "tlou_re" / "host_environment.cpp"
        rows = re.findall(r"^    (.+?),  // (\d+)$", path.read_text(encoding="utf8"), re.M)
        self.assertEqual([int(index) for _, index in rows], list(range(134)))
        for text, index in rows:
            i = int(index)
            if i in (41, 58):
                self.assertEqual(text, "nullptr")
            elif 0 < i <= 125 and i != 116:
                self.assertEqual(json.loads(text), DIAGNOSTICS[i])

    def test_target(self):
        changes = []

        def observe(cpu):
            from unicorn import UC_HOOK_INTR
            from unicorn.x86_const import UC_X86_REG_FS_BASE

            def switch(uc, number, _):
                self.assertEqual(number, 0x7f)
                prior = uc.reg_read(UC_X86_REG_FS_BASE)
                changes.append(prior)
                uc.reg_write(UC_X86_REG_FS_BASE, prior ^ 0x10000)

            cpu.hook_add(UC_HOOK_INTR, switch)

        probes.Parsing.probe(self, ("calendar", "memory", "strings", "../host_environment"),
                             None, "host_environment.cpp", observe)
        self.assertEqual(changes, [0x580000, 0x590000])


if __name__ == "__main__":
    unittest.main()
