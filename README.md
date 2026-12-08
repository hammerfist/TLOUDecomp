# TLOU Remastered (PS4, CUSA00552) – source reconstruction

A research project to reconstruct the executable of *The Last of Us Remastered*
(PS4, patch 1.11) into readable, maintainable, verifiable C++ source, as the
foundation for an eventual native PC implementation that runs on game data
supplied by the user from their own legally obtained copy.

**No game files are included or may be added.** See `LEGAL.md`. The repository
is private research material until it has had legal review.

## Status

Milestone 1 (executable analysis) and Milestone 2 (infrastructure) are in
progress; see `ROADMAP.md`, `docs/reports/M1-assessment.md`, and
`docs/PROGRESS.md`.

## The target at a glance

| | |
|---|---|
| Image | `eboot.elf`, PS4 SCE ELF (ET_SCE_DYNEXEC), x86-64, image base 0 |
| Build | `t1ps4final-1.11`, release configuration, SDK 4.008.061 |
| Code | 17.3 MB, 58,870 functions, 3.9 M instructions |
| Translation units | 2,529 (recovered from unwind tables), 897 with a proven `.cpp` path |
| Imports | 643 functions + 34 data symbols from 50 system modules (by NID) |
| Compiler | orbis-clang (Itanium C++ ABI), frame pointers, no exceptions |

## Quick start

```
python tools/tlou.py db build      # generate db/tlou.sqlite from your own eboot.elf
python tools/tlou.py stats         # image summary and progress
python tools/tlou.py func 10d40    # everything known about main()
python tools/tlou.py disasm 10d40  # annotated disassembly
```

## Documentation

* `docs/WORKFLOW.md` – how agents and contributors work (claims, evidence, statuses)
* `docs/toolchain.md` – compiler, ABI, matching feasibility
* `docs/platform/` – PS4 system library usage and porting notes
* `docs/subsystems/` – module map and subsystem write-ups
* `docs/structures/` – vtables, type system, recovered layouts
* `docs/verification.md` – verification ladder and tools
