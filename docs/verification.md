# Verification

How a reconstructed function earns each `verification` value, which tool supports
each step, and what those tools can and cannot prove.  The vocabulary is the one in
`docs/WORKFLOW.md`; this file is the detail behind it.

## The ladder

| verification | claim being made | evidence required | tool support today |
|---|---|---|---|
| `none` | nothing | - | - |
| `asm-reviewed` | the source was read against the disassembly instruction by instruction | reviewer's statement, `abi --check` shows no contradiction, `check` passes | `disasm`, `abi`, `check` |
| `compiles` | the source builds in the project build | a compiler run (not possible yet) | none - needs clang |
| `emulation-tested` | compiled code and original code behave the same on tested inputs | `tlou.py emu` verdict `pass` (policy below) | `emu` (`docs/emulation.md`) |
| `byte-matched` | compiled code is byte-identical to the original after relocation masking | `objdiff` reports `MATCH` (not `MATCH*`) | `objdiff` (ready, needs clang to produce objects) |

Each rung is strictly stronger evidence, but none is a proof of full equivalence
except `byte-matched`, and that only for the function's code - not for the data it
refers to.  Statuses may not outrun verification (`matched` needs `byte-matched`,
`equivalent` needs `emulation-tested`, `reconstructed` needs `compiles`); the `set`
command and `check` both enforce this.

No compiler is installed, so today everything stops at `asm-reviewed`.

## Tools

### `tlou.py abi ADDR... [--check "prototype"] [--check-db] [--depth N] [--json]`

Static calling-convention evidence from the machine code (module `tools/tlou_re/abi.py`,
the module docstring has the full method).  A forward dataflow over the function's
control-flow graph tracks, for rdi/rsi/rdx/rcx/r8/r9, xmm0-7, rax and r10, whether a
register may still hold its entry value, a call's leftover, or a value written inside
the function.

Reported per function:

* **int / float args `>= N`** - highest argument register read while it may still hold
  its entry value.  A lower bound on INTEGER / SSE *eightbytes*, not on C parameters.
  Each register shows the widths read and whether it was dereferenced.
* **forwarded?** - argument registers untouched at a call the tool cannot see into
  (indirect, import, variadic, beyond `--depth`).  Not counted.
* **stack args** - `[rbp+0x10...]` accesses (frame-pointer functions only).
* **return rax / xmm0** - what reaches each `ret`: `set` (written, unread: a dead store
  unless it is the return value), `set+used`, `call` (a callee's leftover), `entry`
  (never written).  Suggestive only.
* **al set before call** - call sites where rax is written and left unread before the
  call: the callee is variadic or unprototyped.
* **variadic** - `test al, al` on entry (the va_start register save area).
* **prologue, frame size, leaf**.

`--check` parses a C/C++ prototype (parameter classes INTEGER / SSE / unknown, void vs
non-void, `...`, `Class::method`) and prints `CONTRADICTION` (exit status 1), `WARNING`
or `NOTE` lines.  `--check-db` does the same with the signatures stored in the database.

Proves: when it says rcx is read before written, there is a path in the decoded
control-flow graph on which that happens.  A prototype with fewer INTEGER eightbytes is
then wrong unless the path is infeasible or the function is not ABI-conforming.

Does not prove: that a prototype is right.  "OK" means "not contradicted".  Known limits:

* path-insensitive (infeasible paths count);
* unused parameters are invisible; by-value structs, `this` and struct-return pointers
  make eightbytes differ from parameters (the checker downgrades to WARNING when the
  prototype has such slack);
* indirect jumps: PIC jump tables are decoded (pattern match, plus the database's
  `jumptables` table for tables stored inside `.text`); otherwise predecessor-less
  blocks are assumed to be the targets and the output says so;
* partial-register writes are treated as full writes (can hide a read, never invents one);
* stack arguments are only visible through rbp;
* `nofde` functions (hand-written assembly) may ignore the ABI entirely;
* return evidence cannot distinguish `void` from "returns what the callee returned".

### `tlou.py check [--stale-hours N] [--strict] [--src DIR]`

Bookkeeping linter (`tools/tlou_re/check.py`; the docstring lists every code).  Errors:
markers that are not function starts, duplicate markers, status >= decompiled without an
existing source file containing the marker, duplicate names, names without evidence
class, forbidden status/verification pairs, curated rows off a function start.
Warnings: source for a function the database still calls unanalyzed, stale claims,
malformed or dangling markers, `reconstructed` with only `asm-reviewed` (accepted by
`set`, but weaker than WORKFLOW.md asks for).  Exit status 1 on errors.

Proves: the database and `src/` agree about *which* functions have source and where.
Does not look inside function bodies at all.

### `tlou.py objdiff OBJECT [--func NAME=ADDR] [--sym NAME=ADDR] [--map FILE] [-v]`

Byte-matching verifier for ELF64 x86-64 relocatable objects (`tools/tlou_re/objdiff.py`).
Function symbols are mapped to original addresses by `--func`, by database name, or by
the `sub_XXXXXXX` placeholder.  For each one:

* sizes must be equal and every byte not covered by a relocation must be identical;
* each relocation's target is checked against what the original instruction refers to
  (database names, `sub_/g_/loc_` placeholders, import names, `--sym`, `--map`);
* `MATCH` - bytes identical and every relocation target verified;
  `MATCH*` - bytes identical, some targets unresolved (listed) - **not** sufficient for
  `byte-matched` until they are resolved, e.g. with `--sym`;
  `MISMATCH` - side-by-side instruction diff of the first differences.

Exit status 1 if anything mismatched or nothing was compared.

Further relocation checks (2026-12-16), used by `objdiff` and by `tlou.py build`:

* **Constant-pool entries** (`.LCPI` labels in `.rodata.cstN`): the constant's bytes must
  equal the bytes at the address the original instruction uses.
* **Vtables** (`_ZTV...`): the vtable is verified at the original address slot by slot (each
  relocated slot must resolve to the function the original slot points to, through
  `relptrs`; other bytes equal; the object's vtable may be a prefix of a longer original).
  A vtable of another source file is checked in that file's object.
* **Data the object defines** under a name that places it (`g_XXXXXXX`, a database name):
  the original must refer to that address; through a section symbol the containing data
  symbol is used when every plausible instruction encoding lands in the same one.
  Read-only data without relocations and without such a name is compared by content.

`tlou.py build` also resolves, for relocations no other rule places: (1) the global
function symbols that `@func` markers place in *other* source files of the tree (plus the
C1/D1 twin of a marked C2/D2 body, since the build compiles without constructor aliases);
(2) mangled names whose demangled form ends in a placeholder (`Class::sub_0c64d30(...)`)
or equals a database name held by one address.  Function-local entities and optimiser
pieces of globals (`g.2`) are never placed this way.  Every resolved target is still
checked against the original's, so a wrong resolution can only produce a MISMATCH.

Proves (on `MATCH`): the function's code is what the original compiler emitted, up to
link-time addresses, and all its references go to the same places.
Does not prove: that referenced data (constants, vtables, `.rodata` jump tables, string
contents other than SHF_STRINGS literals) is equal; that the function is in the right
translation unit or link order.  Not modelled: TLS relaxations, SHT_REL, SHN_XINDEX
symbols.  C++ mangled symbols need `--func`/`--map` unless the mangled name is recorded.

Tested only against objects written by `mkobj` (below).  The paths that need a real
compiler's output - section-symbol relocations, string-literal comparison, assembler-
resolved local branches, GOTPCREL(X) relaxation - are implemented but **unexercised**;
expect to fix things when the first clang object arrives.

### `tlou.py mkobj ADDR... -o build/FILE [--function-sections]`

Writes a relocatable object containing the *original* bytes of the given functions with
PLT32 / PC32 / GOTPCREL relocations re-created for direct calls and RIP-relative
references and those fields zeroed.  Purpose: objdiff's self-test, and a reference for
what a matching object looks like.  The output contains game code, so the command
refuses any path outside `build/` (git-ignored).  Never commit it.

### `tlou.py progress`

Regenerates `docs/PROGRESS.md` from the database: functions and bytes by status, by
verification, the status x verification matrix, by module, and claim counts.  No
timestamps; identical database state gives an identical file.

### Self-tests

    python tools/tlou.py abi --selftest        # synthetic machine code + prototype parser + checker
    python tools/tlou.py check --selftest      # temporary tree + in-memory database
    python tools/tlou.py progress --selftest
    python tools/tlou.py objdiff --selftest    # needs the image: mkobj -> 100% match -> corruptions detected

## Recommended routine

1. Before setting `decompiled` / `asm-reviewed`: `abi ADDR --check "<your prototype>"`.
   Resolve every CONTRADICTION; explain every WARNING in the notes.
2. Before reporting: `check` must exit 0.
3. Lead, after merges: `check --strict`, `abi --check-db`, `progress`.

## Plan once tooling is approved

Nothing below is installed; each item needs the owner's approval first.

### Stage 1 - clang (`compiles`, `byte-matched`)

* Needed: an LLVM/clang that targets `x86_64-scei-ps4` (or `x86_64-unknown-freebsd` as an
  approximation).  The original is orbis-clang with AVX enabled and frame pointers kept
  except in leaf functions; the build date string in the image is Sep 30 2020.  Exact
  byte matches will depend on getting close to that compiler version and its flags, which
  must be established experimentally on small functions first.
* Build: one object per reconstructed TU into `build/obj/`, `-c -ffunction-sections`.
  `compiles` = the object is produced without errors.
* Then `tlou.py objdiff build/obj/x.o`; `MATCH` -> `set --verification byte-matched
  --status matched`.  A follow-up could have objdiff write this itself (kept manual for now
  so that no tool can inflate status unattended).
* Expect to extend objdiff for whatever clang really emits (see "unexercised" above).

### Stage 2 - emulator library, e.g. unicorn (`emulation-tested`)

For functions that compile but do not byte-match:

1. Harness maps the original image (LOAD segments, relocations applied at base 0) and,
   separately, the linked reconstructed function, into two emulator instances.
2. Inputs: argument registers chosen from the `abi` evidence (count, width, pointer-ness);
   pointer arguments point at pages filled from a seeded generator; the same seed is used
   on both sides.
3. Run both to `ret`.  Compare rax/xmm0 (per the prototype), all callee-saved registers,
   and every byte of memory written (write hooks), in order-insensitive form.
4. Calls out of the function are intercepted on both sides and answered by the same stub
   (recorded arguments, scripted return values), so the test covers one function at a
   time; the call sequence and arguments are part of the comparison.
5. `emulation-tested` requires: N seeds (suggest >= 64), every basic block of the
   *original* function executed at least once (coverage from the emulator's block hook;
   the `abi` CFG gives the denominator), zero divergences.  Coverage below 100% is
   recorded in the notes and the function stays at `compiles`.

Limits to state up front: equivalence only on tested inputs; functions depending on
syscalls, TLS, threads or hardware state need stubs that may hide differences; floating
point must compare bit patterns; AVX support depends on the emulator build.

#### Implemented: `tlou.py emu` and the `emulation-tested` policy

Stage 2 is implemented as `tlou.py emu` (design, comparison rules and limits:
`docs/emulation.md`).  The original is loaded at a high base rather than 0 so that null
pointers fault.  The policy, tightening point 5 above:

* `emulation-tested` is recorded (`emu --record`) only for verdict `pass`:
  * at least 64 seeds (the default), zero divergences on every compared observable (end
    of run, call/trap sequence with arguments, return value, callee-saved registers,
    final memory state outside the frame);
  * 100% of the original function's instructions executed on some seed (`nop`/`int3`
    padding and jump-table data excluded; for reachable code this equals every basic
    block);
  * every requested trial returned normally on both sides within the
    instruction and wall clock limits. Matching faults can still qualify
    for the broader survey pass, but cannot qualify for recording.
  * all returned Boolean bytes for recognized Boolean results were 0 or 1.
  * independent memory readback ran on every trial and found no missed
    changes in the checked regions (see the limits in docs/emulation.md).
  * every symbol the recompiled function references resolved to an original address
    (otherwise `unsupported`).
* `agree-partial` (no divergence, coverage or return condition not met) is reported
  with the uncovered addresses and recorded nowhere; the function stays at `compiles`.
* `--record` never lowers verification, never touches `matched`/`byte-matched`
  functions and skips functions another agent has claimed.
* **Status is not promoted to `equivalent` by the tool.**  A pass shows equal behaviour
  on generated inputs with every callee replaced by a stub that writes nothing; it does
  not show that the function and its callees interact correctly, and argument checks are
  only as good as the callee signatures.  An owner may set `equivalent` with `set` after
  reading the `emu` result and noting in `notes` what the stubs hide (as with
  `matched`, no tool raises status unattended).

### Stage 3 - whole-TU and link-order checks

Once most of a TU matches: compare function order and padding within the TU, and the
`.rodata`/`.data` it owns, against the image.  Not designed yet.
