"""Resolve nested data references from existing project vocabulary and typed arrays."""
import csv
import hashlib
from pathlib import Path
import re
import struct

from .. import build
from . import compounds, diagnostics, semantics


def vocabulary(conn, root):
    """Only use text already available to the build. Never read a game file."""
    words = {s.encode("latin1") for s, in conn.execute("SELECT text FROM strings")}
    chunks = re.compile(rb'[A-Za-z][A-Za-z0-9_]*|"[^"\r\n]{1,160}"')
    for path in root.rglob("*"):
        if path.suffix in (".h", ".cpp"):
            words.update(chunks.findall(path.read_bytes()))
    words.update(w[1:-1] for w in list(words) if w.startswith(b'"') and w.endswith(b'"'))
    tokens = re.compile(rb'[A-Za-z][A-Za-z0-9]*')
    pieces = re.compile(rb'[A-Z]+(?=[A-Z][a-z]|\d|$)|[A-Z]?[a-z]+|[0-9]+')
    for w in list(words):
        if len(w) > 160:
            continue
        words.update(tokens.findall(w))
        if w.isalnum():
            words.update(pieces.findall(w))
    return words


def extra_vocabulary(root):
    """Include standalone words from comments, documentation and TU paths."""
    words = set()
    paths = [root.parent / "db" / "curated" / "tu_modules.csv"]
    paths.extend((root.parent / "docs").rglob("*.md"))
    paths.extend(p for p in root.rglob("*") if p.suffix in (".h", ".cpp"))
    for path in paths:
        if path.is_file():
            words.update(re.findall(rb"[A-Za-z][A-Za-z0-9_]*", path.read_bytes()))
    return words


def variants(word):
    yield word
    if not word.isascii() or not 1 <= len(word) <= 80:
        return
    yield word.lower()
    yield word.upper()
    yield word.capitalize()
    yield word[:1].lower() + word[1:]
    yield word[:1].upper() + word[1:]
    if word.isalnum():
        yield b"." + word.lower()
    if word.replace(b"_", b"").isalnum():
        yield b"ALLOCATION_" + word.upper()
        yield b"ALLOCATION_APP_" + word.upper()
    if b"_" in word or b" " in word:
        parts = re.split(rb"[_ ]+", word)
        yield b"".join(w.capitalize() for w in parts)
        yield b" ".join(w.capitalize() for w in parts)
        yield b"_".join(parts).upper()
    if word.isalnum():
        yield b"m" + word[:1].upper() + word[1:]
        yield b"k" + word[:1].upper() + word[1:]
        yield b"." + word
        yield b"." + word.upper()
        yield word.upper() + b"\t"
        yield word + b"\t"
        yield b"ALLOCATION_" + b"_".join(re.findall(
            rb"[A-Z]+(?=[A-Z][a-z]|[0-9]|$)|[A-Z]?[a-z]+|[0-9]+", word)).upper()
    if word.isalnum():
        parts = re.findall(rb"[A-Z]+(?=[A-Z][a-z]|\d|$)|[A-Z]?[a-z]+|[0-9]+", word)
        if len(parts) >= 2 and b"".join(parts) == word:
            for sep in (b" ", b"_", b"-"):
                joined = sep.join(parts)
                yield joined
                yield joined.lower()
                yield joined.upper()
                yield joined.capitalize()
        if word.isalpha():
            for case in (word.capitalize(), word.upper(), word):
                for spaces in (1, 2, 3):
                    yield case + b" " * spaces


def gear_curve(addr):
    # TU 329, two Unk_GearCurve entries per direction. The following words
    # are outside the array and are intentionally not part of this definition.
    up = addr == 0x151a2f0
    return struct.pack("<10f", 0, .5, 750, 2250, 1500 if up else 750,
                       .5, 1, 1500, 2750, 2750 if up else 2250)


def table_targets(conn, selected, manifest):
    """Only follow edges from records included in this partial link."""
    tables = set()
    for name in selected:
        addr, size, count, _, _ = manifest[name]
        if count:
            for dest, in conn.execute(
                    "SELECT target FROM relptrs WHERE addr>=? AND addr<? AND target_region='relro'",
                    (addr, addr + size)):
                tables.add(f"g_{dest:x}")
    return tables


def expand(conn, refs, records, root=None):
    """Skip missing seeds. Changing a source file must never silently change a definition."""
    pending = {}
    with Path(__file__).with_suffix(".csv").open(encoding="utf8", newline="") as src:
        for row in csv.DictReader(src):
            addr = int(row["address"], 16)
            name = f"g_{addr:x}"
            if name in refs:
                if refs[name] != addr or not 0x1088610 <= addr < 0x11f1b20:
                    raise ValueError(f"invalid text label {name}")
                pending.setdefault(row["seed_sha256"], []).append((name, addr, row))
    methods = {}
    source = root or Path(build.SRC)
    words = vocabulary(conn, source) | extra_vocabulary(source) if refs else set()
    if pending:
        for word in words:
            digest = hashlib.sha256(word).hexdigest()
            if digest not in pending:
                continue
            options = list(variants(word))
            for name, addr, row in pending[digest]:
                data = options[int(row["variant"])] + b"\0"
                if (len(data) != int(row["size"]) or name in records
                        or hashlib.sha256(data).hexdigest() != row["result_sha256"]):
                    raise ValueError(f"invalid text reconstruction at {name}")
                records[name] = addr, "rodata", data, {}
                methods[name] = "vocabulary"
    methods.update(compounds.expand(words, refs, records))
    methods.update(semantics.expand(conn, refs, records))
    methods.update(diagnostics.expand(conn, refs, records))
    for addr in (0x151a2f0, 0x151a320):
        name = f"g_{addr:x}"
        if name in refs:
            records[name] = addr, "data", gear_curve(addr), {}
            methods[name] = "gear"
    # Empty final memory-map names and the m_file field of three script observers.
    for addr in (0x10c7582, 0x10c8504, 0x10c9486, 0x108fdd4, 0x10ce939, 0x10e99a5):
        name = f"g_{addr:x}"
        if name in refs:
            records[name] = addr, "rodata", b"\0", {}
            methods[name] = "empty_string"
    return methods


def verify_linked(obj, records, locations):
    """Check contents and exact relocation sets again after LLD resolves symbols."""
    expected = {}
    sections = set()
    for name, (_, _, body, pointers) in records.items():
        section, start = locations[name]
        sections.add(section)
        data = obj.sections[section]
        if not data.name.endswith(".rebuilt") or data.data[start:start+len(body)] != body:
            raise ValueError(f"linked initializer mismatch for {name}")
        for offset, target in pointers.items():
            expected[section, start+offset] = target
    for index in sections:
        for rel in obj.relocs.get(index, ()):
            if (rel.type != 1 or rel.addend
                    or expected.pop((index, rel.offset), None) != obj.symbols[rel.sym].name):
                raise ValueError(f"unexpected linked relocation at {index}:{rel.offset}")
    if expected:
        raise ValueError("linked initializer is missing a pointer")
