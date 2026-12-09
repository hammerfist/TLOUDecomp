# gamelib/script (TUs 841-844, 991)

Owner: recon-gscript. Shared declarations: `src/include/unk/gamelib-script.h` (new). It
includes `unk/script.h`, `unk/process.h`, `unk/level.h`, `unk/state-script.h`,
`unk/startup.h` and `unk/bound-frame.h`. Field tags in the header: [V] verified access,
[I] inferred role, [N] name from image text.

## Files and status

| TU | File | Functions | Status | MATCH / MATCH* |
|---|---|---|---|---|
| 841 | `src/shared/gamelib/script/nd-script-arg-iterator.cpp` | 52 | 49 reconstructed, 3 matched | 3 / 0 |
| 842 | `src/unsorted/tu_0842.cpp` (no path) | 7 | 7 matched | 7 / 0 |
| 843 | `src/shared/gamelib/script/script-manager-menu.cpp` | 5 | 3 reconstructed, 2 matched | 2 / 0 |
| 844 | `src/shared/gamelib/script/nd-script-funcs.cpp` | 438 | 408 reconstructed, 30 matched | 30 / 12 |
| 991 | `src/shared/gamelib/script/nd-phys-script-funcs.cpp` | 39 | 39 reconstructed | 0 / 2 |

Totals: 541 functions, 499 reconstructed and 42 matched. No function is left `named`.
Every file compiles (`tlou.py build --only gamelib/script/`, `--only tu_0842.cpp`).

The byte matches are low. The reasons are shared by every native:
* The original reaches the `required` / `advance` ints with `lea reg,[rip+g]; mov esi,[reg]`.
  Our clang emits one `mov esi,[rip+g]`.
* The argument registers are shuffled in a different order before the iterator
  constructor call.

Frame sizes match (checked on `round`, 0x813570: push r14/rbx, sub rsp 0x30).
`ScriptArgIterator` is declared as 0x30 bytes, with an unused padding qword at +0x28.

## ScriptArgIterator (TU 841)

The class name is the lead's inferred name, taken from the file name. The evidence is:
* The member name `m_argc` and the method `GetDebugColor` come from the assert
  `customColorIdx <= m_argc` in `GetDebugColor`.
* `NextFloat` and `NextStringId` are inferred names from the lead.

The other accessors keep `sub_` names. The header gives each one a role comment.

The object is `{m_argc, m_argv, m_index, m_expected, m_self, m_name}`.

Accessor patterns:
* **Shape:** every accessor reads `argv[m_index]` when `m_index < m_argc`, and increments
  the index when `advance` is set.
* **Required arguments:** the "required" variants report an error when the value is
  missing or invalid.
* **Error printf:** `sub_08118f0` is the error printf. It is empty in this build:
  * Inside TU 841 it was inlined away, together with its format strings. Only the
    native-name lookup survives: `LookupNativeKey(m_self); m_name = ""`.
  * The other TUs still call it, with their real format strings.
* **Globals for the flags:** natives pass the .data ints g_1520710 (1, "required") and
  g_1520714 (1, "advance") rather than constants.
* **Zero flag values:** g_1647b94 and g_1647b98 are zero bss ints.
  * g_1647b94 is "optional".
  * g_1647b98 is used as "don't advance".
* **Optional first argument:** `sub_0811940` makes the first argument optional inside a
  state-script track that has arguments.

Typed lookups:
* **Processes:** looked up by user id through `g_processMgr`.
* **Game objects:** looked up with `sub_07eaa10`, optionally with a type-bit or type-id
  check.
* **Entity spawners:** looked up through a 32-slot round-robin cache (g_1647ba0, index
  g_1647ca0) that sits in front of the level manager.
* **Levels:** looked up by name id.
* **State-script items:** the current instance, the current event, and the instance of a
  process.
* **Special id:** 0xffb75566 stands for the current state-script instance. Its string is
  UNRESOLVED (likely "self").

**Debug colours:** an enum from 0 to 9.
* Values 0-8 are black, white, red, green, blue, cyan, magenta, yellow and orange.
* Value 9 is a custom colour: three floats in a later argument.

## Natives (TUs 844, 991)

**Count:** 426 registrations in TU 844, covering 424 functions.
* display and print-string share one function.
* format and sprintf share one function.

The rest of TU 844 is two shared bodies, helpers and the static initialiser.

**Naming:**
* **Native names:** come from the registration records built in each TU's static
  initialiser (0x82b5c0, 0x96d230). Each record is
  `sub_0bc3b70(&rec, &fn, StringToStringId(name, true))`. These are strong
  string-evidence names in the DB.
* **C++ identifiers:** stay `sub_XXXXXXX`.
* **`__FUNCTION__` names:** some functions carry their own `__FUNCTION__` string, and
  those names are used:
  * DcGroundPrintsType, DcGroundPrintsEnable and DcGroundPrintsDisable
  * DcSpawnSnowDisturb, DcFacingPointP, DcFacingPointXZP and DcLookupSymbol
  * GetDcEnumName and GetDcEnumNameId
  * the DcWaitRaycast* family

**Areas covered by TU 844, by address:**
* maths and quaternions, then camera
* joypad (pad state from `unk/ndlib-io.h`), screenshots and render settings
* spawners and levels
* joint overrides and locator maths (rotate / transform / blend / radial and projected
  locators, AP references)
* nav mesh, regions, push objects and slides
* particles, then water and reflections
* tasks (task graph g_164a780), then strings (`format` uses the printf-style formatter
  sub_08284f0)
* DC symbols and enums, then script modules (add-import-module / add-load-module)

**The default-value block:** g_1647cb0, 0x90 bytes, built by the TU 844 static
initialiser. It holds:
* a BoundFrame
* a zero vector at +0x60
* an identity locator at +0x70

**Physics natives (TU 991):**
* **What they cover:** gravity, collision layers, body velocity, damping and friction,
  impulses, gadgetry, power ragdoll, and the kick / wait raycast and spherecast queue.
* **Request queue:**
  * It is double buffered: two buffers of 200 requests at g_16e3500, guarded by the
    spin lock g_16e34e0.
  * The request objects are 0x150 bytes.
  * Ray requests use vtable 0x14e92b0 and sphere requests use 0x14e92f0.

### Original bugs kept as compiled (selection)
* **GetDebugColor, bool overload:** returns false even after writing a custom colour.
* **disable-joint-override:** moves the last entry into the freed slot but never clears
  the last slot.
* **wait-raycast-hit-nothing?:** tests request flag 0x100. Only kick-spherecast
  initialises the flags.
* **format formatter (sub_08284f0):**
  * `%%` prints "%%".
  * A trailing `%` reads past the terminator.
* **wrap-string:** copies one extra character per line and reads past the terminator on
  the last line.
* **Arguments read and ignored:** is-on-screen?, set-joypad-rumble, set-physics-gravity,
  set-water-offset and others.
* **Missing NULL checks:**
  * rotate-quat-toward allocates its result before checking the arguments.
  * Several transforms return the allocation even when the argument check fails.
* **Messages:** joypad-stick-pressed-towards-screen-space? prints the error strings of
  joypad-stick-pressed-towards?.

## TUs 842 and 843

* **TU 842:** seven `return 0` stubs. Only sub_08131f0 has a caller; it is a lookup by
  string id that returns NULL.
* **TU 843:** the debug menu of loaded script modules.
  * The menu shows load time, memory use and symbol count per module.
  * The "Dump symbols to TTY" callback is an empty stub.
  * UpdateScriptMenu is named by its assert function string. It calls virtual slot +0x30
    of the root menu with "Bin Files".
  * The builder (sub_0813240) has no reference in the image.

## Shared-header changes

* **New file:** `unk/gamelib-script.h`.
  * It defines ScriptArgIterator, Unk_Color, Unk_Vec3f, Unk_SV / Unk_SVPtr / Unk_SVFloat
    and RECON_REGISTER_NATIVE (guarded).
  * It declares provisional callees.
* **No edits to other shared headers.**
* **State-script callees:** it uses the `SsContext*` / `SsInstance*` / `EntitySpawner*`
  types of `unk/state-script.h` and `unk/level.h`. Declarations that conflicted on return
  type (sub_0761c10, sub_0764c10) were removed in favour of theirs.

## Open questions

* **Local view of the iterator:** `src/unsorted/tu_1204.cpp` still has its own copy of
  ScriptArgIterator. That copy names +0x14 `pad_14` and +0x20 `field_20`, and it could
  switch to `unk/gamelib-script.h`.
* **sub_0bbe000 / sub_0bbdd90:**
  * They are declared `void` in script-manager.cpp and level.h, but they return
    AddModuleRequest's result in al.
  * add-import-module and add-load-module return that value. They call through a cast
    (`Unk_AddModuleFn`).
* **Error messages:** the strings of the errors that were compiled out inside TU 841 are
  unknown.
* **Unexplained ids:**
  * 0xffb75566
  * the 6-value enum of `sub_0811b10`
  * property 0x7dbc3381 (`sub_0812c40`)
  * the pointee types of the four identical pointer-or-default accessors
* **Locally declared callees:** many callees in other subsystems are declared locally with
  inferred prototypes, listed in the DECLS block of each file. Candidates for shared
  headers:
  * camera (TU 741), joypad, water (TU 1422)
  * particles, task graph (TUs 848/849)
  * havok-side rigid-body and cast-job functions (TUs 935/939/958)
* **Duplicated helpers:** `sub_0c81270` and placement `operator new` are declared in
  several files.
* **Class names:** no class names for game objects (nd-game-object.cpp, TU 818). Their
  virtual slots (+0x388, +0x418, ...) are called through raw vtable casts.
