"""Read-only survey selection and reporting, independent of the target ELF."""
import csv
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tlou_re import build, emu_scan


class Scan(unittest.TestCase):
    def test_markers(self):
        names = {"_ZN1XC1Ev": "X::X()", "_ZN1XC2Ev": "X::X()"}
        self.assertEqual(build.marker_map([(1, "X::X")], names), {"_ZN1XC2Ev": 1})
        self.assertEqual(build.marker_map([(1, "X::X"), (2, "sym=_ZN1XC2Ev")], names),
                         {"_ZN1XC1Ev": 1, "_ZN1XC2Ev": 2})
        self.assertEqual(build.marker_map([(2, "X::X"), (3, "X::X")], names), {"_ZN1XC2Ev": 2})

    def test_batches(self):
        rows = [(1, "src/a.cpp", 1), (2, "src/b.cpp", 2), (3, "src/a.cpp", 3)]
        batches = emu_scan.distribute(rows, 5)
        self.assertEqual(len(batches), 2)
        self.assertCountEqual([row for batch in batches for row in batch], rows)
        self.assertTrue(all(len({r[1] for r in batch}) == 1 for batch in batches))
        with self.assertRaises(ValueError):
            emu_scan.object_path(Path("objects"), "src/../other.cpp")
        self.assertEqual(emu_scan.object_path(Path("objects"), "src/one/test.cpp"),
                         Path("objects/one/test.o"))

    def test_merge(self):
        with tempfile.TemporaryDirectory() as tmp:
            directory = Path(tmp)
            parts = [directory / "first", directory / "second"]
            for i, p in enumerate(parts):
                with p.open("w", newline="") as fp:
                    w = csv.writer(fp)
                    w.writerow(emu_scan.FIELDS)
                    w.writerow([hex(2-i), "src/a.cpp", 1, "pass", 8, 8, 8, 1, "", 0, "a"*64, 0, 8, 1, 1, "", 0, 0, 0, 0, 0, 0])
            out = directory / "survey.csv"
            with self.assertRaises(ValueError):
                emu_scan.combine(parts[:1], out, {1, 2})
            with self.assertRaises(ValueError):
                emu_scan.combine(parts+parts, out, {1, 2})
            self.assertFalse(out.exists())
            self.assertEqual(emu_scan.combine(parts, out, {1, 2}), {"pass": 2})
            with out.open() as fp:
                self.assertEqual([r["address"] for r in csv.DictReader(fp)], ["0x1", "0x2"])
            with self.assertRaises(FileExistsError):
                emu_scan.combine(parts, out, {1, 2})


if __name__ == "__main__":
    unittest.main()
