#!/usr/bin/env python3
"""Drive headless Ghidra for the project (see docs/ghidra.md).

  python tools/ghidra/ghidra_run.py import [--fresh]     convert ELF + export DB + create project (~1 min)
  python tools/ghidra/ghidra_run.py sync                 re-export DB, re-apply names/comments to the project,
                                                         and delete exported .c files whose function label changed
  python tools/ghidra/ghidra_run.py decomp [--tu LO-HI | --game | ADDR ...] [--force] [--retry-failed]
                                         [--threads N] [--timeout S] [--batch N]
                                                         decompile into analysis/ghidra/decomp/ (resumable:
                                                         functions with an existing .c are skipped)
  python tools/ghidra/ghidra_run.py status

Only one Ghidra process may hold the project at a time; a lock file (analysis/ghidra/run.lock) serialises runs.
Everything written lives under analysis/ghidra/ (git-ignored).  CUSA00552/ is only read.
"""
from __future__ import annotations

import argparse
import os
import re
import shutil
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
OUT = os.path.join(ROOT, "analysis", "ghidra")
EXP = os.path.join(OUT, "db_export")
PROJ_DIR = os.path.join(OUT, "project")
PROJ_NAME = "TLOU"
PROGRAM = "eboot_ghidra.elf"
DECOMP = os.path.join(OUT, "decomp")
GHIDRA = os.environ.get("GHIDRA_INSTALL_DIR", r"C:\Users\Acek\Tools\ghidra_12.2_PUBLIC")
JAVA_HOME = os.environ.get("TLOU_JAVA_HOME", r"C:\Program Files\Eclipse Adoptium\jdk-25.0.5.10002-hotspot")
GAME_TU_MAX = 1584
GAME_END = 0xCD1D90


def env():
    e = dict(os.environ)
    home = os.path.join(OUT, "home")
    # Ghidra's settings/OSGi cache must not live in %APPDATA%: under a packaged (MSIX) parent process that
    # path is virtualised, Java canonicalises it to the package LocalCache and Felix aborts with
    # "The data file must be inside the data dir".
    e["XDG_CONFIG_HOME"] = os.path.join(home, "config")
    e["XDG_CACHE_HOME"] = os.path.join(home, "cache")
    e.setdefault("JAVA_HOME", JAVA_HOME)
    e.setdefault("GHIDRA_HEADLESS_MAXMEM", "8G")
    for k in ("XDG_CONFIG_HOME", "XDG_CACHE_HOME"):
        os.makedirs(e[k], exist_ok=True)
    return e


class Lock:
    def __init__(self):
        self.path = os.path.join(OUT, "run.lock")

    def __enter__(self):
        os.makedirs(OUT, exist_ok=True)
        try:
            fd = os.open(self.path, os.O_CREAT | os.O_EXCL | os.O_WRONLY)
        except FileExistsError:
            sys.exit("another Ghidra run holds %s (delete it if that run is dead)" % self.path)
        os.write(fd, ("%d %s\n" % (os.getpid(), time.strftime("%Y-%m-%dT%H:%M:%S"))).encode())
        os.close(fd)
        return self

    def __exit__(self, *exc):
        os.remove(self.path)


def headless(args, log_name):
    cmd = [os.path.join(GHIDRA, "support", "analyzeHeadless.bat"), PROJ_DIR, PROJ_NAME] + args + [
        "-scriptPath", HERE, "-log", os.path.join(OUT, log_name + ".log")]
    out = os.path.join(OUT, log_name + ".out")
    t0 = time.time()
    with open(out, "w", encoding="utf-8", errors="replace") as fh:
        p = subprocess.run(cmd, env=env(), stdout=fh, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL)
    text = open(out, encoding="utf-8", errors="replace").read()
    for line in text.splitlines():
        if ".java>" in line or "ERROR" in line or "REPORT:" in line:
            print("  " + line.strip())
    print("headless %s: exit %d in %.0fs (full output %s)" % (log_name, p.returncode, time.time() - t0,
                                                              os.path.relpath(out, ROOT)))
    if p.returncode != 0 or "ERROR Abort" in text:
        sys.exit(1)


def prepare():
    subprocess.run([sys.executable, os.path.join(HERE, "prepare.py")], check=True)


def read_functions():
    rows = []
    with open(os.path.join(EXP, "functions.tsv"), encoding="utf-8") as fh:
        for line in fh:
            p = line.rstrip("\n").split("\t")
            rows.append((int(p[0], 16), int(p[1]), p[2], int(p[3]) if p[3] else None, p[4]))
    return rows


def is_game(r):
    a, size, kind, tu, label = r
    if kind == "plt":
        return False
    return (tu is not None and 0 <= tu <= GAME_TU_MAX) or (tu is None and a < GAME_END)


def path_for(a, ext):
    h = "%07x" % a
    return os.path.join(DECOMP, h[:3], h + ext)


HDR_RE = re.compile(r"machine decompilation of (\S+) @ 0x([0-9a-f]+)")


def cmd_import(a):
    if os.path.exists(os.path.join(PROJ_DIR, PROJ_NAME + ".gpr")):
        if not a.fresh:
            sys.exit("project exists; use `sync` to update it, or `import --fresh` to rebuild it")
        shutil.rmtree(os.path.join(PROJ_DIR, PROJ_NAME + ".rep"), ignore_errors=True)
        os.remove(os.path.join(PROJ_DIR, PROJ_NAME + ".gpr"))
    os.makedirs(PROJ_DIR, exist_ok=True)
    prepare()
    with Lock():
        headless(["-import", os.path.join(OUT, PROGRAM), "-noanalysis", "-processor", "x86:LE:64:default",
                  "-cspec", "gcc", "-postScript", "TlouSetup.java", EXP], "import")


def cmd_sync(a):
    prepare()
    with Lock():
        headless(["-process", PROGRAM, "-noanalysis", "-postScript", "TlouSetup.java", EXP], "sync")
    labels = {r[0]: r[4] for r in read_functions()}
    stale = 0
    if os.path.isdir(DECOMP):
        for d in os.listdir(DECOMP):
            dd = os.path.join(DECOMP, d)
            if not os.path.isdir(dd):
                continue
            for fn in os.listdir(dd):
                if not fn.endswith(".c"):
                    continue
                p = os.path.join(dd, fn)
                with open(p, encoding="utf-8", errors="replace") as fh:
                    m = HDR_RE.search(fh.read(300))
                if m and labels.get(int(m.group(2), 16)) != m.group(1):
                    os.remove(p)
                    stale += 1
    print("removed %d stale decompilations (label changed); re-run `decomp` to refresh them" % stale)


def cmd_decomp(a):
    funcs = read_functions()
    if a.addrs:
        want = {int(x, 16) for x in a.addrs}
        sel = [r for r in funcs if r[0] in want]
    elif a.tu:
        lo, _, hi = a.tu.partition("-")
        lo, hi = int(lo), int(hi or lo)
        sel = [r for r in funcs if r[3] is not None and lo <= r[3] <= hi and r[2] != "plt"]
    elif a.game:
        sel = [r for r in funcs if is_game(r)]
    else:
        sys.exit("choose --tu LO-HI, --game, or addresses")
    todo = []
    for r in sel:
        if not a.force and os.path.exists(path_for(r[0], ".c")):
            continue
        if not a.force and not a.retry_failed and os.path.exists(path_for(r[0], ".err")):
            continue
        todo.append(r)
    # biggest first balances the thread pool and surfaces timeouts early
    todo.sort(key=lambda r: -r[1])
    print("%d selected, %d to decompile" % (len(sel), len(todo)))
    if not todo:
        return
    os.makedirs(DECOMP, exist_ok=True)
    with Lock():
        for i in range(0, len(todo), a.batch):
            chunk = todo[i:i + a.batch]
            tf = os.path.join(OUT, "todo.txt")
            with open(tf, "w") as fh:
                fh.write("".join("%x\n" % r[0] for r in chunk))
            print("batch %d..%d of %d" % (i, i + len(chunk), len(todo)))
            headless(["-process", PROGRAM, "-noanalysis", "-readOnly", "-postScript", "TlouDecompile.java", tf,
                      DECOMP, str(a.timeout), str(a.threads)], "decomp")


def cmd_status(a):
    funcs = read_functions()
    game = [r for r in funcs if is_game(r)]
    ok = sum(os.path.exists(path_for(r[0], ".c")) for r in game)
    bad = sum(os.path.exists(path_for(r[0], ".err")) for r in game)
    print("game functions %d: %d decompiled, %d failed, %d not attempted" % (len(game), ok, bad, len(game) - ok - bad))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("import")
    p.add_argument("--fresh", action="store_true")
    p.set_defaults(fn=cmd_import)
    sub.add_parser("sync").set_defaults(fn=cmd_sync)
    p = sub.add_parser("decomp")
    p.add_argument("addrs", nargs="*")
    p.add_argument("--tu")
    p.add_argument("--game", action="store_true", help="all game/engine functions (TUs 0-%d)" % GAME_TU_MAX)
    p.add_argument("--force", action="store_true")
    p.add_argument("--retry-failed", action="store_true")
    p.add_argument("--threads", type=int, default=max(1, (os.cpu_count() or 4) // 2))
    p.add_argument("--timeout", type=int, default=90)
    p.add_argument("--batch", type=int, default=20000)
    p.set_defaults(fn=cmd_decomp)
    sub.add_parser("status").set_defaults(fn=cmd_status)
    a = ap.parse_args()
    a.fn(a)


if __name__ == "__main__":
    main()
