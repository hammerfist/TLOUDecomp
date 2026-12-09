# gamelib/state-script (TUs 755-765, 977)

Owner: recon-ss. Shared declarations are in `src/include/unk/state-script.h` (new), with one
section per TU. It includes `unk/process.h` and `unk/text.h`. Field tags in the header:
[V] verified access, [I] inferred role, [N] name from image text.

State scripts are the DC-defined per-object scripts: states, `(on ...)` handlers, track
groups and tracks of lambdas. These TUs hold the following parts:
* the data definitions (`StateScript`);
* the running instance and its process (`SsInstance`, `SsProcess`);
* the per-job execution context (`SsContext`);
* the track-group and track runtime;
* the waitable actions;
* the animation helpers;
* the manager, the debug menus and the source-file viewer.

## Files and status

| TU | File | Functions | Status | MATCH / MATCH* |
|---|---|---|---|---|
| 755 | `src/shared/gamelib/state-script/ss-animate.cpp` | 58 | 49 reconstructed, 9 matched | 9 / 4 |
| 756 | `src/shared/gamelib/state-script/ss-context.cpp` | 31 | 30 reconstructed, 1 matched | 1 / 3 |
| 757 | `src/shared/gamelib/state-script/ss-instance.cpp` | 110 | 97 reconstructed, 13 matched | 13 / 1 |
| 758 | `src/shared/gamelib/state-script/ss-menu.cpp` | 28 | 27 reconstructed, 1 matched | 1 / 3 |
| 759 | `src/unsorted/tu_0759.cpp` (no path) | 17 | 16 reconstructed, 1 matched | 1 / 0 |
| 760 | `src/shared/gamelib/state-script/ss-action.cpp` | 10 | 7 reconstructed, 3 matched | 3 / 0 |
| 761 | `src/shared/gamelib/state-script/state-script.cpp` | 37 | 24 reconstructed, 13 matched | 13 / 0 |
| 762 | `src/shared/gamelib/state-script/ss-track.cpp` | 24 | 20 reconstructed, 4 matched | 4 / 0 |
| 763 | `src/shared/gamelib/state-script/ss-animate-simple.cpp` | 25 | 23 reconstructed, 2 matched | 2 / 2 |
| 764 | `src/shared/gamelib/state-script/ss-track-group.cpp` | 69 | 53 reconstructed, 16 matched | 16 / 2 |
| 765 | `src/shared/gamelib/state-script/ss-manager.cpp` | 115 | 97 reconstructed, 18 matched | 18 / 8 |
| 977 | `src/shared/gamelib/state-script/ss-file.cpp` | 9 | 9 reconstructed | 0 / 0 |

Totals: 533 functions, 452 reconstructed and 81 matched (plain MATCH). Another 23 are
MATCH*, which are recorded as reconstructed. Every file compiles. MATCH* and MISMATCH
mean the bytes are not identical.

## Main types (unk/state-script.h)

| Type | Size | Notes |
|---|---|---|
| `StateScript` | 0x58 | DC data. Holds the name id, variables, initial state, options and the states array (`Unk_SsStateDef`, 0x10). Each state holds handlers (`Unk_SsHandlerDef`, 0x38; kinds start/end/event/update). +0x40 is the source path. |
| `SsInstance` | 0x1c8 | Running script. vtable 0x14db1a8. Holds the owner handle, current state, spawner/region, variables and watches. |
| `SsProcess` | 0x2a0 | `Process` subclass that embeds `SsInstance` at +0xc8. Type record g_163b198 ("SsProcess"). |
| `SsContext` | 0x308 | Per-job stack of 16 frames {instance, group, track, event, event process}. `m_curStackIndex` is at +0x300 and a per-job reference count at +0x304. |
| `Unk_SsGroupInstance` | 0x6a0 | A running `(on ...)` block. Candidate name "SsTrackGroup" (assert text `SsTrackGroup::kMaxTrackCount`). |
| `SsTrackGroupProcess` | 0x780 | The group process. The group is at +0xd0, the TU 759 signals at +0x140 and `m_bDone` at +0x770. |
| `Unk_SsTrackInstance` | 0x50 | One track: its definition, program counter, waited signal and continuation. |
| `Unk_SsSignals` (TU 759) | 0x5c0 | Script signals of a group. |
| `Unk_SsAction` | 0x28 | Waitable action. Holds the actor and waiter handles, an argument and flags {inited, started, notified, quiet}. Notify sends the waiter an event, with the waiter as both sender and target. |
| `SsAnimate` / `Unk_SsAnimateSimple` | - | Animation helpers. vtables 0x14db110 (17 slots) and 0x14db3a0. |
| `Unk_SsManager` | 0x118 | The global g_1642b90. Handles logging, selection, the region-context sender (`m_regionContextLock`), the observer, and spawn/destroy hooks. |
| `SsSourceFile` | - | Script source text loaded for the call-stack display (TU 977). |

`SsBroadcastFutureEvent` and `ScriptFailDelay` are `Process` subclasses defined in ss-manager.cpp.

### SsContext (TU 756)

The contexts live in a corelib hash table `m_contextHash`, keyed by job id (g_163b120): 0x20
nodes, with a spin lock at +0x50.
* `CreateSsContextForJobId` and `DeleteSsContextForJobId` reference-count the entry of the
  active job.
* `sub_0761c30` returns the context of the job, as follows:
  * Before the table is initialised it returns the default context g_163ae10.
  * For a job without an entry it returns the table's end node, after copying g_163ae10
    into it. This is a quirk kept as compiled.
* `BeginExec` and `EndExec` push and pop frames.
* Two families of getters read the frames:
  * The strict getters (`ScriptInstance`, `GroupInstance`, `TrackInstance`) assert that a
    frame exists.
  * The lenient getters (`GetScriptInstance`, `GetGroupInstance`, `GetTrackInstance`)
    return NULL when the stack is empty.
* `GetEvent` prefers the event copy in the live `PersistentEvent`.
* `sub_0762be0` formats the call stack ("STATE SCRIPT CALL STACK"). Its printing callers
  have the output compiled out.

## Names added (with evidence)

All are `string-evidence` unless noted otherwise.
* **Assert `__FUNCTION__` or assert text in the TU itself:**
  * TU 756: CreateSsContextForJobId, DeleteSsContextForJobId, HasSsContextForJobId,
    BeginExec, EndExec, ScriptInstance, GroupInstance, TrackInstance, GetScriptInstance,
    GetGroupInstance, GetTrackInstance, GetEvent, GetScriptName, GetGroupName, GetTrackName.
  * TU 760: Start, Notify.
  * TU 761: StateScript.
  * TU 762: EndForeachInGroup.
  * TU 757: Deserialize, GetNetTimeSeconds, AddWatchInt, AddWatchEvent, KillAllTrackGroups.
  * TU 755: OverrideApOrigin, GetOwner, HookGetPluggableStateId, RequestStartAnimation,
    StartAnimation, NotifyAnimationDone, HookFadeToState, SendCameraUpdate,
    IsEventAnimateValid, HandleEventAnimate.
  * TU 763: Unk_SsAnimateSimple::HandleEventAnimate, TryHandleEvent.
  * TU 764: Init.
  * TU 765: CompareGos, CollectSsInstances, SetRegionContextSender, OnSpawnStateScript,
    OnDestroyStateScript, WalkForUnload.
  * TU 758 (menus): RepopulateScriptSelectionMenu, PopulateScriptSelectionSubMenu,
    UpdateSelectIgcByNameMenu, AddItem, Compare, WalkCountSelectableScriptInstances,
    WalkGatherSelectableScriptInstances.
  * TU 977: SsSourceFile::Load.
* **Type-registration strings:** the `$TypeFactory` and destructors of SsProcess,
  SsTrackGroupProcess, SsBroadcastFutureEvent and ScriptFailDelay.
* **`inferred`:** SsInstance::SsInstance / ~SsInstance.

The lenient getters keep their `sub_` symbols in source, because other TUs already declare
them (`unk/gamelib-script.h`, `unk/level.h`).

The name `QuickSort` was removed from 0x779db0 (now `sub_`). That function is an
instantiation of the `corelib/util/bigsort.h` QuickSort template. The name stays with the
corelib instance at 0xc86420, and nothing identifies this instance's element type.

## Header edits outside the state-script header

* **`src/include/unk/level.h`** (TU 757 work): `sub_0761c10` and `sub_07624b0` now return
  `SsContext*` and `SsInstance*`.
* **`unk/gamelib-script.h`:** not edited. `sub_0762610` (returns `void*`) and `GetEvent`
  are declared identically in state-script.h.
* **`Unk_SsManager`:** the bytes +0x35/+0x36 are now `field_35` / `field_36`, used by the
  call-stack dump.
* **`sub_07787f0`:** now `SsSourceFile* (Unk_SsManager*, const char* path)`.
* **`sub_076f3c0` (StateScript):** takes a second, unused `const char*` argument. The
  manager passes "".

## Unresolved

* **Class names:** the manager, the group instance (candidate "SsTrackGroup"), the
  action, the signals, and the context table.
* **Base virtual signatures:** in `unk/process.h`, the base `Process` declares
  vf_68 / vf_118 / vf_140 without parameters. The SsProcess versions take one, so they are
  declared as non-overriding virtuals.
* **Unknown message and type ids:**
  * Ids: 0xdbb01bf4, 0x0a14ad5a, 0x5339a92d.
  * Action cancel and animation done: 0x5ff6cfa9, 0x6f86970a.
  * The handler-kind SIDs.
  * Process types 0xc013a7cd and 0xcde4b742.
* **Roles still unknown:**
  * sub_0763290 (returns 0, 11 npc `$script` callers).
  * The users of the return value of sub_0774e30.
  * The argument mismatches of sub_0a77060 and sub_0a7b8e0.
* **Kept as compiled:**
  * QuickSort (0x779db0) is passed a byte count as its stack size.
  * The temp-allocator `new[]` buffers are never freed.
  * Deserialize uses a stale bit count.
  * sub_0777b90 can dereference NULL.
  * `ScriptInstance` asserts on the group pointer.
  * The call-stack dump passes the event text as a format string.
* **ss-context.cpp:** the job-table helpers are written out of line, while the original
  inlines them into the call-stack dump. sub_0774bd0 is called without the group `this`
  that the original passes (and ignores).
