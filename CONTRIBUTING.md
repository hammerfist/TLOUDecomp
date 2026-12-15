# Contributing

Thank you for helping rebuild *The Last of Us Remastered*. No previous decompilation experience is needed:
the tooling records evidence, enforces the status rules and tells you how close your code is to the
original. This guide takes you from a fresh clone to a merged pull request.

Before anything else, read [LEGAL.md](LEGAL.md). It is binding. [docs/WORKFLOW.md](docs/WORKFLOW.md) is
the detailed operating protocol; this file is the friendly path through it.

## Non-negotiable rules

1. **Own the game.** Work only from files extracted from your own legally obtained copy.
2. **Never commit original material**: no executables, modules, archives, assets, keys, SDK files,
   disassembly listings, hex dumps or tables of game strings. Short quotes needed as evidence (an assert
   string, a file path) are fine.
3. **No fabrication.** Every name, signature and type is recorded with the evidence that supports it.
   Unknown things keep placeholder names.
4. **No inflated status.** A function is only as far along as its verification proves. The CLI enforces this.
5. **Claim before you work**, and never work on a function someone else holds.
6. **Document what you learn**, including what is still unresolved.
7. **Never modify anything under `CUSA00552/`.**
8. **Accuracy and completeness outrank visible progress.**

## 1. Set up

Follow [Getting started](README.md#getting-started-windows) in the README. You should end with:

```powershell
python tools/tlou.py stats   # prints the image summary; SHA-256 must match docs/PROGRESS.md
python tools/tlou.py check   # exits 0 on a clean checkout
```

Then install the pre-commit hook once per clone. It runs `tlou.py check --staged` and refuses a commit that
would add `check` errors, for example curated rows whose source file was left out of the commit:

```powershell
git config core.hooksPath tools/hooks
```

| Path | Contents | Tracked in git |
|---|---|---|
| `CUSA00552/` | your game files (read-only input) | no |
| `tools/` | analysis, build and verification tooling | yes |
| `db/curated/` | names, signatures, statuses, claims, NID names, module map | yes |
| `db/tlou.sqlite` | your generated database | no |
| `src/` | reconstructed source, mirroring the original tree | yes |
| `docs/` | reports, subsystem and structure documentation | yes |
| `analysis/`, `build/`, `asm/` | generated intermediates | no |

## 2. Choose work

* **Follow the current phase.** [ROADMAP.md](ROADMAP.md) marks the phase in progress; the website's
  subsystem section shows what is active, finished or not started, and who holds claims.
* **Prefer whole translation units (TUs).** A TU is one original `.cpp` file. Working a whole TU keeps
  related functions, statics and helpers together. [docs/subsystems/overview.md](docs/subsystems/overview.md)
  gives the module map and the leaf-first order (functions with few dependencies first).
* **Start small.** Short leaf functions (no calls, or calls only to already-named functions) are the best
  first targets.

Browse the database:

```powershell
python tools/tlou.py list --tu <TU>                   # every function in a TU
python tools/tlou.py list --tu <TU> --unclaimed       # only free ones
python tools/tlou.py list --status named --unclaimed  # named but no source yet
python tools/tlou.py sql "SELECT id, source_path FROM tus WHERE source_path LIKE '%/ndlib/%'"
```

## 3. Claim it (and never overlap)

Claims are stored in `db/curated/claims.csv` and are atomic: `next` and `claim` fail rather than take a
function someone else holds.

```powershell
python tools/tlou.py next --agent <yourname> --count 20 --tu <TU>   # claim the next 20 free functions in a TU
python tools/tlou.py claim <addr> <addr> --agent <yourname>         # or claim specific functions
python tools/tlou.py release <addr> --agent <yourname>              # give them back when done
```

* Use one stable `--agent` name. It is how the leaderboard credits your work.
* Claim only what you will finish soon, and commit `db/curated/claims.csv` early so others see it.
  On a shared project, open a draft pull request (or an issue) saying which TU you took.
* `check` warns about stale claims; release anything you stop working on.

## 4. Study the evidence

```powershell
python tools/tlou.py func <addr>      # TU, callers, callees, strings, data and pointer references
python tools/tlou.py disasm <addr>    # annotated disassembly (add --bytes for raw bytes)
python tools/tlou.py abi <addr>       # which argument registers are read: evidence for the signature
python tools/tlou.py ghidra <addr>    # Ghidra's machine decompilation, if you ran the Ghidra export
```

**Ghidra output is evidence, not source** ([docs/ghidra.md](docs/ghidra.md)). Use it to read control flow
faster, then confirm every statement against `disasm`. Never copy its names, types or layouts, and never
cite it as a name source.

### Evidence classes for names

| `name_source` | Meaning | Strength |
|---|---|---|
| `nid-hash` | import/export name whose NID hash matches | verified |
| `sdk-known` | statically linked SDK/CRT routine identified by exact structure | strong |
| `library-match` | matches a known open-source or third-party library function | strong |
| `string-evidence` | the name appears in a string: the function's own assert or `__func__` text, a registration table, or a caller's message. Say which in `notes` | medium to strong |
| `inferred` | a descriptive name chosen from behaviour, **not** an original name | weak |

## 5. Write the source

**Where.** Mirror the original tree when the TU's source path is known
(`shared/src/ndlib/x.cpp` → `src/shared/ndlib/x.cpp`, `t1ps4/src/game/y.cpp` → `src/t1ps4/game/y.cpp`);
otherwise use `src/unsorted/tu_NNNN.cpp`.

**Markers.** Put a marker line directly above every reconstructed function:

```cpp
// @func 0x00a77e40
// @func 0x00a77d80 sym=_ZL11sub_0a77d80PcmPKcz   // when the symbol is ambiguous (overloads, D0 destructors)
```

**Naming conventions.**

| Thing | Unknown name | Notes |
|---|---|---|
| Function | `sub_XXXXXXX` | real names only with an evidence class |
| Global | `g_XXXXXXX` | by address |
| TLS variable | `tls_XXXX` | by thread-pointer offset |
| Vtable | `vt_XXXXXXX` | |
| Virtual function | `vf_XXXXXXX` | |
| Type | `Unk_XXXXXXX` | |

Put a descriptive role in `notes` (`role: pool allocator Init`), not in the name, unless the name has evidence.

**Inside the body**, mark anything not directly dictated by the machine code with `// INFERRED:` and open
questions with `// UNRESOLVED:`.

**Shared declarations** go in `src/include/unk/` (one header per area, such as `process.h` or
`ndlib-io.h`). Add to the existing header for the area instead of creating per-person extern headers, and keep
declarations identical everywhere.

**Formatting.** There is no automatic formatter yet. Match the surrounding files: a header comment naming
the TU, its address range and the evidence for the file name; 4-space indentation; braces on the same line;
comments that explain *why*, not *what*. `src/shared/ndlib/process/process-mgr.cpp` is a good example.

**Code quality rules.** Every function follows the rules Q1-Q14 in
[docs/code-quality.md](docs/code-quality.md): no codegen steering, no assembly, no decompiler leftovers,
fields by name, shared types only, no model or tool names in comments, and the rest. Rules marked REFUSE
are not accepted in a pull request; FLAG rules are accepted and counted as debt.

## 6. Compile and compare

```powershell
python tools/tlou.py build --only <your file> -v
```

Every `@func` gets one result:

| Result | Meaning | Counts as |
|---|---|---|
| `MATCH` | bytes identical after relocation masking, every reference verified | byte-identical |
| `MATCH*` | bytes identical, some references not yet resolved | compiling only, until resolved |
| `MISMATCH` | code differs; `-v` shows a side-by-side instruction diff | compiling |
| `UNMAPPED` | the marker could not be tied to a compiled symbol | fix the marker |

**Compiling is the requirement. Byte-matching is a bonus.** The original compiler is a proprietary SDK
build, so many correct functions will never match exactly. Do not distort readable code to chase a match.
When a near-miss teaches something about the compiler, write it down in
[docs/toolchain.md](docs/toolchain.md).

## 7. Record your results

```powershell
python tools/tlou.py set <addr> --agent <yourname> --name <Name> --name-source string-evidence --signature "int Name(Foo* p)" --confidence medium --notes "assert text in own body"
python tools/tlou.py build --only <your file> --record   # raises verification to `compiles` for what compiled
python tools/tlou.py check                              # must exit 0
python tools/tlou.py release <addr>... --agent <yourname>
```

Run `python tools/tlou.py set --help` for every option. Status and verification move together:
`reconstructed` needs `compiles`, `matched` needs `byte-matched`, `equivalent` needs `emulation-tested`.
The CLI and `check` both refuse anything else. Before you set a signature, run
`python tools/tlou.py abi <addr> --check "<prototype>"` and resolve every `CONTRADICTION`.

## 8. Open a pull request

Commit your source, the changed `db/curated/*.csv` files and any documentation. Commit a function's curated
row in the same commit as its source file; the pre-commit hook enforces this. Do not commit `db/tlou.sqlite`,
`build/`, `analysis/` or anything from `CUSA00552/` (they are git-ignored; keep it that way).

Your pull request description should say:

* which TUs or functions you worked on, and your `--agent` name;
* what `build` reported (compiled files, MATCH / MATCH* / MISMATCH counts);
* that `check` passes;
* what is unresolved, with `UNRESOLVED:` notes pointing at it;
* which AI models or tools helped, if any.

Name AI models in the commit message with a trailer so the website can credit them:

```text
reconstruct ndlib/io prefetch (TU 1180)

AI-Model: <model name>
AI-Tokens-Input: 1250000      (optional)
AI-Tokens-Output: 84000       (optional)
AI-Cost-USD: 12.40            (optional)
```

`Co-Authored-By:` trailers from AI providers are recognised too.

## 9. Review

A reviewer:

1. reruns `python tools/tlou.py build` and `python tools/tlou.py check --strict` on the branch;
2. spot-checks functions against `disasm`, starting with every `INFERRED` and `UNRESOLVED` note;
3. checks that every new name has an evidence class that the notes justify;
4. checks the REFUSE rules of [docs/code-quality.md](docs/code-quality.md) by reading the diff;
5. checks that statuses match verification, and that nothing from the game was committed;
6. after merging, runs `python tools/tlou.py progress` so `docs/PROGRESS.md` stays current; the
   maintainer refreshes the README progress tables and the website from it.

Reviews are about correctness, not style points. Expect questions about evidence.

## AI-assisted contributions

AI-assisted work is welcome with any model or coding agent. The project is model-agnostic and no provider is
required. The rules are the same as for everyone, and you are responsible for what you submit.
[AGENTS.md](AGENTS.md) holds the rules in the form coding agents read automatically, and
[docs/ai-agents.md](docs/ai-agents.md) explains how to brief an agent, keep agents from overlapping, and
review their output, with copy-paste prompts for setup and for reconstruction work.

## Other ways to help

* **Structures and types**: recover class layouts and vtables ([docs/structures/type-system.md](docs/structures/type-system.md)).
* **Name review**: check proposals in `db/curated/name_proposals_*.csv` against their evidence.
* **Verification**: help build the emulation-based differential tester ([docs/verification.md](docs/verification.md)).
* **Matching research**: study why near-misses differ ([docs/toolchain.md](docs/toolchain.md)).
* **Documentation**: write up a subsystem in `docs/subsystems/`.

## Getting help

Open an [issue](https://github.com/seralliser/TLOUDecomp/issues) with the command you ran, its output and
the function address. Never attach game files or disassembly dumps.
