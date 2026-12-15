"""Run without the analysis database, game executable or platform libraries."""
import csv
import hashlib
from pathlib import Path
import sqlite3
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tlou_re import build, link_audit, objdiff
from tlou_re.initializers import compounds, diagnostics, semantics


class Standalone(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)

    def test_compound(self):
        path = self.root / "recipe.csv"
        name = "g_1100100"
        refs = {name: 0x1100100}
        def digest(data):
            return hashlib.sha256(data).hexdigest()

        def write(recipe):
            with path.open("w", newline="") as stream:
                writer = csv.writer(stream)
                writer.writerow(("address", "recipe", "result_sha256"))
                writer.writerow(("0x1100100", recipe, digest(b"HIGH_Speed\0")))

        write("2" + digest(b"high") + " _ 3" + digest(b"speed"))
        records = {}
        self.assertFalse(compounds.expand({b"speed"}, refs, records, path))
        compounds.expand({b"speed", b"high"}, refs, records, path)
        self.assertEqual(records[name][2], b"HIGH_Speed\0")
        write("2" + digest(b"high") + " _ 1" + digest(b"speed"))
        with self.assertRaises(ValueError):
            compounds.expand({b"speed", b"high"}, refs, {}, path)

    def test_errno(self):
        db = sqlite3.connect(":memory:")
        self.addCleanup(db.close)
        db.executescript("""
            CREATE TABLE relptrs(addr,target);
            INSERT INTO relptrs VALUES(0x14f51c0,0x1100100);
            INSERT INTO relptrs VALUES(0x14f55a0,0x1100200);
        """)
        records = {"g_14f51b0": None}
        refs = {"g_1100100": 0x1100100, "g_1100200": 0x1100200}
        diagnostics.expand(db, refs, records)
        self.assertEqual(records["g_1100100"][2], b"No such file or directory\0")
        self.assertNotIn("g_1100200", records)

    def test_semantics(self):
        self.assertEqual(semantics.alias(3, b"ModelInverseTransposeMatrix"), b"MODELIT")
        self.assertEqual(semantics.alias(0, b"ViewMatrix"), b"VIEW")
        self.assertEqual(semantics.alias(80, b"Color"), b"COLOR")

    def test_runtime_contract(self):
        cc = build.find_tool("clang++")
        if not cc:
            self.skipTest("requires clang++")
        flags = build.flags_for(build.clang_version(cc)[1])
        defined, required = set(), set()
        for path in link_audit.runtime_objects(cc, flags, self.root):
            obj = objdiff.ElfObject.load(str(path))
            names = set(link_audit.code_symbols(obj))
            self.assertFalse(names & defined)
            defined.update(names)
            required.update(link_audit.undefined(obj))
        self.assertEqual(required - defined, {"__error", "vprintf"})
        self.assertTrue({"memcpy", "strlen", "pow", "qsort", "__cxa_guard_release",
                         "lroundf", "strtol", "snprintf", "vsnprintf", "vsprintf",
                         "_FSin", "_Sin", "_FLog", "_Stoul", "_Stoull", "strcpy_s", "strcat_s",
                         "_Getptoupper", "_Getptolower"} <= defined)


if __name__ == "__main__":
    unittest.main()
