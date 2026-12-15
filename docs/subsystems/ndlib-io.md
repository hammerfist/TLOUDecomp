# ndlib/io (TUs 1169-1187)

File system (on top of a statically linked FIOS2), prefetching, sound streaming,
the loading heap, packages (pak files) and the package manager, plus joypad,
keyboard and mouse input. Reconstructed by recon-io and its helpers. The upper
half of package-mgr.cpp (0xa55800 and up) is by recon-io2; see
[ndlib-io-package-mgr.md](ndlib-io-package-mgr.md).

Evidence tags: [V] seen in code, [N] name from a string in the image, [I] inferred.

## Status (recon-io scope: 362 functions, everything except the 57 recon-io2 functions)

| | count |
|---|---|
| matched (byte-matched, build MATCH) | 61 |
| reconstructed (compiles) | 300 |
| named (static initialiser 0xa47c50, see joypad) | 1 |

MATCH* results are recorded as reconstructed.

## Files

| TU | File | Funcs | Content |
|---|---|---|---|
| 1169 | src/shared/ndlib/io/snd-streaming.cpp | 28 | Scream streaming-file callbacks over the engine file system |
| 1170 | src/shared/ndlib/io/joypad.cpp | 63 | joypad state, commands, mouse/jog glue |
| 1171 | src/shared/ndlib/io/file-system-fios2.cpp | 50 | engine file system on FIOS2 |
| 1172 | src/unsorted/tu_1172.cpp | 9 | BSD JSON_parser.c (library-match) |
| 1173 | src/unsorted/tu_1173.cpp | 12 | compiled-out tools link, reloadPak/reloadEffect commands |
| 1174 | src/shared/ndlib/io/prefetch.cpp | 24 | prefetcher |
| 1175 | src/unsorted/tu_1175.cpp | 8 | buffered text-file writer |
| 1176 | src/shared/ndlib/io/joypad-ps4.cpp | 17 | scePad / sceIme back end |
| 1177 | src/unsorted/tu_1177.cpp | 8 | path/string helpers, base-42 encode |
| 1178 | src/unsorted/tu_1178.cpp | 9 | sceKernel file copy, mkdir -p, remove |
| 1179 | src/shared/ndlib/io/loadingheap-util.cpp | 5 | loading-heap page dump |
| 1180 | src/shared/ndlib/io/package-util.cpp | 9 | pak header access, page free/validate |
| 1181 | src/shared/ndlib/io/loadingheap.cpp | 29 | LoadingHeap |
| 1182 | src/unsorted/tu_1182.cpp | 12 | package memory debug bar widget |
| 1183 | src/shared/ndlib/io/package-mgr.cpp (lower half recon-io, upper half recon-io2) | 89 | PackageMgr |
| 1184 | src/shared/ndlib/io/file-system-ps4.cpp | 14 | FIOS2 init/terminate |
| 1185 | src/shared/ndlib/io/streaming-state.cpp | 5 | streaming-system registry |
| 1186 | src/unsorted/tu_1186.cpp | 5 | libSceMouse |
| 1187 | src/shared/ndlib/io/package.cpp | 23 | Package |

Declarations: `src/include/unk/ndlib-io.h` (new; sections A joypad, B file system,
C streaming/prefetch, D loading heap/packages/package manager). Platform headers
(new, project-written, declarations only): `unk/sce-fios2.h` (static FIOS2 entry
points as `sub_`, probable sceFios* names in comments from trace strings;
`sceDiscMapIsRequestOnHDD`), `unk/sce-kernel-io.h`, `unk/sce-pad.h` (scePad,
sceIme, sceUserService, sceMouse), `compat/ctype.h`, `compat/locale.h`.
Every TU starts with the `ND_TU_STATIC_HELPERS` pair.

## File system (file-system-fios2.cpp, TU 1171; file-system-ps4.cpp, TU 1184)
- `g_1743038` (0x338 bytes, also reachable as g_1524a70+0x28) is the engine file
  system, `Unk_FileSystem`. Its methods wrap the FIOS2 library linked into the
  eboot (TUs ~1544-1565). That library is declared only, never reconstructed.
- `ResolvePath` [N]: absolute paths pass through. Anything else becomes
  `/host/Z:/<path>` and asserts `m_hostFSAvailable`.
- Each op fills a 0x30-byte FIOS attribute block: +0x10 handle, +0x18 priority
  (a FIOS int8 priority passed as an unsigned byte), +0x1c call-site tag
  0xdb13XXYY, +0x20 completion callback.
- Sync API:
  - exists/delete/stat/open/close/fstat
  - read/pread/write/pwrite/seek/tell/size
  - directories (`OpenDirectorySync` [N])
  - archive mount/unmount
- Async API [N]: ExistsAsync, StatAsync, OpenAsync (path, pFh, pOp, flags, prio),
  CloseAsync, FstatAsync, ReadAsync, PreadAsync, WriteAsync, PwriteAsync,
  PrefetchAsync.
  - Poll with 0xa495b0, wait with 0xa49590, cancel with 0xa49580, free with `ReleaseOp` [N].
- `ErrFromFios` [N] maps FIOS/kernel errors to engine codes. It asserts on disk
  full, NDI fileserver disconnect and unknown codes. 0xa499b0 turns an error into text.
- 0xa498d0: range-on-HDD check (`sceDiscMapIsRequestOnHDD`), gated by game-loading.
- TU 1184 `Init` (0xa59e90, own assert text; the name is kept in notes only):
  - Allocates FIOS2 buffers from memory id 0x3c and calls sceFiosInitialize.
  - Adds RAM-cache filters for sound1, animstream14 and texturedict1 (memory id
    0x8c), then a PSARC dearchiver filter.
  - Memory id 0x8d is the PrefetchAsync scratch buffer.
  - 0xa5a400 terminates.

## Prefetch and sound streaming (TUs 1174, 1169)
- Prefetcher `g_1525260` (0x790 bytes) warms the FIOS caches in 0x80000-byte
  PrefetchAsync steps. It has a queue of up to 6000 entries keyed by
  StringToStringId, and priorities from kVeryLow to kNow.
  - `PrefetchFile` [N] queues a file or re-prioritises it.
  - Update 0xa4c3b0 picks the highest priority, drops files already on HDD and
    prints `[PREFETCH]` stats.
- snd-streaming connects Scream's streaming-file interface to the file system:
  - 48 stream contexts guarded by a mutex.
  - 0xa43130 registers 12 callbacks: sync open/seek/read/close and the async
    `fiosSndStreamFileAsync*Function` [N] family.
  - 48 bitstream records, each with 64 read ops.
  - A file that is not on HDD must already be prefetched at kCritical or higher.
  - Scream error codes are 0x81000602..605. The messages are formatted but never printed (kept).

## Loading heap, pages, packages (TUs 1179-1182, 1185, 1187)
- **LoadingHeap** (`Unk_LoadingHeap`, `g_1754c10`, 0x108 bytes):
  - Three FixedSizeHeaps of 1 MiB pages: standard, overflow and debug.
  - `Alloc` / `AllocDebug` [N] fall back to the overflow heap and track peak use.
  - Out of memory, it dumps every page (`LoadingHeapPageDisplayFunctor` [N]) and asserts.
  - `LoadingHeap::s_PageSize` [N] is `g_1754d18`.
- **Pages**: a page is split into 64 sub-pages of 16 KiB.
  - Each run of sub-pages starts with a 0x24-byte page header: allocation mask,
    `m_owningPackageIndex` [N] (-1 = free), `m_pageSize` [N], type
    (MAIN/DEBUG/VRAM/OTHER/TEMP) and item refs.
  - `PageMaxSize`, `PageMask`, `AllocateFromSubPage`, `InitializePageAsFree`
    (package.cpp) and `FreePage` / `ValidatePage` (package-util.cpp) manage the masks.
- **Pak file format** (seen in code):
  - The header (0x2c bytes) holds:
    - magic 0xa79
    - header size
    - item-table location
    - page count
    - page-entry table offset (12-byte entries: file offset, `m_pageSize`, type)
    - fixup-list count, which must be 8, and the fixup table
    - VRAM byte count and VRAM table location
  - Fixups are {i16 source page, i16 target page, i32 offset}.
  - `GetPakHdrPageEntry` [N] reads a page entry; 0xa4f680, 0xa4f710 and 0xa4f970 relocate.
- **Package** (`Unk_Package`, 0x2a8 bytes, 350 records in the manager):
  - Holds an owned sub-page table, a status from the 15 `kPackageStatus*` values
    (`GetStatusString` [N]), a name and 8 whole pages.
  - `AllocateLoginData` [N] serves level-login allocations under spin lock `g_1757b40`.
  - `Unload` [N] releases everything.
- **StreamingState**: up to 8 registered streaming systems (`RegisterStreamingSystem` [N]).
- **TU 1182**: a debug widget (vtable 0x14ec488) that draws one coloured bar
  segment per loaded package. The `Unk_Widget_717` view in `unk/ndlib-io.h` is abstract [I].
  The package bar supplies slots +0x10, +0x18, +0x28, +0x30, +0x48 and +0x50.
  The separate widget view in TU 1285 leaves +0x18 through +0x50 to its concrete
  container (vtable 0x14f05f8). Neither view has an identified standalone base table.

## Package manager (package-mgr.cpp, TU 1183)
- `PackageMgr` (`Unk_PackageMgr`, `g_1754d68`, 0x2d88 bytes, layout in ndlib-io.h D.8).
- One package streams at a time (`m_loadingPackage` [N]) through a ring buffer.
  The buffer is filled by up to `g_maxNumAsyncReadOps` (0x20) PreadAsync
  requests of `g_dataRequestSize` (0x100000) bytes each [N].
  `ConsumeData` [N] reads it out.
- Lower-half state steps (recon-io):
  1. Wanted: tries dirs A/B and `-tstrm.pak` variants.
  2. DoesFileExists.
  3. OpenFile [N].
  4. LoadingPakHeader.
  5. LoadingHeader [N].
  6. LoadingPages [N] (with `FreeLoginPages` [N]).
  7. LoadingVram [N]: pages go to the texture manager, 10 per call into 32 slots.
  8. DoingLogin [N].

  Errors go to `CancelLoadOfPackage` [N]. `ShutdownFileStreaming` [N] parks
  cancelled reads and closes in 32-slot arrays.
- Upper half (login/logout, Tick, requests, unloading, console command
  `getLoadedPackages`): see [ndlib-io-package-mgr.md](ndlib-io-package-mgr.md).

## Input (TUs 1170, 1176, 1186)
- **joypad-ps4.cpp**: pad 0 only. PadJob 0xa4db80 opens scePad for the initial
  user and reads up to 64 buffered records. 0xa4d360 converts them into
  `Unk_PadState` (0x530 bytes):
  - sticks with a 0.08 dead zone
  - motion
  - 2 touch points
  - button bits
- **Light bar and rumble**: `UpdatePadLightBar` [N] applies the light-bar colour
  with the highest priority; rumble goes through 0xa4d110.
- **Keyboard**: libSceIme, a 256-bit key-down set.
- **joypad.cpp**: one `Unk_Joypad` per port.
  - Update 0xa46570 derives stick-direction, trigger and touch-swipe bits,
    pressed/released masks and press times, and runs an accelerometer filter.
  - Commands are button requirements (not held / held >= t / pressed within t /
    released within t) plus stick thresholds, looked up through DC map symbols.
  - `DisableCommands` [N] disables commands by list, with 22 timed slots.
- **Mouse** (TU 1186 + 0xa47310): libSceMouse deltas move a cursor in 1280x720.
- **Static initialiser 0xa47c50**: status `named`. Upstream clang folds the
  object into .data, so no initialiser function is emitted.

## Names
All names are string-evidence from the function's own assert or `__FUNCTION__`
text, except:
- JSON_parser functions (TU 1172): library-match with BSD JSON_parser.c.
- PageMaxSize: a caller's assert text.
- $cmd::*: the command table.

Generic duplicates (Init, Lock) are kept only in notes. The 0xa56dd0 /
0xa563d0 UpdateLoginPackage question is settled in recon-io2's document.

## Open questions
- Class names of the file system, prefetcher, joypad, keyboard, package manager
  owner and texture-manager interface (sub_0b04xxx).
- Most of `Unk_FileSystem` +0x000..+0x317.
- The 0x70000000 value StreamingState returns when no system is registered.
- Package +0x1f8/+0x218/+0x230/+0x240.
- Where the overflow and debug heaps are initialised.
- The DoesFileExists choice cascade (kept as compiled).
- Game option bytes used by joypad and package-mgr (named by use only).
- String ids 0x75b553ff, 0x28bf528a, 0x35b0e776.
- Prototype conflicts with other agents' local declarations:
  - data-loading.cpp (RequestPackage, sub_0a577b0, sub_0a580e0)
  - level.cpp / level-mgr.cpp (RequestPackage, ReloadPackage, ReleaseLoadedVramPages, `g_1757af1` as U8)
- Quirks kept as compiled:
  - OpenDirectorySync leaks the op on errors.
  - Seek truncates to int.
  - TU 1178 copies only when the output fd is 0.
  - The prefetch stats print constants.
  - The IME handler may index past its key array.
