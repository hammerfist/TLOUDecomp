# src/t1ps4/game/: game-specific code

Original `t1ps4/src/game/` (TUs 23-688 plus some of 0-22, about 6.8 MB, 23,940 functions: the largest
module). Everything specific to *The Last of Us* built on gamelib: NPC AI (behaviours, skills, components,
controllers, coordinators, knowledge), the player, multiplayer game code, interactables, HUD, tasks,
menus, weapons, vehicles. Module map and sizes: `docs/subsystems/overview.md` sections 4-5. No game
write-up yet.

Source path mapping: `t1ps4/src/game/<dir>/<file>.cpp` → `src/t1ps4/game/<dir>/<file>.cpp`. Only about
half of the TUs carry a path string (327 of 669); the rest are in `src/unsorted/` and follow this file.

## Dependencies and headers

Sits on top of everything: gamelib (game objects, script, state script, level), ndlib (process,
`BoundFrame`, util), ailib (posts) and corelib. Common headers: `unk/process.h`, `unk/game-object.h`,
`unk/bound-frame.h`, `unk/nd-interactable.h`, `unk/behavior.h` (AI behaviour base), `unk/state-script.h`
(net), `unk/simd-vec.h`. Many base classes the game derives from (`Character`, `NdGameObject`, `Process`)
are declared in gamelib/ndlib headers: extend those through their owners, do not redeclare them here.

## Conventions

* `t1ps4/game` TUs do not carry the ndlib per-TU helper pair.
* Most files write the `__FILE__` string once as a macro (`#define <AREA>_FILE "c:/perforce/..."`) and pass
  it to `RECON_ASSERT`; it is the path evidence quoted in the file header. Follow that pattern.
* Class names come from type-registration records (`docs/structures/type-system.md` lists the registered
  hierarchy, including the `Behavior*` and `Npc` types with vtables and sizes). A class without such a record
  stays `Unk_XXXXXXX` (or an `inferred` name, said so in the header comment).
* Very large TUs (`npc.cpp` 188 KB, `npc-script-funcs.cpp` 94 KB, `locomotion-controller.cpp` 103 KB) may be
  shared by several agents: each claims an address range with `next --range`, edits only its own
  functions, and keeps functions in address order. Still one file per TU.
* Prefer leaf-first inside this module: `weapon` and `interactable` before `player` and `ai`; `net` and
  `menu` last (`overview.md` section 7).

## Common mistakes

* Assuming a game class's layout from the gamelib base alone: game subclasses add members from the base's
  data size; check the factory's allocation size.
* Treating functions that have no callers and no table references as dead or unimportant: record their
  role as UNRESOLVED rather than guessing it.
* Naming a field from a debug-menu label or UI string without saying it is `inferred`.
