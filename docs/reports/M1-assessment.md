# Milestone 1 – Technical assessment of CUSA00552

Date: 2026-12-08. Reference image: `eboot.elf`, SHA-256 `8d70c683…5f42b8`
(the full hash is in `tlou.py stats`). Unless marked *inferred*, every number
here was produced by the project tools from the local copy and can be
regenerated with `python tools/tlou.py db build`.

## 1. What is in the game directory

| Item | Size | Notes |
|---|---|---|
| `eboot.elf` | 24.2 MB | **Decrypted main executable** (ELF64, ET_SCE_DYNEXEC 0xFE10). The primary research input. |
| `eboot.bin` | 24.2 MB | Original signed SELF container (magic `4F 15 3D 1D`). It is not needed because `eboot.elf` exists. |
| `sce_module/libc.{prx,elf}` | 1.1 MB | Bundled SDK libc, both signed and decrypted forms |
| `sce_module/libSceFios2.{prx,elf}` | 0.5 MB | Bundled FIOS2 file-I/O library, both forms |
| `sce_sys/about/right.sprx` | 16 KB | Signed system module; there is no decrypted copy |
| `sce_sys/param.sfo` | | Title CUSA00552, APP_VER 01.11, SDK 4.008, content id UP9000-CUSA00552_00-THELASTOFUS00000 |
| `sce_sys/*` | | Icons, trophies, PlayGo chunk map, change notes, licence data |
| 42 `.psarc` archives | 45.5 GB | PSARC v1.4, zlib, 64 KiB blocks. Worlds, textures, common data, speech in 4 languages, MP levels, patch, DLC map |
| `movie1/*.bsf` | 14.7 GB | 48 video streams (proprietary container, not yet identified) |
| `build/ps4/main/*.txt` | | Package manifests (`paks.txt` 5,801 packages, `pak32.txt` 33k level/package lines, `banks.txt` audio banks, `chunks.txt` PlayGo chunks) |

The original build path is `c:/build/discbot02/code/t1ps4final-1.11/t1ps4/ps4/final/release/t1ps4.elf`
(SCE_COMMENT segment). The disc name is `final patch-1.11-submission`.

## 2. What the ELF provides

* **No section headers and no symbol names for internal code.** There are 679
  dynamic symbols. All are import or export NIDs: 643 imported functions,
  34 imported data objects, and 29 exported functions of module `t1ps4`
  (these are exports that the SDK requires).
* **Segments:** text+rodata (R-X, 0x0–0x1473db8), SCE_RELRO (vtables and GOT),
  data+bss (RW, 7.3 MB of bss), DYNAMIC, TLS (0xb0 bytes), GNU_EH_FRAME,
  SCE_DYNLIBDATA (linking metadata), SCE_PROCPARAM, SCE_COMMENT, SCE_LIBVERSION.
* **Complete unwind tables.** `.eh_frame_hdr` indexes 58,200 functions with
  exact start and length. These are the authoritative function boundaries.
* **2,529 CIEs, one per object file.** clang emits one CIE per translation unit,
  so the CIE groups the functions into their original object files. The groups
  are contiguous in address order, which means link order is preserved.
* **73,333 relocations.** 72,645 are R_X86_64_RELATIVE, which gives every
  pointer slot in vtables and tables. 688 are symbolic; 681 of those are
  `__cxa_pure_virtual`.
* **Embedded `__FILE__` paths.** 1,024 distinct source and header paths are
  referenced from assert and log calls. 897 TUs (70% of code bytes) map to
  exactly one `.cpp` file.
* **27,950 distinct strings referenced from code.** These include assert
  expressions, log messages, and registration names.

## 3. Function inventory

| Kind | Count | Bytes |
|---|---|---|
| Functions with FDE | 56,508 | 16,835,730 |
| Thunks (single `jmp`) | 1,692 | 8,460 |
| Code without FDE (crt `_init`/`_fini`, hand-written asm) | 27 | 6,400 |
| PLT import stubs | 643 | 10,288 |
| **Total** | **58,870** | 3,895,367 instructions |

Size distribution: 24k functions are under 64 bytes, 18k are 64–256 bytes,
12.6k are 256 B–1 KB, 3.4k are over 1 KB, and 17 are over 16 KB (the largest is
44.6 KB at 0x8b4ac0).

* 17,947 leaf functions; 13,100 make indirect calls.
* 34,247 functions are never called directly. Of these, 17,203 are reached
  through relocated pointers (vtables and tables) and 4,535 through `lea`
  function pointers. 12,509 have no reference at all *(inferred: reached through
  computed addresses or dead code kept by the linker)*.
* 16,649 dead FDEs whose functions were discarded at link time (garbage
  collection of sections or COMDAT folding).
* 1,338 groups of identical normalised code cover 6,194 functions. These are
  template instantiations and duplicated inline helpers, so each group needs to
  be reconstructed only once.
* 298 switch jump tables live **inside .text** directly after their function
  (int32 offsets relative to the table). The sweep now recognises them; only 5
  hand-written-assembly ranges still fail to decode.

## 4. Imports

50 system modules are imported (full list in `docs/platform/imports.md`).
Function NIDs are resolved by hashing candidate names, so every resolved name is
cryptographically verified. See section 9 for current counts.

## 5. Tools

**Available locally:** Python 3.15 (capstone 5.0.7, numpy, sqlite3, pefile),
Java 25 (enough to run Ghidra), Rust/cargo, Node 26, git, WSL (no distribution
installed), and winget.

**Missing:** a C/C++ compiler (clang), objdump/readelf, Ghidra or IDA, unicorn,
pyelftools, and a NID database.

**Built by the project (`tools/`):** an SCE ELF loader, an `.eh_frame` parser,
a whole-image analyser (functions, xrefs, strings, relocations, TUs, jump tables,
gaps), a NID resolver, the SQLite function database with git-tracked curated
CSVs, the claim/assignment CLI, an ABI evidence checker, and (in progress) a
repository linter, an object differ, and a progress reporter.

**Recommended next (each needs the owner's approval to download):**

1. **LLVM/clang**, to compile reconstructed code (`compiles` verification) and for
   byte-matching experiments with `-target x86_64-scei-ps4`.
2. **Ghidra**, as a second opinion on decompilation and types, scriptable
   headlessly through the database.
3. **A public PS4 NID name list**, to close the remaining unresolved imports.
4. **unicorn** (Python), for emulation-based differential testing of leaf
   functions.

## 6. Biggest technical obstacles

1. **Scale.** 17 MB of optimised code (3.9 M instructions). At a sustained 300
   functions a day, a full hand reconstruction takes years. Prioritisation, and
   reconstructing each deduplicated or templated function only once, are essential.
2. **Matching compiler.** The PS4 SDK's orbis-clang is proprietary.
   Byte-identical matching depends on how close upstream clang of the same
   LLVM base gets (see `docs/toolchain.md`).
3. **Names.** There are no internal symbols, so names come only from strings,
   registration tables, and NIDs. Most functions will carry placeholder or
   inferred names for a long time.
4. **Heavy inlining and templates** blur function boundaries relative to the
   source.
5. **Middleware.** Havok physics, animation, and destruction are statically
   linked. These must not be reconstructed for distribution and need
   replacements for a port.
6. **GPU code.** Shaders and Gnm command buffers live in the data archives as
   PS4 GCN binaries. A PC port needs a new rendering backend, not a translation.
7. **Legal exposure.** See `LEGAL.md`. Publication requires legal review.

## 7. Division of work

| Track | Scope |
|---|---|
| imports | NID resolution, platform-library documentation, porting notes |
| toolchain | compiler, ABI, matching feasibility |
| subsystems | TU → module map, third-party regions, dependency graph, reconstruction order |
| structures | vtables, RTTI or reflection, registration tables, class layouts |
| verify | ABI checker, linter, object differ, progress reporting |
| recon-* | one agent per TU batch; claims prevent overlap; leaf modules first |
| lead | assignment, proposal review (`tools/tlou_re/proposals.py`), database rebuilds, roadmap |

## 8. Infrastructure decisions

* **Database:** generated tables are rebuilt from the user's own executable.
  Curated knowledge (names, signatures, statuses, claims, NID names, module map)
  is mirrored to `db/curated/*.csv` and tracked in git.
* **Integrity:** the CLI rejects names without an evidence class and statuses
  that go beyond their verification level.
* **Source layout:** mirrors the original tree (`src/shared/...`,
  `src/game/...`), with a `// @func 0x...` marker above each function.

## 9. Subagent findings

### Toolchain (`docs/toolchain.md`)

* **Verified:** the SDK is 4.008.061. All 99 SCE_LIBVERSION records agree, and
  an install-path string names `4.008.061-compiler-fix-2`. The game code was
  built on 30 Sep 2020; the Scream audio libraries on 25 Jun 2014.
* **Inferred, medium-high:** orbis-clang on LLVM 3.8.x, judged from
  code-generation features. The image contains no compiler banner.
* **Target:** btver2. The image is 100% VEX-encoded and uses
  BMI1/LZCNT/POPCNT/MOVBE, with no AVX2/BMI2/FMA.
* **Game code flags:** `-O2`/`-O3`, `-fno-rtti`, no exceptions, no stack
  protector, `-ffunction-sections`, frame pointers kept in every non-leaf
  function.
* **Link:** no LTO, ICF or `--gc-sections`. The dead FDEs are discarded COMDAT
  duplicates.
* **No RTTI.** All 2,337 vtables have a zero typeinfo slot.
* **Matching policy:** functional equivalence is required and byte-matching is
  opportunistic. The original compiler is proprietary; upstream clang 3.8 is the
  nearest legal compiler but is untested.

### Imports (`docs/platform/imports.md`, `docs/platform/bundled-modules.md`)

* **676 of 677 NIDs resolved by hash** (642/643 functions, all data objects,
  all 29 exports). Only one `libSceDiscMap` function is still unknown.
* **Exports:** the 29 exports are a statically linked `sceLibSecure` crypto
  library (TU 1593).
* **Call sites:** 17,294 direct import call sites. libc has 12,818 and
  libkernel 3,178. There are only 16 `malloc` sites, so the engine uses its own
  allocators.
* **Gnm:** all 94 imports are named, called from 194 thin wrappers. The static
  Gnm library builds the command buffers.
* **FIOS2:** the bundled prx is pulled in by `libc.prx`, not by the game. The
  game has its own statically linked FIOS2 copy.
* **No raw syscalls.** There are 9,296 `int 0x41` assert traps.

### Subsystems (`docs/subsystems/overview.md`, `db/curated/tu_modules.csv`)

* Every TU has a module label: 70.4% of bytes are high confidence (backed by a
  source path), 25.9% medium, 3.7% low.
* **Naughty Dog code is 76.0% of bytes:** game 40.3%, ndlib 17.5%, gamelib
  16.0%, common, corelib and ailib.
* **Third-party code is 21.7%:** Havok 2011.3 14.8%, Scream/BRB audio 4.5%,
  FIOS2 1.1%, crypto, ICE/STUN, pffft, zlib. SDK Gnm/Gnmx/GpuAddress is 1.7%.
* **Link order follows the directory tree:**
  * game objects: TUs 0–688
  * crt0: TU 689
  * ailib, gamelib, ndlib (TUs 1010–1471) and corelib
  * OrbisAnim, then FIOS2
  * prebuilt libraries: TUs 1585–1854
  * Havok: TUs 1855–2528
* **Boundary marker:** no TU below 1585 calls `__stack_chk_fail`, which cleanly
  separates code compiled by Naughty Dog from prebuilt libraries.
* **Recommended order:**
  1. corelib
  2. ndlib process/util/script/memory
  3. gamelib script/state-script
  4. ndlib io and level loading
  5. anim and physics glue
  6. gameplay
  7. render, in parallel with the above
  8. net/audio/save
  9. ailib
  10. game
* **Excluded:** Havok, Scream, FIOS2, zlib, crypto, ICE and Gnm/Gnmx are not
  reconstructed.

### Pilot reconstructions (`docs/subsystems/startup.md`, `docs/subsystems/corelib-pilot.md`)

* **106 functions are `decompiled`/`asm-reviewed` and 1 more is `named`.**
  Nothing has been compiled yet, because no compiler is installed.
* **Startup:** the crt `_start`, `_init` (834 static constructors), `_fini`,
  `main` and its TU (`common-main-ps4.cpp`). The sequence is `SystemConfig`,
  then `SystemInit` (memory maps for Neo/base, allocators, network, job system),
  then `GameConfig`/`GameInit`/`GameLoop`/`GameClose`.
* **Corelib:** whole TUs reconstructed for `fixedsizeheap.cpp`,
  `allocator-pool.cpp`, `mutex-ps4.cpp` and `semaphore-ps4.cpp`.
* **Assert idiom:** 4,666 assert call sites pass the expression, file, function
  and line. This is the single richest naming source in the image.
* **Workflow fixes made after the pilots:**
  * one shared assert header (`src/include/unk/assert.h`)
  * conventions for shared declarations, TLS variables and destructor variants
  * a rule that a role description goes in `notes`, not in `name`

### Structures (`docs/structures/type-system.md`, `db/curated/vtables.csv`)

* **Vtables:** 2,542 vtables (2,432 primary, 110 secondary) with 62,117 slots
  covering 17,748 distinct functions. 129 are abstract, and their 681 pure
  slots account for every `__cxa_pure_virtual` relocation.
* **No RTTI.** Class names come from the engine's own registries instead.
* **String-id hash proven:** CRC-32 with polynomial 0x04C11DB7, MSB-first,
  init 0, no final XOR. The table at `0x1196bf0` checks against all 256 entries,
  and 94 functions carry both a string and its hash as immediates.
* **Naming sources found:**
  * script natives: 1,994 records
  * assert `__FUNCTION__` strings
  * the type registry: 277 records of name, parent and factory
  * process and FSM states: 456
  * job names: 156
  * console commands: 40
  * Havok reflection: 389 `hkClass` records with exact member layouts
* **Classes named:** 621 vtables carry a class name.

### Verification (`docs/verification.md`)

* **Tools:**
  * `abi`: register-dataflow evidence for signatures
  * `check`: repository linter; clean on the current tree
  * `mkobj`/`objdiff`: relocation-aware byte comparison
  * `progress`: regenerates `docs/PROGRESS.md`
* **Self-tests:**
  * `objdiff` matches 24 functions plus a 400-function object, and catches all
    seven deliberate corruptions.
  * `abi --check-db` finds no contradictions in the 106 recorded signatures.
* **Caveat:** `objdiff` has only seen objects built from the original bytes. Its
  behaviour on real compiler output is untested until clang is installed.

## 10. State at the end of Milestone 1

| | Functions | Code bytes |
|---|---|---|
| `named` (evidence-backed name, no source) | 5,318 | 11.0% |
| `decompiled` / `asm-reviewed` | 106 | 0.07% |
| `unanalyzed` | 52,803 | 88.9% |

* **Names applied:** 5,320 reviewed proposals were applied. All have
  `string-evidence` with recorded confidence: 2,483 high, about 2,650 medium,
  169 low. Low and medium names may belong to an inlined callee, and their notes
  say so.
* **Imports:** 676 of 677 NIDs are resolved.
* **Module map:** every TU has a module label. Bundled third-party libraries
  (21.7% of code) are excluded from reconstruction.

### Blocking decisions for the owner

1. **Install clang/LLVM.** Without a compiler nothing can move past
   `decompiled`, and `objdiff` cannot be used.
2. **Install Ghidra** for a second-opinion decompiler and types (optional but
   valuable).
3. **Install unicorn** for emulation-based equivalence testing.
4. **Get legal review** before anything is shared outside this machine.
