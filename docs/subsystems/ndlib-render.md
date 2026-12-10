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

## ngen/json-dom.cpp (TU 1324, render-1)

A DOM over the JSON_parser library (TU 1172). `sub_0b5a4a0(path)` loads the file (`sub_0c1ed20`,
TU 1433) with allocator context 0x2e pushed, feeds it character by character, and builds
`Unk_JsonDomNode` trees from the callbacks (`Unk_JsonDomBuilder`, a stack-local 0x218-byte state:
root, `m_curr`, last element per map and list level, `m_mapLevel`, list level). Node types: 0 null,
1 int (truncated to 32 bits), 2 float (single), 3 bool, 4 string (`sub_0bfdd60` copy), `kList` 5,
`kMap` 6; 7 is the static fallback node `g_1538380`. Accessors: `GetValueFromKey`, `Elem`, count
(`sub_0b5a880`), int / bool / string by key, and `sub_0b5a8a0` (lookup with fallback). Callers:
ingame-shaders.cpp and `ParseGeometryAlt`.

Original bugs kept: JSON `false` is stored as true (the true and false cases share code); `Elem`
accepts index == count; the accessors dereference after asserting on NULL; `Release` leaks a node
of unknown type. `sub_0b5a790` walks to a container's end link and discards it (UNRESOLVED).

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
`Unk_NdgiDeviceContext` (unk/render.h). The rest is not reconstructed:
* the 80 larger functions, including MemSetCompute, PrepareVertexStreams, ClearRenderSurface,
  BeginQuery and EndQuery;
* six bare jump thunks whose argument count the code does not show;
* two job-signal wrappers that take two arguments they never read.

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

## gui/hud-draw-queue.cpp (TU 1286, render-1)

13 of 17 functions.

**Layout.** `HudDrawQueue` (string-evidence class name) is 0x90 bytes:
* a byte flag;
* `HeapArena` at +0x10;
* a circular list with a sentinel node at +0x70;
* two remembered marker items, at +0x80 (type 0x3043) and +0x88 (type 0x3044).

**Functions.**
* Constructor, arena set-up and reset.
* The two marker pushes. Each inlines `PushItem`, which builds the empty link on the stack
  before the allocation.
* `sub_0af1200` returns the list by value: the first item and both markers. It cuts the list
  after its last item but leaves the sentinel's pointers as they are.
* Static initialiser (0xaf1290): the global queue `g_181db90` is defined here. hud-quad.cpp now
  uses its members instead of byte offsets.

**Not reconstructed.** `Draw` (0xaf0f70) is a jump table over item types 0x3039..0x3046 that calls
into HUD batch, text and debug-draw code. Also not done: the two named PushDrawGameText* functions
and the GPU-marker wrapper 0xaf11a0.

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

## ngen/geometry-desc.cpp (TU 1326, render-1)

All 26 functions. This file loads geometry descriptions and upgrades their binary format.

* **Loading.** `sub_0b60420` creates a description (`Unk_GeometryDesc`, 0x68 bytes), parses it
  and then calls `ResolveReferences`. If either step fails, it deletes the description and
  returns NULL.
* **Linking references.** `ResolveReferences` links names to texture, material and part indexes.
  It uses sorted string-id to index arrays, searched by binary search. The assert
  `textureMapIndex >= 0` is at line 0x102.
* **Format upgrades.** `PrepareBinary` upgrades a binary of version 12, 13, 14 or 15, one version
  at a time, to version 16. Each step uses per-element converters.
* **Bounding boxes.** They start at (+1e6, +1e6, +1e6) for the minimum and (-1e6, -1e6, -1e6) for
  the maximum.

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
