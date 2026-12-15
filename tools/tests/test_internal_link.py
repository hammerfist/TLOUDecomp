"""Exercise the internal link on synthetic x86-64 ELF objects without game data."""
import csv
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tlou_re import build, link_audit, objdiff


class InternalLink(unittest.TestCase):
    def setUp(self):
        self.cc = build.find_tool("clang++")
        self.ld = build.find_tool("ld.lld")
        if not self.cc or not self.ld:
            self.skipTest("requires clang++ and ld.lld")
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.out = Path(tmp.name)
        self.table = self.out / "internal_symbols.csv"
        self.header = "reference,implementation,address\n"
        self.row = "caller_name,body,0x1000\n"
        self.table.write_text(self.header + self.row, encoding="utf8")

    def test_manifest(self):
        with Path(link_audit.__file__).with_name(self.table.name).open(encoding="utf8") as src:
            rows = list(csv.DictReader(src))
        refs = {r["reference"] for r in rows}
        targets = {r["implementation"] for r in rows}
        self.assertEqual(len(refs), len(rows))
        self.assertFalse(refs & targets)
        self.assertTrue(all(int(r["address"], 16) > 0 for r in rows))

    def test_fail_closed(self):
        with self.assertRaises(ValueError):
            link_audit.internal_bindings({"caller_name"}, set(), self.table)
        self.table.write_text(self.header + self.row * 2, encoding="utf8")
        with self.assertRaises(ValueError):
            link_audit.internal_bindings({"caller_name"}, {"body"}, self.table)

    def test_real_relocation(self):
        objects = []
        for i, source in enumerate([
                'extern "C" int caller_name(int); extern "C" int _start(){return caller_name(5);}',
                'extern "C" int body(int n){return n + 4;}']):
            path = self.out / f"unit{i}.cpp"
            path.write_text(source, encoding="utf8")
            obj = path.with_suffix(".o")
            subprocess.run([self.cc, "-target", "x86_64-unknown-freebsd", "-ffreestanding",
                            "-c", str(path), "-o", str(obj)], check=True)
            objects.append(obj)
        with patch.object(link_audit, "__file__", str(self.out / "link_audit.py")):
            self.assertEqual(link_audit.audit(objects, self.out, self.ld), 0)
        obj = objdiff.ElfObject.load(str(self.out / "combined.o"))
        locations = link_audit.code_symbols(obj)
        self.assertEqual(locations["body"], locations["caller_name"])
        self.assertNotEqual(locations["body"], locations["_start"])


if __name__ == "__main__":
    unittest.main()
