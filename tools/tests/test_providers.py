"""Synthetic external-provider tests, without the original image or SDK."""
from pathlib import Path
import sqlite3
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tlou_re import build, data_layout, link_audit, nids, objdiff, providers


class Providers(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.out = Path(tmp.name)
        self.ld = build.find_tool("ld.lld")
        if not self.ld or not build.find_tool("clang++") or not build.find_tool("llvm-objcopy"):
            self.skipTest("requires clang++, llvm-objcopy and ld.lld")

    def link(self, label, args):
        result = subprocess.run([self.ld, *args], cwd=self.out, text=True, capture_output=True)
        return result.returncode, result.stderr

    def test_metadata(self):
        self.assertTrue(providers.manifest())
        db = sqlite3.connect(":memory:")
        self.addCleanup(db.close)
        db.executescript("""
            CREATE TABLE functions(addr, kind, thunk_target, size);
            CREATE TABLE imports(plt_addr, nid);
            CREATE TABLE nid_names(name, nid);
            CREATE TABLE meta(key, value);
            INSERT INTO functions VALUES (10, 'thunk', 15, 5);
            INSERT INTO meta VALUES ('elf_sha256','ok');
        """)
        db.execute("INSERT INTO imports VALUES(15,?)", (nids.nid("service"),))
        db.execute("INSERT INTO nid_names VALUES('service',?)", (nids.nid("service"),))
        plan = {"entry": (10, "example", "thunk", "service")}
        providers.validate(db, plan, "ok")
        with self.assertRaises(ValueError):
            providers.validate(db, plan, "other")
        db.execute("UPDATE functions SET thunk_target=16")
        with self.assertRaises(ValueError):
            providers.validate(db, plan, "ok")

    def test_object_and_alias(self):
        data_layout.assemble(".text\n.globl _start\n_start:\ncall alias\ncall service\n",
                             self.out / "combined.o")
        plan = {"alias": (10, "example", "thunk", "service")}
        src = providers.normalize(self.out, plan)
        provider = self.out / "engine.o"
        data_layout.assemble(".text\n.globl service\n.type service,@function\n"
                             "service:\nlea 1(%rdi), %eax\nret\n.size service,.-service\n", provider)
        result, supplied = providers.link_objects(self.out, self.link, src, [provider],
                                                  {"service"}, link_audit.code_symbols)
        self.assertEqual(supplied, {"service"})
        self.assertFalse(link_audit.undefined(objdiff.ElfObject.load(str(self.out / result))))
        self.assertEqual(self.link("strict", ["--no-undefined", result, "-o", "test.elf"])[0], 0)
        for paths in ([provider, provider], [self.out / "combined.o"]):
            with self.assertRaises(ValueError):
                providers.link_objects(self.out, self.link, src, paths, {"service"}, link_audit.code_symbols)
        data_layout.assemble(".data\n.quad alias\n", self.out / "combined.o")
        with self.assertRaises(ValueError):
            providers.normalize(self.out, plan)

    def test_readback(self):
        data_layout.assemble(".text\n.globl _start\n_start:\ncall service\n"
                             ".data\n.quad service\n", self.out / "combined.o")
        result = self.link("probe", ["--emit-relocs", "--defsym=service=0x789000", "combined.o",
                                     "-o", "probe.elf"])
        self.assertEqual(result[0], 0, result[1])
        path = self.out / "probe.elf"
        expected = {"service": 0x789000}
        self.assertEqual(providers.verify(path, expected, expected), 2)
        for bad in ({"service": 1}, {"missing": 1}):
            with self.assertRaises(ValueError):
                providers.verify(path, bad, bad)
        data = bytearray(path.read_bytes())
        pos = data.index((0x789000).to_bytes(8, "little"))
        data[pos] ^= 1
        path.write_bytes(data)
        with self.assertRaises(ValueError):
            providers.verify(path, expected, expected)


if __name__ == "__main__":
    unittest.main()
