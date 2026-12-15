"""Static relocation reachability and strict component links, independent of startup."""
import collections
import csv
from pathlib import Path
import re
import struct
import subprocess
import tempfile

from . import build, objdiff

STARTUP = (".ctors", ".dtors", ".init_array", ".fini_array", ".preinit_array")


def reachability(obj, external):
    """Propagate unresolved symbol sets backwards through allocated sections.

    Each set is an integer bit mask. Recursion and strongly connected
    components converge without a recursion limit or a traversal per root.
    """
    names = sorted(external)
    bits = {n: 1 << i for i, n in enumerate(names)}
    parents = collections.defaultdict(set)
    direct = collections.Counter()
    dependencies = [0] * len(obj.sections)
    symtab = next(s for s in obj.sections if s.type == objdiff.SHT_SYMTAB)
    extra = next((s.data for s in obj.sections if s.type == 18 and s.link == symtab.index), None)
    for i, rels in obj.relocs.items():
        section = obj.sections[i]
        if not (section.flags & objdiff.SHF_ALLOC):
            continue
        for r in rels:
            sym = obj.symbols[r.sym]
            index = sym.shndx
            if index == 0xffff:
                if extra is None or len(extra) < (sym.index+1)*4:
                    raise ValueError(f"missing extended section index for {sym.name}")
                index = struct.unpack_from("<I", extra, 4*sym.index)[0]
            elif index >= 0xff00:
                continue
            if index:
                if index >= len(obj.sections):
                    raise ValueError(f"invalid section for {sym.name}")
                parents[index].add(i)
            elif sym.name in bits:
                dependencies[i] |= bits[sym.name]
                if section.flags & objdiff.SHF_EXECINSTR:
                    direct[sym.name] += 1

    queue = collections.deque(i for i, mask in enumerate(dependencies) if mask)
    queued = set(queue)
    while queue:
        i = queue.popleft()
        queued.remove(i)
        for parent in parents.get(i, ()):
            mask = dependencies[parent] | dependencies[i]
            if mask == dependencies[parent]:
                continue
            dependencies[parent] = mask
            if parent not in queued:
                queue.append(parent)
                queued.add(parent)
    counts = collections.Counter(dependencies[s.index] for s in obj.sections
                                 if s.flags & objdiff.SHF_EXECINSTR and s.size)
    priorities = [(n, direct[n], counts[bits[n]]) for n in names]
    priorities.sort(key=lambda row: (-row[2], -row[1], row[0]))
    return dependencies, priorities, counts


def retained(path):
    """Read the actual retained global function definitions from a linked ELF."""
    data = path.read_bytes()
    if data[:6] != b"\x7fELF\x02\x01" or struct.unpack_from("<HH", data, 16) != (2, 62):
        raise ValueError("invalid component probe")
    start = struct.unpack_from("<Q", data, 40)[0]
    stride, count = struct.unpack_from("<HH", data, 58)
    if not count:
        count = struct.unpack_from("<Q", data, start+32)[0]
    if stride != 64 or start + stride*count > len(data):
        raise ValueError("invalid component section headers")
    sections = list(struct.iter_unpack("<IIQQQQIIQQ", data[start:start+stride*count]))
    tab = next(h for h in sections if h[1] == objdiff.SHT_SYMTAB)
    strings = sections[tab[6]]
    names = data[strings[4]:strings[4]+strings[5]]
    found = set()
    for off, info, _, index, _, _ in struct.iter_unpack("<IBBHQQ", data[tab[4]:tab[4]+tab[5]]):
        if not index or (info & 15) != 2:
            continue
        end = names.find(b"\0", off)
        if end < 0:
            raise ValueError("invalid component symbol name")
        found.add(names[off:end].decode("utf8", "replace"))
    return found


def strict_link(out, link, source, roots):
    """Link the roots as a single freestanding component, with no startup code."""
    if not roots:
        return
    objcopy = build.find_tool("llvm-objcopy")
    if not objcopy:
        raise ValueError("component check requires llvm-objcopy")
    with tempfile.TemporaryDirectory(dir=out) as folder:
        tmp = Path(folder).resolve()
        obj = tmp / "component.o"
        probe = tmp / "component.elf"
        rsp = tmp / "roots.rsp"
        subprocess.run([objcopy, "-w", *("--remove-section=" + n + "*" for n in STARTUP),
                        str(out / source), str(obj)], check=True)
        rsp.write_bytes("".join("--undefined=" + n + "\n" for n in sorted(roots)).encode())
        status, _ = link("component", ["--gc-sections", "--no-undefined", "-e", "0",
                                       "-init", "__component_no_init", "-fini", "__component_no_fini",
                                       "@" + str(rsp), str(obj), "-o", str(probe)])
        if status:
            raise ValueError("isolated component link failed, see component.log")
        missing = roots - retained(probe)
        if missing:
            raise ValueError(f"component lost requested roots: {sorted(missing)[:5]}")


def check(out, link, source, missing, code_symbols):
    obj = objdiff.ElfObject.load(str(out / source))
    masks, priorities, counts = reachability(obj, missing)
    roots = set()
    symbols = code_symbols(obj)
    with (out / "component-roots.csv").open("w", newline="", encoding="utf8") as fp:
        writer = csv.writer(fp, lineterminator="\n")
        writer.writerow(("symbol", "section", "offset"))
        for name, (section, offset) in sorted(symbols.items()):
            if (not masks[section] and obj.sections[section].size
                    and re.fullmatch(r"[a-zA-Z_][a-zA-Z0-9_.$]*", name)):
                writer.writerow((name, section, offset))
                roots.add(name)
    with (out / "priorities.csv").open("w", newline="", encoding="utf8") as fp:
        writer = csv.writer(fp, lineterminator="\n")
        writer.writerow(("symbol", "direct_code_sites", "sole_blocker_sections"))
        writer.writerows(priorities)
    del obj
    strict_link(out, link, source, roots)
    print(f"Component: {len(roots)} named roots linked without startup, "
          f"{counts[0]}/{sum(counts.values())} code sections have no known external dependency")
