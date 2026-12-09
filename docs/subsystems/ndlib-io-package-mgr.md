# ndlib/io: package manager, upper half (TU 1183)

Original file `shared/src/ndlib/io/package-mgr.cpp`, functions 0xa55800..0xa59c54
(57 functions). Reconstructed by recon-io2 in a temporary file, then merged during Phase 3c
integration into `src/shared/ndlib/io/package-mgr.cpp` as its second block (the lower half,
0xa50a50..0xa557ff, was reconstructed by recon-io). Types: `Unk_PackageMgr`, `Unk_Package` and
the related structures in `src/include/unk/ndlib-io.h` Section D.5 / D.8.

## What the upper half does

* **Login / logout.** `DoLogin` [N] logs in one item per call through the
  package.cpp callback `g_1757b28(package, item, pageHeader)`. After the last item it
  calls every login listener (`m_listeners`, intrusive list, slot 0) and sets
  `kPackageStatusLoaded`. `DoLogout` [N] logs every item out through `g_1757b30`.
  `LogoutPackage` [N] drops one request (`field_290`). At the last one a logged-in
  package logs out and goes into the awaiting-unload list (16 slots,
  `m_framesUntilUnload` = 3), a DataIsLoaded package is unloaded, and any other package
  is reset. The package then leaves the load, login and logout-request lists.
  `UnloadPackages` [N] counts down once per swap (it asserts that the swap counter
  `*m_config.field_18` changed) and unloads the packages that reach 0.
* **Per-frame update** `sub_0a56dd0(mgr, seconds)`, called by `Tick` [N]:
  1. logout requests, `UnloadPackages`, release of finished cancel and close ops;
  2. the loading package, through `sub_0a56200`, which runs one state step and
     refills the ring buffer with `UpdateFileStreaming` [N];
  3. the login package, through `UpdateLoginPackage` [N].

  Each of steps 2 and 3 loops until its package stalls (waiting for data or ops) or
  until the budget, measured with `rdtsc` / `g_153d958`, is used. A loading package
  that reaches DoingLogin goes into the login queue.
* **Streaming.** Reads of `g_dataRequestSize` (0x100000) bytes go into a ring buffer
  of `m_config.m_allocationGlobalPackageMgrRingBufferSize` bytes. At most `g_1525a5c`
  (32) reads are pending. Completed reads are collected oldest first into
  `m_dataAvailable` (`field_2bac`). A short read stops streaming
  (`ShutdownFileStreaming`). The LoadingPakHeader step copies the first 0x2c bytes
  into the package and checks the magic 0xa79 and the page count against
  `g_1754d1c`.
* **Requests.** `RequestPackage` [N] finds the package by name id or file-name id.
  If it finds none, or the one it finds is logging out, it takes a new slot with
  `PreparePackageForLoading` [N]. It then counts the request, queues the package and
  calls `m_config.field_20`. `sub_0a57d20` builds the pak path from the game object's
  root string (+0x2e22) and three directory numbers in `g_1524a70`
  (+0xb0 actor, +0xb4 cutscene, +0xb8 pak). It also handles the `~DATABRANCH/`
  prefix. `sub_0a580e0` loads a package and blocks until it is done: it ticks the
  manager with a 1 s budget and drives the texture manager. `ReloadPackage` [N] uses it.
* **Allocation.** `PackageMgr::AllocateLoginData` [N] (`sub_0a58530`) tries three
  sources in order:
  1. the package's own sub-pages (`Package::AllocateLoginData`);
  2. a free range of an existing page (`AllocateSubPage` [N]);
  3. a new loading-heap page.

  Steps 2 and 3 run under the package.cpp spin lock `g_1757b40`.
* **Queries and statistics.** Lookups by name, index and pointer; page ownership tests
  (`sub_0a58b20`, `sub_0a58bd0`, `sub_0a58d30`) and a heap visitor; VRAM slot counts;
  `GetLoadedPackagesJson` [N], whose package list is sorted by `sub_0a59430` (three
  groups, each sorted by name with a `bigsort.h` QuickSort instance).
* **Static initialiser** (0xa59ab0) constructs `g_packageMgr` (the inlined constructor
  0xa50ca0) and registers the `getLoadedPackages` console command.

## Names and evidence

| Address | Name | Evidence |
|---|---|---|
| 0xa563d0 | UpdateLoginPackage | the function's own assert passes `__FUNCTION__` 'UpdateLoginPackage' (line 0x7d0), and its whole body is the login step. Before this, the DB gave the name to 0xa56dd0, which only contains an inlined copy; 0xa56dd0 is now `sub_0a56dd0` |
| 0xa55ae0 | UpdateFileStreaming | own assert `__FUNCTION__` |
| 0xa58530 | PackageMgr::AllocateLoginData | own asserts 'AllocateLoginData' and the message 'PackageMgr::AllocateLoginData() - Out of memory ...' |
| 0xa587a0 | GetLoadedPackagesJson | own assert `__FUNCTION__` |
| 0xa596d0 | (QuickSort, not recorded) | own assert `__FUNCTION__` in `.\corelib/util/bigsort.h`. It is a template instance, and 0xc86420 already holds the name, so this one stays `sub_0a596d0` with the evidence in its notes |

The other names were already in the DB (string-evidence from the lead).

## Original behaviour kept

* `Tick`'s debug check (`g_1757af0`) returns from `Tick` at the first Wanted package
  that is in a list. It does not check the remaining packages.
* `RequestPackage` dereferences a NULL result of `PreparePackageForLoading` after the
  assert fails.
* The shutdown function `sub_0a57820` waits only for the first two of the four
  exists ops of a package (+0x150, +0x154).
* `IsLoadQueuePrefetched` always returns true. Only the file-name formatting and the
  flag bit 3 remain of its prefetch.
* `UpdateFileStreaming` updates its read high-water mark in `g_packageMgr`, not in
  `mgr`. `sub_0a58d30` also reads `g_packageMgr`, and `LogoutPackage` passes
  `g_packageMgr` to the statistics function.

## Unresolved

* Roles of the debug bytes `g_1757af0/af1/af2` (no writer found in the code).
* `Unk_PackageField30`: the animation count is the first U16, and three U16 at
  +4/+6/+8 decide the "animation only" group. The header keeps the struct as
  `{u64, u16}`.
* The element type of the comparator `sub_0a58750` (used by the lower half).
* `sub_0a593f0` (no callers) and the empty functions 0xa561f0, 0xa57620, 0xa58770
  (called by GameFramePostRenderUpdate), 0xa58780, 0xa58790 and 0xa58b10.
