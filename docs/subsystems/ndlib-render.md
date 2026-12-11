# ndlib/render

Original `shared/src/ndlib/render/` (TUs 1233-1471 with gaps). Shared declarations: `src/include/unk/render.h`.
This page starts with the `ndgi` submission path; add sections as TUs land.

## ndgi/frame-submission.cpp (TU 1315)

Reconstructed on master by o55-rnd-5 in parallel; that version is the one in the tree. render-1's
version was dropped when master was merged into this branch, so there is one definition per
function.

## ngen/shader-pool.cpp (TU 1443, render-1)

`PatchGradientAdjust` (0xc3ba30) walks a GCN shader's code (instruction sizes by encoding, end
from the `OrbShdr` trailer, assert line 0x190) and patches it for the current render size
(`g_17a1290` +0x1a6/+0x1a8 as U16; 1.0 when zero): literal 480.0 becomes w/4, 270.0 h/4, 1/480 4/w,
1/270 4/h; VOP1 op 0x3a is rewritten (`(insn & 0xfffe0000) | 0x280`); MIMG ops in the mask
0x636360db63636363 (op 0x20 + bit) get bit 0 set and MIMG op 1 is masked with 0xfe03ffff.

## util/screen-shot*.cpp (TUs 1350, 1355, 1357, 1367, 1368; render-1)

**ScreenShotAct** (`unk/render.h`; name from the writers' messages): one instance, `g_1a7b960`
(0xb0 bytes). Requests fill a directory (`m_pSnapshotPathName`, assert text) and a file name, set
the output type `m_14` (0 bmp, 1 tga, 2 png, 3 jpg, 4 server, 5 exr, 6 cube-map raw; names table
0x14f21f0) and raise a pending flag (`m_11` cube map, `m_12` video, `m_13` shot). The base
directory is a string in the game interface object (+0x118 or +0x918 by `g_181a770[0xe7]`).

| Request | Directory / name |
|---|---|
| `TakeAScreenShot` | `<base>/screenshot`, `shot_<YYYYMMDD_hhmmss>`; continuous mode (`g_181a770[0xe1]`) `continuous_shot/<time>` and `%06d`; a script name (`$script::take-screenshot`, 0xba29c0) under +0xd18 |
| `sub_0ba3d00` | `cubemap[/tmp]`, face names PosX..NegZ |
| `sub_0ba3e50` | `videoshot`, `video_<time>_vNNN_hNNN` (`g_181a770` +0x13c tiles per row) |
| `sub_0ba40c0` / `sub_0ba4160` | `tmp`: `hirezN` tiles, `left` / `right` stereo eyes |
| `sub_0ba4310` | `textureshot`, `textureshot_<time>_<All/Diffuse/Normal/Spec/Ambient/AO/Transp/Shadow>`; `sub_0ba41c0` applies the matching debug render settings (settings.cpp timed setters, priority 1000) |

`sub_0ba3fb0` builds the hi-res tile matrix at +0x70: scale `side / 2` (side = sqrt(count)) and
offsets `1/side - 1 + 2col/side`, `1 - 1/side - 2row/side`; a negative index restores the identity.

**Per frame** (RenderFrameJob): `sub_0ba3070` reads the frame back (`sub_0ba2d00`, render target
0xa4 for exr, else 0x6d; cube maps 0x6e/0x6f; centre-quarter crop when `g_181a770` +0x39c is set)
and calls `sub_0ba31f0` ('DumpFrame'), which dispatches: raw (`DumpFrameRaw`, bottom-up unless bmp)
when +0x39c or the render-option test `sub_0aebc70`; the tasker hand-off first when
`g_181a770[0xe4]`; then by type. The EXR path (DumpFloat16Image, inlined) writes a header
(0xba66e0) and scan lines (0xba6a30, TU 1354) with compression from table 0x11865c0 by setting
+0x708, double-buffering two 256 KB halves with `WriteAsync`.

**Unk_ScreenShotBuffer** (0x19 bytes): `m_pBuffer`, `m_format` (1..5: 4, 4, 8, 16, 12 bytes per
pixel), `m_width`, `m_height`, `m_stride`, owned flag. `AllocBuffer` copies into a context-8 block
(16-byte aligned); `DisposeBuffer` frees it.

**Writers**: TGA (RLE, 30-row bands), BMP (32-bit BGRA, 30-row bands, vertically flipped), JPEG
(SDK encoder wrapper 0xc508c0, file or tasker `g_16f77b8`); PNG and all stitch entry points except
the BMP hi-res stitch only print "Not implemented". Original quirks kept: TGA and BMP ignore
`m_stride`/`srcX` in places and always read whole 30-row bands; the TGA encoder's repeat packets
start one pixel late; the JPEG writer passes the full buffer and ignores `srcX`/`srcY`.

**CameraControlScreenShot** (vtable 0x14f1f80, 0x240 bytes, type record `g_1a7ba10`, parent
CameraControl) with configuration "kCameraScreenShot" (`g_1a7bb00`, kind (5, 0xfffffff), priority
4); `sub_0ba4490` requests it through the camera manager.

### Not reconstructed / open questions

* 0xba1d30 / 0xba2080 / 0xba2290: CameraControlScreenShot camera maths (vf_188, vf_1b8).
* 0xba2d00: GPU read-back (copy-texture-to-buffer context, staging texture, FinalizeReadBack);
  needs the ndgi context API declared.
* 0xba6df0: screenshot-server hand-off (sockets; TU 1355). 0xbb80b0: hi-res BMP stitch.
* Roles of the camera-manager calls 0x748060 / 0x749c20 and of the EXR helpers are inferred.

## ngen/json-dom.cpp (TU 1324)

master has its own reconstruction of this TU (15/15, commit db67804), so it is kept and render-1's copy
was dropped in the merge. render-1's old `Unk_JsonDomNode` section in `unk/render.h` was removed
(no other file used it).

## lighting/ambient-probe-cache-mgr.cpp (TU 1305)

Reconstructed upstream by o55-rnd-3 in parallel; that version is the one in the tree. render-1's
version was dropped when this branch was rebased onto master, so there is one definition per
function. Declarations are in the o55-rnd-3 section of `unk/render.h`.

## texture/tga-reader.cpp (TU 1346, render-1)

`sub_0ba0320(device, path, mips, &fileSize)`: loads a .tga, unpacks it (`sub_0b9f8d0`,
'UnpackTarga': raw or RLE, 24/32-bit RGB or 8-bit grey, to A<<24|B<<16|G<<8|R, flipped unless the
top-left bit is set), optionally builds a 2x2 box-filtered mip chain (count = min of 'MipsBySize'
of width and height), and creates the texture with `CreateTextureMap2d` (format 0xe). Original
bugs kept: the RLE buffer is overrun by the header size; raw packets advance the source by their
unclamped length; 24-bit pixels get alpha 0; every mip level is described with level-0 pitches;
a failed unpack leaks the file buffer.

## dev/render-options.cpp (TU 1279, render-1)

28 accessors of `Unk_RenderOptions` (`g_181a770`): mode tests on +0x000 (values 1..6, meaning
UNRESOLVED), field-of-view setter (`tan(deg/2)` cached), hi-res capture pass count `(2n-1)^2 + 1`,
`IsHiresCaptureFrameDone`, `GetCameraScaleOffset` (scale n and tile offset of pass
`m_subPixelIdx`), a mode chooser and two flag setters. Not reconstructed: the 3006-byte constructor
0xaeaf10 and its static initialiser 0xaebfd0.

## util/exr-image.cpp (TU 1362, render-1)

`Unk_ExrImage` (0x38 bytes): allocator context, channel array and count, attribute array
(capacity 64, 0x28-byte `Unk_ExrAttribute`: name, EXR type name, data, size, flags bit 0 = not
owned) and count, width and height. Reconstructed: constructor, destructor (every free preceded by
a context push), the qsort name comparator, the attribute adders and the whole-image channel
wrapper. Original bug kept: the "string" adder copies the value before the capacity test and leaks
it on failure. Not reconstructed: `InitializeExrImage` 0xbaf7c0, the channel adder 0xbb0800 and
the writer 0xbb0f80. The capture path in gamelib (`CutsceneCaptureRenderSaveScreenshotBufferToDisk`)
is the only user.

## ndgi/cached-device-context.cpp (TU 1316)

Reconstructed on master by o55-rnd-5 in parallel; that version is the one in the tree. render-1's
version was dropped when master was merged into this branch, so there is one definition per
function.

## ndgi/ndgi-orbis-device-context.cpp (TU 1312, render-1)

The Orbis device context. It starts with the Gnmx graphics context (TU 1848 calls) and holds the
TU 1824 member at +0x2e8, which takes a shader stage 0..3 as its first argument. 69 functions
are reconstructed:
* six global pointer slots, each with a setter and a getter (0x19b39b0..0x19b39d8);
* fixed-argument Gnmx calls (events 0x2f / 0x30 on zeroed 8-byte blocks, 0x16 / 0x2e / 0x3b, ...);
* the blend state (a control word per enabled render target, optional factor, masked second word),
  the depth state (dwords at +0 / +8; the stencil reference is packed into bits 0-7 and 24-31 around
  the 16 bits at +5) and the raster state (two dwords);
* per-stage constant-buffer and sampler setters (a generic one and four stage copies each; the
  constant-buffer loop asserts `desc.m_bUniqueDynamicSingleFrameCopy` for buffer types 4, 7 and 8),
  and dispatch to 0xb32090 / 0xb2fbd0 / TU 1824 (stage 2 is VS, stage 1 is PS, from the cached
  callers in TU 1316);
* the `RunUserReadBackCallback` job entry (calls `*arg` with `arg`) and its job-name registration;
* six empty functions.

The Gnmx interface is declared in the new header `unk/gnmx.h` with placeholder names; the meaning
of the fixed arguments is UNRESOLVED. The device-context fields both TUs touch are in
`Unk_NdgiDeviceContext` (unk/render.h).

Batches 2 and 3 completed the TU (148 of 148 reconstructed, verification `compiles`):
* MemSetCompute / MemCpyToTextureCompute and the compute copy 0xb2e770 (CS dispatch over a
  buffer), ClearRenderSurface (8/16/32-bit UNORM and 64-bit half-float clear colours; fast clear
  zeroes the CMASK and stores the colour in the target), the depth-target copy 0xb314a0;
* BeginQuery / EndQuery, the read-back job 0xb30740 and its queueing 0xb307d0;
* PrepareVertexStreams (one AddBuffer per vertex stream, TU 1313), the viewport 0xb30060;
* the VS / PS / CS setters 0xb32430 / 0xb325c0 / 0xb327b0 (resource tables at +0x55e0, +0x3db8,
  +0x2590; with g_181a770[+0xd7] set they do a once-per-frame setup through 0xb3a700..0xb3a7f0);
* the fixed 4-sample pattern 0xb32b60 and the remaining render-target, UAV and constant setters.

Original bugs kept, with comments: the dangling `&p` in 0xb307d0, the `(&pBuffer)[idx]` read in
0xb2f490, and the NULL reads in 0xb31740 and 0xb32090. The bare thunks are given the argument
counts their callers pass.

## interface/material-table.cpp (TU 1294, render-1)

26 of 37 functions:
* `GetNumTexturesByIndex` / `GetTextureByIndex` over 0x10-byte texture collections (technique,
  `m_numTextures`, texture array) at +0x18/+0x20. INFERRED: these are part of the 0x30-byte
  `Unk_MaterialTable`; `Unk_TextureCollectionSet` in render.h keeps them apart until that is
  proven.
* The collection destructor.
* The per-entry forwarders to ngen/material.cpp (TU 1329).
* The id search `sub_0afe0f0`, used by TU 1390.
* A master table of up to 0x200 (pointer, key) pairs (`g_181e700`, count `g_1820700`), searched
  from the end and iterated with a callback.
* An intrusive list (head `g_1820708`, with a vtable) with init, append and unlink.
* Small helpers.

Not reconstructed: the login/logout and parameter-table callbacks, `PrepareBinary`-related code
and the static initialiser that constructs the list head (it stores vt_14f07c0).

## lighting/ambient-shadows.cpp (TU 1310)

Reconstructed upstream by o55-rnd-3 in parallel; that version is the one in the tree. render-1's
version was dropped when this branch was rebased onto master, so there is one definition per
function. Declarations are in the o55-rnd-3 section of `unk/render.h`.

## post/post-shape-win.cpp (TU 1339)

Reconstructed on master by o55-rnd-6 in parallel; that version is the one in the tree. render-1's
version was dropped when master was merged into this branch, so there is one definition per
function.

## cubemap-set.cpp (TU 1259)

Reconstructed upstream by o55-rnd-3 in parallel; that version is the one in the tree. render-1's
version was dropped when this branch was rebased onto master, so there is one definition per
function. Declarations are in the o55-rnd-3 section of `unk/render.h`.

## gui/hud-quad.cpp (TU 1290, render-1)

14 of 30 functions, the most-called ones (29 to 75 callers each).

**Data.** A HUD quad (`Unk_HudQuad`) is four 0x40-byte vertices. Each vertex holds
position (z = 0), texcoord, two unwritten floats and two `Unk_Vec4` colours; the second colour
is the same on all four corners. The quad's last word (+0x100) is always 0.

**Functions.**
* Builders:
  * `sub_0af7f30` copies four vertices;
  * `sub_0af8000` builds a quad from two corners, texcoord corners and top / bottom colours;
  * `sub_0af8100` builds one from an `Unk_HudRect` plus an offset.
* Texture binding: `sub_0af9830` stores four textures in `Unk_HudQuadState`.
  * With an open batch, it passes them to the batch (`sub_0af8810`).
  * Otherwise it pushes a 0x50-byte item (type 0x3039) onto the HudDrawQueue `g_181db90`. This
    is the inlined `hud-draw-queue.h` `PushItem`, which allocates from the queue's HeapArena,
    appends the item to the list, and asserts "itemPlace" with the message "HudDrawQueue
    is out of space".
* `sub_0af96b0` draws a quad: into the batch, or as a type 0x303a item.
* Wrappers build a temporary texture set through the setter `sub_0af8800`, which is inlined;
  writing it as a brace initialiser does not match.

**Not reconstructed.** Begin_Actual / End_Actual and the batch code, the remaining four
builders, and the queue push for quad items.

## dev/menu-selectgeo.cpp (TU 1277, render-1)

16 of 26 functions: the "Select Background" debug-menu callbacks (message 4 = activate) and small
helpers. Nine submenu callbacks just return false. `sub_0ae3d10` passes the frame counter of the
clock at `g_1524a70.field_18+0x120` to the selection update 0xae4290; `sub_0ae3fd0` clears its
submenu. The selection state `g_181a480` and the lookup result are file-local overlays.

**Not reconstructed.** The menu builder 0xae3480, the instance and collection lookups (which read
the lock-protected background-geometry table at bss 0x179fe00, with asserts from bg-geometry.h
and mesh.h), and the selection update 0xae2e60.

**Open question.** The 0xae3d10 local sits in an 8-byte slot.

## post/post-geometry.cpp (TU 1340)

The file on master (o55-rnd-5 / o55-rnd-6) is the one in the tree. render-1 added the
unreferenced plane-distance helper `sub_0b921b0` to it when merging; master's version did not
have it.

## gui/hud-draw-queue.cpp (TU 1286)

master's reconstruction (17/17, `Unk_HudDrawQueue` in `unk/ndlib-gui.h`) is kept and render-1's copy
(13 functions) was dropped. `hud-quad.cpp` now uses `Unk_HudDrawQueue`. `Unk_HudListNode` stays in
`unk/render.h`, which `ndlib-gui.h` includes, so it is declared once.

## lighting/light-rendering-win.cpp (TU 1303, render-1)

12 of 23 functions, all small helpers (most have no callers).

* **Angle intervals.** `sub_0b17660` makes an interval from two angles, `sub_0b176b0` extends it,
  and `sub_0b17710` handles a list (it inlines the first two). A gap of more than pi is treated
  as a wrap-around and the far end is shifted by 2 pi. All three reproduce the original
  instructions (MATCH*).
* **One-time state set-up** (`sub_0b12620`): render states, samplers, target set 0x39 and a
  full-screen quad (pass 0xa4).
* **Light-culling constants** (`sub_0b13360`): tile counts for 8x8, 64x64 and 64x32 tiles of the
  render size, plus two floats from render camera 0. They go into constant buffer slot 1.
* **Signed plane angle** (`sub_0b12740`).

**Not reconstructed.** `DeferredRuntimeLightRendering` (0xb17810, 22.7 KB), screen-space light
culling, and the polygon variant of the angle range (0xb12850). The polygon variant leaves its
outputs uninitialised when the count is 0, an original bug to keep.

## lighting/ssr.cpp (TU 1302)

Reconstructed upstream by o55-rnd-3 in parallel; that version is the one in the tree. render-1's
version was dropped when this branch was rebased onto master, so there is one definition per
function. Declarations are in the o55-rnd-3 section of `unk/render.h`.

## ngen/geometry-desc.cpp (TU 1326)

master's reconstruction (26/26, `Unk_GeometryDesc`) is kept and render-1's copy (also 26/26) was
dropped along with its `unk/render.h` section.

## ngen/vertex-stream.cpp (TU 1322, render-1)

All 19 functions.

* **Streams.** A stream (`Unk_VertexStream`, 0x30 bytes) holds a GPU buffer, a header (attribute
  count, owns-buffer flag, stride, vertex count) and up to four attribute definitions.
* **Linking to a shader.** A stream set has 32 streams. `LinkToShader` matches each shader input
  to the *last* stream that defines its semantic and fills the input-layout elements.
* **Error stream.** Any input without a matching stream uses the error stream. This is one
  shared stream of 0x1000 grey vertices (0.5, 0.5, 0.5, 1), built on first use under a spin lock.
* **Byte matches.** The two semantic searches reproduce the original exactly (MATCH).

## ngen/object-cache.cpp (TU 1323, render-1)

All 15 functions. The cache is `Unk_ObjectCache` (0x2680 bytes, global `g_1a51360`). It reuses
GPU state objects in five sections:

| Section | Limit |
|---|---|
| Input layouts | 0x400 |
| Blend states | 0x20 |
| Depth-stencil states | 0x20 |
| Rasterizer states | 0x10 |
| Sampler states | 0x10 |

* **Section layout.** Each section has a hash table, an object array, a count and a
  reader/writer lock. In the lock word, bit 63 marks a writer and the low bits count readers.
* **Requests.** A `Request*` function hashes a packed key with `sub_0c68740`. The rasterizer key
  is 8 bits and is used directly as its hash. The function looks the key up under the read lock.
  On a miss it takes the write lock and looks up again, but only if the count changed in between.
  It then creates the object, stores it and inserts its index.
* **Cache off.** If the render option byte `g_181a770[0x7b2]` is clear, every request creates a
  new object.
* **Hash table.** The table comes from the inlined header `ndlib/util/splash.h`; its class name is
  unknown (`Unk_SplashTable<kBits>`).
  * Buckets hold 4 keys and 4 values. Each key hashes to two buckets, using the multipliers
    0x9e3779b1 and 0x811c9dc5.
  * Lookup is SSE code inlined at every caller.
  * `Insert` is compiled once per table size: 0xb582b0 (256 buckets), 0xb58960 (8), 0xb59460 (4).
* **Original bugs, kept.**
  * When `Insert` gives up after (buckets × 32 − 1) evictions, the last evicted entry is lost.
  * `UpdateSamplers` asserts `count < 0x10`, so the assert fires when the sampler table is full.
  * `UpdateSamplers` never frees the previous sampler descriptor array.
* **Global type.** `g_1a51360` is still declared as a byte array in `unk/ndlib-fx.h`, so
  `object-cache.cpp` defines it with its real type and does not include that header.
* **Proposal.** Users of `g_1a51360` could switch to `Unk_ObjectCache` from `unk/render.h`.
  `wetfx.cpp` reads `+0x2670`, which is `m_pSamplerSharps`.

## ngen/const-buffer-mgr.cpp (TU 1328, render-1)

29 of 41 functions: the constant-buffer pools, the statistics and the static initialiser.

* **Pools.** A pool (`Unk_CBufferPool`, 0x40 bytes) holds reference-counted constant buffers,
  keyed by the 64-bit id of their layout description (`Unk_CBufferInfo`). There are
  76 + 2 static pools, at `g_1a74310`, `g_1a74350[0x4c]` and `g_1a75650`.
* **Scopes.** Each pool has one of eight scopes: Global, View, Material, Instance,
  InstanceFrame, SubInstance, LightEnv, VertexStream. `CBufferScope` maps a scope's name id to
  its number. `RegisterCBufferInfo` uses the scope to name each new buffer, for example
  "Material ConstantBuffer".
* **Registering.** `RegisterCBufferInfo` adds a reference. On first use it creates the buffer
  (memory type 0x2f) in the first free slot. `sub_0b62550` and `sub_0b62660` remove references.
  At zero the buffer is released, and free slots are trimmed from the end.
* **Counters.** `g_1a756c0` counts the bytes of all registered buffers and `g_1a756d0` counts
  the buffers.
* **Rebuilding.** `sub_0b62760` rebuilds a pool's dirty buffers. Each layout variable is copied
  from the named parameter that has the same name and size, otherwise from its default data.
  * Over 0x40 bytes it uses memcpy, otherwise a dword or qword loop.
  * A pass is wrapped in `sub_0b308e0` and `sub_0b308f0` unless the context byte `+0xe888` is
    set.
* **Timing printout.** `sub_0b62e50` prints the per-frame timing counters in milliseconds when
  render option `+0x35c` is set, then resets them. 'RingAlloc' is always printed as 0.0.
* **Reference list.** `Unk_CBufferRefList` is a sorted (key, count) array of 0x400 entries.
* **Original quirks, kept.**
  * Releasing all buffers leaves each slot's key and reference count in place.
  * `sub_0b622a0` is a loop over the used slots whose body is empty in this build.
  * `sub_0b62760` clears the pool's dirty flag while holding only the read lock.
* **Byte matches.** 6 functions are MATCH and 6 MATCH* with clang 3.8.1.
* **Not reconstructed (released).**
  * The large per-pass update `0xb63030` (34 callers).
  * The registry `g_1a53ad0` functions `0xb63c70`, `0xb64580`, `0xb648a0` and `0xb64bd0`. The
    registry uses its own 4096-bucket splash table, whose `Insert` (`0xb642b0`) is a second copy
    of the one in `object-cache.cpp`.
  * The job-side helpers `0xb65320`, `0xb653d0`, `0xb65660`, `0xb65710`, `0xb65a70`, `0xb65b60`.
* **Proposal.** Move the `Unk_SplashTable::Insert` template body into a shared header so both TUs
  can instantiate it.

## texture-dictionary-manager.cpp (TU 1260, render-1)

All 23 functions reconstructed; the layout is `Unk_TexDictMgr` in `unk/render.h`, global
`g_17aaa40` (0x62040 bytes).

* **Slots.** `Login` (0xac8500, tail-called by `PackageLoginResItem`) relocates the dictionary's
  entries by the package's `field_010` and stamps them with `field_144`. It then takes one of
  `kMaxDictionaries` (30) slots, opens the pak with `OpenAsync` (directory +0x1598 or +0x1998
  of the game config, as `package-mgr.cpp` does) and calls `AddDictionary`. `Logout` closes the
  file (CloseAsync, ReleaseOp ×2, wait), calls `RemoveDictionary` and moves the last slot into
  the hole. Both run under `m_lock`.
* **Double-buffered lookup.** Entries, entry counts and the id → index table exist twice,
  selected by `m_dictionaryGeneration & 1`. Readers call `sub_0ac95a0`, which adds a reader to
  the job counter `m_pReaders` and returns the generation. They pass that generation to the
  `UnGuarded*` functions, which assert it is still current, and finish with `sub_0ac9630`.
  Writers do the following:
  1. Wait until they are the only reader (`sub_0ac9440`: counter +1, `sub_0c6b160(c, 1, 0)`,
     counter −1).
  2. Copy the current buffer into the other one (`sub_0ac9650`).
  3. Edit the other buffer.
  4. Bump the generation under `m_generationLock`.
* **Table.** This is the corelib `Unk_HashTable<uint32_t, uint32_t>` (`unk/hashtable.h`), with
  50000 nodes and allocator context 5. It is used as a multimap: the out-of-line `Insert`
  (0xac9aa0) never looks up the key, and `RemoveDictionary` follows the chain to the node whose
  key and value both match. After removal, later indices are shifted down, the entry array is
  compacted with `memmove`, and the other slots' `m_firstEntry` values are adjusted.
* **Timing.** Add and Remove each record two times from TSC ticks: the whole call, and the time
  after the wait. They also keep maxima of both. Original quirk, kept as is: `AddDictionary`
  stores the current time into its second maximum (+0x62004) instead of taking the max.
* **clang 3.8.** MATCH 3 (the empty functions), MATCH* 4, MISMATCH 16.
  * Most mismatches are scheduling or register allocation, with sizes within a few bytes.
  * In the original, the table `Init` is inlined into `sub_0ac8280`, and the static
    initializer's 30-slot clear loop is fully unrolled. clang 3.8 does neither for this source.

## fg-draw-mgr.cpp (TU 1254, render-1)

28 of 30 functions are reconstructed. The two that are not, `PrepareInstanceForRendering`
(0xac2490, 3133 bytes) and its matrix-pass sibling 0xac3b80, do per-anim-data joint and matrix
work on `Unk_AnimData` internals. Both are declared in `unk/foreground.h` and released.

* **Shared-header change.** New header `unk/foreground.h`. `Unk_FgInstance`, `sub_0afb870` and
  `class Unk_Foreground` were moved there unchanged from `foreground.cpp` (opus55-nav-1). The
  move was needed because `Unk_FgDrawMgr` (g_17a8d00, 0x1988 bytes) derives from
  `Unk_Foreground`. `foreground.cpp` now includes the header, and its function bodies are
  untouched.
* **Instance bitmaps** (8192 bits each):
  * `m_head.m_table`: in use.
  * `m_allocated`: allocated since the last `FrameBegin`.
  * `m_freed[frame & 3]`: freed in that frame.

  How the bitmaps are used:
  * `AllocateInstance` takes the lowest index clear in all six maps and appends it to the anim
    data's driven-instance list. The list is the u32 array at `Unk_AnimData +0xf8/+0xfc/+0x100`,
    whose names come from asserts.
  * `FreeInstance` moves the instance's bit to `m_freed` of the current frame.
  * `FrameBegin` merges `m_allocated` into `m_table`. It then releases (`sub_0afb120`) the
    instances freed three frames ago, after asserting that the render frame's
    `m_gfxEopTick` (+0x9d8) is set.
* **Prepare pass.** `sub_0ac1580(bucket, arg)` selects the anim slots of a bucket: allocated
  (bitmap 0 clear), in bucket bitmap 8+b, and not in bitmap 4. It then either runs
  `PrepareInstanceForRendering` through `sub_09ffcc0`, or, when `g_1525ff0` is set, splits the
  list into six ranges (`floorf(count/6 * k)`) for `PrepareFgJob` jobs started through
  `SpawnerJob`. The static initializer registers the job name "PrepareFgJob".
* **clang 3.8.** MATCH 3, MATCH* 9, MISMATCH 16; most sizes are within a few percent.
  `AllocateInstance` and `FrameBegin` are larger because clang 3.8 unrolls their bitmap OR loops
  more than the original does.
* **Original quirk.** The `m_1980` force flag reaches the job path via `Unk_FgPrepareCtx`. It is
  cleared only by `sub_0ac3710`.

## lighting/post-lut.cpp (TU 1306, render-1)

All 37 functions are reconstructed. The TU holds two objects.

* **LUT table manager** (`g_1961b70`, `Unk_LutTableMgr`, called "LutTableManager" in its log
  messages). It loads colour-grading LUTs from `<data root>/lut0/<name>`.
  * Eight reference-counted entries of 0x60 bytes.
  * `RequestLoadLut` starts an async open. `Update` (`sub_0b212d0`, called from
    `PreProcessUpdate`) moves each entry through opening → reading → closing → loaded/failed.
    `ProcessClosing` builds the texture.
  * `RequestUnloadLut` queues an unload. `sub_0b22340` (`GameFramePreRenderUpdate`) drops the
    reference two frames later.
  * `ForceLoadLutSync` does the same work with blocking reads.
* **Name format.** `name.dds` or `name.png`, optionally followed by
  `,minX,maxX,minY,maxY,minZ,maxZ` (`sub_0b21780`; the default bounds are ±FLT_MAX). Raw LUTs
  are 32x32x32 RGBA8 (`kTotalLutSize` 0x20000).
* **Staging memory.** Each LUT is staged in a 0x20000-byte slot (`AllocateLutMemory` /
  `FreeLutMemory`): two loading-heap pages of four slots each. The slot is freed once the
  texture exists.
* **Swizzle.** With the game flag at game interface +0x2e9d, `sub_0b21d30` rewrites a raw LUT
  stored in 3D Morton order into linear order and rotates each texel right by 8 bits.
* **Post LUT state** (`Unk_PostLut`, owned by the post pipeline):
  * `sub_0b1f970` creates the identity LUT (`CreateDefaultLut`), a blend target with view and
    UAV, and a 16-byte constant buffer.
  * `sub_0b1ff40` picks this frame's LUT from the render settings (+0xb44 / +0xb48 ids,
    +0xb4c weight). Id 0 means the identity LUT.
  * `sub_0b1fd00` runs the blend compute pass (shader at render globals +0x2f8, 4x4x4 groups).
* **Original bugs kept:**
  * `sub_0b20310` tests the pending unload request at the entry index instead of the loop index.
  * `sub_0b1ff40` looks up LUT A's id after force-loading LUT B.
  * `sub_0b21780` upper-cases ".png" before checking that it was found.
* **Names added** (string-evidence, assert function names): `UpdateLutTextureHashTable`
  (0xb1fe10) and `CreateDefaultLut` (0xb1fbe0).
* **Shared header.** The new types and prototypes are appended to `unk/render.h`. It also gains
  declarations for ndgi `sub_0b3fe40` / `sub_0b41010` / `sub_0b418c0` and for texture-mgr-base
  `sub_0b01ff0`, `sub_0b020e0` and `CreateDdsTextureFromMemory`. All of these are unreconstructed.
* **Proposal.** `Unk_DcHashTable` is defined in `script-manager.cpp`. `sub_0b1fed0` reads its
  fields through a file-local view, `Plut_DcTableView`. Moving the struct into `unk/script.h`
  would let both files share it.
* **clang 3.8.** MATCH 6, MATCH* 10, MISMATCH 21. Most function sizes are within a few percent.
  `Update` and `ForceLoadLutSync` are smaller than the original because clang 3.8 does not inline
  the per-state helpers or the free-entry search.

## render-target-mgr.cpp (TU 1253, render-1)

39 of 46 functions reconstructed (`compiles`; default compiler MATCH 2, MATCH* 2; clang 3.8 MATCH 3,
MATCH* 10). Released: the compute passes `sub_0abe250`, `sub_0abe480`, `sub_0abe6f0` and `sub_0abe910`,
which build Gnm resource descriptors inline; the per-frame target creation `sub_0abf090` (1.5 KB) and
`sub_0abf690` (3.8 KB); and `sub_0ac0590`.

* **Manager** `g_17a1290` ('g_renderTargetMgr' in assert text), typed as `Unk_RenderTargetMgr` in
  `unk/render.h`. It holds 182 colour targets (0x58 bytes each, from +0), 26 depth targets (0x60 bytes,
  from +0x3e90) and 159 target sets (0x50 bytes, from +0x4850: a count, up to 8 colour-target pointers and
  one depth-target pointer). At +0x7a00..+0x7a38 are eight back-buffer surface arrays, allocated by
  `sub_0abe110` (three entries each, except +0x7a20, which has one default depth surface).
* **Per slice/mip arrays.** Every target keeps views, surfaces and UAVs indexed
  `(wholeArray ? 0 : slice * numMips) + mip`. A "whole array" target has one surface per mip that covers
  every slice. Each array records its allocation context: 0x34 for texture kind 5, otherwise 0x2e.
* **Binding.** `sub_0abd6e0` (BindRenderTarget), `sub_0abd920` (BindRenderTargetArray) and `sub_0abdad0`
  (BindRenderTargetWithRwBuffers) each format a profiling name that is never used, set the surfaces with
  `sub_0b2f840` / `sub_0b2fdf0`, and set a viewport the size of the depth target at that mip (or of the
  first colour target when there is no depth target).
* **Original behaviour kept:**
  * `CreateTexture` clears the view slot before it validates `bufferUsage`.
  * Shutdown (`sub_0abeed0`) releases only element 0 of the +0x7a00 and +0x7a08 arrays and frees them
  with scalar delete.
  * `sub_0abc8a0` calls `sub_0b3fa80` and ignores the result.
* **Shared-header change:** `sub_0abd6e0` was declared in both `unk/ndlib-fx.h` and `unk/render.h` as
  `(..., void* b, void* c, void* d)`. The machine code reads two 32-bit values and a byte (slice, mip,
  useDefaultDepth) [V 0xabd6f4, 0xabd71a]. Both declarations are corrected. The seven existing callers
  pass `NULL` / `0`, which still compiles and keeps their meaning (slice 0, mip 0, no default depth).
* **Proposal:** `Unk_RtTarget` / `Unk_RtTargetSet` in `unk/ndlib-fx.h` (o55-rnd-4) are partial views of
  `Unk_RtColorTarget` / `Unk_RtSet`. Merging them needs `render.h` and `ndlib-fx.h` to be includable
  together everywhere; that change is left to the owner.

## tu_1297.cpp (TU 1297, render-1)

All 5 functions: the `Unk_LoadedTexture` slot constructor (`sub_0b04330`), its release (`sub_0b04370`:
the view, the 2D texture and the volume texture) and `sub_0b04350`. That last one drops the reference
to a texture that has neither a uid nor a hash-table entry. Clang 3.8: MATCH* 3. The source path is
unknown (no path string); the TU sits between texture-mgr-base.cpp and texture-mgr.cpp.

## interface/texture-mgr-base.cpp (TU 1295, render-1)

33 of 34 functions reconstructed (`compiles`; default compiler MATCH 1; clang 3.8 MATCH 1, MATCH* 4, and
most other sizes within a few percent). Released: DumpCsvStats (0xb02560), which writes a CSV report
through the file system.

* **The manager** (g_1820740; the DDS error text calls it 'TextureMgr') is the file-local `Unk_TexMgr`.
  It is 0x1015b0 bytes and contains:
  * a spin lock, `m_accessLock` [N]. It uses the same idiom as `unk/memory.h`, and the `Unguarded...`
    functions assert that it is held;
  * a uid → slot `Unk_HashTable<uint32_t, uint32_t>` with 0x2000 nodes. Its `Insert` is emitted at
    0xb02d30 and marked through an explicit instantiation;
  * five 8192-bit sets: used slots, slots with a 2D texture, slots with a volume texture, and two more;
  * 0x2000 slots of `Unk_LoadedTexture` (0x68 bytes, in `unk/render.h`; `kMaxLoadedTextures` [N]);
  * two ring queues, one for texture release and one for Map2D release. Each entry stores the frame
    that queued it. The queue is drained only while `sub_09b2010(frame)` reports that frame finished;
  * a 16-entry sorted table, filled by Init with twelve constant 32-bit keys, all with value 1.
    FinalizeLoad copies a slot's value from this table into the slot's `m_38`. The strings behind the
    keys are UNRESOLVED.
* **Slot reference count:** `m_refCount` is a signed 31-bit field. Bit 31 of the same word says the
  uid is registered in the hash table. Dropping the last reference (`UnguardedUnlink`) removes the uid
  from the hash table and queues the slot. The slot is freed later, when the queue is drained.
* **DDS loading:** `CreateDdsTextureFromMemory` accepts DXT1 and DXT5 only. It builds a 2D texture
  (`CreateTextureMap2d`), or a volume texture (`sub_0b3fe40`) when the header has a depth, after
  `CreateSubResDescription` lays out each slice and mip. Slices are 128-byte aligned, and formats
  0x46–0x53 are treated as 4×4-block compressed.
* **Release-build details:** the debug-name helpers `sub_0b3aa30` / `sub_0b3aa40` return NULL / do
  nothing. As a result, `m_fileName` is always NULL, the by-name lookup (`sub_0b00650`) never finds
  anything, and DumpStats is left with only its loops and asserts.
* **Original behaviour kept:**
  * `sub_0b00920` does not free anything when the file read fails.
  * The fallback search in FindTextureById has an empty body.
  * The shutdown (`sub_0b014f0`) leaves the slots' uids and both release queues as they are.
* **Names added (string-evidence, the asserts' function names):** `UnguardedTryAddReference`,
  `UnguardedUnlink`, `QueueTextureRelease`, `UnguardedQueueMap2DRelease`.
* **Shared-header changes (`unk/render.h`, render-1's own post-lut section):**
  * `sub_0b01ff0`'s sixth parameter is the width output (`uint32_t*`), not an allocation context.
  * `CreateDdsTextureFromMemory`'s parameters now have their roles (format, width and height outputs,
    2D and volume texture outputs, srgb).
  * `Unk_TexMgrResult` is now a typedef of `Unk_LoadedTexture`.
  * `post-lut.cpp` keeps the original's quirk of passing its allocator context's stack slot as the
    width output [V 0xb21074].
* **Proposal:** `texture-map.cpp` (another agent's file) declares `sub_0b01ff0` with its own `extern`
  and different parameter types. It should use the `unk/render.h` declaration instead.

## ingame-shaders.cpp (TU 1233, render-1)

25 of 26 functions reconstructed (`compiles`). Default compiler: MATCH 1. Clang 3.8: MATCH 2, MATCH* 3; most
other functions are within 10% of the original size. Released: `sub_0a985e0` (2.7 KB), which reads
`%s/shaders/src/files.json` through json-dom.cpp to fill the library and sets `g_178c810`.

* **The shader library** `g_178c798` (0x78 bytes; the layout `Igs_ShaderLib` is file-local) has four groups:
  vertex (+0x10), pixel (+0x30), geometry (+0x48) and compute (+0x60). Each group has a count, an array of
  0x30-byte entries (name at +0x10, name id at +0x18) and a table of 8-byte shader slots. The vertex group
  has one more table, at +0x28, for the vertex-shader signatures. The group names come from the assert
  functions `Get{Vs,Ps,Gs,Cs}ShaderByName[Id]`.
* **Loading:** each group has a batch loader. It submits one `LoadShaderBinary` job per entry with
  priority 3 and affinity 0x3f, and waits on a job counter.
  * The job builds `<root>/shaders/bytecode/<name><suffix>`. The suffix is `.vxo`, `.pxo`, `.cxo` or
    `.gxo` for job types 0 to 3 (a table at 0x14ef090).
  * The root is a path in the game interface object, at +0x1dd8 or +0x21d8.
  * The job reads the file. If that fails it may retry under the second root. It then asserts on the
    result ("Could not load shader '%s' bytecode at %s!", reported under the inlined function name
    `LoadFile`).
  * Under a lock shared by the batch, it releases the old shader and creates the new one through ndgi
    (memory type 0xf).
* **Look-ups:** by name (an inline string compare) or by name id; both return the slot or NULL.
  * Original behaviour kept: the by-id asserts format "No .. shader with name '%s'" with "" instead of
    the id.
  * Three more look-ups (`sub_0a9a730/780/7d0`) match a key made from two dwords of the shader object.
    What those dwords hold is UNRESOLVED.
* **Shutdown:** `sub_0a9a830` releases every slot and frees the tables, but keeps the entry arrays.
* **Shared-header change (`unk/render.h`, appended):** declarations for this TU and for 10 ndgi shader
  create and release calls. The return values of those ndgi calls are unused here, so they are declared
  `void` (INFERRED).

## clang 3.8.1 verification (render-1)

With stock clang 3.8.1 installed (`C:\LLVM-3.8.1`), today's files were diffed function by function.
These real differences were fixed:
* condition order and `switch` forms (render-options mode tests, the ndgi constant-buffer type
  test, json-dom `sub_0b5a790`);
* signed loop counters (material-table);
* the list head `g_1820708` is file-static (rip-relative stores);
* `Unk_RenderOptions::field_7b3` is a `bool`;
* the generic ndgi sampler / constant-buffer setters are separate loops with the increments in
  the other order;
* post-shape draws read the buffer pointers before the first call.

MISMATCH counts went down:

| File | Before | After |
|---|---|---|
| ndgi-orbis-device-context | 12 | 6 |
| material-table | 10 | 3 |
| render-options | 7 | 5 |
| cached-device-context | 13 | 12 |
| json-dom | 7 | 6 |

The remaining MISMATCHes are register allocation or scheduling of independent loads, which are
not worth chasing.

Pitfall: clang 3.8 rejects a variable-length array of a non-POD type (`Unk_Vec4`). Use a POD
element type (`__m128`) or `alloca`.

### Shared-header changes (this round)

* `unk/render.h`: json-dom, file-load (TU 1433), probe-cache, TGA/texture-creation and
  render-options sections; `sub_0aebc70` now takes `const Unk_RenderOptions*` (screen-shot.cpp
  updated).
* `unk/ndlib-util.h`: `sub_0bfdd60` (string-cache.cpp) declared.
* `compat/math.h`: `tanf`.
* `unk/render.h`: exr-image and cached-device-context sections; `Unk_RenderOptions::field_7b3`.
  The TGA reader's header struct is `Unk_TgaReadHeader` (screen-shot-tga.cpp keeps its own
  file-local `Unk_TgaHeader`).
* `unk/render.h`: material-table section (texture collections, master table, list node).
* `unk/gnmx.h` (new, owner render-1): Gnmx interface used by ndgi.
* `unk/render.h`: `Unk_NdgiDeviceContext` (shared view of the device context; cached-device-context.cpp
  now uses it instead of its file-local overlay) and the TU 1312 section.
* `unk/render.h`: post-shape section (`Unk_PostShapes`, `Unk_PostTechnique`, TU 1314 / 1261 / 1351
  callees, three TU 1312 draw functions, and `g_1a75f30` / `sub_0b436b0` / `sub_0b437d0` declared as
  in `unk/ndlib-fx.h`); `extern g_1820708` removed (now file-static in material-table.cpp, no other
  user); `Unk_RenderOptions::field_7b3` is `bool`.
* `unk/render.h`: light-rendering section. It repeats the ndlib-fx.h prototypes of `sub_0abd6e0`,
  `sub_0b90ea0` and `g_1a79368`, and declares `sub_0a869f0` (render-mgr) and `sub_0aa82a0`
  (render-camera record lookup).
* `unk/render.h`: hud-draw-queue section (`HudDrawQueue`, `Unk_HudDrawList`, `Draw` prototype). It
  includes `unk/memory.h` for the `HeapArena` member. `g_181db90` changed from `uint8_t[]` to
  `HudDrawQueue`, and `sub_0af9d60` now takes `HudDrawQueue*`. Both are used only by render-1 files.
* `unk/render.h`: hud-quad section (vertex, quad, rect, textures, quad state, draw-queue items, nd-hud
  texture references, `Unk_HudVec2` — the same shape as camera.h's `Unk_Vec2f`, kept separate so
  render.h does not include camera.h).
* `unk/ndlib-fx.h`: `sub_0b4b840` corrected to `(ctx, blend state, const float* factor,
  const void* p4, uint8_t mask)` from the machine code; the callers (wetmask.cpp, movie-rendering.cpp)
  pass 0 / 0 / 0xff and compile unchanged.

### Proposals

* data-loading.cpp (`sub_0afdd40`, `sub_0afdd50`, `LoginMaterialTable`) and tu_1390.cpp
  (`sub_0afe0f0`) declare material-table functions locally; `sub_0afdd40`, `sub_0afdd50` and
  `sub_0afe0f0` are now in `unk/render.h` with the same types (LoginMaterialTable is not
  reconstructed yet).
* movie-rendering.cpp declares `SetPsConstantBuffers`, `sub_0b4b920`, `sub_0b4b980` and
  `sub_0b4b840` with local `extern`-style lines; they are now in `unk/render.h` (the last with the
  corrected signature) and could be removed there by that file's owner.
* `Unk_Buffer` / `Unk_GpuFormat` are declared only inside buffers.cpp; ngen/vertex-stream.cpp
  (TU 1322) needs them. Moving them to `unk/render.h` (owner of buffers.cpp to decide) would unblock
  it; `Unk_TextureFormat` in render.h is the same 4-byte format object.

## ndgi/ndgi-orbis.cpp (TU 1311, render-1, batch 1: 56 of 201 functions)

`src/shared/ndlib/render/ndgi/ndgi-orbis.cpp` covers 0xb27270 - 0xb2b040.

* **Format table** `g_1972250[0x67]` (16-byte entries: Gnm DataFormat, a flag byte, bits per element,
  name). It is filled by the static initialiser 0xb27450; entries 0x43..0x45 stay "Invalid". The "Special"
  entry gets its word from Gnm's format packer `sub_0ddf180(2, 0, 0, 0, 0, 4)`. The accessors are
  GetFormat, GetBitSize, GetFormatBitSize (kept as `sub_0b28580`) and GetFormatString, all asserting
  `format < kNumFormats`.
* **Translation tables** at 0x1177210..0x11773b0 convert blend multipliers and functions, compare
  functions and address modes. `sub_0b283e0` splits a 17-value filter code into three selections plus a
  compare flag.
* **State objects** come from the TU 1313 pool `g_1961d20`. The blend, depth-stencil and rasterizer
  creators are built on the Gnm control-word setters in TU 1843 (declared in `unk/gnmx.h`). The input
  layout is a copy of 0x28-byte elements (allocation context 0x2e). Each state type has its matching
  release function.
* **Shaders:** the vertex and pixel shader release functions free the code at `(+0x0c << 40) | (+0x08 << 8)`
  of the Gnm header. Small header queries read the usage table.
* **IsGpuDebuggerPrxLoaded** walks `sceKernelGetModuleList` and `sceKernelGetModuleInfo` and looks for
  "libSceGpuDebugger" in the module names.
* **Released, not reconstructed:** 0xb28810, 0xb28a30, 0xb28dd0, 0xb28f30, 0xb29070, 0xb29420, 0xb29690,
  ProcessGpuEvent, AllocJobSignalEntry, the sampler creator 0xb29e50 (decoded but not written), 0xb2a760
  and patchShaderEnableInterpolationAtSample.
* **Open questions:**
  * The roles of most Gnm setter arguments.
  * The sizes of the two unchecked tables.
  * The layouts of the objects initialised by 0xb28d40, 0xb28d60 and 0xb29030.

### ndgi-orbis.cpp batch 2 (123 more functions, 179 of 202 in all)

0xb2b040 - 0xb2ded0, by render-1.

* **Shaders:** geometry shaders (two linked Gnm headers) and compute shaders (header, code and the
  last 0x6b characters of the name, with the `kComputeScratchNum1KByteChunksPerWave` = 13 check).
  Each has create, release and header-query functions.
* **Device context:**
  * Init (0xb2b790).
  * Begin / End, which attach and return the two shared command buffers from TU 1313 (the inline
    `GetCommandBuffer` of `ndgi.h`).
  * Close (0xb2bba0).
  * `CommandContextFullCallback`.
  * `Unk_NdgiDeviceContext` in `render.h` gained the members these functions touch.
* **Compute contexts** (0x1b38 bytes, file-local view):
  * Create and destroy, and reset with time stamps.
  * `SetCsShader`, which lays out the extended user data from the usage table.
  * The three descriptor setters, `SetCsSrt`, dispatch with a completion label, waits and label
    writes.
  * Depth-target copy and fill.
  * Completion wait with the elapsed time in seconds (100 MHz clock).
* **Compute queues** (0xa0 bytes): create, `Map`, unmap, release and `Submit` (spin lock around the
  Gnmx submit).
* **Other:** pool side table (g_1973990), timer-pair queries, and the lone-`ret` debug-name hooks.
* **Original bugs kept:**
  * 0xb2b790 clears the second command buffer with the first buffer's size.
  * 0xb2d450 writes through the queue pointer after deleting it.
* **Names (string-evidence):** CommandContextFullCallback, ComputeContextBufferFullCallback,
  SetCsSrt.
* **Released:** 0xb2c6d0, 0xb2cfa0, 0xb2d600, 0xb2ded0, and six jump thunks with unknown argument
  counts. 0xb2dee0 was never claimed.

### ndgi-orbis.cpp batch 4 (the last 23 functions, 202 of 202)

All of them are recorded reconstructed / compiles. The functions:

* the marker push, pop and set (0xb2c630 / 640 / 650) and the thunks 0xb2d1e0, 0xb2de00, 0xb2de10 and 0xb2ded0;
* the end-of-pipe callback slots (Add 0xb28dd0, run 0xb28f30);
* Flip (0xb28810) and the pending-submission flush (0xb28a30);
* the command-buffer pair allocator (0xb2d600) and Close (0xb2cfa0);
* the GPU event subsystem: queue set-up 0xb29070, the handler thread 0xb29420, ProcessGpuEvent, the teardown 0xb29690 and AllocJobSignalEntry;
* the sampler builder (0xb29e50; jump table 0x1176430 decoded);
* the vertex and pixel shader creators (0xb2a760, 0xb2ab40);
* the compute copy (0xb2c6d0);
* the static initialiser (0xb2dee0).

* **Layouts found:**
  * The event-thread argument has the queue kind at +0x08 (0x40 = frame events) [V 0xb2996e].
  * The side table g_1973990 has 0x20001 slots (0x40002 bytes set to 0xff) [V 0xb2e4b1].
  * g_1973690 (0x300 bytes) and g_19734e0 (0x1b0) are built by the constructors 0xb29030 and 0xb28d40, which are inlined into the initialiser.
* **Names (string-evidence):**
  * ProcessGpuEvent.
  * The database name patchShaderEnableInterpolationAtSample belongs to code inlined into the pixel-shader Create at 0xb2ab40 (its own assert names `Create`, line 0x9c9). That inlined patch runs on every pixel shader.
* **Original bugs and quirks kept:**
  * 0xb29070 formats each queue's name, then creates every queue as "GPU NdJob Sync Queue".
  * 0xb2c6d0 allocates a label before each pass that is never used.
* **Totals:** MATCH 61, MATCH* 24, MISMATCH 117.

## background.cpp (TU 1234, render-10)

All 45 functions (0xa9a9e0 - 0xa9cdc5) in `src/shared/ndlib/render/background.cpp`. They compile.
With clang 3.8.1: 6 MATCH, 18 MATCH*, 21 MISMATCH (scheduling and register differences). The
recorded default build gives 4 MATCH, 4 MATCH*, 37 MISMATCH.

* **Unk_Background** (0x160 bytes, `unk/render.h`). Layout:
  * transform rows at +0x00 and their previous copy at +0x40, with a "changed" byte at +0x80;
  * game-frame locator at +0x90 / +0xa0 and render-frame locator at +0xb0 / +0xc0;
  * light table +0xd8, cubemap set +0xe0, `m_pBgGeometry` +0xf0, vis info +0xf8;
  * manager slot +0x118 (initialised to 0xfacebeef);
  * flag words at +0x11c (game frame) and +0x120 (render frame), a 16-bit bitfield copied as a
    dword.
  * `Unk_VisBackground` (vis-probe.cpp) is a view of the same object.
* **Background manager.** `g_179fe00` is declared in ndlib-fx.h as a byte array; its layout is
  `Unk_BackgroundMgr`:
  * 48 published backgrounds at +0x000, count at +0x180, reader/writer word at +0x190;
  * 48 queued add/remove records (0x18 bytes each) at +0x1a0, their count at +0x620, spin lock
    at +0x630;
  * a light object at +0x650, addressed from the global itself.
  * Add and Remove only queue under the spin lock. `UpdateBackgroundsForRendering` applies the
    queue under both locks, registers or unregisters lights (TU 1190), compacts the list and
    copies each background's game frame to the render frame.
* **SetupVisibility** sets m_b9/m_b10. With `g_1526120` +0x71/+0x75 the result is frozen
  (m_b11..m_b13). **UpdateTransform** builds the rows from the render-frame quaternion, or a Y
  rotation via `_FSin` when m_b6 is set.
* **BgGeometryPrimitiveProxy.** The class name comes from the constructor's function string.
  The object is 0x10 bytes with vtable 0x14ef0b0 (16 slots): mesh-instance count, flag, sub-mesh
  count and name, AABB / transformed box / bounding sphere per instance and per sub-mesh, a
  segment test, a point test and a debug hook. The inline asserts of geo-group.h and mesh.h
  appear in these slots.
* **Name added:** AddDrawables (0xa9c7f0), from its own assert function string (string-evidence).
* **Unresolved:**
  * The real types of Unk_NgenMesh +0x10 / +0xc8 / +0x150 / +0x158 and Unk_VisRegion +0x30 / +0x38
    (accessed by offset).
  * The return type of slot +0x68.
  * The arguments of sub_0a60830 and sub_0ae1c10 as used by DebugDrawVisCell.
  * DebugDrawVisCell's record walk has an empty body in the image.
* **Proposals for other owners:**
  * level.cpp declares `RemoveBackground(void* pMgr)` with one argument; the function takes
    (manager, background).
  * render.h's `Unk_CubemapSet::m_6008` holds a float (1.0f), and the object is 0x60b0 bytes
    (+0x60a8 is not declared).

## render-camera.cpp (TU 1240, render-11: 38 of 41 functions)

**Unk_RenderCamera** (0x290 bytes, `unk/render.h`): matrices at +0x000 (camera to world: right, up,
forward, position rows), +0x040 (world to camera), +0x080 (projection), +0x0c0 (world to clip), all
built by the update `sub_0aa8850`; the inputs right / up / forward / position at +0x200..+0x230,
aspect +0x240 (height / width by default), +0x244 = 1 / tan(fov / 2) (orthographic: 1 / half width),
near / far +0x248 / +0x24c, a plane offset +0x254 that every plane builder adds to w, orthographic
flag +0x270, and a sub-rectangle +0x278..+0x284 (-1, -1, 1, 1 by default) giving up to four extra
planes (`sub_0aa9a10`, enabled by +0x274). The constructor (inlined in the static initialiser
0xaadf70) sets +0x250 FLT_MAX, +0x260 (1, 1, 0, 0), +0x275 = 1 and the rectangle. Globals:
`g_179daa0[2]` (current), `g_179dfc0[2]` (previous frame; `sub_0aa8300` shifts), `g_179e560`.

Reconstructed: accessors, plane builders (far / near / side planes for ortho and perspective with an
optional cull direction / extra planes), frustum corners, sphere / segment / point / distance tests
against side + near planes, `SetupCamera` and the explicit-up variant, projection to pixels and to
the 1280x720 virtual screen, screen-to-ray, `Unk_RenderCamera::IsValid` (NaN checks), cube-face and
sphere-framing cameras, the default camera `sub_0aad5b0`.

Not reconstructed (released): the update `sub_0aa8850` (3980 bytes: inlined render-camera.h
`CreatePerspectiveProjectionZoom[InfiniteFar]` with asserts, jitter from +0x260, g_181a770 /
g_179f820 settings, camera-relative matrices at +0x180..+0x1b0), `sub_0aab570` (2965 bytes) and
`sub_0aac1a0` (4149 bytes, uses g_179e560 and g_1526120).

Shared-header changes: `Unk_RenderCamera` gained the fields +0x200, +0x210, +0x240, +0x244, +0x250,
+0x254, +0x260, +0x271..+0x276, +0x278..+0x284, tail padding to 0x290 (was 0x276 bytes), a
constructor and `IsValid()`; `pad_100` shrank from 0x120 to 0x100 bytes. No by-value user existed.
Open: gamelib files (nd-script-funcs.cpp, nd-game-object.cpp, nd-interactable.cpp) declare
`sub_0aaa8a0`, `sub_0aad820`, `sub_0aa82e0` locally with `void*` / `int` parameters; their mangled
names differ from the definitions here (proposal: switch them to the `unk/render.h` declarations).
camera-final.cpp still has its own local `Unk_RenderCamera` (same size, same offsets).

## draw-control.cpp (TU 1266, render-7)

63 of 68 functions. The draw control of a game object (NdGameObject +0x148) is `IDrawControl`. The name
comes from the message 'IDrawControl::GetActiveLodList(): Ran out of room…'. Its layout is in
`unk/render.h`:
* meshes of 0x210 bytes, each with 16 LODs of 0x20 bytes (instance, freed instance, geometry, mesh id);
* `m_availableLods` (+0x205) and per-view bits (+0x206);
* the control's own view bits (+0x24) and inherited view bits (+0x25);
* flags (+0x28): bit 0 = disabled from the main view, bit 1 = hidden;
* `m_pAmbientOccluders` (+0x30);
* up to 8 attached mesh ambient-occluder infos (+0x38, count `m_numAmbientOccluderInfosAttached` at +0x78).

**Visibility.** An instance's view bits (`sub_0afb770(inst)->+0xc0`) are the AND of three masks: the
mesh's bits, the control's bits and the inherited bits. Disabling the main view sets instance flag 0x40.
Hiding the whole control also turns listen-mode visibility off.

**LOD choice (`GetActiveLodList`).** The function measures the squared distance to the bounding-sphere
centre. The LOD 0 geometry's +0x38 is the disappear distance; the +0x38 of a higher LOD's geometry is
the distance where that LOD starts. The LOD distance is multiplied by `g_1526068 * g_152606c *
g_1526070` and `g_180cb94` is added to it. Debug overrides:
* `g_180cb90` adds an offset to the LOD index;
* `g_1526060` forces a LOD;
* `g_181a770[0x74b]` forces the last LOD;
* `g_1526074` selects which mesh keeps instance flag 0 clear.

**Unload and relink.** `NotifyMeshUnloaded` keeps the instance of each LOD whose geometry is unloaded
as its "freed instance". `Relink` later re-creates those instances.

Original bugs kept:
* `RemoveMesh` skips the mesh it swaps into the removed slot.
* `sub_0ad0450` passes the id of the last mesh it visited to `sub_07eacc0` (UNRESOLVED).

**Byte matching.** With clang 3.8.1: 10 MATCH, 13 MATCH*. **Not reconstructed:** `AddMesh` 0xacda60
(2.9 KB) and its wrapper 0xacda50 (whose argument list depends on AddMesh); `AttachMeshAmbientOccluders`
0xad1360; 0xad1a40; 0xad1d30.

**Proposals for other areas.**
* `Unk_GoAmbientOccluders` should move from nd-game-object.cpp into a header. draw-control.cpp reads
  its fields +0x00/+0x08/+0x0c/+0x20 through raw-offset accessors.
* nd-game-object.cpp declares `sub_0acf0d0` locally with placeholder `U64` arguments. Its real
  prototype is `GetActiveLodList(void*, int32_t view, const Unk_Vec4* pos, Unk_FgInstance** out,
  uint32_t max)`.
* nd-game-object.cpp and other files have local externs for draw-control functions. They should use
  `unk/render.h`.

## ngen/mesh.cpp (TU 1330, render-3, part 1: 38 of 146 functions)

Done: 0xb6d3f0..0xb6fe20, except 0xb6d9f0, 0xb6fb20 and 0xb6fe30. The mesh deformers:

* **Sub-meshes.** A mesh object (`Unk_NgenMesh`) holds `m_150` sub-meshes of 0x390 bytes at
  `m_158` (constructor 0xb72920). Each sub-mesh can own five GPU deformers: blend shapes (+0x260),
  shape stream (+0x268), skinning (+0x270), recompute normals (+0x278) and wind (+0x280). Each
  deformer has its own setup, discard, dispatch and release functions.
* **Dispatch.** A dispatch allocates its constants and resource descriptors per frame (memory
  contexts 0x32 and 0x33). It sets them with `SetCsSrt` and dispatches. It optionally waits on a
  label first ("Wait: Blend/Skin/MeshNormal/Wind") and signals a done label. The done label is
  asserted for 'Skin' and 'Deform'.
* **Statistics.** Every dispatch adds itself to `g_1a75768` (`Unk_MeshDeformStats`).
  `sub_0b6ea40` prints the totals when `g_1a75a13` is set and then clears them.
* **Shape stream.** A debug feature. It reads per-frame vertex positions from
  `%s/data/shapeStream/test.shapeStream.bin`. The file starts with two words: the frame count and
  the vertices per frame. Each frame's 12-byte positions are read straight into the GPU buffer
  when the clock frame changes.
* **Types.** The sub-mesh and deformer types are file-local views in mesh.cpp.
* **Original quirks, kept.**
  * The skinning setup looks up semantic 7 and ignores the result.
  * Skinning attribute slots are fixed (position, normal, tangent), but the view array is
    packed. If a normal is missing, the shader's slot i and view i disagree.
  * Positions in `sub_0b6d790` get w = y.
  * `sub_0b6e2d0` tests byte +0x53 and ignores the result.
* **Unread argument.** The 1x1x1 dispatch calls also pass "" in r9, which the callees do not read.
  This is UNRESOLVED and not reproduced.
* **Byte matches.** With clang 3.8.1: 7 MATCH, 12 MATCH*, 19 MISMATCH. With the default
  compiler: 6 MATCH, 5 MATCH*, 27 MISMATCH.
* **Not reconstructed (released).**
  * 0xb6d9f0: the skinning model build, which also loads the shaders into `g_1a757a0` and
    `g_1a75a08`.
  * 0xb6fb20: the wind dispatch. It reads many wind parameters from `g_177f750` +0x28, a type
    with no layout yet.
  * 0xb6fe30: the 0x270-byte source mesh init.
  * Everything from 0xb6ff30 on.

### Shared-header changes

* `unk/render.h`:
  * New section "ngen/mesh.cpp (TU 1330, render-3)" with `Unk_MeshDeformStats`,
    `Unk_GeoMeshSkinRef`, the mesh.cpp globals and entry points used elsewhere, and these
    callees: ndgi-orbis-device `sub_0b43b10`, `sub_0b43b60`, `sub_0b43850`, `sub_0b43870`;
    ndgi-orbis `sub_0b2c650`; vertex-stream `sub_0b56ae0`, `sub_0b56d20`; and `g_1a39248`.
  * `Unk_NgenMeshPrimary::m_e0` and `Unk_NgenMesh::m_150` / `m_158` replace padding.
  * `Unk_GeoDescMesh` gains `m_1c`, `m_24`, `m_30`, `m_60` and `m_80` (padding split; the size
    is still 0x88).
* `unk/startup.h`: `Unk_1524a70::field_30` (`Unk_Prefetcher*`) replaces part of `pad_30`.
* **Proposal.** music.cpp, level-def.cpp, level.cpp and movie-player-shared.cpp read +0x30 by hand
  and could use `field_30`. `Unk_GeoMeshSrcRec` (geo-group) is the same record as
  `Unk_GeoDescMesh`.

### Part 2 (render-3): 83 more functions, 121 of 146 in total

Done from 0xb70320 to the end of the TU, except the functions listed under "Not reconstructed".

* **Sub-mesh layout.** The constructor 0xb72920 and the release 0xb741c0 give the full 0x390
  layout (file-local `Unk_NgenSubMesh`):
  * +0x20 vertex streams; +0x38 material; +0x40 32 pass pointers (`Unk_NgenMatParam`).
  * +0x140 16 attribute V#s, built from the 4-byte slots at +0x290 (stream, offset, -, format).
  * +0x240 flags; +0x2d0 / +0x2e0 / +0x2f0 buffers; +0x300 / +0x310 bounding box.
  * +0x320 source record; +0x340 `Unk_CBufferPool` (scope 5).
  * +0x258 morph targets (`Unk_NgenMorph`, 0x50 bytes; 'Wrinkles' in the statistics).
* **Mesh object.** These `Unk_NgenMesh` fields are now typed:
  * +0x10 local rows and +0x50 world rows (0xb77c40 multiplies them).
  * +0x90 / +0xa0 bounding box; +0xb0 flags.
  * +0xd8 arrays (+0x08 morph weights); +0xe8 bone buffers ('bone-buffer', 'prev-bone-buffer',
    'prev-delta-buffer'); +0xf0 / +0xf8.
  * The +0x160 pool gets six "dirty" keys (0xb77b60..0xb77c20). 0xb77c40 / 0xb77d30 use key
    0x2b444d15.
* **Deferred commands.** Four single-slot vtables (0x14f1ec8 / ee0 / ef8 / f10) run the blend,
  skin, recompute-normals and wind dispatches with the stored arguments.
* **Destructor and initialiser.**
  * The mesh destructor (0xb7a610..0xb7a640) is empty in the original.
  * The static initialiser 0xb7a770 clears `g_1a75928` and the profiling counters
    `g_1a75a20..g_1a75a50` (`Unk_CBufferCounter`, now defined in mesh.cpp).
* **Stubs.** RecomputeNormalsUpdate / WindUpdate (owned by lead, not redefined) appear inlined in
  0xb780c0 / 0xb78150: one `assert(false)` per sub-mesh.
* **Byte matches (whole file, 121 functions).** With clang 3.8.1: 26 MATCH, 44 MATCH*,
  51 MISMATCH. With the default compiler: 15 MATCH, 16 MATCH*, 90 MISMATCH.
* **Not reconstructed (released).**
  * Too large to do faithfully: 0xb6d9f0, 0xb6fe30, 0xb704d0, 0xb71a20, 0xb720a0, 0xb72ab0,
    0xb74860, 0xb75b90, 0xb76570, 0xb78460, 0xb78e50, 0xb79a20.
  * 0xb6fb20: the wind dispatch. Only its prototype is declared, as INFERRED from the command
    0xb7a750.
  * 0xb752a0 / 0xb753d0 / 0xb757d0: the draw path. It needs the debug-visualisation jump table
    and `g_1a75928`.
  * 0xb776c0 with 0xb77080 / 0xb771e0 / 0xb77410 / 0xb77570: these build the deferred commands
    through the inlined `corelib/containers/page-table.h` Allocate.
  * 0xb782e0: debug sphere drawing.
  * 0xb79830: the secondary-base thunk of 0xb78e50.
* **Open questions (UNRESOLVED).**
  * The rdi of 0xb70320 is never read.
  * Several material and pool keys are not decoded: 0x6817d2c0, 0xf2064703 and the six pool keys.
  * The base destructors are declared out of line, so this build's destructor calls them.
  * particle-draw-reg.cpp declares 0xb77e70 locally with other types.

#### Part 2 shared-header changes

* `unk/render.h`, render-3 section: prototypes for vertex-stream `sub_0b56630` / `sub_0b56b70`,
  material `sub_0b6b250` / `UnregisterConstantBuffers` / `sub_0b6c0e0` (not reconstructed),
  ndgi-orbis-device `sub_0b438f0` / `sub_0b43900`, and `g_1a75a12`.
* `Unk_NgenMeshPrimary`: padding split into `m_10[4]`, `m_50[4]`, `m_90`, `m_a0`, `m_b0`, `m_d8`,
  `m_f0` and `m_f8`; the size is unchanged.
* `Unk_NgenMeshE8`: the full 0x60-byte bone-buffer layout (`m_50` is kept).
* **Proposal.** `Unk_NgenMesh::m_160` / `m_1a0` (`Unk_ConstBuffer40`, constructor 0xb62020) are
  `Unk_CBufferPool`s; mesh.cpp casts them.

## interface/texture-mgr.cpp (TU 1298, render-9)

47 of 50 functions reconstructed (`compiles`). Default compiler: MATCH 6, MATCH* 2. Clang 3.8.1: MATCH 10,
MATCH* 9. Released: the three update variants `sub_0b07090` (Update0, 2.5 KB), `sub_0b07a90` ('Update1',
2.9 KB) and `Update2` (0xb08610, 5 KB).

* **The manager.** This TU defines g_1820740 (0x116070 bytes [I]) and constructs it in its static
  initialiser (`sub_0b0adb0`). The shared view is `Unk_TextureMgr` in `unk/render.h`. The base part has the
  same offsets as texture-mgr-base.cpp's file-local `Unk_TexMgr`.
* **VRAM loading.**
  * package-mgr.cpp queues 0x30-byte commands into a ring of 32 at +0x1015d0, guarded by the base lock
    at +0x20: `sub_0b04980` begins a VRAM part, `sub_0b04a90` adds one page.
  * `sub_0b067e0` runs the commands. It stops after 5 MiB of pages, when the queue is empty, or when a
    command returns false.
  * A page command (`RunProcessVramPageCmd`, with `ProcessVramChunk2` inlined) walks the package's item
    table. `loadState` (.bss 0x19367b0) records how far it got.
  * `Unk_TextureMgr::ConsumeData` copies the bytes into the texture's memory. On the item's first chunk
    it allocates that memory and adds the texture.
  * When an item is complete, `TextureMgrItemEndJob` is kicked. Finished pages go to a second ring
    (0x19367d0), which `sub_0b048a0` hands back.
* **Texture creation (ItemEndJob).**
  * Streamed textures get the base texture in `m_volume` (+0x08); the high mip is streamed into
    `m_texture` (+0x00) later.
  * `CreateTextureWithSizeLimit` keeps up to 6 mips. It keeps all of them when the debug flag
    g_181a770 +0x758 is set or at least 128 MiB of texture memory is free. When both sides are larger
    than the size limit, it drops more top mips.
  * Texture descriptors are packed as in texture-mgr-base.cpp, and the format conversion is inlined
    (out-of-line copy: `sub_0b04590`).
* **Frame updates.**
  * `sub_0b06a90` rebuilds the slot order: slots used in the last two frames first, then the previous
    recent set, then the rest.
  * `sub_0b06970` marks high mips to drop (+0xc98).
  * `sub_0b0a120` (RenderFrameJob) swaps the views and queues the dropped high mips for Map2D release.
  * `sub_0b099d0` refreshes the dictionary indices and keeps two millisecond statistics (+0x116030,
    +0x116048).
* **Names added (string-evidence, the asserts' function names):** `RunProcessVramPageCmd`,
  `Unk_TextureMgr::ConsumeData`, `Unk_TextureMgr::Unload`. ConsumeData and Unload are qualified because
  those short names already exist elsewhere.
* **Shared-header changes:**
  * `unk/render.h`: new TU 1298 section (`Unk_TextureMgr`, `Unk_TexMgrTimeStat`, this TU's prototypes,
    and the ndgi / animated-texture-streamer callees).
  * `Unk_LoadedTexture` gains `m_50` (uint64 at +0x50, split from the padding).
  * `Unk_NdgiTexDesc` gains `m_format` (uint16 at +0x06, split from the padding).
  * `sub_0b3df60` now returns `uint64_t`: the caller at 0xb09f05 uses rax without zero-extending it.
  * `unk/ndlib-io.h`: `sub_0b07070`'s second parameter is `const Unk_StreamingState*`, not `int32_t`.
    rsi is passed unchanged to the update variants, which use it as a pointer.
* **Open questions:**
  * At 0xb05f75, r9 (the sixth argument of `sub_0b3fae0`) is not set. The code passes NULL.
  * The format conversion compares with 0x500aae4 but does not use the result.
  * texture-streamer.cpp reads `m_lastFrame` (+0x109c14) without scaling the index, but `sub_0b06470` /
    `sub_0b06a90` scale it by 4. One of the two readings is probably wrong.
  * `s_1936998` (read by `sub_0b0a8e0`) is never set in this TU.
* **Proposals:**
  * level-mgr.cpp and level.cpp declare `sub_0b06470` / `sub_0b07070` locally (level-mgr.cpp with the
    old `int32_t` parameter). data-loading.cpp does the same for `sub_0b06490`. They should use the
    `unk/render.h` / `unk/ndlib-io.h` declarations.
  * texture-mgr-base.cpp's `Unk_TexMgr` and texture-streamer.cpp's byte offsets could move to
    `Unk_TextureMgr`.

## gui/nd-hud.cpp (TU 1289, render-8)

49 of 58 functions (0xaf39f0..0xaf7d41) in `src/shared/ndlib/render/gui/nd-hud.cpp`. Declarations are in
the `gui/nd-hud.cpp (TU 1289, render-8)` section at the end of `unk/render.h`.

* **HUD base class** `Unk_NdHud` (vt_14f06e0, 17 slots, +0x38 / +0x40 pure). It has two element lists:
  23 fixed slots at +0x48 (count +0x40) and 128 optional, NULL-able slots at +0x108 (count +0x104).
  Its update virtuals forward to the visible and active elements: the element id is -1 or in the mask
  m_08, and element slot +0x40 is true.
  * The per-frame mask (slot +0x58) is masked by m_18 / m_1c, cleared when `g_1520720` slot +0x38 is
    set, and restored from m_0c while the clocks are stopped.
  * ReadConfigFile, SetDisplayWindowAspect (two overloads) and SetBlankWindowAspect are named from
    their own assert text.
  * The window-aspect setters only act in render modes 2/3 (and 4). They assert "TODO - Defer this
    via the HudDrawQueue", then call the empty TU 1241 setters on render-manager screen +0x20.
* **Element base** `Unk_NdHudElement` (vt_14f0778): id, state words +0x0c..+0x18. Slot +0x40 is
  0xaf46e0.
* **Text boxes** (`Unk_NdHudTextBox`, 0x30 bytes) are drawn through `Unk_HudTextParams`.
  * 0xaf48c0 measures (flag 4), aligns, clips and optionally scrolls with fades (field_120 clock).
  * 0xaf4df0 measures only. 0xaf5f40 queues the text on the HUD draw queue.
  * 0xaf6200 / 0xaf6470 draw scaled text.
  * 0xaf5c70 / 0xaf5d60 / 0xaf5e50 format first, then call the draw function with "%s".
  * Colours are packed RGBA (red in the top byte) and scaled by the global HUD alpha `g_1526220`,
    which 0xaf3c80 registers as a setting with default 1.0.
* **Material references** are 12 bytes (id, kind, index), returned in rax:edx.
  * Kind 0 is the level table (`g_1524a70`+0x60 -> +0x28), 1 the global table (+0x30), 2 the table at +0x38.
  * 0xaf54e0 resolves by id, 0xaf6720 by lower-cased name, 0xaf6800 through a cache record.
  * 0xaf6920 returns the entry and asserts GetMaterial's `index < m_numMaterials`.
* **Interpolators** 0xaf7a70..0xaf7cb0 lerp text boxes, rectangles and two unknown records.
* **Shared-header changes:**
  * `Unk_HudTexRef` (hud-quad section) is now {id, kind, index}; it used to start with a pointer. Same
    registers, so hud-quad.cpp still compiles with the same result.
  * In `unk/ndlib-gui.h`, `Unk_HudTextParams` gets float position (+0x00) and scale (+0x20) fields, a
    u32 colour (+0x28) and +0x30, a float m_18, and float m_94. These are the types nd-hud.cpp
    stores; hud-draw-queue.cpp's results are unchanged.
* **Released:**
  * 0xaf5010 and 0xaf5570 (text variants, declared with sub_0af48c0's prototype) and 0xaf5a10.
  * The quad drawers 0xaf69d0, 0xaf6c00, 0xaf6de0 and 0xaf6fc0 (SIMD vec2 arguments, hud-quad calls).
  * 0xaf7260 (1632 bytes) and 0xaf78c0.
* **Open:**
  * Element slots +0x20..+0x38 and hud slot +0x50 point to empty functions in game TUs 606 / 608.
  * The parameters of hud slot +0x80 are unknown.
  * The roles of the level data +0x178 and of the 0x4240ef2e / 0xd006e7b5 levels are unknown.
* **Proposals:**
  * `Unk_1524a70` +0x08 / +0x60 and `Level` +0x178 are reached through file-local views. Their owners
    could add these fields.

## ngen/material.cpp (TU 1329, render-4)

`src/shared/ndlib/render/ngen/material.cpp`, 0xb65e00..0xb6d3f0, 65 of 79 functions. Layouts in
`unk/render.h`, section "ngen/material.cpp (TU 1329, render-4)".

* **Objects.** `Unk_NgenMatInst` (0x20) holds one `Unk_NgenTechnique` (0xa0) per technique
  description (`Unk_NgenTechniqueDesc`, 0xd0) of its effect; a technique owns a vertex and a pixel
  `Unk_NgenShaderInfo` (0x90, constructor 0xb666e0). `Unk_NgenMaterial` (0x70, constructor 0xb6b730)
  owns an array of passes (`Unk_NgenMatParam`: +0x08 vertex and +0x10 pixel `Unk_NgenBindings`, +0x18
  blend state, +0x20 technique) and a material-scope `Unk_CBufferPool` at +0x20 (scope 2).
* **Shader cache** `g_1a75700`: two 0x470-byte sides (0 pixel, 1 vertex), each a spin lock, a
  0x2000-bit used-slot bitmap, an `Unk_HashTable<uint32_t, entry*>` keyed by a hash of the shader
  binary, and 0x2000 refcounted entries {key, refcount, shader}. The get/release code is a template
  pool inlined from `.\ndlib/render/ngen/shader-pool.h` ('CreateShader', `kMaxShaders`); the two
  byte-identical `Insert` copies (0xb6c840, 0xb6cf90) show it is instantiated twice. Not reconstructed.
* **Draw path.** 0xb6ad50 sets blend, depth-stencil and rasterizer states, where each technique value can be
  overridden by an `Unk_NgenDrawState` (default `g_1a75730`, built by the static initialiser 0xb6d380), and
  applies the pixel bindings; 0xb6af60 / 0xb6b000 add the vertex side ('Apply' 0xb6a460 / 0xb6a7b0,
  not reconstructed).
* **Byte matching** (clang 3.8.1): MATCH 11, MATCH* 25, MISMATCH 29.
* **Open.** 0xb66700 (Initialize, 5.6 KB), 0xb68830, 0xb6b770, 0xb6c0e0, the vertex 'Apply' pair, the
  shader pool and 0xb6d380 (the 32-byte constant at 0x117e700 is not decoded). 0xb6bd30 is named
  `NameToNameId` (own assert) but its strtok delimiter (0x117eb3a) is not decoded. Name candidates
  blocked by duplicates: 0xb68fb0 'Load', 0xb68090 / 0xb6b250 'RegisterConstantBuffers',
  0xb68140 'UnregisterConstantBuffers' (that name is on the pass-level 0xb6b3c0).

## ndgi/ndgi-orbis-device.cpp (TU 1313, render-2)

`src/shared/ndlib/render/ndgi/ndgi-orbis-device.cpp`, 0xb32f10..0xb49033, 155 of 282 functions
(0xb32f10..0xb3aa60 almost complete, then the small and medium functions up to 0xb43c50). Declarations in
`unk/render.h`, section "ndgi/ndgi-orbis-device.cpp (TU 1313, render-2)".

* **Pool set** `g_1961d20` (0x10530 bytes): nine 0x80-byte typed pools (Buffer 0x30, Texture2d 0x50
  tracked, Texture3d 0x40, Resource Views 0x10, Input Layout 0x10, Blend 8, Depth/Stencil 0x10,
  Rasterizer 8, Sampler 0x10), a spin lock at +0x480, a Strings pool at +0x4a0 and a string hash table
  at +0x520. The pool template (spin lock, `m_paData`, bit mask, used/max counters, optional
  `Unk_SortedIndexArraySet` tracker) is inlined; its methods have their own assert lines
  (Initialize 0x139, Allocate 0x150, Add 0x169/0x183, Free 0x1a0/0x1a5, 0x1b1/0x1b6). It is a file-local
  view (`Unk_NdgiDevicePools`); `unk/render.h` keeps the partial `Unk_NdgiObjectPool` used by other TUs.
* **Inlined headers:** `.\corelib/containers/sorted-index-array.h` (`SortedIndexArray`, 0x8000 entries)
  and `.\corelib/util/bigsort.h` (QuickSort with an explicit stack, assert `jstack <= (I32)bufferSize`).
* **Allocate functions.** The second argument of `Allocate<State>` is a pooled flag (not a count): set,
  a pool slot; clear, a heap object (context 0x44, align 16). `AllocateOrbisObject<T>` instances pick
  context 0x2e / 0x44 from the flag and run the type's constructor before the NULL assert; the
  matching frees only act when the flag is set.
* **Per-thread command buffers:** `g_1a38e80[6]`, two `Unk_NdgiCommandBuffer` per worker thread
  (`GetThreadContext`, `AssertIfThreadContextInUse`).
* **Original bug kept:** 0xb3a3d0 (vram-bufs.csv dump) returns with the Buffer pool locked when
  `fopen` fails.
* **Texture handles** are one pointer (`m_pNdgiObject`); the object holds its `Unk_NdgiTexDesc` at
  +0x20 (2D: GetDesc/SetDesc lines 0xbf8/0xbf2; 3D: 0xcc3/0xcbd). Release (0xb3fbf0 2D, 0xb40420 3D)
  frees the GPU memory with operator delete[] under the object's context (+0x30), subtracts the size
  (+0x34) from the counters `g_1a391f0` and returns pool objects to their pool. Textures of type
  (desc bits 16..31) 7, 8 or 4 are not freed by 0xb3fbf0. Buffer handles hold their descriptor
  words at +0x00 (44-bit base address) and a 16-byte description at +0x10.
* **Video out:** port handle `g_1a38db0` (sceVideoOutOpen), `DoesTvSupportHdr`, `DoesTvSupport4K`
  (more than 1920x1080), flip rate, gamma.
* **Byte matching** (clang 3.8.1): MATCH 33, MATCH* 37, MISMATCH 85.
* **Open / not reconstructed:** the allocator subclasses vt_14f07f0 / vt_14f08e0 (0xb34670..0xb346e0 and
  their slots near 0xb44020..0xb46a00), 0xb385a0 (needs the Gnmx constructor 0xdd9a50 with a context
  type), the string interning hash table (0xb38dd0, inline `ndlib/util/splash.h` Insert 0xb391b0,
  release 0xb39480), 0xb398a0, 0xb3d630 'EnqueueContext', the shader-creation thunks
  0xb3d9b0..0xb3da40 (they pass a seventh argument that
  the TU 1311 declarations of 0xb2ab40 / 0xb2a760 / 0xb2b050 / 0xb2b3d0 do not have), the texture
  creators 0xb3e360 / 0xb3fe70 / 0xb3f430, the view creators 0xb406d0 / 0xb40af0 / 0xb41750, and the
  large functions (0xb3b3e0, 0xb3bd00, 0xb3e360, 0xb44a40, 0xb45740, 0xb46fe0, 0xb47ce0, ...).
* **Header inconsistency (not changed):** `sub_0b3fbf0` and `sub_0b43550` are each declared twice in
  `unk/render.h` with different parameter types (overloads). Only `(void**)` / `(void* const*)` are
  defined; the other declarations should be removed by their owners.

### ndgi-orbis-device.cpp: render-1 additions (11 functions)

These functions are recorded reconstructed/compiles:

* the free-texture-memory query (0xb346a0);
* the four shader-creation thunks (0xb3d9b0, 0xb3d9e0, 0xb3da10, 0xb3da40);
* 0xb3f400 and the pre-tiled texture creator 0xb3f920;
* CreateTextureMap2d;
* FinalizeReadBack;
* the view Create (0xb40af0);
* UpdateMap.

* **Signature fixed:** UpdateMap returns bool [V 0xb40c0b]. It was declared `void`, and every caller ignores the result.
* **Proposals:**
  * The texture-streamer section of `unk/render.h` declares `uint32_t` for 0xb3f920 and 0xb40af0, which both return a bool in al.
  * In the same header, the TU 1311 lines at 4003 still say "not reconstructed".
  * 0xb3d630 (EnqueueContext) tail-calls `Unk_SubmitQueue::Add`, and g_1a392d0 is that queue. The class is file-local in `submit-queue.cpp`; it needs to move to a header before 0xb3d630 can be written.
* **Released:**
  * 0xb3d630, for the reason above.
  * 0xb385a0 and 0xb3ca90: they call the Gnmx constructor 0xdd9a50 with one argument, but `unk/gnmx.h` declares it with two.
  * 0xb346e0: slot +0x98 of the allocator vtable 0x14f07f0, whose class (0xb440a0...) is not reconstructed.

### ndgi-orbis-device.cpp: o55-ndgi-1 additions (75 functions)

TU 1312 (`ndgi-orbis-device-context.cpp`) already has all 148 functions; nothing was added there.
TU 1313 now has 241 of 282 functions. With clang 3.8.1, the 75 new functions give MATCH 20, MATCH* 23 and
MISMATCH 32; none of the existing functions changed result (base 33/40/93, apart from 0xb41740 going from
MATCH* to MATCH). Emulation: 24 pass; 13 fail, all on the allocation-failure path (described below); 4 agree-partial;
12 unsupported (`operator delete`/`new`, 256-bit AVX, or calls into unreconstructed allocators).

* **Page allocator** (inlined header `ndlib/render/ndgi/ndgi-orbis-mem-allocator.h`): a template over the
  page size. The two instances are g_19b3a00 (vt_14f07f0, 0x4000) and g_19b8770 (vt_14f08e0, 0x100), and
  the static initialiser is 0xb48ed0. Slots +0x40 (0xb44070) and +0x70 (0xb44470) are shared by both
  vtables, so they belong to a non-template base, written as `Unk_NdgiMemAllocatorBase`. The fields are at
  +0x50 (start), +0x58 (page count), +0x60 and +0x68. The written slots are the destructors, +0x38, +0x48,
  +0x50, +0x60, +0x68, +0x88, +0x90, +0x98, +0xa0 and +0xd0. Allocate (0xb444e0/0xb46a30) and Free
  (0xb440c0/0xb466d0) are not reconstructed.
* **Resource views** (16 bytes). +0 holds the type:
  * 1: buffer (`kOsrBufferRef`);
  * 2: RW 2D texture;
  * 3: texture view;
  * 6, 7 and 0xa: own a texture, which is released together with the view.
  
  +4 holds the counter index (`m_counterIndex`, otherwise -1) and +8 the viewed object. The views come
  from AllocateShaderResource (0xb389f0), which is inlined everywhere.
* **Named by assert strings:**
  * GetVSharp (0xb41fe0) applies Gnm memory type 0x6d.
  * GetVSharpAsReadOnly (0xb420e0) applies 0x10, which is `kResourceMemoryTypeRO` according to the assert text at 0xb41851.
  * The function names `NdgiCreateRwBuffer` (0xb41750 for 2D textures, 0xb422b0 for buffers) and
    `CreateDepthSurface` (0xb42c00, not implemented on Orbis) appear only as assert-function strings. They
    are kept as `sub_` names because CreateDepthSurface is a duplicate short name.
* **RW buffer counters:** they come from file-static g_1a38d90, capped at 0x100 and incremented with an
  atomic add. The static initialiser 0xb48ed0 zeroes it.
* **Buffer release (0xb43570):** it subtracts stride*count/1 MiB from the float g_1a391f0[1].
  * 0xb436b0 makes a heap 'Unique Copy' buffer object (context 0x45) for types 4, 7 and 8.
* **Emulation failures (13):**
  * 11 of them are on the allocation-failure path of the inlined AllocateShaderResource. The original
    stores through NULL and then ends in `ud2`; the rebuild faults on the NULL store instead.
  * 0xb43ee0 and 0xb43f50 are MATCH*/byte-identical. Their "assert path differs" result appears to be an
    emulator symbol issue: the rebuild calls `sub_0c86ae0`, which the database names GetAssertHandler.
* **Shared-header changes** (`unk/render.h`, `unk/gnmx.h`):
  * 0xb43d20 takes `int16_t` [V movsx at its caller 0xb00494]. This changes the code of FinalizeLoad in texture-mgr-base.cpp, which is MISMATCH both before and after.
  * 0xb43d30 takes a `uint64_t` count.
  * 0xb423c0 takes a `uint8_t` flag [V 0xb857b9].
  * The six handle Create functions 0xb410f0, 0xb419a0, 0xb41e70, 0xb423c0, 0xb43a10 and 0xb42b60 return `bool` [V emulation, al].
  * New declarations: sub_0b2de20, sub_0b2de60 and sub_0b2dea0 (TU 1311 side table), and sub_0e073b0 and sub_0e08db0 (Gnm, interface only).
* **Proposals:**
  * `buffers.cpp` declares 0xb43a10 and 0xb423c0 locally with other parameter types. It should use the `unk/render.h` declarations.
  * `dynamic-buffer.cpp` declares 0xb430f0 and 0xb436b0 locally.
  * `allocator-pool.h` declares base slot +0x50 as `void vf_50()`, but here it is an allocate with an argument list. The vtable view of `Unk_NdgiMemAllocator` is therefore not the original's (UNRESOLVED).
* **Not reconstructed (41):**
  * 0xb385a0 and 0xb3ca90: the Gnmx constructor arity conflict.
  * 0xb3d630: Unk_SubmitQueue is file-local.
  * 0xb43120 (1 KB buffer creation) and 0xb425f0 (colour surface creation). Both are declared, and their small wrappers are written.
  * The allocator Allocate/Free/static-init functions.
  * The splash hash functions (0xb38dd0, 0xb391b0, 0xb39480).
  * The other functions of 0.5 to 1.4 KB.

## render-mgr.cpp (TU 1231, render-6)

`src/shared/ndlib/render/render-mgr.cpp`, 65 of 83 functions reconstructed (0xa86810..0xa977c0, two parts); status
`reconstructed`, verification `compiles`. Clang 3.8.1: MATCH 5, MATCH* 24, MISMATCH 19 (scheduling,
register choice, `mov ecx,0` vs `xor`, stack colouring, one 16-bit load of two option bytes in
`PreGBufferPass`, the `== 0.0` form of the inlined rain test in `FinalizeRainOccludersShadowMap`).

* **Render manager** `g_177f750` (`Unk_177f750` in `unk/render.h`): start-up/shutdown of the render
  subsystems (0xa86a90, 0xa86c10, 0xa86c60, 0xa86e80, 0xa86ef0), per-frame camera copy, frame-rate counter
  0xa97640 (file statics g_178c778..g_178c788 are `static`: rip-relative access). Most methods never read
  `this`.
* **Render jobs** take a 0xf0-byte parameter block (file-local `Rm_RenderJobParams`; pool of 0xa0 with
  asserts `m_canAllocate` and `m_numRenderJobParamsUsed < kMaxRenderJobs`, inlined in 0xa95080). Every job
  opens context +0x00 (buffer 0) and optional context +0x08 (buffer 1) with sub_0b2b930 and closes them with
  sub_0b2ba90/sub_0b2bba0. Frame block +0x88 points to options at +0xe8 (same offsets as `g_181a770`).
  Light type in 0xa95080 is `(flags >> 4) & 7` (bextr 0x304): 1 spot, 2 omni.
* Common five-sampler binding (sub_0a869f0: `g_179fb98` samplers 4,3,5,1,0) is inlined in many passes;
  the source calls sub_0a869f0 with a comment.
* Header changes: section `render-mgr.cpp (TU 1231, render-6)` at the end of `unk/render.h`;
  `unk/startup.h`: `sub_0a86c60` now returns `bool` (returns true [V 0xa86e6c]; caller ignores it).
  Corrected in my own file: colour target 125 is cleared through `m_surfaces` (+0x20), compute copies
  write `m_uav`.
* **Proposals**: `Unk_RenderViewCtx` members at +0x08 and +0x28 (read here through file-local helpers);
  move `Unk_ProbeTreeWeightControlMgr` (mirrored from probetree-weight-control.cpp) to one shared
  declaration; a shared declaration of `g_173f590`'s class (vtable slots 4-6 needed by 0xa87910; today it
  is declared locally in common-drawscript-init.cpp); named `Unk_RenderOptions` fields instead of byte
  offsets.
* **Part 2** (17 functions): RenderDepthOnlyPass, FinalizeDepthOnlyPass, RenderGBufferPass,
  ResolveMsaaDepthBuffer, RenderGBufferParticles, RenderSpecularIbl, RenderSunlightShadow,
  ResolveSunlightShadow, RenderLocalShadowPrePass, RenderReflectiveShadowMap,
  FinalizeReflectiveShadowMap, RenderRainOccludersShadowMap, RenderSurfaceReflection,
  FinalizeSurfaceReflection, FinalizeScreenSpaceSubsurfaceScattering, KickOffRenderJob (assert
  'viewProvider < kNumViewProviders', 0x4c providers of 0x40 bytes at g_1512a60) and
  `$cmd::loadcameralens` (0xa88c70, placeholder `sub_0a88c70`). Clang 3.8.1 after part 2: MATCH 5,
  MATCH* 25, MISMATCH 35 (register allocation, stack layout, extern vs rip-relative globals).
* Job parameter block (file-local `Rm_RenderJobParams`, 0xf0): +0x10 and +0xa8 point to a buffers block
  (+0x08, +0x28 camera, +0x30 viewport constants, +0x48 frustum: the sub_0ab33a0 arguments),
  +0x48 the view provider, +0x58 a 0x290-byte draw block (copied and patched by the g-buffer and RSM
  passes), +0x60..+0x7f a 32-byte block copied into the particle-draw arguments of sub_0b63030,
  +0xa0/+0xb0 reflection flag and camera, +0xb8 rain camera, +0xc0..+0xd0 frame number and three words
  passed by address, +0xe0/+0xe8 job counter and "caller supplied it".
* The shadow passes build `Unk_RenderCamera`, `Unk_ViewportConsts` and `Unk_ViewFrustum` on the stack
  and, for rain, an `Unk_SceneView` whose inline constructor clears +0x00, +0x08..+0x17 and +0x20 before
  sub_0ab10b0 / sub_0ab1140 ('Initialize'). Proposal for scene-view.cpp's owner: declare that
  constructor and `Initialize` (0xab1140) as members, and the frustum member at +0x48.
* Proposals: `Unk_RenderTargetMgr` +0x7a44 / +0x7a48 (sun shadow map size in mode 1, read raw here);
  `Unk_0a65ea0Obj` +0x784 / +0x788 (local shadow counts, read raw); g_1512a60 and g_1512ac8 are
  .data.rel.ro pointers (rip-relative loads): declared `extern uint8_t*` for now.
* Original behaviour kept: RenderSunlightShadow dereferences a NULL cascade-0 camera (+0x276) when
  settings +0x151 is clear; sub_0b10320 is passed a float it never reads.
* **Not done** (released): BeginFrame 0xa87010, 0xa87910 (needs the g_173f590 class), 0xa883e0 and
  0xa887c0 (inlined lock-free background reads plus quaternion math), RenderSpotShadow 0xa8b580,
  RenderOmniShadow 0xa8be10, DoLightCullingAndLocalShadowResolve 0xa8c490,
  RenderScreenSpaceSubsurfaceScattering 0xa8ce50, RenderStandardPass 0xa8dbb0, MergeToHiresBuffer
  0xa8e530, AppendAsyncComputeJobs 0xa8e840, GetSkyFogColor 0xa94690, 0xa977d0, the very large
  0xa8ecb0, 0xa94970, 0xa95470, 0xa96dc0, and the static initialiser 0xa97ac0.

## ngen/meshraycaster.cpp (TU 1325, render-4)

`src/shared/ndlib/render/ngen/meshraycaster.cpp`, 0xb5ab90..0xb5f9f3, 16 of 22 functions. The
implementation layouts are file-local views in the .cpp; the public declarations are in `unk/render.h`,
section "ngen/meshraycaster.cpp (TU 1325, render-4)".

* **Facade and implementation.** The public functions get the facade `g_1a53a60` in rdi and never read it.
  They work on the implementation pointer `g_1a53a10`. This holds five request ring buffers of 0xd0-byte
  requests at +0x7d40 (stride 0x3420; head, tail, count, entries, capacity), a free list of casts at
  +0x181e4, a pending (GPU) list at +0x18238 and a spin lock at +0x18290.
* **Request push** `sub_0b5c9f0` (7 callers, e.g. character-leg-raycaster.cpp) takes a function-local static
  lock, then the implementation lock. It stores start, end, the normalised direction, two words, the
  callback and a 0x90-byte copy of the caller's block. When the queue is full, the oldest request is
  dropped. If no block is given, the original copies uninitialised stack.
* **Primitive-tree casts.** These are jobs registered by name in the static initialiser
  (`CastRayAgainstPrimitiveTree`, `RebuildForegroundKdTree`, `MeshRayCasterImplGpuResultsReady`).
  `PrimTreeRayHit` appends (level, object, primitive) hits through an atomic counter. 0xb5f550 is the
  bigsort.h `QuickSort` instance for these hits, with comparator 0xb5f530.
* **Byte matching** (clang 3.8.1): MATCH 4, MATCH* 3, MISMATCH 9. 0xb5cd00 and 0xb5ad70 differ only in
  scheduling. Accesses to `g_1a53a10` are GOTPCREL here because the global stays non-static: the TU's
  store to it (0xb5b750) is not reconstructed, and a static would be folded to NULL.
* **Open.** CastRayAgainstPrimitiveTree (the inlined locator-to-matrix inverse is not decoded),
  HandleResults 0xb5b1e0, GPU set-up 0xb5b750 / 0xb5bbb0, ProcessRayCasts, and CastRequestedRays
  0xb5ce60 (9.9 KB). `sub_0b5c050` returns a bool in the image (false when skipped), but the shared
  declaration is void. Proposal: change it to bool in the render-mgr declaration.

## particle/particle-eval.cpp (TU 1332, render-4)

`src/shared/ndlib/render/particle/particle-eval.cpp`: 4 of 16 functions (the helper pair, plus 0xb7b750 and
0xb7b7d0: the x/y/z evaluation through `sub_0b7b4e0`, and its Euler-to-quaternion variant through
`sub_0cd1360`). The curve evaluators read float constants from .rodata (0x1180594, 0x1180598,
0x1180610..0x1180630) and a switch table at 0x1180920. The database holds none of these, so those
functions stay open. The static initialiser 0xb7f580 stores 2^63 and 2^64 in `g_1a75a70` / `g_1a75a74` at
run time. Its source expression is unknown, because plain initialisers fold to constant data.

## ngen/json-mesh.cpp (TU 1442, render-5, part 1: 106 of 259 functions)

A SAX-style reader for the JSON geometry/effect files, on top of the BSD `JSON_parser.c` (TU 1172).
`Callback<>` (0xc28c80, byte-identical copy 0xc28d60) passes every event to the parser on top of a
stack (`Unk_JmState{m_curr, m_error}`, the `pCtx` argument of `ParseGeometry`) and acts on the
16-byte `Unk_JmResult{action, ptr}` returned in rax:rdx: 0 pop (parent gets `OnReturn(child)`),
1 consumed, 2 push, 3 push and re-dispatch, 4 error text. All parser classes are file-local.

* **Framework**: `Unk_JmParser` (slot 0 `OnData`, slot 1 `OnReturn`, +0x08 parent);
  `StructParser` (0x330 bytes, up to 32 `{name, parser, visited, required}` keys at +0x30, hooks
  `StructBegin`/`StructEnd` and vf_10..vf_38); value parsers (int, bool, string, with pointer-target
  variants); scalar arrays (`ArrayBegin`/`ArrayElement`, int16 and float tables, u16/float lists);
  arrays of objects (`Unk_JmObjArray<T>`, element `m_pElementParser`, `ArrayElementEnd`).
* **Geometry**: `ParseGeometry` (0xc29750) builds root `{"Level"|"Actor"}` -> `StaticGeoParser`
  (0xc2a580, 11 heap-allocated child parsers, never freed) and checks the counts in `StructEnd`.
  Done: sub-mesh counts and arrays, vertex/instance stream parsers (`Format` 8-field attribute
  lists, `Stream` float data, `NumStreamElements`), vertex weights, wrinkle channels, adjacency
  counts, `NumPrototypes`.
* **Original bugs kept**: `StructParser::OnData` says "expected key or ']'" inside an object;
  `PrintOutCallback` falls through from ARRAY_END into OBJECT_BEGIN; the u16 list rejects values
  below 0x10000; `ParseGeometryAlt` (0xc294a0) never frees its DOM and always returns false.
* **Sub-mesh fields** used here but padding in `Unk_GeoDescMesh` (unk/render.h): +0x1c
  `m_numVertexes`, +0x24 `m_numVertexStreams`, +0x28 `m_numInstanceStreams`, +0x30
  `m_vertexStreams`, +0x38 `m_instanceStreams` (0x18-byte `{u16 count, u16 stride, u32 size,
  attrs*, data*}`), +0x58 `m_numJoints`, +0x80 `m_adjInfo` (names from asserts). The file reads them
  through offset accessors. **Proposal** for the header owner: name these fields; +0x80 is typed
  `const Unk_GeoMeshSkinRef*` in the header but this TU stores a 0x28-byte record
  `{int, int, 4 pointers}` there (allocated in 0xc30470) - the two views need reconciling.
* **Not done** (released): the large constructors 0xc2b090 (sub-mesh parser, 9.8 KB), 0xc30510
  (AdjacencyInfoParser), 0xc31790 (prototype parser), and the functions that depend on their
  layouts (0xc2d750, 0xc30e20, 0xc30e30, 0xc327c0); `ParseGeometryAlt` 0xc294a0; `ParseEffect`
  0xc29ce0; everything from 0xc32950 on (prototype/instance/texture/material-instance/effect
  parsers). Those classes are declared in the file with only their constructor signatures and sizes.
* No shared-header changes.

## interactive-background.cpp (TU 1236, render-11: 32 of 36 functions)

`src/shared/ndlib/render/interactive-background.cpp`. One manager object, `Unk_InteractiveBg` (unk/render.h,
0xf240 bytes). `sub_0aa4890` creates it in `g_179ca28` with memory context 0x36; it is called from
GameInitInternal. Its layout, by offset:

* +0x110: instance list (0x80-byte elements).
* +0x4120: billboard list (0xd0-byte elements, chained through +0xb8, head at +0x4114).
* +0xa924..+0xa93a: settings named by the 'Interactive Background' debug menu (`sub_0aa3360`).
* +0xa950: a copy of the frame `Unk_RenderCamera`. This copy is the argument of both frame jobs.
* +0xabe0 / +0xad60: 48 per-level slots and a bit set of the used slots.
* +0xad70: a queue of script events, guarded by the spin lock at +0xaf80.
* +0xafa0: a reader/writer word. Readers increment bits 0..62; the writer sets bit 63.
* +0xafc0: 48 embedded `Unk_Background`s.

The frame jobs work as follows. `sub_0aa2f20` copies the camera and kicks `InteractiveBackgroundJob` and
`InteractiveBackgroundBillboardsJob` as a single job array, using a counter from `sub_0c6a5e0`.
`sub_0aa32a0` waits on that counter.

Levels are handled through two wrappers that level.cpp calls. `sub_0aa47f0` calls LoginLevel and
`sub_0aa4810` calls `sub_0aa43b0`, the logout.

Not reconstructed, released:

| Function | Size | Notes |
|---|---|---|
| `sub_0aa0800` | 1923 bytes | |
| `sub_0aa0ff0` | 4848 bytes | Plant animation. It calls GetProcessDeltaTime and _FSin. |
| `sub_0aa24e0` | 2492 bytes | Billboards. |
| `LoginLevel` | 3223 bytes | Its asserts name kMaxBillboards, kMaxUniquePrototypes, kMaxInteractives, kMaxUniquePivots and kMaxBackgrounds. |

Open questions:

* `sub_0aa07e0` returns true and `sub_0aa07f0`, `sub_0aa32d0`, `sub_0aa32e0`, `sub_0aa32f0` and `sub_0aa4960` are
  empty. `sub_0aa32c0` only tail-calls `sub_0aa0570`. None of these has callers in the image, so their roles and
  parameters are UNRESOLVED.
* `sub_0aa4910` calls `sub_0aa3360` instead of tail-calling it. The reason is UNRESOLVED.
* The string ids that `sub_0aa0570` sends have no names: sounds 0xb836dbdb and 0x0ade7757, messages 0xc1bebff1
  and 0x40c7b0bf.

Build results:

* Default build: MATCH 7, MATCH* 1, MISMATCH 24.
* clang 3.8.1: MATCH 9, MATCH* 9, MISMATCH 14. With that compiler, `sub_0aa4870` inlines `sub_0aa2f20`, which
  the original does not do.

## particle/ngen/particle-renderer.cpp (TU 1333, render-7)

File: `src/shared/ndlib/render/particle/ngen/particle-renderer.cpp`. 29 of 33 functions reconstructed
(0xb7f5a0..0xb82db0). Declarations are in the `unk/render.h` section for TU 1333.

The particle renderer is `Unk_ParticleRenderer` (declared in `unk/particle-ngen.h` with only the fields that
DrawStage reads). The full layout is a file-local overlay, `Unk_PartRendererView`:

* +0x00: frame number.
* +0x08: jobs-kicked flag.
* +0x10: `m_gparams`.
* +0x58: per-view `Unk_EnvSource*`.
* +0x70 and +0xb0: two `Unk_DynamicBuffer`s. Each is created with a size of 0x800000 or 0x12c000.
* +0xf0 and +0xf8: four `Unk_CBufferPool`s per view.
* +0x100: the env transform copy used by DrawEnvParams.
* +0x108..+0x118: three linear staging blocks. Each view gets a new 0x140000-byte block every frame, and a
  shared 0x8000-byte block is reset every frame.
* +0x120 and +0x128: scratch areas.
* +0x150..+0x1d0: static job data, cleared every frame.
* +0x1d0: debug options. The byte flags read are +0x00, +0x02 (draw enabled), +0x1e, +0x42 and +0x57.
* +0x1d8: stats. Staging usage is stored at +0xa8 and +0xac.

**Proposal:** move the overlay into the particle-ngen.h class. That class is owned by o55-rpart-2.

Frame flow:

1. `UpdateRender` (assert line 0x1aa) calls `UpdateStaticJobData` and then releases counter 18.
2. `DrawSetup(view)` (line 0x1e1) releases counters 24 and 25.
3. `sub_0b81260` waits on pairs 18/5 and 20/7. When `GlobalParams::field_11` is set, it also waits on the rest.
4. `DrawPass` (line 0x201) calls `AssertGameJobsNotRunning` (lines 0x282..0x286) and
   `AssertRenderJobsNotRunning` (lines 0x294..0x29a), and then `DrawStage(stage = pass + (pass >= 14 ? base : 0))`.

The assert texts give the job counters these names:

| Index | Job |
|---|---|
| 0 | SetupPreupdate |
| 1 | Preupdate |
| 2 | SetupUpdate |
| 3 | Update |
| 4 | CopyForRender |
| 5 | SetupRender |
| 6 | LightProbes |
| 8 | SetupCull |
| 9 | Cull |
| 10 | SetupSort |
| 11 | Sort |
| 12 | DrawEnv |

`sub_0b82070` frees 27 counters (+0x00..+0xd0).

**UNRESOLVED:** `Unk_PartJobTable` in particle-ngen.h places `m_arrayArgs` at +0x68, but this TU treats
+0x68..+0xd0 as job counters.

The draw record (`m_pData` of the draw-reg items) is 0x80 bytes:

* +0x00: flag 0x40. When set, the record uses the material table at +0x40; otherwise it uses the single
  material at +0x50.
* +0x48: the mesh.

The record functions are:

* `sub_0b82420`: new.
* `sub_0b82460`: delete.
* `sub_0b824f0` and `sub_0b82c40`: release the mesh.
* `sub_0b82c80` and `sub_0b82db0`: bind or unbind the materials, both to the instance binding at +0xe0 and to the
  renderer's eight pools (`sub_0b7fda0` and `sub_0b7ff60`).

Original bug, kept: `sub_0b7fb50` frees the per-view staging blocks with operator delete[], although they
were allocated with the scalar aligned allocator.

Names added (string-evidence, from the assert `__FUNCTION__` strings):

* `DrawPass` (0xb81430)
* `AssertGameJobsNotRunning` (0xb81500)
* `AssertRenderJobsNotRunning` (0xb81740)

`sub_0b81f30` is a callback reached only through the pointer at 0x14f1f40. It inlines DrawPass.

Not reconstructed (released):

* `UpdateStaticJobData` (0xb801a0, 3.3 KB)
* `sub_0b81a60` (1.2 KB)
* `sub_0b82550` (0.7 KB; declared in particle-draw-reg.cpp)
* `sub_0b82830` (1 KB)

Build results:

* Default build: MATCH 1, MISMATCH 28.
* clang 3.8.1: MATCH 3, MATCH* 12, MISMATCH 14. The mismatches are mostly inlining differences and store order.

## interface/animated-texture-streamer.cpp (TU 1300, render-8)

23 of 24 functions in `src/shared/ndlib/render/interface/animated-texture-streamer.cpp`; layout in
`unk/render.h`, section "interface/animated-texture-streamer.cpp (TU 1300, render-8)".

* Object `g_1959840`, `Unk_AnimTexStreamer` (0x3d8 bytes): message queue (8 x 12 bytes, +0x60 count,
  lock +0x70), stream lock +0x90, two `Unk_AnimTexStreamingInfo` (0xf0 bytes, 'animTextureStreamingInfo'
  [N]) at +0xb0, active list +0x290/+0x298, min buffered frames +0x29c (2), flag +0x2a0, two buffered
  commands ('BufferedPlaybackCommand' [N], 0x98 bytes, 0x80-byte file name) at +0x2a4, count +0x3d4.
* Stream states (+0xd4): 0 opening, 1 stop requested, 2 closing, 3 idle, 4 reading (jump table of
  StopPlaybackNoLock 0x1174094). 15 frame slots, 128-byte aligned, in up to 3 LoadingHeap pages.
  Frames are read with PreadAsync in contiguous runs; each shown frame queues state-script message
  0xc9924c1b (and 0x3a8c19ec on a loop wrap), broadcast by sub_0b0e4b0 (GameFramePostRenderUpdate).
* Frame texture: CreateTextureWithSizeLimit(format 0x48, variant 0xf) over `Unk_LoadedTexture::m_28`
  set to the frame, swapped into the texture by sub_0b0e260 (called from texture-mgr.cpp).
* Not reconstructed: static initialiser 0xb0f560 (the constructor 0xb0d6e0 inlined on g_1959840).

Proposals for render-9 (texture-mgr.cpp section of `unk/render.h`, not edited):
1. Declare `g_1959840` as `extern Unk_AnimTexStreamer g_1959840;` (and pass `&g_1959840` in
   texture-mgr.cpp); then the object and its static initialiser 0xb0f560 can be defined here.
2. `sub_0b0ef00` returns nothing: change `uint64_t` to `void` (and `Unk_TextureMgr::Unload`, which
   tail-calls it). Its body currently returns the old lock word to fit the declaration (UNRESOLVED
   comment in the source).
3. The callers of `sub_0b0efc0` (the update variants 0xb07090, 0xb07a90, Update2) can use
   `Unk_AnimTexStreamer::sub_0b0efc0`.

## ngen/mesh-gpu-inst.cpp (TU 1319, render-9)

File `src/shared/ndlib/render/ngen/mesh-gpu-inst.cpp`: 20 of 23 functions. Types are in the
`ngen/mesh-gpu-inst.cpp` section of `unk/render.h`.

* **Collection.** The 0xe8-byte `Unk_BgCollection` of bg-geometry.cpp is read here as
  `Unk_MeshInstGroup`:
  * mesh list (+0x08 count, +0x10 meshes);
  * 15 per-view mesh arrays (+0x18 counts, +0x58 arrays), filled by `sub_0b533c0` ('UpdatePerViewArrays');
  * `m_paInstancedSubMesh` / `m_numInstancedSubMeshes` (+0xd8 / +0xe0) and `m_perViewDirty` (+0xe4) [N assert texts].
* **Instanced sub-mesh** (`Unk_InstancedSubMesh`, 0x6f0 bytes, magic 0xdeadbeef):
  * index buffer, vertex streams, the material;
  * one pass (`Unk_NgenMatParam*`) and one vertex layout per technique (32 of each);
  * a technique bit set;
  * 32 `m_aInstanceBufferInfo` entries, each with two structured-buffer arrays (structured-buffer.h, inlined);
  * an instance index buffer and its view;
  * two `Unk_CBufferPool`s (scopes 3 and 5).
* **`sub_0b534b0` ('AddDrawables').** Settings bytes `g_181a770` +0x7ae / +0x7af / +0x7b0 select the path:
  * **Instanced path.** One `Unk_InstancedSubMeshDrawable` per sub-mesh goes into the 16-page draw list (`AddDrawable` builds the sort key). One `Unk_MeshInstConstJob` for the new range goes into an 8-page job list; its Execute calls `UpdateConstants`.
  * **Otherwise**, `sub_0b79a20` (mesh.cpp) runs for each mesh of the view.
  * Original bug kept: on the instanced path the assert `m_numInstancedSubMeshes == 0` (line 0x32d) always fires.
* **Drawable Render.** `Unk_InstancedSubMeshDrawable::Render` (vtable 0x14f0d98) exposes four pools as constant-buffer views 2, 3, 6 and 5. `Unk_InstancedSubMesh::Render` then:
  * applies the pass, with the instance-buffer info in the runtime slot and the index view in texture slot 7;
  * counts the draw in `g_1a9d720` (4 blocks of 0xa30 bytes; current index at +0x28c0; reached through the relro slot 0x1512b48);
  * binds the streams and the index buffer (format 0x39), and draws.
* **Pass-to-technique table.** 27 entries at .rodata 0x117cde0, decoded into `s_passTechnique`. Passes 3, 8 and 15 get the adjustments shown in AddDrawable.
* **Not reconstructed:**
  * `sub_0b50600`, the sub-mesh Create (6.8 KB, released);
  * `UpdateInstanceStructuredBuffers` (0xb527f0) and `UpdateConstants` (0xb538d0), which were not claimed. They are declared from their call sites; their types are [I].
* **Unresolved:**
  * the meaning of pass-description byte +0x39;
  * the 16-byte local passed through `sub_0b63030`, where only +0x0c is written;
  * the extra zero arguments in r8/r9 at the `sub_0b30230` draw call;
  * argument 9 of `sub_0b6af60`, which is stored as a 32-bit zero.

## listen-mode.cpp (TU 1235, render-10)

`src/shared/ndlib/render/listen-mode.cpp`, 0xa9cdd0..0xa9fef8. 33 of 37 functions are reconstructed.
The path comes from the assert file string at 0x116ae6d.

* **Object.** The listen mode is `Unk_ListenMode` in `g_178c858`, 0x10120 bytes, defined in `unk/render.h`.
  * The header keeps the older `uint8_t[]` declaration for existing callers.
  * This TU defines the storage and constructs the object in its static initialiser. The constructor 0xa9d040 is inlined there.
  * Members:
    * `m_enabled[2]` (+0): enable flags. The render-frame copy is at `sub_09b1f00()` +0x174.
    * `m_fade[2]` (+4).
    * `m_settings[2]` (+0xc): 0x68-byte blocks loaded from settings lookup 0x24655172 by 0xa9d0c0, called from GameInitInternal.
    * `m_lists` (+0xe0) and `m_lists2` (+0x80f0): two instance lists per screen of 0x4008 bytes each (count plus 0x800 pointers).
    * `m_controllers[2]` (+0x10100): process handles.
* **Controller.** `ListenModeSettingsController` is a Process, 0x100 bytes, vtable 0x14ef140, type record g_179c978 with parent "Process".
  * Its single state "Active" (g_179ca08, priority 6) runs `UpdateFade` every frame. The fade advances by `m_fadeRate` per second, using the camera clock `g_1524a70.field_18 +0x1b0` in ticks of 1/300 s.
  * Enable sets the rate to +1 and spawns the controller if needed. The spawn uses type 0xe4edef29 under "ScriptTree", with parameters {screen, 0xa0, owner, settings}. Unset sets the rate to -3.
  * The controller kills itself when it reaches 0. OnKillProcess clears the enable flag.
  * `sub_0a9f600` pushes the settings block as process settings (settings.cpp `AddProcessSetting`) at priority 0xa0. The targets are `g_1a85e50 + screen*0x1110`, each weighted by a fade curve. It also sets the two audio channels of `g_1622210` to a lerp toward `g_1629fa8` +0x94..+0xa4.
* **Original bug.** `SetListenModeRenderSettings` writes the rate through a NULL controller when the spawn fails.
* **Instance filter.** vtable 0x14ef318 has one slot, 0xa9fc00. It is called through `sub_0acd190` (TU 1265) and keeps instances whose +0xdd byte is set (`SetInstanceVisibility`). It also tests:
  * distance to the camera position (+0x230), against `max(m_00, m_08) * multiplier/100` plus the bounding-sphere radius; the multiplier is +4 (`SetInstanceMaxDistanceMultiplier`), and 100 skips the test;
  * a value from `sub_0afc2e0`.
* **Not reconstructed (released):** the render passes 0xa9db50 (3288 bytes), 0xa9e830, 0xa9ea60 and 0xa9ed50. They use private const-buffer bind lists and packed SIMD parameters.
* **Unresolved:**
  * the request layout of `sub_07b8050` used by `sub_0a9d7d0`;
  * the roles of the settings offsets and of the settings block fields;
  * the "" argument of the missing-settings message, which is probably a compiled-out debug string lookup;
  * the unset rdi/rcx registers at the 0xa9e830 call.
* **Proposal.** The `Unk_FgInstanceParams` view (render-7's section) could name +0x04 (max-distance percent), +0xdc and +0xdd (listen-mode visibility), and +0xb0 (bounding sphere, via `sub_0afb7f0`).

## PR #4 merge integration notes

* The ND HUD element and game HUD element had the same inferred class name but distinct vtables and layouts. The ND HUD type is now called `Unk_NdHudManagedElement`; its C++ symbol markers were updated to match. The game HUD `Unk_NdHudElement` remains separate.
* `Unk_HudTexRef` is a 12-byte `{id, kind, index}` value. Its first eight bytes also expose `m_table` as a packed 64-bit view for existing menu and trophy callers; ND HUD code accesses the same bits as `m_words[0..1]`.
* `Unk_RenderCamera` exposes the two bytes at `+0x271/+0x272` as `pad_271[2]`, which existing menu code writes.
* The menu treasure scene includes `unk/foreground.h` for the typed `g_17a8d00` declaration, and kernel event-queue imports share C linkage across `render.h` and `sce-kernel-io.h`.
