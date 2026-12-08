# Contributing

Read `LEGAL.md` first. Then `docs/WORKFLOW.md`, which is the operating protocol
(claims, evidence classes, status vocabulary, source markers).

## Non-negotiable rules

1. Do not rush or skip analysis.
2. Do not fabricate function names, signatures, or types. Record the evidence class.
3. Do not mark incomplete work as reconstructed. The CLI enforces status/verification pairs.
4. Claim before working; never work on a function someone else holds.
5. Document what you learn, including what remains unresolved.
6. Keep `ROADMAP.md` and `docs/PROGRESS.md` current.
7. Integrate small and often.
8. Never modify anything under `CUSA00552/`.
9. Back up (`git commit` or copy `db/curated/`) before changing project infrastructure.
10. Accuracy and completeness outrank visible progress.

## Setup

* Python 3.10+ with `capstone` (`numpy` optional).
* Place your own extracted copy of the game in `CUSA00552/` (must contain `eboot.elf`,
  the decrypted main executable; SHA-256 of the reference image is in `tlou.py stats`).
* `python tools/tlou.py db build` generates `db/tlou.sqlite` (about 3 seconds) and
  loads the tracked curated knowledge from `db/curated/*.csv`.

## Where things live

| Path | Contents | Tracked |
|---|---|---|
| `CUSA00552/` | your game files (read-only input) | no |
| `tools/` | analysis and verification tooling | yes |
| `db/curated/` | names, signatures, statuses, claims, NID names, module map | yes |
| `db/tlou.sqlite` | generated database | no |
| `src/` | reconstructed source, mirroring the original tree | yes |
| `docs/` | reports, subsystem and structure documentation | yes |
| `analysis/`, `build/`, `asm/` | generated intermediates | no |
