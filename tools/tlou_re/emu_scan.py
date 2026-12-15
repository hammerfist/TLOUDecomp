"""Read-only differential surveys using objects from a local link audit."""
from collections import Counter, defaultdict
from concurrent.futures import ProcessPoolExecutor
from contextlib import closing
import csv
import hashlib
from pathlib import Path
import sqlite3
import tempfile

from . import db, emu, link_audit, sceelf


FIELDS = ("address", "file", "size", "verdict", "seeds", "conclusive", "returned",
          "coverage", "category", "instruction_budget_hits", "object_sha256")


def database():
    con = sqlite3.connect(Path(db.DB_PATH).as_uri() + "?mode=ro", uri=True)
    con.row_factory = sqlite3.Row
    return con


def distribute(rows, jobs):
    """Keep a TU in one worker. Larger inputs tend to take longer."""
    groups = defaultdict(list)
    for address, source, size in rows:
        groups[source].append((address, source, size))
    batches = [[] for _ in range(min(jobs, len(groups)))]
    loads = [0] * len(batches)
    def cost(group):
        return sum(100 + min(2000, size) for _, _, size in group)
    for group in sorted(groups.values(), key=cost, reverse=True):
        index = loads.index(min(loads))
        batches[index].extend(group)
        loads[index] += cost(group)
    return batches


def object_path(root, source):
    rel = Path(source).relative_to("src")
    if ".." in rel.parts or rel.suffix != ".cpp":
        raise ValueError(f"invalid source path {source}")
    return root / rel.with_suffix(".o")


def scan(batch, directory, image, seeds, report):
    elf = sceelf.SceElf(str(image))
    if hashlib.sha256(elf.data).hexdigest() != link_audit.IMAGE_SHA256:
        raise ValueError("wrong reference image for these addresses")
    with closing(database()) as con, report.open("x", encoding="utf8", newline="") as fp:
        h = emu.Harness(con, elf, seeds)
        writer = csv.writer(fp, lineterminator="\n")
        writer.writerow(FIELDS)
        last = None
        for address, source, size in batch:
            if source != last:
                obj = object_path(directory, source)
                digest = hashlib.sha256(obj.read_bytes()).hexdigest()
                h._objs.clear()
                h.index_object(source, str(obj))
                last = source
            r = h.test(address)
            # Omit signatures, memory contents and divergence strings.
            writer.writerow((hex(address), source, size, r.verdict, r.seeds, r.conclusive,
                             r.returned, round(r.coverage, 6), r.category, r.budget, digest))
            fp.flush()


def combine(parts, out, expected):
    rows = {}
    for part in parts:
        with part.open(encoding="utf8", newline="") as fp:
            for row in csv.DictReader(fp):
                address = int(row["address"], 16)
                if address in rows or row.get("object_sha256") is None:
                    raise ValueError("duplicate or incomplete survey row")
                rows[address] = row
    if set(rows) != expected:
        raise ValueError("incomplete survey")
    with out.open("x", encoding="utf8", newline="") as fp:
        writer = csv.DictWriter(fp, FIELDS, lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows[a] for a in sorted(rows))
    return Counter(row["verdict"] for row in rows.values())


def cmd(args):
    if args.jobs < 1 or args.seeds < 1 or args.limit < 0:
        raise SystemExit("use positive jobs and seeds, and a nonnegative limit")
    audit = Path(args.audit).resolve()
    directory = audit / "obj"
    if (audit / "compile-errors.csv").read_text().splitlines() != ["file,diagnostic"]:
        raise SystemExit("the selected audit has compilation failures")
    requested = set(args.addrs)
    with closing(database()) as con:
        rows = [tuple(r) for r in con.execute(
            "SELECT addr,source_file,size FROM v_functions WHERE status='reconstructed' "
            "AND verification='compiles' AND kind IN ('func','thunk') ORDER BY source_file,addr")
            if r[1] and (not args.file or args.file in r[1]) and (not requested or r[0] in requested)]
    if not rows or requested - {row[0] for row in rows}:
        raise SystemExit("no matching selection or address outside the compiles-only set")
    rows = rows[:args.limit or None]
    for src in {row[1] for row in rows}:
        if not object_path(directory, src).is_file():
            raise SystemExit(f"missing audit object for {src}")
    batches = distribute(rows, args.jobs)
    out = Path(tempfile.mkdtemp(prefix="survey-", dir=audit))
    parts = [out / f"worker-{i}.csv" for i in range(len(batches))]
    print(f"Surveying {len(rows)} functions with {len(parts)} workers in {out}", flush=True)
    image = Path(args.image or db.ELF_PATH).resolve()
    with ProcessPoolExecutor(max_workers=len(parts)) as pool:
        tasks = [pool.submit(scan, batch, directory, image, args.seeds, part)
                 for batch, part in zip(batches, parts)]
        for task in tasks:
            task.result()
    counts = combine(parts, out / "survey.csv", {row[0] for row in rows})
    print("Read-only survey", dict(counts))
