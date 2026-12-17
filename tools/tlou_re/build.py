"""Compile reconstructed sources and compare them with the original.

`tlou.py build` compiles every src/**/*.cpp for the PS4 ABI with upstream
clang (freestanding, project-owned compat headers only), maps each
`// @func 0x...` marker to the function symbol defined right after it, and runs
the relocation-aware differ on every mapped function.

It answers two separate questions and reports them separately:
  * compiles  - the translation unit builds without errors (all its functions);
  * match     - the compiled bytes equal the original after relocation masking.
With `--record` it raises curated `verification` from asm-reviewed to `compiles`
(never lowers it, never changes status).  Byte matches are reported only: an
upstream-clang match is strong evidence but the project policy reviews them first.
"""
from __future__ import annotations

import glob
import json
import os
import re
import shutil
import subprocess
import sys

from . import db as dbm

# Code-generation flags established empirically against the original (see docs/toolchain.md,
# "Upstream clang flag set").  x86_64-scei-ps4 in upstream clang forces GOT-indirect access to
# external globals, which the original never uses; the FreeBSD target (the PS4 OS is
# FreeBSD-derived) with PIE + direct external data access reproduces the original addressing.
# UNVERIFIED ABI details vs the real PS4 target: wchar_t width, long double, default visibility.
CLANG_FLAGS = ["-target", "x86_64-unknown-freebsd", "-fPIE", "-fdirect-access-external-data",
               "-O2", "-march=btver2", "-std=c++11", "-fno-rtti", "-fno-exceptions",
               "-fno-omit-frame-pointer", "-momit-leaf-frame-pointer",
               "-fno-math-errno", "-nostdlibinc", "-ffunction-sections", "-fno-stack-protector", "-w"]
# Not -ffreestanding: the original compiler treated memset/memcpy/strcpy/sqrtf as builtins (it inlines them,
# forms memsets from plain stores and drops dead stores before delete). Measured with clang 3.8.1 over the
# whole tree: dropping it gives 659 more byte matches and loses 14. -nostdlibinc keeps the compat headers.
# -fno-math-errno: the original inlines sqrtf as vsqrtss (no errno call path); +100 byte matches, 0 lost.
SRC = os.path.join(dbm.ROOT, "src")
OUT = os.path.join(dbm.ROOT, "build", "cc")
_MARK = re.compile(r"^\s*//\s*@func\s+0x([0-9a-fA-F]+)(?:\s+sym=(\S+))?")
# function name immediately before the parameter list: Ns::Class::name / ~Class / operator...
_DEF = re.compile(r"((?:[A-Za-z_]\w*::)*~?[A-Za-z_]\w*|operator\s*\S+?)\s*\(")
_KEYWORDS = {"if", "while", "for", "switch", "return", "sizeof", "static_assert", "defined"}


def find_tool(name: str) -> str | None:
    p = shutil.which(name)
    if p:
        return p
    for d in (r"C:\Program Files\LLVM\bin", "/c/Program Files/LLVM/bin"):
        c = os.path.join(d, name + (".exe" if os.name == "nt" else ""))
        if os.path.exists(c):
            return c
    return None


def markers(path: str) -> list[tuple[int, str]]:
    """[(addr, function name)] for every marker in a source file."""
    lines = open(path, encoding="utf-8", errors="replace").read().splitlines()
    out = []
    for i, ln in enumerate(lines):
        m = _MARK.match(ln)
        if not m:
            continue
        addr = int(m.group(1), 16)
        if m.group(2):          # explicit object symbol: overloads, D0/D2 destructor variants, etc.
            out.append((addr, "sym=" + m.group(2)))
            continue
        name = None
        for nxt in lines[i + 1:i + 40]:
            s = nxt.strip()
            if not s or s.startswith(("//", "/*", "*", "#", "template")):
                continue
            for cand in _DEF.finditer(s):
                base = cand.group(1).split("::")[-1]
                if base not in _KEYWORDS:
                    name = cand.group(1)
                    break
            if name or s.endswith(";") or "{" in s:
                break
        out.append((addr, name or ""))
    return out


def demangle(names: list[str]) -> dict[str, str]:
    tool = find_tool("llvm-cxxfilt")
    if not tool or not names:
        return {n: n for n in names}
    r = subprocess.run([tool], input="\n".join(names), capture_output=True, text=True)
    out = r.stdout.splitlines()
    return dict(zip(names, out)) if len(out) == len(names) else {n: n for n in names}


def clang_version(clang: str) -> tuple[str, tuple[int, int]]:
    """(first line of --version, (major, minor))."""
    line = subprocess.run([clang, "--version"], capture_output=True, text=True).stdout.splitlines()[0]
    m = re.search(r"version (\d+)\.(\d+)", line)
    return line, ((int(m.group(1)), int(m.group(2))) if m else (0, 0))


def flags_for(ver: tuple[int, int]) -> list[str]:
    """CLANG_FLAGS adjusted for older compilers (see docs/toolchain.md)."""
    flags = list(CLANG_FLAGS)
    if ver < (12, 0):           # -fdirect-access-external-data appeared in clang 12
        flags.remove("-fdirect-access-external-data")
        # The original never emits vzeroupper after 256-bit (ymm) code; stock LLVM 3.8 does
        # unless the pass is switched off (docs/toolchain.md, "vzeroupper").
        flags += ["-mllvm", "-x86-use-vzeroupper=false"]
        # Old clang has no direct-access flag, so the FreeBSD target buys nothing there; the PS4 target
        # is the original's: it lowers the debug trap to `int 0x41` (RECON_TRAP, unk/assert.h) without an
        # asm barrier and traps after unreachable code (ud2). Whole tree with 3.8.1: +101 matches, 0 lost.
        i = flags.index("-target")
        flags[i + 1] = "x86_64-scei-ps4"
        # orbis-clang emits unaligned vector moves (vmovups) for loads and stores through pointers even
        # when the type is 16-byte aligned; stock 3.8.1 uses vmovaps.  Capping the alignment assumed for
        # pointer dereferences at 8 reproduces it (stack slots keep vmovaps, as in the original).
        # Whole tree with 3.8.1: +288 matches, 0 lost; caps of 4 and 1 lose matches (docs/toolchain.md).
        flags.append("-fmax-type-align=8")
    return flags


# The clang driver passes -mconstructor-aliases to the front end on ELF targets, and no driver
# flag turns it off (clang 3.8.1 has none; clang 23 accepts -mno-constructor-aliases but still
# passes the positive flag).  With it, an empty destructor's D1/D2 becomes an alias of (or is
# replaced by) the base class destructor and gets no symbol of its own.  The original compiler
# emits them as separate functions (1-byte `ret` D1 at 0x7f19b0, tail-call D1 at 0x2d3340), so
# the build runs the front-end command without that flag (docs/toolchain.md, "Constructor
# aliases").
CTOR_ALIASES = False
_COMPLETE_VARIANT = re.compile(r"([CD])1E")
_PH_SRC = os.path.join(dbm.ROOT, "build", "cc1-probe", "tlou_placeholder_src.cpp")
_PH_OBJ = os.path.join(dbm.ROOT, "build", "cc1-probe", "tlou_placeholder_obj.o")
_cc1_cache: dict = {}


def _cc1_template(clang: str, flags: list[str]) -> list[str] | None:
    """The driver's -cc1 command for `flags` with placeholder paths, minus -mconstructor-aliases."""
    key = (clang, tuple(flags))
    if key not in _cc1_cache:
        import shlex
        os.makedirs(os.path.dirname(_PH_SRC), exist_ok=True)
        if not os.path.exists(_PH_SRC):     # the driver wants an existing input; contents unused
            with open(_PH_SRC, "a", encoding="utf-8"):
                pass
        cmd = [clang] + flags + ["-isystem", os.path.join(SRC, "include", "compat"),
                                 "-I", os.path.join(SRC, "include"), "-###", "-c", _PH_SRC, "-o", _PH_OBJ]
        r = subprocess.run(cmd, capture_output=True, text=True)
        lines = [l for l in r.stderr.splitlines() if '"-cc1"' in l]
        args = shlex.split(lines[0]) if r.returncode == 0 and len(lines) == 1 else None
        if args and not (_PH_SRC in args and _PH_OBJ in args and "-main-file-name" in args):
            args = None
        _cc1_cache[key] = [a for a in args if a != "-mconstructor-aliases"] if args else None
    return _cc1_cache[key]


def compile_one(clang: str, src: str, obj: str, flags: list[str] | None = None) -> tuple[bool, str]:
    os.makedirs(os.path.dirname(obj), exist_ok=True)
    flags = CLANG_FLAGS if flags is None else flags
    tmpl = None if CTOR_ALIASES else _cc1_template(clang, flags)
    if tmpl is None:
        if not CTOR_ALIASES:
            return False, "error: could not derive the -cc1 command from `%s -###`" % clang
        cmd = [clang] + flags + ["-isystem", os.path.join(SRC, "include", "compat"),
                                 "-I", os.path.join(SRC, "include"), "-c", src, "-o", obj]
    else:
        cmd = [src if a == _PH_SRC else obj if a == _PH_OBJ else a for a in tmpl]
        i = cmd.index("-main-file-name") + 1     # names _GLOBAL__sub_I_<file> and debug info
        cmd[i] = os.path.basename(src)
    r = subprocess.run(cmd, capture_output=True, text=True)
    return r.returncode == 0, r.stderr


def marker_map(marks, dm):
    """Assign each compiled name to at most one marker, respecting explicit owners."""
    explicit = {}
    named = {n[4:] for _, n in marks if n.startswith("sym=")}
    for addr, name in marks:
        hit = None
        if name.startswith("sym="):
            raw = name[4:]
            hit = raw if raw in dm else None
        elif name:
            for raw, pretty in dm.items():
                if raw in named:        # a sym= marker owns it
                    continue
                base = pretty.split("(")[0].strip()
                if base == name or base.endswith("::" + name) or raw == name:
                    hit = raw
                    break
            # Without constructor aliases a constructor/destructor has C1/D1 and C2/D2 symbols
            # with the same demangled name; a plain marker sits on the body, which is the
            # base-object variant (C2/D2) of the same overload; C1/D1 is a tail-call thunk.
            if hit:
                base_var = _COMPLETE_VARIANT.sub(lambda m: m.group(1) + "2E", hit, count=1)
                if base_var != hit and base_var in dm and base_var not in named:
                    hit = base_var
        if hit and hit not in explicit:
            explicit[hit] = addr
    return explicit


def _global_symbols(o, explicit: dict) -> dict:
    """Externally visible function symbols of one object that its own @func markers place:
    the marker-mapped symbol plus any other STB_GLOBAL function symbol at the same place (a C1
    alias of a C2 constructor).  A weak (inline, template) symbol counts only where a marker names
    it: the linker keeps one copy, so the marked address is the one every TU refers to (an inline
    destructor emitted with its class's vtable).  Unmarked weak and local symbols are left out."""
    byname = {s.name: s for s in o.symbols}
    out, where = {}, {}
    for name, addr in explicit.items():
        s = byname.get(name)
        if s is not None and s.bind in (1, 2) and s.shndx not in (0, 0xFFF1, 0xFFF2):
            out[name] = addr
            where[(s.shndx, s.value)] = addr
    for s in o.symbols:
        if s.type == 2 and s.bind == 1 and (s.shndx, s.value) in where and s.name not in out:
            out[s.name] = where[(s.shndx, s.value)]
    # The build compiles without constructor aliases, so a C1/D1 symbol of its own stands beside the
    # marked C2/D2 body (and the other way round); where no marker claims it, it denotes the same
    # original function (the original's aliased complete-object and base-object variants).  A
    # separate original variant shows up as a relocation mismatch, not as a match.
    claimed = set(explicit)
    for name, addr in list(out.items()):
        if name not in explicit:
            continue
        comp = re.sub(r"([CD])([12])E", lambda m: m.group(1) + ("1" if m.group(2) == "2" else "2") + "E",
                      name, count=1)
        if comp != name and comp not in claimed and comp not in out:
            s = byname.get(comp)
            if s is not None and s.bind == 1 and s.type == 2 and s.shndx not in (0, 0xFFF1, 0xFFF2):
                out[comp] = addr
    return out


def tree_symbol_map(out_dir: str, files: list[str], fresh: dict) -> dict:
    """name -> original address for global functions defined anywhere in the tree (see
    _global_symbols).  `fresh` holds per-file maps computed in this run; other files use their
    existing object when it is newer than the source.  Names placed at two addresses are dropped."""
    from . import objdiff
    seen: dict[str, set] = {}
    for src in files:
        rel = os.path.relpath(src, dbm.ROOT).replace("\\", "/")
        g = fresh.get(rel)
        if g is None:
            obj = os.path.join(out_dir, os.path.relpath(src, SRC)[:-4] + ".o")
            if not os.path.exists(obj) or os.path.getmtime(obj) < os.path.getmtime(src):
                continue
            try:
                o = objdiff.ElfObject.load(obj)
            except Exception:
                continue
            fsyms = [s.name for s in o.symbols if s.type == 2 and s.shndx not in (0, 0xFFF1, 0xFFF2)]
            g = _global_symbols(o, marker_map(markers(src), demangle(fsyms)))
        for k, v in g.items():
            seen.setdefault(k, set()).add(v)
    return {k: next(iter(v)) for k, v in seen.items() if len(v) == 1}


def vtable_definitions(out_dir: str, files: list[str]) -> dict:
    """vtable symbol -> an up-to-date object that defines it (global or weak), for objdiff to verify
    references to vtables of other files by content."""
    from . import objdiff
    out = {}
    for src in files:
        obj = os.path.join(out_dir, os.path.relpath(src, SRC)[:-4] + ".o")
        if not os.path.exists(obj) or os.path.getmtime(obj) < os.path.getmtime(src):
            continue
        o = objdiff._load_obj(obj)
        for s in o.symbols if o else ():
            if (s.name.startswith("_ZTV") and s.type == 1 and s.bind in (1, 2) and s.size
                    and s.shndx not in (0, 0xFFF1, 0xFFF2)):
                out.setdefault(s.name, obj)
    return out


_PH_BASE = re.compile(r"(?:^|::)(?:sub|g|vt)_([0-9a-fA-F]{6,8})$")


def demangled_symbol_map(objs, base, known: dict) -> dict:
    """name -> original address for undefined symbols that neither the resolver nor `known`
    place, by their demangled name (as the emulator harness does): a placeholder component
    (`Class::sub_0c64d30(...)` -> 0xc64d30) or a database name that is held by one address only.
    The differ still checks every resolved target against the original's."""
    todo = set()
    for o in objs:
        for s in o.symbols:
            if (s.name and s.name.startswith("_Z") and s.name not in known and not base(s.name)
                    and (s.shndx == 0 or s.type == 1)):     # undefined, or data this object defines
                todo.add(s.name)
    out = {}
    for raw, pretty in demangle(sorted(todo)).items():
        if pretty == raw or "." in raw:
            continue        # `g.2`: a piece of a global the optimiser split, not the global itself
        tail = re.sub(r"\s+(const|volatile|&&|&)$", "", pretty.strip())
        if "(" in tail and not tail.endswith(")"):
            continue        # an entity local to a function (`f()::s_x`, `f()::Local::g()`)
        b = re.sub(r"\s+", "", pretty.split("(")[0]) if "(" in pretty else pretty
        m = _PH_BASE.search(b)
        if m:
            out[raw] = int(m.group(1), 16)
            continue
        c = base.names.get(b)
        if c and len(c) == 1:
            out[raw] = next(iter(c))
    return out


def run(record: bool = False, only: str | None = None, verbose: bool = False, cc: str | None = None,
        jobs: int | None = None) -> int:
    """cc: path to an alternative clang++ (e.g. C:/LLVM-3.8.1/bin/clang++.exe); its objects and
    report go to build/cc-<major>.<minor>/ so they never mix with the default build/cc/.

    Relocations to functions of other source files are verified through a tree-wide map of the
    global function symbols that @func markers place (tree_symbol_map); a name the map cannot
    place still leaves its relocation unresolved (MATCH*)."""
    from concurrent.futures import ThreadPoolExecutor
    from . import cli, objdiff
    from .sceelf import SceElf
    clang = cc or find_tool("clang++")
    if not clang or not os.path.exists(clang) and not shutil.which(clang):
        sys.exit("clang++ not found (install LLVM, or pass --cc PATH)")
    ver_line, ver = clang_version(clang)
    flags = flags_for(ver)
    out_dir = OUT if not cc else os.path.join(dbm.ROOT, "build", "cc-%d.%d" % ver)
    con = cli._con()
    elf = SceElf(dbm.ELF_PATH)
    all_files = sorted(glob.glob(os.path.join(SRC, "**", "*.cpp"), recursive=True))
    files = all_files
    if only:
        files = [f for f in files if only.replace("\\", "/") in f.replace("\\", "/")]
    report = {"clang": ver_line, "flags": flags, "files": {}}
    tot = {"files": 0, "compiled": 0, "funcs": 0, "mapped": 0, "match": 0, "match_rel": 0, "mismatch": 0,
           "bytes": 0, "match_bytes": 0}
    compiled_addrs = []

    def _compile(src):
        obj = os.path.join(out_dir, os.path.relpath(src, SRC)[:-4] + ".o")
        ok, err = compile_one(clang, src, obj, flags)
        return src, obj, ok, err

    if not CTOR_ALIASES:
        _cc1_template(clang, flags)          # fill the cache once before the worker threads start
    with ThreadPoolExecutor(max_workers=jobs or os.cpu_count() or 4) as pool:
        compiled = list(pool.map(_compile, files))

    loaded = []
    fresh = {}
    for src, obj, ok, err in compiled:
        rel = os.path.relpath(src, dbm.ROOT).replace("\\", "/")
        marks = markers(src)
        tot["files"] += 1
        tot["funcs"] += len(marks)
        entry = {"compiled": ok, "markers": len(marks), "results": []}
        report["files"][rel] = entry
        if not ok:
            entry["errors"] = [l for l in err.splitlines() if "error:" in l][:10]
            print("FAIL     %s (%d errors)" % (rel, len(entry["errors"])))
            continue
        tot["compiled"] += 1
        compiled_addrs += [a for a, _ in marks]
        o = objdiff.ElfObject.load(obj)
        fsyms = [s.name for s in o.symbols if s.type == 2 and s.shndx not in (0, 0xFFF1, 0xFFF2)] \
            if hasattr(o, "symbols") else []
        dm = demangle(fsyms)
        explicit = marker_map(marks, dm)
        fresh[rel] = _global_symbols(o, explicit)
        loaded.append((rel, o, marks, explicit, entry))

    tree = tree_symbol_map(out_dir, all_files, fresh)
    base = objdiff.Resolver(con)             # the map only fills names nothing else resolves
    tree = {k: v for k, v in tree.items() if not base(k)}
    tree.update(demangled_symbol_map([o for _r, o, _m, _e, _n in loaded], base, tree))
    objdiff._obj_cache.clear()               # objects of this run were rewritten
    vtables = vtable_definitions(out_dir, all_files)
    for rel, o, marks, explicit, entry in loaded:
        tot["mapped"] += len(explicit)
        extra = dict(tree)
        extra.update(explicit)
        results, _unmapped, _missing = objdiff.run(o, con, elf, explicit, extra, 4,
                                                   only_mapped=set(explicit), vtable_defs=vtables)
        byaddr = {r.addr: r for r in results if r.name in explicit}    # not the C1 twins the map adds
        for addr, name in marks:
            r = byaddr.get(addr)
            if r is None:
                entry["results"].append({"addr": "%#x" % addr, "name": name, "status": "UNMAPPED"})
                continue
            entry["results"].append({"addr": "%#x" % addr, "name": name, "status": r.status,
                                     "obj_size": r.obj_size, "orig_size": r.orig_size, "byte_diffs": r.byte_diffs})
            tot["bytes"] += r.orig_size
            if r.status == "MATCH":
                tot["match"] += 1
                tot["match_bytes"] += r.orig_size
            elif r.status == "MATCH*":
                tot["match_rel"] += 1
            else:
                tot["mismatch"] += 1
        st = {}
        for x in entry["results"]:
            st[x["status"]] = st.get(x["status"], 0) + 1
        print("ok       %-62s %s" % (rel, " ".join("%s=%d" % kv for kv in sorted(st.items()))))
        if verbose:
            for x in entry["results"]:
                print("           %-9s %s %s" % (x["status"], x["addr"], x["name"]))
    report["totals"] = tot
    os.makedirs(out_dir, exist_ok=True)
    dbm.write_atomic(os.path.join(out_dir, "report.json"), lambda fh: json.dump(report, fh, indent=1))
    print("build: %(compiled)d/%(files)d files compiled; %(funcs)d markers, %(mapped)d mapped to symbols; "
          "MATCH %(match)d, MATCH* %(match_rel)d, MISMATCH %(mismatch)d "
          "(matched %(match_bytes)d of %(bytes)d original bytes)" % tot)
    if record and compiled_addrs:
        n = 0
        con.execute("BEGIN IMMEDIATE")
        for a in compiled_addrs:
            cur = con.execute("SELECT status, verification FROM curation WHERE addr = ?", (a,)).fetchone()
            if cur and cur["status"] != "unanalyzed" and cur["verification"] in ("none", "asm-reviewed"):
                con.execute("UPDATE curation SET verification = 'compiles', updated_at = ? WHERE addr = ?",
                            (dbm.now(), a))
                dbm.log(con, "build", "verify", a, "compiles (%s)" % report["clang"])
                n += 1
        con.commit()
        dbm.export_curated(con)
        print("recorded verification=compiles for %d function(s)" % n)
    return 0 if tot["compiled"] == tot["files"] else 1
