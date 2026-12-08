# Ghidra as a second-opinion decompiler

Ghidra 12.2 (headless) runs over the image with the project database as its source of truth: function
starts, bodies, names and pointers come from `db/tlou.sqlite`, not from Ghidra's own analysis.  Its C
output is exported once per function and shown by `tlou.py ghidra ADDR`.

**Rule: Ghidra output is evidence, not source.**  It is a machine decompilation.  Never copy names,
types, signatures or structure layouts from it, never record a function as `decompiled`/`reconstructed`
on its strength, and never cite it as a `name_source`.  Use it to read control flow and arithmetic
faster, then verify every statement against `tlou.py disasm` (and `abi`, `objdiff`, `build`).
Identifiers in it are either database names (shown with `::` replaced by `_`, e.g.
`FixedSizeHeap__Init`), placeholders (`sub_XXXXXXX`, `g_XXXXXXX`), import names, or Ghidra
inventions (`param_1`, `uVar3`, `iRam...`, `UNK_...`).

## Daily use

```
python tools/tlou.py ghidra 0xc64ad0        # decompilation of the function containing the address
python tools/tlou.py ghidra --status        # export coverage (game / corelib / libraries)
```

Files: `analysis/ghidra/decomp/<first 3 hex digits>/<addr7>.c`; a failure leaves `<addr7>.err` with the
decompiler's message.  Everything under `analysis/` is git-ignored and regenerated from the user's own
copy of the executable.

## Setup and regeneration

All steps go through `tools/ghidra/ghidra_run.py`; only one Ghidra process may hold the project, a lock
file `analysis/ghidra/run.lock` serialises runs (delete it only if no `java` process is running).

| Command | What it does | Time |
|---|---|---|
| `ghidra_run.py import [--fresh]` | `prepare.py` + create project `analysis/ghidra/project/TLOU` + `TlouSetup.java` | ~2 min |
| `ghidra_run.py sync` | re-export the DB, re-apply names/comments/noreturn (idempotent), delete `.c` files whose function label changed | ~1.5 min |
| `ghidra_run.py decomp --tu 1472-1530` | decompile a TU range | seconds |
| `ghidra_run.py decomp --game` | all game/engine functions (TUs 0-1584 plus the `nofde` starts below 0xcd1d90; libraries skipped) | ~4 min |
| `ghidra_run.py decomp ADDR... [--force]` | single functions | seconds |
| `ghidra_run.py status` | short coverage line | |

`decomp` is resumable: functions with an existing `.c` are skipped, `.err` functions are skipped unless
`--retry-failed` (use a larger `--timeout`, default 90 s).  `--force` redoes everything selected.
Defaults: half the logical CPUs as decompiler threads (`--threads`), 8 GB Java heap
(`GHIDRA_HEADLESS_MAXMEM`).  After agents have added many names, run `sync` and then `decomp --game`
to refresh the files whose labels changed.

Environment handled by the driver:

* `JAVA_HOME` = the installed JDK 25; Ghidra at `C:/Users/Acek/Tools/ghidra_12.2_PUBLIC`
  (override with `GHIDRA_INSTALL_DIR` / `TLOU_JAVA_HOME`).
* `XDG_CONFIG_HOME`/`XDG_CACHE_HOME` point to `analysis/ghidra/home/`.  Reason: when the parent process
  is the packaged (MSIX) Claude app, `%APPDATA%` is virtualised; Java canonicalises the OSGi cache path
  to the package's `LocalCache` and Felix aborts every script run with *"The data file must be inside
  the data dir"*.  Keeping Ghidra's settings inside the project avoids it.
* Scripts are plain Java `GhidraScript`s (compiled by Ghidra's OSGi bundle host).  PyGhidra is shipped
  but needs a pip install, so it is not used.

### How the image is loaded (`tools/ghidra/prepare.py`)

Ghidra's ELF loader does not understand `e_type` 0xFE10 (ET_SCE_DYNEXEC) or the SCE dynamic tables
(they live in the non-loaded SCE_DYNLIBDATA segment and use segment-relative offsets).  `prepare.py`
reads `CUSA00552/eboot.elf` (never modified) and writes `analysis/ghidra/eboot_ghidra.elf`, a copy with
exactly these changes:

1. `e_type` 0xFE10 -> 2 (ET_EXEC), so addresses stay absolute with image base 0.
2. Program headers: `LOAD r-x` (0x0), `SCE_RELRO` retyped to `PT_LOAD` (0x1474000, r--), `LOAD rw-`
   (0x1518000, memsz covers .bss) are kept; every other header (DYNAMIC, INTERP, TLS, SCE_PROCPARAM,
   GNU_EH_FRAME, SCE_DYNLIBDATA, SCE_COMMENT, SCE_LIBVERSION) becomes `PT_NULL`.
3. The 682 data-import slots (vtable/data slots bound to an imported function, e.g. `__cxa_pure_virtual`)
   are filled with the address of that import's PLT stub.  RELATIVE relocations need no patching: the
   file already holds the relocated values (checked: 72,645 of 72,645 slots equal their target).

It also exports TSVs to `analysis/ghidra/db_export/` so the Java scripts need no SQLite:
`functions.tsv` (addr, size, kind, tu, label, noreturn, comment), `pointers.tsv` (RELATIVE slots),
`strings.tsv`, `labels.tsv` (GOT/data-import slots, `g_XXXXXXX` for referenced .data/.bss/relro
addresses), `meta.tsv`.

Import: `-processor x86:LE:64:default -cspec gcc -noanalysis` (Ghidra's auto-analysis, including all
function-start discovery, never runs).  Blocks: `text` 0..0x1473db7 (r-x; also holds .rodata and
.eh_frame), `relro` 0x1474000.. (marked **read-only**, so loads from GOT-style slots fold to their
target), `data` 0x1518000..0x1c220af (rw, includes .bss), plus a synthetic 4 KB `tlou_traps` block at
0x1d00000 (see below) that is not part of the image.

### What `TlouSetup.java` applies

* pointer data at all 72,645 RELATIVE slots (vtables and function-pointer tables resolve);
* null-terminated strings at the DB's 27,950 string addresses plus ~1,000 empty strings `""` (the
  assert handler's 4th argument is usually one);
* labels: `__got_<import>` for PLT GOT slots, `__imp_<import>` for data imports, `g_XXXXXXX` for
  referenced globals;
* disassembly: flow from every DB function start, restricted to the DB function bodies, then repeated
  linear passes over undefined gaps until nothing changes (picks up switch-case blocks; flow from
  `jmp reg` is not followed).  About 17 KB in ~250 ranges stay undefined, all but one in library code
  (in-text jump tables / data); in game code only 0xc9fe8b (float constants inside a function body);
* one function per DB start (func/thunk/nofde/plt: 58,870) with the **exact FDE body range**;
  labels: curated name sanitised to `[A-Za-z0-9_]` (original in the plate comment as
  `db name: X [name_source]`), PLT stubs named after their import (`memset`, `nid_XXXX` if unresolved),
  otherwise `sub_XXXXXXX`; plate comment `db: addr size kind tu`;
* noreturn: known C/C++ runtime imports (`exit`, `__stack_chk_fail`, `_ZSt*_X*`, `__cxa_pure_virtual`,
  `scePthreadExit`, ...) and functions followed by `ud2` at a call site (the target emits ud2 after
  noreturn calls).  Only 10 functions qualify; the assert path is **not** noreturn;
* `int 0x41` (and the rare `int 0xfc` in libraries): see below.

Curated signatures from the database are **not** applied (they use project placeholder types).

## Coverage and timing (2026-12-08)

* Import + setup: ~40 s (TlouSetup ~60 s on a re-sync because of the convergent disassembly sweep).
* `decomp --game` (44,726 functions, 8 threads, timeout 300 s): **3.7 min** wall time; 44,724 exported.
  Biggest functions are scheduled first; one (0x8b4ac0) needs more than 90 s.
* Failures (`.err`): 0x4e0540 and 0x535ae0, `Low-level Error: Symbol offset is incompatible with
  VariableGroup` (a decompiler-internal stack-variable conflict; use the disassembly).
* Library code (TUs >= 1585, 13,501 functions) is deliberately not exported; it can be with
  `ghidra_run.py decomp ADDR...` or `--tu LO-HI` if an interface question needs it.

## What Ghidra gets right and wrong on this image

Observed on corelib (TUs 1472-1530) against `tlou.py disasm`:

* **Calling convention:** SysV x86-64 (gcc cspec) is correct.  Parameter counts are inferred per
  function from register use; types are guesses (`long *param_1`, `undefined4`).  A parameter that is
  never used is invisible, so the count can be short.  Return types: `void` vs value guessed from rax
  use; `bool`/`char` results are often right.
* **`this` pointer:** shown as `param_1` with field accesses as pointer arithmetic
  (`param_1[5]`, `*(uint *)(param_1 + 8)` = byte offset 0x40).  Read offsets from the disassembly.
* **Virtual calls:** rendered as `(**(code **)(*param_1 + 0x60))()`.  Ghidra frequently **drops the
  arguments** of indirect calls whose prototype it cannot know, including `this` when rdi still holds
  the caller's own argument (e.g. `sub_0c7f6a0`: the disasm shows `mov rdi,rbx` live at the call; the
  output shows no argument).  Always take arguments of indirect calls from the disassembly.
* **Virtual tail calls** (`jmp rax` / `jmp qword ptr [rax+disp]` after the epilogue) are reported as
  `WARNING: Could not recover jumptable ... Treating indirect jump as call` followed by
  `(*UNRECOVERED_JUMPTABLE)(args); return;`.  That is a tail call, not a switch; the arguments shown
  there are usually right because the registers are set just before the jump.
* **Function pointers in tables/data:** resolve to `sub_XXXXXXX`/names because pointers are typed
  (e.g. `VisitAllNodes(param_1 + 10, sub_0c7f700, &uStack_30)`).
* **Assert pattern:** `GetAssertHandler()` then `(*pcVar)(expr, file, func, "", line, 0)` is rendered
  well, strings included.
* **`int 0x41`:** SLEIGH models `INT n` as an indirect call through `swi(n)`.  Unpatched this printed
  `pcVar = (code *)swi(0x41); (*pcVar)();` and, worse, broke stack tracking for the rest of the function
  (phantom `*(puVar5 + -8) = 0xc64b38;` return-address stores, `register0x00000020` expressions).
  TlouSetup gives every INT a `CALL_OVERRIDE_UNCONDITIONAL` reference to a stub function
  `__trap_int41` (in the synthetic `tlou_traps` block, stack purge -8 so nothing is popped).  Output is
  now `swi(0x41); __trap_int41();` followed by the normal continuation.  **Both lines are one
  instruction** (`int 0x41`); it is a debug trap and execution continues after it (it is not
  noreturn, so code after the assert block is the real fall-through path).
* **Globals:** `g_XXXXXXX` labels only exist at addresses the DB saw referenced; neighbouring fields
  of the same global still appear as `iRam00000000xxxxxxx`/`DAT_...` (e.g. `_g_1aa4910` and
  `iRam0000000001aa4914` are fields of one array).  The leading `_` is Ghidra marking a typed
  overlap, not part of a name.
* **Switches:** game switches use PIC tables in .rodata (`movsxd [base+idx*4]; add; jmp`); the
  decompiler's own jump-table recovery reads them (rodata is in the read-only `text` block).  Library
  tables stored inside .text are mostly left undefined; check `.err` files and `switchD`-style output
  against the DB `jumptables` table.
* **TLS:** `fs:[0]` reads appear as `in_FS_OFFSET` expressions; offsets are TLS-block offsets
  (`tls_XXXX` in our convention).
* **Stack/locals:** locals are `uStack_30`-style or `local_XX`; struct temporaries are split into
  scalars.  Shrink-wrapped prologues and `push rax` stack adjusts are handled.
* **Inlined vector math:** VEX/AVX shows up as intrinsics-like `CONCAT`/`SUB` noise; trust the
  disassembly.
* **Noreturn:** because only 10 functions are marked, Ghidra may show code after a call that in fact
  never returns; conversely nothing is hidden by false noreturn marks.

## Files

* `tools/ghidra/prepare.py` - ELF conversion + DB export (read-only on DB and `CUSA00552/`).
* `tools/ghidra/TlouSetup.java` - applies the export to the Ghidra program (idempotent).
* `tools/ghidra/TlouDecompile.java` - multi-threaded decompile of a todo list into `decomp/`.
* `tools/ghidra/ghidra_run.py` - driver (import / sync / decomp / status).
* `tools/tlou_re/ghidra.py` - `tlou.py ghidra` (reads the export only).
* `analysis/ghidra/` - converted ELF, `db_export/`, `project/`, `decomp/`, logs (`*.out`, `*.log`),
  `home/` (Ghidra settings).  Git-ignored.
