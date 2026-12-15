# Instructions for AI coding agents

This file is read automatically by many coding agents. It applies to every agent and every model working
in this repository. Humans: the same rules are explained in [CONTRIBUTING.md](CONTRIBUTING.md).

The project reconstructs *The Last of Us Remastered* (PS4, CUSA00552, patch 1.11) as readable C++ that
compiles and is compared against the original machine code. Read these before changing anything:
[LEGAL.md](LEGAL.md), [docs/WORKFLOW.md](docs/WORKFLOW.md), [docs/verification.md](docs/verification.md),
[docs/ai-agents.md](docs/ai-agents.md).

**Objective.** Every reconstructed function compiles in the project build, is traceable to its address with
a `// @func` marker, and is as close to the original as the evidence allows: functional equivalence is the
target, byte-matching is opportunistic ([docs/toolchain.md](docs/toolchain.md)). Accuracy and completeness
outrank visible progress.

## Hard rules

1. **`CUSA00552/` is read-only.** Never modify, move, delete or commit anything in it. The only file you may
   create there is `eboot.elf`, converted from the user's own `eboot.bin` with ps4_unfself during setup.
2. **Never put game material in the repository**: no executables, modules, archives, assets, keys, SDK
   files, disassembly listings, hex dumps or tables of game strings. Short quotes used as evidence (an
   assert string, a file path) are fine.
3. **Claim before you work.** Use `python tools/tlou.py next --agent <name> --count <N> --tu <TU>` (or
   `claim`). Work only on functions you hold. Release what you do not finish. Never edit a function another
   agent holds.
4. **No fabricated names.** Record a name only with an evidence class (`nid-hash`, `sdk-known`,
   `library-match`, `string-evidence`) and the evidence in `notes`. A behaviour-based name is `inferred`.
   Otherwise keep the placeholders `sub_XXXXXXX`, `g_XXXXXXX`, `vt_XXXXXXX`, `Unk_XXXXXXX`.
5. **Ghidra output is evidence, never source.** Do not copy its names, types or layouts; never cite it.
6. **No inflated status.** Change status only through `tlou.py set` and `tlou.py build --record`. Compiling
   is not behavioural verification. `MATCH*` and `MISMATCH` are not byte-identical.
7. **Do not run `tlou.py db build`** while other agents are working, and do not install software or
   download files without the user's approval.
8. **Do not commit or push** unless the user asks you to.
9. **Own scratch folder.** Write temporary files only in `<scratch>/<agent>/` (your `--agent` name), never
   elsewhere in a shared scratch folder.
10. **No invented behaviour.** Every statement in a function body comes from the disassembly. Never fill a
    gap with what the code "probably" does, never write a stub that pretends to be a reconstruction, and never
    "fix" an original bug: keep it and say so in a comment. If you cannot determine something, write
    `// UNRESOLVED:` and leave it visible.

## Instruction hierarchy

Instructions are layered. This file holds the project-wide rules. Directories under `src/` (and `tools/`)
carry their own `AGENTS.md` with what is specific to that subsystem: responsibilities, files, headers,
idioms, neighbours and known pitfalls. The nearer file adds to this one; it never relaxes a hard rule.

```text
AGENTS.md                         project-wide rules (this file)
src/AGENTS.md                     reconstruction technique shared by all source: codegen idioms, matching
  include/AGENTS.md               shared declarations (unk/, compat/): ownership and edit protocol
  unsorted/AGENTS.md              TUs without a known source path (tu_NNNN.cpp)
  platform/AGENTS.md              SDK runtime code (crt0)
  shared/common/AGENTS.md         start-up, main loop, allocator setup
  shared/corelib/AGENTS.md        memory, jobs/threads, containers, messages: the leaf library
  shared/ndlib/AGENTS.md          process system, io, script, text, util, anim, render, net, ...
  shared/gamelib/AGENTS.md        game objects, level, script natives, state scripts, physics glue, audio
  shared/ailib/AGENTS.md          AI post generation and utilities
  t1ps4/game/AGENTS.md            game-specific code: AI, player, net, interactables, HUD
tools/AGENTS.md                   the Python tooling itself
```

Detailed findings (layouts, vtable slots, lifecycle, open questions) live in `docs/subsystems/*.md` and
`docs/structures/`; the `AGENTS.md` files point to them instead of repeating them.

## Agent workflow

1. **Locate.** Find the TU (`tlou.py func <addr>`) and the deepest file you will modify. Read every
   `AGENTS.md` from the repository root down to that file's directory, and the `docs/subsystems/` write-up
   it names. (Claude Code and several other agents load these automatically; read them yourself if yours
   does not.)
2. **Claim** the functions (whole TUs preferred). Stay inside your claim and your TU's file.
3. **Study** `func`, `disasm` and `abi` for each function; read the existing source of the TU, its callers
   and callees, and the shared headers in `src/include/unk/` it will use.
4. **Reconstruct** (below), reusing existing declarations and names.
5. **Build and validate**: `tlou.py build --only <file> -v` until it compiles; resolve every `abi`
   CONTRADICTION; record with `build --record` and `set`; `tlou.py check` must exit 0.
6. **Document**: put findings in the TU's file header and the `docs/subsystems/` write-up. Update the
   *nearest* `AGENTS.md` only with a durable convention, idiom or pitfall that the next agent in that
   directory needs (a few lines, with the evidence). Never edit another subsystem's `AGENTS.md` to suit your
   work; if the root rules look wrong, report it instead of changing them.
7. **Release** your claims and **report** (see *When you finish*).

## Working loop

```powershell
python tools/tlou.py list --tu <TU> --unclaimed            # find free work
python tools/tlou.py next --agent <name> --count 20 --tu <TU>
python tools/tlou.py func <addr>                           # callers, callees, strings, references
python tools/tlou.py disasm <addr>                         # ground truth
python tools/tlou.py abi <addr> --check "<prototype>"      # resolve every CONTRADICTION
python tools/tlou.py ghidra <addr>                         # optional second opinion
python tools/tlou.py build --only <file> -v                # must compile; report MATCH/MATCH*/MISMATCH honestly
python tools/tlou.py build --only <file> --record
python tools/tlou.py check                                 # must exit 0
python tools/tlou.py release <addr>... --agent <name>
```

## Function reconstruction requirements

* **Signature from evidence.** Arguments and return type come from `abi` register dataflow and the callers;
  signedness from the compare/extend instructions, not from names or assert text. Keep an existing
  signature from the database or a shared header unless the machine code contradicts it, and then fix it
  everywhere and say why.
* **Types and fields.** A structure field exists only at an offset the code actually touches; name it only
  with evidence (assert text, string), otherwise `m_XX`/`field_XX` style by offset as the neighbouring files
  do. Mark layout guesses `// INFERRED:`.
* **Constants** are the values in the code. Decode masks and tables instead of guessing their meaning.
* **Control flow** follows the disassembly, including redundant checks, asserts (not `noreturn`) and
  original bugs.
* **Third-party and SDK code is not reconstructed** (Havok, Scream, FIOS2, zlib, crypto, ICE, pffft,
  Gnm/Gnmx/GpuAddress, OrbisAnim by default): declare the interface only.
  See [docs/subsystems/overview.md](docs/subsystems/overview.md) section 3.

## Source conventions

* Path mirrors the original tree when the TU's source path is known (`shared/src/ndlib/x.cpp` →
  `src/shared/ndlib/x.cpp`, `t1ps4/src/game/y.cpp` → `src/t1ps4/game/y.cpp`), otherwise
  `src/unsorted/tu_NNNN.cpp`.
* `// @func 0x00XXXXXXX` directly above every reconstructed function (add `sym=<mangled>` when ambiguous).
* `// INFERRED:` for anything not dictated by the machine code, `// UNRESOLVED:` for open questions.
* Shared declarations go in `src/include/unk/` (one header per area); never create private extern headers.
* Match the style of neighbouring files; do not distort readable code to force a byte match.
* Naming: `sub_`/`g_`/`tls_`/`vt_`/`vf_`/`Unk_` placeholders by address (table in
  [CONTRIBUTING.md](CONTRIBUTING.md)); a descriptive role goes in `notes`, not in the name. Duplicate short
  names fail `check` (`E-NAME-DUP`): qualify them (`Unk_Class::Init`).
* Every source file starts with a header comment: original path (or TU number), address range, function
  count and the evidence for the path. Do not name the agent, model or tool in comments (Q10): that
  goes in the commit trailer.

## Code quality rules (Q1-Q14)

Every function also follows the rules in [docs/code-quality.md](docs/code-quality.md), with examples and
fixes there. REFUSE means do not commit code that breaks the rule; FLAG means it is accepted but counted
as debt.

| Rule | Level | In short |
|------|-------|----------|
| Q1 No codegen steering | REFUSE | no optimisation pragmas/attributes, barriers or `volatile` locals to force bytes |
| Q2 No assembly | REFUSE | no inline asm statements or `.s` files; asm labels binding a symbol name are fine |
| Q3 No decompiler leftovers | REFUSE | no `undefinedN`, `CONCAT`, `param_N`, `uVar`, `local_1c`, `in_EAX` |
| Q4 Fields by name | REFUSE | no offset arithmetic on a type the headers lay out; unknown fields are flagged |
| Q5 Shared types only | REFUSE | no private copy of a shared type; file-local overlays are flagged |
| Q6 One name, one address, one definition | REFUSE | `tlou.py check` E-NAME-DUP |
| Q7 Matched in its real file | REFUSE | `matched` only when byte-exact in the full build of its TU file |
| Q8 Real translation units | REFUSE | files follow the original TUs; one flag set per file |
| Q9 Real names | FLAG | names need an evidence class; placeholders are counted |
| Q10 Clean comments | REFUSE | no model/tool/run names, internal paths or e-mails in comments |
| Q11 Builds clean | REFUSE | no new compiler warnings; match the file's style |
| Q12 Third-party code stays out | REFUSE | interfaces only; public sources unmodified under `third_party/` |
| Q13 Second-executable cross-check | FLAG | should match other builds of the same code where available |
| Q14 Semantics-neutral shaping is counted | FLAG | byte-shaping is declared with a `// Q14:` comment |

No automated lint exists yet: check these yourself before you report, and say which ones you could not
meet.

## Modularity

* **One original TU, one file.** Do not merge TUs into one file or split one TU across files; the file
  boundary is evidence. Small helpers stay in their TU even when short.
* **One definition per function.** Before writing a function, search `src/` for its address
  (`rg 0x00XXXXXXX src`); if it already exists, use it, never redefine it.
* **Explicit dependencies.** Cross-TU and cross-subsystem calls go through declarations in
  `src/include/unk/`, never through ad-hoc `extern` lines in a `.cpp` file. A call into another subsystem is
  a declaration in that subsystem's header, added following [src/include/AGENTS.md](src/include/AGENTS.md).
* Keep inferred class/struct layouts in the area header that owns them; a file-local overlay is allowed only
  for a type no other TU touches, and must be marked as such.

## Coordination between agents

* Claims are the lock: `next` and `claim` are atomic; `check` reports stale claims. Give parallel agents
  disjoint TUs, each with its own `--agent` name and scratch folder.
* You own only the functions you hold claims for, even inside a shared file. Do not reformat, rename or
  "tidy" code outside your claim; re-read a shared file right before editing it and keep edits local.
* Shared headers are the main conflict point: re-read before editing, append small edits, never reorder or
  rewrite another area's declarations ([src/include/AGENTS.md](src/include/AGENTS.md)).
* When you commit (only when asked), stage each function's `db/curated/` rows in the same commit as its
  source file. The pre-commit hook in `tools/hooks/` refuses rows whose source file is not staged; never
  bypass it with `--no-verify`.
* If you need a change in someone else's function or header area, describe it in your report (or in the
  subsystem write-up under "proposals") instead of making it.

## When you finish

Report: functions completed, build results (compiled, MATCH, MATCH*, MISMATCH), names added with their
evidence, shared-header changes, dependencies on unreconstructed code, and everything still unresolved. If
the user commits, name the model in the commit message with an `AI-Model: <model name>` trailer.
