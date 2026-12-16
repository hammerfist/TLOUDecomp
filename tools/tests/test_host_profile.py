"""Host compilation contract, independent of the database or reference image."""
import os
from pathlib import Path
import sys
import tempfile
from types import SimpleNamespace
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tlou_re import build, link_audit, objdiff


class HostProfile(unittest.TestCase):
    def test_incompatible_options(self):
        with self.assertRaisesRegex(SystemExit, "requires the freestanding runtime"):
            link_audit.run(SimpleNamespace(linux_components=True, no_runtime=True, selftest=False))

    def test_host_exports(self):
        cc = os.environ.get("TLOU_TEST_CC") or build.find_tool("clang++")
        if not cc:
            self.skipTest("requires clang++")
        flags = build.flags_for(build.clang_version(cc)[1])
        original = flags[:]
        defined, required = set(), set()
        with tempfile.TemporaryDirectory() as tmp:
            objects = link_audit.host_objects(cc, flags, Path(tmp))
            self.assertEqual(flags, original)
            self.assertEqual([o.stem for o in objects], list(link_audit.HOST_UNITS))
            for path in objects:
                obj = objdiff.ElfObject.load(str(path))
                names = set(link_audit.code_symbols(obj))
                self.assertTrue(names, path.name)
                self.assertFalse(defined & names, path.name)
                defined.update(names)
                required.update(link_audit.undefined(obj))
            self.assertTrue({"__error", "vprintf", "sceRtcGetCurrentTick", "scePthreadMutexLock",
                             "scePthreadSelf", "scePthreadCondSignal", "sceKernelCreateSema",
                             "sceKernelWaitEqueue", "localtime", "fopen", "fwrite", "strerror"} <= defined)
            self.assertFalse({"sceRtcGetCurrentNetworkTick", "scePthreadCreate", "scePthreadJoin"} & defined)
            self.assertLessEqual(required - defined,
                                 {"strlen", "strcmp", "memcpy", "memset", "gmtime", "vsnprintf"})


if __name__ == "__main__":
    unittest.main()
