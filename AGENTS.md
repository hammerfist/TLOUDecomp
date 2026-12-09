# Instructions for AI coding agents

This file is read automatically by many coding agents. It applies to every agent and every model working
in this repository. Humans: the same rules are explained in [CONTRIBUTING.md](CONTRIBUTING.md).

The project reconstructs *The Last of Us Remastered* (PS4, CUSA00552, patch 1.11) as readable C++ that
compiles and is compared against the original machine code. Read these before changing anything:
[LEGAL.md](LEGAL.md), [docs/WORKFLOW.md](docs/WORKFLOW.md), [docs/verification.md](docs/verification.md),
[docs/ai-agents.md](docs/ai-agents.md).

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

## Source conventions

* Path mirrors the original tree when the TU's source path is known (`shared/src/ndlib/x.cpp` →
  `src/shared/ndlib/x.cpp`), otherwise `src/unsorted/tu_NNNN.cpp`.
* `// @func 0x00XXXXXXX` directly above every reconstructed function (add `sym=<mangled>` when ambiguous).
* `// INFERRED:` for anything not dictated by the machine code, `// UNRESOLVED:` for open questions.
* Shared declarations go in `src/include/unk/` (one header per area); never create private extern headers.
* Match the style of neighbouring files; do not distort readable code to force a byte match.

## When you finish

Report: functions completed, build results (compiled, MATCH, MATCH*, MISMATCH), names added with their
evidence, and everything still unresolved. If the user commits, name the model in the commit message with
an `AI-Model: <model name>` trailer.
