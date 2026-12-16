import hashlib
from pathlib import Path
import stat
import tempfile
import unittest
import warnings
import zipfile

from archive_check import ArchiveError, Limits, MANIFEST, validate_archive


def record(name, value):
    return hashlib.sha256(value).hexdigest().encode() + b"  " + name.encode() + b"\n"


class ArchiveTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.path = Path(temp.name) / "test.zip"

    def write(self, entries, manifest=None, mode=zipfile.ZIP_STORED):
        with warnings.catch_warnings(), zipfile.ZipFile(self.path, "w", mode) as archive:
            warnings.filterwarnings("ignore", "Duplicate name")
            for name, value in entries:
                archive.writestr(name, value)
            if manifest is not None:
                archive.writestr(MANIFEST, manifest)

    def test_digest_and_counts(self):
        name = "data/\u00df report.csv"
        value = bytes(range(256)) * 1024
        manifest = record(name, value) + record("empty", b"")
        self.write([("data/", b""), (name, value), ("empty", b"")],
                   manifest.replace(b"\n", b"\r\n"), zipfile.ZIP_DEFLATED)
        digest = hashlib.sha256(self.path.read_bytes()).hexdigest()
        result = validate_archive(self.path, expected_sha256=digest.upper())
        self.assertEqual(result, dict(sha256=digest, files=2, payload_bytes=len(value)))
        self.assertEqual(list(self.path.parent.iterdir()), [self.path])
        with self.assertRaisesRegex(ArchiveError, "archive SHA-256"):
            validate_archive(self.path, expected_sha256="0" * 64)

    def test_manifest(self):
        line = record("a", b"1")
        for manifest in (None, b"", b"\xff", line + line, line + b"\n",
                         line.replace(b"  ", b" "), record("a", b"2"),
                         line + record("unknown", b""), line + record(MANIFEST, b"")):
            with self.subTest(manifest=manifest):
                self.write([("a", b"1")], manifest)
                with self.assertRaises(ArchiveError):
                    validate_archive(self.path)
        self.write([("a", b"1"), ("b", b"")], line)
        with self.assertRaisesRegex(ArchiveError, "missing payload"):
            validate_archive(self.path)

    def test_unsafe(self):
        for name in ("../escape", "/root", "dir//x", "dir/./x", "dir/../x", "a\\x",
                     "C:/file", "a:b", "a.", "a ", "aux.txt", "foo/COM\u00b9.log",
                     "dir/lpt2", "NUL .txt", "foo\nbar", "a" * 256, "a/\u202eb"):
            with self.subTest(name=name):
                # The Windows ZIP writer converts backslashes to slashes.
                self.write([(name.replace("\\", "/"), b"")], record(name, b""))
                if "\\" in name:
                    self.path.write_bytes(self.path.read_bytes().replace(b"a/x", b"a\\x"))
                with self.assertRaisesRegex(ArchiveError, "unsafe"):
                    validate_archive(self.path)

    def test_entry_collision(self):
        for other in ("first", "FIRST", "first/", "FiRsT/nested/file", MANIFEST):
            with self.subTest(other=other):
                self.write([("first", b""), (other, b"")], record("first", b""))
                with self.assertRaisesRegex(ArchiveError, "duplicate|directory"):
                    validate_archive(self.path)

    def test_symlink(self):
        link = zipfile.ZipInfo("link")
        link.create_system = 3
        link.external_attr = (stat.S_IFLNK | 0o777) << 16
        self.write([(link, b"dest")], record("link", b"dest"))
        with self.assertRaisesRegex(ArchiveError, "unsupported"):
            validate_archive(self.path)

    def test_corruption(self):
        self.write([("file", b"payload")], record("file", b"payload"))
        raw = self.path.read_bytes()
        for bad in (raw[:-12], b"not a zip", raw.replace(b"payload", b"changed"),
                    raw.replace(b"file", b"fi\x00e")):
            self.path.write_bytes(bad)
            with self.assertRaises(ArchiveError):
                validate_archive(self.path)

    def test_limits(self):
        payload = b"0" * 2048
        self.write([("file", payload)], record("file", payload), zipfile.ZIP_DEFLATED)
        for limit in (Limits(archive_bytes=12), Limits(members=1), Limits(member_bytes=1024),
                      Limits(total_bytes=2048), Limits(manifest_bytes=20), Limits(expansion_ratio=2)):
            with self.subTest(limits=limit), self.assertRaises(ArchiveError):
                validate_archive(self.path, limits=limit)


if __name__ == "__main__":
    unittest.main()
