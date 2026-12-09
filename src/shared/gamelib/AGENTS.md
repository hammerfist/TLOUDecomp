# src/shared/gamelib/: game framework library

Original `shared/src/gamelib/` (TUs 709-1009, about 2.7 MB). Shared game framework built on ndlib: the
game-object class hierarchy, characters and navigation, level loading and spawners, script natives and
state scripts, Havok integration, audio front end, cutscenes, save data, tasks.

## Areas, write-ups and headers

| Directory | Content | Read | Header |
|---|---|---|---|
| `gameplay/` | `NdLocatableObject` → `NdGameObject` → drawable/simple/attachable/rigid-body/`Character`, controls, id groups, character manager | `docs/subsystems/gamelib-gameplay.md` | `unk/game-object.h` |
| `gameplay/nav/`, `gameplay/ai/` | nav mesh/grid, action packs, nav blockers; animaction controller | (none yet; class notes in `unk/nav.h`) | `unk/nav.h` |
| `level/` | level manager, want-load, load registry, game/data loading, entity spawners | `gamelib-level.md` | `unk/level.h` |
| `script/` | `ScriptArgIterator`, script natives | `gamelib-script.md` | `unk/gamelib-script.h` |
| `state-script/` | `StateScript`, `SsInstance`/`SsProcess`, `SsContext`, tracks, manager | `gamelib-state-script.md` | `unk/state-script.h` |
| `ndphys/` | Havok bridge: allocator, phantoms, ragdoll table | (none yet) | `unk/game-object.h` |
| `audio/` | ARM, sfx process, lip sync, subtitles, vox controller | (none yet) | `unk/sfx-process.h` |
| `cutscene/`, `save/`, `player/`, `tasks/`, `util/`, `render/` | smaller areas | (none yet) | |

The class tree with vtable addresses, slot counts and data sizes is in `gamelib-gameplay.md` ("Class
hierarchy"); names and parents there come from type-registration records (`string-evidence`).

## Conventions

* **Class layout.** A derived class's members start at its parent's data size (Itanium tail-padding reuse).
  Data sizes come from constructors and factories. Vtables run to 200+ slots: add slots to `game-object.h`
  with their offset and evidence, never renumber.
* **Script natives** are registered by name; the registration string is `string-evidence` for the native.
  Arguments are unpacked through `ScriptArgIterator` (about 1,600 call sites): reuse its declared methods.
  `gamelib-script.md` lists original bugs that are kept as compiled.
* **Type registration**: `sub_0beb8e0(rec, name, SID(name), factory, heap size, SID(parent))` in the TU's
  static initialiser is the source of class names and parents.
* gamelib TUs do not carry the ndlib per-TU helper pair, except some `audio/` TUs (check the TU's first two
  functions).

## Dependencies

Down: ndlib (process, script, io, util, anim, render) and corelib. Up into `t1ps4/game` only through
virtuals and registered factories. `ndphys/` holds most of the call edges into Havok (651 of 757), and
`audio/` is the main caller of Scream: declare those interfaces, never reconstruct the libraries.

## Common mistakes

* Adding a field to `NdGameObject`/`Character` because one subclass touches that offset: it may belong to
  the subclass (check the data-size boundaries in the hierarchy table).
* Giving a class a name from a script native or a debug-menu label instead of its registration record.
* Proposing a virtual-signature change by editing the header: list it under "Proposed virtual-signature
  corrections" in `gamelib-gameplay.md` unless you own the class.
