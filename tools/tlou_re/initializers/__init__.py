"""Generate typed initializer windows from source and the local project database."""
import csv
from functools import lru_cache
from pathlib import Path
import re
import struct

from . import crc, defaults, geometry, math_tables, memory, products, render, settings, simulation
from .. import data_layout


@lru_cache(maxsize=1)
def manifest():
    rows = {}
    end = 0
    with Path(__file__).with_name("records.csv").open(newline="", encoding="utf8") as src:
        for row in sorted(csv.DictReader(src), key=lambda r: int(r["symbol"][2:], 16)):
            name = row["symbol"]
            addr = data_layout.addresses([name])[name]
            size = int(row["size"])
            if addr < end or size <= 0:
                raise ValueError(f"invalid or overlapping window at {name}")
            end = addr + size
            rows[name] = addr, size, int(row["pointers"]), row["recipe"], row["fields"]
    return rows


def scalars(size, fields):
    data = bytearray(size)
    end = 0
    for field in fields.split():
        pos, kind, value = re.fullmatch(r"(\d+):([iuf]\d+)=(.+)", field).groups()
        offset = int(pos)
        width = int(kind[1:]) // 8
        end, prev = offset + width, end
        if offset < prev or end > size:
            raise ValueError(f"invalid field at {offset}")
        data[offset:end] = (struct.pack("<f", float(value)) if kind == "f32"
                            else int(value).to_bytes(width, "little", signed=kind.startswith("i")))
    return bytes(data)


@lru_cache(maxsize=1)
def cipher_tables():
    return math_tables.blowfish()


def phoneme_ids():
    """TU 1122 uses a null ID followed by alphabetic, lowercase ARPAbet codes."""
    phones = "aa ae ah ao aw ay b ch d dh eh er ey f g h ih iy j k l m n ng ow oy p r s sh t th uh uw v w x y z zh"
    table = struct.unpack("<256I", crc.crc32_table(False))
    ids = [0]
    for code in phones.split():
        value = 0
        for char in code.encode("ascii"):
            value = ((value << 8) & 0xffffffff) ^ table[(value >> 24) ^ char]
        ids.append(value)
    return struct.pack("<41I", *ids)


def body(conn, addr, size, recipe, fields):
    if recipe in ("pointers", "zero"):
        return bytes(size)
    if recipe == "phonemes":
        return phoneme_ids()
    if recipe == "fields":
        return scalars(size, fields)
    if recipe == "sender":
        # Mail-message fallback: lowercase project token and studio suffix.
        token, = conn.execute("SELECT text FROM strings WHERE addr=0x10926d1").fetchone()
        return (token.lower() + "-dog").encode("ascii")
    if recipe == "string":
        text, = conn.execute("SELECT text FROM strings WHERE addr=?", (addr,)).fetchone()
        suffix = struct.pack("<ff", 1, 1) if addr == 0x10d7f2d else b""
        return text.encode("latin-1").ljust(size-len(suffix), b"\0") + suffix
    if recipe == "atlas":
        coords = {0x10cc260: (18,0,22,4,22,6,14,14,14,17,17,20,17,22,17,3),
                  0x10cc2a0: (16,25,18,27,8,37,6,35,8,25,18,35,16,37,6,27)}
        return struct.pack("<16f", *coords[addr])
    if recipe == "category":
        colors = [(120,192,120,255)]*4 + [(255,128,0,255)]*2 + [(96,60,60,255)]
        return b"".join(struct.pack("<I12x4BI", 41+i, *c, i >= 2) for i, c in enumerate(colors))
    if recipe == "numeric":
        return geometry.numeric(addr)
    if recipe == "crc":
        return crc.crc32_table(addr == 0x11967f0)
    if recipe == "blowfish":
        return cipher_tables()[addr]
    if recipe == "packed_speed":
        return math_tables.packed_speed()
    if recipe == "scale":
        return struct.pack("<7f", 1, *[2]*6)
    modules = (defaults, memory, products, render, settings, simulation)
    return {m.__name__.split(".")[-1]: m for m in modules}[recipe].recipe(addr)


def plan(conn, selected, targets, obj, sha):
    """Keep unknown pointees symbolic. Only expose unique compiled local handlers."""
    if conn.execute("SELECT value FROM meta WHERE key='elf_sha256'").fetchone() != (sha,):
        raise ValueError("wrong database for initializers")
    local = {}
    for symbol in obj.symbols:
        if symbol.type == 2 and symbol.shndx and not symbol.bind:
            match = re.match(r"_ZL11sub_([a-fA-F0-9]{7})", symbol.name)
            if match:
                key = int(match[1], 16)
                local[key] = symbol.name if key not in local else None
    expose, records, refs = set(), {}, {}
    for name in sorted(selected):
        addr, size, count, recipe, fields = manifest()[name]
        data = body(conn, addr, size, recipe, fields)
        if data is None or len(data) != size:
            raise ValueError(f"invalid length for {name}")
        symbolic = {}
        for site, dest, kind in conn.execute(
                "SELECT addr,target,target_region FROM relptrs WHERE addr>=? AND addr<? ORDER BY addr",
                (addr, addr+size)):
            offset = site-addr
            if site % 8 or data[offset:offset+8] != bytes(8):
                raise ValueError(f"invalid pointer at {site:#x}")
            target = targets.get(dest)
            if not target and kind == "text" and local.get(dest):
                target = local[dest]
                expose.add(target)
            if not target:
                target = f"sub_{dest:07x}" if kind == "text" else f"g_{dest:x}"
                refs[target] = dest
            targets[dest] = target
            symbolic[offset] = target
        if len(symbolic) != count:
            raise ValueError(f"pointer count mismatch for {name}")
        region = next(r for lo, hi, r in data_layout.INITIAL if lo <= addr and addr+size <= hi)
        records[name] = (addr, region, data, symbolic)
    return records, refs, expose


def verify_image(image, records, targets):
    """Optional independent comparison. No image bytes enter the object."""
    rels = {r.offset: r for r in image.rela()}
    for name, (addr, _, data, symbols) in records.items():
        check = bytearray(image.read(addr, len(data)))
        for pos in range(-addr % 8, len(data), 8):
            rel = rels.get(addr+pos)
            if rel is None and pos not in symbols:
                continue
            if not rel or rel.type != 8 or pos not in symbols or targets.get(rel.addend) != symbols[pos]:
                raise ValueError(f"wrong relocation for {name}+{pos}")
            check[pos:pos+8] = bytes(8)
        if data != check:
            raise ValueError(f"wrong initializer for {name}")
