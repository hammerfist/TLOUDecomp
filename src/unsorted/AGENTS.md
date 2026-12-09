# src/unsorted/: TUs without a known source path

`tu_NNNN.cpp` (four-digit TU id) holds a translation unit whose original `.cpp` path is not evidenced by a
`__FILE__` or other path string. The TU id is the unit of ownership: one TU, one file.

## Rules

* **File header** states the TU, its address range and function count, and *why* the path is unknown
  (for example "no source-path string; sits between `ndlib/text/parser.cpp` (TU 1380) and
  `ndlib/text/languagemanager.cpp` (TU 1382)"). `tu_1381.cpp` is a good model.
* **Module label is not a path.** `db/curated/tu_modules.csv` gives a module per TU with an evidence class
  and confidence (`docs/subsystems/overview.md` section 1). Neighbour interpolation is medium confidence at
  best: use it to choose the right `include/unk/` header and the right subsystem `AGENTS.md` to follow
  (read the one for the module, e.g. `src/shared/ndlib/AGENTS.md` for an ndlib TU), never to invent a
  file name.
* **Moving a file out** of `unsorted/` happens only when a path string for that TU is found: record the
  evidence, move it with `git mv` to the mirrored path, and run `check` (markers are keyed by address, not by
  path). Do not move another agent's file while they hold claims in it.
* **Do not merge** neighbouring unsorted TUs into one file, even when they look like one class.

## Common mistakes

* Naming the file after a guessed class (`foo-manager.cpp`): the name stays `tu_NNNN.cpp`.
* Applying ndlib conventions (`ND_TU_STATIC_HELPERS`) to a TU that does not contain the two per-TU helper
  copies: check the first two functions of the TU first.
