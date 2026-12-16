"""Read-only integrity check for ZIP test reports with a root SHA256SUMS.txt.

The manifest lists every payload file once as "<64 hex digits>  <UTF-8 path>".
Use an independently trusted archive digest to establish provenance. Passing
this check does not make the contents safe to execute, render or extract.
"""

import argparse
from dataclasses import dataclass
import hashlib
import io
import json
from pathlib import Path
import re
import stat
import struct
import unicodedata
import zipfile
import zlib


MANIFEST = "SHA256SUMS.txt"
MIB = 1024 * 1024
HEX = re.compile(r"[0-9a-fA-F]{64}")
DEVICE = re.compile(r"(?:con|prn|aux|nul|conin\$|conout\$|(?:com|lpt)[0-9])", re.I)


@dataclass(frozen=True)
class Limits:
    archive_bytes: int = 64 * MIB
    members: int = 4096
    member_bytes: int = 64 * MIB
    total_bytes: int = 256 * MIB
    manifest_bytes: int = MIB
    expansion_ratio: int = 200


class ArchiveError(ValueError):
    """Report archive is malformed or outside the supported profile."""


def _path_key(name):
    key = unicodedata.normalize("NFKC", name).casefold()
    if (len(name.encode("utf-8")) > 1024 or
            any(c in '\\:*?"<>|' or unicodedata.category(c).startswith("C") for c in key)):
        raise ArchiveError(f"unsafe path {name!r}")
    parts = key.split("/")
    for part in parts:
        if (not part or part.endswith((" ", ".")) or len(part.encode("utf-8")) > 255
                or DEVICE.fullmatch(part.partition(".")[0].rstrip(" "))):
            raise ArchiveError(f"unsafe path {name!r}")
    return key


def _index(archive, limits):
    files = {}
    seen = set()
    regular = set()
    total = 0
    for entry in archive.infolist():
        name = entry.orig_filename
        directory = entry.is_dir()
        key = _path_key(name.removesuffix("/") if directory else name)
        if key in seen:
            raise ArchiveError(f"duplicate or aliased entry {name!r}")
        seen.add(key)
        kind = stat.S_IFMT(entry.external_attr >> 16)
        if (kind not in (0, stat.S_IFDIR if directory else stat.S_IFREG)
                or entry.external_attr & 0x400 or (entry.external_attr & 0x10 and not directory)
                or entry.flag_bits & 1
                or entry.compress_type not in (zipfile.ZIP_STORED, zipfile.ZIP_DEFLATED)):
            raise ArchiveError(f"unsupported member {name!r}")
        total += entry.file_size
        if (entry.file_size > limits.member_bytes or total > limits.total_bytes
                or entry.file_size > entry.compress_size * limits.expansion_ratio
                or (name == MANIFEST and entry.file_size > limits.manifest_bytes)):
            raise ArchiveError(f"size or expansion limit exceeded at {name!r}")
        if directory:
            if entry.file_size:
                raise ArchiveError(f"nonempty directory {name!r}")
            archive.read(entry)
        else:
            regular.add(key)
            files[name] = entry
    for key in seen:
        parent = key.rpartition("/")[0]
        while parent:
            if parent in regular:
                raise ArchiveError(f"file used as directory {parent!r}")
            parent = parent.rpartition("/")[0]
    if MANIFEST not in files or len(files) < 2:
        raise ArchiveError("missing root manifest or empty payload")
    return files


def _hashes(data, files):
    hashes = {}
    for number, line in enumerate(data.decode("utf-8").replace("\r\n", "\n").removesuffix("\n").split("\n"), 1):
        digest, _, name = line.partition("  ")
        if (not HEX.fullmatch(digest) or name not in files or name in hashes):
            raise ArchiveError(f"invalid, unknown or duplicate manifest entry on line {number}")
        hashes[name] = digest.lower()
    if hashes.keys() != files.keys():
        raise ArchiveError("manifest is missing payload entries")
    return hashes


def _check(data, limits):
    # Limit object allocation before ZipFile builds its index. Each central
    # directory entry contains one signature, even if the footer count lies.
    if data.count(b"PK\x01\x02") > limits.members:
        raise ArchiveError("too many archive entries")
    with zipfile.ZipFile(io.BytesIO(data)) as archive:
        files = _index(archive, limits)
        manifest = archive.read(files.pop(MANIFEST))
        hashes = _hashes(manifest, files)
        size = 0
        for name, entry in files.items():
            digest = hashlib.sha256()
            count = 0
            with archive.open(entry) as stream:
                while chunk := stream.read(128 * 1024):
                    count += len(chunk)
                    digest.update(chunk)
            if count != entry.file_size or digest.hexdigest() != hashes[name]:
                raise ArchiveError(f"size or SHA-256 mismatch for {name!r}")
            size += count
        return len(files), size


def validate_archive(path, *, expected_sha256=None, limits=Limits()):
    """Verify one bounded snapshot. Counts exclude directories and manifest."""
    try:
        with Path(path).open("rb") as source:
            data = source.read(limits.archive_bytes + 1)
        if len(data) > limits.archive_bytes:
            raise ArchiveError("archive size limit exceeded")
        digest = hashlib.sha256(data).hexdigest()
        if expected_sha256 is not None and digest != expected_sha256.lower():
            raise ArchiveError("archive SHA-256 mismatch")
        count, size = _check(data, limits)
    except ArchiveError:
        raise
    except (OSError, EOFError, ValueError, RuntimeError, zipfile.BadZipFile,
            struct.error, zlib.error, OverflowError) as exc:
        raise ArchiveError(f"cannot read archive {exc!r}") from exc
    return {"sha256": digest, "files": count, "payload_bytes": size}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive")
    parser.add_argument("--sha256", help="trusted SHA-256 of the entire ZIP")
    args = parser.parse_args()
    try:
        print(json.dumps(validate_archive(args.archive, expected_sha256=args.sha256)))
    except ArchiveError as exc:
        parser.exit(1, f"invalid archive {exc}\n")


if __name__ == "__main__":
    main()
