"""Small synthetic measurements for matrix_check, no external fixtures."""

import contextlib
import io
import json
import tempfile
import unittest
import warnings
import zipfile
from pathlib import Path

from matrix_check import DEFAULT_SHARDS, MatrixError, Shard, check_matrix, main


class MatrixTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.inventory = "verification.csv"
        self.tables = {
            self.inventory: "address,inputs,combined\na,baseline,pass\nb,updated,partial\nc,baseline,synthetic\n"
        }
        for shard in DEFAULT_SHARDS:
            ids = ["b"] if shard.replacement or "supplement" in shard.name else ["a"]
            if "remaining" in shard.name:
                ids = []
            text = "address,compiler,offset,count,object_sha256\n"
            for item in ids:
                for compiler in ("23", "38"):
                    digest = ("f" if shard.replacement else item) * 64
                    text += f"{item},{compiler},{shard.offset},{shard.count},{digest}\n"
            self.tables[shard.name] = text

    def save(self):
        for name, text in self.tables.items():
            path = self.root / name
            path.parent.mkdir(exist_ok=True)
            path.write_bytes(text.encode())
        return self.root

    def archive(self, duplicate=False):
        path = self.root / "example.zip"
        with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED) as z:
            for name, text in self.tables.items():
                z.writestr(name, text)
            if duplicate:
                with warnings.catch_warnings():
                    warnings.simplefilter("ignore", UserWarning)
                    z.writestr(self.inventory, self.tables[self.inventory])
        return path

    def test_summarize_replacements_without_double_count(self):
        expected = dict(eligible=2, excluded=1, replacements=1, baseline_rows=8,
                        replacement_rows=4, effective_rows=8, compilers=["23", "38"],
                        windows=[[0, 8], [200, 64]])
        self.assertEqual(check_matrix(self.save()), expected)
        self.assertEqual(check_matrix(self.archive()), expected)
        with contextlib.redirect_stdout(io.StringIO()) as out:
            self.assertEqual(main([str(self.root), "--json"]), 0)
        self.assertEqual(json.loads(out.getvalue()), expected)

    def test_detect_hole_in_each_nonempty_shard(self):
        for shard in DEFAULT_SHARDS:
            name = shard.name
            text = self.tables[name]
            if text.count("\n") == 1:
                continue
            with self.subTest(name=name):
                self.tables[name] = text.rsplit("\n", 2)[0] + "\n"
                with self.assertRaisesRegex(MatrixError, "missing .* cells"):
                    check_matrix(self.save())
                self.tables[name] = text

    def test_no_fallback_to_original_for_missing_reruns(self):
        for shard in DEFAULT_SHARDS:
            if shard.replacement:
                self.tables[shard.name] = self.tables[shard.name].splitlines()[0] + "\n"
        with self.assertRaisesRegex(MatrixError, "missing replacement cells for b"):
            check_matrix(self.save())

    def test_duplicate_across_shards(self):
        self.tables["runs/remaining64.csv"] = self.tables["runs/window200.csv"]
        with self.assertRaisesRegex(MatrixError, "duplicate cell"):
            check_matrix(self.archive())

    def test_duplicate_hiding_hole(self):
        name = "runs/current8.csv"
        self.tables[name] = self.tables[name].replace(",38,", ",23,")
        with self.assertRaisesRegex(MatrixError, "duplicate cell"):
            check_matrix(self.save())

    def test_bad_inventory(self):
        original = self.tables[self.inventory]
        for extra, error in (("c,baseline,pass", "duplicate inventory"),
                             ("d,updated,synthetic", "excluded ID"),
                             ("d,old,pass", "invalid inputs"),
                             ("d,baseline,pass", "missing baseline"),
                             ("d,baseline,", "invalid identifier")):
            with self.subTest(extra=extra):
                self.tables[self.inventory] = original + extra + "\n"
                with self.assertRaisesRegex(MatrixError, error):
                    check_matrix(self.save())

    def test_bad_runs(self):
        name = "runs/current64.csv"
        original = self.tables[name]
        for before, after, error in (
                ("b,23", "a,23", "unexpected ID"),
                ("b,23", "c,23", "unexpected ID"),
                ("b,23", "nonexistent,23", "unexpected ID"),
                ("b,23", "b,32", "unexpected compiler"),
                ("200,64", "201,64", "expected window"),
                ("200,64", "200,8", "expected window"),
                ("f" * 64, "e" * 64, "inconsistent object"),
                ("f" * 64, "bad", "invalid object"),
                ("object_sha256", "compiler", "duplicate or empty"),
                ("offset", "start", "missing columns"),
                ("b,23", "b,23,", "expected 5 fields"),
                ("b,23", '"b,23', "cannot read")):
            with self.subTest(error=error, after=after):
                self.tables[name] = original.replace(before, after)
                with self.assertRaisesRegex(MatrixError, error):
                    check_matrix(self.save())

    def test_missing_and_duplicate_zip_members(self):
        with self.assertRaisesRegex(MatrixError, "exactly one"):
            check_matrix(self.archive(duplicate=True))
        del self.tables["runs/remaining64.csv"]
        with self.assertRaisesRegex(MatrixError, "exactly one"):
            check_matrix(self.archive())

    def test_other_experiment_with_no_updates_or_digest(self):
        self.tables = {
            "ids.csv": "\ufeffaddress,combined,inputs\n\"alpha,one\",pass,baseline\n",
            "test.csv": 'compiler,address,count,offset\r\nX,"alpha,one",5,40\r\n',
        }
        result = check_matrix(self.save(), inventory="ids.csv", compilers=["X"],
                              shards=[Shard("test.csv", 40, 5)], check_hash=False)
        self.assertEqual(result["effective_rows"], 1)
        self.assertEqual(result["replacements"], 0)

    def test_invalid_cli_returns_failure(self):
        with contextlib.redirect_stderr(io.StringIO()) as stderr:
            self.assertEqual(main([str(self.root)]), 1)
        self.assertIn("matrix check failed", stderr.getvalue())


if __name__ == "__main__":
    unittest.main()
