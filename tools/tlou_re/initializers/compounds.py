"""Build compound identifiers from project words at case and separator boundaries."""
import csv
import hashlib
from pathlib import Path
import re


def terms(words):
    """Reuse complete vocabulary items and standard case transformations."""
    for word in words:
        if word.isascii() and word.isalnum() and len(word) <= 100:
            yield word
            if len(word) > 1 and word[:1].islower() and word[1:2].isupper():
                yield word[1:]
    for i in range(256):
        yield str(i).encode("ascii")


def spellings(word):
    return word, word.lower(), word.upper(), word.capitalize()


def expand(words, refs, records, path=None):
    """Leave a symbol external if a source identifier is missing."""
    rows = []
    needed = set()
    with (path or Path(__file__).with_suffix(".csv")).open(encoding="utf8", newline="") as src:
        for row in csv.DictReader(src):
            addr = int(row["address"], 16)
            name = f"g_{addr:x}"
            if name not in refs or name in records:
                continue
            if refs[name] != addr or not 0x1088610 <= addr < 0x11f1b20:
                raise ValueError(f"invalid compound target {name}")
            recipe = row["recipe"].split()
            needed.update(part[1:] for part in recipe if len(part) > 1)
            rows.append((addr, name, recipe, row["result_sha256"]))
    if not rows:
        return {}
    seeds = {}
    for word in terms(words):
        key = hashlib.sha256(word).hexdigest()
        if key in needed:
            seeds[key] = word
    methods = {}
    for addr, name, recipe, digest in rows:
        pieces = []
        for part in recipe:
            if part == "space":
                pieces.append(b" ")
            elif part in ("_", "-", ".", "(", ")", "/"):
                pieces.append(part.encode("ascii"))
            elif re.fullmatch(r"[0-3][a-f0-9]{64}", part):
                if part[1:] not in seeds:
                    break
                pieces.append(spellings(seeds[part[1:]])[int(part[0])])
            else:
                raise ValueError(f"invalid compound token for {name}")
        else:
            data = b"".join(pieces) + bytes(1)
            if name in records or hashlib.sha256(data).hexdigest() != digest:
                raise ValueError(f"compound mismatch at {name}")
            records[name] = addr, "rodata", data, {}
            methods[name] = "compound"
    return methods
