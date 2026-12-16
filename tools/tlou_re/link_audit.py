"""Compile the entire tree and check relocations with LLD. Never run the result."""
from __future__ import annotations

import collections
import concurrent.futures
import csv
import hashlib
from pathlib import Path
import re
import sqlite3
import struct
import subprocess
import tempfile
from contextlib import closing

from .initializers import pointees
from . import build, data_layout, db, initializers, nids, objdiff, providers, sceelf


IMAGE_SHA256 = "cf0032cc4c433b90fcefa8aa0622ce6a85fbbd83b82b30d09b8675dc60020177"
DATA = re.compile(r"(?:g|vt|loc)_([0-9a-fA-F]+)")
FUNCTION = re.compile(r"sub_([a-fA-F0-9]{7,8})")
# The Itanium length disambiguates a following float or double type code.
MANGLED = re.compile(r"(?:11sub_([a-fA-F0-9]{7})|12sub_([a-fA-F0-9]{8}))")
ERROR = re.compile(r"error: undefined (?:hidden |protected )?symbol: (\S+)")


def catalog(conn):
    """Use actual PLT addresses, never the address of an import's GOT slot."""
    imports = {}
    for name, nid, address in conn.execute(
            "SELECT name,nid,plt_addr FROM imports JOIN nid_names USING(nid)"):
        if nids.nid(name) == nid:
            imports.setdefault(name, address)
    functions = {a for a, in conn.execute("SELECT addr FROM functions")}
    manual = {}
    with Path(__file__).with_name("link_symbols.csv").open(encoding="utf8", newline="") as src:
        for row in csv.DictReader(src):
            name = row["symbol"]
            if name in manual or not row["evidence"].strip():
                raise ValueError(f"duplicate or undocumented address for {name}")
            manual[name] = (int(row["address"], 16), row["evidence"])
    return imports, functions, manual


def identify(name, imports, functions, manual):
    """Address evidence only. A matching address doesn't prove ABI compatibility."""
    if not re.fullmatch(r"[a-zA-Z_][a-zA-Z0-9_]*", name):
        return None
    data = DATA.fullmatch(name)
    sub = MANGLED.search(name) if name.startswith("_Z") else FUNCTION.fullmatch(name)
    if name in imports:
        addr, kind, evidence = imports[name], "import", "NID and PLT"
    elif data:
        addr, kind, evidence = int(data[1], 16), "data", "address label"
    elif name in manual:
        addr, evidence = manual[name]
        kind = "data" if name.startswith("_ZTV") else "method"
    elif sub:
        addr, kind, evidence = int(sub[1] or sub[2], 16), "function", "address label"
    else:
        return None
    if kind != "data" and addr not in functions:
        return None
    return kind, addr, evidence


def resolve(name, image, imports, functions, manual):
    record = identify(name, imports, functions, manual)
    if not record:
        return None
    kind, addr, evidence = record
    seg = image.seg_for(addr)
    if not addr or seg is None:
        return None
    if kind != "data" and not seg.flags & 1:
        return None
    return kind, addr, evidence


def undefined(obj):
    """Only strong undefined symbols used by surviving relocations."""
    used = {rel.sym for entries in obj.relocs.values() for rel in entries}
    return {s.name for s in obj.symbols if s.index in used and s.bind == 1 and not s.shndx}


def write_csv(path, rows):
    with path.open("w", encoding="utf8", newline="") as out:
        csv.writer(out, lineterminator="\n").writerows(rows)


def internal_bindings(needed, defined, path):
    """Select reviewed external C++ names with an actual compiled body in this link."""
    result = {}
    with path.open(encoding="utf8", newline="") as src:
        for row in csv.DictReader(src):
            name, target = row["reference"], row["implementation"]
            if name not in needed:
                continue
            if name in result or not all(re.fullmatch(r"[a-zA-Z_][a-zA-Z0-9_]*", n)
                                         for n in (name, target)):
                raise ValueError(f"duplicate or invalid internal binding for {name}")
            if target not in defined:
                raise ValueError(f"missing compiled implementation for {name}: {target}")
            result[name] = target
    return result


def symbol_locations(obj, kind):
    # The combined object exceeds the 16-bit ELF section index limit. Resolve
    # SHN_XINDEX via the parallel SHT_SYMTAB_SHNDX table before comparing bodies.
    tab = next(s for s in obj.sections if s.type == objdiff.SHT_SYMTAB)
    extra = next((s.data for s in obj.sections if s.type == 18 and s.link == tab.index), None)
    result = {}
    for sym in obj.symbols:
        # LLD emits STT_NOTYPE for symbol-plus-offset expressions.
        if not sym.bind or not sym.shndx or (sym.type != kind and not (kind == 1 and sym.type == 0)):
            continue
        index = sym.shndx
        if index == 0xffff:
            if extra is None or len(extra) < (sym.index + 1) * 4:
                raise ValueError(f"missing extended section index for {sym.name}")
            index = struct.unpack_from("<I", extra, sym.index * 4)[0]
        elif index >= 0xff00:
            continue
        if index < len(obj.sections) and (kind == 1 or obj.sections[index].flags & objdiff.SHF_EXECINSTR):
            result[sym.name] = (index, sym.value)
    return result


def code_symbols(obj):
    return symbol_locations(obj, 2)


def combine(out, link, data_targets, rebuilt, nested):
    raw = out / "unbound.o"
    if link("partial", ["-r", "@objects.rsp", "-o", raw.name])[0]:
        return None
    obj = objdiff.ElfObject.load(str(raw))
    needed = undefined(obj)
    bindings = internal_bindings(needed, code_symbols(obj),
                                 Path(__file__).with_name("internal_symbols.csv"))
    args = []
    records, externals = [], set()
    selected = needed & initializers.manifest().keys()
    methods = {}
    if (selected or any(n.startswith("_ZTV") for n in needed)
            or any(0x1474000 <= a < 0x1518000 for a in data_layout.addresses(needed).values())):
        with closing(sqlite3.connect(Path(db.DB_PATH).as_uri() + "?mode=ro", uri=True)) as conn:
            extra_tables = pointees.table_targets(conn, selected, initializers.manifest()) - needed
            records, externals = data_layout.table_plan(
                needed | extra_tables, code_symbols(obj), conn, IMAGE_SHA256, data_targets)
        if records:
            data_layout.emit_tables(records, out / "tables.o")
            args.append("tables.o")
    for name, addr in data_layout.addresses(symbol_locations(obj, 1)).items():
        data_targets.setdefault(addr, name)
    for name, addr in data_layout.addresses(needed).items():
        data_targets.setdefault(addr, name)
    inputs = "@objects.rsp"
    if selected:
        with closing(sqlite3.connect(Path(db.DB_PATH).as_uri() + "?mode=ro", uri=True)) as conn:
            plan, refs, expose = initializers.plan(conn, selected, data_targets, obj, IMAGE_SHA256)
            methods = pointees.expand(conn, refs, plan)
        # Vocabulary discovery uses sets. Keep object layout independent of hash order.
        rebuilt.update(sorted(plan.items(), key=lambda item: item[1][0]))
        nested.update(refs)
        if expose:
            (out / "handlers.txt").write_bytes("".join(n + "\n" for n in sorted(expose)).encode())
            inputs = "visible.o"
            objcopy = build.find_tool("llvm-objcopy")
            if not objcopy:
                raise ValueError("llvm-objcopy required to bind local initializer handlers")
            subprocess.run([objcopy, "--globalize-symbols=handlers.txt",
                            raw.name, inputs], cwd=out, check=True)
        data_layout.emit_initializers(rebuilt, out / "defaults.o", "rebuilt")
        args.append("defaults.o")
        write_csv(out / "rebuilt.csv", [("symbol", "recipe", "bytes", "pointers"),
                  *((n, methods[n] if n in methods else initializers.manifest()[n][3], len(data), len(ptr))
                    for n, (_, _, data, ptr) in rebuilt.items())])
        print(f"Generated {len(rebuilt)} initializers, exposed {len(expose)} local handlers")
    labels, existing, storage = data_layout.storage(obj, needed | nested, out)
    args.extend(storage)
    del obj
    partial = out / "combined.o"
    if not bindings and not labels and not records and not rebuilt:
        raw.replace(partial)
        return needed
    # Function aliases use compiled symbols. Interior data names use owner-relative offsets.
    (out / "storage.rsp").write_bytes("".join(a + "\n" for a in args).encode())
    (out / "internal.rsp").write_bytes("".join(
        f"--defsym={name}={target}\n" for name, target in bindings.items()).encode())
    (out / "input.rsp").write_bytes((inputs + "\n").encode())
    if link("internal", ["-r", inputs, "@internal.rsp", "@storage.rsp", "-o", partial.name])[0]:
        return None
    obj = objdiff.ElfObject.load(str(partial))
    locations = code_symbols(obj)
    for name, target in bindings.items():
        if target not in locations or locations.get(name) != locations[target]:
            raise ValueError(f"{name} did not bind to the compiled definition of {target}")
    rows = data_layout.verify_storage(obj, labels, existing, symbol_locations(obj, 1))
    write_csv(out / "storage.csv", [("symbol", "address", "owner", "offset"), *rows])
    print(f"Verified {len(rows)} BSS labels including {len(existing)} owner aliases")
    tables = data_layout.verify_tables(obj, records, symbol_locations(obj, 1))
    write_csv(out / "tables.csv", [("symbol", "address", "table", "bytes"), *tables])
    print(f"Verified {len(tables)} labels on {len(records)} reconstructed tables")
    remaining = undefined(obj)
    if rebuilt:
        defined = symbol_locations(obj, 1)
        pointees.verify_linked(obj, rebuilt, defined)
    table_names = {r[0] for r in tables}
    expected = ((needed | nested) - rebuilt.keys() - bindings.keys() - labels.keys() - table_names) | externals

    def status(name):
        if name in remaining:
            return "external"
        if name in table_names:
            return "table"
        if name in rebuilt:
            return methods[name]
        if name in labels:
            return "storage"
        raise ValueError(f"unclassified initializer target {name}")

    write_csv(out / "pointees.csv", [("symbol", "status"),
              *((n, status(n)) for n in sorted(nested))])
    if remaining != expected:
        raise ValueError("unexpected change to unresolved symbols during internal linking")
    print(f"Verified {len(bindings)} internal bindings to {len(set(bindings.values()))} bodies")
    return remaining


def audit(objects, out, linker, image_path=None, provider_paths=(), check_components=False):
    """Run both checks on exactly the supplied objects, with no directory globbing."""
    def link(label, args):
        result = subprocess.run([linker, "--no-demangle", "--error-limit=0", *args],
                                cwd=out, text=True, capture_output=True)
        log = result.stdout + result.stderr
        (out / (label + ".log")).write_bytes(log.encode())
        if result.returncode:
            print(label, "failed, see", out / (label + ".log"))
        return result.returncode, log

    rsp = out / "objects.rsp"
    rsp.write_bytes("".join(f'"{p.resolve().as_posix()}"\n' for p in objects).encode())
    data_targets = {}
    rebuilt, nested = {}, set()
    needed = combine(out, link, data_targets, rebuilt, nested)
    if needed is None:
        return 1
    catalog_rows = providers.manifest()
    plan = {n: catalog_rows[n] for n in sorted(needed & catalog_rows.keys())}
    platform = set()
    if plan or provider_paths:
        with closing(sqlite3.connect(Path(db.DB_PATH).as_uri() + "?mode=ro", uri=True)) as conn:
            providers.validate(conn, plan, IMAGE_SHA256)
            index = catalog(conn)
            platform = needed & index[0].keys()
            for name, (addr, _, _, _) in plan.items():
                record = identify(name, *index)
                if not record or record[1] != addr or record[0] not in ("function", "method"):
                    raise ValueError(f"unverified external address for {name}")
    targets = {v[3] for v in plan.values()}
    source = providers.normalize(out, plan)
    source, supplied = providers.link_objects(out, link, source, provider_paths, targets | platform, code_symbols)
    needed = (needed - plan.keys()) | targets
    if supplied:
        actual = undefined(objdiff.ElfObject.load(str(out / source)))
        if ((targets | platform) - actual) != supplied:
            raise ValueError("unexpected provider symbol resolution")
        needed = actual
    write_csv(out / "supplied.csv", [("symbol",), *((n,) for n in sorted(supplied))])
    write_csv(out / "provider-bindings.csv", [
        ("reference", "address", "module", "kind", "target", "binding"),
        *((n, hex(a), m, k, t, "object" if t in supplied else "import" if k != "func" else "external")
          for n, (a, m, k, t) in plan.items())])
    print(f"Mapped {len(plan)} references to {len(targets)} interfaces, {len(supplied)} supplied")
    # Keep only diagnostics. The probe lacks an OS loader, runtime and image data.
    with tempfile.TemporaryDirectory(dir=out) as tmp:
        args = ["--no-undefined", source, "-o", str(Path(tmp) / "probe.elf")]
        status, log = link("standalone", args)
        missing = set(ERROR.findall(log))
        print(f"Standalone: {len(missing)} distinct undefined symbols")
        write_csv(out / "undefined.csv", [["symbol"]] + [[n] for n in sorted(missing)])
        if check_components:
            from . import dependency_graph
            dependency_graph.check(out, link, source, missing, code_symbols)
        if not image_path:
            return int(bool(status))
        # LLD synthesizes the hidden DSO handle for the final executable.
        if "__dso_handle" not in missing:
            needed.discard("__dso_handle")
        if missing != needed:
            print("Relocations disagree with standalone diagnostics:", sorted(missing ^ needed)[:10])
            return 1
        if status and (not missing or any("error:" in line and not ERROR.search(line)
                                         for line in log.splitlines())):
            return 1
        image = sceelf.SceElf(str(image_path))
        if hashlib.sha256(image.data).hexdigest() != IMAGE_SHA256:
            raise ValueError("wrong image for this address map")
        initializers.verify_image(image, rebuilt, data_targets)
        with closing(sqlite3.connect(Path(db.DB_PATH).as_uri() + "?mode=ro", uri=True)) as conn:
            tables = catalog(conn)
            records, initialized = data_layout.initializers(image, conn, needed - nested, Path(tmp), data_targets)
        write_csv(out / "initializers.csv",
                  [("symbol", "address", "region", "observed_bytes", "relative_pointers", "rebound", "import"),
                   *records])
        if initialized:
            args.insert(2, str(Path(tmp) / "initial.o"))
            needed -= initialized
        print(f"Verified {len(initialized)} local initializer windows")
        slots = {r[0]: r[-1] for r in records if r[-1]}
        rows = [["symbol", "dependency", "address", "evidence"]]
        definitions = []
        addresses = {}
        external_code = {}
        for name in sorted(needed):
            item = resolve(name, image, *tables)
            if item is None:
                rows.append([name, "unknown", "", ""])
                continue
            kind, addr, evidence = item
            if name in slots:
                kind, evidence = "import slot", slots[name]
            addresses[name] = addr
            if kind in ("function", "method", "import"):
                external_code[name] = addr
            definitions.append(f"--defsym={name}={addr:#x}\n")
            rows.append([name, kind, hex(addr), evidence])
        write_csv(out / "dependencies.csv", rows)
        print("Original-image dependencies:", dict(collections.Counter(r[1] for r in rows[1:])))
        if len(definitions) != len(needed):
            print("Unresolved:", [r[0] for r in rows if r[1] == "unknown"][:20])
            return 1
        (out / "addresses.rsp").write_bytes("".join(definitions).encode())
        # Place the probe above the original image, keeping PC-relative relocations in range.
        result, _ = link("image", ["--emit-relocs", "-Ttext=0x2000000", "@addresses.rsp", *args])
        if result == 0:
            for name, (addr, _, kind, target) in plan.items():
                if target in supplied:
                    continue
                if kind == "thunk":
                    code = image.read(addr, 5)
                    if len(code) != 5 or code[0] != 0xe9:
                        raise ValueError(f"invalid import thunk {name}")
                    addr += 5 + struct.unpack_from("<i", code, 1)[0]
                if external_code.get(target) != addr:
                    raise ValueError(f"provider address mismatch for {name}")
            sites = providers.verify(Path(tmp) / "probe.elf", addresses, external_code)
            print(f"Verified {sites} relocations to {len(external_code)} external code symbols")
            print("Image-backed relocation check passed. Standalone result is separate.")
        return int(bool(result))


def selftest():
    from types import SimpleNamespace
    executable = SimpleNamespace(flags=5)
    image = SimpleNamespace(seg_for=lambda a: executable if 0 < a < 0x3000 else None)
    def lookup(name):
        return resolve(name, image, {"example": 16}, {16, 32}, {"method": (32, "xref")})
    assert lookup("example")[1] == 16
    assert lookup("method")[1] == lookup("_Z11sub_0000020v")[1] == 32
    assert lookup("_Z11sub_0000020f")[1] == 32
    assert lookup("g_002abc")[1] == 0x2abc
    for name in ("g_0", "vt_004000", "unknown", "sub_0000030", "fake=sub_0000020"):
        assert lookup(name) is None
    executable.flags = 6
    assert lookup("example") is None
    assert ERROR.findall("error: undefined hidden symbol: g_0010\n") == ["g_0010"]
    print("link-audit selftest passed")
    return 0


def legacy_math(cc, flags, objects, out):
    """Provide the scalar runtime operations left out of line by Clang 3.8."""
    source = Path(__file__).with_name("link_math.cpp")
    obj = out / "link_math.o"
    ok, err = build.compile_one(cc, str(source), str(obj), flags)
    if not ok:
        raise SystemExit(err)
    objects.append(obj)


def runtime_objects(cc, flags, out):
    """Build separate target objects so runtime code stays outside the recovered corpus."""
    objects = []
    for path in sorted(Path(__file__).with_name("runtime").glob("*.cpp")):
        obj = out / ("runtime-" + path.stem + ".o")
        ok, err = build.compile_one(cc, str(path), str(obj), flags)
        if not ok:
            raise SystemExit(err)
        objects.append(obj)
    return objects


HOST_UNITS = ("linux_host", "memory_files", "host_environment", "linux_threads",
              "linux_sync", "linux_semaphores", "linux_events", "linux_rtc")


def host_objects(cc, flags, out):
    """Compile the explicit x86-64 Linux component profile, without host libc."""
    objects = []
    for name in HOST_UNITS:
        path = Path(__file__).with_name(name + ".cpp")
        obj = out / (name + ".o")
        if name.startswith("linux_"):
            subprocess.run([cc, "-target", "x86_64-unknown-linux-gnu", "-O2",
                            "-std=c++11", "-ffreestanding", "-fno-exceptions",
                            "-ffunction-sections", "-c", str(path), "-o", str(obj)], check=True)
        else:
            # Isolate tables from unrelated allocated data during component GC.
            ok, err = build.compile_one(cc, str(path), str(obj), [*flags, "-fdata-sections"])
            if not ok:
                raise SystemExit(err)
        objects.append(obj)
    return objects


def run(args):
    if args.selftest:
        return selftest()
    host = getattr(args, "linux_components", False)
    if host and args.no_runtime:
        raise SystemExit("--linux-components requires the freestanding runtime")
    cc = build.find_tool(args.cc or "clang++")
    linker = build.find_tool("ld.lld")
    if not cc or not linker or args.jobs < 1:
        raise SystemExit("Require clang++, ld.lld and a positive job count")
    compiler, version = build.clang_version(cc)
    flags = build.flags_for(version)
    src = Path(build.SRC)
    sources = sorted(src.rglob("*.cpp"))
    if not sources:
        raise SystemExit("No translation units")
    root = Path(db.ROOT) / "build" / "link-audit"
    root.mkdir(exist_ok=True, parents=True)
    out = Path(tempfile.mkdtemp(dir=root))
    print(compiler, out, flush=True)
    objects = [out / "obj" / p.relative_to(src).with_suffix(".o") for p in sources]

    def compile_pair(pair):
        source, obj = pair
        return build.compile_one(cc, str(source), str(obj), flags)

    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        results = pool.map(compile_pair, zip(sources, objects))
        errors = [(str(p.relative_to(src)), msg) for p, (ok, msg) in zip(sources, results) if not ok]
    write_csv(out / "compile-errors.csv", [("file", "diagnostic"), *errors])
    print(f"{len(sources)} translation units, {len(errors)} compilation failures")
    if errors:
        return 1
    if version == (3, 8):
        legacy_math(cc, flags, objects, out)
    runtime = [] if args.no_runtime else runtime_objects(cc, flags, out)
    if host:
        runtime.extend(host_objects(cc, flags, out))
    return audit(objects, out, str(Path(linker).resolve()), args.image, [*args.provider, *runtime],
                 args.check_components)
