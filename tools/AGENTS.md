# tools/: project tooling

Python tooling that every agent depends on. `tlou.py` is the only entry point agents use; its commands live
in `tlou_re/` (`cli.py` dispatch, `db.py` schema and curated export, `check.py` linter, `build.py` compile
and compare, `objdiff.py`, `abi.py`, `emu.py`, `ghidra.py`, `nids.py`, `progress.py`). Analysis scripts
(`map_modules.py`, `module_report.py`, `scan_*.py`, `workstream_report.py`) write reports and
`db/curated/` proposals. Command reference: `docs/WORKFLOW.md`; verification semantics:
`docs/verification.md`.

## Rules

* **Changing a tool changes every agent's results.** Tool changes are lead work: do not edit `tools/` as a
  side effect of a reconstruction task. Report the problem in your final report (or a "Workflow and tool
  problems" section of the subsystem write-up, as `corelib-pilot.md` does).
* **Never weaken a guard**: the status/verification pairing in `set` and `check`, claim atomicity in
  `next`/`claim`, or the relocation masking in `objdiff`. Those are what make status values trustworthy.
* **Concurrency.** Many agents run `tlou.py` at once against one `db/tlou.sqlite` and `db/curated/*.csv`.
  The curated export is lock-protected and replaced atomically (`db.py`); temporary files are named per
  process. Keep both properties in any change; `tests/test_export_concurrency.py` exercises them.
* **No game material.** Tools may read `CUSA00552/` and the database but must write only to `db/`,
  `build/`, `analysis/`, `asm/` or a scratch folder, never into the repository's tracked text beyond
  `db/curated/` and generated docs.
* **Standard library + capstone** (and unicorn for `emu`). Do not add dependencies without the user's
  approval.
* **LF line endings.** Open files with `newline=''` when rewriting them on Windows.

## Validation after a change

```powershell
python tools/tlou.py abi --selftest
python tools/tlou.py check --selftest
python tools/tlou.py progress --selftest
python tools/tlou.py objdiff --selftest
python tools/tlou.py emu --selftest
python tools/tests/test_export_concurrency.py
python tools/tests/test_check_staged.py
python tools/tlou.py check
```
