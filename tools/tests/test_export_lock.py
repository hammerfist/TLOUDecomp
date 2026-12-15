"""An exporter must own the OS lock and stamp completed exports only."""
import errno
from pathlib import Path
import sqlite3
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tlou_re import db


class LockTests(unittest.TestCase):
    def test_timeout(self):
        with tempfile.TemporaryDirectory() as root:
            lock = db._ExportLock(root, timeout=0)
            with patch.object(lock, "_lock", side_effect=OSError(errno.EACCES, "busy")):
                with self.assertRaises(TimeoutError), lock:
                    self.fail("entered an unlocked export")
            self.assertTrue(lock.fh.closed)
            with patch.object(lock, "_lock", side_effect=OSError(errno.EIO, "disk")):
                with self.assertRaises(OSError) as exc, lock:
                    self.fail("entered after an I/O failure")
                self.assertEqual(exc.exception.errno, errno.EIO)
            self.assertTrue(lock.fh.closed)

    def test_completion_stamp(self):
        con = sqlite3.connect(":memory:")
        self.addCleanup(con.close)
        con.execute("CREATE TABLE sample (value INTEGER)")
        con.execute("INSERT INTO sample VALUES (42)")
        with tempfile.TemporaryDirectory() as root, patch.object(db, "CURATED_TABLES", {"sample": ["value"]}):
            stamp = Path(root) / ".export.stamp"

            def fail_write(*args):
                self.assertFalse(stamp.exists())
                raise OSError("test failure")

            with patch.object(db, "write_atomic", side_effect=fail_write):
                with self.assertRaises(OSError):
                    db.export_curated(con, root)
            self.assertFalse(stamp.exists())
            db.export_curated(con, root)
            self.assertGreater(int(stamp.read_text()), 0)
            self.assertEqual((Path(root) / "sample.csv").read_bytes(), b"value\n42\n")


if __name__ == "__main__":
    unittest.main()
