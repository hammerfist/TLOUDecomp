"""Bind reviewed external interfaces without manufacturing middleware implementations."""
import collections
import csv
from pathlib import Path
import re
import subprocess
import struct

from . import build, nids, objdiff


def manifest():
    rows = {}
    canonical = {}
    with Path(__file__).with_name("provider_symbols.csv").open(newline="", encoding="utf8") as src:
        for row in csv.DictReader(src):
            name, target = row["reference"], row["target"]
            addr, kind = int(row["address"], 16), row["kind"]
            if (name in rows or kind not in ("func", "plt", "thunk") or addr <= 0
                    or any(not re.fullmatch(r"[a-zA-Z_][a-zA-Z0-9_]*", n) for n in (name, target))
                    or canonical.setdefault(addr, target) != target):
                raise ValueError(f"invalid external interface {name}")
            rows[name] = (addr, row["module"], kind, target)
    for name, (addr, module, kind, target) in rows.items():
        if kind == "func" and rows.get(target) != (addr, module, kind, target):
            raise ValueError(f"invalid provider alias {name}")
    return rows


def validate(conn, plan, sha):
    if conn.execute("SELECT value FROM meta WHERE key='elf_sha256'").fetchone() != (sha,):
        raise ValueError("wrong database for external interfaces")
    imports = {a: name for a, name, nid in conn.execute(
        "SELECT plt_addr,name,nid FROM imports JOIN nid_names USING(nid)") if nids.nid(name) == nid}
    for name, (addr, _, kind, target) in plan.items():
        row = conn.execute("SELECT kind,thunk_target,size FROM functions WHERE addr=?", (addr,)).fetchone()
        if not row or row[0] != kind or row[2] <= 0:
            raise ValueError(f"invalid provider entry for {name}")
        if kind == "func":
            continue
        if kind == "thunk" and row[2] != 5:
            raise ValueError(f"unexpected thunk shape for {name}")
        dest = row[1] if kind == "thunk" else addr
        if imports.get(dest) != target:
            raise ValueError(f"wrong platform import for {name}")


def references(obj, names):
    return collections.Counter((obj.symbols[r.sym].name, r.type, r.addend)
                               for entries in obj.relocs.values() for r in entries
                               if obj.symbols[r.sym].name in names)


def normalize(out, plan):
    """Retarget calls in a copy. A thunk's address cannot be replaced by its destination."""
    rename = {n: row[3] for n, row in plan.items() if row[3] != n}
    if not rename:
        return "combined.o"
    objcopy = build.find_tool("llvm-objcopy")
    if not objcopy:
        raise ValueError("llvm-objcopy is required for external interfaces")
    names = rename.keys() | set(rename.values())
    before = references(objdiff.ElfObject.load(str(out / "combined.o")), names)
    expected = collections.Counter()
    for (name, kind, addend), count in before.items():
        if name in plan and plan[name][2] == "thunk" and (kind, addend) != (4, -4):
            raise ValueError(f"non-call reference to platform thunk {name}")
        expected[rename.get(name, name), kind, addend] += count
    (out / "external.map").write_bytes("".join(
        f"{n} {rename[n]}\n" for n in sorted(rename)).encode())
    subprocess.run([objcopy, "--redefine-syms=external.map", "combined.o", "interfaces.o"],
                   cwd=out, check=True)
    after = references(objdiff.ElfObject.load(str(out / "interfaces.o")), names)
    if after != expected:
        raise ValueError("external relocation mismatch after symbol normalization")
    return "interfaces.o"


def link_objects(out, link, source, paths, targets, code_symbols):
    """Allow independently supplied relocatable ELF providers. Require real function bodies."""
    supplied = set()
    objects = []
    for path in paths:
        path = Path(path).resolve(strict=True)
        obj = objdiff.ElfObject.load(str(path))
        names = code_symbols(obj).keys() & targets
        bodies = {s.name for s in obj.symbols if s.bind == 1 and s.type == 2 and s.size and s.shndx}
        if not names or names - bodies or names & supplied:
            raise ValueError(f"missing, ambiguous or duplicate provider functions in {path}")
        supplied.update(names)
        objects.append(str(path))
    if not objects:
        return source, supplied
    if link("providers", ["-r", source, *objects, "-o", "provided.o"])[0]:
        raise ValueError("provider link failed")
    linked = objdiff.ElfObject.load(str(out / "provided.o"))
    if not supplied <= code_symbols(linked).keys():
        raise ValueError("provider definition lost during link")
    return "provided.o", supplied


def verify(path, addresses, expected):
    """Check ET_EXEC references including GOT entries. Return verified site count."""
    data = path.read_bytes()
    if (len(data) < 64 or data[:7] != b"\x7fELF\x02\x01\x01"
            or struct.unpack_from("<HH", data, 16) != (2, 62)):
        raise ValueError("expected an x86-64 ELF executable")
    start, = struct.unpack_from("<Q", data, 40)
    stride, count = struct.unpack_from("<HH", data, 58)
    if not start or stride != 64 or start + stride > len(data):
        raise ValueError("invalid section header table")
    if not count:
        count, = struct.unpack_from("<Q", data, start + 32)
    if start + stride * count > len(data):
        raise ValueError("truncated section header table")
    headers = list(struct.iter_unpack("<IIQQQQIIQQ", data[start:start + stride * count]))

    def section(index, kind):
        if index >= count or headers[index][1] != kind:
            raise ValueError("invalid linked section")
        offset, size = headers[index][4:6]
        if offset + size > len(data):
            raise ValueError("truncated linked section")
        return data[offset:offset+size]

    def read_at(addr, size, index):
        h = headers[index]
        pos = addr - h[3]
        if (h[1] == 8 or not h[2] & 2 or pos < 0 or pos + size > h[5]
                or h[4] + pos + size > len(data)):
            raise ValueError(f"invalid relocation site at {addr:#x}")
        return h[4] + pos

    tables = [i for i, h in enumerate(headers) if h[1] == 2]
    if len(tables) != 1 or headers[tables[0]][9] != 24:
        raise ValueError("expected one static symbol table")
    tab = tables[0]
    strings = section(headers[tab][6], 3)
    targets = {}
    found = set()
    for i, (off, info, other, idx, value, _) in enumerate(
            struct.iter_unpack("<IBBHQQ", section(tab, 2))):
        if not (info >> 4) and (other & 3) != 2:
            continue
        end = strings.find(b"\0", off)
        if end < 0:
            raise ValueError("invalid symbol name")
        name = strings[off:end].decode("utf8", "replace")
        if name in addresses:
            if name in found or idx != 0xfff1 or value != addresses[name]:
                raise ValueError(f"unexpected symbol value for {name}")
            found.add(name)
        if name in expected:
            targets[i] = name
    if addresses.keys() - found:
        raise ValueError(f"missing probe bindings: {sorted(addresses.keys() - found)[:10]}")
    seen = set()
    sites = 0
    for i, h in enumerate(headers):
        if h[1] != 4 or h[6] != tab:
            continue
        if h[9] != 24 or h[7] >= count:
            raise ValueError("invalid relocation section")
        if not headers[h[7]][2] & 2:
            continue
        for place, info, addend in struct.iter_unpack("<QQq", section(i, 4)):
            name = targets.get(info >> 32)
            if name is None:
                continue
            kind = info & 0xffffffff
            off = read_at(place, 8 if kind == 1 else 4, h[7])
            if kind == 1:  # R_X86_64_64
                actual = struct.unpack_from("<Q", data, off)[0] - addend
            elif kind in (2, 4):  # PC32 / PLT32
                actual = place + struct.unpack_from("<i", data, off)[0] - addend
            elif kind in (9, 41, 42):  # GOTPCREL / GOTPCRELX / REX_GOTPCRELX
                read_at(place - 2, 2, h[7])
                opcode = data[off-2]
                disp = struct.unpack_from("<i", data, off)[0]
                dst = place + disp - addend
                if kind != 9 and opcode == 0x8d:  # relaxed mov -> lea
                    actual = dst
                elif kind != 9 and opcode == 0xc7 and addend == -4:  # mov immediate
                    actual = disp
                elif kind == 41 and data[off-2:off] in (b"\x67\xe8", b"\x67\xe9"):
                    actual = dst
                else:
                    owners = [j for j, s in enumerate(headers)
                              if s[2] & 2 and s[3] <= dst < s[3]+s[5]]
                    if len(owners) != 1:
                        raise ValueError(f"missing GOT entry at {dst:#x}")
                    actual = struct.unpack_from("<Q", data, read_at(dst, 8, owners[0]))[0]
            else:
                raise ValueError(f"unsupported external relocation {kind} for {name}")
            if actual != expected[name]:
                raise ValueError(f"incorrect linked relocation for {name} at {place:#x}")
            seen.add(name)
            sites += 1
    missing = expected.keys() - seen
    if missing:
        raise ValueError(f"no retained relocations for {sorted(missing)[:10]}")
    return sites
