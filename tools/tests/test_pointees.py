"""Synthetic tests for nested initializer dependencies."""
import csv
import hashlib
from pathlib import Path
import sqlite3
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tlou_re.initializers import pointees


class Pointees(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.db = sqlite3.connect(":memory:")
        self.addCleanup(self.db.close)
        self.db.executescript("""
            CREATE TABLE strings(text);
            CREATE TABLE relptrs(addr,target,target_region);
            INSERT INTO relptrs VALUES (16,45,'relro'), (24,46,'relro'), (20,47,'text');
        """)

    def test_select_tables(self):
        manifest = {"a": (16, 8, 1, "", ""), "b": (24, 8, 1, "", "")}
        self.assertEqual(pointees.table_targets(self.db, {"a"}, manifest), {"g_2d"})
        self.assertFalse(pointees.table_targets(self.db, set(), manifest))

    def test_source_reference(self):
        digest = lambda word: hashlib.sha256(word).hexdigest()
        manifest = self.root / "pointees.csv"
        refs = {"g_1100100": 0x1100100}
        with patch.object(pointees, "__file__", str(manifest.with_suffix(".py"))):
            with manifest.open("w", newline="") as stream:
                writer = csv.writer(stream)
                writer.writerow(("address", "seed_sha256", "variant", "size", "result_sha256"))
                writer.writerow(("0x1100100", digest(b"SyntheticName"), 1, 14,
                                 digest(b"syntheticname\0")))
            records = {}
            self.assertFalse(pointees.expand(self.db, refs, records, self.root))
            (self.root / "unit.cpp").write_bytes(b"int SyntheticName;\n")
            pointees.expand(self.db, refs, records, self.root)
            self.assertEqual(records["g_1100100"][2], b"syntheticname\0")
            manifest.write_bytes(manifest.read_bytes().replace(b",1,14,", b",2,14,"))
            with self.assertRaises(ValueError):
                pointees.expand(self.db, refs, {}, self.root)

    def test_linked_objects(self):
        rel = SimpleNamespace(type=1, addend=0, sym=0, offset=0)
        section = SimpleNamespace(name=".rodata.rebuilt", data=bytes(8))
        obj = SimpleNamespace(sections=[section], symbols=[SimpleNamespace(name="target")],
                              relocs={0: [rel]})
        records = {"a": (0, "data", bytes(8), {0: "target"})}
        locations = {"a": (0, 0)}
        pointees.verify_linked(obj, records, locations)
        for entries in ([], [rel, rel]):
            obj.relocs[0] = entries
            with self.assertRaises(ValueError):
                pointees.verify_linked(obj, records, locations)
        obj.relocs[0] = [rel]
        rel.addend = 1
        with self.assertRaises(ValueError):
            pointees.verify_linked(obj, records, locations)
        rel.addend = 0
        section.data = b"!" * 8
        with self.assertRaises(ValueError):
            pointees.verify_linked(obj, records, locations)


if __name__ == "__main__":
    unittest.main()
