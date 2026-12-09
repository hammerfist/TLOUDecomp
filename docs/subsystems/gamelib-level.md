# gamelib/level (TUs 770-782, 979)

Owner: recon-level. Shared declarations: `src/include/unk/level.h` (new). Field tags: [V]
verified access, [I] inferred role, [N] name from image text (assert / message strings).

## Files and status

| TU | File | Functions | reconstructed | matched | named |
|---|---|---|---|---|---|
| 770 | `src/shared/gamelib/level/game-loading.cpp` | 55 | 50 | 1 | 4 |
| 771 | `src/shared/gamelib/level/load-registry.cpp` | 37 | 36 | 1 | 0 |
| 772 | `src/shared/gamelib/level/entity-spawner.cpp` | 32 | 31 | 1 | 0 |
| 773 | `src/shared/gamelib/level/level.cpp` | 80 | 72 | 6 | 2 |
| 774 | `src/unsorted/tu_0774.cpp` (entity property accessors) | 11 | 10 | 1 | 0 |
| 775 | `src/unsorted/tu_0775.cpp` (level sets) | 3 | 3 | 0 | 0 |
| 776 | `src/shared/gamelib/level/level-mgr.cpp` | 54 | 51 | 3 | 0 |
| 777 | `src/unsorted/tu_0777.cpp` (typed parameter getters) | 7 | 7 | 0 | 0 |
| 778 | `src/shared/gamelib/level/level-def.cpp` | 7 | 7 | 0 | 0 |
| 779 | `src/shared/gamelib/level/data-loading.cpp` | 14 | 12 | 0 | 2 |
| 780 | `src/unsorted/tu_0780.cpp` (level handle) | 2 | 2 | 0 | 0 |
| 781 | `src/shared/gamelib/level/want-load.cpp` | 6 | 5 | 1 | 0 |
| 782 | `src/shared/gamelib/level/spawner-selection.cpp` | 8 | 7 | 1 | 0 |
| 979 | `src/shared/gamelib/level/entity-spawner-group.cpp` | 12 | 11 | 1 | 0 |

Totals: 328 functions. 304 are reconstructed (compiles), 16 are matched (byte-matched) and 8
stay `named` with role notes. Build totals: MATCH 16, MATCH* 3 (two in entity-spawner.cpp, one
in tu_0775.cpp), and the rest MISMATCH.

These functions are `named` only:
* 770: GameLoadingMountInitialArchives, GetMovieProgressForMenu, GameLoadingPlayGoWait, and
  the init function 0x790030.
* 773: InternalUpdate 0x79a6f0 and LoginResItem 0x79c1a0.
* 779: PackageLoginResItem 0x7a5630 and its logout counterpart 0x7a5b90.

## Global objects

`g_1524a70` (struct in `unk/startup.h`):

| Offset | Contents |
|---|---|
| +0x00 | Game object (`Unk_GameIface`), polymorphic. Slot +0x38 is a bool used by spawner init. Slot +0x90 may substitute the spawn info. Slots +0xd8 / +0xe0 / +0xe8 get level loaded / unloaded / in-game-data notifications. It also holds data: +0x1598 override root, +0x1998 data root, +0x2e20 use override root, +0x2e21 keep `-tstrm` packages, +0x2e22 pak prefix, +0x2e3d use psarc archives, +0x2e7e optional loading-heap context, +0x2f68 name cache size. |
| +0x18 | Frame block. +0x130 is the frame number and +0x30 the frame counter. |
| +0x28 | File system. |
| +0x30 | Prefetcher (also reachable as `g_1525260`). |
| +0x40 | Load registry (TU 771). |
| +0x48 | Level manager. |
| +0x50 | Name cache (`Unk_StringCache`). |
| +0xb0 / +0xb8 / +0xbc / +0xc0 | Actor pak number, pak number, "ingame" package suffix, and one more value. All four are copied from the data-loading configuration. |

## Lifecycle and loading flow

1. **Boot (TU 770).** The loader progress is the job counter `g_1643cd0`.
   * Init (0x790030) creates it at 11, reads chunks.txt into 100-bit chunk sets, opens PlayGo
     and starts the endless `CheckPlayGoStatus` job.
   * `GameLoadingMountInitialArchives` mounts the patch, bin, data, core, common and world
     texture archives, and counts the state down 11 to 7.
   * `WaitForBin/Data/CoreAvailability` wait on those thresholds.
2. **World switches (TU 770).**
   * A request (`SwitchToSPLevel`, MP, menu, movie, language) writes the request and sets
     the state to 6.
   * `UpdatePlayGo` (0x791220) then runs the needed jobs in order: `GameLoadingPlayGoWait`
     (5), `GameLoadingCopyToHDD` (4), `GameLoadingMountSPMP` (3),
     `GameLoadingMountLanguage` (2) and `GameLoadingMountWorld` (1).
   * In state 0, with the package manager idle, it switches between SP and MP by itself.
3. **Data-loading start-up (TU 779, 0x7a5190).**
   * Copies the pak numbers into `g_1524a70`.
   * Initialises the file system, prefetcher, loading heap and package manager, and
     installs the package resource-item callbacks.
   * Builds the name cache, the load registry and the level manager, each in its own
     allocator heap. The level manager constructor is inlined there.
   * 0x7a5e00 is the reverse.
4. **Level definitions (TU 776 / 778).**
   * `LoadLevelDefs` reads `<root>/<prefix>pak<N>.txt`. Each `level-name` line starts a
     `LevelDef` [N], and `ReadTxtFile` parses the lines that follow (package, actor,
     cutscene, cache, symbol, module, particle-module, sound-bank, lut-table) and stops at
     the next `level-name`.
   * The definitions are sorted by name id. sub_079f820 finds one by binary search.
   * `GetLevelDef` adds missing definitions and reads `<name>.txt` (`LoadTxtFile`).
   * sub_07a4d80 prefetches a definition's .pak / -tstrm.pak / .bnk files.
   * sub_07a4c60 / sub_07a4cf0 / sub_07a4d30 request, release and poll its script modules.
5. **Want-loads (TU 771 / 781 / 775).**
   * The load registry keeps two `ListArray<WantLoadInfo>` lists [N ListArray], one for
     levels and one for actor packs, under a spin lock.
   * `WantLoadInfo::m_flags` bit 0 means display and bit 1 means persistent. The
     "clear" operations drop only the transient entries.
   * Entries also come from the task graph, from load regions (region volumes at the
     player position, sub_0793700) and from level sets (TU 775).
   * The console commands are loadlevel, unloadlevel, wantload, loadactor, unloadactor,
     loadlevelset and clearwantloads. data-loading.cpp adds loadpackage and
     unloadpackage.
6. **Level manager update (TU 776).** Each frame:
   * sub_07a17e0 reads the want-loads.
   * sub_07a0cb0 matches them against the pool of up to 512 `Level` objects (0x480 bytes,
     used bitmask), expands each level into the actor packs its definition lists, and
     builds todo lists: unload, wait for unload, load level, load actor, change display.
   * Loads start only when nothing is still unloading.
   * One "loading level" is pumped at a time with a 3 ms budget.
   * sub_07a27d0 (assert function 'Update') runs the spawner pass and the per-level
     updates.
7. **Level (TU 773).**
   * Construction (0x797790) copies the name and takes a unique id.
   * Load (0x797ad0) requests packages, sound banks, modules and LUTs, then sets status 1.
     Actor packs use LoadActor (0x7980d0).
   * InternalUpdate advances statuses 1 to 6. Resource items are logged in through
     LoginResItem / LoginStep. The last step logs in the in-game data: cover pool, corner
     registration and spawner init.
   * GoStatus (0x797dd0) enters 7 (loaded, hidden) or 8 (loaded, displayed: background
     visible, physics added), calls the on-loaded callback and notifies the manager and
     the game object.
   * An unload request sets flag 0x40. Status 9 starts unloading; logout kills dependent
     processes, releases banks, packages and background, and removes nav meshes. 0xd is
     the error state.
8. **Spawners (TU 772 / 979 / 782).**
   * Every level has an entity spawner group: a sorted id table, with up to 0x800
     spawners per level [N kMaxNumLevelSpawners].
   * sub_095c1b0 walks a 2048-bit pending mask within a time budget. It kills spawners
     whose task node became inactive (sub_07963e0 / sub_0796410) and spawns those that may
     spawn (sub_0795b80 / sub_0796530).
   * `EntitySpawner::Spawn` [N, message prefix] builds a process spawn info (type, parent
     "DefaultTree", world locator), lets the game object substitute it, spawns the process
     and attaches it to the level.
   * Spawner world locators compose the local locator with the parent spawner's attach
     point, the parent spawner, or the level frame (sub_0795d20).
   * spawner-selection.cpp is the debug "select spawner by name" menu.

## Structures (see `unk/level.h`; file-local overlays in level.cpp and level-mgr.cpp)

* **`Level`** (0x480). +0x00 U16 kind (1 level, 2 actor pack); +0x02 U8 flags; +0x20 origin;
  +0x30 status; +0x34 name[0x40] [N kMaxLevelNameLength]; +0x74 name id; +0x78
  m_numPackages [N] with package refs at +0x80; +0xe8 LevelDef*; +0x110 dependent list;
  +0x118 pool slot; +0x11c unique id; +0x198 spawner group; +0x1b0 background
  [N m_pBackground], whose locators are at +0x90 / +0xb0; +0x2c0 nav-mesh list
  [N m_pNavMeshArray]; +0x348 cutscene sequence [N]. The full offset list is in the
  level.cpp overlay `LevelRaw`.
* **`Unk_LevelMgr`** (0x85270).
  * +0x00 pool and +0x08 used bits.
  * Lists (ListArray): +0x48 loaded levels, +0x58 loaded actor packs, +0x68 displayed.
  * Definitions: +0xa0 m_nLevelsDefs [N], +0xa8 m_pLevelDefs [N], +0xb0 sorted definitions.
  * +0xd0 selected spawners.
  * Background data: +0x110 256 blocks of 0x808, with bits at +0x80910 [N]; +0x80930 256
    mini blocks of 0x48, with bits at +0x85130 [N].
  * +0x85150 loading level; +0x85160 definition heap; +0x85260.. debug settings.
* **`LevelDef`** [N] (0x80). Counts at +0x0e..+0x1a carry the [N] names m_numPackages,
  m_numActors, m_numCaches, m_numModules, m_numSoundBanks, m_numParticleModules and
  m_numLutTables. The limits are 5 / 0xa0 / 0x80 / 0x40 / 0x100 / 0x80 / 8.
* **`EntitySpawner`**: locator, name, name id, process handle and pid, process type, art
  group, U32 flags (bits listed in entity-spawner.cpp), level, parent, property table, login
  data, task node, and login chunks [N AddLoginChunk]. The flag word is stored bit-reversed
  in the data and reversed by post-load init (0x7970c0).
* **Entity property table** (TU 774): sorted {key, value*} records. A value is {U16 type;
  data*}, where 1 is int, 4 float, 5 string, 7/8/9 vector and 0xd string id.
* **`WantLoadInfo`** (0x18): {name, id, U16 kind, U8 flags, U64 callback}.

## Names added (all string-evidence)

| Name | Address | Evidence |
|---|---|---|
| AddLoginChunk | 0x7956c0 | assert function name |
| ReadTxtFile, LoadTxtFile | 0x7a3bf0, 0x7a49f0 | already present; assert function names |
| UpdateSelectSpawnerByNameMenu | 0x7a6c70 | assert function name |
| WantLoadInfo::WantLoadInfo(...) | 0x7a6670, 0x7a6690, 0x7a6710, 0x7a67b0 | four overloads |
| Load, GoStatus, LoadActor, LogoutInGameData, LoginStep, AllocateBackground, Login, GetDependentNode, LoginResItem | TU 773 | assert function names |

Some names were left unset:
* 0x95c1b0 ('Update', ambiguous and already used).
* UpdatePlayGo / PrefetchChunkSet in TU 770, and LoadLevel / LoadActor / Init / Update in
  TU 776. These names come only from assert or message text whose owning function is
  uncertain, or they would collide.
* FindNavMeshWs / Link / GetHashedEntity in TU 773, which come from inlined asserts.

The `LevelDef` constructor 0x7a3b20 is mapped through `sym=_ZN8LevelDefC2EPKc`.

## Open questions

* The string-id keys of spawner properties are unresolved: 0x7248708a required level,
  0x990eb6f7 attach point, 0xe1a8c886 / 0x27d44dac task node, 0xbe92d858, 0xe5d5e502
  and 0x351ff562.
* The 60 resource-item type ids of sub_07a6020 are unresolved.
* The roles of hook slots +0x10 / +0x28 of the spawner hook block (`g_16442c0`) are
  unknown.
* It is not known which of level-manager config +0 / +4 is the background and which the
  foreground level capacity.
* The meaning of level-manager list +0x68 and of the spawner ids 0xffdb4a90 and
  0xffb75566 is unknown.
* Several cross-TU prototypes are declared locally in level.cpp, level-mgr.cpp,
  load-registry.cpp and data-loading.cpp, and should move to `level.h`:
  * AllocBackgroundData and FreeBackgroundData
  * ListArray
  * Unk_LoadRegistry
  * Unk_LevelMgrConfig
  * the Level constructor (`sym=_ZN5LevelC2EPKcj` once declared)
* Original bugs are kept as compiled:
  * `$cmd::wantload` reads argv[argc].
  * `ReadTxtFile` returns -(int)pText when no `level-name` follows.
  * 0x799580 reads one slot past the end when swapping a feature db.
  * In 0x7980d0 the `%X` argument is missing from the snprintf call.
  * `$cmd::unloadpackage` prints the loadpackage warning.
