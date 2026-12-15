"""Synthetic data layout checks. No game files needed."""
from pathlib import Path
import sqlite3
import sys
import tempfile
from types import SimpleNamespace
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tlou_re import data_layout as layout, link_audit, objdiff


class DataLayout(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.out = Path(tmp.name)

    def test_owner_offsets_and_overlap(self):
        label = {"g_1600003": 0x1600003}
        obj = SimpleNamespace(symbols=[SimpleNamespace(name="g_1600000", size=4,
                                                       bind=1, type=1, shndx=3)])
        self.assertEqual(layout.owners(obj, label), {"g_1600003": ("g_1600000", 3)})
        obj.symbols *= 2
        with self.assertRaises(ValueError):
            layout.owners(obj, label)

    def test_zero_storage_and_alternate_names(self):
        names = {"g_1555e38", "g_01555e38", "g_1c220af", "g_1c220b0", "g_1518180"}
        labels, owners, _ = layout.storage(SimpleNamespace(symbols=[]), names, self.out)
        obj = objdiff.ElfObject.load(str(self.out / "storage.o"))
        locations = link_audit.symbol_locations(obj, 1)
        self.assertEqual(locations["g_1555e38"], locations["g_01555e38"])
        self.assertEqual(len(layout.verify_storage(obj, labels, owners, locations)), 3)

    def test_secondary_table_and_wrong_slot(self):
        records = [(0x1474100, [0, 0, "foo", -8, 0, "bar"], {"vt_1474100": 0, "g_1474110": 16})]
        layout.emit_tables(records, self.out / "vt.o")
        obj = objdiff.ElfObject.load(str(self.out / "vt.o"))
        locations = link_audit.symbol_locations(obj, 1)
        self.assertEqual(len(layout.verify_tables(obj, records, locations)), 2)
        records[0][1][-1] = "foo"
        with self.assertRaises(ValueError):
            layout.verify_tables(obj, records, locations)

    def test_initializer_and_truncation(self):
        db = sqlite3.connect(":memory:")
        self.addCleanup(db.close)
        db.executescript("""
            CREATE TABLE xrefs(dst);
            CREATE TABLE relptrs(target);
            CREATE TABLE strings(addr);
            CREATE TABLE data_imports(addr,nid);
            CREATE TABLE nid_names(name,nid);
            INSERT INTO xrefs VALUES (0x1518190);
        """)
        start = 0x1518180
        segment = SimpleNamespace(vaddr=start, filesz=layout.BSS_START-start, memsz=layout.BSS_END-start)
        rel = SimpleNamespace(offset=start, type=8, addend=0x1600000)
        image = SimpleNamespace(seg_for=lambda a: segment, rela=lambda: [rel],
                                read=lambda a, size: bytes(range(size)))
        args = (image, db, {"g_1518180"}, self.out, {0x1600000: "target"})
        rows, names = layout.initializers(*args)
        self.assertEqual(names, {"g_1518180"})
        self.assertEqual(rows[0][3:6], (16, 1, 1))
        image.read = lambda a, size: b""
        with self.assertRaises(ValueError):
            layout.initializers(*args)

    def test_wrong_database(self):
        db = sqlite3.connect(":memory:")
        self.addCleanup(db.close)
        db.execute("CREATE TABLE meta(key, value)")
        addr = next(iter(layout.shapes()))
        with self.assertRaisesRegex(ValueError, "wrong database"):
            layout.table_plan({f"vt_{addr:x}"}, set(), db, "bad", {})


if __name__ == "__main__":
    unittest.main()
