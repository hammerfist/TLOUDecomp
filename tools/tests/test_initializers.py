"""Exercise all non-text recipes and synthetic pointer/error cases without a game file."""
import hashlib
from pathlib import Path
import sqlite3
import sys
from types import SimpleNamespace
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tlou_re import initializers as init


class Initializers(unittest.TestCase):
    def test_numeric_recipes(self):
        digest = hashlib.sha256()
        for name, (addr, size, _, recipe, fields) in init.manifest().items():
            if recipe in ("string", "sender"):
                continue
            data = init.body(None, addr, size, recipe, fields)
            self.assertEqual(len(data), size, name)
            digest.update(name.encode() + data)
        self.assertEqual(digest.hexdigest(),
                         "152524ff88db9f31277f1c4f65da022dcc7ffffa2259f5d6ac303d209459f970")

    def test_fields(self):
        self.assertEqual(init.scalars(6, "0:i8=-1 3:u24=2"), bytes([255, 0, 0, 2, 0, 0]))
        for fields in ("0:u32=0 2:i8=1", "3:u16=1"):
            with self.assertRaises(ValueError):
                init.scalars(4, fields)

    def test_pointer_plan(self):
        db = sqlite3.connect(":memory:")
        self.addCleanup(db.close)
        db.executescript("""
            CREATE TABLE meta(key, value);
            INSERT INTO meta VALUES ('elf_sha256','ok');
            CREATE TABLE relptrs(addr, target, target_region);
            CREATE TABLE strings(addr, text);
            INSERT INTO strings VALUES (1,'abc');
        """)
        self.assertEqual(init.body(db, 1, 5, "string", ""), b"abc\0\0")
        start = 0x1495180
        obj = SimpleNamespace(symbols=[])
        names = {"g_1495180"}
        for sha in ("wrong", "ok"):
            with self.assertRaises(ValueError):
                init.plan(db, names, {}, obj, sha)
        db.executemany("INSERT INTO relptrs VALUES (?, ?, 'rodata')",
                       [(start + i * 8, 0x1100000 + i) for i in range(5)])
        targets = {0x1100000: "known"}
        records, refs, exposed = init.plan(db, names, targets, obj, "ok")
        self.assertEqual(len(refs), 4)
        self.assertFalse(exposed)
        self.assertEqual(records["g_1495180"][3][0], "known")
        rels = [SimpleNamespace(type=8, offset=start+i*8, addend=0x1100000+i) for i in range(5)]
        image = SimpleNamespace(read=lambda addr, size: bytes(size), rela=lambda: rels)
        init.verify_image(image, records, targets)
        rels[0].addend += 1
        with self.assertRaises(ValueError):
            init.verify_image(image, records, targets)
        rels[0].addend -= 1
        image.read = lambda addr, size: bytes(size-1) + b"!"
        with self.assertRaises(ValueError):
            init.verify_image(image, records, targets)


if __name__ == "__main__":
    unittest.main()
