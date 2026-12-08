# Type system, vtables and registration mechanisms

Scope: `eboot.elf` (sha256 `8d70c683…42b8`), structures agent. Everything below is reproducible with

```
python tools/scan_vtables.py         # vtables.csv + vtable_slots.csv
python tools/scan_callargs.py        # constant arguments at call sites (cache outside the repo)
python tools/scan_registrations.py   # registration records -> name_proposals_structures.csv, vtable names
python tools/scan_vtables.py         # second run merges the class names
```

Shared code is in `tools/struct_common.py`. Intermediate caches go to `%TEMP%/tlou_struct_cache`
(`TLOU_STRUCT_CACHE` overrides); only the files named in this document are written inside the repo.

Sections are split into **Verified** (address-backed, mechanically checked) and **Inferred**.

## 1. RTTI verdict: absent

Verified:

* All 2,542 vtables have a typeinfo slot equal to 0 (non-relocated zero qword at vtable+8).
  No vtable-shaped object with a relocated typeinfo slot and a code reference exists.
* The image imports no `__cxxabiv1::__*class_type_info` vtable: the only data imports are
  `__cxa_pure_virtual` (NID `zr094EQ39Ww`, 681 slots, NID-hash verified), `__stack_chk_guard`,
  `memcpy`, `_Stdout`, `_Stderr` and two unresolved libc objects (`P330P3dFF68`, `+SeQg8c1WC0`).
  Typeinfo objects cannot exist without those vtables.
* There are no exception tables (lead's finding), consistent with `-fno-rtti -fno-exceptions`.

Consequence: `name_source = rtti` is not available for this image. Class names come from the engine's
own registries (section 4) and from Havok's reflection data (section 5).

## 2. Vtable layout and statistics

Verified layout (Itanium ABI as emitted by orbis-clang):

```
_ZTV:  +0x00 offset-to-top (0 for primary)   plain qword
       +0x08 typeinfo (always 0)             plain qword
       +0x10 slot 0 ...                      R_X86_64_RELATIVE -> function start, or
                                             R_X86_64_64 against __cxa_pure_virtual
```

Constructors and destructors take the symbol address and add 16:
`lea reg,[rip+_ZTV]; add reg,0x10; mov [this],reg` (5,547 of 6,013 LEA sites; the remainder are
secondary-vptr offsets such as +0xf8/+0x260 or sites where the add was not followed).
Example: `sub_0014710` installs `0x1474148`.

| Quantity | Value |
|---|---|
| vtables | 2,542 (2,432 primary + 110 secondary in multiple-inheritance groups) |
| region | all in relro `0x1474000..0x1518000` |
| primary with a code reference | 2,344 |
| primary without a code reference | 88 (27 vtables are instead referenced by constant-initialised objects in `.data`; the rest are dead or have fully elided constructors) |
| vtables containing pure-virtual slots | 129 (681 pure slots = every `__cxa_pure_virtual` relocation in the image) |
| total slots / distinct functions | 62,117 / 17,748 |
| rejected | 26 vtable-shaped runs in writable `.data` without a proven vptr install |

Size distribution (slots: vtables): 1: 55, 2: 66, 3–4: 277, 5–8: 748, 9–16: 643, 17–32: 387,
33–64: 226, 65–128: 36, 129–256: 78, 257+: 26. Largest: `0x1487fc0` (469 slots); a family of ~25
vtables with 462–469 slots sits at `0x147f568..0x148d740` (`0x147f568` is associated with `Npc`,
see 4.1; that the family is the NPC/character hierarchy is an inference).

Destructor convention, verified on named vtables: for classes with a virtual destructor declared first
(all `Process` descendants), slot 0 is the complete destructor (D1) and slot 1 is the deleting
destructor (D0), which calls the D1 body and tail-calls the deallocator `sub_0c81050`.
Example `SimpleBeam` `0x1475040`: slot 0 `sub_0038410` (`jmp` to the base destructor), slot 1
`sub_0038420` (`call sub_07a75b0; jmp sub_0c81050`).

Outputs: `db/curated/vtables.csv` (confidence column is the confidence of the *name* when a name is
present, otherwise of the vtable identification) and `analysis/structures/vtable_slots.csv`
(`func_addr` is `pure` for `__cxa_pure_virtual`).

## 3. String ids: hash function proven

Verified:

* `sub_0be85e0(const char* s, bool)` returns 0 for null/empty strings and otherwise tail-calls through
  the function pointer at `0x153bb28`, whose static value is `sub_0be8620`, which tail-calls
  `sub_0c687b0(seed = 0, s)`.
* `sub_0c687b0` is `h = (h << 8) ^ T[(h >> 24) ^ c]` for every byte, with `T` at `0x1196bf0`.
  `T` equals the MSB-first CRC-32 table for polynomial `0x04C11DB7` (all 256 entries compared).
* So **StringId32 = CRC-32, polynomial 0x04C11DB7, non-reflected, init 0, no final XOR, over the raw
  bytes without the terminator** (CRC-32/MPEG-2 arithmetic with init 0). Case is not folded.
* Proof by string/constant pairs: 94 functions contain both a code reference to a string of 8+
  characters and the 32-bit immediate equal to its hash, e.g. `sub_0112230` references
  `"BehaviorThrow"` (insn `0x112327`) and contains `0x80ebc594`; `sub_0062410` references
  `"ellie-bonus-hat-a"` and contains `0x402472ac`. Across the image 681 code-referenced strings have
  their hash present as an immediate in code, against ~22 expected by chance; FNV-1, FNV-1a, djb2,
  sdbm, reflected CRC-32 and ELF hash all score at chance level.
* All 277 type records pass `SID(name)` computed by this function as their id argument.

Other hashes present (verified, not string ids): TU 1477 (`0xc68580..0xc6873b`) holds FNV-1 and FNV-1a,
32- and 64-bit, buffer and C-string variants with the seed as a parameter. `sub_0c685b0` (FNV-1,
string) is called with basis `0x811c9dc5` on strings such as `"falloff"` in `sub_0726500`;
`sub_0c685e0` (FNV-1a over a buffer) has 321 call sites and is used for hash-table bucketing.
`sub_0c68740` is a reflected CRC-32 over a buffer (table `0x11967f0`).

`tools/struct_common.make_sid()` implements the hash for other agents.

## 4. Engine registration mechanisms

All records below are built by static initialisers calling a small constructor. Arguments were
recovered by `scan_callargs.py` (linear constant tracking; records where a branch target lies between
argument setup and the call are flagged and downgraded).

### 4.1 Type records (process / object type factory) — `sub_0beb8e0`, 277 records

Call shape: `sub_0beb8e0(rec, const char* name, SID(name), factory, arg4, SID(parentName))`,
followed by `__cxa_atexit(sub_0bebaa0, rec, 0x1520448)`. The record is then linked into the registry at
`0x1a89ce8` by `sub_0beb940`.

```cpp
struct TypeRecord {            // name Unk; layout from sub_0beb8e0 (verified stores)
    u8    _00[0x10];           // zeroed
    u32   typeId;              // +0x10  SID(name)
    u32   _14;
    u32   parentId;            // +0x18  SID(parent) or 0
    u8    _1c[0x44];           // +0x20..0x5f zeroed
    u64   arg4;                // +0x60  0x10000 for every Process-derived type; equals the object
                               //        size for the non-Process records (AnimActorInfo 0x70 ...)
    void* (*factory)(void*, void* mem);   // +0x68  returns null for abstract types
    const char* name;          // +0x70
    u8    _78;                 // +0x78 = 0
    void* listA;               // +0x80 = &this->listA (empty intrusive list)
    void* listB;               // +0x88 = &this->listA
};
```

Verified factory shape (e.g. `SimpleBeam`, `sub_0038270`):
`mem = arg1 ? arg1 : sub_0c81010(sizeof)`, base constructor call, then the type's own vptr store.
That gives, per type: the vtable, `sizeof`, and the parent name declared by the engine itself.

* 251 of 277 types resolved to a vtable: 243 directly from the factory (high confidence) and 8
  abstract types (null factory) located through the base constructor their registered subclasses call
  (**inferred**, medium/low: `Process` `0x14edde0`, `NdGameObject` `0x14e14c0`, `CameraControl`
  `0x14d95b0`, `Behavior` `0x14819f8`, `Npc` `0x147f568`, `PlayerBase` `0x14b6888`,
  `AnimSnapshotNode` `0x14ea9d8`, `NdProcessRagdoll` `0x14debd0`). If such a type's constructor is
  always inlined, the vtable belongs to a nearer registered-or-unregistered ancestor instead.
* 26 unresolved: non-polymorphic info structs (`Anim*Info`, `AttackInfo`, snapshots with a null
  factory) and abstract types without a usable subclass vote (`Character`, `NavCharacter`,
  `AiCharacter`, `GameCharacter`, ...).
* Cross-check of the declared hierarchy against code: for 100 types the first base-constructor call
  on the new object installs the vtable of a registry ancestor (the direct parent in 50 cases, a
  further ancestor when the parent's constructor is inlined); for 20 it installs a vtable that is not
  (yet) tied to a registered type.

The full tree is in section 8.

### 4.2 Process state records — `sub_001b9a0`, 214 records

`sub_001b9a0(rec, className, stateName, stateFactory, SID(stateName), priority)`.

```cpp
struct StateRecord {           // verified: six stores in sub_001b9a0
    const char* className;     // +0x00
    const char* stateName;     // +0x08
    void* (*factory)(void* owner);   // +0x10
    u32   stateId;             // +0x18 SID(stateName)
    u32   priority;            // +0x1c (values seen: 4, 5, 6)   name of field inferred
};
```

State factories allocate the state object and install its vtable (`sub_00383d0`: 0x18 bytes, vptr
`0x14756d0`, owner at +0x10). Each resolved vtable is named `Class::State`
(e.g. `ProcessPickup::Active`). The nested-class spelling is a convention chosen here; the two
component strings are original.

### 4.3 FSM state records — `sub_00e9700`, 242 records

`sub_00e9700(rec, stateFactory, stateName, n)` stores `{factory, name, SID(name), n}` at
+0, +8, +0x10, +0x14. The record carries no class name. Where the same initialiser registers exactly
one type (e.g. `BehaviorScavenge` in `sub_0122f80`) the state is attributed to it (**inferred**,
medium/low); 55 states were attributed this way, 187 are left unnamed.

### 4.4 Script native functions — `sub_0bc3b70`, 1,955 records

`sub_0bc3b70(rec, &fn, SID(name))` with the name hashed immediately before by `sub_0be85e0`.
Record `{fn +0, sid +8, next +0x10}`, list head `0x1a7f6d8`, count `0x1a7f6e0`. Registered from 51
initialisers; the largest are `sub_082b5c0` (nd-script-funcs.cpp, 424), `sub_0153a70` (330),
`sub_0531150` (301), `sub_0085510` (262). Proposals use `$script::<name>`.
A second list with the same shape, `sub_06dae40` (head `0x1615548`), registers 39
`ai-criterion-*` functions.

### 4.5 Job names — `sub_0002570`, 156 records

`sub_0002570(rec, name, entry)`; record `{name, entry, next}`, list head `0x1aa4758`.
Names such as `HavokInitMainThread`, `RenderOmniShadow`, `GameLoopUpdate`. Proposed verbatim at
medium confidence: the assumption that the entry function's identifier equals the registered name is
**inferred**.

### 4.6 Console commands — `sub_09ada40`, 40 records

Fills the table at `0x16fe960` (count at +0, 0x38-byte entries: name[32] at +8, handler at +0x28,
argument at +0x30, flag byte at +0x38; max 128 entries, names up to 31 chars). Proposals use
`$cmd::<name>` (`spawnActor`, `loadactor`, `vox`, ...).

### 4.7 Assert and location strings

`GetAssertHandler` (`sub_0c86ae0`, named by the subsystems agent) returns a handler invoked as
`handler(expr, __FILE__, __FUNCTION__, msg, line, 0)`; several loggers take `(file, line, function)`.
2,706 distinct function-name strings appear this way. 1,568 are proposed: only names used by exactly
one function that itself uses exactly one such name. Confidence is medium because an assert inlined
from a callee carries the callee's name. 587 names occur in several functions (`GetDataSource` 142,
`Init` 113, ...) and are not proposed.

### 4.8 Mechanisms found but not turned into names

* Dev-menu item constructors: `sub_0a29930` (bool, 247 sites), `sub_0a2b960` (float, 228),
  `sub_0a2ae00` (int, 37), `sub_0a29d30` (enum, 34), `sub_0a2c830` (function item, 105),
  `sub_0a2cdc0` (submenu, 170), `sub_0a29830` (557). They pair a UI label with a variable or callback;
  a label is not an identifier, so no names are proposed. The `sub_0a2c830` callbacks are good
  `inferred`-name candidates.
* Hash-keyed handler tables: `sub_0317ea0`/`sub_0317f40`/`sub_030f5f0`/`sub_0317b20`
  `(table 0x158d680, u32 id, handler, n)` — about 130 records keyed by a string id whose string is
  not passed at the call site.
* Static tables in `.data`: `0x153bb70` (0x28-byte records `{0, name, 0, fn, {u32 size,u32 id}}`,
  names `invalid, bool, I32, U32, I64, U64, F32, ...`: a value-type descriptor table) and
  `0x151f840` (0x18-byte `{id, fn, arg}` records). Only 10 periodic string/function tables exist in
  static data; registration in this engine is done almost entirely by code.
* `KickOffRenderJob` (`sub_0a94e50`, name from its own assert) takes
  `(fn, _, viewProvider, name, updateName, _)`: 32 render-job name pairs.

## 5. Havok reflection (verified)

`sub_0e275b0` is the `hkClass` constructor: 389 instances, all built at run time in bss.

```cpp
struct hkClass {               // stores in sub_0e275b0
    const char* name;          // +0x00
    const hkClass* parent;     // +0x08
    int   objectSize;          // +0x10
    int   numInterfaces;       // +0x14
    const hkClassEnum* enums;  // +0x18
    int   numEnums;            // +0x20
    const hkClassMember* members;   // +0x28
    int   numMembers;          // +0x30
    const void* defaults;      // +0x38
    const void* attributes;    // +0x40
    u32   flags;               // +0x48
    u32   version;             // +0x4c
};
struct hkClassMember {         // 0x28 bytes, verified on the static table at 0x15002f0
    const char* name; const hkClass* cls; const hkClassEnum* enm;
    u8 type; u8 subtype; s16 cArraySize; u16 flags; u16 offset;
    const void* attributes;
};
struct hkTypeInfo {            // built inline, e.g. 0x1c086b0 for hkdShape in sub_0e4c2a0
    const char* name; const char* scopedName;      // scoped name is "!" + name
    void (*finishLoadedObject)(void*, int); void (*cleanupLoadedObject)(void*);
    const void* vtable; size_t size;
};
```

Member tables give exact field names and offsets. Example `hkMemoryMeshVertexBuffer`
(hkClass `0x1c0ac70`, size 0x1b0, members `0x15002f0`): `format` +0x0c, `elementOffsets[32]` +0x110,
`memory` +0x190, `vertexStride` +0x1a0, `locked` +0x1a4, `numVertices` +0x1a8, `isBigEndian` +0x1ac,
`isSharable` +0x1ad. Tables that reference other classes are filled by code into bss and need the
store tracker in `struct_common.analyze` (`abs_stores`) to read.

204 `hkTypeInfo` records were found; following `finishLoadedObject` to the constructor names 102
Havok vtables (`name_source` string-evidence, high).

## 6. Struct sketches for engine classes

Confidence is per field. "ctor" means a store in the named constructor.

```cpp
// Process: vtable 0x14edde0 (48 slots; association inferred, medium). Constructors sub_0a7d550
// (default) and sub_0a7d6b0 (this, const char* name, x).  Size >= 0xbc.
struct Process {
    void** vptr;               // +0x00  high
    u8    flag08;              // +0x08  = 0                      high (ctor), meaning unknown
    const char* name;          // +0x28  ctor arg 1 in 0xa7d6b0   high
    u32   nameId;              // +0x30  SID(name)                high
    void* typeRecord;          // +0x38  result of registry lookup sub_0bebb70(0x1a89ce8, id)  medium
    u32   flags40;             // +0x40  = 0x120001               high (value), meaning unknown
    s64   field48;             // +0x48  = -1                     high
    u8    zero50[0x30];        // +0x50..0x7f zeroed              high
    void* field78;             // +0x78  ctor arg 2 in 0xa7d6b0   medium
    void* field80;             // +0x80  = 0
    u32   field88;             // +0x88  = 0
    u32   processId;           // +0x8c  atomic counter 0x1771540, skips 0   high (mechanism), name inferred
    u8    zero90[0x1c];        // +0x90..0xab zeroed
    s32   fieldAC;             // +0xac  = -1
    u64   fieldB0;             // +0xb0  = 0
    u32   fieldB8;             // +0xb8  = 0
};
// NdLocatableObject : Process — vtable 0x14e06e0 (58 slots), sizeof 0x140 (factory sub_07cd660), ctor sub_07cd740
//   +0xd0  sub-object constructed by sub_0a7b8a0 (same routine initialises the script globals
//          at 0x1647cb0; possibly a bound frame/locator)          low
//   +0x130 u64 = 0, +0x138 u32 = 0                                  high
// NdGameObject : NdLocatableObject — vtable 0x14e14c0 (201 slots, inferred), ctor sub_07dc050
// NdDrawableObject : NdGameObject — vtable 0x14dba70 (203 slots), sizeof 0x3e0, ctor sub_07a7210
//   +0x3b8 u64 = 0, +0x3c0 u32 = 0, +0x3d0 u32 = 0, +0x3d8 u64 = 0  high
// NdSimpleObject : NdDrawableObject — vtable 0x14dd7e0 (208 slots), sizeof 0x420
// SimpleBeam : NdSimpleObject — vtable 0x1475040 (208 slots), sizeof 0x440 (factory sub_0038270)
//   +0x3e0 vptr of an embedded polymorphic member, vtable 0x14dd790   high
//   +0x3f8 u32 = 8                                                     high
//   +0x410 u64 = 0, +0x418 u32 = 0, +0x420 s32 = -1                    high
//   state object SimpleBeam::Active: 0x18 bytes, vtable 0x14756d0, +0x10 owner Process*
```

The slot counts along `Process → NdLocatableObject → NdGameObject → NdDrawableObject →
NdSimpleObject → SimpleBeam` are 48, 58, 201, 203, 208, 208 and the sizes 0x140, 0x3e0, 0x420, 0x440
grow monotonically, which is consistent with the declared chain.

Allocation helpers (inferred names): `sub_0c81010(size)` allocates with alignment 16 and tag
`"UNKNOWN"` (operator-new role); `sub_0c81050` is the matching deallocator.

## 7. What to recover next (priority order)

1. Apply the 621 vtable names: every slot function of a named vtable can be labelled
   `Class::vf<N>` and compared with the parent's slot to find overrides; this alone classifies several
   thousand functions by owning class.
2. Structural inheritance for the 1,921 unnamed vtables. Not done in this pass: only registry-declared
   parents and the constructor-chain check exist. The destructor chain (D1 of a derived class calls or
   inlines the base D1 and re-installs the base vptr) is the reliable signal; prefix compatibility
   alone is too weak.
3. Resolve the remaining abstract types (`Character`, `NavCharacter`, `AiCharacter`, `GameCharacter`)
   by walking destructor chains of `Npc` and `Player`.
4. Dump all 389 `hkClass` member tables into headers (exact Havok layouts, version-checkable against
   the public Havok SDK headers of the same generation).
5. Attribute the 187 ownerless FSM states by following the reference to each record.
6. Name the ~130 hash-keyed handlers by hashing candidate strings with `make_sid`.
7. Dev-menu callbacks and variables: labels give purpose for ~1,400 globals and ~100 callbacks.
8. Virtual-method names of `Process` (48 slots): several slots are reachable from named asserts.

## 8. Registered type tree

`vt` is the resolved vtable, `size` the allocation size in the factory (`?` when not allocated there).
Parent links are the engine's own declarations (verified); vtable associations marked
"inferred vtable" are section 4.1 inferences.

```
AnimActorInfo  vt=- size=0x70
  AnimHorseInfo  vt=- size=0x80
  AnimNetPlayerInfo  vt=- size=0x70
  AnimNpcInfo  vt=- size=0x2d0
  AnimPlayerInfo  vt=- size=0x240
AnimInstanceInfo  vt=- size=0x4
  AnimHorseInstanceInfo  vt=- size=0x10
  AnimNetPlayerInstanceInfo  vt=- size=0x10
  AnimNpcInstanceInfo  vt=- size=0x10
  AnimPlayerInstanceInfo  vt=- size=0xa0
AnimSnapshotNode  vt=0x14ea9d8 size=? (inferred vtable)
  AnimSnapshotNodeAnimation  vt=0x14eaf18 size=0x60
  AnimSnapshotNodeBlend  vt=0x14eabc0 size=0x60
  AnimSnapshotNodeInstanceZero  vt=0x14ead98 size=0x40
  AnimSnapshotNodeOutOfMemory  vt=0x14eb168 size=0x40
AnimTopInfo  vt=- size=0x40
  AnimPlayerTopInfo  vt=- size=0x360
  AnimSyncTopInfo  vt=- size=0x50
    AnimHorseTopInfo  vt=- size=0xa0
    AnimNetPlayerTopInfo  vt=- size=0x110
    AnimNpcTopInfo  vt=- size=0x70
AttackInfo  vt=- size=0x30
Behavior  vt=0x14819f8 size=? (inferred vtable)
  BehaviorCornerCheck  vt=0x1483298 size=0x1d0
  BehaviorCoverPeek  vt=0x1481560 size=0x40
  BehaviorCoverReload  vt=0x1481d10 size=0x38
  BehaviorCoverShoot  vt=0x1481968 size=0x40
  BehaviorDrawGrenade  vt=0x1481710 size=0x40
  BehaviorFollow  vt=0x1483b20 size=0x70
  BehaviorGive  vt=0x1482708 size=0xd8
  BehaviorInvestigate  vt=0x1482180 size=0x60
  BehaviorMeleeAdvanceFrenzySequence  vt=0x1482cc8 size=0x98
  BehaviorMeleeAdvanceSimple  vt=0x1482a88 size=0x80
    BehaviorMeleeAdvanceBloater  vt=0x1482d58 size=0x80
    BehaviorMeleeAdvanceFrenzy  vt=0x1482c38 size=0x80
  BehaviorMeleeFrenzyIntro  vt=0x1482b18 size=0x38
  BehaviorMeleeFrenzyOutro  vt=0x1482ba8 size=0x38
  BehaviorMoveTo  vt=0x14817a0 size=0x140
    BehaviorShootMoving  vt=0x1481ea8 size=0x150
  BehaviorPatrol  vt=0x1482060 size=0xb0
  BehaviorPickUp  vt=0x1482838 size=0x60
  BehaviorRileyTaunt  vt=0x1481fd0 size=0x60
  BehaviorStopAndStand  vt=0x1482de8 size=0x38
  BehaviorSurprise  vt=0x14815f0 size=0x70
  BehaviorThrow  vt=0x14820f0 size=0x150
  BehaviorThrowGrenade  vt=0x1481680 size=0x70
  BehaviorTree  vt=0x1481160 size=0x38
  BehaviorTurnToFace  vt=0x1481f40 size=0x70
CameraManager  vt=0x14d9ac8 size=0x2e0
Process  vt=0x14edde0 size=? (inferred vtable)
  AiProcess  vt=0x147d430 size=0xe0
  Annotation  vt=0x14dc4a8 size=0x100
  CameraControl  vt=0x14d95b0 size=? (inferred vtable)
    CameraControlAnimated  vt=0x14d9050 size=0x660
      CameraControlAnimatedAdjusted  vt=0x149d890 size=0x880
      CameraControlAnimatedOverride  vt=0x14d92c8 size=0x660
    CameraControlCutscene  vt=0x14e9560 size=0x240
    CameraControlExplosionDeath  vt=0x149cc20 size=0x2c0
    CameraControlFixed  vt=0x14d8de0 size=0x300
    CameraControlFollow  vt=0x149ce88 size=0x8740
      CameraControlKnockedDown  vt=0x149b910 size=0x8740
      CameraControlStick  vt=0x149d1e0 size=0x8740
        CameraControlStickT1  vt=0x149d538 size=0x8740
    CameraControlManual  vt=0x14d8b78 size=0x2a0
    CameraControlNetDeath  vt=0x149bc68 size=0x1e0
    CameraControlNetFollow  vt=0x149bed0 size=0x1e0
    CameraControlPivot  vt=0x14da048 size=0x2a0
    CameraControlScreenShot  vt=0x14f1f80 size=0x240
    CameraControlSemiFixed  vt=0x14d9de0 size=0x300
    CameraControlSpline  vt=0x14d9860 size=0x1200
    CameraControlStrafe  vt=0x149c658 size=0x1cc0
      CameraControlSwim  vt=0x149db08 size=0x1cc0
    CameraLookAround  vt=0x149c3a8 size=0x2e0
    ICameraControlZoom  vt=- size=?
      CameraControlZoom2  vt=0x149c8e0 size=0x1fc0
    T1CameraControlMelee  vt=0x149c138 size=0x380
  DebrisAttachable  vt=0x14c6a60 size=0x1a0
  DelayedDialogRequest  vt=0x1474198 size=0x120
  DynamicIdGroup  vt=0x14dca10 size=0x200
    OrphanedIdGroup  vt=0x14dcba0 size=0x220
  FacebookPostAction  vt=0x147c860 size=0x100
  Fader  vt=0x14f24e0 size=0x140
  Flashlight  vt=0x14bbde0 size=0x1c0
  Hint  vt=0x147baf0 size=0x180
  ListenModeSettingsController  vt=0x14ef140 size=0x100
  Listener  vt=0x14d89a0 size=0x100
  NdActorViewer  vt=0x14d7f30 size=0x1a0
  NdCutscene  vt=0x14e89a8 size=0x160
  NdCutsceneLoader  vt=0x14e8bd0 size=0x100
  NdLocatableObject  vt=0x14e06e0 size=0x140
    DeathHint  vt=0x14967a0 size=0x160
    DynamicTap  vt=0x14a4a60 size=0x260
    GodRayEmitter  vt=0x14ecc78 size=0x180
    NdGameObject  vt=0x14e14c0 size=? (inferred vtable)
      Character  vt=- size=?
        NavCharacter  vt=- size=?
          AiCharacter  vt=- size=?
            GameCharacter  vt=- size=?
              Npc  vt=0x147f568 size=? (inferred vtable)
                Human  vt=0x14853b0 size=0x4500
                  Bill  vt=0x1489d40 size=0x4500
                  David  vt=0x148ba40 size=0x4500
                  Ellie  vt=0x148d740 size=0x4580
                  Henry  vt=0x14904b8 size=0x4500
                  Joel  vt=0x14862c0 size=0x4500
                  Maria  vt=0x148e7b8 size=0x4500
                  Marlene  vt=0x148c8c0 size=0x4500
                  NetAlly  vt=0x1488e78 size=0x4560
                  Riley  vt=0x148f638 size=0x4500
                  Robert  vt=0x148abc0 size=0x4500
                  Sam  vt=0x1487140 size=0x4500
                  Tess  vt=0x1491338 size=0x4500
                  Tommy  vt=0x1483bb0 size=0x4500
                Infected  vt=0x1487fc0 size=0x4540
        NdProcessRagdoll  vt=0x14debd0 size=? (inferred vtable)
          ProcessRagdoll  vt=0x1477f48 size=0x900
        NpcStandIn  vt=0x1484a30 size=0x700
        PlayerBase  vt=0x14b6888 size=? (inferred vtable)
          NetCharacter  vt=0x14b04a8 size=0xcc20
          Player  vt=0x14b95b0 size=0x2e40
      InfectedPustuleCloud  vt=0x14d5760 size=0x3e0
      MeleeActionPackProcessGameObject  vt=0x14c5d78 size=0x3c0
      NdCutsceneController  vt=0x14da2b0 size=0x440
      NdDrawableObject  vt=0x14dba70 size=0x3e0
        CarryObjectStand  vt=0x14a4c90 size=0x480
        Horse  vt=0x14ca758 size=0x740
        NdAttachableObject  vt=0x14e08d8 size=0x6a0
          NdMultiAttachable  vt=0x14e3028 size=0x6c0
            ProcessBackPack  vt=0x14d2328 size=0x8a0
            ProcessCharCloth  vt=0x14e1b80 size=0x740
          ProcessWeaponBase  vt=0x14d45e8 size=0x760
            MeleeWeapon  vt=0x14d5db8 size=0x880
            ProcessWeapon  vt=0x14cc9e8 size=0x9c0
              ProcessMountedWeapon  vt=0x14bccb8 size=0x9c0
              ProcessWeaponBow  vt=0x14cfd30 size=0x9e0
              Turret  vt=0x14d2b30 size=0xae0
            ProcessWeaponFlashlight  vt=0x14ceb40 size=0x800
            ProcessWeaponPickupObject  vt=0x14ce2e0 size=0x840
          PropFlashlight  vt=0x14cd228 size=0x7a0
          SimpleAttachable  vt=0x1478978 size=0x6c0
            SimpleAttachableLarge  vt=0x1479028 size=0x6c0
          SimpleVoxActorAttachable  vt=0x14776d0 size=0x9c0
        NdCutsceneActor  vt=0x14da9a0 size=0x400
        NdRigidBodyObject  vt=0x14df908 size=0x520
          CarryObject  vt=0x14a1ac0 size=0xde0
          EmptyMagazine  vt=0x14cb328 size=0x720
          SimplePhysicsObject  vt=0x14de548 size=0x520
        NdSimpleObject  vt=0x14dd7e0 size=0x420
          BreakableWindow  vt=0x14a0188 size=0x460
          ConversationPiece  vt=0x14a3380 size=0x420
          DebrisObject  vt=0x149fa70 size=0x420
          FireExtinguisher  vt=0x14d3f58 size=0x420
          Giraffe  vt=0x14768c8 size=0x420
          JointToGridActor  vt=0x1476fb0 size=0x420
          MeleeActionPackSimpleActor  vt=0x14c56e8 size=0x420
          MeleeImprovWeapon  vt=0x14c63d0 size=0x520
          NdActorViewerObject  vt=0x14d74c0 size=0x680
          NdBgAnimObject  vt=0x14e2228 size=0x3ae0
          NdBuoyantObject  vt=0x14e2950 size=0x440
          NdSimpleObjectLarge  vt=0x14dde70 size=0x420
          OpenableObject  vt=0x14a0930 size=0x420
            Door  vt=0x14a4140 size=0x440
          ProcessInventoryBackPack  vt=0x14b5cd8 size=0x440
          ProcessPickup  vt=0x14a2928 size=0x500
            HiddenTreasure  vt=0x1475aa0 size=0x520
            ItemPickup  vt=0x14a1138 size=0x520
            WeaponPickup  vt=0x14cba28 size=0x540
          PushObject  vt=0x14a3ab0 size=0xd20
          RailVehicle  vt=0x14c9d18 size=0x860
          SimpleBeam  vt=0x1475040 size=0x440
          SimpleBreakable  vt=0x149e618 size=0x420
          SimpleExplosive  vt=0x1479720 size=0x420
          SimpleVoxActor  vt=0x147ca90 size=0x740
          TripWire  vt=0x147a3d0 size=0x420
        ProcessLimb  vt=0x147b300 size=0x500
        ProcessPhysRope  vt=0x14e0018 size=0x660
        ProcessPlatform  vt=0x147bdf0 size=0x400
        ProjectileProcess  vt=0x14cc248 size=0xd00
          ProjectileArrow  vt=0x14cda78 size=0xf40
          ProjectileGrenade  vt=0x14d0d50 size=0xfc0
            AttachedGrenade  vt=0x14d1450 size=0xfe0
            NetGrenade  vt=0x14d1b50 size=0x1580
          ProjectileThrowable  vt=0x14d3880 size=0xde0
            ProcessMine  vt=0x14d0560 size=0xf60
            ProjectileInfectedPustule  vt=0x14d5040 size=0xde0
        ShellCasingNonPhys  vt=0x14cf340 size=0x440
        WindTest  vt=0x149de38 size=0x440
      ProcessCharacterSync  vt=0x14bf240 size=0x400
        ProcessPlayerGrapple  vt=0x14c6d50 size=0x420
      ProcessDynLight  vt=0x14ec580 size=0x5a0
        ProcessMeleeCameraLight  vt=0x14c4538 size=0x5e0
      ProcessError3d  vt=0x14ed788 size=0x460
      ProcessPhantomShooter  vt=0x147dc18 size=0x740
      ShootableHandhold  vt=0x147aae0 size=0x3c0
      SimpleNpc  vt=0x14808b0 size=0x9c0
      TargetablePoint  vt=0x147d5c0 size=0x3c0
    ParticleMultiSpawner  vt=0x14e1288 size=0x1a0
    ParticleSpawner  vt=0x14dc1a0 size=0x180
      ParticleSpawnerWater  vt=0x1474e28 size=0x1c0
      WaterfallEffectSpawner  vt=0x14e10a8 size=0x260
    PointOfInterest  vt=0x147c4a0 size=0x140
    Process3dText  vt=0x147d168 size=0x160
  NdParticleTracker  vt=0x14df598 size=0x380
    PartTracker  vt=0x147c680 size=0x380
  NdSimpleParticleTracker  vt=0x14df778 size=0x160
  NdTaskManager  vt=0x14e40c0 size=0x100
    TaskManager  vt=0x14c98e8 size=0x100
      TaskManagerAi  vt=0x14c9470 size=0x140
      TaskManagerMainMenu  vt=0x1476468 size=0x100
      TaskManagerMessageDialog  vt=0x14c8cd8 size=0x100
      TaskManagerOnline  vt=0x14af8a8 size=0x120
      TaskManagerPlayMovie  vt=0x14c8f10 size=0x120
      TaskManagerPlayTask  vt=0x14c9258 size=0x100
      TaskManagerTimer  vt=0x14c9688 size=0x100
  NoBuoyancyArea  vt=0x14e7a10 size=0xe0
  PersistentEvent  vt=0x14ed450 size=0x500
    SsBroadcastFutureEvent  vt=0x14db5e0 size=0x500
  PreResetter  vt=0x14e3dc8 size=0x100
  ProcessCharacterSyncNew  vt=0x14ba300 size=0x100
    ProcessMeleeAction  vt=0x14c5328 size=0x780
  ProcessDrawTiltInfo  vt=0x14bcb28 size=0xe0
  ProcessError  vt=0x14ed5f8 size=0x160
  ProcessExplosion  vt=0x1479f90 size=0x3f40
  ProcessLightEdit  vt=0x14766d0 size=0xe0
  ProcessLightningController  vt=0x1475760 size=0x2320
  ProcessMenuCamera  vt=0x14762d8 size=0x100
  ProcessPushEnemiesAway  vt=0x14bc7a8 size=0x100
  ProcessReloadActors  vt=0x14c8848 size=0xe0
  QuickPlotProcess  vt=0x14e9310 size=0x1a0
  Resetter  vt=0x14c84d8 size=0x1e0
  RespawnFinder  vt=0x14b0088 size=0x3c60
  ScriptFailDelay  vt=0x14db770 size=0x100
  SfxProcess  vt=0x14d81b8 size=0x320
    VoxProcess  vt=0x1474380 size=0x460
  SsProcess  vt=0x14db1b8 size=0x2a0
    AutoTurretBrain  vt=0x14cf9f0 size=0x460
  SsTrackGroupProcess  vt=0x14db3b0 size=0x780
  T1BloodCollider  vt=0x1479db8 size=0xe0
  Tracer  vt=0x14d3480 size=0x260
  VoxManager  vt=0x1474758 size=0xe0
ProcessSnapshot  vt=0x14ed3d8 size=0x58
  CameraManagerSnapshot  vt=0x14d9d08 size=0x80
  NdLocatableSnapshot  vt=0x1480540 size=0xd0
    NdGameObjectSnapshot  vt=0x14e1b60 size=0x130
      CharacterSnapshot  vt=- size=?
        AiCharacterSnapshot  vt=- size=?
          GameCharacterSnapshot  vt=- size=?
            NpcSnapshot  vt=0x1480518 size=0xee0
        NetCharacterSnapshot  vt=0x14b0f28 size=0x170
        PlayerSnapshot  vt=0x14bb468 size=0x460
      SimpleBreakableSnapshot  vt=0x149eca8 size=0x140
  ProcessMeleeActionSnapshot  vt=0x14c5548 size=0xa8
  SfxProcessSnapshot  vt=0x14d8410 size=0xe8
    VoxProcessSnapshot  vt=0x1474628 size=0x140
ProcessTreeNode  vt=- size=?
RenderSettingProcess  vt=0x14f2670 size=0x4600
BehaviorFsm  [not registered in this image]
  BehaviorAvoid  vt=0x1483168 size=0x160
  BehaviorCheckDead  vt=0x1483790 size=0x210
  BehaviorCover  vt=0x1482210 size=0xf0
  BehaviorInfectedCanvass  vt=0x1482e78 size=0xf0
  BehaviorInfectedListen  vt=0x14811f0 size=0x100
  BehaviorInteractWithEnvMove  vt=0x1483338 size=0x180
  BehaviorPerch  vt=0x1481838 size=0xa8
  BehaviorScavenge  vt=0x1482fa8 size=0x120
  BehaviorSearch  vt=0x14824b8 size=0x1b0
  BehaviorSearchAutonomous  vt=0x14838c0 size=0xc0
  BehaviorSearchClearGraph  vt=0x14839f0 size=0xc8
  BehaviorSearchRegroup  vt=0x14828c8 size=0xf0
  BehaviorShoot  vt=0x1481ab0 size=0xa8
  BehaviorShootStationary  vt=0x1481430 size=0xb8
  BehaviorSolveTrafficJam  vt=0x1481b98 size=0x150
  BehaviorUseCap  vt=0x1483540 size=0x100
DeferredEventParent  [not registered in this image]
  DeferredEvent  vt=0x14ed248 size=0x520
ParentClass  [not registered in this image]
  ProcessCinematicActionPack  vt=0x147e500 size=0xe0
  ProcessNavBlocker  vt=0x14e5c30 size=0x160
ProjectileBase  [not registered in this image]
  MultiProjectileBulletInstant  vt=0x14cfb88 size=0x480
  ProjectileBulletInstant  vt=0x14cd8d0 size=0x4e0
```
