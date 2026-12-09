# src/include/: shared declarations

The headers here are **not original headers**. They are the project's provisional declarations, and the
place where parallel agents most often collide.

## compat/

Project-written declarations of standard C/POSIX functions that the game imports from the system libc
(`compat/README.md`). Standard signatures only. **No Sony SDK headers are used or may be added**, and no
game types belong here.

## unk/

One header per area: `process.h` (ndlib process system), `game-object.h` (gamelib class hierarchy),
`state-script.h`, `script.h`, `gamelib-script.h`, `level.h`, `ndlib-io.h`, `ndlib-memory.h`,
`ndlib-util.h`, `text.h`, `corelib-memory.h`, `memory.h`, `job.h`, `msg.h`, `hash.h`, `assert.h`,
`nd-tu-statics.h`, the `sce-*.h` system-library imports, and others. List the directory before adding one.

### Edit protocol

1. **Look first.** Search for the type, function or global (`rg <addr|name> src/include`). A declaration
   exists once; reuse it.
2. **Owner.** Most headers name an owner at the top (the agent that created the area); `git log` tells you
   for the rest. Others may append; they do not reorder, reformat or rewrite existing declarations.
3. **Re-read immediately before editing**, keep the edit small, and keep declarations identical to what the
   `.cpp` files define (the build will not catch every mismatch between a declaration and a definition
   in another TU).
4. **Changing an existing declaration** (signature, field type, layout) affects every file that includes
   it: build every affected file (`rg -l '"unk/<header>"' src`), and list the change under "shared-header
   changes" in your report and in the subsystem write-up.
5. **New header** only for a new area, named after it (`unk/<area>.h`), with the standard top comment:
   scope (original directory, TUs), `NOT an original header.`, owner, evidence tags.
6. Per-agent or per-TU "externs" headers are not allowed for new work.
   (`src/shared/corelib/corelib-pilot-externs.h` is a pilot leftover: move its declarations to `unk/` when
   their owning TU is reconstructed.)

### Content rules

* Evidence tags on fields and roles: `[V]` read/written as described (give the address), `[N]` name from
  image text, `[I]` inferred.
* A field is declared only at an offset the code touches; padding arrays fill the gaps. Record sizes and
  vtable addresses (`vt_XXXXXXX`, slot count) that the code proves.
* Placeholder names follow the root rules (`Unk_`, `sub_`, `g_`, `vf_`). Do not give a type a real name
  without evidence (type-registration strings are evidence: `docs/structures/type-system.md`).
* Functions shared between areas are declared in the header of the area that *defines* them.

## Common mistakes

* Declaring the same function twice with different parameter types in two headers.
* Adding a field to a class from one caller's view without checking the constructor and other users.
* Pulling a large header into another for one type: forward-declare instead.
