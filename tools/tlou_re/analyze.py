"""Whole-image analysis: function enumeration, disassembly sweep, xrefs, imports.

Produces the *generated* half of the project database.  Deterministic: running
it twice on the same executable yields the same tables.
"""
from __future__ import annotations

import hashlib
import os
import re
import struct
import time
from collections import Counter, defaultdict
from multiprocessing import Pool

from . import db as dbm
from .ehframe import eh_frame_hdr, parse_eh_frame
from .sceelf import SceElf

_RIP = re.compile(r"\[rip ([+-]) (0x[0-9a-f]+|\d+)\]")
_HEXT = re.compile(r"0x[0-9a-f]+")
_PAD = {0xCC, 0x90, 0x00}
_JCC = frozenset("jo jno jb jae je jne jbe ja js jns jp jnp jl jge jle jg jrcxz jecxz loop loope loopne".split())

_elf: SceElf | None = None
_md = None


def _init(path: str):
    global _elf, _md
    import capstone
    _elf = SceElf(path)
    _md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)


def _jump_tables(start: int, end: int, code: bytes, table_starts: set[int]) -> list[tuple[int, int]]:
    """Locate jump tables stored inside a function's own byte range.

    This compiler places some switch tables in .text directly after the code that
    uses them: arrays of int32 offsets relative to the table's own address, loaded
    with `lea reg,[rip+table]`.  `table_starts` are the lea targets that fall inside
    the function.  Returns [(table_addr, n_entries)].
    """
    out = []
    bounds = sorted(table_starts) + [end]
    for i, t in enumerate(bounds[:-1]):
        limit = bounds[i + 1]
        n = 0
        while t + 4 * n + 4 <= limit:
            ent = struct.unpack_from("<i", code, t - start + 4 * n)[0]
            if not (start <= t + ent < end):
                break
            n += 1
        if n:
            out.append((t, n))
    return out


def _sweep(chunk):
    """Linear-disassemble each [start, start+size) range.  Returns per-function rows + xrefs."""
    out_f, out_x, out_j = [], [], []
    for start, size in chunk:
        code = _elf.read(start, size)
        end = start + size
        # Pass 1: find lea targets inside our own range (candidate in-text jump tables).
        own = set()
        consumed = 0
        for addr, isz, mn, ops in _md.disasm_lite(code, start):
            consumed += isz
            if mn == "lea" and "rip" in ops:
                m = _RIP.search(ops)
                d = int(m.group(2), 0)
                t = addr + isz + (d if m.group(1) == "+" else -d)
                if start < t < end:
                    own.add(t)
        tables = _jump_tables(start, end, code, own) if (own or consumed != size) else []
        skip = {t: 4 * n for t, n in tables}
        for t, n in tables:
            out_j.append((start, t, n))
        n = n_call = n_icall = n_tail = n_ijmp = 0
        last = ""
        thunk = None
        h = hashlib.blake2b(digest_size=8)
        pos = start
        bad = None
        while pos < end:
            if pos in skip:
                pos += skip[pos]
                continue
            stop = min([t for t in skip if t > pos] + [end])
            progressed = False
            for addr, isz, mn, ops in _md.disasm_lite(code[pos - start:stop - start], pos):
                progressed = True
                pos = addr + isz
                n += 1
                last = mn
                norm = ops
                if mn == "call":
                    if ops.startswith("0x"):
                        n_call += 1
                        out_x.append((start, addr, int(ops, 16), "call"))
                        norm = "?"
                    elif "rip" in ops:
                        m = _RIP.search(ops)
                        d = int(m.group(2), 0)
                        out_x.append((start, addr, addr + isz + (d if m.group(1) == "+" else -d), "call_mem"))
                        n_icall += 1
                        norm = "[rip?]"
                    else:
                        n_icall += 1
                elif mn == "jmp" or mn in _JCC:
                    if ops.startswith("0x"):
                        t = int(ops, 16)
                        if not (start <= t < end):
                            if mn == "jmp":
                                n_tail += 1
                                out_x.append((start, addr, t, "tail"))
                                if n == 1:
                                    thunk = t
                            else:
                                out_x.append((start, addr, t, "jcc_out"))
                            norm = "?"
                        else:
                            norm = "+%x" % (t - start)
                    elif "rip" in ops:
                        m = _RIP.search(ops)
                        d = int(m.group(2), 0)
                        out_x.append((start, addr, addr + isz + (d if m.group(1) == "+" else -d), "jmp_mem"))
                        n_ijmp += 1
                        norm = "[rip?]"
                    elif mn == "jmp":
                        n_ijmp += 1
                elif "rip" in ops:
                    m = _RIP.search(ops)
                    if m:
                        d = int(m.group(2), 0)
                        t = addr + isz + (d if m.group(1) == "+" else -d)
                        if t in skip:
                            out_x.append((start, addr, t, "jumptable"))
                        else:
                            out_x.append((start, addr, t, "lea" if mn == "lea" else "mem"))
                        norm = _RIP.sub("[rip?]", ops)
                h.update(mn.encode())
                h.update(norm.encode())
                h.update(b";")
            if pos < stop and pos not in skip:
                if not progressed or True:
                    bad = pos
                    break
        if bad is not None:
            last = "undecoded@+%x" % (bad - start)
        out_f.append((start, size, n, n_call, n_icall, n_tail, n_ijmp, last, thunk, h.hexdigest()))
    return out_f, out_x, out_j


def _is_pad(b: bytes) -> bool:
    """True when a gap consists only of alignment filler (int3, zero, or NOP encodings)."""
    if not b.strip(b"\xcc\x00\x90"):
        return True
    i, n = 0, len(b)
    nops = (b"\x66\x66\x66\x66\x66\x66\x2e\x0f\x1f\x84\x00\x00\x00\x00\x00", b"\x66\x66\x66\x66\x66\x2e\x0f\x1f\x84\x00\x00\x00\x00\x00",
            b"\x66\x66\x66\x66\x2e\x0f\x1f\x84\x00\x00\x00\x00\x00", b"\x66\x66\x66\x2e\x0f\x1f\x84\x00\x00\x00\x00\x00",
            b"\x66\x66\x2e\x0f\x1f\x84\x00\x00\x00\x00\x00", b"\x66\x2e\x0f\x1f\x84\x00\x00\x00\x00\x00",
            b"\x66\x0f\x1f\x84\x00\x00\x00\x00\x00", b"\x0f\x1f\x84\x00\x00\x00\x00\x00", b"\x0f\x1f\x80\x00\x00\x00\x00",
            b"\x66\x0f\x1f\x44\x00\x00", b"\x0f\x1f\x44\x00\x00", b"\x0f\x1f\x40\x00", b"\x0f\x1f\x00", b"\x66\x90",
            b"\x90", b"\xcc", b"\x00")
    while i < n:
        for p in nops:
            if b.startswith(p, i):
                i += len(p)
                break
        else:
            return False
    return True


def build(elf_path: str = dbm.ELF_PATH, db_path: str = dbm.DB_PATH, jobs: int | None = None, verbose: bool = True):
    t0 = time.time()

    def say(*a):
        if verbose:
            print("[%6.1fs]" % (time.time() - t0), *a, flush=True)

    elf = SceElf(elf_path)
    con = dbm.connect(db_path)
    con.executescript(dbm.GENERATED_SCHEMA)

    sha = hashlib.sha256(elf.data).hexdigest()
    meta = {"elf_path": os.path.relpath(elf_path, dbm.ROOT), "elf_sha256": sha, "elf_size": len(elf.data),
            "entry": hex(elf.entry), "built_at": dbm.now()}
    for s in elf.segments:
        con.execute("INSERT INTO segments VALUES (?,?,?,?,?,?,?)",
                    (s.index, s.name, s.perms, s.offset, s.vaddr, s.filesz, s.memsz))

    # ---- functions from unwind info ------------------------------------------
    cies, fdes = parse_eh_frame(elf)
    eh_frame_va, table = eh_frame_hdr(elf)
    live_fde = {fde_addr for _start, fde_addr in table}
    live = [f for f in fdes if f.addr in live_fde]
    assert len(live) == len(table)
    say(f"eh_frame: {len(cies)} CIEs, {len(fdes)} FDEs, {len(live)} live (in .eh_frame_hdr)")
    tu_id = {c.addr: i for i, c in enumerate(sorted(cies, key=lambda c: c.addr))}
    funcs: dict[int, dict] = {}
    for f in live:
        funcs[f.pc_begin] = {"size": f.pc_range, "kind": "func", "by": "eh_frame", "tu": tu_id[f.cie.addr]}
    code_end = max(f.pc_end for f in live)

    # ---- PLT / imports --------------------------------------------------------
    syms = elf.symbols()
    libs, mods = elf.import_libs(), elf.import_modules()
    exp_libs = elf.export_libs()
    stype = {0: "notype", 1: "object", 2: "func", 6: "tls"}
    slot2sym = {r.offset: r.sym for r in elf.jmprel()}
    plt_start = (code_end + 15) & ~15
    plt = []
    a = plt_start
    while True:
        b = elf.read(a, 16)
        if b[:2] == b"\xff\x35":      # PLT0: push [rip+x]; jmp [rip+y]
            a += 16
            continue
        if b[:2] != b"\xff\x25":
            break
        slot = a + 6 + struct.unpack_from("<i", b, 2)[0]
        plt.append((a, slot))
        a += 16
    plt_end = a
    for pa, slot in plt:
        si = slot2sym.get(slot)
        if si is None:
            continue
        s = syms[si]
        con.execute("INSERT INTO imports VALUES (?,?,?,?,?,?,?)",
                    (pa, slot, si, s.nid, libs.get(s.lib_id, ("?",))[0], mods.get(s.mod_id, ("?",))[0],
                     stype.get(s.type, str(s.type))))
        funcs[pa] = {"size": 16, "kind": "plt", "by": "plt", "tu": None}
    say(f"PLT {plt_start:#x}..{plt_end:#x}: {len(plt)} stubs")

    # ---- relocations ----------------------------------------------------------
    relro = elf.seg(0x61000010)
    data_seg = [s for s in elf.segments if s.type == 1 and s.flags & 2][0]
    regions = [
        ("init", 0x0, min(funcs), "interp string + start of image"),
        ("text", min(funcs), code_end, "compiler-generated code (FDE covered)"),
        ("plt", plt_start, plt_end, "import stubs"),
        ("rodata", plt_end, eh_frame_va, "read-only data / strings / jump tables"),
        ("eh_frame", eh_frame_va, elf.seg(0x6474E550).vaddr, "unwind FDE/CIE records"),
        ("eh_frame_hdr", elf.seg(0x6474E550).vaddr, elf.text.vaddr + elf.text.filesz, "unwind lookup table"),
        ("relro", relro.vaddr, relro.vaddr + relro.memsz, "vtables, .data.rel.ro, GOT (read-only after reloc)"),
        ("data", data_seg.vaddr, data_seg.vaddr + data_seg.filesz, "initialised data"),
        ("bss", data_seg.vaddr + data_seg.filesz, data_seg.vaddr + data_seg.memsz, "zero-initialised data"),
    ]
    con.executemany("INSERT INTO regions VALUES (?,?,?,?)", regions)

    def region_of(v: int) -> str:
        for name, s, e, _ in regions:
            if s <= v < e:
                return name
        return "?"

    rel_rows = []
    for r in elf.rela():
        if r.type == 8:  # RELATIVE
            rel_rows.append((r.offset, r.addend, region_of(r.addend)))
        else:
            s = syms[r.sym]
            if s.shndx == 0:
                con.execute("INSERT OR REPLACE INTO data_imports VALUES (?,?,?,?,?,?,?)",
                            (r.offset, r.sym, s.nid, libs.get(s.lib_id, ("?",))[0], mods.get(s.mod_id, ("?",))[0],
                             stype.get(s.type, str(s.type)), r.addend))
            else:
                rel_rows.append((r.offset, s.value + r.addend, region_of(s.value + r.addend)))
    con.executemany("INSERT OR REPLACE INTO relptrs VALUES (?,?,?)", rel_rows)
    for s in syms:
        if s.shndx != 0 and s.nid:
            con.execute("INSERT INTO exports VALUES (?,?,?,?,?)",
                        (s.value, s.size, s.nid, exp_libs.get(s.lib_id, ("?",))[0], stype.get(s.type, str(s.type))))
    say(f"relocs: {len(rel_rows)} resolved pointers; region histogram "
        f"{dict(Counter(r[2] for r in rel_rows))}")

    # ---- disassembly sweep (parallel) ----------------------------------------
    def sweep(ranges):
        ranges = sorted(ranges)
        nj = jobs or min(os.cpu_count() or 4, 14)
        step = max(1, len(ranges) // (nj * 8))
        chunks = [ranges[i:i + step] for i in range(0, len(ranges), step)]
        rf, rx, rj = [], [], []
        with Pool(nj, initializer=_init, initargs=(elf_path,)) as pool:
            for f_rows, x_rows, j_rows in pool.imap_unordered(_sweep, chunks):
                rf.extend(f_rows)
                rx.extend(x_rows)
                rj.extend(j_rows)
        return rf, rx, rj

    frows, xrows, jrows = sweep([(a, f["size"]) for a, f in funcs.items() if f["kind"] == "func"])
    say(f"sweep 1: {len(frows)} functions, {sum(r[2] for r in frows)} instructions, {len(xrows)} raw xrefs")

    # ---- gaps + functions without unwind info --------------------------------
    starts = sorted(a for a, f in funcs.items() if f["kind"] == "func")
    gap_rows = []
    gap_code = []
    for a, b in zip(starts, starts[1:] + [plt_start]):
        e = a + funcs[a]["size"]
        if b > e:
            blob = elf.read(e, b - e)
            kind = "pad" if _is_pad(blob) else "non-pad"
            gap_rows.append((e, b - e, kind))
            if kind == "non-pad":
                gap_code.append((e, b - e))
    first = min(funcs)
    if first > 0x20:
        gap_code.append((0x20, first - 0x20))
        gap_rows.append((0x20, first - 0x20, "non-pad"))
    con.executemany("INSERT OR REPLACE INTO gaps VALUES (?,?,?)", gap_rows)
    # Direct call/tail targets that are not known function starts but fall in a non-pad gap
    # are functions lacking an FDE (hand-written assembly, crt objects).
    targets = Counter(x[2] for x in xrows if x[3] in ("call", "tail"))
    extra = []
    for gs, gz in gap_code:
        inside = sorted(t for t in targets if gs <= t < gs + gz)
        # skip leading padding inside the gap
        blob = elf.read(gs, gz)
        lead = 0
        while lead < gz and blob[lead] in _PAD:
            lead += 1
        cand = sorted(set(inside) | ({gs + lead} if lead < gz else set()))
        for i, c in enumerate(cand):
            nxt = cand[i + 1] if i + 1 < len(cand) else gs + gz
            body = elf.read(c, nxt - c).rstrip(b"\xcc\x90\x00")
            if body:
                extra.append((c, len(body), "call-target" if c in targets else "gap-head"))
    for a, sz, by in extra:
        funcs[a] = {"size": sz, "kind": "nofde", "by": by, "tu": None}
    if extra:
        f2, x2, j2 = sweep([(a, sz) for a, sz, _ in extra])
        frows += f2
        xrows += x2
        jrows += j2
    con.executemany("INSERT OR REPLACE INTO jumptables VALUES (?,?,?)", jrows)
    say(f"gaps: {len(gap_rows)} ({sum(1 for g in gap_rows if g[2] == 'non-pad')} non-padding), "
        f"{len(extra)} code ranges without FDE")

    # ---- classify xrefs, collect strings -------------------------------------
    func_starts = set(funcs)
    ro_s, ro_e = regions[3][1], regions[3][2]
    strings: dict[int, bytes] = {}
    not_str: set[int] = set()
    out_x = []
    unresolved_calls = 0
    for src, at, dst, kind in xrows:
        if not 0 <= dst < 1 << 47:      # misdecoded bytes in a non-FDE range
            out_x.append((src, at, -1, kind + "_bad"))
            continue
        if kind in ("call", "tail"):
            if dst not in func_starts:
                unresolved_calls += 1
                kind += "_nonfunc"
        elif kind == "jumptable":
            pass
        elif kind in ("lea", "mem"):
            reg = region_of(dst)
            if reg == "rodata":
                if dst not in strings and dst not in not_str and kind == "lea":
                    s = elf.cstr(dst, 2048)
                    if len(s) >= 2 and all(32 <= c < 127 or c in (9, 10, 13) for c in s):
                        strings[dst] = s
                    else:
                        not_str.add(dst)
                kind = "str" if dst in strings else kind + "_ro"
            elif reg in ("text", "plt"):
                kind = "fptr" if dst in func_starts else kind + "_code"
            else:
                kind = kind + "_" + reg
        out_x.append((src, at, dst, kind))
    con.executemany("INSERT INTO xrefs VALUES (?,?,?,?)", out_x)
    con.executemany("INSERT INTO strings VALUES (?,?,?)",
                    [(a, len(s), s.decode("latin-1")) for a, s in strings.items()])
    say(f"xrefs: {dict(Counter(x[3] for x in out_x))}")
    say(f"strings referenced from code: {len(strings)}; direct calls to non-function addresses: {unresolved_calls}")

    callers = Counter()
    seen = set()
    for src, _at, dst, kind in out_x:
        if kind in ("call", "tail") and (src, dst) not in seen:
            seen.add((src, dst))
            callers[dst] += 1
    for (start, size, n, n_call, n_icall, n_tail, n_ijmp, last, thunk, h) in frows:
        f = funcs[start]
        kind = f["kind"]
        if kind == "func" and thunk is not None and n == 1:
            kind = "thunk"
        con.execute("INSERT INTO functions VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?,?)",
                    (start, size, kind, f["by"], f["tu"], n, n_call, n_icall, n_tail, n_ijmp, last, thunk, h,
                     callers.get(start, 0)))
    for a, f in funcs.items():
        if f["kind"] == "plt":
            con.execute("INSERT INTO functions VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?,?)",
                        (a, 16, "plt", "plt", None, 3, 0, 0, 0, 1, "jmp", None, "", callers.get(a, 0)))

    # ---- translation units -----------------------------------------------------
    per_tu = defaultdict(list)
    for a, f in funcs.items():
        if f["tu"] is not None:
            per_tu[f["tu"]].append(a)
    n_fde = Counter(tu_id[f.cie.addr] for f in fdes)
    func_tu = {a: f["tu"] for a, f in funcs.items()}
    path_refs = defaultdict(Counter)
    path_funcs = defaultdict(lambda: defaultdict(set))
    for src, _at, dst, kind in out_x:
        if kind == "str":
            s = strings[dst]
            low = s.lower()
            if low.endswith((b".cpp", b".c", b".h", b".inl", b".hpp", b".cc")) and (b"/" in s or b"\\" in s) and b" " not in s:
                tu = func_tu.get(src)
                if tu is not None:
                    p = s.decode("latin-1").replace("\\", "/")
                    path_refs[tu][p] += 1
                    path_funcs[tu][p].add(src)
    for c in sorted(cies, key=lambda c: c.addr):
        i = tu_id[c.addr]
        fl = sorted(per_tu.get(i, []))
        cpps = [p for p in path_refs[i] if p.lower().endswith((".cpp", ".c", ".cc"))]
        src_path, ev = None, None
        if len(cpps) == 1:
            src_path, ev = cpps[0], "unique-cpp-path-string"
        elif len(cpps) > 1:
            ev = "ambiguous:%d-cpp-paths" % len(cpps)
        con.execute("INSERT INTO tus VALUES (?,?,?,?,?,?,?,?,?)",
                    (i, c.addr, n_fde[i], len(fl), fl[0] if fl else None,
                     (fl[-1] + funcs[fl[-1]]["size"]) if fl else None,
                     sum(funcs[a]["size"] for a in fl), src_path, ev))
        for p, n in path_refs[i].items():
            con.execute("INSERT INTO tu_paths VALUES (?,?,?,?)", (i, p, n, len(path_funcs[i][p])))

    meta.update({"n_functions": len(funcs), "n_fde_total": len(fdes), "n_fde_live": len(live), "n_cie": len(cies),
                 "code_end": hex(code_end), "n_instructions": sum(r[2] for r in frows)})
    con.executemany("INSERT INTO meta VALUES (?,?)", [(k, str(v)) for k, v in meta.items()])
    con.executescript(dbm.GENERATED_INDEXES)
    con.executescript(dbm.VIEW)
    con.commit()
    say("done:", {k: meta[k] for k in ("n_functions", "n_instructions", "code_end")})
    return meta
