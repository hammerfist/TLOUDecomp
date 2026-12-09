# Agent & contributor workflow

This is the operating protocol for every agent (human or AI) working on the
reconstruction.  The lead agent enforces it; tools enforce parts of it.

## Ground rules

1. `CUSA00552/` is **read-only research input**.  Never write, rename, or delete
   anything inside it.  Never copy game files or large excerpts of them into the
   repository (see `LEGAL.md`).
2. **No fabrication.**  A function name, signature, or type is recorded only with
   the evidence class that supports it (see *Evidence* below).  Unknown things keep
   placeholder names: `sub_XXXXXXX` (functions), `g_XXXXXXX` (globals),
   `vt_XXXXXXX` (vtables), `Unk_XXXXXXX` (types).
3. **No inflated status.**  The CLI refuses status values that outrun their
   verification (e.g. `matched` without `byte-matched`).
4. **One owner per function.**  Claim before you work; release when done.
5. Do not run `tlou.py db build` while other agents are active (lead only).
6. Do not install software or download files without the project owner's approval.
7. **Own scratch folder.**  Temporary files go only in `<scratch>/<agent>/` (your `--agent` name), never
   elsewhere in a shared scratch folder or in another agent's.  The tools themselves name their temp
   files per process, and the `db/curated/*.csv` export is lock-protected and atomic.

## Tooling

Installed: LLVM/clang 23 (`C:/Program Files/LLVM/bin`), Ghidra 12.2
(`C:/Users/Acek/Tools/ghidra_12.2_PUBLIC`, headless: `support/analyzeHeadless.bat`),
unicorn 2.1.4 (Python), capstone 5.

Everything goes through `python tools/tlou.py`:

| Command | Purpose |
|---|---|
| `stats` | image summary, progress, active claims |
| `func ADDR` | all known facts: TU, callers, callees, strings, pointer slots |
| `disasm ADDR [--bytes]` | annotated disassembly of the containing function |
| `list [--tu N] [--range LO:HI] [--status S] [--unclaimed]` | browse functions |
| `next --agent NAME --count N [--tu N] [--range LO:HI]` | atomically claim a batch |
| `claim ADDR... --agent NAME` / `release ADDR... --agent NAME` | manual claims |
| `set ADDR... --agent NAME [--name ... --name-source ...] [--signature ...] [--status ...] ...` | record results |
| `nids [--missing]` | resolve import NIDs by hashing candidate names |
| `sql "SELECT ..."` | read-only ad-hoc queries (schema in `tools/tlou_re/db.py`) |
| `abi ADDR... [--check "proto"] [--check-db]` | register-dataflow evidence for signatures; flags contradictions |
| `check [--strict]` | repository linter: markers vs database, status rules, stale claims (run before integrating) |
| `check --staged` | the same checks on the tree staged for commit (`src/`, `db/curated/`), failing only on errors it adds over `HEAD`, such as a curated row whose source file is not staged; run by the pre-commit hook (`git config core.hooksPath tools/hooks`) |
| `mkobj ADDR... -o build/x.o` | relocatable object from original bytes (self-tests; output stays in git-ignored `build/`) |
| `objdiff OBJ [--func NAME=ADDR]` | relocation-aware byte comparison of a compiled object against the original |
| `progress` | regenerate `docs/PROGRESS.md` |
| `build [--record] [--only PATH] [-v]` | compile all of `src/` with the project clang flags and byte-compare every `@func` against the original; `--record` raises verification to `compiles` |
| `emu [ADDR...] [--tu N] [--file S] [--seeds N] [--record]` | differential test under unicorn: original vs recompiled code on the same generated inputs, calls stubbed (`docs/emulation.md`); `--record` raises verification to `emulation-tested` for passing functions, never changes status |

Addresses are hex virtual addresses in `eboot.elf` (image base 0), with or without `0x`.

## Database fields (per function)

| Field | Meaning |
|---|---|
| `addr`, `size`, `kind`, `tu` | generated: location, `func`/`thunk`/`nofde`/`plt`, translation-unit id |
| `name`, `name_source` | recovered name and how we know it |
| `signature` | C/C++ prototype as reconstructed |
| `module`, `source_file` | subsystem and path of the reconstructed source in `src/` |
| `status` | `unanalyzed` → `named` → `decompiled` → `reconstructed` → `equivalent` / `matched` |
| `verification` | `none`, `asm-reviewed`, `compiles`, `emulation-tested`, `byte-matched` |
| `confidence` | `low` / `medium` / `high` |
| `owner`, `notes` | last editor; unresolved behaviour, open questions |

### Status definitions

* **named** – identity established, no source yet.
* **decompiled** – C/C++ written from the disassembly and reviewed against it
  instruction by instruction; not yet compiled. Since clang is installed, new work
  should go straight to `reconstructed`.
* **reconstructed** – source compiles in the project build (`verification >= compiles`).
* **equivalent** – behaviour shown equal to the original by differential testing.
* **matched** – compiled output is byte-identical after relocation masking.

### Evidence classes (`name_source`)

| Value | Meaning | Strength |
|---|---|---|
| `nid-hash` | import/export name whose SHA-1 NID hash matches | verified |
| `sdk-known` | statically linked SDK/CRT routine identified by exact structure | strong |
| `library-match` | matches a known open-source/third-party library function | strong |
| `string-evidence` | name appears in a string: the function's own assert/`__func__` text (strong), a registration table (strong), or a caller's message (medium); say which in `notes` | medium–strong |
| `inferred` | descriptive name chosen from behaviour; **not** an original name | weak |

## Reconstruction loop

1. `next`/`claim` the functions (prefer whole translation units: `list --tu N`).
2. Read `func` + `disasm` for each; read callers/callees you depend on.
3. Write source under `src/` (it must compile: run `tlou.py build --only <your file>` before recording status) at the path mirroring the original tree when the TU's
   source path is known (`shared/src/ndlib/x.cpp` → `src/shared/ndlib/x.cpp`,
   `t1ps4/src/game/y.cpp` → `src/t1ps4/game/y.cpp`); otherwise `src/unsorted/tu_NNNN.cpp`.
4. Put this marker line directly above every reconstructed function:
   `// @func 0x00XXXXXXX` — the consistency checker keys on it. When the build cannot
   tell which object symbol a marker means (overloads with one name, or the deleting
   `D0` destructor the compiler emits from the same `~Class` definition), add the
   mangled symbol: `// @func 0x00XXXXXXX sym=_ZN5ClassD0Ev`. A D0 marker may sit on the
   line before the D1 marker above the same destructor.
5. Inside the body, mark anything not directly dictated by the machine code with
   `// INFERRED:`; mark open questions with `// UNRESOLVED:`.
6. `set` name/signature/status/verification/confidence/notes.  Be conservative.
7. `release` your claims.  Report what you did and what remains unknown.

## ABI quick reference (verified from the image)

* x86-64 System V calling convention (rdi, rsi, rdx, rcx, r8, r9; xmm0–7; return rax/xmm0).
* Frame pointers are kept (`push rbp; mov rbp, rsp` prologues).
* No C++ exception tables: every CIE is augmentation `zR`, no LSDA anywhere.
* No RTTI (`-fno-rtti`): every vtable's typeinfo slot is zero, so class names never come from type metadata.
* Target CPU btver2 (Jaguar): all SSE is VEX-encoded; BMI1/LZCNT/POPCNT/MOVBE present, no AVX2/BMI2/FMA.
* Game/engine code is 0xc0..0xcd1d8c (TUs 0-1584). Above that are prebuilt libraries
  (zlib 1.2.8, Scream audio, Gnmx, Havok 2011.3, SDK archives): **do not reconstruct**
  those; document their interface only. See `docs/toolchain.md`.
* Target standard: functional equivalence. Byte-matching is opportunistic (`docs/toolchain.md`).

## Source conventions

* **Shared provisional declarations** live in `src/include/unk/` (one header per area,
  e.g. `assert.h`, `startup.h`, `sce-kernel.h`). Do not create per-agent extern headers;
  add to the shared one and keep declarations identical everywhere.
* **Globals** `g_XXXXXXX` by address; **TLS variables** `tls_XXXX` by thread-pointer offset;
  **vtables** `vt_XXXXXXX`; **virtual functions without a name** `vf_XXXXXXX`.
* **Itanium destructor variants:** mark complete (D1) and deleting (D0) destructors in a
  comment (`// D0 deleting destructor of vt_XXXXXXX`); when the class is unnamed use
  `sub_` names and record the variant in `notes`.
* **Roles without names:** put a descriptive role in `notes` (`role: pool allocator Init`),
  not in `name`, unless the name has evidence.
* `tlou.py nids` writes newly verified names into `nid_names`; it is safe but not read-only.
* `tus.source_path` holds the full original build path; match with `LIKE '%/shared/src/corelib/%'`.
* Image base is 0; position-independent, RIP-relative addressing throughout.
