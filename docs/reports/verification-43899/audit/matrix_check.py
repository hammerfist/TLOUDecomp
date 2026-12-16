"""Audit CSV experiment coverage without extracting or changing the report.

The inventory declares the eligible IDs and which IDs require full reruns.
Each run shard supplies one (offset, count) window across one or more
compilers. Replacements must cover every original cell for the selected IDs.
This tests structural completeness only, independent of the reported grades.
"""

import argparse
import csv
import io
import json
import re
import sys
import zipfile
import zlib
from contextlib import contextmanager
from dataclasses import dataclass
from pathlib import Path


class MatrixError(ValueError):
    """Malformed table or incomplete matrix."""


@dataclass(frozen=True)
class Shard:
    name: str
    offset: int
    count: int
    replacement: bool = False


DEFAULT_SHARDS = (
    Shard("runs/strict8.csv", 0, 8),
    Shard("runs/supplement8.csv", 0, 8),
    Shard("runs/window200.csv", 200, 64),
    Shard("runs/remaining64.csv", 200, 64),
    Shard("runs/supplement64.csv", 200, 64),
    Shard("runs/current8.csv", 0, 8, True),
    Shard("runs/current64.csv", 200, 64, True),
)


@contextmanager
def _tables(path, names):
    if path.is_dir():
        root = path.resolve()

        def open_table(name):
            target = (root / name).resolve()
            if root not in target.parents:
                raise MatrixError(f"outside report directory: {name}")
            return target.open("rb")

        yield open_table
    else:
        with zipfile.ZipFile(path) as archive:
            members = archive.namelist()
            for name in names:
                if members.count(name) != 1:
                    raise MatrixError(f"expected exactly one ZIP entry for {name}")
            yield archive.open


def _token(value, where):
    if not value or value.strip() != value or "\x00" in value:
        raise MatrixError(f"{where}: invalid identifier {value!r}")
    return value


def _rows(open_table, name, columns):
    with open_table(name) as raw:
        with io.TextIOWrapper(raw, encoding="utf-8-sig", newline="") as stream:
            reader = csv.reader(stream, strict=True)
            header = next(reader, [])
            if not all(header) or len(set(header)) != len(header):
                raise MatrixError(f"{name}: duplicate or empty column")
            missing = set(columns) - set(header)
            if missing:
                raise MatrixError(f"{name}: missing columns {sorted(missing)}")
            indices = [header.index(col) for col in columns]
            for row in reader:
                where = f"{name}:{reader.line_num}"
                if len(row) != len(header):
                    raise MatrixError(f"{where}: expected {len(header)} fields, saw {len(row)}")
                yield where, [row[i] for i in indices]


def _audit(open_table, inventory, compilers, shards, check_hash):
    eligible, excluded, updates = {}, set(), {}
    for where, (item, mode, grade) in _rows(
            open_table, inventory, ("address", "inputs", "combined")):
        _token(item, where)
        _token(grade, where)
        if item in eligible or item in excluded:
            raise MatrixError(f"{where}: duplicate inventory ID {item}")
        if mode not in ("baseline", "updated"):
            raise MatrixError(f"{where}: invalid inputs {mode!r}")
        if grade == "synthetic":
            if mode != "baseline":
                raise MatrixError(f"{where}: excluded ID marked updated")
            excluded.add(item)
            continue
        eligible[item] = 0
        if mode == "updated":
            updates[item] = 0
    if not eligible:
        raise MatrixError("empty eligible inventory")

    windows = sorted({(s.offset, s.count) for s in shards if not s.replacement})
    if not windows or any(offset < 0 or count <= 0 for offset, count in windows):
        raise MatrixError("expected baseline windows with nonnegative offsets and positive counts")
    # One bit per expected cell keeps state proportional to inventory size.
    bits = {(c, w): 1 << (i * len(windows) + j)
            for i, c in enumerate(compilers) for j, w in enumerate(windows)}
    full = (1 << len(bits)) - 1
    hashes = {}
    columns = ["address", "compiler", "offset", "count"]
    if check_hash:
        columns.append("object_sha256")
    for shard in shards:
        window = shard.offset, shard.count
        if window not in windows:
            raise MatrixError(f"{shard.name}: replacement window has no baseline")
        layer = updates if shard.replacement else eligible
        for where, values in _rows(open_table, shard.name, columns):
            item, compiler, offset, count = values[:4]
            if item not in layer:
                raise MatrixError(f"{where}: unexpected ID {item!r}")
            if compiler not in compilers:
                raise MatrixError(f"{where}: unexpected compiler {compiler!r}")
            if (offset, count) != (str(window[0]), str(window[1])):
                raise MatrixError(f"{where}: expected window {window}, got {(offset, count)}")
            bit = bits[compiler, window]
            if layer[item] & bit:
                raise MatrixError(f"{where}: duplicate cell {item} {compiler} {window}")
            layer[item] |= bit
            if check_hash:
                digest = values[4]
                if not re.fullmatch("[0-9a-f]{64}", digest):
                    raise MatrixError(f"{where}: invalid object SHA-256")
                key = shard.replacement, item, compiler
                if hashes.setdefault(key, digest) != digest:
                    raise MatrixError(f"{where}: inconsistent object across windows for {item} {compiler}")

    for label, layer in (("baseline", eligible), ("replacement", updates)):
        for item, observed in layer.items():
            if observed != full:
                missing = [cell for cell, bit in bits.items() if not observed & bit]
                raise MatrixError(f"missing {label} cells for {item}: {missing}")
    return dict(eligible=len(eligible), excluded=len(excluded), replacements=len(updates),
                baseline_rows=len(eligible) * len(bits), replacement_rows=len(updates) * len(bits),
                effective_rows=len(eligible) * len(bits), compilers=list(compilers),
                windows=[list(w) for w in windows])


def check_matrix(path, *, inventory="verification.csv", compilers=("23", "38"),
                 shards=DEFAULT_SHARDS, check_hash=True):
    """Check a ZIP or directory. Use custom Shards for other CSV experiments.

    IDs are opaque and case sensitive. Set check_hash=False for tables without
    object_sha256. Hash checks compare metadata across windows, not file bytes.
    """
    shards, compilers = tuple(shards), tuple(compilers)
    if not compilers or len(set(compilers)) != len(compilers):
        raise MatrixError("expected distinct compilers")
    for compiler in compilers:
        _token(compiler, "compiler")
    names = [inventory] + [s.name for s in shards]
    if len(set(names)) != len(names):
        raise MatrixError("duplicate table name")
    try:
        with _tables(Path(path), names) as open_table:
            return _audit(open_table, inventory, compilers, shards, check_hash)
    except (OSError, UnicodeError, csv.Error, zipfile.BadZipFile, RuntimeError,
            EOFError, zlib.error) as err:
        raise MatrixError(f"cannot read matrix: {err}") from err


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("report", help="results ZIP or extracted report directory")
    parser.add_argument("--json", action="store_true", help="print machine-readable totals")
    args = parser.parse_args(argv)
    try:
        summary = check_matrix(args.report)
    except MatrixError as err:
        print(f"matrix check failed: {err}", file=sys.stderr)
        return 1
    if args.json:
        print(json.dumps(summary, sort_keys=True))
    else:
        print("{effective_rows:,} cells complete for {eligible:,} IDs, "
              "{replacements:,} replaced, {excluded:,} excluded".format(**summary))
    return 0


if __name__ == "__main__":
    sys.exit(main())
