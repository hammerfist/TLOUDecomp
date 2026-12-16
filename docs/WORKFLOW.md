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

## Repository-wide link audit

Run from the repository root with Clang and ld.lld installed.

```powershell
python tools/tlou.py link-audit --jobs 4
python tools/tlou.py link-audit --jobs 4 --image CUSA00552/eboot.elf
python tools/tlou.py link-audit --cc C:/LLVM-3.8.1/bin/clang++.exe --image CUSA00552/eboot.elf
```

Every run uses a fresh directory in `build/link-audit/`. The command compiles all
`src/**/*.cpp` with the normal project flags. Clang 3.8 additionally needs the
eight freestanding math functions in `tools/tlou_re/link_math.cpp`. They handle
compiler-generated libcalls on the project's x86-64 target. They are outside
the recovered marker set. The trigonometric wrappers use the existing libc import.

The default mode requires all files to compile, a clean relocatable link
(`partial.log`) and a standalone link with no undefined symbols
(`standalone.log`, `undefined.csv`). Missing symbols cause a nonzero exit.
The relocatable link checks strong duplicate definitions and combines COMDAT
groups. It permits unresolved references.

With `--image`, the standalone result is still reported. Exit status then
reflects the additional image-backed relocation check. This mode requires a
populated local database for the same image. It checks the SHA-256, compares
the standalone diagnostics with the surviving object relocations, and resolves
references using the following evidence.

* Import names must match the NID and refer to a PLT function.
* Data labels must fall within mapped memory, including zero-filled storage.
* Function labels must identify a known function in an executable segment.
* Other names require an entry in `tools/tlou_re/link_symbols.csv`. The table
  records call-site, vtable, constructor and destructor evidence.

Review `dependencies.csv` and `image.log`. Unknown symbols fail the check.
LLD uses absolute symbol values from `addresses.rsp` to validate relocations
above the original image with undefined references forbidden. The local image supplies
initializer data for this temporary check. The tool discards the probe without
executing it.

A successful image-backed link does not establish a runnable executable,
ABI equivalence or a standalone rebuild. Neither audit records verification
or changes curation.

### Freestanding runtime

The default audit builds the independent x86-64 routines under
`tools/tlou_re/runtime/` separately from the recovered source corpus.
The runtime uses the same compiler and flags as the other audit objects.
`supplied.csv` lists the previously undefined names provided by linked
objects. `provided.o` is the partial link after adding those objects.
Pass `--no-runtime` to omit the bundled routines when comparing results or
using providers with overlapping exports. Clang 3.8's compiler support
in `link_math.cpp` remains part of its existing build.

The routines target LP64 and the C locale. The numerical routines assume
default floating-point controls, masked exceptions and extended precision
on the x87 stack. They do not model vendor math error reporting. The integer
parser uses the existing `__error` import and FreeBSD error numbering.
Buffer formatting is provided locally. Stream output still delegates
to the existing `vprintf` import. The ABI layer uses per-guard locks and a fail-fast
pure-virtual handler. It does not provide an allocator or an OS runtime.
These are independent link providers. Do not assign recovered-function
markers or original-byte verification status to them.

Run `python tools/tests/test_standalone.py` for the runtime dependency
contract, identifier recipes, material aliases and diagnostic indexing.

### Input and calendar providers

The C-locale numeric reader converts decimal and hexadecimal input with
integer arithmetic and nearest-even rounding directly to binary32 or
binary64. The retained prefix distinguishes all halfway values. A sticky
bit records nonzero digits beyond that prefix. NaN payload bits and exact
vendor errno behavior on subnormal results are outside the comparison.

The scanner covers the literal directives in the source tree (`%s`, `%i`,
`%d`, `%x`, `%lld`, `%f`, `%lf` and `%%`). It has no field-width or
assignment-suppression support. The timestamp writer supports numeric date,
time, ordinal day and weekday fields. The UTC converter uses signed 64-bit
seconds, Gregorian centuries and shared result storage. Time zone handling
remains with the external localtime provider. The address parser accepts
strict dotted IPv4 and IPv6 with compression or an embedded IPv4 suffix.
The two project call sites use family 2. Family 28 and error numbers 47
and 84 assume FreeBSD conventions.

Run `python tools/tests/test_runtime_parsing.py` to check literal format
coverage. With Unicorn installed, isolated ELF probes also exercise
the reconstructed parser, IPv4 formatting and thread wrappers using
synthetic inputs without the reference image. The probes disable AVX.
Set `TLOU_TEST_CC` to select a different compiler.

### Output and arithmetic providers

The buffer formatter handles narrow strings, characters, integer widths,
pointers, field widths and precisions (including dynamic fields), and
binary64 decimal and hexadecimal output. The implementation uses integer
arithmetic for decimal digits and rounds halfway cases to even. A zero
capacity is a length query. Unsupported conversions such as wide strings,
long double, positional arguments and `%n` are outside the contract.
The unsigned parsers use LP64 limits. The case conversion tables cover
ASCII, unsigned bytes and sign-extended bytes with -1 reserved for EOF.
Bounded copy and append return error codes and clear a valid destination
on a constraint violation. They do not invoke a vendor constraint handler.

The sine providers use integer argument reduction before evaluating the
reduced angle. The tested call patterns select sine or cosine with the
quadrant parameter and pass zero for the third argument of `_Sin`.
The logarithm helper covers natural, binary and decimal bases. Accuracy
tests use the host math library as a cross-check. Bitwise agreement with
the original platform math library is unknown.

### Component links

```powershell
python tools/tlou.py link-audit --check-components
python tools/tests/test_dependency_graph.py
```

The full standalone link still runs and controls the exit status unless
`--image` is used. `priorities.csv` ranks unresolved names by the number
of nonempty code sections that depend on that single missing name, then
by the number of direct code relocations. The graph follows relocations
through allocated data and code, including cycles. Indirect runtime
dependencies and dynamically selected callees can escape this analysis.

The component probe removes startup arrays from a temporary copy, disables
automatic init and fini roots, and retains the eligible named definitions
in `component-roots.csv` via LLD with `--gc-sections --no-undefined`.
The audit reads the resulting symbol table to check retention, then removes
the temporary probe. Multiple names can refer to one body. This confirms
static linkage only. A complete application still needs initialization,
a loader, runtime services, external libraries and compatible data.

### Optional Linux component checks

~~~powershell
python tools/tlou.py link-audit --linux-components --check-components
~~~

The opt-in build includes host services for small Linux x86-64 component
tests. The default audit still uses its original providers. The extra
objects require the freestanding runtime. They cover a subset of time,
environment, thread, synchronization, event and in-memory file interfaces.
The file and descriptor interfaces share process-local storage. Tests do
not depend on the host filesystem or a network service. The calendar
uses UTC. Host errors and scheduling can differ from console behavior.

Use component roots to check link dependencies. A linked root gives no
evidence of behavioral equivalence or complete startup. Use the independent
[emulation survey](emulation.md) for per-function comparisons and keep
object, relocation-aware and final linked byte comparisons separate.

### Optional Linux x86-64 host services

```powershell
clang++ -target x86_64-unknown-linux-gnu -O2 -std=c++11 -ffreestanding -ffunction-sections -c tools/tlou_re/linux_host.cpp -o build/linux_host.o
python tools/tlou.py link-audit --check-components --provider build/linux_host.o
```

This opt-in provider targets isolated component experiments. It supplies
sleep, UTC seconds, stdout, thread-local error storage, a page-backed
allocation pair, shutdown callbacks and process termination. The host
provider requires the buffer formatter and an initialized static ELF TLS
block. The error slot is private to this provider. Linux errors are not
translated to console codes. Stdout has no locking or buffering. Each live
allocation owns a separate mapping. Only free allocations made by that
same provider. The callback registry runs in reverse order and supports
selective finalization by DSO. This provides no startup or automatic
initialization of unrelated components.

Synthetic Unicorn tests intercept the calls, including interruptions,
short writes, allocation and clock failures, switching thread pointers
and a simulated process exit. They do not exercise a live Linux kernel.

### External interfaces

`tools/tlou_re/provider_symbols.csv` maps original names to reviewed provider
interfaces. Each row gives the source address, library classification, kind and
target symbol. Module labels come from the curated translation-unit map and
can be provisional. The audit checks each address against the function index,
manual symbol evidence or the original label, and validates imports by NID.
It normalizes a copy of `combined.o` with `llvm-objcopy` and checks relocation
counts, types and addends. Keep `interfaces.o` local.

The seven middleware aliases share exact entry addresses. The pairs at
0xe24c70 and 0xe24cf0 use three pointer arguments including the method receiver.
The pair at 0xddce60 uses two pointers, 0xf6b5d0 uses a pointer and a float,
and 0xd66390 uses a 32-bit argument. The 0xe26a60 label is a table reference
to the same method. The conversion at 0xf6a610 relies on integer callers
passing only zero or one. Recheck that assumption when changing the callers.
Never use a matching code hash alone to combine unrelated functions.

Direct PLT aliases use their platform names. The nine import thunks may be
bypassed only for PLT32 references with addend -4. An address-taking reference
must preserve thunk identity. The image check reads each jump destination,
then checks the final ELF symbol values and the stored call displacements,
pointers and GOT references using LLD's retained relocations.

Supply independently built x86-64 ELF relocatable objects with the exact target
symbols using repeatable `--provider` options. For example, run
`python tools/tlou.py link-audit --provider local/vendor.o`.
Each object must define at least one requested function with a nonzero size,
global binding and executable section. Duplicate providers are rejected.
Keep proprietary objects outside the repository. Check parameter types,
return convention, ownership and object layout separately.

`provider-bindings.csv` records object, platform import or external status
for the reviewed names. Remaining imports and middleware still require real
implementations for a standalone link. `undefined.csv` is the authoritative
list for that run. Use `python tools/tests/test_providers.py` for synthetic
provider and relocation checks.

### Internal symbols

The audit first combines the objects without aliases in `unbound.o`. For
each surviving reference listed in `tools/tlou_re/internal_symbols.csv`,
it requires a real function definition in executable storage. The CSV address
is provenance only. LLD binds the reference to the implementation symbol in
a second relocatable link, before either executable check. The tool reads
extended ELF section indices and verifies that the two names identify the
same section and offset in `combined.o`. It also verifies the exact change to
the unresolved set. A missing target fails the audit before any image lookup.

`internal.rsp` contains the symbol assignments for the active build. To
reproduce the relocatable link from the run directory with LLD, use
`ld.lld -r @objects.rsp @internal.rsp @storage.rsp -o combined.o`. Raw translation units
still use local names for many incomplete types. A link outside this workflow
must include the same assignments. If a declaration is unified in source,
remove its obsolete row after checking both compilers.

For changes to this table, verify target identity in the original callers or
vtable slots and compare argument and return locations. A function used only
as a vtable entry need not have the same placeholder declaration in every
translation unit. Validate each actual indirect call separately before
changing those types. Run `python tools/tests/test_internal_link.py` and both
full link audits after a change.

### Data layout

Both link modes use a populated local analysis database for the supported
image. The audit derives these storage records before the standalone check.

* `storage.o` provides writable zero-fill space in an ELF NOBITS section.
  Labels keep their original byte offsets and alignment within that section.
  Each label inside a known compiled global uses the existing owner and
  offset instead. A label does not imply a known C++ object boundary.
* `data_tables.csv` records table shapes, including secondary bases.
  The audit gets the slots from local relocation metadata, matches the
  functions to compiled definitions using source markers and emits
  `tables.o`. An external method stays an unresolved reference until
  provided by the link environment. The audit checks each table label,
  header, addend and relocation against the plan after linking.
* `tools/tlou_re/initializers/records.csv` specifies observed extents and
  typed defaults. The recipes emit `defaults.o` without opening the ELF.
  They use the existing database's relative pointer metadata and, for
  text recipes, its string index. A field uses a byte offset, a type and
  a value. For example, `4:i32=-1` stores a signed word at offset four.
  Unspecified bytes in a reviewed record start at zero. Pointer slots
  receive symbolic relocations. Unlisted records stay undefined.
* The full audit uses `llvm-objcopy` to expose unique local handlers in
  a private copy of the partial link. Source visibility stays unchanged.
  Replay the second link from the output directory using
  `ld.lld -r @input.rsp @internal.rsp @storage.rsp -o replay.o`.
* The audit follows relative pointers from selected initializers to
  reviewed vtables, the two engine gear curves and known text targets.
  `initializers/pointees.csv` identifies existing source or database words
  by SHA-256, with a variant index into `pointees.variants`, a size and
  a separate checksum of the terminated result. The builder reads words
  from local C++ files and the database string index. A missing word leaves
  the target external. A checksum mismatch fails the build. Identical text
  at different addresses keeps separate labels and storage.
* Compound identifiers use complete project words, capitalization and
  separators. Recipes identify each word and the complete result by
  digest. Missing vocabulary leaves the reference external. Technical
  label words can also come from comments, documentation and TU paths.
  The material lookup uses the semantic IDs and base names to derive
  alternate names. TU 1525's Linux diagnostics use legacy Linux error
  numbers independently of the host locale. Its final fallback slot is
  outside the Linux error range.
* After the second link, the audit compares each rebuilt object's data
  and all pointer relocations with the generation plan. Run
  `python tools/tests/test_pointees.py` to test selection, missing inputs,
  content checks and relocation errors without the game.
* `rebuilt.csv` gives the recipe, emitted size and pointer count.
  `pointees.csv` tracks newly encountered targets, including labels
  resolved by BSS storage. External targets remain visible in
  `undefined.csv` alongside the original unresolved references.
  `storage.csv` and `tables.csv` describe storage and vtable bindings.

With `--image`, the audit checks each generated byte and relocation
against the supplied image. It excludes newly discovered pointees from
the temporary fallback so extra dependencies cannot silently import
more image contents. Keep generated objects local. Run
`python tools/tests/test_initializers.py` for the recipe checks.

With `--image`, the tool also builds a temporary object from the supplied
ELF for the remaining initialized data labels. An observation starts at a
label and stops at the next recorded reference, string start, import slot,
label or region boundary. This bounds what the check reads. It cannot
establish the full extent of an array or structure. The audit compares
the emitted bytes and symbolic relocations with each observation.
Known pointer targets use compiled symbols. Other pointers remain in the
original address space. A loader-owned import slot remains external.

The tool deletes this object and the probe after the check. Only the metadata
in `initializers.csv` describes the observed windows. Do not distribute local
objects or image contents. This check does not validate runtime initialization,
indirect calls, class layout, or the behavior of a standalone build.

Run `python tools/tests/test_data_layout.py` for synthetic layout tests.
