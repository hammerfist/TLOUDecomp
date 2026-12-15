# gamelib/gameplay (TUs 783-822)

The game-object class hierarchy and its helpers: NdLocatableObject, NdGameObject
and the classes derived from them (drawable, simple, attachable, rigid-body,
character, rope, cloth, particle spawners), plus id groups, spline trackers,
interact/prop/effect controls, the character manager and the faction table.
Reconstructed in Phase 3d by recon-obj (lead) and forks recon-obj-a .. -j.

Shared declarations: `src/include/unk/game-object.h` (class hierarchy, every vtable
slot, field layouts, per-TU sections). Evidence tags: [V] seen in the code, [N] name
from a string in the image, [I] inferred.

## Results

1,249 functions: 168 matched (byte-matched), 1,019 reconstructed (compiles), 62
named (role notes in the DB). Build: MATCH 168, MATCH* 108, MISMATCH 911. No
function is left unanalyzed or decompiled.

| TU | Source path | Functions | matched | reconstructed | named | other | MATCH / MATCH* / MISMATCH |
|---|---|---|---|---|---|---|---|
| 783 | nd-drawable-object.cpp | 28 | 7 | 21 | 0 | 0 | 7 / 5 / 16 |
| 784 | nd-prop-control.cpp | 50 | 2 | 47 | 1 | 0 | 2 / 1 / 46 |
| 785 | particle-spawner.cpp | 13 | 2 | 11 | 0 | 0 | 2 / 1 / 10 |
| 786 | nd-interactable.cpp | 85 | 16 | 63 | 6 | 0 | 16 / 1 / 62 |
| 787 | targetable.cpp | 10 | 2 | 8 | 0 | 0 | 2 / 0 / 8 |
| 788 | - (tu_0788.cpp, curve cache) | 11 | 0 | 11 | 0 | 0 | 0 / 0 / 11 |
| 789 | - (tu_0789.cpp, Annotation) | 10 | 1 | 9 | 0 | 0 | 1 / 5 / 4 |
| 790 | - (tu_0790.cpp, health control) | 57 | 22 | 35 | 0 | 0 | 22 / 1 / 34 |
| 791 | id-group.cpp | 82 | 3 | 79 | 0 | 0 | 3 / 6 / 73 |
| 792 | - (tu_0792.cpp, recent keys) | 9 | 1 | 8 | 0 | 0 | 1 / 0 / 8 |
| 793 | nd-process-ragdoll.cpp | 11 | 1 | 10 | 0 | 0 | 1 / 2 / 8 |
| 794 | nd-effect-control.cpp | 17 | 1 | 16 | 0 | 0 | 1 / 2 / 14 |
| 795 | nd-simple-object.cpp | 36 | 3 | 32 | 1 | 0 | 3 / 9 / 23 |
| 796 | character-leg-raycaster.cpp | 19 | 2 | 13 | 4 | 0 | 2 / 0 / 13 |
| 797 | - (tu_0797.cpp) | 1 | 0 | 1 | 0 | 0 | 0 / 0 / 1 |
| 798 | - (tu_0798.cpp, SimplePhysicsObject) | 5 | 0 | 5 | 0 | 0 | 0 / 0 / 5 |
| 799 | - (tu_0799.cpp, character natives) | 12 | 1 | 11 | 0 | 0 | 1 / 0 / 11 |
| 800 | nd-player-joypad.cpp | 27 | 4 | 22 | 1 | 0 | 4 / 0 / 22 |
| 801 | character.cpp | 85 | 13 | 71 | 1 | 0 | 13 / 12 / 59 |
| 802 | nd-particle-tracker.cpp | 22 | 1 | 21 | 0 | 0 | 1 / 5 / 16 |
| 803 | nd-simple-particle-tracker.cpp | 9 | 1 | 8 | 0 | 0 | 1 / 1 / 7 |
| 804 | smoke-bomb-list.cpp | 10 | 1 | 9 | 0 | 0 | 1 / 0 / 9 |
| 805 | - (tu_0805.cpp, NdRigidBodyObject) | 13 | 0 | 13 | 0 | 0 | 0 / 4 / 9 |
| 806 | spline-tracker.cpp | 67 | 12 | 55 | 0 | 0 | 12 / 0 / 55 |
| 807 | character-manager.cpp | 21 | 5 | 15 | 1 | 0 | 5 / 0 / 15 |
| 808 | process-phys-rope.cpp | 46 | 7 | 37 | 2 | 0 | 7 / 5 / 32 |
| 809 | - (tu_0809.cpp, NdLocatableObject) | 34 | 3 | 31 | 0 | 0 | 3 / 5 / 26 |
| 810 | - (tu_0810.cpp) | 1 | 1 | 0 | 0 | 0 | 1 / 0 / 0 |
| 811 | - (tu_0811.cpp, faction table) | 21 | 0 | 21 | 0 | 0 | 0 / 0 / 21 |
| 812 | - (tu_0812.cpp, movement selection) | 28 | 2 | 11 | 15 | 0 | 2 / 1 / 10 |
| 813 | nd-attachable-object.cpp | 60 | 3 | 52 | 5 | 0 | 3 / 15 / 37 |
| 814 | nd-game-object-collector.cpp | 8 | 0 | 8 | 0 | 0 | 0 / 0 / 8 |
| 815 | - (tu_0815.cpp, WaterfallEffectSpawner) | 6 | 0 | 6 | 0 | 0 | 0 / 0 / 6 |
| 816 | particle-multi-spawner.cpp | 12 | 2 | 10 | 0 | 0 | 2 / 0 / 10 |
| 817 | - (tu_0817.cpp) | 3 | 1 | 2 | 0 | 0 | 1 / 1 / 1 |
| 818 | nd-game-object.cpp | 264 | 38 | 206 | 20 | 0 | 38 / 14 / 192 |
| 819 | process-char-cloth.cpp | 18 | 5 | 8 | 5 | 0 | 5 / 0 / 8 |
| 820 | nd-bg-anim-object.cpp | 16 | 3 | 13 | 0 | 0 | 3 / 6 / 7 |
| 821 | character-lip-sync.cpp | 4 | 1 | 3 | 0 | 0 | 1 / 0 / 3 |
| 822 | nd-buoyant-object.cpp | 18 | 1 | 17 | 0 | 0 | 1 / 6 / 11 |

Files with a source path are in `src/shared/gamelib/gameplay/`; the others are in
`src/unsorted/tu_0NNN.cpp`.

## Class hierarchy

Each name and parent comes from the class's type-registration record [N]. The
record is built by `sub_0beb8e0(rec, name, SID(name), factory, heap size,
SID(parent))` in the TU's static initialiser. Data sizes come from the
constructors and factories [V]. A derived class's members start at its parent's
data size (Itanium tail-padding reuse).

```
Process (unk/process.h, 0xc8)
+- NdLocatableObject          vt_14e06e0  58 slots   data 0x13c   TU 809
|  +- NdGameObject            vt_14e14c0  201 slots  data 0x3b8   TU 818 (abstract: null factory)
|  |  +- NdDrawableObject     vt_14dba70  203        0x3e0        TU 783
|  |  |  +- NdSimpleObject    vt_14dd7e0  208        0x410/0x420  TU 795
|  |  |  |  +- NdSimpleObjectLarge vt_14dde70        0x420        TU 795
|  |  |  |  +- NdBgAnimObject vt_14e2228             0x3ae0       TU 820
|  |  |  |  +- NdBuoyantObject vt_14e2950            0x440        TU 822
|  |  |  +- NdAttachableObject vt_14e08d8 211        0x6a0        TU 813
|  |  |  |  +- NdMultiAttachable vt_14e3028          0x6c0        TU 823 (not in this batch)
|  |  |  |     +- ProcessCharCloth vt_14e1b80        0x740        TU 819
|  |  |  +- NdRigidBodyObject vt_14df908  203        0x520        TU 805
|  |  |  |  +- SimplePhysicsObject vt_14de548         0x520        TU 798
|  |  |  +- ProcessPhysRope   vt_14e0018  206        0x660        TU 808
|  |  +- Character            vt_14debd0  293        0x5e8        TU 801 (abstract)
|  |     +- NdProcessRagdoll  vt_14dce08             0x609        TU 793 (abstract)
|  +- ParticleSpawner         vt_14dc1a0  58         0x178        TU 785
|  |  +- WaterfallEffectSpawner vt_14e10a8           0x260        TU 815
|  +- ParticleMultiSpawner    vt_14e1288  58         0x1a0        TU 816
+- Annotation                 vt_14dc4a8  48         0x100        TU 789
+- DynamicIdGroup             vt_14dca10             0x200        TU 791
|  +- OrphanedIdGroup         vt_14dcba0             0x220        TU 791
+- NdParticleTracker          vt_14df598  49         0x380        TU 802
+- NdSimpleParticleTracker    vt_14df778  48         0x160        TU 803
ProcessSnapshot -> NdLocatableSnapshot (TU 809) -> NdGameObjectSnapshot (TU 818)
```

Other classes in the image derive from these. Examples are SimpleBeam, TripWire,
ProcessPickup and ProjectileProcess. Their type records name NdSimpleObject,
NdDrawableObject, NdAttachableObject, NdGameObject or NdLocatableObject as the
parent.

Notes:
- Character's vtable has 293 slots. Slot +0x660 is a pure virtual, and the image
  stores it as a data import, not a function pointer. A scan that stops at the
  first non-function entry therefore counts only 204 slots. Other abstract
  classes may be cut short the same way.
- 0x7be6f0 was recorded as NdProcessRagdoll's constructor. It installs
  Character's vtable and the NpcStandIn and PlayerBase factories call it, so it
  is `Character::Character` (corrected in the DB).
- NdLocatableObject's data size is 0x13c, not the 0x140 that the factory
  allocates. NdGameObject's constructor writes +0x13c.

## Key layouts (details in game-object.h)

- **NdLocatableObject**:
  - +0xd0 BoundFrame (m_boundFrame)
  - +0x130 spawner (vf_138 / vf_140 get and set it)
  - +0x138 bind-spawner id
- **NdGameObject**:
  - +0x144 flags
  - +0x148 draw control
  - +0x150 anim control
  - +0x158 anim data (pool g_172ad80)
  - +0x160 event sink / prop owner interface
  - +0x168 attach system
  - +0x170 Unk_Targetable
  - +0x178 faction index
  - +0x198 m_pScriptInst (SsInstance*) [N]
  - +0x20c physics handle
  - +0x210 composite body
  - +0x260 nav blocker
  - +0x278 platform control
  - +0x280 child list
  - +0x2f0 U16 flags
  - +0x2f8 probe-tree weight controls
  - +0x380 mesh instances
  - +0x390 locator saved by freeze
- **NdDrawableObject**:
  - +0x3b8 SsAnimate control
  - +0x3c0 layer pairs
  - +0x3d8 prop control
- **Character**:
  - +0x3e8 health control (Unk_HealthCtrl, TU 790)
  - +0x3f0 / +0x400 process handles
  - +0x478 / +0x47c ragdoll blend times
  - +0x498 alternative composite body
  - +0x57c / +0x580 view-cone angles
- **Helpers**:
  - Unk_Targetable (TU 787): 15 spots
  - Unk_EffInfo (TU 794): 0x190 bytes
  - Unk_FactionTable g_1645f10 (TU 811)
  - SmokeBombList (TU 804)
  - Unk_SplineTracker / AutoSplineTracker (TU 806)
  - NdInteractControl (TU 786, kept in the .cpp)
  - Unk_PropControl (TU 784, kept in the .cpp)

## Vtable slots

Slots are named `vf_<byte offset from the vptr>`, as in Process. The signatures of
the slots a class introduces were generated from `tlou.py abi` over every
implementation in every descendant vtable. Their parameter counts are lower
bounds, and the types (U64 / float) are placeholders [I].

**Process slots overridden by the game-object classes:**

| Slot | Role | Evidence |
|---|---|---|
| +0x10 | relocate (delta, lo, hi) | process.h; NdGameObject 0x7e1400 |
| +0x58 | go to state "Active" | state records |
| +0x60 | Init(spawn info) | SpawnProcess |
| +0x68 | second init step (spawn info) -> 0 / error | SpawnProcess 0xa81243 passes rsi |
| +0x78 | event handler | |
| +0x80 | returns a constant (0x18 NdGameObject, 0x20 NdAttachableObject, 0x40 NdParticleTracker) | |
| +0x98 | script-instance update | |
| +0xc0 | event dispatch to the script instance and SsProcess children | |
| +0xc8 | ChangeParentProcess | process.h |
| +0xf0..+0x110 | typed lookups (key, out) for StringId / U64 / float / int / bool | fork a |
| +0x118 / +0x120 | save / load the script instance (bit stream) | 0x7e3ce0 -> 0x7640e0 |
| +0x130 | debug position text | |
| +0x138 / +0x140 | get / set spawner | 0x36600 / 0x36610 |
| +0x148 | debug flag letters | |
| +0x158 | OnKillProcess | |
| +0x168 | NdGameObject::ProcessDispatchError | string |
| +0x170 / +0x178 | create / refresh snapshot | |

**Slots introduced by NdLocatableObject:**

| Slot | Role |
|---|---|
| +0x180 | initial locator (spawn info) |
| +0x1a8 | BindToRigidBody |
| +0x1b8 / +0x1c0 | hooks before / after a rebind |

**Slots introduced by NdGameObject (+0x1d0 .. +0x640, 143 slots):**

| Slot | Role |
|---|---|
| +0x1d8 | GoToInitialScriptState [N] |
| +0x1e8 | GetInteractControl (assert 'pInteractable->GetInteractControl() == this') |
| +0x230 / +0x238 | disable / enable animation (DisableAnimation [N]) |
| +0x240 / +0x248 | freeze / unfreeze |
| +0x270 | skeleton name id |
| +0x2c0 | skeleton id (tail-calls GetSkeletonId) |
| +0x288 | allocate shader-instance parameters |
| +0x298 / +0x2a0 | one / three vector parameters |
| +0x2f8 | forward an event to the state-script manager or the event sink |
| +0x340 / +0x348 / +0x350 | pre-update / body update / post-update; return void (corrected) |
| +0x358 | cloth update |
| +0x360 | spawn options |
| +0x380 | create the composite body |
| +0x388 | single rigid body |
| +0x390 | apply to bodies |
| +0x3a8 | has collision data |
| +0x408 | refresh the bound-frame parent |
| +0x418 | rigid body by attach id |
| +0x428 / +0x430 | hide / show |
| +0x438 | platform object in the binding chain |
| +0x448 | create the +0x2c0 object |
| +0x458 | start following a spline |
| +0x460 | effect id |
| +0x470 / +0x478 | kill listener |
| +0x480 / +0x488 / +0x490 / +0x5f0 | spawn-tag predicates |
| +0x4b0 / +0x4b8 / +0x500 | interaction listener |
| +0x4c8 | returns -1 (ProcessCharCloth: cloth id) |
| +0x580 | probe-tree weight control |
| +0x588 | visibility check |
| +0x5b8 | ProcessUpdateInternal [N] |
| +0x5c0 | anim data |
| +0x5c8 | tint |
| +0x5d0 | anim control |
| +0x5d8 | default layers |
| +0x5e0 | add meshes |
| +0x5e8 | mesh flags |
| +0x600 / +0x608 | nav blocker polygon from bounds / from collision (UpdateNavBlockerPolyFromCollision [N, assert]) |
| +0x610 | AddAmbientOccludersToDrawControl [N] |
| +0x640 | "missing use-shader-instance-params" warning |

**Slots introduced by subclasses:**

| Class | Slots |
|---|---|
| NdDrawableObject | +0x648 GetNumAnimateLayers [I], +0x650 |
| NdSimpleObject | +0x658 .. +0x678 (+0x658 takes spawn info) |
| NdAttachableObject | +0x658 .. +0x690; +0x670 / +0x678 request "Dropped" / "NetDropped" |
| Character | +0x648 go "Dead"; +0x680 leg raycaster; +0x6c0 dead or ragdolled; +0x798 has ragdoll; +0x7a0 ragdoll upkeep; +0x7d0 view-cone test; +0x7f0 joint locator; +0x830 target handle; +0x8c0 after registration |
| ProcessPhysRope | +0x658 reset; +0x660 follow (attach); +0x668 stop following |

## process.h fix (vf_68 / vf_118 / vf_140)

`Process` declared these three slots without parameters. The state-script
overrides take one, so before this fix they did not override.

| Slot | Fixed declaration | Evidence |
|---|---|---|
| vf_68 | `I32 vf_68(Unk_ProcessSpawnInfo*)` | SpawnProcess passes the spawn info in rsi at 0xa81243. SsProcess 0x7699b0 and NdGameObject 0x7debb0 read rsi. The base 0xa7da70 returns 0 in eax. |
| vf_118 | `void vf_118(void* pStream)` | The overrides pass rsi to the SsInstance serialiser 0x7640e0. |
| vf_140 | `void vf_140(EntitySpawner*)` | The overrides store rsi as the spawner, paired with vf_138. |

Process::vf_68 / vf_140 in process.cpp and SsProcess::vf_68 in ss-instance.cpp were
adjusted, and `class EntitySpawner;` was forward-declared in process.h. A full
rebuild kept every previous MATCH.

## Header unification (Phase 3c files touched)

- **level.h:** `struct Unk_AttachObj;` became `typedef NdGameObject
  Unk_AttachObj;`. It is the same object: slot +0x418 is NdGameObject::vf_418.
- **gamelib-script.h:** `sub_07cd6c0` now returns `NdLocatableObject*`, not
  `void*`. These two changes let game-object.h, level.h and gamelib-script.h be
  included together.
- **nd-script-funcs.cpp:** its local `struct Unk_AttachObj;` was removed. The
  file compiles with the same MATCH set.

The raw-offset uses of game objects in the Phase 3c files were not converted
to the new classes. Candidates for that work:
- the BoundFrame at +0xd0 in ss-instance.cpp / ss-context.cpp;
- `m_pScriptInst` at +0x198;
- the slot +0x418 calls in entity-spawner.cpp.

## Names added in this phase (string-evidence)

**Function names from the function's own assert or message strings:**
- NdGameObject::ProcessDispatchError (0x7e0430)
- InitPlatformControl (0x7e7310)
- SetNavBlocker (0x7e6540)
- Shutdown (0x7eab40)
- NdDrawableObject::GetAnimateCtrl (0x7a7800)
- Unk_DrawableAnimCtrl::GetSimpleController (0x7a7ee0)
- IsRagdollPhysicalized (0x7bee70)
- GetCharacterHandle (0x7c9b10)
- GetLastTransferSpline (0x7c5740)
- SetTempLayerMask (0x7ccd80)
- InteractableActiveSet::Add (0x7acef0) and ::Remove (0x7ad1a0)
- NdInteractControl::GetAvailability (0x7ad750) and ::Init (0x7ae120)

**Constructor name corrected:** Character::Character (0x7be6f0).

**Earlier evidence:** type, state and native names (`$TypeFactory`,
`$StateFactory`, `$script::...`) come from registration records named before
this phase.

**Used in source but not recorded as function names:**
- member names from assert text: m_pScriptInst, m_numMappings, m_storedProps,
  m_maxCharacterCount, m_numSmokeBombs, m_tempLayerMaskActive;
- UpdateNavBlockerPolyFromCollision (slot +0x608, assert function name).

## Proposed virtual-signature corrections (not yet applied)

The forks implemented these with the generated signatures and cast inside or
called the raw slot. To apply one, change the base declaration and every
override together, then keep the MATCH set.

**Return types:**

| Return type | Slots |
|---|---|
| bool | Character +0x668, +0x6c0, +0x6c8, +0x750, +0x7b8, +0x838, +0x918; NdGameObject +0x2e0, +0x3d0, +0x420; NdAttachableObject +0x660 |
| pointer | NdGameObject +0x3a8, +0x440, +0x4a8 (U64 is fine there); Character +0x7a8; NdDrawableObject +0x650 |
| U32 | NdGameObject +0x1e0, +0x2c0 |
| float | Character +0x920 |
| process handle | Character +0x800, +0x830 |
| nothing (void) | NdGameObject +0x288, +0x2a0, +0x3c0, +0x470; Character +0x710, +0x770, +0x778 |

**Returned through a hidden pointer:**
- NdGameObject +0x258 / +0x618 return a `Locator`; +0x410 returns `Unk_Vec4`.
- Character +0x7f0 returns a `Locator`; +0x690 returns a 24-byte struct.

**Parameters:**

| Slot | Proposed parameters |
|---|---|
| NdGameObject +0x418 | `RigidBody* (StringId32 attachId)` |
| NdGameObject +0x2e8 / +0x2f0 | `bool (BoundFrame* / Locator* out)` |
| NdGameObject +0x2c8 | has a fifth argument on the stack |
| NdLocatableObject +0x180 | `Unk_ProcessSpawnInfo*` |
| NdLocatableObject +0x1a8 | `const RigidBody*` |
| NdLocatableObject +0x1c0 | `(RigidBody*, Locator by value, RigidBody*)` |
| NdSimpleObject +0x658 / +0x378 | `Unk_ProcessSpawnInfo*` |
| Process +0xa8 | `(bucket, kind)` |
| Process +0xf0..+0x110 | `bool (StringId32 key, T* out)` |
| spawn-info slots +0x08..+0x40 | `(key, const T* default)` getters; +0x30 returns Vec4 by sret, +0x40 takes `(key, U32* out, n, def)` |

**Game interface (level.h):**
- +0x60 player process by index
- +0x68 player handle
- +0x78 player faction index
- +0x80 player screen index
- +0xa8 `Unk_IdList* (StringId32)`

## Open questions

- **Still `named`** (62): mostly multi-KB functions, each with a role note in
  the DB:
  - NdGameObject Init (+0x60), vf_68, vf_78, vf_10, InitTextureInstanceTable,
    ProcessUpdateInternal, FastAnimDataUpdateBoundAndSkinning,
    DisableAnimation;
  - NdAttachableObject Init / Active::Update / vf_680;
  - ProcessCharCloth (5);
  - NdSimpleObject Init;
  - Character's 5.3 KB ragdoll update 0x7c0960;
  - ProcessPhysRope Init / vf_348;
  - 15 TU 812 movement-selection functions;
  - the interact-control approach / view tests;
  - the leg-raycaster per-foot update.
- **Byte-matching blockers** common to the batch:
  - The original stores vptrs as `lea vtable; add rax, 0x10`, a GOT-style
    vtable address. Our -fPIE build folds the offset.
  - The original reads globals through a loaded address.
  - The original inlines memsets as ymm stores; our clang calls memset.
  - The original uses unaligned vector moves.
  - Many register-allocation and order differences remain.
- **Unidentified class names:** the manager, joypad, raycaster, lip-sync,
  listener and hook objects, and TU 812's candidate records.
- **NdMultiAttachable** (TU 823) fields +0x6a0..+0x6bc are written by
  ProcessCharCloth through raw offsets.
- **Inconsistent declarations:** sub_0774bd0 / sub_07748e0 are declared without
  parameters in state-script.h but are called with one. `Unk_CurveCache`
  (tu_0788.cpp) must become shared before TU 812's 0x7cf970 can be written.
- **Original bugs kept:**
  - DynamicIdGroup insert 0x7b3900: it looks like it loops forever when a
    later part exists.
  - TU 788 duplicate check 0x7b1140 reads the wrong index.
  - The probe-tree weight-control list keeps a freed node.
  - GetAttachLocator leaves its output uninitialised when both ids are 0.

## fx/splashers.cpp (TU 857): NdGameObject +0x180 / +0x188 helpers (render-51)

`src/shared/gamelib/fx/splashers.cpp`, 32 of 51 functions reconstructed (compiles; clang 3.8.1: 13 MATCH, 4 MATCH*).
- `NdGameObject::vf_3c0` (0x7eb190) creates two helpers. Both are file-local views with placeholder names, because no other TU reads their fields:
  - **Unk_SplasherJoints** (0x110 bytes, at +0x180):
    - +0x08: script definition (Unk_ScriptPointer). The definition's +0x08 is an array of 0x70-byte joint records with ids at +0x00 and +0x08.
    - +0x20 / +0x28: 0xf0-byte entries and their count.
    - +0x30: ray-cast job.
    - +0x108: set when the definition has both joints 0x1a3967e3 and 0x6aa61c99.
  - **Unk_Splashers** (0x14a0 bytes, at +0x188):
    - +0x00 / +0x08: the owner and its joint set.
    - +0x10: script definition, whose first word is a count.
    - +0x30: 64 states of 0x50 bytes; the extra state at +0x1430 is used for a negative index.
- The native `spawn-splasher-effect` (effect id, object, joint id) and 0x849730 call 0x848520 (not reconstructed) with the joint index and `LookupPointer(effect id)`.
- `SplasherUpdateDebugObjectMenu` only clears the menu and adds a separator in this build. Its debug-memory assert fires whenever a menu is given.
- Still open: InitJointInfo 0x845580, the water-detector update 0x845b80 and the spawn/update chain 0x846f20 / 0x847cf0 / 0x848260 / 0x848520 / 0x848f20, plus 0x8477a0, 0x848170 and 0x8481f0. They need the 0xf0-byte joint entry and the definition record layouts. The full list is in the file header.
- Proposal for nd-game-object.cpp's owner: its local `extern`-style declarations of 0x845390 / 0x845450 / 0x8478e0 / 0x847970 / 0x847a80 / 0x8477a0 / 0x8479c0 / 0x8453c0 could move to a header. The prototypes here keep their `void*` / `NdGameObject*` parameters.

### Shared-header changes for interaction dispatch

At 0x7ad600 the virtual call at +0x10 forwards the control, object, actor and full fourth argument. The player supplies zero, but CAP passes a record address (0x18caa6 and 0x18d590). The declaration in unk/nd-interactable.h uses uintptr_t for this payload. The AI utility header now includes that declaration.

### Shared-header changes for the AI return path

In `unk/game-ai.h`, `sub_00ba300` and `Unk_Shooter::sub_01b22b0` now return
`float`. The latter initializes XMM0 to 1.0 at 0x1b22c4, then conditionally
forwards the result of slot +0xc78 via 0xba300. The caller compares XMM0
at 0x1d2bd7 and converts it to double at 0x1d2bdd.

### Net event result width

The caller in TU 418 tests AL at 0x3e2124. The declaration in
`unk/game-net-events-418.h` now matches the two machine-word arguments and
return type of 0x7e6480. The caller tests the low byte explicitly.
