"""Data layout for the supported image. Keep distinct names for interior pointers."""
from __future__ import annotations

from bisect import bisect_right
from collections import defaultdict
import csv
from pathlib import Path
import re
import struct
import subprocess

from . import build, nids, objdiff

# Writable PT_LOAD file extent ends here. Its memory extent includes the BSS.
BSS_START, BSS_END = 0x1555e38, 0x1c220b0
LABEL = re.compile(r"(?:g|vt|loc)_([0-9a-fA-F]+)")


def addresses(names):
    return {name: int(match[1], 16) for name in sorted(names)
            if (match := LABEL.fullmatch(name))}


def owners(obj, labels):
    """Match only defined global objects that cover a label at an exact byte offset."""
    hits = defaultdict(list)
    for symbol in obj.symbols:
        if symbol.bind != 1 or symbol.type != 1 or not symbol.shndx or not symbol.size:
            continue
        match = LABEL.fullmatch(symbol.name)
        if not match:
            continue
        start = int(match[1], 16)
        if not BSS_START <= start < BSS_END:
            continue
        for name, addr in labels.items():
            if start <= addr < start + symbol.size:
                hits[name].append((symbol.name, addr - start))
    for name, choices in hits.items():
        if len(choices) != 1:
            raise ValueError(f"ambiguous storage for {name}: {choices}")
    return {n: v[0] for n, v in hits.items()}


def assemble(text, path):
    clang = build.find_tool("clang++")
    if not clang:
        raise ValueError("clang++ required to assemble the data layout")
    subprocess.run([clang, "-target", "x86_64-unknown-freebsd", "-x", "assembler",
                    "-c", "-", "-o", str(path)], input=text, text=True, check=True)


def storage(obj, needed, out):
    """Emit real zero-fill storage without guessing individual object sizes."""
    labels = {n: a for n, a in addresses(needed).items() if BSS_START <= a < BSS_END}
    existing = owners(obj, labels)
    args = []
    if labels.keys() - existing.keys():
        # Include the partial first page to preserve alignment at every address.
        base = BSS_START & ~0xfff
        lines = ['.section .bss.recovered,"aw",@nobits', '.p2align 12']
        pos = base
        for name, addr in sorted(labels.items(), key=lambda pair: pair[1]):
            if name in existing:
                continue
            lines += [f".zero {addr-pos}", f".globl {name}", f".type {name},@object", name + ":"]
            pos = addr
        lines += [f".zero {BSS_END-pos}", ""]
        assemble("\n".join(lines), out / "storage.o")
        args.append("storage.o")
    for name, (owner, offset) in existing.items():
        args.append(f"--defsym={name}={owner}+{offset}")
    return labels, existing, args


def verify_storage(obj, labels, existing, locations):
    bss = next((s for s in obj.sections if s.name == ".bss.recovered"), None)
    rows = []
    for name, addr in labels.items():
        if name in existing:
            owner, offset = existing[name]
            section, start = locations[owner]
            expected = (section, start + offset)
        else:
            section = bss
            if section is None or section.type != objdiff.SHT_NOBITS or section.flags & 3 != 3:
                raise ValueError("expected allocated writable NOBITS storage")
            owner, offset = section.name, addr - (BSS_START & ~0xfff)
            if offset >= section.size or section.align < 4096:
                raise ValueError("invalid recovered BSS extent or alignment")
            expected = (section.index, offset)
        if locations.get(name) != expected:
            raise ValueError(f"wrong storage offset for {name}")
        rows.append((name, hex(addr), owner, hex(offset)))
    return rows


# Overloaded free functions and destructor variants without unique demangled names.
VARIANTS = {
    0xcd0970: "_ZN11Unk_14f5b98D2Ev",
    0x8f9aa0: "_ZN11Unk_14e7ba0D2Ev",
    0x8d20d0: "_Z4InitPvP12NdGameObjectP19Unk_JointedBodySkelS_S_jffhjS_bbS_bb",
    0x8d2b50: "_Z8TakeOverPvS_",
    0x8e48c0: "_Z7DestroyP14Unk_919PendingP15Unk_HkRigidBodyj",
    0x575250: "_Z12EventHandlerP9CharacterP9Unk_Event",
    0x8d77e0: "_Z12FrameSyncEndP11Unk_14e87b8",
}


def target_names(symbols, sources):
    """Match unambiguous @func declarations to compiled ELF symbols."""
    explicit = {}
    ordinary = {}
    for path in sources:
        for addr, marker in build.markers(str(path)):
            if marker.startswith("sym="):
                explicit[addr] = marker[4:]
            elif marker:
                ordinary[addr] = marker
    names = defaultdict(set)
    for symbol, display in build.demangle(sorted(symbols - set(explicit.values()))).items():
        if symbol.startswith("_ZZ"):
            continue
        base = display.split("(")[0].strip()
        names[base].add(symbol)
        if "::" in base:
            names[base.split("::")[-1]].add(symbol)
    result = {a: n for a, n in explicit.items() if n in symbols}
    for addr, base in ordinary.items():
        if len(names[base]) == 1:
            result[addr] = next(iter(names[base]))
    return result


def shapes():
    result = defaultdict(list)
    with Path(__file__).with_name("data_tables.csv").open(encoding="utf8", newline="") as src:
        for row in csv.DictReader(src):
            start = int(row["table"], 16)
            offset, count = int(row["offset_to_top"]), int(row["slots"])
            if count <= 0 or offset > 0 or (offset == 0) != (not result[start]):
                raise ValueError(f"invalid table at {start:#x}")
            result[start].append((offset, count))
    return result


def table_plan(needed, available, conn, sha, data_targets):
    """Build symbolic vtable records. Offsets in the plan are relative to each table."""
    labels = defaultdict(list)
    for name, addr in addresses(needed).items():
        labels[addr].append(name)
    with Path(__file__).with_name("link_symbols.csv").open(encoding="utf8", newline="") as src:
        for row in csv.DictReader(src):
            name = row["symbol"]
            if name in needed and name.startswith("_ZTV"):
                labels[int(row["address"], 16)].append(name)
    selected = {a: groups for a, groups in shapes().items() if a in labels or a+16 in labels}
    if not selected:
        return [], set()
    if conn.execute("SELECT value FROM meta WHERE key='elf_sha256'").fetchone() != (sha,):
        raise ValueError("wrong database for recovered tables")
    slots = dict(conn.execute("SELECT addr,target FROM relptrs WHERE target_region='text'"))
    imports = {a: name for a, name, nid in conn.execute(
        "SELECT addr,name,nid FROM data_imports JOIN nid_names USING(nid) "
        "WHERE sym_type='func' AND addend=0") if nids.nid(name) == nid}
    functions = {a for a, in conn.execute("SELECT addr FROM functions")}
    bodies = target_names(set(available), sorted(Path(build.SRC).rglob("*.cpp")))
    bodies.update(VARIANTS)
    data_targets.update({a: n for a, n in bodies.items() if n in available})
    existing = defaultdict(list)
    for name in sorted(needed):
        match = re.search(r"11sub_([0-9a-f]{7})", name)
        if match:
            existing[int(match[1], 16)].append(name)
    records, externals = [], set()
    end = 0
    for start, groups in sorted(selected.items()):
        if start < end:
            raise ValueError(f"overlapping tables at {start:#x}")
        words = []
        for offset, count in groups:
            words.extend([offset, 0])
            for _ in range(count):
                pos = start + len(words) * 8
                if pos in imports:
                    target = imports[pos]
                else:
                    addr = slots.get(pos)
                    if addr not in functions:
                        raise ValueError(f"missing function relocation at {pos:#x}")
                    if addr in bodies:
                        target = bodies[addr]
                        if target not in available:
                            raise ValueError(f"missing compiled body for {addr:#x}")
                    elif existing[addr]:
                        target = existing[addr][0]
                    else:
                        target = f"sub_{addr:07x}"
                if not re.fullmatch(r"[a-zA-Z_][a-zA-Z0-9_]*", target):
                    raise ValueError(f"invalid target at {pos:#x}")
                if target not in available:
                    externals.add(target)
                words.append(target)
        end = start + len(words)*8
        names = {name: addr-start for addr in (start, start+16) for name in labels.get(addr, [])}
        records.append((start, words, names))
    return records, externals


def emit_tables(records, path):
    lines = ['.section .data.rel.ro.recovered,"aw",@progbits', '.p2align 3']
    for _, words, names in records:
        for index, value in enumerate(words):
            if index < 3:
                for name, offset in names.items():
                    if offset == index * 8:
                        lines += [f".globl {name}", f".type {name},@object", name + ":"]
            lines.append(f".quad {value}")
        for name, offset in names.items():
            lines.append(f".size {name},{len(words)*8-offset}")
    assemble("\n".join(lines) + "\n", path)


def verify_tables(obj, records, locations):
    if not records:
        return []
    section = next(s for s in obj.sections if s.name == ".data.rel.ro.recovered")
    rels = {r.offset: r for r in obj.relocs[section.index]}
    rows = []
    pos = 0
    for addr, words, names in records:
        for name, offset in names.items():
            if locations.get(name) != (section.index, pos + offset):
                raise ValueError(f"incorrect table address for {name}")
            rows.append((name, hex(addr+offset), hex(addr), len(words)*8-offset))
        for value in words:
            if isinstance(value, int):
                if pos in rels or struct.unpack_from("<q", section.data, pos)[0] != value:
                    raise ValueError(f"invalid vtable header at {pos:#x}")
            else:
                r = rels.get(pos)
                if not r or r.type != 1 or r.addend or obj.symbols[r.sym].name != value:
                    raise ValueError(f"incorrect table relocation at {pos:#x}")
            pos += 8
    if pos != section.size:
        raise ValueError("unexpected data at end of reconstructed tables")
    return rows


# The file-backed regions exclude executable code, unwind records and TLS.
INITIAL = ((0x1088610, 0x11f1b20, "rodata"),
           (0x1474000, 0x1518000, "relro"),
           (0x1518180, BSS_START, "data"))


def windows(conn, labels):
    """Bound each observation by the next known reference, not a guessed C++ sizeof."""
    anchors = {a for a, in conn.execute("SELECT DISTINCT dst FROM xrefs WHERE dst>=0x1088610")}
    anchors.update(a for a, in conn.execute("SELECT DISTINCT target FROM relptrs"))
    anchors.update(a for a, in conn.execute("SELECT addr FROM strings"))
    anchors.update(a for a, in conn.execute("SELECT addr FROM data_imports"))
    anchors.update(labels.values())
    anchors.update(end for _, end, _ in INITIAL)
    ordered = sorted(anchors)
    for name, addr in sorted(labels.items(), key=lambda pair: pair[1]):
        region = next((k for a, b, k in INITIAL if a <= addr < b), None)
        if not region:
            raise ValueError(f"{name} outside supported initialized data")
        yield name, addr, ordered[bisect_right(ordered, addr)], region


def initializers(image, conn, needed, directory, targets):
    """Use only the requested initializer windows in a temporary private link probe.

    Rebind known targets and retain other pointers in image space. A dynamic import
    slot remains in the original loader's storage, never a fabricated pointer.
    """
    labels = addresses(needed)
    if not labels:
        return [], set()
    segment = image.seg_for(BSS_START)
    if (not segment or segment.vaddr + segment.filesz != BSS_START
            or segment.vaddr + segment.memsz != BSS_END):
        raise ValueError("unexpected writable segment")
    rels = {r.offset: r for r in image.rela()}
    imports = {a: n for a, n, h in conn.execute(
        "SELECT addr,name,nid FROM data_imports JOIN nid_names USING(nid)") if nids.nid(n) == h}
    rows, materialized = [], set()
    pending = {}
    for name, addr, end, region in windows(conn, labels):
        if addr in imports:
            if addr not in rels or rels[addr].type != 1:
                raise ValueError(f"unverified import slot {name}")
            rows.append((name, hex(addr), "loader slot", 8, 0, 0, imports[addr]))
            continue
        data = bytearray(image.read(addr, end-addr))
        if len(data) != end-addr:
            raise ValueError(f"truncated initializer for {name}")
        count = 0
        symbolic = {}
        for offset in range((addr+7) & ~7, end, 8):
            rel = rels.get(offset)
            if not rel:
                continue
            if (rel.type != 8 or offset+8 > end or not image.seg_for(rel.addend)):
                raise ValueError(f"unsupported initializer relocation at {offset:#x}")
            target = targets.get(rel.addend)
            if target:
                if not re.fullmatch(r"[a-zA-Z_][a-zA-Z0-9_]*", target):
                    raise ValueError(f"invalid relocation name at {offset:#x}")
                symbolic[offset-addr] = target
            struct.pack_into("<Q", data, offset-addr, 0 if target else rel.addend)
            count += 1
        pending[name] = addr, region, data, symbolic
        rows.append((name, hex(addr), region, len(data), count, len(symbolic), ""))
        materialized.add(name)
    if pending:
        emit_initializers(pending, directory / "initial.o", "initial")
    return rows, materialized


def emit_initializers(records, path, suffix):
    expected = {}
    lines = []
    sections = {"rodata": f".rodata.{suffix}", "data": f".data.{suffix}",
                "relro": f".data.rel.ro.{suffix}"}
    for name, (addr, region, data, symbolic) in records.items():
        if any(not re.fullmatch(r"[a-zA-Z_][a-zA-Z0-9_]*", n) for n in [name, *symbolic.values()]):
            raise ValueError(f"invalid assembler symbol in {name}")
        sec = sections[region]
        flags = "a" if region == "rodata" else "aw"
        # Preserve the original alignment without publishing any initializer bytes.
        align = min(4096, addr & -addr)
        lines.extend([f'.section {sec},"{flags}",@progbits', f".balign {align}",
                      f".globl {name}", f".type {name},@object", name + ":"])
        pos = 0
        for stop in [*symbolic, len(data)]:
            for i in range(pos, stop, 64):
                block = data[i:min(i+64, stop)]
                if len(set(block)) == 1:
                    lines.append(f".fill {len(block)},1,{block[0]}")
                else:
                    lines.append(".byte " + ",".join(map(str, block)))
            if stop in symbolic:
                lines.append(f".quad {symbolic[stop]}")
            pos = stop + 8
        lines.append(f".size {name},{len(data)}")
        expected[name] = (sec, data, align, symbolic)
    if records:
        assemble("\n".join(lines) + "\n", path)
        obj = objdiff.ElfObject.load(str(path))
        symbols = {s.name: s for s in obj.symbols if s.bind and s.shndx}
        pointers = {(i, r.offset): obj.symbols[r.sym].name
                    for i, entries in obj.relocs.items() for r in entries
                    if r.type == 1 and not r.addend}
        for name, (section, data, align, symbolic) in expected.items():
            symbol = symbols[name]
            sec = obj.sections[symbol.shndx]
            for off, target in symbolic.items():
                if pointers.get((sec.index, symbol.value + off)) != target:
                    raise ValueError(f"invalid pointer for {name} at {off:#x}")
            if (sec.name != section or sec.align < align or symbol.value % align
                    or symbol.size != len(data) or sec.data[symbol.value:symbol.value+len(data)] != data):
                raise ValueError(f"initializer mismatch for {name}")
