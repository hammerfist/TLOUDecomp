"""Ngen material lookup aliases derived from the indexed mesh semantics."""
import struct

from . import render


def alias(slot, spelling):
    """The material parser recognizes alternate spellings of some mesh semantics."""
    key = spelling.upper()
    if slot in (3, 4, 9, 26):
        return key.replace(b"INVERSE", b"I").replace(b"TRANSPOSE", b"T").removesuffix(b"MATRIX")
    if slot == 7:
        return key.removesuffix(b"MATRIX") + b"INVERSEI"
    if slot <= 12 or 37 <= slot <= 39:
        return key.replace(b"MATRIX", b"")
    if slot == 27:
        return key.removesuffix(b"R")
    if slot in (34, 35):
        return key.removeprefix(b"SHADER")
    if slot in (45, 46):
        return key.removeprefix(b"MAYA").removesuffix(b"DB") + b"DATABASEMAYA"
    return key


def expand(conn, refs, records):
    """Resolve the missing semantics through their IDs, retaining separate identities."""
    base, lookup = 0x14f0dd0, 0x14f11e0
    if not {"g_14f0dd0", "g_14f11e0"}.intersection(records):
        return {}
    ptr = dict(conn.execute("SELECT addr,target FROM relptrs WHERE addr>=? AND addr<?",
                            (base, lookup + 131 * 16)))
    methods = {}

    def add(site, term):
        addr = ptr.get(site)
        if addr is None:
            return
        name = f"g_{addr:x}"
        if name in records or name not in refs:
            return
        if refs[name] != addr or not 0x1088610 <= addr < 0x11f1b20:
            raise ValueError(f"invalid semantic name at {site:#x}")
        records[name] = addr, "rodata", term + bytes(1), {}
        methods[name] = "semantic"

    # The next entry after the three map slots is their inverse attenuation distance.
    first = ptr.get(base + 27 * 8)
    if first is not None and (entry := records.get(f"g_{first:x}")):
        prefix, sep, _ = entry[2].partition(b"Map")
        if sep:
            add(base + 30 * 8, prefix + b"InvAttenDist02")
    # Two modulated diffuse channels, each with input and output semantics.
    for i, channel in enumerate((b"", b"2")):
        for j, direction in enumerate((b"In", b"Out")):
            add(base + 8 * (100 + 2*i + j), b"Modulated" + b"Diffuse" + channel + direction)

    for slot, (index,) in enumerate(struct.iter_unpack("<8xI4x", render.recipe(lookup))):
        # Both channel aliases resolve to the first channel's semantic ID.
        if slot in (112, 113):
            index += 2
        src = ptr.get(base + index * 8)
        if src is None or not (entry := records.get(f"g_{src:x}")):
            continue
        add(lookup + 16 * slot, alias(slot, entry[2][:-1]))
    return methods
