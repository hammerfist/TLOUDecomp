<div align="center">

# The Last of Us Remastered — Community Decompilation Project

**Rebuilding the game, one function at a time.**

A community effort to reconstruct the source-level implementation of *The Last of Us Remastered* for PS4
through reverse engineering, collaborative research and AI-assisted development.

![Target](https://img.shields.io/badge/target-PS4%20CUSA00552%20v1.11-3a3f3b?style=flat-square)
![Language](https://img.shields.io/badge/source-C%2B%2B-3a3f3b?style=flat-square)
![Compiler](https://img.shields.io/badge/build-LLVM%2Fclang-3a3f3b?style=flat-square)
![Tooling](https://img.shields.io/badge/tooling-Python%203.10%2B-3a3f3b?style=flat-square)
![AI](https://img.shields.io/badge/AI--assisted-model--agnostic-a3843f?style=flat-square)

**[tloudecomp.com](https://tloudecomp.com/)** · [Contributing](CONTRIBUTING.md) · [Roadmap](ROADMAP.md) · [Progress report](docs/PROGRESS.md) · [Workflow](docs/WORKFLOW.md) · [Legal](LEGAL.md)

</div>

> [!IMPORTANT]
> **No game files are included, and none may be added.** Every contributor works from their own legally
> obtained copy of the game. This is an independent project, not affiliated with or endorsed by Naughty Dog,
> Sony Interactive Entertainment or PlayStation. Read [LEGAL.md](LEGAL.md) before you contribute.

## About the project

*The Last of Us Remastered* shipped for PS4 as a single compiled executable. This project rebuilds that
executable's implementation as **readable, maintainable C++ source**, function by function, and checks every
piece of it against the original machine code.

**Why.** Games are software, and software disappears with the hardware it was built for. A documented,
verifiable source reconstruction preserves how the game works, makes its engine available for study, and is
the foundation for a possible native PC implementation that runs on data from the player's own copy.

**For PS4 modders.** Readable source with real names, recovered structures and documented systems is also a
map for modding the game on PS4. Homebrew patches and plugins can target named functions and known data
layouts instead of raw addresses. Later, once the project can build a hybrid executable, so can rebuilt
code: changed C++ compiled back into the game and run on your own console or in an emulator. Mods are
shared as source or patches only, never as game files or executables (see [Legal information](#legal-information)).

**Source reconstruction is not the same as running a decompiler.** A decompiler such as Ghidra produces
machine-generated C that is hard to read, full of invented names, and cannot be rebuilt into the original
program. Reconstruction means writing source code a person could have written: real names backed by
evidence, recovered types and structures, the original file layout, and code that the project's build
compiles and compares against the original. Ghidra's output is used here only as one piece of evidence.

**What is studied.**

| | |
|---|---|
| Game | *The Last of Us Remastered*, PS4, title ID CUSA00552, patch 1.11 |
| Image | `eboot.elf`, PS4 SCE ELF (ET_SCE_DYNEXEC), x86-64, image base 0 |
| Build | `t1ps4final-1.11`, release configuration, SDK 4.008.061 |
| Code | 17.3 MB, 58,870 functions (including 643 import stubs), 3.9 M instructions |
| Translation units | 2,529 recovered from unwind tables, 897 with a proven `.cpp` path |
| Compiler | orbis-clang (Itanium C++ ABI), frame pointers, no exceptions, no RTTI |

**Long-term goals.** Every game and engine translation unit reconstructed and compiling; behaviour verified
by differential testing; systems documented (rendering, animation, audio, AI, networking, save data); and
finally a platform layer for a native PC build. Prebuilt third-party middleware (Havok, Scream, FIOS2, zlib,
Gnm/Gnmx, the OrbisAnim runtime, SDK archives) is documented but never reconstructed: a build takes it from
the player's own executable. See [ROADMAP.md](ROADMAP.md).

**Where it stands.** Every game and engine function now has C++ source that compiles. The next step is the
hybrid build: running the reconstructed code inside the game to prove it behaves like the original.

## Current progress

The tables below are generated from the function database, `db/curated/*.csv` and the last full build.
The project website shows the same data with history charts, the contributor leaderboard and model
statistics.

<!-- progress:start (generated from the project database; do not edit by hand) -->

**Current phase:** Hybrid build, run reconstructed functions inside the user's own game. Roadmap: 46 of 66 items done.

Snapshot from commit `ad454c1`. Game and engine code only: 14,327 prebuilt third-party and SDK functions are excluded.

| Measure | Functions | Share of in-scope | Code |
|---|---:|---:|---:|
| Identified (whole executable) | 58,227 | | 16,456 KB |
| In scope (game and engine) | 43,900 | 100% | 12,514 KB |
| Named with evidence | 6,077 | 13.8% | |
| Reconstructed (C++ source) | 43,900 | 100.0% | 12,514 KB |
| Compiling | 43,899 | 100.0% | 12,514 KB |
| Byte-identical | 3,457 | 7.9% | 86 KB |
| Behaviourally verified | 2,575 | 5.9% | |

| Subsystem | Phase | Functions | Reconstructed | Byte-identical | Remaining | Status |
|---|---|---:|---:|---:|---:|---|
| Core library | Phase 3a | 760 | 760 (100.0%) | 207 | 0 | Complete |
| NDLib: process | Phase 3b | 433 | 433 (100.0%) | 92 | 0 | Complete |
| NDLib: script & text | Phase 3b | 301 | 301 (100.0%) | 98 | 0 | Complete |
| NDLib: util & string IDs | Phase 3b | 379 | 379 (100.0%) | 95 | 0 | Complete |
| NDLib: memory | Phase 3b | 91 | 91 (100.0%) | 22 | 0 | Complete |
| Gamelib: state scripts | Phase 3c | 533 | 533 (100.0%) | 119 | 0 | Complete |
| Gamelib: game scripting | Phase 3c | 541 | 541 (100.0%) | 62 | 0 | Complete |
| NDLib: I/O | Phase 3c | 419 | 419 (100.0%) | 101 | 0 | Complete |
| Gamelib: level loading | Phase 3c | 328 | 328 (100.0%) | 36 | 0 | Complete |
| Rendering | Milestone 4 | 4,236 | 4,236 (100.0%) | 105 | 0 | Complete |
| Animation | Milestone 4 | 2,170 | 2,170 (100.0%) | 377 | 0 | Complete |
| Physics integration | Milestone 4 | 1,630 | 1,630 (100.0%) | 105 | 0 | Complete |
| Audio | Milestone 4 | 1,010 | 1,010 (100.0%) | 46 | 0 | Complete |
| Networking | Milestone 4 | 4,066 | 4,066 (100.0%) | 267 | 0 | Complete |
| AI & navigation | Milestone 4 | 9,072 | 9,072 (100.0%) | 629 | 0 | Complete |
| Player & gameplay | Milestone 4 | 8,972 | 8,972 (100.0%) | 379 | 0 | Complete |
| Menus & UI | Milestone 4 | 1,315 | 1,315 (100.0%) | 26 | 0 | Complete |
| Save data | Milestone 4 | 154 | 154 (100.0%) | 20 | 0 | Complete |

<!-- progress:end -->

## How it works

1. **You supply the game.** You place your own dump in `CUSA00552/` (git-ignored) and convert its
   `eboot.bin` to `eboot.elf` with ps4_unfself.
2. **The tooling analyses the executable.** `tlou.py db build` parses the ELF, finds every function from
   the unwind tables, disassembles the whole image and builds a local SQLite database (a few seconds).
3. **Boundaries and evidence are collected.** Calls, strings, data references, translation units and
   import names are recorded. Shared community knowledge (names, signatures, statuses, claims) lives in
   git-tracked CSV files under `db/curated/` and is loaded into every contributor's database.
4. **Ghidra assists.** A headless Ghidra run driven by the database gives a second-opinion decompilation
   of each function. It is evidence for reading control flow, never source.
5. **Contributors reconstruct functions in C++** under `src/`, mirroring the original source tree, with a
   `// @func 0x…` marker above each function.
6. **The code is compiled** with LLVM/clang using a flag set established to reproduce the original's
   addressing and prologues.
7. **Machine code is compared.** `tlou.py build` byte-compares every compiled function with the original,
   masking relocations and checking that every reference points at the same target.
8. **Results are reviewed and recorded.** Status changes go through the CLI, which refuses any status that
   its verification does not support; `tlou.py check` lints source against the database before merging.

### Compiling, byte-identical and behaviourally verified

These are different claims and the project counts them separately:

| Level | What it proves | What it does not prove |
|---|---|---|
| **Compiling** | The source builds with the project flags | That it behaves like the original |
| **Behaviourally verified** | Original and reconstruction behave identically on tested inputs in an emulator (`tlou.py emu`) | Behaviour on untested inputs |
| **Byte-identical** | The compiled function equals the original byte for byte, with all references verified (`MATCH`) | That data it refers to is identical |

`MATCH*` (identical bytes, but some references unresolved) never counts as byte-identical. The original
compiler is a proprietary SDK build, so byte-matching is opportunistic; **functional equivalence** is the
project's standard. Details: [docs/verification.md](docs/verification.md), [docs/toolchain.md](docs/toolchain.md).

## Getting started (Windows)

The tooling runs on Windows, which is the reference platform. Commands below are for PowerShell.

### 1. Prerequisites

| Software | Needed for | Notes |
|---|---|---|
| Git | getting the project | |
| Python 3.10+ | all tooling | `capstone` required; `numpy` optional |
| LLVM/clang | `tlou.py build` | the project uses 23.1.7; found on `PATH` or in `C:\Program Files\LLVM\bin` |
| Ghidra 12.2 + JDK 25 | optional, second-opinion decompilation | see [docs/ghidra.md](docs/ghidra.md) |
| Unicorn 2.1.4 | optional, planned emulation testing | Python package `unicorn` |
| Your copy of the game | everything | `eboot.elf`, converted from your own dump's `eboot.bin` |
| [ps4_unfself](https://github.com/SocraticBliss/ps4_unfself) | converting `eboot.bin` to `eboot.elf` | third-party, GPL-3.0 |

### 2. Install

```powershell
git clone https://github.com/seralliser/TLOUDecomp.git
cd TLOUDecomp
python -m pip install capstone
```

Install LLVM from the [official releases](https://github.com/llvm/llvm-project/releases) (or
`winget install LLVM.LLVM`) and check it is found:

```powershell
clang++ --version
```

Optional: `python -m pip install unicorn numpy`. For Ghidra, install Ghidra 12.2 and a JDK 25, then set
`GHIDRA_INSTALL_DIR` and `TLOU_JAVA_HOME` if they are not at the defaults in `tools/ghidra/ghidra_run.py`.

### 3. Add your game files

Copy the files dumped from **your own** copy into `CUSA00552/`. The tooling reads `CUSA00552/eboot.elf`.
A dump contains `eboot.bin`, a fake-signed SELF; convert it to a plain ELF with the third-party script
[ps4_unfself](https://github.com/SocraticBliss/ps4_unfself) (GPL-3.0, Python 3, standard library only),
which writes `eboot.elf` into the directory you run it from:

```powershell
cd CUSA00552
python <path-to>\ps4_unfself.py eboot.bin
cd ..
```

ps4_unfself does no decryption: it only rebuilds the ELF headers of an already-decrypted dump. Obtaining
that dump from your own copy is your responsibility (see [LEGAL.md](LEGAL.md)); the project does not
distribute game files or decryption tools.

### 4. Build the database and run the checks

```powershell
python tools/tlou.py db build
python tools/tlou.py stats
python tools/tlou.py check
```

`stats` prints the image's SHA-256: it must match the one at the top of [docs/PROGRESS.md](docs/PROGRESS.md).
Then turn on the pre-commit hook. It refuses a commit that would add `check` errors, such as curated rows
whose source file was left out of the commit:

```powershell
git config core.hooksPath tools/hooks
```

Self-tests: `python tools/tlou.py abi --selftest`, `check --selftest`, `progress --selftest`, `objdiff --selftest`.

### 5. Build and compare the source

```powershell
python tools/tlou.py build                          # every file under src/
python tools/tlou.py build --only src/shared/ndlib  # a subset, by path
```

Optional Ghidra export (about 4 minutes for all game functions):

```powershell
python tools/ghidra/ghidra_run.py import
python tools/ghidra/ghidra_run.py decomp --game
```

## Contributing

Contributions of every size are welcome: a single function, a recovered structure, a naming review, a
subsystem write-up or tooling work. Start with [CONTRIBUTING.md](CONTRIBUTING.md); the operating rules are
in [docs/WORKFLOW.md](docs/WORKFLOW.md).

The short version:

```powershell
python tools/tlou.py list --tu <TU> --unclaimed                     # find free work
python tools/tlou.py next --agent <yourname> --count 20 --tu <TU>   # claim it atomically
python tools/tlou.py func <addr>                                    # study the evidence
python tools/tlou.py build --only <your file> -v                    # compile and compare
python tools/tlou.py check                                          # lint before you submit
```

### AI-assisted reconstruction

AI-assisted contributions are welcome, with **any** model or coding agent. No provider is required. What
the project requires is the same for people and agents: one claim per function, an evidence class for every
name, code that compiles, and an honest status. You review generated code before submitting it, and you
name the model in the commit (`AI-Model:` or `Co-Authored-By:` trailer) so the statistics can credit it.
Coding agents read the rules automatically from [AGENTS.md](AGENTS.md). The full guide, including a
setup prompt and a task-brief template you can paste into any agent, is [docs/ai-agents.md](docs/ai-agents.md);
the project website has both prompts with copy buttons.

## Project roadmap

[ROADMAP.md](ROADMAP.md) is the plan and is updated as work lands. Milestone 1 (executable analysis) is
complete. Milestone 2 (infrastructure) is in place, with emulation-based testing, an older-clang investigation
and generated shared headers still open. Milestone 3 (large-scale reconstruction) is under way: the core
library (Phase 3a) and the NDLib foundation (Phase 3b) are done, and the current phase is shown in the
progress section above. Milestones 4 to 6 (system reconstruction, buildable source, native PC foundation)
follow.

## Legal information

[LEGAL.md](LEGAL.md) is binding for everyone who contributes. The essentials:

* You must own a legally obtained copy of *The Last of Us Remastered* (PS4, CUSA00552) and work only from
  files extracted from your own copy.
* The repository never contains the executable, modules, archives, assets, keys, SDK material, disassembly
  listings or bulk game text, and must never receive them.
* Leaked source code, SDKs or confidential documentation must not be used.
* The project is not affiliated with or endorsed by Naughty Dog, Sony Interactive Entertainment or
  PlayStation. Copyright and trademarks remain with their owners.

LEGAL.md is a project policy, not legal advice, and lists open legal questions to be reviewed before any
public release.

## Community

| I want to… | Do this |
|---|---|
| Report a bug in the tooling or a wrong result | Open an [issue](https://github.com/seralliser/TLOUDecomp/issues) with the command, the output and the function address |
| Ask a technical question | Open an [issue](https://github.com/seralliser/TLOUDecomp/issues) and describe what you tried |
| Propose research (a structure, a subsystem, a tool) | Open an issue describing the evidence and how you plan to verify it |
| Submit work | Open a pull request following [CONTRIBUTING.md](CONTRIBUTING.md) |
| Follow live progress | Visit [tloudecomp.com](https://tloudecomp.com/): statistics, subsystems and the contributor leaderboard, refreshed hourly from the project database |
| Support the project | [Ko-fi](https://ko-fi.com/vura) |
| Join the community | There is no official chat server yet; issues and pull requests are the place to talk |

Never attach game files, disassembly dumps or extracted assets to issues or pull requests.

## Acknowledgements

Contributors are credited in git history and on the website's leaderboard, which ranks verified work.

| Area | Credits |
|---|---|
| Reconstruction and research | see the [contributor list](https://github.com/seralliser/TLOUDecomp/graphs/contributors) and the website leaderboard |
| Tools the project builds on | [LLVM/clang](https://llvm.org/), [Ghidra](https://ghidra-sre.org/), [Capstone](https://www.capstone-engine.org/), [Unicorn](https://www.unicorn-engine.org/), Python |
| Community members | add yourself in your first pull request |

*The Last of Us* is a trademark of its owner. This project is not affiliated with or endorsed by Naughty Dog,
Sony Interactive Entertainment or PlayStation.
