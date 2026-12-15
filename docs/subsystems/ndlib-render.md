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

render-46 reviewed four functions that had markers but were never recorded: PushDrawGameTextItem,
PushDrawGameTextSimpleItem, Draw and 0xaf11a0. All four are recorded now. One fix in Draw: marker
items (0x3043 / 0x3044) end the walk. Both jump-table entries go to the epilogue; the code used
`break`.

## lighting/light-rendering-win.cpp (TU 1303, render-1)

22 of 23 functions now (render-1 first wrote 12, all small helpers, most with no callers; later
passes are listed below).  Still open: 0xb17810 (22.7 KB).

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

* **render-46: 0xb13ef0 added** (one deferred light, called by 0xb159a0; 22 of 23 now, only
  0xb17810 open). The light record's +0x60 flags select the type (point / spot / a third kind
  with optional frame +0xe8 depth terms) and the shadow mode. The function fills the shadow
  constants (buffer 3; 0xa0 bytes, or 0x30 for shadow mode 2), then the per-type constants
  (buffer 2) and the technique index (0x8a..0xa3) into the shader table at `g_1a75f30` +0x7d0. It
  draws the light's +0x248 item twice: a stencil pass (target set 0x26, table entry +0xcd8) and
  the lighting pass (target set 0xa). It ends with an optional spot-light debug print.
  Original bug, kept: shadow mode 2 allocates 0x30 bytes but uploads 0xa0.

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
* **Released at the time (all four were done later: 0xb385a0, 0xb3ca90 and 0xb346e0 by later passes once
  the blockers below were fixed, 0xb3d630 in the fifth pass):**
  * 0xb3d630, for the reason above.
  * 0xb385a0 and 0xb3ca90: they call the Gnmx constructor 0xdd9a50 with one argument, but `unk/gnmx.h` declares it with two.
  * 0xb346e0: slot +0x98 of the allocator vtable 0x14f07f0, whose class (0xb440a0...) is not reconstructed.

### ndgi-orbis-device.cpp: render-1 later passes

* **Fifth pass, 26 functions** (all recorded reconstructed/compiles; the list is also in the file header):
  * the string table: intern 0xb38dd0, splash Insert 0xb391b0, release 0xb39480;
  * texture sizes and creation: 0xb3db40, ComputeAlignemt 0xb3df70, OrbisCreateTextureMap2d 0xb3e360 / 0xb3f430,
    OrbisCreateTextureMap3d 0xb3fe70, view 0xb406d0, CreateMip 0xb40c20 / 0xb41260 / 0xb41a50,
    render target 0xb425f0, depth surface 0xb42c70;
  * NdgiCreateBuffer 0xb43120;
  * the submission path: packet filter 0xb3d300, EnqueueContext 0xb3ac80 and its compute twin 0xb3d630;
  * InitSwapChain 0xb3cd30 and the 'FlipHandler' thread 0xb3c650;
  * the page allocator's Initialize 0xb3b3e0 / 0xb3bd00.
* **Sixth pass:**
  * Compact 0xb398a0, placed after `template class Unk_OrbisMemAllocator<14>;`.
  * Allocator slot +0x50 (0xb440a0 / 0xb466b0, AllocateImp with the try flag set). Both MATCH.
* **Shared-header changes:**
  * `corelib/memory/allocator-pool.h`: `Unk_Allocator_14f44d8::vf_50` was `void vf_50()`. It is now
    `void* vf_50(U32, U32, const char*, int, const char*)`, as the two overrides above show; the base
    0xa5c0 returns 0. No other override or caller of this slot exists. The allocator files that
    include the header still build.
  * `unk/render.h`: `g_1a391f0` widened from [4] to [8]. Slots 4..7 are the high-water marks of slots
    0..3 [V 0xb3f7cc..0xb3f815, 0xb432c9].
  * `unk/gnmx.h`: sub_0dd9a50 takes one argument (it was declared with two).
  * The Gnm / GpuAddress prototypes that the fifth pass first declared inside the .cpp moved to a
    render-1 section of `unk/gnmx.h`. The libSceVideoOut imports and `g_1538320` moved to a render-1
    section of `unk/render.h`.
* **Still open:** the static initialiser 0xb48ed0. It constructs the two page allocators g_19b3a00 / g_19b8770,
  but `unk/render.h` declares g_19b3a00 as `uint8_t[]`, and many files use it that way.
* **Same passes, other files:** particle-preupdate 0xc42f60 / 0xc44e50, particle-cull WriteOutput 0xc4c260,
  cubemap-set 0xac6b90, animated-texture-streamer 0xb0f560.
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

24 of 24 functions in `src/shared/ndlib/render/interface/animated-texture-streamer.cpp`; layout in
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
* Static initialiser 0xb0f560 (the constructor 0xb0d6e0 inlined on g_1959840): added later by render-1.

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

## particle: eval, cull and preupdate additions (TUs 1332, 1454, 1449; render-27)

15 more functions:

* `particle/particle-eval.cpp`: 0xb7b110, 0xb7b480, 0xb7b4e0, 0xb7b840, 0xb7ba70, 0xb7bd50, 0xb7e9f0 and
  0xb7f580 (12 of 16).
* `particle/ngen/particle-cull.cpp`: 0xc4ac30, 0xc4c510 and 0xc4d490 (18 of 25).
* `particle/ngen/particle-preupdate.cpp`: 0xc41d50, 0xc42dc0, 0xc44940 and 0xc44a70 (16 of 30).

Curve encoding:

* A float operand below 2^63 is a constant.
* An operand in [2^63, 2^64) names a keyed curve.
* An operand at or above 2^64 names a spline.
* The index is `v / limit - 0.5`.
* The assert `spawnRate < rampIdx` (0xc44990) compares with the same 2^63 limit.

The definition (`Unk_PartSystemDef`) holds four tables at +0xa8..+0xc0: spline entries, spline records,
curve entries and curve keys. Its declaration pads that range, so the tables are reached through the new
`Unk_PartCurveTables` overlay. The formats are:

* A curve key is 16 bytes: v0, v1, t0, t1.
* A curve entry is 4 bytes: parameter byte, key count, and a header that holds the first key in 13 bits and
  the type in 3 bits. The types are 0 step, 2 u², 3 1-(1-u)², 4 cosine (0xb7ba70) and anything else linear.
* A spline record is 0x60 bytes: four cubic segments in lanes (start, end, c3, c2, c1, c0).

Keys and records are searched four at a time. The lane is then chosen with an inline mask select
(`UnkP_SelectLane`). 0xb7e9f0 is a 24-op scalar script with 16 registers. Its constant set leaves slots
2..4 unwritten (UNRESOLVED).

Cull:

* 0xc4ac30 inlines the two plane tests 0xc49560 and 0xc49680 and sets particle flags 0x4000 and 0x8000.
* 0xc4d490 inlines the direction selector 0xc4d7f0 twice. The image returns `pOut` in rax, but the shared
  declaration is `void`.

Preupdate:

* The two `UpdateStatelessEmitter` copies (`__FUNCTION__` text) advance a spawn time (frames << 16) by
  `300 << 16 / spawnRate` and step a 16-bit LCG (`x * 0x6255 + 0x3619`), the same as op 13 of 0xb7e9f0.
  The placeholders are kept because there are two copies.
* 0xc44940 returns its third argument unchanged.

Shared-header changes (`unk/particle-ngen.h`, appended render-27 blocks only):

* `Unk_PartCurveKey`, `Unk_PartCurveEntry`, `Unk_PartSplineRec`, `Unk_PartSplineEntry`,
  `Unk_PartCurveTables` with `UnkP_CurveTables()`, and `Unk_PartEvalOperand`.
* Declarations of 0xb7b110, 0xb7b480, 0xb7b840, 0xb7ba70, 0xb7bd50, 0xc4ced0 and 0xc4ac30.

Proposals (for the header owner):

* `Unk_PartSystemDef`: add +0xa8..+0xc0 as above and +0xd0 (float table of 0xb7e9f0).
* `Unk_PartDef`: add +0x5a (flags word), +0xd8 (operand table) and +0x174..+0x177 (direction selectors).
  `Unk_PartDef` and `Unk_PartSystemDef` are the same object (0xc4c510 passes `CullJob::m_pDef` to the
  evaluator), so they should be merged.
* `Unk_PartEvalCtx`: add +0x00 / +0x04 / +0x08 times, +0x10 instance and +0x20 seed.
* `PreupdateJob`: add +0x20 instance, +0x40 stride, +0x94 frame and +0x160 rows.
* `Unk_PartUpdateParams`: add the lock at +0x30.
* The CullJob members 0xc4ac30 and 0xc4ced0 are written as free functions because the class declares
  no such members.

Released (not reconstructed):

* Eval: 0xb7be10, 0xb7c580, 0xb7d9b0 `RunParticleScript` and 0xb7eec0 (large vector interpreters).
* Cull: 0xc498e0, 0xc49c50, 0xc4af40, 0xc4bca0, `WriteOutput` 0xc4c260, 0xc4c810 and 0xc4ced0.
* Preupdate: 0xc40210, 0xc40f30, 0xc41330, 0xc419c0, 0xc41e70, 0xc42f60 (its 0x88-byte field state
  contradicts the 0x100-byte `Unk_PartFieldState`), 0xc430d0, 0xc438e0, 0xc43cb0, 0xc441c0, 0xc44300,
  0xc44b90, 0xc44e50 (two 12-byte arguments on the stack: UNRESOLVED) and 0xc45080.

Build results, default compiler / clang 3.8.1:

| File | Default | clang 3.8.1 |
|---|---|---|
| eval | MATCH* 1, MISMATCH 11 | MATCH* 3, MISMATCH 9 |
| cull | MISMATCH 18 | MATCH* 4, MISMATCH 14 |
| preupdate | MATCH* 1, MISMATCH 15 | MATCH 2, MATCH* 6, MISMATCH 8 |

With clang 3.8.1, 0xc42dc0, 0xc44940 and 0xc4c510 have the original size; they differ only in scheduling and
registers.

## scene-rendering.cpp (TU 1248, render-23)

`src/shared/ndlib/render/scene-rendering.cpp`, 0xab16e0..0xab8921. 35 of 36 functions are reconstructed.
The path comes from the assert file string. With the default build: 3 MATCH, 2 MATCH*, 30 MISMATCH. With
clang 3.8.1: 3 MATCH, 7 MATCH*, 25 MISMATCH.

* **Compute queues.** `sub_0ab18c0` is `Initialize` [N]. It allocates the five 8-byte compute queues
  behind `g_179faf8->m_00` (context 0x2f). Each gets a 0x2000-byte ring (`sub_0b2d280`) and is mapped
  with `MapComputeQueue(q, pipe i, queue 1, -1)`. `sub_0ab1a00` unmaps and releases them.
* **Update jobs** (job-name records at 0x179fb00..0x179fb78, registered by the static initialiser).
  `sub_0ab2170` does the following:
  * collects mesh instances, sub-meshes and deform entries from the backgrounds (`sub_0a9c7e0`) and
    the foreground instances (`sub_0b776c0`), into frame-memory page tables;
  * sorts the deform entries by key;
  * kicks one Bg job per background, then Constants jobs in batches of 32, then Fg jobs in batches
    of 32;
  * waits for them, then runs DeformEntriesJob (batches of 32; each gets its own 'Deform Entities'
    compute context, enqueued afterwards on queue `b % 5`) and CollectVertexStreamJob (batches of 32).

  The job parameter block is 0x40 bytes (file-local `Unk_SceneJobParams`). `g_179fb90` (bss, never
  written by code) makes every job wait right after its kick.
* **Foreground steps.** The five steps are named from their assert function names (string-evidence):
  ForegroundCalcInfluences, ForegroundLodUpdate, ForegroundBonesUpdate, ForegroundBoundingBoxUpdate
  and ForegroundLightEnvUpdate. All of them assert
  `iStart >= 0 && iEnd <= pFgSceneView->m_numFgInstances`. Their out-of-line copies have no callers;
  the Fg job inlines them. The instance's mesh object is at +0x1a0.
* **Draw path.**
  * `sub_0ab3020` radix-sorts the draw-item table on the low 48 key bits (6 passes of 8 bits).
  * `RenderDrawablesJob` builds eight constant-buffer lists and calls `sub_0ab49a0`.
  * `sub_0ab49a0` is the draw loop. It binds render-target sets by pass and mode, then calls each
    drawable's slot 0 with `key >> 58`.
* **Cubemaps.** `sub_0ab4c80` registers the backgrounds' cubemaps, sorts them by the float at
  +0xb8 of the entry's `m_pos` object, then draws them (`sub_0ac70f0`).
* **std::sort.** There are two instantiations over (page table, 64-bit index) iterators:
  * 0xab51b0..0xab6880: deform entries, comparator 0xab2ef0;
  * 0xab6b20..0xab85b0: cubemap references, comparator 0xab5030.

  They are written as one file-local template set (`Sr_Sort` and friends) with the Dinkumware
  structure (INFERRED). The control flow and constants (32, 40, the 1.5 log2 N budget) were checked
  against the image. The markers use the mangled names.
* **Not reconstructed (released):** `sub_0ab33a0` (5626 bytes, 20 callers). It is the scene draw-list
  build and render, using AddDrawables, the radix sort and three `sub_0ab49a0` calls.
* **Unresolved:**
  * the types of the frame data (`Unk_SceneRenderFrame` +0xf0 settings, bytes +0xa6 / +0xa7);
  * the job owner (+0x610 / +0x618 floats);
  * `g_1525fb0` (the unread `this` of `sub_0ab49a0`);
  * the deform object class;
  * the role of the `sub_0b63030` argument block.
* **Shared-header changes** (`unk/render.h`, render-23 section, appended): declarations of
  * `Unk_ComputeQueueMgr::MapComputeQueue` / `UnmapComputeQueue` and `g_1a53a70`;
  * `sub_0b2d280`, `sub_0b2d450`, `sub_0b2bc30`, `sub_0b2bc50`, `sub_0b2bdf0` (ndgi-orbis.cpp);
  * `sub_0b77ae0`, `sub_0b77d30`, `sub_0b77f40`, `sub_0b77ff0`, `sub_0b74520` (mesh.cpp);
  * `sub_0b63b20` (const-buffer-mgr.cpp);
  * `sub_0ab2170`, `sub_0ab2f00` and `Unk_LutScaleBias`.
* **Proposals:**
  * Move the `Unk_ComputeQueueMgr` class from compute-queue-mgr.cpp into `unk/render.h`.
  * `sub_0b77ff0` receives a second argument (rsi) from both callers here and never reads it.
  * `sub_0ac7840` (empty) receives five arguments here.
  * render.h describes `sub_0ab33a0` as "TU 1250 (render-view)"; it is in this TU.

## Post shading, post geometry, shadow frustum (render-26)

Files: `post/post-shading-win.cpp` (TU 1336), `post/post-geometry.cpp` (TU 1340),
`shadowing/shadow-frustum.cpp` (TU 1344).

* **Render-globals block `g_1a75f30`** (post-shading view): +0x5f0..+0x600, +0x6b8..+0x6e0 are
  per-pass constant allocators; +0x7d0 is the shader-record table (0x1158 bytes) filled by
  `sub_0b86960` from two .data tables, `g_1a767c0` (0xa1 compute shaders: slot, name id) and
  `g_1a76ce0` (0xb8 vs/gs/ps records). +0x7e0..+0x7f8 hold four debug textures loaded by file name
  (film grain, flashlight gobo, flashlight alpha colour, textured fog); +0x7e8/+0x7f0 are
  `Unk_LoadedTexture*`.
* **Render-target manager `g_17a1290`** is read through `Unk_RenderTargetMgr` (colour, depth and
  target-set arrays); the passes bind target sets 0x5c, 151/152, 57 and depth views 0/1/2/12/0x16.
* `UpdatePostProcessingCsConst` (0xb88550, string evidence) asserts
  `displaySize.m_w % 16 == 0`.
* `sub_0b89a50` reads constant lane 0x30 back from the upload block before writing it; kept
  (UNRESOLVED whether intended).
* **Post geometry:** `sub_0b933c0` creates three raw buffers (0xc0000, 0xc0000, 0x8000 bytes), the
  unit box and two spheres (10x20, 180 and 45 degrees). `sub_0b93730` is the per-item compute pass.
* **Shadow frustum:** `sub_0b98b60` clips the eight corners written by view-frustum.cpp as six
  quads by every frustum plane (`Unk_ShadowWork`: vertices at +0, face pool at +0x1000, clip
  context at +0x1180, reused as the edge list). It then drops back faces (inlined 0xb98430,
  0xb98550) and rebuilds the frustum in `sub_0b98590`: plane 0 kept, one plane per face, one per
  silhouette edge through the light direction (+0x270 set) or position. Planes are stored before
  the 36-plane limit is tested, as in the image. `sub_0b98fb0` (no callers) builds 16 debug lines.
* **Shared-header changes (`unk/render.h`, render-26 section):** declarations for the functions
  above, `Unk_PostCsName`, `Unk_PostShaderName`, `Unk_PostShaderRecord`, `Unk_ShadowWork`,
  `Unk_DebugLineVertex`, `g_1a767c0`, `g_1a76ce0`, `g_1a75af0`, `g_181a770`, `g_153d9f0`,
  `g_153d9d0`, `sub_0b84df0`, `sub_0abb430`, `CreateSphere`.
* **Left open:** 0xb8aa00 (TU 1336); CreateSphere (TU 1340). CutTriangleListByClipPlane and
  0xb99860 (TU 1344) were added by render-46 (see below).
* **render-46 (TU 1336):** 0xb858e0 creates 61 constant buffers (+0x508..+0x6f0, memory context
  0xf) and eight `Unk_PostBuffer` objects (+0x700..+0x718 and +0x770..+0x788, sizes summed into
  +0x880; the first three filled from a 0x4000-byte zeroed block that is never freed); 0xb889a0
  releases them (but not the +0x6d0..+0x6e0 allocators). 0xb87790 builds the 0x180-byte constant
  block of the post pass and keeps four TU statics (two random values refreshed every
  s+0xdfc calls, a counter, and a bouncing accumulator 0x1a76cd4 stepped by .data 0x15383f8 = 50).
  0xb8aa00 is the TU's static initialiser: it copies 0x508 + 0xb80 bytes of rodata into
  `g_1a767c0` / `g_1a76ce0`; not reconstructed because the body would be a verbatim data table
  (no-game-material rule). Shared headers: `sub_0ae08a0` and `sub_0b87790` (render-46 section of
  `unk/render.h`), `exp2f` (`compat/math.h`).
* **render-46 (TU 1344, shadow-frustum.cpp now complete, 19 of 19):** CutTriangleListByClipPlane
  0xb96830 clips an indexed triangle list by the plane stored in each vertex's w (inside: w >= 0),
  appends two crossing vertices per cut triangle and closes the cut with a fan around their average
  (w = 1, projected onto the given plane); the capacity asserts (lines 154/155) are only checked when
  vertices were added. No direct callers. 0xb99860 builds the orthographic shadow camera around eight
  frustum corners (callers 0xb9b630 and rain-mgr 0xc0f680): light-space box, optional per-cascade
  cache `Unk_ShadowSnapCache` (0x70 bytes; g_181a770 +0x151 keeps a 1.2x grown box while the new box
  fits, else half extents kept within [0.8, 0.98] and the centre snapped to whole texels), square box
  unless g_181a770 +0x3a4, then m_000 / m_040 / m_080 / m_0c0, the camera-relative matrix at +0x1c0
  and the corners transformed in place. Declarations in the render-46 section of `unk/render.h`.
* **render-46 (TU 1325, meshraycaster.cpp):** ProcessRayCasts 0xb5c090 added (`m_d20` result count
  and `m_11d8` counter added to `Unk_MeshRayCast`). CastRequestedRays 0xb5ce60 (9.9 KB) was released
  unreconstructed; the reason is in the file header. Second look (render-46): its callees are now
  reconstructed, but the roughly 160 fields it reads are still not laid out, so it stays open.

### ndgi-orbis-device.cpp: render-21 additions

* **Done (78, status reconstructed / compiles):** view, buffer and texture helpers 0xb41010-0xb43fe0
  (GetVSharp, GetVSharpAsReadOnly, CreateDepthSurface 0xb42c00, RW buffer creation 0xb41750, ...),
  0xb3de10 (3D mip size sum), 0xb3f960, 0xb43570 (buffer release with MB statistics), 0xb436b0
  ("Unique Copy"), and the inlined `ndgi-orbis-mem-allocator.h` page allocator as a file-local
  template `Unk_OrbisMemAllocator<kPageShift>` (14 = vt_14f07f0 / g_19b3a00, 8 = vt_14f08e0 /
  g_19b8770) over a non-template base for the shared slots +0x40 / +0x70: destructors, slots
  +0x38..+0xd0 including 0xb346e0 (+0x98), DelayedClearPages 0xb48dc0 and 0xb48c00.
  Build (modern clang, whole file): MATCH 36, MATCH* 11, MISMATCH 196; with clang 3.8.1: 52 / 57 / 134.
* **Shared headers:** gnmx.h (render-21 block: sub_0e073b0, sub_0e08db0, sub_0e081a0, interface only);
  render.h (render-21 block: sub_0b2de20, sub_0b2de60, sub_0b2dea0 as defined in ndgi-orbis.cpp).
* **Released:** 0xb3ac80 (needs `Unk_SubmitQueue`, like 0xb3d630); allocator slot +0x50
  (0xb440a0 / 0xb466b0, base slot declared `void vf_50()`); static initialiser 0xb48ed0
  (g_19b3a00 is `uint8_t[]` in render.h); 0xb3aa70, 0xb3d750 (WaitOnContextDone) and ten other
  mid-size functions not started.  Still open: Free 0xb440c0 / 0xb466d0, AllocateImp 0xb444e0 /
  0xb46a30, 0xb44a40 / 0xb46fe0, 0xb45740 / 0xb47ce0, Compact 0xb398a0, init 0xb3ae90.
* **Proposals:**
  * 0xb410f0, 0xb419a0, 0xb41e70, 0xb423c0, 0xb42b60, 0xb43a10 return bool (al) but render.h
    declares uint32_t (marked UNRESOLVED in the source).
  * `sub_0b436b0` size argument is 64-bit (ndlib-fx.h says uint32_t); `sub_0b43d30` count is 64-bit.
  * `sub_0b430f0` 6th parameter is uint8_t (dynamic-buffer.cpp local declaration says U32).
  * Base allocator (allocator-pool.h) slot +0x50 should be
    `void* vf_50(U32 size, U32 align, const char* file, int line, const char* func)` (try-allocate).
  * Type g_19b3a00 / g_19b8770 as the allocator objects so 0xb48ed0 can be written; the allocator
    template would then move to render.h.
  * `sub_0b41750` could be named after its assert function (string-evidence) once confirmed.
  * render.h declares `sub_0b43570` twice.

## ngen/mesh.cpp and mesh-gpu-inst.cpp additions (TUs 1330, 1319; render-25)

mesh.cpp, 13 functions: wind dispatch 0xb6fb20 (assert 'Deform'), source mesh init 0xb6fe30,
RecomputeNormalsUpdate 0xb744a0 / WindUpdate 0xb744e0 (assert function strings), sub-mesh draw
0xb752a0, debug visualisation 0xb753d0 (switch on g_1526120 +0x98), the sub-mesh drawable vf_00
0xb757d0, deferred commands 0xb77080 (blend), AddSkinningDeformer 0xb771e0 (string-evidence),
0xb77410 (recompute normals), 0xb77570 (wind), 0xb776c0 (command scheduling) and 0xb782e0
(bounding sphere test whose result is unused).  The command classes, page table and
Unk_MeshDebugCb were moved above their first use.

mesh-gpu-inst.cpp: UpdateInstanceStructuredBuffers 0xb527f0 and UpdateConstants 0xb538d0.

Shared-header changes: render.h `UpdateInstanceStructuredBuffers` bool -> void (0xb527f0 leaves
rax unset; no caller reads it); appended render-25 block (g_15383c6, sub_0b6b000,
Unk_NgenPlaneSet moved from mesh.cpp, sub_0b79850, g_14f0dd0 semantic-name table).
corelib-memory.h: `operator new(size, ctx, align)` 0xc81270.

Still open in mesh.cpp (released): 0xb6d9f0 (skinning model create), 0xb704d0, 0xb71a20, 0xb720a0,
0xb72ab0, 0xb74860, 0xb75b90, 0xb76570, 0xb78460, 0xb78e50 with its thunk 0xb79830
(Unk_NgenMesh::vf_10; render.h declares it without arguments but the code takes more, including a
bool in cl: the declaration must change when it is reconstructed), 0xb79a20.  mesh-gpu-inst.cpp:
0xb50600.

Proposals: Unk_NgenMesh fields +0x130 / +0x138 (labels), +0xb8 / +0xc4 (read by UpdateConstants)
are accessed through casts and belong in render.h; Unk_NgenMesh270 +0x10 / +0x28 / +0x30 should be
typed as in the file-local Unk_NgenSrcMesh; a declaration for the caller of 0xb752a0, 0xc46900.

## HUD quads, nd-hud, material tables, select-geo menu: second batches (TUs 1290, 1289, 1294, 1277; render-29)

Reconstructed (all compile; MISMATCH unless noted, none behaviour-verified):

* `gui/hud-quad.cpp` (13): builders 0xaf8210..0xaf86a0 (0xaf8420 rotates the corners with
  `_FSin`), 0xaf95a0, 0xaf9970, 0xaf9ab0, 0xaf9d60, the nine-slice drawer 0xaf9f30, 0xafa380,
  0xafa3f0 and the static initialiser 0xafa480.  The project compiler folds that initialiser into
  `.data`, so its marker is UNMAPPED.  Clip rectangle and flag `g_181e630` / `g_181e640` are
  extern.  Begin_Actual 0xaf8810, 0xaf8d40 and End_Actual 0xaf90f0 were released.
* `gui/nd-hud.cpp` (6): 0xaf5a10 (text box measure; the clamp value is 999.0f, bits 0x4479c000),
  0xaf69d0, 0xaf6c00, 0xaf6de0, 0xaf6fc0, 0xaf78c0 (sprite quads, `Unk_NdHudSprite`, 0x54
  bytes).  0xaf5010, 0xaf5570 and 0xaf7260 were released.
* `interface/material-table.cpp` (11): all the remaining functions.  The TU is complete.
  MaterialParamTableCb keeps an original list-insert bug (commented there).
* `dev/menu-selectgeo.cpp` (6): 0xae3aa0, 0xae3d50, 0xae3e70, 0xae4010, 0xae4290, 0xae4a10.
  The inline helpers are GetCollection (bg-geometry.h, lines 0x43 const / 0x49), GetMutableFlags
  (background.h line 0xb5, which asserts *outside* render-frame jobs) and SetInstanceFlags (this
  file, line 0x4d: instance byte +0xb2).  The collection flag byte is at +0xd0.  The selection
  settings are the ints at `g_1526120` +0x20..+0x44.  0xae2e60, 0xae3480, 0xae43b0 and 0xae4bd0
  were released.

Shared headers: appended render-29 blocks to `unk/render.h`, `unk/script.h` (`sub_0bbb8e0`,
`g_1a7ee60`) and `unk/level.h` (a 4-argument `sub_0a29e90` overload; the int-item handler takes a
value in edx and returns an int [abi]).

Proposals (not made; owners please review):
* `sub_0afeee0` takes 3 arguments (the third is a uint64_t key).  The 2-argument declaration near
  render.h:4418 and its caller in material.cpp need the third argument.
* ndlib-gui.h `sub_0af90f0`: the 4th argument is a pointer, not a uint32_t [V 0xaf910e].  An
  overload was added in render.h.
* `level.h` `sub_0a29e90(it, msg)`: the real prototype is (it, msg, value) returning I32.  Merge it
  with the overload.
* nd-hud.cpp (render-8) sub_0af5f40 / sub_0af6200 / sub_0af6470 write 1000.0f.  The binary
  stores 0x4479c000 = 999.0f.
* Merge the views Mt_Entry / Unk_MaterialTableEntry / Unk_TextureCollectionSet (0x28 bytes).
  Unk_MaterialTable +0x00 is an "owns" bool.  level.cpp has ad-hoc decls of
  sub_0afdd60(void*) and sub_0aff100.

## interface/fg-instance.cpp and particle/ngen/particle-engine.cpp (TUs 1293, 1334; render-24)

**fg-instance.cpp** (TU 1293, 34 functions, `src/shared/ndlib/render/interface/fg-instance.cpp`).
Foreground mesh instance (`Unk_FgInstance`, 0x3f0 bytes): a file-local view `Unk_FgInstView` gives
the layout: +0x000 mesh instance data (0x170, `Unk_FgMeshInstData`), +0x170 four per-frame copies
(selected by the frame counter & 3: `GetMeshInstanceData`, assert lines 0xaf / 0xbf), +0x190 mesh
data, +0x198 flags (0x10: has PM instance parameters), +0x1a0 `Unk_NgenMesh`, +0x390
`Unk_CBufferPool`, +0x3d8 array freed with delete[].  Material swaps (max 0x40, by name or id),
listen-mode / highlight parameters in the 0x330-byte shader parameter block, sub-mesh visibility
(max 0x100), blend weights and probe-joint transforms.  Allocations use the pool `g_181e660`
(defined here).  Original quirks kept: sub_0afc6d0 reads slot 3 past the 0x330 block;
SetProbeJointTransform stores after its failing assert; Init clears +0x128 without freeing.
Build with clang 3.8.1: MATCH 1, MATCH* 5, MISMATCH 28 (remaining differences: register choice,
trap-unreachable `ud2`, xor/int 0x41 ordering).

**particle-engine.cpp** (TU 1334, 22 functions, `src/shared/ndlib/render/particle/ngen/particle-engine.cpp`).
The engine object `Unk_PartEngine` (unk/particle-ngen.h, render-24 section) owns two 1 MB block data
buffers used alternately, three `Unk_PartBlockBuffer` headers and the frame counter.  `SpawnEffect`
bump-allocates a 0xa0-byte block (magic 0xb10cb10c at +0x10, one 0x70-byte particle) with a CAS
loop and stores the emitter locator relative to two parent spaces chosen by bytes +0x4c / +0x4d of
the definition (1 parent space, 2 world locator, else identity).  sub_0b83be0 builds the 0x330-byte
GlobalParams each frame: flags word +0x04, frame +0x08, self pointer +0x50, the 5 setup inputs, the
update / copy-for-render inputs and the job table (13 counters at 0, arguments 0..14 created with
the initial values 1,1,1,1,1,2,2,1,1,1,1,2,4,2 and arg 14 = the engine's frame counter).
`KickGameUpdateJob` queues setup job type 0 plus a wait declaration (assert `jobsAdded == 2`).
sub_0b84760 is `AssertJobsNotRunning` (counters 0..4 = SetupPreupdate, Preupdate, SetupUpdate,
Update, CopyForRender).  sub_0b849c0 / sub_0b84a00 are the C1 / C2 copies of the
`Unk_PartBlockIter` constructor.  Build with clang 3.8.1: MATCH 4, MATCH* 5, MISMATCH 13.

Proposals (owners' headers not edited):
* `GlobalParams` (o55-rpart-2): declare +0x04 as a u32 flags word (bits 0x2, 0x4, 0x8, 0x10, 0x20,
  0x40, 0x100, 0x200, 0x400, 0x800, 0x1000 set in sub_0b83be0), +0x08 int64 frame, +0x10 bool,
  +0x50 self pointer, and +0x2f8 u32 / +0x300 pointer / +0x308 u32 / +0x310 pointer / +0x318
  settings / +0x320 u32 (these lie past the declared m_entries[1]).  `Unk_PartJobTable::m_arrayArgs`
  hold `Unk_JobHandle*` (created by sub_0c6a5e0), not plain integers.
* `Unk_PartDef`: +0x04 u16, +0x4a u16 seed, +0x4c / +0x4d u8 parent-space modes, +0x131 u8 field
  count, +0x190 float.  `Unk_ParticleInst`: +0x14 u32 birth frame, +0x110 Locator.
  `Unk_PartUpdateParams`: +0x00 view vectors, +0x20 / +0x28 block buffers, +0x30 counter pointer.
  `Unk_PartBlock`: +0x10 u32 magic 0xb10cb10c, +0x18 u32 from Unk_PartDef::field_20, +0x28 u16 seed.
  Both TUs reach these through byte-offset accessors until then.
* unk/level.h `Unk_GameIface::vf_48` returns bool (sub_0b83be0 uses al); particle-engine.cpp calls
  the slot through the vtable directly.
* unk/foreground.h (render-1): move the `Unk_FgInstView` layout into `Unk_FgInstance`; render.h
  `sub_0afb220` 4th parameter is `const char* prototypeName`, not uint64_t.  nd-game-object.cpp has
  ad-hoc `void*` declarations of several fg-instance functions that render.h now declares.

## ngen: const-buffer-mgr, material, meshraycaster second pass (TUs 1328, 1329, 1325; render-28)

* **const-buffer-mgr.cpp (12 added; TU complete).** Registry of constant-buffer descriptions:
  0xb63c70 registers one (splash-table lookup, used-bitmap free-slot search; when no slot is free the
  index is -1 and is used anyway, original bug kept), 0xb648a0 / 0xb64bd0 adjust and release reference
  counts, 0xb642b0 is `Unk_SplashTable<12>::Insert` (body copied from object-cache.cpp; proposal: move
  the template body into render.h). 0xb65320..0xb65b60 manage the pool list `Unk_1a75690`.
* **material.cpp (13 added; 78 of 79).** 0xb68830 counts type-1 texture slots (the count that
  0xb68d80 fills). 0xb6a460 / 0xb6a7b0 are the vertex 'Apply' pair: vertex streams via
  PrepareVertexStreams ('vertexBuffers[i].HasValidData()'), or V#s per attribute semantic, with the
  shared error stream for empty slots. 0xb6b770 builds a material from an instance. Its vertex-blob
  path buffer shares a stack slot with the pass it clears before reading the path (block-scoped
  buffers outlive their scope; original bug kept). `m_61` is set when a define starts with
  "ND_WATER". 0xb6c0e0 fills 32 pass slots from the table g_14f1a10 (0x22 entries: technique,
  instanced technique, pass name, slot). The shader pool (shader-pool.h) has two cache-entry types
  per side, and the static initialiser sets the default draw state g_1a75730.
  0xb66700 (Initialize, 5.6 KB) is still open.
* **meshraycaster.cpp (4 added).** A cast is 0x11e0 bytes; there are seven of them at impl+0x10. Each
  holds the impl pointer, the render-frame params, the ray count, 16 request copies (+0x20), the
  named GPU buffers (+0xd50..+0xdc0), the job counter (+0xdc8) and 16 results of 0x40 bytes
  (+0xdd0). The implementation is 0x18310 bytes; its layout is in the file's overlay.
  CastRayAgainstPrimitiveTree transforms the segment by the affine inverse of the level locator
  (the same sequence as render-camera.cpp) and calls kd-tree vtable slot 3. 0xb5c090 was added
  later by render-46; 0xb5ce60 is still open.
* **Declaration conflicts (proposals, not changed):**
  * render.h declares sub_0b3aa30 / sub_0b3aa40 differently from their definitions in
    ndgi-orbis-device.cpp.
  * sub_0b65840 has two overloads.
  * sub_0b64580 should return void.
  * sub_0b2a760 is called with a seventh stack argument.
  * sub_0b6c0e0's second argument and sub_0b6b770's third argument are bools.
  * sub_0b5b750 returns true.

## texture-mgr updates, render-camera update, interactive-background elements (TUs 1298, 1240, 1236; render-27)

- `texture-mgr.cpp`: `sub_0b07090` (Update0), `sub_0b07a90` ('Update1', assert function name) and
  `Update2`.  All three run the loading commands, update the animated textures and rebuild the
  slot order.  They count the recent slots with a requested high mip (`m_d14c0`).  When the free
  texture memory is short they drop high mips (`sub_0b06970`), and they keep doing so for 5
  frames (`m_116028`).  Update0 queues up to 128 requests in slot order (`AddRequests`, flag =
  slot not used in the last 120 frames).  Update1 / Update2 use dictionary order (`m_60`,
  'unifiedIndex') with `AddPresortedRequests`, up to 32.  Update2 takes the recent slots first
  (flag 0), then all of them (flag 1).  It limits the requests to the free space in the
  streamer queue and skips dictionary generations with 0x4000 or more entries.  Proposals:
  - `UnguardedTryAddReference` returns the old reference count (eax is tested).  Its
    declaration should be `int32_t`; for now a file-local wrapper reads the count before the
    call.
  - Declare `+0x101510` (requests enabled, byte) in `Unk_TextureMgr`.
  - `m_109bf8[2]` is the cursor where the request scan resumes.
- `render-camera.cpp`: `sub_0aa8850` (update).  Matrices: `+0x000` camera to world, `+0x040`
  its inverse, `+0x080` projection, `+0x0c0` world to clip, `+0x100` world to clip with
  infinite far, `+0x140` the infinite-far projection.  `+0x180` is camera to world relative
  to the frame camera's position (`sub_09b1f00() +0xd8`), and `+0x1c0` its inverse times the
  projection.  When `m_271` is set, a jitter from `g_181a770 +0x6ac/+0x6b0` scaled by
  `g_179f820 +0x58/+0x04` is applied, and `m_272` negates it.  Proposal: declare
  `m_100/m_140/m_180/m_1c0` in `pad_100`.
- `interactive-background.cpp`: `sub_0aa0800` (element refresh of the `+0x4120` list, a
  file-local view `IB_Element`).  Proposal: rename the `Unk_IbgBillboard` members and declare
  the prototype fields `+0x10` (element set: count `+0x20`, 7 floats per element `+0x28`),
  `+0x20` (sphere), `+0xe0` (matrices) and `+0x100` (hit count).
- Released: `sub_0aab570` (mirrored camera with an off-axis projection fitted to four
  points), `sub_0aac1a0`, `sub_0aa0ff0`, `sub_0aa24e0` and `LoginLevel`.  These are large SIMD
  bodies or depend on many unresolved structures, and did not fit in this session.

## ngen/json-mesh.cpp (TU 1442, render-22, part 2: 150 functions)

Continues render-5's part 1. 256 of 259 functions are now in the file. Open: the sub-mesh parser
constructor 0xc2b090 (9.8 KB), its StructEnd 0xc2d750 (depends on that layout) and
`Unk_Jm14f2f78::Finalize` 0xc30e70 (vertex weights, called by 0xc2d750).

**Classes** (named `Unk_Jm<vtable>`, the slot-0 address minus 0x10; the predecessor's
`Unk_Jm_c31790` / `c33b50` / `c36350` / `c36f90` names are kept):
* Prototype `Unk_Jm_c31790` (0x1028): 10 keys, embedded wrinkle-binding arrays (`Unk_Jm14f3518`,
  element `Unk_Jm14f3558`) and wrinkle sets (`Unk_Jm14f35b0`, element `Unk_Jm14f35f0`), flags
  parser `Unk_Jm14f3648` (14 `k...` booleans), sub-mesh name list `Unk_Jm14f36a0`.
* Instance `Unk_Jm_c33b50` (0x410): flags `Unk_Jm14f3780` (the `kNo...` flags are stored inverted),
  4x4 transform `Unk_Jm14f37d8`, bones `Unk_Jm14f3810`, instance sub-mesh `Unk_Jm14f3870` (0xdd0).
  The `ModFlags` parser `Unk_Jm14f3110` (0x440) is built by 0xc2ea90. The DB calls 0xc2ea90
  `SetBoolParser` after the inlined helper's assert; in source it is the constructor (`C2`).
* Textures `Unk_Jm_c36350` with input textures `Unk_Jm14f3a18`/`Unk_Jm14f3a58`; material instance
  `Unk_Jm_c36f90` with features, parameters (`Unk_Jm14f3b90`, slot 0 ICF-folded into
  `StructParser::OnData`; value parser `Unk_Jm14f3bc8`) and texture slots `Unk_Jm14f3c10`.
* Adjacency `Unk_Jm14f3400` (0x408): four `Unk_JmIntArray<0>`. The key-to-field map of
  `Unk_JmAdjInfo` is now known: +8 Adjacencies, +0x10 Valences, +0x18 Offsets, +0x20 Mask.
* Effect file: `ParseEffect` (0xc29ce0) with techniques (`Unk_Jm14f3d00`), blend
  (`Unk_Jm14f3d58`), depth (`Unk_Jm14f3de8`), stages (`Unk_Jm14f3e40`), constant buffers, constants,
  samplers, texture bindings and vertex attributes. The records are file-local (`Unk_JmFx*`).
* Result records are file-local views (`Unk_JmProtoRec`, `Unk_JmInstRec`, `Unk_JmInstSubRec`,
  `Unk_JmTexRec`, `Unk_JmMatRec`) over the unk/render.h types, marked INFERRED.
  Proposal: reconcile them with `Unk_GeoDescGeom` / `Inst` / `InstSub` / `Texture` / `MatInst`.

**Corrections to part 1:**
* `Unk_JmGeoCounts::m_10` is two ints: +0x10 is the texture-slot counter
  [N m_currTexture], +0x14 the instance sub-mesh counter.
* `Unk_Jm14f3980` (Textures) field map: m_20 is the table (`&desc->m_40`, [N m_ppArray]) and
  m_28 the count (`&desc->m_38`), evidence 0xc2a9c9..0xc2aa06. The constructor argument order
  is kept.
* Size comments: `Unk_Jm14f3338` is 0x28 bytes and `Unk_JmStreamParser` 0x490.
* `Unk_JmBoolTarget` got constructors (default m_18 = 1 [V 0xc2ea90]).

**Original bugs kept:**
* The wrinkle-set constructor adds 11 integer keys, then `SetKeys({WrinkleSetName})` restarts
  the list, so only that key is reachable.
* The ModFlags constructor makes a 9th `SetBoolParser` call for 8 parsers: the assert fires and
  the write goes past the object.
* The bones `ArrayBegin` asserts `m_numBones > 0`, but `m_numBones` is set only in StructEnd.
* Material parameter values are written through a pointer this TU never allocates.
* The vertex attribute `Index` and `SemanticIndex` keys write the same field.
* The adjacency table sizes are references bound when the parser is constructed.
* `ParseGeometryAlt` never frees the DOM and always returns false.

**Build (default clang)** for the 150 functions: MATCH 26, MATCH* 1, MISMATCH 123.
`check`: no errors from this file.

## particle: node state, ribbon and quad additions (TUs 1464, 1467, 1468; render-32)

6 more functions:

* `particle/particle-node-state.cpp`: `UpdateFieldState` 0xc57cc0, 0xc58e00 and 0xc59390 (7 of 7).
* `particle/ngen/particle-make-ribbon.cpp`: 0xc5e0c0 (link geometry) and 0xc5e6d0 (link colour) (13 of 15).
* `particle/ngen/particle-make-quad.cpp`: 0xc60b90 (flipbook uv) (13 of 14).

Field node state:

* The evaluation context is 0x28 bytes: +0x00 `(frame - start) / 300`, +0x04 bits 36..47 of the instance
  word +0x18 over 300, +0x08 zero, +0x10 instance, +0x18 definition, +0x20 seed. The new
  `Unk_PartEvalCtxView` declares it in full.
* `UpdateFieldState` reads the node through `Unk_PartFieldNodeU`. Its layout differs from
  `Unk_PartFieldNode` (the `sub_0c58b20` view): UNRESOLVED whether both are one type.
* The state holds +0x00 position, +0x10 Euler angles, +0x20 scale, +0x30 `direction` and +0x40 `axis`
  (names from the `!IsHuge(fstate->...)` asserts, lines 0xb7 and 0xb8). It also holds +0x90 / +0x94 / +0x9c /
  +0x9e (node header bytes), +0xa0..+0xdf (the inverse of the node world matrix), +0xe0 (world position) and
  +0xf0 (scale length).
* The world matrix is (Euler rotation, scaled, at the position) times the instance's world locator. The
  locator is fetched twice. It is scaled by instance +0x70..+0x78 when `m_flags & 8`. With `m_flags & 0x800`,
  the stored locators +0x110 / +0x130 replace the bound frame.
* Node byte +7 selects the space of the direction and axis: 1 parent rotation, 2 world rotation, 3 local x
  world, anything else identity.
* 0xc58e00 builds the same kind of matrix. Its space comes from definition byte +0x4d, and an unknown record
  (`Unk_PartNodeRec`) adds an offset and a rotation. 0xc59390 inverts state +0xa0 again. Neither function
  has a direct caller.

Ribbon and quad:

* 0xc5e0c0 passes its 0x98-byte `Unk_PartInstTemp` to `sub_0c61960`, which reads +0x98. This is kept with
  a cast.
* The ribbon direction is the x axis when definition byte +0x130 is 3, otherwise the y axis.
* The two positions are `pos + dir * (2 - field_16c)` and `pos - dir * field_16c`. They are also stored at
  CullJob +0x2310 / +0x2320 when GlobalParams flag 8 is set.
* 0xc5e6d0 fades both trail ends over definition +0x13c (-1 = off). Each end is a `t * 0 + (1 - t)` ramp,
  and the smaller of the two applies. Only the alpha (w) of the factor is used.
* 0xc60b90 traces the octagon uv order store by store. It matches the corner order of `sub_0c603c0`. The
  8-vertex box gets the octagon uvs too.

Shared-header changes (`unk/particle-ngen.h`, appended render-32 blocks only):

* `Unk_PartEvalCtxView`, `Unk_PartNodeRec`, `Unk_PartFieldNodeU`.
* Accessors `UnkP_InstStartFrame` / `UnkP_InstFrameWord` / `UnkP_InstScale` / `UnkP_InstParentLoc` /
  `UnkP_DefSpaceMode`.
* Declarations of 0xc58e00 and 0xc59390.

Proposals (for the header owner):

* `Unk_PartEvalCtx`: adopt the full layout.
* `Unk_ParticleInst`: add +0x14, +0x18, +0x70 and the Locator at +0x110.
* `Unk_PartFieldState`: name +0x30 / +0x40 `direction` / `axis` and declare them as vectors.
* `Unk_PartDef`: add +0x130 (byte) and +0x13c (float).
* `CullJob`: add +0x2310 / +0x2320.

Released (not reconstructed):

* `DrawParticleBatch` 0xc463b0 and 0xc46900 (particle-build.cpp). They draw through about 20 ndgi and
  mesh.cpp callees: `sub_0b752a0`'s argument types are local to mesh.cpp, and `sub_0b77c20` and `sub_0b781e0`
  are undeclared.
* The trail walkers 0xc5cd80 and 0xc5d9d0.
* `BuildStateless` 0xc5f4e0.

Build results: every function is MISMATCH, with both the default compiler and clang 3.8.1. With clang 3.8.1:

* 0xc5e6d0 is 957 bytes against 962, and 0xc5e0c0 is 1282 against 1290. Both differ in registers and stack
  slots.
* `UpdateFieldState` is 3287 bytes against 3672, with the same 30 calls.

## frustum-corners, lightenv-mgr, render-target-mgr, cubemap-set, screen-shot, vis-probe, scene-view (TUs 1273, 1309, 1253, 1259, 1350, 1271, 1246; render-30)

* scene-view.cpp: `SetReflectionInfo` (0xab0c80) and `sub_0ab1140` (view initialise: frustum by
  view kind 0..7, viewport constants 0x380 bytes, `m_18` from g_181a770 +0x384 / +0x388). The
  file is complete.
* vis-probe.cpp: `sub_0adc2b0` (probe positions, near offset, 1.25 radius clamp) and
  `Unk_VisBitsSet::CreateVisBits`. Complete. `Unk_VisProbeParams` stays a 0x20-byte array
  (background.cpp reads it raw); vis-probe.cpp reads its two vectors through `Vp_Vec`.
* lightenv-mgr.cpp: `sub_0b24d30`, `BatchLightProbeQueries`, `CollectLightTreeNodeInfoStructure`
  (32 probe-tree slots `Unk_ProbeTree`, 0x60 bytes, at `Unk_LightEnvMgr` +0x4040).
  Open: CreateLightListBasingOnLightTable, sub_0b23530, sub_0b23b50.
* render-target-mgr.cpp: complete. `sub_0abf690` is a straight table of the 159 target sets
  (set 2's depth target chosen by g_181a770[0x7d0], set 0x2e by [0x219]); `sub_0abf090`
  creates the fixed-size targets 0x4f..0x70 and fills `m_7a44..m_7a58`.
* cubemap-set.cpp: sub_0ac6010, sub_0ac66f0, sub_0ac6890 (Login), sub_0ac6fc0. Open: sub_0ac6b90,
  sub_0ac70f0 (SIMD).
* screen-shot.cpp: complete. `CameraControlScreenShot` members start in CameraControl's tail
  padding (+0x1cc); vf_188 / sub_0ba2080 aim at a point in front of render camera 0 and vf_1b8
  places the camera for hi-res tile `g_1a7b960.m_0c`. `sub_0ba2d00` is the GPU read-back;
  sub_0b30560 / sub_0b30850 / sub_0b32ac0 are empty in this build.
* frustum-corners.cpp: sub_0addd00, sub_0ade080, sub_0aded00, sub_0adef80. Open: sub_0ade2c0,
  sub_0adf0b0, CreateOutlinePolygon.

## ndgi/ndgi-orbis-device.cpp: render-33 additions (TU 1313)

* **Done (11, status reconstructed / compiles):** 0xb3aa70 (prepares the 'prep-device-render-ctxt'
  context and submits it through 0xb3ac80), WaitOnContextDone 0xb3d750 (string-evidence; 2 s
  timeout, restarted after each GPU stall; stores the GPU clock from sub_0e09220), the device
  initialisation 0xb3ae90 (end of the file; keeps the render.h prototype `bool (uint8_t, void*)`,
  neither argument read), and the page allocator's Free (slot +0x58: 0xb440c0 / 0xb466d0),
  AllocateImp (0xb444e0 / 0xb46a30) and page-range helpers 0xb44a40 / 0xb46fe0 (mark used) and
  0xb45740 / 0xb47ce0 (mark free).
* **Allocator layout (ndgi-orbis-mem-allocator.h, file-local):** +0x60 free pages and +0x68
  high-water mark of used pages are full 64-bit fields (the earlier 18-bit bit-field came from
  the compiler's mask in vf_98); +0x70 is a flag set by every free and tested by Compact.
  m_pageUsed starts at +0x520 and has three parts: an "any page used" bit per block (+0x520), a
  "all pages used" bit per block (+0x548 / +0x560), and one bit per page (+0x570 / +0x5a0;
  0x480 / 0x8000 words).  A block is 256 pages (16 KB allocator) or 4096 pages (256-byte
  allocator).  A plain bit array follows at +0x2970 / +0x405a0: set on every page of an
  allocation except its last, which is how Free finds the size.  The sizes add up to the
  constructor's clear (0x4850 / 0x80080 bytes).  Only `IsBitRangeAllSet` is named by the image;
  the other bit-array method names are inferred.
* **Original behaviour kept:** AllocateImp refuses a run that would end exactly at the last page
  (`page + n >= m_numPages`).  When no block with a free page is left, it reads a word far
  outside the array.  A zero-byte request traps (`int 0x41`) without calling the assert handler.
  Only the 16 KB Free searches the delayed-clear queues.
* **Build:** whole file, modern clang: MATCH 38, MATCH* 9, MISMATCH 207.  Stock clang 3.8.1:
  MATCH 54, MATCH* 55, MISMATCH 145.  All 11 new functions are MISMATCH; the differences are
  global addressing, compare operand order, and how the bit loops are vectorised or unrolled.
  0xb3ae90 is within 6 bytes of the original size.
* **Shared headers (render-33 blocks):** render.h: sub_103aac0 + `struct Unk_DrawContext`
  (defined in kernel-exception-handling-ps4.cpp, which has no header), sub_0b2d5e0 /
  sub_0b2d720 / sub_0b2d7a0 (as defined in ndgi-orbis.cpp), sceVideoOutAddFlipEvent, g_1a39188,
  `extern uint8_t g_19b8770[]`; gnmx.h: sub_0df9910, sub_0e0b970, sub_0dde960; sce-gnm.h:
  sub_0e08f80 (sceGnmDebugHardwareStatus thunk), sub_0e09220 (GPU clock in Hz).
* **Released / open:**
  * Compact 0xb398a0 (2.8 KB, released, not started).  It is Unk_OrbisMemAllocator<14>::Compact
    (`this` = g_19b3a00 by way of sub_0b39880).  It takes the spin lock at rdx (the Texture2d
    pool), runs sub_0b48c00, advances m_delayClearIndex, walks the pool tracker's 16
    sorted-index buckets (FindFirstBiggestUnder), moves texture memory with sub_0b2e770, and
    re-adds the texture under its new address.  The asserts are at lines 0x280..0x2c1.
  * Initialize 0xb3b3e0 / 0xb3bd00 (2.3 KB each, assert 'totalSize <= kMaxTotalMemory'):
    declared as a template member.
  * The FlipHandler thread 0xb3c650 and 0xb3ca90 are forward-declared in the file.  0xb3ca90 is
    still blocked on sub_0dd9a50.
  * Blocked as listed by render-21: 0xb3ac80, 0xb3d630, 0xb440a0, 0xb466b0, 0xb48ed0, 0xb385a0.
* **Proposals:**
  * sub_0b3c620 is defined as `uint32_t (void)` but 0xb3ae90 starts it as a thread entry.  It
    should be `void* (void*)`; the cast is marked UNRESOLVED.
  * Type g_19b3a00 / g_19b8770 as the allocator objects.  0xb3ae90 now casts them.

## Ambient shadows, screen-shot BMP stitch, EXR image, light-env funcs (render-34)

* **lighting/ambient-shadows.cpp (TU 1310), now 25/25.** `sub_0b26550` is the render pass that
  RenderSpecularIbl calls after `sub_0b26220`.  It runs the compute pass `sub_0b26960`, then
  renders into target set 0x44 with a blend state from `RequestBlendState(..., 8, ...,
  0x22222222)`, drawing one box per shadow volume (`sub_0b26b00`).  The volumes come from the
  frame block: a list array at +0x110 and its count at +0x840.  Last, it copies set 0x45 with
  technique 0, or blurs it with technique 0x69 and constants (1/width, 1/width, 0, 0) when
  `m_blurShadows` is set.  `sub_0b26b00` builds V = diag(scale) * R from the volume.  R is the
  three axes with w = 0 and the origin with w = 1.  It writes inverse(camera m_0c0) *
  inverse(V) and R to the constants m_240 and draws the box (`sub_0b91560`) with the transform
  V * m_0c0 and the colour (0, 1, 0, 0.33).  It keeps the redundant texture-slot store of
  `sub_0b26960`.
* **util/screen-shot-bmp.cpp (TU 1367), now 5/5.** `sub_0bb80b0` ('StitchHiResScreenShot()')
  is the hi-res BMP stitch.  There are `count` tiles, each half the display size, and side =
  (uint32_t)sqrtf(count).  The tile files `<base>hirez<N>.raw` are opened one tile row at a
  time (handle VLA).  Every 30-row band is read from each tile, converted to BGRA and written.
  Original behaviour kept: open and read results are not checked; a failed band allocation
  returns without freeing the tile buffer; the BMP height is positive (bottom-up) but the top
  tiles are written first.
* **util/exr-image.cpp (TU 1362), now 12/12.**
  * `InitializeExrImage` (0xbaf7c0, string-evidence).  It allocates the channels from an array
    of `Unk_ExrChannelDesc`, each cleared or filled as its flags say, and sorts them by name.
    The sort is the bigsort.h QuickSort, inlined; it is written as the same algorithm as the
    FactEntry instance 0x77eec0.  It then builds the chlist data and adds the standard
    attributes plus NdiGameInfo / NdiUser.
  * `sub_0bb0800`, the channel adder, converts 8 source sample types (s8, u8, s16, u16, s32 and
    u32, all normalised; half; float) to uint, half or float channels.  Half encoding
    truncates, with no denormals or NaN.
  * `sub_0bb0f80` writes a scan-line EXR: the header, the line-offset table, then one line per
    chunk, batched to the free temporary-allocator space.
  * Original behaviour kept: box2i is written as four 64-bit words (0x20 bytes).  The third
    chlist word is 1.  A negative channel origin returns at once (unsigned compare), so the
    clipping after it never runs.  Right clipping subtracts from the row padding.
  * Width and height (+0x28, +0x30) are 64-bit in every access.  The header declares them
    `uint32_t` plus padding, so the file reads them through `ExrWidth`/`ExrHeight`.
* **lighting/lightenv-funcs.cpp (TU 1440), now 11/11.**
  * `sub_0c26360` takes a sphere and accumulates the lights that reach it into a
    `Unk_LightBlend`, using `sub_0c26260` (inlined).  Three kinds of light are read.
  * Point lights use the falloff of `sub_0c26b40`.
  * Spot lights use the same falloff times clamp(scale * cos + bias, 0, 1) * powf(cos,
    dir.w).  The cosine is taken to the sphere point nearest the spot axis.
  * The weighted lights at +0x50/+0x58 are passed on unchanged.
  * `BlendLightProbe` (0xc26ef0): for each probe tree, the position is taken into the tree's
    frame (quaternion).  The sets whose bounding spheres are within the radius are collected,
    at most 256, in an aligned alloca.  The sets are double-buffered in two stack copies.  Each
    probe in range adds ((f - d) / (f + 0.01))^2 * tree weight times its nine int8 RGB
    coefficients (/127, scaled) and its visibility (/255).  The result is normalised.  Below a
    total weight of 0.01 it is replaced by a default probe table with visibility 1.
* **Build** (modern clang, all MISMATCH as expected for SIMD and loop code; status
  reconstructed / compiles):
  * ambient-shadows: MATCH 6, MATCH* 1, MISMATCH 18
  * screen-shot-bmp: MATCH* 1, MISMATCH 4
  * exr-image: MATCH 2, MISMATCH 10
  * lightenv-funcs: MATCH 1, MISMATCH 10
* **Shared headers (render-34 block at the end of render.h):**
  * `Unk_AmbientShadowVolume` / `...List` / `...Lists` and `sub_0b26b00`
  * `sub_0bb0f80`, `Unk_ExrChannelDesc`, `InitializeExrImage`
  * `sub_0c26360`
* **Proposals:**
  * Merge the +0x110/+0x840 view into `Unk_AmbientOccluderLists`.
  * Make `Unk_ExrImage::field_28/field_30` `uint64_t`.
  * Declare `Unk_ExrChannel` as `Unk_ExrChannelDesc` + data (+0x18) + pixel size (+0x20).  It
    is a file-local view now.
  * Add `Unk_LightLists` +0x50 (count) / +0x58 (array of two-vector lights).
  * Add `Unk_SpotLightRec` +0x20 / +0x24 (cone scale and bias).  Both are read through
    offset accessors now.
  * `sub_0bb0800`'s x0..y1 are signed in the code (`js`), but the header keeps `uint32_t`.
* **Released:** `sub_0c23c80` (foreground-light-env.cpp, 8268 bytes, not started).  It is the
  per-record update.  It calls `sub_0c26360` and `sub_0c26e50`, has a guarded static vector
  (0x1aa0130 from 0x1190a40), three `powf` calls and `sub_0b1eaa0`, then about 600
  instructions of 9x9 SH matrix work.

## render-31: listen-mode, draw-control, particle-renderer (second pass)

* **listen-mode.cpp (TU 1235):** render passes `sub_0a9db50` (main listen-mode pass: scene draw
  through `sub_0ab33a0`, then twelve full-screen quad passes over colour targets 128..137, each
  with a resolve), `sub_0a9e830` (depth/colour clear, eight cb views, `sub_08cd470`, resolve),
  `sub_0a9ea60` and `sub_0a9ed50` (scene draws with params from `sub_0a9f0f0`/`sub_0a9f130`).
  The cb-block arrays handed to `sub_0b63030` contain one word that no instruction writes
  (UNRESOLVED). All four MISMATCH (clang 3.8.1: within 2-8% of the original size).
* **draw-control.cpp (TU 1266):** `AddMesh` (0xacda60) and its wrapper `sub_0acda50` (passes an
  uninitialised colour: the wrapper only clears edx; MATCH), `AttachMeshAmbientOccluders`
  (0xad1360), `sub_0ad1a40` (capsule occluders from `Unk_CapsuleOccluderSet`, render.h),
  `sub_0ad1d30` (per-frame occluder rows from joint locators). AddMesh reads the mesh name
  before its NULL test in the "too many meshes" message (original bug, kept).
* **particle-renderer.cpp (TU 1333):** `sub_0b82550` (draw-record fill: flag word, mesh bounding
  sphere through the inverse mesh transform) and `sub_0b82830` (input layouts of material passes
  0 and 13, per-attribute-type format/size/alignment table). `Unk_PartRenderRecord` typed further.
* **Proposals:** (1) nd-game-object.cpp declares `sub_0ad1a40` with 3 arguments locally; the
  function takes a 4th (object +0x168 attach system) and `sub_0ad1d30`'s declaration should use
  the render.h prototypes. (2) render.h comments still call `sub_0a9db50`/`sub_0a9e830`/
  `sub_0a9ed50`/`AttachMeshAmbientOccluders` "not reconstructed"; `sub_0ab33a0` is TU 1248, not 1250.
  (3) draw-control's `Unk_AoVolumeItem` overlay is render-34's `Unk_AmbientShadowVolume`: merge.
* **Released, not started:** `UpdateStaticJobData` 0xb801a0, `sub_0b81a60`, `sub_0c4e950`,
  `sub_0c4fee0` (particle-update.cpp). `sub_0ab33a0` was not claimed.

## render-mgr.cpp second pass (TU 1231, render-36)

* **Reconstructed (12):** `sub_0a87910` (pass set 9 through the `g_173f590` object, slots
  0x20..0x30), `MergeToHiresBuffer` 0xa8e530, `Rm_FgDistanceFilter::Filter` 0xa977d0 (vtable
  `vt_14ef088`, the foreground-instance filter of BeginFrame), `GetSkyFogColor` 0xa94690,
  `sub_0a883e0` / `sub_0a887c0` (debug spheres, scale 0.3 / 0.5), `AppendAsyncComputeJobs`
  0xa8e840 (registered as 'AppendAsyncComputeJobsPass'), `sub_0a94970` (0x290-byte draw block),
  `DoLightCullingAndLocalShadowResolve` 0xa8c490, `BeginFrame` 0xa87010,
  `RenderScreenSpaceSubsurfaceScattering` 0xa8ce50, and the static initialiser `sub_0a97ac0`
  (view-data blocks of `g_1773bf0`, five 0x220-byte inline-buffer objects at `g_178b820`, the
  `loadcameralens` console command and 34 job-name records at 0x178c308). All compile; all
  MISMATCH with the modern compiler. No new names: every name used is the database name, backed by
  the job-name strings of 0xa97ac0 or assert text.
* **render.h (section "render-36"):** `Unk_173f590Obj` (slots 0..0x30), `g_173f590`, callee
  prototypes of TUs 1193, 1241, 1250, 1268, 1301, 1303, 1304, 1311, 1337, 1342, 1345, 1351, 1415,
  `g_1a93220`, `g_19b39a8`, `g_1525e08`, `g_1525ef0`, `g_1959d48`.
* **Proposals:** (1) declare the render manager's three `Unk_FgInstanceList` members (+0x98,
  +0x40a0, +0x80a8) and its frame pointer +0x10 in `Unk_177f750` (BeginFrame uses a file-local
  accessor). (2) One shared class for `g_173f590` (common-drawscript-init.cpp has a local class
  with slot 0 only). (3) The 0x290-byte pass-constants block (job +0x58/+0x70, built by
  `sub_0b95520`) is a type of its own, distinct from `Unk_ViewportConsts`; this file has a
  local `Rm_PassConsts` overlay.
* **Released, not started:** `RenderSpotShadow` 0xa8b580, `RenderOmniShadow` 0xa8be10 (both build
  an inline `Unk_RenderCamera`; omni reads a guarded static table of six cube-face bases at
  0x178c640), `RenderStandardPass` 0xa8dbb0, `sub_0a96dc0`, `sub_0a95470` (6.3 KB).
  `sub_0a8ecb0` (23 KB) was not claimed.

## render-35: renderer leftovers (TUs 1279, 1295, 1296, 1290, 1289, 1277)

Reconstructed (all compile; status reconstructed):

* **dev/render-options.cpp**: 0xaeaf10, the Unk_RenderOptions default constructor (~500 stores
  generated from the disassembly; tail calls sub_0b28670 for byte +0x42c), and its static
  initialiser 0xaebfd0 (MATCH) on g_181a770.
* **interface/texture-mgr-base.cpp**: 0xb02560 DumpCsvStats (`%s/memory_%s.csv`, asserts at lines
  0x34d / 0x34e / 0x355).  The original passes 64-bit totals to `%d` (kept, commented); the buffer
  from sub_0c811e0 is never freed.
* **interface/bg-geometry.cpp**: 0xb033b0 CreateCollections (prototype counting, assert
  `prototypeIndex >= 0` line 0x1ac) and 0xb03860 (nearest containing cubemap probe per mesh,
  0x4e0 constant block, transposed locator at +0x490).
* **gui/hud-quad.cpp**: 0xaf8810 Begin_Actual, 0xaf8d40, 0xaf90f0 End_Actual (render.h prototypes).
* **gui/nd-hud.cpp**: 0xaf5010 / 0xaf5570 (text boxes that scroll vertically: by the stick at
  g_1524a70.field_18 +0xe9c, offset kept in the file-static g_181e3d0 read as a float; or back and
  forth on the field_120 clock), 0xaf7260 (world point to HUD marker; output
  Unk_NdHudScreenMarker in the render.h render-35 section).  The file is now complete.
* **dev/menu-selectgeo.cpp**: 0xae2e60 selection refresh (selected instance at g_1526120 +0x48).

Not done, claims released: 0xac2490 / 0xac3b80 (fg-draw-mgr.cpp), 0xa985e0 (ingame-shaders.cpp),
0xb0bee0 (texture-streamer.cpp), 0xae3480 / 0xae43b0 / 0xae4bd0 (menu-selectgeo.cpp).

Proposals for other owners:

* sub_0af8810 / 0xaf8d40 / 0xaf90f0 are declared twice: ndlib-gui.h with Unk_WindowContext* first
  parameters (used by hud-draw-queue.cpp), render.h with void*.  The definitions use render.h's;
  merge them.  Unk_WindowContext +0x18 is the index stream, +0x48 the first index, +0x50 the input
  layout [V 0xaf90f0].
* sub_0b57100 is defined with 6 parameters in vertex-stream.cpp; Begin_Actual passes a seventh
  (stack, name table).  A 7-argument overload is in the render-35 section; merge.
* sub_0b6af60 argument 9 is a 32-bit count, declared void*.  sub_0b3df60 is declared uint64_t but
  used as int by DumpCsvStats.
* Stale comments in render.h: "sub_0af5010 / sub_0af5570 are not reconstructed" (nd-hud section),
  "CreateCollections (not reconstructed)", "sub_0b03860 is not reconstructed" and "hud-quad.cpp
  functions not reconstructed yet".

## render-47: menu-selectgeo.cpp and frustum-corners.cpp completed (TUs 1277, 1273)

* **dev/menu-selectgeo.cpp** (now 26 of 26): 0xae3480 builds the "Select Background" menu
  (bool items on g_1526120 +0x18..+0x1c, Disable/Enable enum items on +0x3c/+0x40/+0x44, int
  items on +0x34/+0x38) and appends "Selective Background..." to the parent menu.  0xae43b0
  (PostRenderCameraFinalized) casts a mesh ray 50 units along +z of final camera 0 whose hit
  is written into g_181a480 itself (the state doubles as Unk_SelectGeoResult through
  sub_0ae4000), formats two labels into a stack buffer that is never used, and on pad bits
  of g_1524a70.field_18 +0x900 toggles the collection's hide flag (bit 7) or takes the hit as
  the selection (bit 5).  0xae4bd0 (frame code 0x4070) draws every texture of the selected
  sub-mesh's material as 1/16 x 1/9 screen tiles with index / uid / name labels.
* **frustum-corners.cpp** (now 12 of 12): sub_0ade2c0 (corners from six planes: side edges from
  adjacent side planes, inline sub_0ade080, cut with near/far, inline sub_0ade240),
  sub_0adf0b0 (slides corners along the edges onto planes through the farthest near / far
  corner; no callers) and CreateOutlinePolygon (2-D outline from three corner tables as
  triangles against the bounding rectangle; *pCount is a float index on input and
  (index + 6n) >> 1 on output).
* Shared header: `sub_0a29d30` (enum item constructor, nd-dmenu.cpp) appended to unk/level.h.
* Stale comments for the owners of unk/render.h: sub_0ade2c0 (line ~6175) and
  CreateOutlinePolygon (line ~5239) are still marked "not reconstructed".

### render-47, second batch (cubemap-set, ingame-shaders, texture-streamer, foreground-light-env)

* **cubemap-set.cpp** (now 21 of 21): sub_0ac70f0 draws one cubemap entry.  Its arguments are
  (set, Unk_GfxContext*, const Unk_RenderViewCtx*, locator {position, quaternion}, entry).  It binds
  three textures, a sampler and three constant buffers.  When entry byte +0xbc is set it draws
  sub_0b90ca0 with rasterizer state 3.  Otherwise it draws a sub_0b91560 box with the matrix
  S*M*L*view*proj and rasterizer state 4.
* **ingame-shaders.cpp** (now 26 of 26): sub_0a985e0 is `Init` (the name comes from its assert
  text).  It sets g_178c810 when `<root>/shaders` exists and parses `shaders/src/files.json`,
  falling back to the second data root.  It counts the "Entries" items by profile, then allocates
  the four groups and the file-name table under context 0x36.  Then it fills each 0x30-byte entry
  with: file index, index within its group, file name, name (element 2 appended), name id,
  profile id, and the two strings of element 3.  This adds Igs_Entry +0x00/+0x02/+0x08/+0x1c/+0x20/+0x28
  and Igs_ShaderLib +0x00/+0x08 to the file-local types.
* **interface/texture-streamer.cpp** (now 15 of 15): UpdateStreamingState is the per-slot state
  machine.  The states are 1 reading, 2 issue, 3 done, 4 create (sub_0b3f920) and 5 abort/drain.
  The function ORs the local done set into texture manager +0x1098 under the lock at +0x14a0 and
  stores the throughput sample.  Unless some slot still has bytes left to request, it starts queued
  requests through sub_0b0b9f0.  The abort drain indexes m_ops with the raw counter, without the
  `& 7` the other paths use.  This is kept as in the machine code.
* **lighting/foreground-light-env.cpp**: sub_0c23c80 (8268 bytes) was released again without being
  reconstructed.  The file header now describes its structure for the next attempt.
* Stale comments for the owners of unk/render.h: sub_0ac70f0 (~line 1269, roles above),
  UpdateStreamingState (class declaration, "not reconstructed").  No shared header changed in this
  batch.

### render-47, third batch: gamelib/render/dev/dmenu-render.cpp (TU 910, 32 of 35)

* New file `src/shared/gamelib/render/dev/dmenu-render.cpp`.  It covers the "Rendering" and
  "Optimization" menu builders (0x8b47a0, 0x8b4910) and the item callbacks used by the big builder
  0x8b4ac0.
* It also covers three menu item classes with no RTTI (vtables 0x14e6c50 / 0x14e6cf0 / 0x14e6d90).
  Each has a D1 that tail-calls sub_0a28c60, a D0, and a slot +0x78 that tests *(item +0xc8), the last
  two combined with g_181a770 +0x73c.  These are written as functions on the item, because the class
  definitions and constructors are inlined into 0x8b4ac0.
* 0x8b2c60 initialises the render debug settings object g_16942e0 (caller common-drawscript-init.cpp).
* Also included: `$cmd::reloadshaders` (sub_0a98550), FMASetDrawFloatDepthBuffer (an assert stub,
  named from its assert string), and the static initialiser (two enum tables and the command
  registration).
* 0x8b4390 adds an SQL sample point (`insert into sample_point ...`) for the camera position in each
  background's frame.
* Left open: 0x8b4ac0 (44 KB, excluded), 0x8b2e20 (5348 bytes), 0x8bf970 (4396 bytes).
* Shared headers, each in a render-47 section:
  * level.h: `sub_0a28c60`, and the three-argument float overload `float sub_0a2bbd0(it, msg, float)`.
    The handler takes and returns xmm0; the two-argument declaration is kept for its users.
  * startup.h: `sub_0bedd20`, `sub_0beb0b0`, `sub_0beb3b0`.
  * ndlib-io.h: `Unk_SqlProxyResult` (forward declaration) and `sub_09af9b0`.
  * sfx-process.h: `sub_07219c0`.
* Proposals for their owners:
  * common-drawscript-init.cpp declares `sub_08b2c60` and `g_16942e0` with ad-hoc `extern` lines.
  * light-update.cpp does the same for `g_1694c50`.
  * Both could move to a gamelib/render header.

### render-47, fourth batch: t1ps4 game/render/gui/hud-inventory.cpp (TU 620, 13 of 28)

* New file `src/t1ps4/game/render/gui/hud-inventory.cpp`.  It covers two HUD element classes,
  `Unk_14c8050` and `Unk_14c80a8`, declared in render.h (render-47 section).  Each has a destructor,
  a D0 and an empty +0x10 slot.  The constructor of the first is 0x626de0 (0x50 bytes, allocated by
  hud.cpp); the second is constructed inline in hud.cpp.
* Also covered:
  * 0x626d10: a test on g_15f5110 +0x2fc, called by 19 game sites.
  * 0x626d30: texture aspect ratio.
  * 0x6274b0: the sprite-sheet cell drawer, called from TUs 611 and 617.
  * 0x6355d0 and 0x637930: slot-record drawing through 0x635650 (not reconstructed); the first two
    arguments of 0x635650 are never read.
  * 0x636790: an interpolation with no callers.
* Left open: five functions over 8 KB, plus ten others not reached (listed in the file header).
* Shared header: render.h render-47 section (classes, `Unk_6274b0Sheet`, `sub_0626d10`, `sub_06274b0`,
  `sub_0409f40`).
* Note for render-50 (hud.cpp): construct Unk_14c8050 with `new Unk_14c8050(pHud)`.

### render-47, fifth batch: hud-inventory.cpp continued (TU 620, 18 of 28)

* Reconstructed: 0x6275b0 `Unk_14c8050::vf_30`, 0x62e860 `DrawBuffs`, 0x635650, 0x626e30 and
  0x6282e0 `Unk_14c8050::vf_18`.  All are MISMATCH and have status reconstructed.
* vf_18 is the inventory HUD's draw.  It pushes a type-0x3040 draw-queue item and then picks a page
  drawer by the word at player object +0x24b0: DrawBuffs, 0x62c2d0, 0x62eb40, 0x631170, 0x6298f0 or
  0x628a40.  When the alpha is 0 it uses a net-tracker fallback that draws with 0x6327d0.
* DrawBuffs fills a 0xe0-byte block (`Hinv_BuffInfo`, local to the file) for 0x6367c0.
* `sub_0626e30` is declared in the render.h render-47 section.  `Unk_6274b0Sheet` gained the fields
  +0x2c, +0x30, +0x44 and +0x54.  `sub_0385fc0` is declared as bool.
* Fixed after render-46's note: g_15ffd00 holds the hud object itself (`Unk_GameHud*`), so the
  earlier extra dereference was wrong.  It affected 0x6355d0 and the new functions.
* For the hud-quad.cpp owner: 0xaf9ce0 is defined as void, but 0x6282e0 tests al after the call.
  The function is declared as bool only inside hud-inventory.cpp.
* Still open: 0x627730, 0x635a70, 0x628a40, 0x6367c0 and 0x631170 (not reached), plus the five
  functions over 8 KB.

### render-47, sixth batch: hud-inventory.cpp (TU 620, 19 of 28)

* Reconstructed: 0x635a70, the item tile drawn by 0x6327d0 (MISMATCH, status reconstructed).
  It draws a rotated icon quad, optional "%.0f%%" / "%d" text, and an optional badge.  Bar entries
  (entry +0xc8) get a background, a fill and a marker.  Pip entries get one or two rows of pips.
* Declared in the render.h render-47 section, with widths from abi and the bodies: the accessors
  0x31bed0..0x31c050 (bool / float, each reading the object at menu host +0x60) and 0x68dd0 (bool).
  These unblock 0x627730 and 0x628a40.
* Still open: 0x628a40 (released after a partial read), 0x6367c0, 0x631170 and 0x627730, plus
  the five functions over 8 KB.

### render-47, seventh batch: hud-inventory.cpp (TU 620, 21 of 28)

* Reconstructed: 0x627730 (text of page 0xf5c07c3a, tail-called by vf_30) and 0x628a40 (the
  inventory frame, page tabs and arrows, called by vf_18).  Both are MISMATCH with status
  reconstructed.
* The player's slot-record words (g_156abe0 + obj +0x1744 * 0x21c0 + obj +0x1748 * 0x48, with an
  alternate copy +0xa8c0 chosen by the inlined sub_0626d10 test) go through the file-local helper
  `Hinv_Slot`.  `extern uint8_t* g_156abe0` is declared in the render.h render-47 section.
* Still open: 0x6367c0 and 0x631170, plus the five functions over 8 KB.

## render-45: particle-eval.cpp completed (TU 1332, 16 of 16)

The four functions that were still open are done: 0xb7be10, 0xb7c580, 0xb7d9b0 `RunParticleScript` and
0xb7eec0.

* **0xb7be10 / 0xb7c580**: these spawn a stateless child particle from a field node.
  `BuildStateless` calls the first when `node->m_mode == 0` and the second otherwise. The preupdate
  forwarders 0xc45020 / 0xc45050 also reach them. The arguments are the particle, the node, its
  `Unk_PartFieldState`, the evaluation context, a parent `Locator` and a row matrix. The shared
  declarations keep `void*`. The random numbers come from the particle's 16-bit seed (+0x06), which
  the functions write back.
  * 0xc580 picks a unit shape from node byte +0x10: 0/3/4 box, 1 sphere, 2 cylinder. When the
    definition's `m_flags` bit 2 is set, the point lies on the shape's surface.
  * It then adds five optional velocity terms, from state +0x64..+0x78, with spread +0x4c.
  * Node byte +0x11 selects the lifespan: -1, +0x44, or +0x44 + +0x48 * r.
* **RunParticleScript**: the four-lane form of the scalar script 0xb7e9f0 (24 ops, table 0x1180950).
  * Compare ops give masks, and op 22 selects bitwise.
  * Op 2 evaluates curve a + b at age / lifespan, separately for each particle.
  * Op 1 stores only the lanes set in an xmm0 mask.
  * The seeds are advanced locally and never written back.
* **0xb7eec0**: returns a `Locator`. The rotation comes from `sub_0c6e230` of two axes, which the
  `Unk_PartDef::field_1b8..1bb` selectors pick: tables 0x1180a18 / 0x1180a4c, values 3..15.
  Operands 14.. of the definition's operand table (+0xd8) give two optional vectors, which are
  evaluated with `sub_0b7bd50`.
* **Original quirks kept**:
  * 0xb7c580 normalises its radial term twice, so only the sign of that speed survives.
  * In `RunParticleScript`, op 18 (sign) loses its zero case when d == a.
  * The sine and cosine ops compute both functions for every lane.
* **INFERRED**: `Unk_PartDef` and `Unk_PartSystemDef` are views of one object, and the code casts
  between them. Proposal: merge the two declarations.
* **Shared header**: appended declarations of `RunParticleScript` and `sub_0b7eec0` to
  `unk/particle-ngen.h` (render-45 section).

## particle-cull.cpp completed (TU 1454; render-43)

Six more functions, so all 25 are reconstructed: Run 0xc498e0, the block cull 0xc49c50, the sort and
append 0xc4af40, the index writer 0xc4bca0, the particle field evaluation 0xc4c810 and the culling
sphere 0xc4ced0.

* Run takes the camera from `GlobalParams +0xa8 + view * 0x128 + camIdx * 8` ('camIdx <
  kNumPartCameras'). Under the view's lock (+0x118) it ORs the job's 1024-bit particle mask
  (`field_2240`) into the view's mask (+0x120).
* The block cull builds `m_xform` and several other frames from the emitter's BoundFrame (+0x90).
  The other frames are its affine inverse (+0x20f0), the world rows (+0x2130) and the parent rows
  (`field_2170..+0x21a0`). It then dispatches on definition flags 3, 4, 5, 8, 9/10 and 24 (stateless,
  then quads).
* 0xc4af40 inlines `QuickSort` from `corelib/util/bigsort.h` twice: by int key for sort modes 2/3, and
  by float distance for modes 1/4. Both sort in descending order. The scans are bounded and the
  insertion sort runs down to index 0; both are kept.
* Many of the fields these functions read are padding in the shared declarations. They are read
  through file-local offset accessors; the file header lists them.
* New declaration in `unk/particle-ngen.h`: `sub_0c62260` (TU 1469), the builder for definition
  flag 8.

## lightenv-mgr, interactive-background (TUs 1309, 1236; render-48)

* lightenv-mgr.cpp: `CreateLightListBasingOnLightTable` (0xb22f20) and `sub_0b23530`.
  * The 0x70-byte light lists header is now fully declared as `Unk_LightLists`.
  * New: `Unk_DirLightRec` (0x20), `Unk_LightSrc` (0x3c) and `Unk_SpotLightSrc` (0x48).
  * Light table counts and arrays are new fields of `Unk_LightTreeData` (+0x10..+0x48), the same
    slot pointer as before.
  * `Unk_SpotLightRec` +0x20 / +0x24 are now named.
  * `Unk_LightEnv` gets +0x00..+0x44 and +0x10ac.
  * `Unk_LightEnvMgr::m_00` is now `Unk_LightLists*`.
* lightenv-mgr.cpp open: `sub_0b23b50` (4406 bytes). Released. The file header lists the
  blockers and what is already known.
* interactive-background.cpp: `sub_0aa0ff0` (plant animation and list compaction), `sub_0aa24e0`
  (billboard matrices) and `LoginLevel`. The file is complete.
  * The padding of `Unk_IbgPrototype` is filled (bounding box, sphere, rows, element matrices,
    hit count).
  * `Unk_IbgLevelData` gets +0x20..+0x38 (unique prototype count, pivot count and arrays).
  * In `sub_0aa0ff0` the calls to `sub_0aa04c0` are inlined in the image.

## particle-preupdate.cpp completed (TU 1449, 30 of 30; render-42)

Added 0xc40210 (`PreupdateJob::sub_0c40210`, one block), 0xc40f30, 0xc41330, 0xc419c0, 0xc41e70,
0xc430d0, 0xc438e0, 0xc43cb0, 0xc44300 and 0xc45080. All compile (MISMATCH with the default compiler).

Findings:

* `sub_0c430d0` initialises a new particle through the table at 0x14f41e0: three 16-byte entries
  {function, this adjustment} (pointer-to-member layout) = 0xc45020, 0xc45050, 0xc45080, indexed by the
  definition node's `m_mode`. It is written as a file-local table of the free functions.
* `m_pArg` (GlobalParams `field_60`) of the preupdate job: +0x00 / +0x10 the reference points (one, or
  two when `m_numEntries != 1`), +0x20 / +0x28 the block and record buffers (`Unk_PartBlockBuffer`),
  +0x30 a *pointer* to the counter lock, +0x38 the counter array.
* PreupdateJob fields: +0x38 child definition (kind 5), +0x50 block start ticks, +0x90 / +0x94 frame
  window, +0x98 rate scale, +0x9c / +0xa0 step frame (frames, 16.16), +0xb0 emitter velocity, +0xc0..+0xf0
  start / end emitter locators, +0x100 / +0x110 previous and +0x120 / +0x130 current parent locator,
  +0x140 / +0x150 spawn locator, +0x160..+0x190 previous parent rows, +0x1a0..+0x1d0 their inverse,
  +0x1e0..+0x210 current rows, +0x220..+0x250 previous rows in the instance's parent space,
  +0x260..+0x290 the clipped emitter box of 0xc43cb0.
* Definition word +0x196 is the emitter kind (1 rate, 2 distance, 3 point list, otherwise interpolated
  rate; flag 0x1000000 stateless); word +0x198 the particle kind (3 / 4 trails, 5 child emitter at
  +0x1b0); +0xf0 points to collision parameters (+0x04 bounce, +0x08 friction, +0x0c scatter, +0x10
  bounce limit, +0x14 minimum approach, +0x18 action, +0x20 plane).
* `UnkP_QuatRotate` (render-27) rotates by the conjugate quaternion; the forward rotation is a separate
  helper (`UnkP_QuatRotateFwd`).

Proposals: declare the PreupdateJob fields above in `unk/particle-ngen.h`. render-27's `sub_0c41d50` treats
`m_pArg + 0x30` as the lock itself, but the image loads a pointer from there (0xc41dc1); 0xc419c0 does
the same (0xc41b4a). It was not changed, because the function belongs to render-27.

## render-45: CreateSphere (post-geometry.cpp, TU 1340) and sub_0ab33a0 (scene-rendering.cpp, TU 1248)

- `CreateSphere` 0xb922e0: builds `rings * segments + 2` vertices from the pole (0,1,0) and a second
  pole. The second pole is (0,-1,0) when angle >= 180 and the origin for a cap. The step is
  pi/(rings+1), or angle/180*pi/rings for a cap. It then adds the edges (pole fan, between rings,
  bottom fan, around each ring) and the polygons through sub_0b919d0 (copied 7 bytes). m_0c is 1.01
  divided by the smallest plane distance of the closing triangles (the inlined 0xb921b0); for a cap
  it is 2*(1.01/d - 1) + 1. Stack arrays use `__builtin_alloca`. The three asserts are at lines
  0xa4, 0xcc and 0xfd.
- `sub_0ab33a0` 0xab33a0 ('Render' [N assert function]): the draw of one pass. It adds background
  drawables (AddDrawables), foreground meshes (sub_0b79a20), rain (sub_0c145c0) and particles
  (sub_08cd4e0), each with a newly allocated `Unk_NgenDrawState`. It runs the deferred jobs, radix
  sorts the items, and splits them into 10 stages by key bits 36..47. Each stage is then either
  kicked as RenderDrawablesJob batches of 32 or drawn directly with sub_0ab49a0. The image's
  unswitched loop copies are written as single loops. An unreachable draw-state branch in the
  foreground loop is kept and marked UNRESOLVED.
- Added to the render.h render-45 section: declarations of `sub_0c145c0` and `sub_08cd4e0`, taken
  from the call. Added to scene-rendering.cpp: `Unk_SceneRenderSettings::m_9f`.

## material.cpp Initialize and mesh-gpu-inst.cpp Create (render-43)

- material.cpp (TU 1329) 0xb66700 `Initialize` [N]: builds an Unk_NgenShaderInfo from its
  description: slot ranges of textures, samplers and constant buffers of types 1 and 3; the
  sampler and texture arrays; a 'Mismatch between const buffer infos and slots' report; texture
  entries from a mesh-shader link (semantic name, type 2) or a texture of the material record
  (type 1; g_tLightMap is patched with sub_0b43c70 when g_181a770[0x21c] is set); samplers named
  '...CSamp' take two address flags from the matching material texture; runtime / instance texture
  bindings (BaseTextureBinding of parameter-binding.h: tex index bits 0..7, hw index bits 8..14,
  type bits 15..16); constant buffers of types 1 and 3 registered in g_1a53ad0 and the link
  flags of their parameters ORed into +0x24.  The prototype in unk/render.h is now `void` with
  `bool a6` (the image never sets rax; a6 is read as a byte).  The file is 79 of 79.
- mesh-gpu-inst.cpp (TU 1319) 0xb50600 `Create` [N]: an instanced sub-mesh from its prototype
  description, sub-mesh description, sub-mesh model and the instance list.  Technique bits, the
  index buffer, the vertex streams (plus the error stream) checked against every instance, vertex
  layouts, the per-instance index buffer, the structured buffers per technique and stage (scope 7:
  filled from the instance streams; the parameter names basis3Direct / basis3Indirect /
  basis3WorldSpaceLightDirection / uv2 / errorColor select semantics 9 / 8 / 10 / 5 / 15) and the
  scope-3 / scope-5 constant-buffer pools.  The assert texts name +0x244 / +0x248 of
  Unk_InstancedSubMesh m_lodIndex / m_layerIndex.  The file is 23 of 23.
- New declarations (render-43 section of unk/render.h): sub_0b43c70, sub_0b493f0 (index-buffer
  create; buffers.cpp has a file-local ABI-equivalent declaration with other parameter types),
  sub_0b56f50, sub_0b57680.

## t1ps4 gui/hud-misc.cpp (TU 622, render-46)

`src/t1ps4/game/render/gui/hud-misc.cpp`, 0x639f50..0x63d245, 61 of 64 functions. The file holds ten HUD
elements derived from `Unk_NdHudElement` (nd-hud.cpp), with vtables at 0x14c80f0..0x14c8478. Only
`HudT1DamageSprites` is named, from its constructor's assert function name. The others are
`Unk_Hud<vtable address>`.

* **Shared base fields.** Every constructor stores the same values: +0x08 -1, +0x0c 1, +0x10/+0x14 0,
  +0x1c 0 and +0x30 four times 1.0. The constructor then overrides the element id at +0x08 and sometimes
  +0x0c. These fields are modelled in a file-local intermediate class. INFERRED: they belong to
  `Unk_NdHudElement` (proposal for the owner of that render.h section).
* **HudT1DamageSprites.** 32 entries of 12 bytes (start frame, hold, fade) plus a 128-bit mask whose
  word index is 1 - i / 64. The fade alpha is 1 - elapsed / fade. hud.cpp 0x612960 starts a sprite
  through 0x63a3a0. Original quirk, kept: the cursor at +0x1d0 is never initialised.
* **Clocks.** Several elements pause and resume clocks [0] and [1] of `g_1524a70.field_18` +0x48
  (0x48 bytes each) while they are shown.
* **Draw slots.** 0x63adb0 (with helpers 0x63a970 and 0x63ac30), 0x63c8a0, 0x63ca90 and 0x63ce40 are
  reconstructed. They read layout records (layout +0x730, layout(module 0x863652c5) +0x738 and +0x58),
  the object at (g_15ffd00 +0x568) and the player settings record from 0x4b2af0. Each is modelled as a
  file-local view marked INFERRED, with only the fields read.
* **Fixes in other files.** `sub_0af9d10` (hud-quad.cpp) returns `bool`, the result of sub_0af9830. It
  was declared `void`; hud-misc tests al after it. The `void* g_15ffd00` declaration (render-46 section)
  was removed: it conflicted with render-50's `Unk_GameHud* g_15ffd00`. Also, `g_15ffd00` holds the hud
  pointer, so `(uint8_t*)g_15ffd00 + off` is the field. Dereferencing `g_15ffd00` once more is wrong.
* **Not reconstructed:** 0x63a470 (1213 bytes), 0x63b3e0 (2647) and 0x63c0d0 (1600). They are large,
  call functions not declared anywhere yet, and read records that are not shared with the others.

## render-45: render-settings.cpp (TU 1378) and projectile-rendering.cpp (TU 673)

- New file `src/shared/ndlib/settings/render-settings.cpp` (module ndlib/settings). It reconstructs
  36 of 48 functions:
  - `RenderSettingProcess`: 0x4600 bytes, vtable 0x14f2670; overrides the destructors, vf_60 (Init)
    and vf_80. Type record g_1a891d0, registered by the static initialiser 0xbe4130.
  - The two process handles g_1a89190, their spawner, killer, reset and accessors.
  - The settings-block copies into g_1a88070.
  - The region scans for render settings and render splines (0xbe1ae0, 0xbe1f00, 0xbe15e0).
  - The blend step 0xbe23a0, which returns the blend factor.
  - The variant loader 0xbe2210.
- Not reconstructed: 12 table-driven functions over the 0x1110-byte block, whose layout is still
  unknown (three of them are over 8 KB). The list and the reasons are in the file header.
- Original bugs kept:
  - The insertion into the six-region table copies forward. Entry k is repeated into every later
    slot instead of shifting them.
  - 0xbe0080 / 0xbe0120 do not validate the handle and dereference the downcast result even when
    it is NULL.
- New file `src/t1ps4/game/weapon/projectile-rendering.cpp` (module game/weapon) reconstructs:
  - The arc vertex buffer creation 0x69f840.
  - The static initialiser 0x6a0210. It writes g_160f960 +0x60..+0x88, beyond the 0x40 bytes that
    unk/game-player.h declares.
- RenderGrenadeArc 0x69f890 (2425 bytes) was left open.
- Shared headers (render-45 sections):
  - unk/render.h: `sub_01316e0`, a 0x80-byte snprintf.
  - unk/level.h: `sub_0799dd0`.

## render-45: TU 1280, material surfer probe (`src/unsorted/tu_1280.cpp`)

17 functions, 0xaebfe0..0xaed848, all reconstructed (compiles; one byte MATCH, sub_0aec3a0).  Path
UNRESOLVED: the only path string is the inlined `material-table.h` (GetMaterial assert); the TU follows
`ndlib/render/dev/render-options.cpp` (TU 1279), module ndlib/render by neighbour interpolation (low).
Names: the console command 'surferCmd' [N] and the menu bool g_181db20 "Lock Surfer Probe (for
debugging)" [N 0x8b6e55, TU 910].

* g_181af80 (Unk_SurferProbe, 0x25c bytes): per frame (PostRenderCameraFinalized -> sub_0aec220) a 50 m
  camera ray through the mesh ray caster g_1a53a60; the callback records the hit material's names and
  a "<mesh> level|actor<owner>" description, and on some frames selects the material in g_1526120
  (+4 level pool slot, +8 material index) and calls sub_0aee030 (TU 1283).
* 'surferCmd start|stop|patchparam1..4|teleportmanualcam|teleportplayer'; patches queue in
  g_181b220[32] (0x148 bytes each) and are applied by sub_0aed220 (called by RenderFrameJob).
* Material lookup by name (up to the last ':') over the level manager's lists at +0x48 and +0x58;
  Level +0x118 is the pool slot, +0x178 the material table (not yet typed in unk/level.h; proposal for
  its owner).
* Unk_MatParamSet (0x4010 bytes, filled by TU 1283) is declared in render.h's render-45 section.
* Original quirks kept: sub_0aece60 never resets its `found` flag; sub_0aed290 compares the parameter
  names with the material name and ignores its third argument; teleport points carry y in the w lane.
* UNRESOLVED: event 0x2257d603's name; the timing-block bit +0x900 & 0x20 and g_1524a70 +0x20 -> +0x20
  tested before the selection.

## gamelib/render/gui/nd-message-manager.cpp (TU 856; render-43)

60 of 61 functions are reconstructed (0x840f50..0x8452cc) in
`src/shared/gamelib/render/gui/nd-message-manager.cpp`.
- What the TU does: the on-screen message manager at `g_1524a70 +0x78` shows up to four
  messages, kept in `m_slots`. Each message is an `Unk_NdMessage` in the hash table `g_1677038`,
  pointing to its DC definition from `LookupPointer(0xa8ffda9e)` ("RegisterMessages" [N]).
  - The update is 0x8421f0. It handles timing, the dismiss tests (stick tests in vf_18,
    dismiss buttons +0x48/+0x4c), fading, and pausing the five game clocks.
  - The draw is vf_00 (0x842e50). It spawns a sound the first time a message shows, gets the
    text from the "common" text db, and lays it out in `Unk_HudTextParams` through vf_20.
  - A per-glyph pulse callback (0x843b30 and 0x843c20) animates the text.
  - The script natives are spawn-message and display-message, and the console commands are
    message and kill-message.
- Skipped: the constructor 0x840f90. It runs the Unk_PlayerJoypad constructor, and that class
  is defined only in nd-player-joypad.cpp.
- `Unk_HudTextParams` +0xa0 is a glyph callback (stored at 0x843695). The shared view in
  unk/ndlib-gui.h splits that slot as m_94[3] / m_a4.
- `g_1a7bc10` is an array of font objects indexed by the text-run font (0x843d88), not a
  single pointer. tu_1392.cpp still declares element 0 locally.

### ngen/mesh.cpp: render-1 completion (146 of 146)

render-1 added the last three functions of TU 1330:
- 0xb74860, the per-pass sub-mesh draw-item add. It picks the technique, builds the sort key and allocates an Unk_NgenSubMeshDrawable.
- 0xb79a20, the per-view sub-mesh list build. It does the frustum test through 0xb79850, the LUT texture slot, the +0xf0 distance bands and the +0xf8 LOD levels.
- 0xb72ab0, sub-mesh creation. It builds the stream set and creates the morph, blend-shape, shape-stream, skin, recompute-normals and wind deformers, the bounding-box buffers and the attribute buffers.

Both 0xb74860 and 0xb72ab0 are placed after the file-local types they use, out of address order.

Two file-local views were corrected:
- Unk_NgenMeshF8 +0x04 / +0x0c and Unk_NgenMeshGeoF8Src +0x00 / +0x08 are floats.
- The sub-mesh's +0x388 holds the name.

render.h's render-1 section now declares sub_0b495f0 (buffers.cpp).

## render-45: TU 1283, "Material Debug" menu (`src/unsorted/tu_1283.cpp`)

19 functions, 0xaede10..0xaef510, all reconstructed (compiles; MATCH 5, MATCH* 1).  Path UNRESOLVED:
no path string; module ndlib/render (neighbour interpolation, low); the menu builder sub_0aeea60 is
called by gamelib/render/dev/dmenu-render.cpp.

* Options in g_1526120: +0 enable, +4 level index, +8 material index, +0xc technique index [N item
  labels]; +0x5c is clamped by the shader-variable dump, which then uses +0xc (kept as found).
* g_181db80 -> 0x18-byte state (variables submenu, selected level, selected material-table entry),
  only touched by this TU (file-local type).
* sub_0aeeef0 builds Unk_MatParamSet from the pass's pixel then vertex constant-buffer variables,
  matched by name against the material's parameter set; "g_<t>..." names are split at '_'.  It is
  shared with tu_1280.cpp and, through the thunk sub_0aef4f0, with material-table.cpp.
* Proposal: Unk_MaterialParamInfoList (render.h, material-table.cpp section) and render-45's
  Unk_MatParamSet describe the same 0x40-byte records; they could be merged by their owners.
* UNRESOLVED: the menu +0xa8 draw-hook type; game interface +0x918 (directory text); constant-buffer
  variable words +0x08 / +0x24 tested by sub_0aeeef0; no bound on the ".x/.y/.z/.w" suffix index.

### TU 1351 (path unknown): render-1

`src/unsorted/tu_1351.cpp`, 18 functions (0xba46a0..0xba5315), all recorded except the static initialiser 0xba52f0. That one is decompiled, but modern clang folds it into .bss, so its marker stays unmapped. The only path string is the inlined `ndlib/render/post/dynamic-stream-mgr.h`.
- Window-context helpers:
  - five render-state sets {rasterizer, blend, depth-stencil}, filled from g_179fb98 by sub_0ba4880 and bound by sub_0ba4920;
  - the shader pair, draw, indexed-draw and index-buffer binds;
  - the index allocator sub_0ba4a80 (format 0x39 means 16-bit indices).
- Constant-buffer builders that use the allocators at g_1a7c208 +0x60/+0x70/+0x78/+0x80/+0x88.
- sub_0ba50d0 (no caller) fills nine vectors with the order-2 SH basis evaluated along a direction. The band-1 terms have no sign flips.

## render-46: TU 1338 and TU 1363 (src/unsorted)

* **TU 1338** (`src/unsorted/tu_1338.cpp`, module ndlib/render/post, 11 of 11). There is no path
  string. The TU holds the dynamic streams:
  - `sub_0b8f3f0` creates a stream (index buffer when kind != 0, otherwise a vertex buffer of
    size / 4 four-byte elements).
  - `sub_0b8f480` maps a stream, `sub_0b8f4b0` unmaps it and `sub_0b8f4e0` releases it.
  - `g_1a78788` holds 4 frames x 19 streams. `sub_0b8f4f0` creates them (stream 5 before stream
    4), `sub_0b8fac0` maps the streams of frame & 3, `sub_0b8fc70` unmaps them with a NULL
    context, and `sub_0b8fed0` releases all of them.
  - The static initialiser zeroes every stream and sets +0x24 to 7. render.h keeps `g_1a78788` as
    bytes, so the file defines the array plus a file-local initialiser object.
* **TU 1363** (`src/unsorted/tu_1363.cpp`, module ndlib/render/util, 7 of 11). The only path
  string is the inlined `dynamic-stream-mgr.h`.
  - Quadratic and cubic Bezier strokes: they go through the empty TU 1359 immediate-mode calls,
    so they draw nothing in this build.
  - A line and a quad drawn through the window context's stream: 0x1c-byte vertices, render
    states from `g_179fb98`, and shader-library entry 7.
  - Not reconstructed: 0xbb1600, 0xbb2220, 0xbb5830 and the 8 KB node walker 0xbb3850, which is
    the handler of HudDrawQueue item 0x303f. The reason is in the file header.

## render-45: TUs 1281, 1282 (and 1284 skipped)

* TU 1281 (`src/unsorted/tu_1281.cpp`, 5 functions, path UNRESOLVED): constructor of the render debug
  options block type, declared as Unk_1526120 (0xc0 bytes; clears everything, +0x94 / +0x95 = 1) in
  render.h's render-45 section; C1 0xaeda30 (called by common-drawscript.cpp, which then copies
  g_1526120 into the new object) and an identical C2 0xaeda70.  0xaedab0 clears four byte ranges of
  an unknown object (no callers).
* TU 1282 (`src/unsorted/tu_1282.cpp`, 5 functions, path UNRESOLVED): 'rainbowCmd' prints the final
  camera view g_172db10 (+0x00, +0x260, +0x240, +0x250; roles of the last three UNRESOLVED) through
  sub_09b01a0; 0xaeddd0 is an empty function called by TU 1060.
* TU 1284 skipped: no render evidence.  Its only object is a small class (vtable 0x14f05d0: +8 = -1
  from the constructor 0xaef6f0, slot 0 returns +8 != 0, slots 1-2 return 0) constructed only by
  t1ps4/game/menu/menuhost.cpp [V 0x3082c9, 0x31a6f4]; the module label is neighbour interpolation.

### TU 1352 (path unknown): render-1

`src/unsorted/tu_1352.cpp`, 10 of 10 recorded. This is the bitmap-font module (BMFont text format).
- **sub_0ba56b0** loads `<dir>/data/fonts/<name>` into a 0x30-byte font: a sorted glyph table (0x16-byte records), a sorted kerning table (8-byte records) and 16-bit metrics.
- **Lookups:**
  - sub_0ba5520 finds a glyph;
  - sub_0ba5590 returns a kerning amount;
  - sub_0ba55e0 returns a glyph's advance, creating g_1a7bc10[i] on first use.
- **Empty functions:** 0xba5500 is a bare `ret` called after every operator new(0x30) of a font. 0xba5510 is also a bare `ret`.
- **Quirk kept:** the first glyph with a non-zero width overwrites the lineHeight stored at +0x20 with its own height.

### TU 1347 (path unknown): render-1

`src/unsorted/tu_1347.cpp`, 9 of 9 recorded (MATCH 3).
- **g_1a7b858** (0xe8 bytes) holds an initialised byte and seven pointer sets at +0x40.
  - sub_0ba0c60 fills each set with a shader-library entry (via sub_0bb9620) and two g_1a7c208 pointers.
  - sub_0ba0eb0 drops the library entries of sets 3, 5 and 4 when languages 8, 13 and 9 are unavailable.
- **sub_0ba0d80** is the glyph batch's indexed draw.
- **Empty functions:** 0xba0d70 and 0xba0f10.
- **Storage:** render.h keeps g_1a7b858 as `uint8_t[]`, so the object is placement-constructed in that storage by the static initialiser.

### TU 1348 (path unknown): render-1

`src/unsorted/tu_1348.cpp`, 8 of 8 recorded. This is the HUD colour desaturation.
- **Global amount:** g_153ba08 (initially 1.0) is set by sub_0ba1140 and read by sub_0ba1150.
- **Adjust functions:**
  - sub_0ba1160 and sub_0ba1290 take a vector colour (sub_0ba1290 is used by hud-quad).
  - sub_0ba13d0 and sub_0ba13c0 take a packed colour.
- **The mix:** each one blends the colour toward its mean grey by the clamped amount, using the weight (1 - t)(t + 0.65(1 - t)).
  - Bright colours (mean >= 0.9) have the grey and alpha scaled by lerp(clamp(2a - 1), 1, 0.5).
  - In the vector versions that bright-colour fade is optional (the bool argument). In the packed version it is always on, and its second argument is unread.

## render-mgr.cpp 0xa8ecb0, the per-frame render-job orchestration (render-43)

TU 1231 is now complete (83 of 83). sub_0a8ecb0 is called by the main draw 0xa96dc0 when options
+0x6df are set and frame +0x8e0 is clear. Findings:

* **Arguments a and b are callbacks** (the 2nd and 3rd of sub_0a96dc0, from RenderFrameJob):
  `a(ctx, Unk_WindowContext(1, NULL))` and `b(ctx)` are called in 'PostPasses2' [V 0xa9429b, 0xa942aa].
  The shared prototype keeps `void*`; the definition casts to the file-local `Rm_PostWinDrawFn` and
  `Rm_PostDrawFn`.
* **Stack layout** (rsp-relative): job pool 0x600 (Rm_RenderJobPool, 0x9b08 bytes), job template
  0xa120, hook data 0xa210, RSM constants 0xa220 (job +0x78), sun constants 0xa270 (0x730 bytes,
  file-local `Rm_SunConsts`), pass constants 0xac40, rain camera 0xaee0, reflection view 0xb190,
  reflection camera 0xb1f0. The sun-shadow output of sub_0b9b630 is written at 0x600 before the
  pool is set up; its size is UNRESOLVED.
* The job template leaves +0xc0 unwritten (KickOffRenderJob sets it in every copy) and clears
  +0xc4..+0xe8. In the job-mode wait loop, job +0xc8 / +0xd0 are pointers to arrays of m_c4
  counters / contexts (the shared `Rm_RenderJobParams` types them `uint64_t`; cast locally).
* Sun: on when `!g_1526120[0x9c]`, `g_1526120 +0x98 == 0` and the colour is not black; cascade 0
  is kicked early when `g_1a7b050 +0xb0 != 0`, cascades 1.. after SSAO (count re-read every
  iteration), then ResolveSunlightShadow. The first `sub_0a95080` (below = true) runs only when the
  sun shadow is off; limit = (shadows > 3) + 1, shadows = 6 * omni + spot.
* Shadow slots: omni up to render-target manager +0x7a54, spot up to +0x7a50; past the limit the
  light's type bits are cleared (flags & 0xff8f). Debug prints with options +0x156.
* Three jobs are queued directly with `sub_0c6ad30` (own counter, job +0xe8 = 1): RenderRainJob
  ('RainRender' context), AppendAsyncComputeJobs (no context) and MotionBlurJob ('MotionBlurRender').
* The ambient light-probe debug print (options +0x3f4) uses BatchLightProbeQueries on the camera
  position and prints with sub_09854f0 / sub_0985790 (count 0x104).
* Open: the calls of sub_0a87630 and sub_0a87910 leave rdi (and edx for sub_0a87630, its unread
  'a') unset; written as NULL / 0 with an UNRESOLVED note. sub_09395e0 (empty, cloth.cpp) is
  declared without parameters although the caller loads edi.
* render-mgr.cpp now includes `<math.h>` and `unk/particle-ngen.h` (sub_08d01c0).

### TU 1349 (path unknown): render-1

`src/unsorted/tu_1349.cpp`, 9 of 9 recorded. This is the letterbox (black screen bars).
- **State:** g_1a7b940 is `Unk_Letterbox` in render.h: a start tick (1/300 s), a duration, the bar amount and an on flag.
- **Behaviour:**
  - Turning it on delays the start by 90 ticks when no bars are showing.
  - Turning it off moves the start so that 0.4 s remains.
  - Each frame the amount fades at 1/0.4 per second.
  - The bars are 0.0916667 of the screen height each, drawn with sub_0ac50e0.
- **Setting byte:** g_1a7b950 is registered (default 0); while it is clear, the update forces the letterbox off.
- **Console commands:** `letterbox-on <seconds>` and `letterbox-off`.

## render-46: TUs 1353, 1354, 1358, 1364 and 1366 (src/unsorted)

None of these TUs has a path string; all are recorded with module ndlib/render/util.

- tu_1353.cpp (6 of 6): three sets of three shader pointers in g_1a7bc48, filled from
  shader-library entries 4, 8 and 0xb (sub_0bb9620, TU 1369), and bound by sub_0ba6370.
  The array and its static initialiser are defined here.
- tu_1354.cpp (12 of 12): an OpenEXR writer for RGBA half images, used by DumpFloat16Image in
  screen-shot.cpp.  sub_0ba66e0 writes the header and sub_0ba6a30 one scan line.  Their first
  argument is a channel mask (8/4/2/1 = A/B/G/R, 0x20/0x40 = U/V, 0x10 = Z), not a compression
  mode.  The last argument of sub_0ba6a30 is read as a pointer, but only for U/V.
- tu_1358.cpp (18 of 18): a text printer with an abstract base class (pure Draw at vtable slot 2)
  and two derived classes whose Draw is empty.  It positions text by prefixing newlines and spaces.
  ss-manager.cpp uses it through g_1642700.  0xba91c0 is variadic.
- tu_1364.cpp (5 of 5) and tu_1366.cpp (5 of 5): a 64x64 value-noise texture (g_1a7c1f8,
  format 0x3d), built from sub_0c72650 (TU 1493) samples.  The fill loop writes only a quarter of
  the buffer; this is the original behaviour and is commented.

### TU 1335 (path unknown): render-1

`src/unsorted/tu_1335.cpp`, 10 of 10 recorded (MATCH 5).
- **The state object:** 0x21c bytes, defined here with two instances at g_1a75af0.
  - Its fields are 128 floats initialised to 1.0, a 1.0 at +0x210, a dword at +0x214 and a flag at +0x218.
- **sub_0b84df0** fills the exposure-like words of UpdatePostProcessingCsConst's compute constants from the settings at +0xad0..+0xaf0 and +0xd30/+0xd34.
- **Header fix:** its last argument is a bool; render.h is fixed accordingly.
- **Empty functions:** five bare `ret` functions, including the debug draw sub_0b84d00.

## render-45: TUs 1241, 1244, 1245, 1250, 1252 (1247 skipped)

All without path strings; files in `src/unsorted/`, module ndlib/render.
* TU 1241: post blocks g_179e7f0 (3 x 0x460, +0x2f8 -> Unk_PostLut) and the LUT objects g_179f510[3];
  sub_0aae360 builds the identity LUTs; empty window-aspect hooks for nd-hud.cpp; a viewport helper
  sub_0aae3e0 (no callers).  The static initialiser stays UNMAPPED (modern clang folds it to .bss).
* TU 1244: Unk_SaveFade (unk/save.h).  Signature fix: sub_0ab02f0 and SaveManager::sub_080b120 take
  the window context in rsi [V 0xab02fb, 0x80b127]; save.h and savemanager.cpp updated.
* TU 1245: the screen-layout block g_179f820 (constructor, output-size modes, screeninfo.cfg read /
  write).  Proposal: Unk_179f820 (ndlib-io.h) is shorter than the 0x80 bytes the constructor writes;
  tu_1245.cpp uses a file-local view and does not define g_179f820.
* TU 1250: render view accessors (data block at view +0x28), light-list reset / count, sun state
  update (azimuth / elevation into g_1a88070 +0x864 / +0x868, beyond the declared 0x4a8 bytes).
* TU 1252: draw-list constructor sub_0abbea0 and its static instance g_179fe00.
* TU 1247 skipped: its only non-helper function (0xab16c0, clears 0x18 bytes and sets +0x14 = 10) has
  no callers or references, so render relevance cannot be shown.

### TU 1342 (path unknown): render-1

`src/unsorted/tu_1342.cpp`, 10 of 10 recorded.
- **sub_0b95580** fills Unk_ViewportConsts from a render camera (after sub_0aa8850):
  - camera +0x000 is stored as-is at +0x40 and transposed at +0x00;
  - the transposes of the camera matrices +0x040 / +0x080 / +0x0c0 / +0x100 / +0x1c0 go to +0x80..+0x200, and +0x350 is a copy of +0xa0;
  - two optional matrices, identity when NULL, go to +0x140 and +0x1c0;
  - +0x240 is the position, offset along +0x200 when camera byte +0x271 is set;
  - the projection terms go to +0x280..+0x29c and the scaled view columns to +0x2a0..+0x2c0.
- **Size and depth terms:** sub_0b95b50 writes the size terms (+0x250..+0x27f); sub_0b95bf0 and sub_0b95550 write the depth-range terms.
- **Defaults defined here:** g_1a79ad0 (sub_0b95520, the pass-constants defaults) and g_1a79d60 (the default 0x330 shader-parameter block) are defined in this TU and set up by its static initialiser.

### TU 1447 (path unknown): render-1

`src/unsorted/tu_1447.cpp`, 6 of 6 recorded. This is the particle BakeFields job.
- **Constructor:** stores the GlobalParams pointer.
- **BakeFieldsJobEntryPoint:**
  - Walks the 32-byte field records at GlobalParams +0x300 (count +0x2f8).
  - Evaluates each record's field nodes with sub_0c57c60 into the 0x100-byte states at +0x310 (capacity +0x308).
  - Uses the evaluation context particle-update.cpp builds.
- **sub_0c3f320:** an identical copy with no caller.
- **Static initialiser:** registers the job name.

### hud-inventory.cpp (TU 620) and TU 623 (path unknown): render-51

- **hud-inventory.cpp:** added 0x6367c0 (draws the 0xe0-byte Hinv_BuffInfo that DrawBuffs fills: frames, names, level pips, a progress bar, pulsing next levels and sheet icons) and 0x631170 (page 0xf5c07c3a: rows, slot list, current row, gradient quad, tab icons, a 0x3045 draw-queue item and sub_031cd10).
  - 0x6367c0 calls _FSin twice and discards both results; kept as UNRESOLVED.
  - Both compile; with stock clang 3.8.1 the call sequence is the same, but block layout and frame size differ (MISMATCH).
  - Still open in TU 620: the five functions over 8 KB (0x637a90, 0x62c2d0, 0x62eb40, 0x6298f0, 0x6327d0).
- **TU 623 (`src/unsorted/tu_0623.cpp`):** the element at Unk_GameHud +0x580.
  - Constructor 0x63d250 stores vtable 0x14c8490; it is declared as class Unk_14c8490 in unk/render.h, and Unk_HudElem580 is render-50's field view of the same object.
  - Reconstructed 27 of 45 functions: the constructor, vf_10, the vtable stubs, vf_38, the hud.cpp setters (message, colour entries, id/stamp slots), the caption drawer 0x63db10, the rotating quad 0x644a10, the message fade callback 0x644c70 and the small helpers.
  - vf_10 (network games only) updates the hud flags, fades +0xa60 and pops the first of three 0x10-byte records at player object +0x25b4 after a configured time.
  - 0x644c70 receives the text run handed to sub_0bac160 (opaque Unk_NdTextRun); its fields resemble Unk_HudTextParams (+0x28 colour, +0x34 flags, +0x38 user pointer) and are kept as a file-local overlay.
  - vf_18 and the larger draw helpers are still open; most need net player tracker / team info layouts (list in the file header).
- **Shared headers (render-51 sections):**
  - render.h: sub_031a9b0, sub_031cd10 (TU 381/382), class Unk_14c8490 (with its constructor), sub_061e010 / sub_061e200 (TU 616), sub_0612930 (hud.cpp) and sub_0af9830 (hud-quad.cpp).
  - game-net.h: sub_03ed940, GetRespawnPool, g_1598b28 and sub_03ee260.
- **Proposal for render-50:** the render.h comment on sub_0644bf0 says `a` is not read. It is strncpy's source string [V 0x644c02].

## TU 1274 and TU 1239: the two passes called by sub_0a8ecb0 (render-43)

Neither TU has a path string; both are in `src/unsorted/` (`tu_1274.cpp`, `tu_1239.cpp`).

* **TU 1274** owns `g_180cbc0` (at least 0xd8b8 bytes, class name UNRESOLVED; still declared
  `uint8_t[]` in `unk/render.h` for its users, the layout is file-local in `tu_1274.cpp`): up to 0x180
  highlighted foreground instances `{inst, mode}` under a spin lock at +0xd8a0. `sub_0ae06b0`
  registers (mode 2 sets instance flag +0x198 bit 0x10000; more than 0x180 entries prints "Too many
  highlighted instances"); `sub_0ae07d0` removes (swap with last); `sub_0ae0970` clears
  (GameLoopUpdate). Per frame, with frame parameters +0x16d: `sub_0ae0d60` filters the view's
  candidates into three `Unk_FgInstanceList`s (filter vtable 0x14f0310, Filter 0xae16c0, reading the
  frame parameters' copy of the entries at +0x160/+0x168), and `sub_0ae0ef0` draws them
  (`sub_0ab33a0` passes 0x12, 0x14, 0x13, kind 3) into set 0x8f, then composes through sets
  0x8d..0x93 with colour targets 150..154 (`sub_0ae10d0`). `sub_0ae08a0`/`sub_0ae0920` compare and
  save the camera position/direction (+0xd850/+0xd860 vs +0xd870/+0xd880). Mode meanings UNRESOLVED.
* **TU 1239** `sub_0aa7290`: gated by render option byte +0x6ea and g_1526120 mode 0. Draws the
  instance list (`sub_0ab33a0` pass 5 then 4, kind 10) and resolves into set 3 (quad 0x5a/0x5b);
  the first part (skipped when option byte +0x215 is set) also clears set 3 and runs two blur
  rounds (quads 8/9, sets 4/3, colour targets 106/107) with texel scale 1.88 (times the hi-res
  capture tiles during a capture pass). What the pass renders is UNRESOLVED.

### TU 1448 (path unknown): render-1

`src/unsorted/tu_1448.cpp`, 7 of 7 recorded. This is the particle engine's 3-D gradient noise.
- **sub_0c3f700** builds the tables once, with a persistent LCG (`x*0x19660d + 0x3c6ef35f`):
  - a permutation of 0..511, written into engine +0x80;
  - 512 random unit gradients, written into engine +0x880.
- **sub_0c3f950** remembers the two tables.
- **sub_0c3f960** is the noise. It sums the 8 corners as w(dx)·w(dy)·w(dz)·dot(g, d), where:
  - w(t) = 2|t|³ − 3t² + 1;
  - the gradient index is P[P[P[z]+y]+x], with P[k] = perm[256 + k%256].
- **sub_0c3fc00** is a fractal sum (amplitude 1, halved per layer; coordinates doubled per layer).
- **sub_0c3fca0** is the 4-point vector version. Its three channels are offset by z + 51.73 and z + 119.68, and the result is returned transposed.

## render-46: TUs 1365, 1360 and 1359 (src/unsorted)

No path strings; module ndlib/render/util.

- tu_1365.cpp (10 of 10): an abstract time-range bar widget (vtable 0x14f22a0) with pure
  GetLength / GetTime / SetTime slots.  It handles press, drag and wheel zoom, and draws the time
  strip, the window bar and 1/30 ticks.  Subclasses live in TU 717 and cutscene-timeline.cpp
  (vtables 0x14d7eb0, 0x14db080).  Unk_Widget_717 (unk/ndlib-io.h) declares slots +0x18 / +0x28 /
  +0x30 without parameters, which this class contradicts, so the file uses its own hierarchy.
- tu_1360.cpp (4 of 5): sub_0bab820 fills the StitchCubemapJob block and runs the job; the static
  initialiser registers the job name.  StitchCubemapJob (0xbaaa20, 3572 bytes) is not done yet.
- tu_1359.cpp (74 of 75): the compiled-out immediate-mode draw API (58 one-`ret` stubs), shader
  binds 5 / 8, and 1280x720 pixel to clip / view-ray helpers.  sub_0baa050 (sphere grid builder,
  1259 bytes) is not done yet.

### TU 1453 (path unknown): render-1

`src/unsorted/tu_1453.cpp`, 10 of 10 recorded. This is the particle Sort job.
- **Per view:** the job allocates a 257×14 histogram (context 0x32). When GlobalParams +0x320 is set, it radix-sorts the 32-byte items in descending order on key bytes 4, 5, 6, 7, 13, 9, 8, 0, 1, 2, 3, 12, one counting pass per byte. Bytes 10 and 11 are counted but never sorted.
- **sub_0c48f70:** counts the result by key byte 12 into the input's 22 counters and writes the exclusive suffix sums.
- **Stats:** run count at stats +0x5c, microseconds at +0x88.

TU 1359 (render-1 addition): sub_0baa050 builds once a 9x9 grid of normalised midpoints over the sphere octant (0,0,1)/(0,1,0)/(1,0,0) (step 8, 4, 2), then walks it in eight empty loops at step 8/4/2/1 for detail level min(level, 3); the draw calls were removed in this build.

### TU 1341 (path unknown): render-1

`src/unsorted/tu_1341.cpp`, 3 of 4 (the helper pair and a 0x20-byte record fill). The sky-fog constant builder sub_0b93f40 (5 KB) is still open.

### TU 1278 (path unknown): render-1

`src/unsorted/tu_1278.cpp`, 6 of 7 recorded. The functions:
- sub_0ae52d0 maps the post mode 1..6 to the pass mask {1, 2, 4, 3, 7, 0x40}.
- sub_0ae5300 is the brightness float item handler; it re-applies the display gamma through sub_0b3a670, which is now declared in render.h.
- The rest are small stubs.

The render-options menu builder sub_0ae5380 (23 KB) is still open.

### TU 1270 (path unknown): render-1

`src/unsorted/tu_1270.cpp`, 3 of 4 recorded:
- the helper pair;
- sub_0adb4e0, which recreates the post buffers at g_1a75f30 +0x720 / +0x790 and 17 render targets of g_17a1290 from a HeapArena, then rewinds the arena with the inlined SetHeapCurrent and keeps the peak use in a static.

The 29 KB frame-target builder sub_0ad4210 is still open.

## TUs 1238, 1243, 1261 (render-45)

None has a path string; all three stay in `src/unsorted/` (tu_modules.csv: ndlib/render,
neighbour interpolation).

* **TU 1238** (`tu_1238.cpp`, 30 of 32): reflection plane manager `g_179ca70` (0xee0 bytes
  INFERRED): `+0x00` max mode, twelve 0x130-byte plane records at `+0x10` (record 0 is rebuilt
  every frame by `sub_0aa5810`; scripted records from `sub_0aa6500` live at index + 2, at most
  10), count at `+0xe50`, two 0x40-byte view blocks at `+0xe60`.  Callers: the reflection-plane
  script natives (nd-script-funcs.cpp), water-mgr.cpp (TU 1420), GameInitInternal and the
  pre/post-render frame hooks.  Records copy field by field because `Unk_Vec4` has a
  user-defined copy.  Not done: `sub_0aa5810` (3272 bytes, view-mode jump table 3..12, static
  record at 0x179d960) and its helper `sub_0aa6b60` (process lookup via `sub_0a7a3d0`, then a
  quaternion-to-basis quad build).  Prototypes are now in render.h (render-45 section);
  proposal: nd-script-funcs.cpp could drop its local copies of them.
* **TU 1243** (`tu_1243.cpp`, 10): `g_179f608`, a one-pointer slot for an RLE voxel occupancy
  grid logged in / out by data-loading.cpp (resource item type 0x36).  `sub_0aaf270` decodes
  one slice into a scoped temp buffer and returns 1 (empty cell), 0, or 2 (no data / outside).
  `sub_0aaf7a0` (3x3x3 neighbourhood) and `sub_0aaf920` (8 cell corners, pushed to a 32-entry
  debug list) have no references in the image.  Render relevance is only the module label.
* **TU 1261** (`tu_1261.cpp`, 6): sphere meshes.  Latitude / longitude sphere
  (`sub_0ac9ff0` sizes, `sub_0aca010` geometry; post-shape-win.cpp) and an octahedron sphere
  with per-LOD index lists (`sub_0aca400`, `sub_0aca440`; cubemap-set.cpp).  Kept as found:
  the two pole vertices of `sub_0aca010` have w = 0, ring vertices w = 1.

## TUs 1301, 1304 and 1308: render/lighting helpers with file-local globals (render-43)

None of these TUs has a path string; all three are in `src/unsorted/`.

* **TU 1301** (`tu_1301.cpp`) owns `g_1959c20` (at least 0x90 bytes):
  * Five constant allocators at +0x00..+0x20, with sizes 0x40/0x10/0x80/0x100/0x20.
  * Two buffer UAV/view pairs at +0x28..+0x40, recreated by `sub_0b0fa00` from `sub_0ad4210`.
  * Four +-1/size offsets of colour target 4 at +0x50..+0x80, set by `sub_0b0f7b0` and `sub_0b0f940` (BeginFrame).
  * Passes called by the render jobs:
    * `sub_0b0ff40`: four quads into sets 0x30..0x33.
    * `sub_0b10060`: a camera built from a light, set 0x34.
    * `sub_0b10320`: a luminance-weight compute pass (weights 0.2989/0.587/0.114).
    * `sub_0b104b0`/`sub_0b10760`: one compute pass from the camera projection, in a graphics-queue and an async-compute version.
    * `sub_0b10a10`: set 0x36.
    * `sub_0b10b40`: a quarter-resolution compute pass over target 4. g_181db24 +0x4a/+0x4b select `sub_0abdd50` 0x15/0x16.
  * The constant writers 0xb0fb00..0xb0fed0 have no direct callers; copies of them are inlined in the passes.
* **TU 1304** (`tu_1304.cpp`), used by RenderSsao and AppendAsyncComputeJobs, owns `g_1959d60`:
  * A 4 x 4 x 12 texture of random rotated and scaled 2D offsets, built by `sub_0b1d2e0` from an RNG seeded with 1 at +0x18.
  * Its view, and a 0x80-byte constant allocator.
  * `sub_0b1d960` fills the constants (camera projection, view settings block +0x270..+0x290) and a 0xd0-byte resource table.
  * The pass runs either as quads 0x6f..0x73 (sets 0xb/0xc) or as three compute shaders (render globals +0x4a8/+0x4b0/+0x4b8). Frame options +0x7d1 (skip), +0x42d (compute), +0x42e (filter steps through target 155) and +0x42f select the path.
* **TU 1308** (`tu_1308.cpp`) owns `g_1961b80`: a 32 x 32 texture made from the data block g_15262d0, plus its view (create/release). ssr.cpp binds the view.
* Open in TU 1301 and TU 1304:
  * The async-compute `sub_0b2c400` calls also pass r9 (a pointer into rodata), which the declared five-argument prototype does not cover.
  * What each pass computes is UNRESOLVED.

## render-53: TU 1345 completed (sun-shadow resolve) and TU 1441 (shader look-ups)

**TU 1345** (`src/unsorted/tu_1345.cpp`, 22 of 22; render-48 wrote the other 20):

* `sub_0b9c340` builds the 0x530-byte resolve constant block (allocator g_1a75f30 +0x510,
  file-local `Unk_SunShadowPsConsts`). It copies the cascade data of the caller's
  `Unk_SunShadowConsts`, which sub_0b9b630 filled, and for each of the 8 cascade cameras builds a
  texture matrix from the camera's +0x1c0 matrix (columns x * 0.5 + w / 2, y * -0.5 + w / 2,
  z, (0, 0, 0, 1)). It inverts that matrix with sub_0cd0c90 and multiplies it with the view
  camera's +0x1c0 matrix (inverse on the left) and +0x180 matrix (on the right). It also stores
  the projection reciprocals, the colour-target-4 size (1 / w is computed in double), the
  depth-bias terms by shadow-map size (frame +0x170), and the sub_0b87310 terms. The camera
  matrices at +0x180 and +0x1c0 lie in `Unk_RenderCamera::pad_100`; their roles are UNRESOLVED.
  The flag argument is tested as a byte, so the prototype now takes `bool` (both callers pass 1).
* `sub_0b9df20` is the compute resolve. It runs three full-screen passes (techniques
  0x4a / 0x4b / 0x4c), then 0x44 with three RW buffers, then two groups of three compute
  dispatches over ceil(h / 64) rows and ceil(w / 64) columns. The labels each group returns are
  waited on with sub_0b30710. The combine passes 0x47 / 0x48 follow, then an upsample 0x49 when
  g_181a770 +0x238 is set. That flag selects the colour targets one index higher, the depth
  views instead of the texture views, and half the size of depth target 1; it is INFERRED to
  mean half resolution.

**TU 1441** (`src/unsorted/tu_1441.cpp`, 9 of 9; no path string; the per-TU helper pair; no
static initialiser). These are inline copies of ingame-shaders.cpp's look-ups by shader key:

* `sub_0c27d50` and `sub_0c27e30` look up a pixel or vertex shader. They search the shader
  cache g_1a75700 first (side 0 or 1, used slots of its bitmap), then the g_178c798 group, and
  return the handle, not the slot.
* `sub_0c27f10` looks up a compute shader in the library only.
* `sub_0c280b0`, `sub_0c280e0` and `sub_0c27f80` search every material table (sub_0aff200,
  inlined GetMaterial assert) for the pass whose two shaders match a query's keys. `sub_0c27f80`
  keeps an original bug: it does not skip a NULL pass table.
* `sub_0c281a0` fills a record's three library slots.
* Prototypes are in the render-53 section of `unk/render.h`, for the TU 1317 callers.

## render-54: TU 1360 StitchCubemapJob and TU 1463 (src/unsorted)

**TU 1360** (`src/unsorted/tu_1360.cpp`): StitchCubemapJob (0xbaaa20) is now reconstructed; the TU is
complete. The job copies the 0x24c-byte block and frees it straight away (`delete`). Next it opens
`m_path` with flags 0x241 and the six `'<m_dir>/<face>.raw'` files (face names from sub_0ba3cf0), then
writes a 0x80-byte DDS header:

* size `0x200 >> m_04`;
* FourCC 0x71 when `!m_00 && m_01`;
* otherwise 32-bit RGB, with or without an alpha mask (rodata 0x1186fe0 / 0x1186ff0);
* caps 0x1008 and caps2 0xfe00.

For each face it does the following:

1. Reads 512x512 pixels (8 bytes each when m_01, else 4).
2. Mirrors them in x and then in y.
3. Box-filters them by `2^m_04`: half floats through inline half<->float helpers that ignore
   denormals and inf/NaN, or bytes clamped to 255.
4. When `m_00 && m_01`, re-encodes the half floats to BGRA8 with a shared scale in alpha. The scale is
   `max(r, g, b) / m_248`, clamped to [1e-6, 1] and rounded up to 1/255 steps; every value gets a
   powf of 1/2.2.
5. Writes `size` rows at the 512-pixel stride.

The original code has these defects, which the reconstruction keeps:

* If a face fails to open, the output handle is left open.
* The time-stamp counter is read and the value is never used (`UNRESOLVED`).

**TU 1463** (`src/unsorted/tu_1463.cpp`, no path; module ndlib/render/particle by interpolation):
10 of 15 functions are done. The five 2.7-3 KB vertex generators (0xc54200, 0xc54ea0, 0xc55930,
0xc563e0, 0xc56f90) were released.

* sub_0c53dd0 is the per-emitter setup that each generator calls first. It loads about 40 file
  globals (0x1aa2580..0x1aa2d48) from a file-local overlay `Unk_T1463Emitter`. It also resets the
  generator pair `g_153d888 = 16807` and `g_153d88c = 0x7ffffffe`.
* sub_0c53ce0 evaluates the curve table g_1aa2580 as a cubic Bezier. It uses segment
  `(uint32)t % g_118f330`, with g_118f330 = 0x21. This is an original bug: segment 32 reads 3 entries
  past the 97-entry table.
* sub_0c54da0 bumps the counters at +0xca0 and +0xca8. It also has four guarded function statics that
  are never used.
* sub_0c53cb0 computes a scale and bias. It is called from water-mgr (sub_0c1b3f0).
* Halves are packed by sub_0c63ac0 and sub_0c63970 in TU 1470 (declared only).

The shared-header additions are in the `render-54` section of `unk/render.h`.

### TU 1463 completed and TU 1337 (render-59)

**TU 1463**: the five generators are done, so all 15 functions are reconstructed. They share one
body, `Tu1463_Emit<kWorld, kDrift, kInstance>`. The template is INFERRED from four code shapes:

| Function | Form |
|---|---|
| 0xc54200 | kWorld |
| 0xc54ea0 | plain |
| 0xc55930, 0xc56f90 | kDrift (byte-identical apart from their constant pools) |
| 0xc563e0 | kWorld + kDrift |

For each particle record (0x40 bytes, from `+0xb90` or `+0xb98`), the body runs over g_1aa2c70
segments:

* It stops when the output (`+0xb48` or `+0xb50`, holding `+0xb58` bytes) has no room for one more
  record.
* The time is `27.3729 * m_b8 * g_1aa2d60 * (seed / g_1aa2d04)`. The seed is
  `((uint32)((j + 1) * 133) + record +0x30) * g_153d888 % g_153d88c`.
* Two curve points come from sub_0c53ce0, inlined, at `t + g_1aa2d08` and `t + g_1aa2d0c`. Three
  more generator steps make a jitter, scaled by `m_108`.
* The fade is `clamp(|A - g_1aa2b90| * g_1aa2c94 + g_1aa2c98) * g_1aa2ca4`.
* kWorld passes the points through the matrices at `+0x1e0` and `+0x1a0`. It limits their distance
  to g_1aa2c9c and maps the result through the matrix at `+0x120`.
* kDrift adds `m_250 * g_1aa2be0` to the second point.
* The segment end is then made at least `m_a0` long, times `m_ec`. It is bent towards
  `A + g_1aa2c60` by the fade and by `|dir . g_1aa2bb0|` within `m_248..m_24c`. The width is the
  normalised `(end - A) x g_1aa2bb0`.
* The output is four corners relative to g_1aa2bf0 (g_1aa2c10..c40), texture coordinates g_1aa2d4c
  and g_1aa2d50, and alpha values g_1aa2d3c..d48. These are packed by inlined sub_0c53c30 calls.
* sub_0c54da0 then gets the number of quads written. rsi is not set at that call.

Open points (UNRESOLVED):

* The constant sign arguments that inlining folded away. Bit 7 is set for corners 0 and 1 and clear
  for corners 2 and 3.
* What distinguishes 0xc55930 from 0xc56f90.
* The meaning of the bytes g_1aa2d38 and g_1aa2d39, which are cleared per record and never read.

**TU 1337** (`src/unsorted/tu_1337.cpp`, no path; module ndlib/render/post by interpolation): 7 of 8
functions are done. 0xb8c520 (11.5 KB) is skipped and stays unclaimed (render-73 released it
again; partial notes are in the file header).

* The first two functions are the helper pair.
* sub_0b8b520 and sub_0b8b920 are full-screen passes from colour target 28 to the back-buffer
  surfaces `m_7a08[frame % 3]`, after binding the surfaces of target set 85:
  * sub_0b8b520 uses technique 0x7d or 0x7e, chosen by the byte g_181a770 +0x7d2. Its 0x20-byte
    constants are 1/width and 1/height from g_179f820, then the dwords g_181a770 +0x1bc, +0x1c0,
    +0x1c4 and +0x7f0.
  * sub_0b8b920 uses technique 0.
* sub_0b8b730 is the graphics-queue compute version of sub_0b8b520. It uses shader render globals
  +0x4f8 or +0x500, UAV `m_7a10[frame % 3]`, and 8 x 8 groups.
* sub_0b8ba60 is a compute pass with a 0x44-byte SRT: target 28, `m_7a30[frame % 3]` and g_181a770
  +0x7f0.
* sub_0b8bbd0 is called by AppendAsyncComputeJobs. It is a ten-dispatch async-compute chain over
  colour targets 61, 122, 123, 124 and 147, at half the size of colour target 4:
  * It uses the sub_0b87310 outputs and the camera terms +0xa8 and +0xb8.
  * The tile sizes are 2 * g_181a770 +0x110 and 4 * g_181a770 +0x114.
  * Several stages use 1/48 rows and 64-wide groups.
  * Labels are waited on between the stages.

As in TU 1301 and TU 1304, every sub_0b2c400 call passes `r9 = ""`, which is outside the declared
prototype.

Shared header: `unk/render.h` gets a `render-59` section that declares sub_0b43ed0
(ndgi-orbis-device.cpp; it was defined but not declared).

### TU 1363 addition: render-1

I added sub_0bb2220 to `src/unsorted/tu_1363.cpp`. It strokes an arc of n segments from a0 to a1, radius r, through a 4x4 row transform, and draws two strips of 2n + 2 vertices into the dynamic stream. Two functions remain open there: sub_0bb1600 and sub_0bb5830, plus the walker sub_0bb3850.

### TUs 1284 and 1247 (paths unknown): render-1

- `src/unsorted/tu_1284.cpp`, 6 of 6: the helper pair and Unk_14f05d0 (declared in render.h). Unk_14f05d0 has a three-slot vtable at 0x14f05d0, its constructor sets +0x08 to -1, and it is constructed by sub_03082c0 and sub_031a6d0.
- `src/unsorted/tu_1247.cpp`, 3 of 3: the helper pair and a 0x18-byte record initialiser that has no callers.

### TU 1361 (path unknown): render-52

`src/unsorted/tu_1361.cpp`, 36 of 36 recorded. This is the bitmap-font text renderer, between the font loader (TU 1352) and glyph.cpp (TU 1356) on one side and the HUD draw queue on the other.
- **g_1a7c100** (0xe8 bytes): a spin lock, seven glyph screen scales (one per font) and a batch index at +0xe0. The members sub_0babc40..sub_0babf50 fill the scales and draw the four glyph batches. Batch 3 is drawn with shader set m_e0 of g_1a7b858, or set 0 when +0xe4 or g_1524a70 +0x20 byte +0x17 is set.
- **sub_0bac160** draws one glyph:
  - font 6 for language ids 0xf, 0x12..0x14;
  - character substitutions, and fallback fonts 3..6 (then '@') for a missing glyph;
  - clipping against the run's rectangle (+0x10..+0x1c, on when xmax > xmin) and the 4x4 transform at +0x50;
  - two copies, shifted by +-run +0x0c, in render-options mode 4.
- **sub_0bad240** is the line layout: kerning, tab stops, newlines and the `|name|` button markup of fonts 1 and 6 (parsed by sub_0baed70: string-id switch, joypad command aliases, `@C` / `@R` colours, line-scale table {1, 1.5, 0.8} indexed by g_1a7c1f0).
- **sub_0bae030** is the HUD text layout: word wrap, centre / right alignment, ellipsis, measure-only flag 4. It writes the extent back into Unk_HudTextParams +0x94..+0x9c and the end position into +0x00.
- **Callback:** the text-run block is 0xa0 bytes (Unk_NdTextRun, file-local). Unk_HudTextParams shares its first 0x94 bytes, and its +0xa0 is read as a draw callback (NULL = sub_0bac160).
- **Proposals:**
  - unk/ndlib-gui.h could declare that callback pointer at +0xa0, where it now declares the floats m_94[3] / m_a4.
  - glyph.cpp's Unk_GlyphBatch::Draw may have an unused fourth parameter: every caller here passes this + 0xc8 in rcx.

### TU 1465 (path unknown): render-60

`src/unsorted/tu_1465.cpp`, 12 of 13 functions (module ndlib/render/particle, between
particle-node-state.cpp TU 1464 and particle-make-instance.cpp TU 1466; no strings).  The particle
force fields of the update job, four particles per call in SoA form.

* `g_14f4310[10]` (.data.rel.ro): field functions by state `+0x9c` (types 0, 1 NULL; 2..9 =
  0xc5a590, 0xc5a750, 0xc5a800, 0xc5a9b0, 0xc5aaf0, 0xc5ac70, 0xc5af60, 0xc5b0a0).  Signature
  `(const Unk_PartSoa3* pos, Unk_PartSoa3* vel, __m128* kill, const Unk_PartFieldStateF*, float
  strength, __m128 dt)` [V register use in the callers at 0xc59fb5 / 0xc5a065]: `strength` is 1.0
  for the job's own states and a float of the definition (`+0x1cc + 4 * state+0x9e`) for the
  global records; `dt` is frames / 300 per lane.
* `sub_0c5b0e0`, the weight: shape test in the state's unit space (`+0xa0` rows; `+0x90` 1 box,
  2 sphere, 3 y cylinder), `+0x94` bit 0 inverts it, `+0x68` radius (-1 none); optional falloff
  `powf(clamp((5 - d) * 0.2, 0, 1), +0x64)` with d the world distance to `+0xe0`; a bool argument
  returns 1 - falloff (type 7 passes `+0x98 != 0`).
* Type roles [I]: 2 removes velocity along `+0x30`, 3 uniform force, 4 steering blend (cone
  `+0x70`), 5 radial push with weight floor `+0x74`, 6 vortex about `+0x40`, 7 weighted sum of five
  terms (`+0x78..+0x88`), 8 vector noise (`sub_0c3fca0`, TU 1448), 9 kill mask.
* `sub_0c5a500` (no callers, no table slot): UpdateJob::sub_0c504b0 without the age test.
* Not reconstructed (released): `sub_0c59710` (3566 bytes), the per-block driver (only caller
  UpdateJob::sub_0c4e950): a pre-pass over the global records (`UpdateJob::field_50`, 0x100 apart)
  keeping those whose `+0xf0` radius test passes for the block locator, then per four particles
  gathers SoA position / velocity, runs every job state and every kept global record through
  `g_14f4310`, and writes back through the locator inverse.
* Header (particle-ngen.h, render-60 section): `Unk_PartFieldStateF` (view of
  `Unk_PartFieldState` past `+0x7c`), `Unk_PartSoa3`, and `sub_0c3fca0` with `Unk_T1448Vec3x4`
  (identical copy of tu_1448.cpp's file-local struct).  Proposal: merge the view into
  `Unk_PartFieldState`, and have tu_1448.cpp use the header struct.

### TU 607 (path unknown): the game's message manager (render-1)

`src/unsorted/tu_0607.cpp`: 15 of 15 recorded.
- **Header move.** The base types of nd-message-manager.cpp (TU 856) moved unchanged into the new header `unk/nd-message-manager.h`: Unk_NdMessageDef, Unk_NdMessage, Unk_NdMessageSlot, the script observer classes and Unk_NdMessageManager. The header also declares the base constructor 0x840f90, which is still not reconstructed.
- **Derived class.** Unk_14c7a58 (vtable 0x14c7a58) adds two bytes at +0x1c5 / +0x1c6, placed in the base's tail padding.
- **What the TU defines:**
  - the two instances at g_15ffd10 (0x1d0 apart), built by the static initialiser;
  - the base's empty slots vf_28 / vf_30;
  - the slots vf_10, vf_38, vf_50 and vf_58;
  - the native player-teach-combo.
- **Overrides (render-61, 15 of 15 recorded, all compile / MISMATCH):** vf_00 0x613400 repeats the base draw (clock test first, flag 2 + message +0x3e skip sub_0bc8af0, no 0xafc2fd1c gate on the start sound, m_99 set on every later exit) and draws through the HUD layout LookupPointer(0x9353ed16): text box lerp +0x660/+0x690, offset lerp +0x600/+0x608, backing quad +0x620/+0x640 (colour 0,0,0,0.5) when sub_0af9d10 accepts +0x610; flag 0x100000 uses the box at [layout +0x78] +0x18 +0x284, and two text ids prefix a net player name ("%s %s"). The text goes to sub_0af48c0 as the format string (original). vf_08 0x613ea0 adds player state 0xf60bc7de / sub_0459b30 and a weapon-ammo test (weapon slots +0x6b8 < +0x6c0, inventory +0x11c0 slot +0xa8). vf_18 0x614260 tests the joypad stick rotated by the inverse player rotation (flags 0x1000/0x8000/0x2000/0x4000, threshold 0.8), then 0x10000000 / 0x10000, then the base, then flag 0x8000000 with g_15f5110 +1. vf_40 0x614000 drives g_15f5110 +0x13a / +0x139. vf_48 0x6143e0 is the base slot without the 0x20000 test, stores the owner in g_15f5110 +0x198 / +0x1a0 and falls back to sub_04a4e70.
- **Header changes (render-61):** nd-message-manager.h declares the base helpers sub_0841c50, sub_08436f0, sub_0843ae0, sub_0843b10; game-player.h declares sub_04a4fb0 (+ Unk_04a4fb0Out), sub_04a4f90, sub_04a4e70, sub_0459b30, sub_04fdc60; state-script.h declares sub_0777300 and sub_0769800.

## render-56: TUs 1314 and 1317 (ndgi, src/unsorted) and TU 1238 sub_0aa6b60

**TU 1314** (`src/unsorted/tu_1314.cpp`, 19/19): typed buffer creation wrappers between
ndgi-orbis-device.cpp (TU 1313) and frame-submission.cpp (TU 1315). Each copies the 4-byte
allocation context, packs a two-qword description (q0: size, kind bits 0x1/0x2/0x4/0x8/0x80 << 32,
bit 53 for usage 1 / raw, bit 52 raw read-write, bit 54 structured; q1: usage word, stride << 16)
and calls `sub_0b430f0` (returns the buffer, always named) or `sub_0b43500` (writes `*ppBuf`,
returns a bool, named on success). Debug names: VertexBuffer, IndexBuffer, ConstantBuffer (size
rounded to 16), StructuredBuffer, RwStructuredBuffer, RawBuffer, FeedbackBuffer (copy of an
existing buffer's description via `sub_0b43550`, q0 high dword cleared, q1 low dword 3),
NullBuffer. `sub_0b49990` / `sub_0b49ac0` / `sub_0b49c00` create the default views: 16x16 zero
and 0xff textures (format 0x1c, memory type 0xe) in `g_1a39230` / `g_1a39238`, a 1x1 six-face
texture in `g_1a39240`, and the view of a 4-byte buffer (memory type 0xf) in `g_1a39248`.

Declaration conflicts left in place (render.h is append-only): `sub_0b492c0` is declared by
render-48 as returning void, `sub_0b496e0` / `sub_0b497f0` / `sub_0b49900` (o55-rnd-6) as
returning `uint32_t`, and buffers.cpp keeps file-local `Unk_Buffer` / `Unk_GpuFormat` forms of
`sub_0b492c0`, `sub_0b493f0`, `sub_0b495f0`, `sub_0b496e0`, `sub_0b497f0`. All of them return the
creation byte in `al` [V 0xb4934e, 0xb4965c, 0xb4974c, 0xb49874, 0xb49974]; the definitions use
`bool` with `void*` device parameters (so they are overloads of the header forms). Proposal: the
owners switch those declarations to the tu_1314.cpp prototypes. **Resolved by render-64** (see
"render-64: TU 1314 declaration fix" below).

**TU 1317** (`src/unsorted/tu_1317.cpp`, 19/21): PM4 command-buffer debugging. A packet walker
(`sub_0b4eea0`, callback per type-3 packet), hex dumps (`sub_0b4ef30`, `sub_0b4f300`) and the
frame dump `sub_0b4f020` (register names through `sub_0b4ec60` for SH registers and `sub_0b4c800`
for context registers; shader look-up `sub_0c27d50` / `sub_0c27e30` when a SET_SH_REG starts at
SPI_SHADER_PGM_LO_PS / _VS). All walkers keep an original bug: a type-1 header never advances
the cursor (infinite loop). With `g_181a770[0x40]` set, opcode-0x79 blocks (first payload dword
0x342, second with bit 31) are skipped with their embedded packets. The dumps format into stack
buffers that are never read. Packet writers into caller buffers through a stack Gnmx context
(`sub_0b4fb30`, `sub_0b4fbc0`, `sub_0b4fc50`, `sub_0b4fcd0`) return the byte size; `sub_0b4fd30` /
`sub_0b4fd60` write a SET_SH_REG of PGM_LO_PS / PGM_LO_VS but return 0x14 for 0x18 bytes, and
0xb4fd60 stores `addr >> 32` where 0xb4fd30 stores `addr >> 8` (kept). `sub_0b4fdc0` /
`sub_0b4fe40` write a 0xdeadcaab marker packet that `sub_0b4fda0` recognises. Reconstructed later by
render-73 (see that section):
0xb4c800 (9299-byte context-register name switch) and 0xb4f4d0 (1632 bytes: dump, two inlined
bit-set walks with empty bodies over +0x1c00 (16 qwords) and +0x1d00 (12 qwords), then a shader
look-up).

**TU 1238** `sub_0aa6b60` (added to render-45's file): for a record with flag 0x100 (ids at +0x118
process user id / +0x11c joint id, sizes +0x110 / +0x114) it finds the joint locator and returns
four corners (position +/- X * w/2 +/- Y * h/2, w = 1) and the plane (Z axis, w = dot3(pos, Z)).
`sub_0aa5810` (3272 bytes) was reconstructed later by render-73 (see that section).

Shared-header changes: `unk/render.h` sections render-56 (TU 1314: `sub_0b430f0`, `g_1a39238`;
TU 1317: `g_14f09c0`); `unk/gnmx.h` section render-56 (`sub_0dd9a80`, `sub_0dfd0a0`).

## ndlib/fx/fxmgr.cpp (TU 1162; render-42, completed by render-57)

The effects manager `g_172e520` (declared `U8[]`; fields by offset, layout in the file header of
`src/shared/ndlib/fx/fxmgr.cpp`).  66 of 66 functions.  render-57 added the last 16:

* **Lifetime.**  Constructor `sub_0a33bb0` (masks, wet rectangles, wetness probes, lock, the
  MaterialDescObserver of tu_1166.cpp at +0x10fe0, then the settings block of `sub_0a33aa0`
  inlined at +0x10), destructor `sub_0a33dc0` (cast job, wet rectangles and masks in reverse; no
  call for the observer), static initialiser `sub_0a37d30` (constructor + `__cxa_atexit`).  All
  three are written as plain functions over the byte array, so `g_172e520` stays `U8[]`.
* **Init / materials.**  `sub_0a33ed0` registers the observer and sets up masks, DameMask (32 x 32)
  and the wet-rectangle slots (render-target sets 0x65..0x6c).  `GetMaterials` [N] reallocates the
  0xb0-byte unit array (`new (ctx 0x36, align 0x80) Unk_FxUnit[n]`, assert 'm_fxUnits != NULL')
  and binds each unit's beam and cap material (both required) from the description at +0x10fb0.
* **Per frame.**  `sub_0a348e0` (GameLoopUpdate) clears the laser list and unit counters, sets the
  time (+0x08 = clock frame / 300) and allocates the frame block's 0x10-byte snow state (+0x178;
  ground 1, sky 0, water 1; +0x00 later holds the 'FxWork' graphics context).  `sub_0a34ac0`
  (PreRenderFxWork) fades the masks and adds five debug lasers when settings byte +0x48 is set.
  `sub_0a350c0` (RenderFrameJob) is the 'FxWork' pass.
* **Lasers.**  `ComputeLaserVertexStream` [N]: ranges per unit (8 beam vertices per use, 4 per
  enabled cap), buffer of 0x50-byte vertices (context 0xc, 0x80-aligned, assert 'pBuffer'), two
  crossed beam quads per laser plus the caps.  ORIGINAL BUG kept: in the end-point cap the +0x30
  word of the second vertex is never written (the first vertex's is written instead).
* **Wetness / tu_1163 helpers.**  `sub_0a35dd0` forwards 17 arguments to `UpdateWetness`
  (wetfx.cpp, not reconstructed; declared as a free function).  `sub_0a37520`, `sub_0a37710`,
  `sub_0a378e0` evaluate the tu_1163.cpp noise functions with the parameter block of `sub_0a37420`.

Build (render-57's 16, stock clang 3.8.1): MATCH 1 (`sub_0a37d30`), MATCH* 3 (`sub_0a33dc0`,
`sub_0a34730`, `sub_0a35dd0`), MISMATCH 12 (register allocation, store merging; sizes within
about 10 % of the original, ComputeLaserVertexStream 2711 vs 2896 bytes).

Shared header (`unk/ndlib-fx.h`, section `render-57`): declarations of the fxmgr entry points,
`UpdateWetness`, and `sub_0a3d960` bound by `__asm__` label to `_ZN11Unk_14ec310C2Ev`.

### Proposals / open questions (render-57)

* Move `Unk_14ec310` (and the `Unk_ScriptObserver` copy it derives from, now duplicated in several
  .cpp files) into a header, so `sub_0a33bb0` can construct it normally instead of through the
  asm-labelled `sub_0a3d960`.  This is not a pure move today (the base class is file-local in
  lensflare.cpp, music.cpp, conversation.cpp and others), so tu_1166.cpp was left unchanged.
* `src/shared/gamelib/script/nd-script-funcs.cpp` declares `sub_0a34730(void*, I32, bool, int)`
  locally; the definition is `sub_0a34730(U8*, U32, bool, bool)` (index compared unsigned
  `ja` [V 0xa347b0], fourth argument tested as a byte [V 0xa347b2]).  The owner of that file
  should switch to the `unk/ndlib-fx.h` declaration (the mangled names differ).
* `sub_0a35270` clears a wet-rectangle slot's clear request and then calls `sub_0a39810`, which
  sets it again; whether that is intended is UNRESOLVED.
* Roles of the `UpdateWetness` arguments and of the TU 1432 laser fields +0x20 / +0x30 are
  UNRESOLVED.

### TU 1459 and TU 1461 (path unknown, label ndlib/render/particle): water code (render-51)

Both TUs are labelled ndlib/render/particle by neighbour interpolation, but their content is **water** code. They keep that label and stay in `src/unsorted/`. Both start with the ndlib helper pair (`ND_TU_STATIC_HELPERS`).

- **TU 1459** (`tu_1459.cpp`, 22 of 36): the water ripple grid.
  - Evidence: the strings "ripples-grid-t0/t1/t2-buffer/-texture", "RipplesWork" and "WaterBump Work". Every caller is in water TU 1415, and timing uses the water time on g_1a999a0 (+0x5e8 + +0x5f0).
  - The grid object is a file-local overlay: size and cell count, a corner vector, an update stamp and flags, and three read/write buffers plus texture, UAV and view.
  - Ripple points and segments (at most 40 each) are queued into the per-frame block at `sub_09b1f00() +0x180`.
  - The 14 GPU-command functions (buffer creation, compute dispatch, constant buffers) are not reconstructed.
- **TU 1461** (`tu_1461.cpp`, 19 of 19): water-manager debug text and the material observer.
  - Two debug-print functions cover time, clipmap/displacement flags, grids, unit counts, buffers, rain and shape wave. The per-unit rows are compiled out; only the list walk remains.
  - The `WaterMgr::MaterialDescObserver` script observer [N: puts strings] has vtable 0x14f42c0. Its instance is at g_1a999a0 +0x3d30, constructed by water-mgr.cpp 0xc17510.
  - OnSymbolImported calls 0xc18790 twice when the symbol matches. Kept as compiled.
- Shared-header additions (render.h, render-51 section): sub_0c18790, g_153d6f0 ("No "/"Yes"), g_1aa2e10, sub_0c63920 (TU 1470 packed-normal unpack).
- Proposals:
  - Move both TUs to a water module label (TUs 1415/1416/1420 are ndlib/water).
  - Put the script-observer base class, now copied in several files, into a header.

## render-55: TUs 1287 and 1285 (src/unsorted) and TU 1341 sub_0b93f40

### TU 1287 (path unknown, label ndlib/render/gui): the subtitle display

`src/unsorted/tu_1287.cpp`, 15 of 15. The object is g_181dc20 (layout `Unk_181dc20` in unk/ndlib-gui.h,
render-55 section): 8 queued slots (0x1c bytes, sorted by delay), 2 on-screen lines (0x20 bytes),
the line count +0x120, a tick +0x124, x / base y / maximum width / scale at +0x12c..+0x138 (300,
620, 680, 1.0), a registered setting +0x13c and the enable flag +0x140 (set by languagemanager.cpp).
- sub_0af1550 queues a text id (subtitles db, then common db). Text tags: "|@n|" delay in 1/29.97 s,
  "|#n|" extra time, "|!...|" keeps the slot alive in sub_0af1ca0 (purge, run for 600 ticks
  after sub_0af1e10). Tag parser sub_0af1a40: once a negative tag is seen, later tags are negated
  too (sign flag never reset; kept).
- sub_0af1e90 (update + draw, callback sub_0bae030 via sub_0af1e80): splits text to the width with
  sub_0af2e20 (whole words, then UTF-8 characters), eases lines in steps of 35 units at 150 / s,
  measures each line with text-params flag 4 and draws it with the callback. Original bugs kept:
  the text copies are never freed (scoped temp allocator); a missing text makes it `strncpy` into
  a NULL pointer; the "differs" test is true when any queued id differs from any line id.
- Shared-header changes: unk/ndlib-gui.h render-55 section (layout and the TU's other functions);
  unk/movie.h `sub_0af1550` arguments 3 and 4 changed from `uint32_t` to `bool` (the body reads
  only the low byte, `movzx r15b` / `movzx cl`; callers pass 0).
- Proposal: languagemanager.cpp can drop its local `Unk_181dc20` view (+0x140) for the header one.

### TU 1285 (path unknown, label ndlib/render): rects and debug widgets

`src/unsorted/tu_1285.cpp`, 31 of 31. vt_14d7f10 has only two slots (0x6f6680 / 0x6f66a0, the rect
get / set slots of Unk_Widget_717; the next vtable starts at 0x14d7f30). The constructor 0xaef940
is now `Unk_Rect_14d7f10::Unk_Rect_14d7f10()` (screen edges g_179f820 +0x40/+0x48/+0x3c/+0x44).
The rect-relative helpers forward to sub_0ac50e0 / sub_0ac55d0 / sub_0ac5250 / sub_0ac57c0 /
sub_0ac4e40 and the text printers sub_0badd50 / sub_0badc90 / sub_0bade20 / sub_0bad000; the
four corner variants sub_0aefba0..sub_0aefc60 ignore their third argument.
A container widget (vtable 0x14f05f8, 11 slots, constructor 0xaeffc0: 32 child pointers at +0x18,
count +0x118, captured child +0x11c = -1, side +0x120 = 1) forwards pointer events to the visible
child under the point in child coordinates, draws (+0x48) and lays out (+0x50: takes a strip of the
parent with the inlined sub_0aef970) its children. A root subclass (vtable 0x14f0660) adds slot
+0x58 (0xaf06a0), which reads the mouse state at g_1524a70.field_18 +0x31c..+0x344. The event slots
take a point (two floats in one xmm), which contradicts Unk_Widget_717's parameterless slots, so
the widget classes are file-local (as tu_1365.cpp does). 0xaf0770 (returns true) is the base slot
+0x10, also used by the TU 1365 widget.
- Shared-header changes (unk/ndlib-io.h): `Unk_Rect_14d7f10` gets its constructor and its two real
  slots (`vf_00` returns the rect, `vf_08` sets it) in place of `virtual void vf_00()`; render-55
  section with sub_0aefab0..sub_0aefe60. tu_1365.cpp still declares sub_0aef940 as a free function
  `void sub_0aef940(void*)` and the helpers file-locally: proposal for its owner: include the
  header declarations and construct the rect with the constructor.

### TU 1341 sub_0b93f40 (render-55)

The sky-fog constant block (5117 bytes): about 300 field copies from the view settings
(pView->m_10 +0xfc..+0x1088) to the block (+0x000..+0x5c3), height-fog terms (expf), an exposure
scale (exp2f of +0xb14 times a float at view +0x20 ->+0x210), eleven colour records built by the
inlined sub_0b93ed0 (the first times an all-ones colour, folded away; INFERRED), a normalised
direction (UnkR_Normalize), sub_0b870b0's scale / bias, and a direction from two angles in degrees
(cos / sin through _FSin). Shared-header change: unk/render.h render-55 section declares
sub_0abb160 (defined in tu_1250.cpp). Compiles; MISMATCH (the original unrolls the record loop and
moves pairs of fields as 64-bit loads).

### render-58: particle.cpp (TU 914) and post-shading-win.cpp (TU 1336) leftovers

* particle.cpp: added UpdateRenderEvents 0x8ca140 (render events of type 3 build a
  DynamicGameLight on the stack and add it to each view's light list; a def id at +0x50 adds a
  flare through slot 1 of *g_173f590, view class Unk_173f590Flare in unk/render.h), UpdateRegions
  0x8cb3e0 (region tags 0x1cf04f9e -> +0xd38 entries; +0xd80 holds level handles keyed by Level*;
  the +0xd38 value's field_08 is a particle reference), the game update 0x8cc530 (writer lock,
  frame input block, timed passes into stats +0x90..+0xa0), the manager initialisation 0x8c5200
  (engine, renderer, table Inits, 2 x 20 ray-cast requests, cast-job memory +0xf00 / size +0xf08)
  and UpdateBlocks 0x8c6630 (slot use counts, collision block lists, ray-cast double buffer).
  Still open: UpdateEvents 0x8c8630 (5317 bytes).
* post-shading-win.cpp: the static initialiser 0xb8aa00 is written as copies from the extern
  rodata symbols g_1181440 / g_1181940, so the shader name table data is not reproduced.

### render-1: TU 1278 completed (sub_0ae5380, post-processing debug menu)

`src/unsorted/tu_1278.cpp` now has all 7 functions. sub_0ae5380 (22958 bytes, caller sub_08b4ac0)
builds the "Post Processing..." menu: HDR Tonemapping (with a Tonemapping submenu), Depth Of
Field, Motion Blur, then Bloom, Tint, FXAA, LUT, Film Grain, Volumetric Flare, Vignette, Color
Blend and Under Water Fog. It has about 280 items over the settings g_181a770, g_1a88070 and
g_15260e8. Its five enum tables are guarded function-local statics (0x181a4e0 post modes,
0x181a570 exposure methods, 0x181a5d0 tonemap types, 0x181a610 LUT modes, 0x181a730 depth-buffer
sizes). The Bloom menu chooses between two item sets on g_181a770[0x214]. The items were
transcribed with a register-tracking pass over the disassembly, and the branch, the shared tail
call and the 0x4b0-byte LUT chooser were checked by hand. The new render.h declaration is
`sub_0a317c0`, a bool-item callback (prototype INFERRED). Build: MISMATCH (default clang).

* **render-62 (TU 1325, meshraycaster.cpp):** CastRequestedRays 0xb5ce60 (9.9 KB) added; the file is
  now complete (22 of 22). The levels of the frame (table at frame params +0x1c0, read under the
  +0x350 reader lock) are skipped for three ids and by level flags at +0x11c (+0x120 in a render-frame
  job). For each level, one of three things happens. With setting +0x3b0, one kd-tree cast per ray is
  queued as a `CastRayAgainstPrimitiveTree` job (level +0x150; a level without a tree is reported
  once, flag 0x4000). Otherwise each geo-group mesh with flag 8 is box-tested against the rays,
  transformed by (level locator)^-1 * (mesh rows +0x10..+0x40)^-1. With setting +0x3b3 the test is
  per sub-mesh box (+0x300 of the 0x390-byte records). The foreground uses the `g_17a8d00` kd-tree
  (+0x4e0, setting +0x3b1) or the instance list of the fifth argument (instance flags +0x198, mesh
  at +0x1a0). Tree hits are sorted (0xb5f550) and grouped by (level, object); each group becomes one
  0xb78460 dispatch, with its distinct primitive indices as the sub-mesh list. The 0x20-byte
  statistics block at cast +0xd28 (`Unk_MeshRayStats`, roles from the stats print) and the
  high-water marks at impl +0x182e0 are laid out. New render.h declarations (section render-62):
  `sub_0b78460`, `g_1aa4930` and `g_1b768c4` (as `Unk_KdStatsTotals`; the struct is file-local in
  kd-tree.cpp). Original behaviour kept: the mesh-box result is unused in the sub-mesh path, the
  foreground tree casts use level id -1, and the hit groups do not NULL-check the level. Build:
  MISMATCH (default clang). Unresolved: the three level ids and the level/instance flag bits.

## render-64: TU 1314 declaration fix

Sanctioned clean-up of the conflicting declarations of the TU 1314 buffer wrappers `sub_0b492c0`,
`sub_0b493f0`, `sub_0b495f0`, `sub_0b496e0`, `sub_0b497f0` and `sub_0b49900`. One prototype each,
declared once in `unk/render.h` (next to the o55-rnd-6 post-buffer callees) and identical to the
tu_1314.cpp definitions:

* Return `bool`: the result is the sub_0b43500 byte (`mov al, bl`) [V 0xb4934e, 0xb4965c,
  0xb4974c, 0xb49874, 0xb49974].
* First argument `void** ppBuf`, not `Unk_Buffer*`: it is only forwarded to sub_0b43500 (which
  writes the handle) and sub_0b2db90; tu_1301, post-shading-win.cpp, meshraycaster.cpp,
  mesh-gpu-inst.cpp, tu_1345.cpp and mesh.cpp (+0x2e0 is a `void*`) all pass bare handle slots, and
  buffers.cpp now passes `&m_pMemory` (offset 0, same code).
* Device `Unk_GfxDevice*`: rsi is never read, only forwarded to sub_0b43500, which takes
  `Unk_GfxDevice*` [V abi]. Callers holding a `void*` device cast it (buffers.cpp, mesh.cpp,
  mesh-gpu-inst.cpp), as those files already do for sub_0b43500 / sub_0b43a10.
* Context `const Unk_AllocContext*`: rdx is dereferenced for one dword copied into a local context
  [V abi]. buffers.cpp's by-value `Unk_GpuFormat` reached the callee through the same hidden pointer;
  its forwards now copy the format into a local `Unk_AllocContext` and pass its address (the
  original also copies it into a stack temporary first [V 0xb55feb..0xb55ffa]).
* `sub_0b497f0`'s raw flag is `uint8_t` (`test bl, bl` [V 0xb4981b]; the callers pass a byte).

Removed: the render-48 `void sub_0b492c0(...)`, o55-rnd-6 `uint32_t` forms of `sub_0b496e0` /
`sub_0b497f0` / `sub_0b49900`, the render-43 `sub_0b493f0` with a `void*` device and the render-1
`sub_0b495f0(Unk_Buffer*, ..., Unk_GpuFormat, ...)` (replaced by pointer comments), and buffers.cpp's
five local wrapper declarations. buffers.cpp now includes `unk/render.h` and uses its `Unk_GpuFormat`
/ `Unk_Buffer` / `Unk_RwBuffer` (its identical file-local copy removed, as the o55-ndfx-2 note asked).
Call sites adjusted: tu_1345.cpp (the format is now an `Unk_AllocContext`), mesh.cpp 0xb72ab0
(local context instead of `Unk_GpuFormat(0x10)`, no `Unk_Buffer*` cast), mesh-gpu-inst.cpp 0xb50600
(device cast). Still open: buffers.cpp keeps file-local declarations of `sub_0b43a10`, `sub_0b423c0`,
`sub_0b41620`, `sub_0b421e0`, `sub_0b43550` and `sub_0b43570` with `Unk_BufferView` / `Unk_Buffer`
parameter types; render.h declares them with `void**` / `void*` (and twice for sub_0b41620,
sub_0b43570 and sub_0b43550), so they remain overloads. Not part of this fix.

### TU 1363 completed (render-63)

`src/unsorted/tu_1363.cpp` is now complete (11 of 11). render-63 added three functions:

* **sub_0bb1600** draws a circle outline. It makes n points (step 2 pi / n, starting at (1, 0)) with the same
  per-point SIMD as sub_0bb2220, then draws two strips of 2n + 2 vertices with primitive 9. The strips are
  closed with point 0. If n == 0, the closing pair reads zero-length stack arrays. This is original behaviour
  with no guard.
* **sub_0bb5830** draws a filled circle on the same ring. First it draws n + 2 vertices with primitive 7:
  the transformed centre, the n points, then the centre again (not point 0) [V 0xbb5e57]. Then it draws the
  outer edge strip (point - normal) with primitive 9.
* **sub_0bb3850** is the walker. Its arguments are: the node list {count, node pointers}, the parameter
  floats, the rows, the colour multiplier, a vector d and a width scale. Each node has a 32-bit type hash at
  [node - 4] and holds {base value, key count, keys}. Each key is {param index, lo, hi, value}. The key weight
  is the saturated value of (p - lo) / (hi - lo). If the weight sum is below 1, (1 - sum) times the base value
  is added. If it is above 1, the result is normalised; the colour uses an rcp + Newton step. Node hashes:
  0xfe9af389 filled circle, 0xee7604ed outline, 0x9026612c arc (degrees), 0x6942d96e quadratic,
  0xed3d0e3c line, 0x1a49949c cubic, 0xee3053ec quad. For 0x9990c714 (group) it recurses with
  rows' = Scale(sx, sy) x Rot(angle) x Translate(tx + k d.x, ty + k d.y, k d.z) x rows, using affine row
  products. The colour and width scale are passed down. Original quirk: the arc's end-angle sum starts at
  1.0 [V 0xbb4119]. The type hashes have no names (UNRESOLVED; they are probably DC type ids).

Shared header: the `render-63` section of `unk/render.h` declares sub_0ba9d30 and sub_0ba9df0 (TU 1359;
both are empty). Build: MISMATCH (default clang).
## PR #4 merge integration notes

* The ND HUD element and game HUD element had the same inferred class name but distinct vtables and layouts. The ND HUD type is now called `Unk_NdHudManagedElement`; its C++ symbol markers were updated to match. The game HUD `Unk_NdHudElement` remains separate.
* `Unk_HudTexRef` is a 12-byte `{id, kind, index}` value. Its first eight bytes also expose `m_table` as a packed 64-bit view for existing menu and trophy callers; ND HUD code accesses the same bits as `m_words[0..1]`.
* `Unk_RenderCamera` exposes the two bytes at `+0x271/+0x272` as `pad_271[2]`, which existing menu code writes.
* The menu treasure scene includes `unk/foreground.h` for the typed `g_17a8d00` declaration, and kernel event-queue imports share C linkage across `render.h` and `sce-kernel-io.h`.

### hud-inventory.cpp (TU 620): render-66

- **0x637a90** `Unk_14c80a8::Draw` (vtable 0x14c80a8 +0x18) is reconstructed; it compiles and is a MISMATCH.
  - `this` is not read. The function draws from G = LookupPointer(0x9353ed16): it searches entries in the layout G +0x28 and reads the block at G +0x50.
  - Frame: the rect L +0x18 is drawn as four quarters, rotated by multiples of pi/2.
  - The slot offsets come from one inlined switch, `Hinv_SlotOffset`, with jump tables 0x10fd948 and 0x10fd958. Slots 0..3 are fixed offsets. Other slots are stepped by the signed sub-index obj +0x12d4.
  - The selected slot shows a scrolling carousel: records of obj +0x21a8 / +0x2328 (0x30 bytes each), animated by the timers obj +0x5d8 / +0x5dc and the direction obj +0x5e0.
  - List A goes to the left and list B to the right. Both are looked up with ids chosen by g_15dee08 +0x32.
  - Markers L +0x298 are drawn, with caption 0x1dc8558d unless player stat 0x5245fa93 is at least 3.
  - Original quirk kept: the list B loop is bounded by list A's count.
  - The carousel's pointer array is INFERRED to hold 8 entries (its stack slot ends at the next live local).
- **0x62c2d0** (page 0xeab3b071) is reconstructed; it compiles and is a MISMATCH.
  - It draws from a 0xa48-byte stack copy (memcpy) of LookupPointerInModule(0x9353ed16, 0x863652c5) +0x5e8 -> +0xe90.
  - Callees `sub_06c2540` (process-weapon-base.cpp) and `sub_045b4a0` (player-inventory.cpp) are declared in `unk/game-net.h` (render-66 section).
  - Original quirks kept: `sub_06c2540` is called only when the selected index is non-zero; the selected inventory record is read without a NULL test.
- **0x62eb40** (page 0xae4531e0) is reconstructed; it compiles and is a MISMATCH.
  - Gated on `sub_0403a70(g_15dd368)` and `GetMeNetPlayerTracker`. L = LookupPointer(0x9353ed16) +0x5e8; record columns are obj +0x24fc (0x24 bytes each, count +0x258c), booster columns follow them (ids obj +0x2590, count +0x25b0).
  - Booster icons come from `sub_0403820` -> `sub_0af6920`; their height is scaled by the texture's height / width (`sub_0409f40`, `sub_0b3fa80`).
  - `sub_0403a70` and `sub_04052b0` (booster description) are declared in `unk/game-net.h` (render-66 section).
  - UNRESOLVED (kept): the row bar of the current record is drawn from a local that is not written when the record's +0x10 is not positive.
- Still open: 0x6298f0 and 0x6327d0 (released, not claimed).
- Proposal for render-47's section of render.h: the comment on `Unk_14c80a8::Draw` still says "(not reconstructed)".

## render-73: TU 1317 sub_0b4c800 / sub_0b4f4d0, TU 1238 sub_0aa5810

* **TU 1317** is now complete (21 of 21). `sub_0b4c800` maps a context or SQ_TEX_RESOURCE register
  byte address to its name. The names were taken from the 387 binary-search leaves, and the compares
  are signed, so the argument is `int32_t`. `sub_0b4f4d0(Unk_DrawReplayState*)`, called by
  ScanForUncompletedDrawCalls, does three things. It hex-dumps the recorded packets (+0x9d68, count
  +0xdd68) into a stack buffer that is never read, with no bound check (an original overflow, kept).
  It walks two register bit sets with empty loop bodies (+0x1c00: 0x400 context registers;
  +0x1d00: 0x300 SH registers). Then it looks up the bound shaders by program address: the
  compute shader when +0xdd70 is set, otherwise the VS/PS pair from the material at +0xdd78
  (its +0x28), or else from the library and every material table. The SH register file is at
  +0x1000 (+0x1020 PGM_LO_PS, +0x1120 PGM_LO_VS, +0x1830 COMPUTE_PGM_LO); this role is INFERRED.
  The shared records are in `unk/render.h` (render-73 section). Proposal for render-53:
  `tu_1441.cpp` could replace its file-local `Unk_T1441Query` / `Unk_T1441Keys` with
  `Unk_ShaderKeyQuery` / `Unk_ShaderKeySlots`.
* **TU 1238** is now complete (32 of 32). `sub_0aa5810` builds the plane record of a view; the
  details are in the comment above the function. In outline:
  - When the settings flag g_1a85e50 +0x1044 is set, it returns a fixed record.
  - When the frame float (g_1524a70.field_18 +0x60) is 0, it returns the last record (a
    function-local static).
  - Otherwise it builds the record from a switch on the view mode: 3, 5, 6-8, and 9, 10, 12.
    Cases 9, 10 and 12 fall through in that order.
  - Original quirks kept: ids +0x58 / +0x5c are stored from locals that only mode 5 assigns;
    mode 12 calls `sub_0aa6b60` n times on the same record (view + 2); mode 9 takes both lerp
    ends from the same first record.
* **TU 1337** 0xb8c520 is still open. render-73 released it again; structure notes are in the file
  header.

## render-80: TU 613 sub_061c240 and TU 617 Unk_Hud14c7dd8::vf_68 (src/unsorted)

* `tu_0613.cpp` 0x61c240 (2624 bytes; TU 623's Draw slot calls it on element +0x7d0): for each of
  the up to eight entries, frees those without flag 4 and draws the rest once: the node of the
  layout +0x5f0 list whose key is the entry's m_14 (else a local default from the layout +0x28
  record list, +0xa8 / next +0xd0, texture by name +0x30, aspect +0x44 / +0x48, colour layout
  +0x78 +0x9c) gives texture, scale, two colours, a number and a text id. The point is projected
  with sub_0af7260 (margins 170 / 110); icon quad sub_0af6de0; off screen a pulsing arrow
  (sub_0af6c00, colour quantised to bytes); sub_0644a10 when entry m_18 >= 0; "%i" number and the
  "common" text (sub_0be50f0, used as the snprintf format) through sub_0baeca0.
  Original behaviour kept: the fallback node's +0x34 is read without being written.
* `tu_0617.cpp` 0x622790 (3794 bytes), type 1 event slot +0x68: background quad as in the type 2
  event (batch = pWin), then two three-slot loops (unrolled in the image) over sheet
  LookupPointer(0x068cd459): sub_0626e30 (material sheet +0x1c) and sub_06274b0 (cell +0x18 of
  sub_045a0d0(m_00)), with quarter masks of m_0c and m_04 per slot (q = n / 4 compared unsigned,
  r = n % 4 through the packed switch table 0x070301). The "float compares" in render-72's note
  are the unrolled slot positions L +0x40 + i * L +0x48.
* Shared header: `unk/render.h` section render-80 declares a five-float overload of
  sub_0644a10 (the caller loads xmm2..xmm4: 30, 50, marker +0x34; the tu_0623.cpp definition reads
  two). Proposals: the owner of tu_0623.cpp merges the overload into one prototype; the
  declaration of sub_06274b0 in render.h should take uint8_t for a3 / a4 (0x622790 passes the
  zero-extended masks; tu_0617.cpp passes `mask != 0` to the bool parameters for now, which the
  callee does not read).

### hud-inventory.cpp (TU 620): render-76

- **0x6298f0** (page 0x730d98ff, called by vf_18 after the frame drawer) is reconstructed. It compiles and is a MISMATCH.
  - Layout: L = LookupPointer(0x9353ed16) +0x5e8, with P = L +0x10, Q = L +0x18 and origin = (L +0x20)->+8. The selected entry is idx = obj +0x1740, and bit idx of obj +0x24d0 dims the entry by 0.7 when clear.
  - Two fill bars (P +0x98 / +0xe8) are inlined from one helper (`Hinv_DrawFillBar`). When obj +0x24c8 > 0, each bar is drawn in three parts: a solid quad up to x2, a four-vertex gradient (`sub_0af7f30`) up to x1, and the rest. Here x1 = pos.x + P +0x120 + P +0x118 (obj +0x24c8 * 38 + 13) / 64, and x2 = x1 - P +0x2f8.
  - Lists: LookupPointer(0x8bd8c48) has 8-byte records (id, text) that give the row cells and labels. `sub_0459fe0`'s list has 0x30-byte entries (texts +0x10 / +0x14, cell +0x18, type +0x20); type 2 picks cell 7 / 8 / 0xa / 0xb / 0xe by obj +0x24c4. `sub_0459fc0`'s list has 0x58-byte records (cell +0x18).
  - Level pips: obj +0x17b4[j] / 4 full pips, and a partial pip with quarter mask 1 / 3 / 7. They are drawn twice: as sub_0626e30 quarters of sheet 0x68cd459, then as sub_06274b0 cells (inlined; their unread a3 / a4 / f are UNRESOLVED). An extra pip is drawn when obj +0x24f6 is set.
  - Kept as in the image: a second quad state that is built and never used, a sinf whose result is unused, and the base position computed twice.
  - `sub_0459fc0` / `sub_0459fe0` (player-inventory.cpp, LookupPointer wrappers) are declared in `unk/game-net.h` (render-76 section).
- 0x6327d0: released unwritten, at the coordinator's request (taken by render-80).

## render-84: gamelib particle.cpp UpdateEvents and the message-manager constructor

* **0x8c8630 UpdateEvents** (TU 914, `src/shared/gamelib/render/particle/particle.cpp`; name from the
  assert function string). Walks the engine's game event buffer (`m_pEngine->m_pBuffer60`, same
  iterator and `Next` stride as UpdateRenderEvents: types 3/4 are 0x70 bytes). The event record is
  the file-local `Unk_PartGameEvent`: +0 type word, +2 root-data index, +4 def id, +8 particle,
  +0x10/+0x20/+0x30 vectors, and for type 4 +0x40 surface byte + flag bits, +0x48 process handle,
  +0x58 rigid-body handle (layout from this function only, INFERRED). Types: 0 sound process +
  tracker (key = index << 23 | type bits 4-15 << 16 | particle word +8), 1 child group + owner
  event 0x591a621f, 2 tracker refresh + event 0xf4e74c83, 4 collision (surface group, owner event
  0x103b61ee with seven parameters), 5 child group bound like the instance; 3 and others assert.
  Kept as compiled: type 4 passes the raw event vector +0x30 to sub_0b7eec0 while the owner event
  gets the rotated copy, and the "%s (%s)" text it formats is never read.
* **0x840f90** `Unk_NdMessageManager` constructor (TU 856). The joypad at +0xd0 is constructed
  through the `Unk_PlayerJoypad` C1 symbol (`unk/gamelib-player.h`, render-84 section) because the
  class is still file-local to nd-player-joypad.cpp. `Unk_NdMessageSlot` now has the inline default
  constructor the image shows (render-84, with render-1's permission), so the stores run in the
  original order. Moving the joypad class into the header was not done: editing
  nd-player-joypad.cpp was refused by the session's permission check.
* Proposals: move `Unk_PlayerJoypad` into `unk/gamelib-player.h` (TU 800 owner) and drop the
  symbol declaration; NdGameObject
  `vf_418` returns a `RigidBody*` (0x7e5470), not `U32` (`unk/game-object.h`).

## render-81: TU 610 0x6172a0 and TU 611 0x618f30 (src/unsorted)

Both TUs are now complete (13 of 13 and 11 of 11); both new functions compile, MISMATCH (modern clang).

* **0x6172a0 `Unk_Hud14c7b80::Draw`** (slot +0x18 of vtable 0x14c7b80) is the photo-mode overlay. It
  reads the photo-mode manager g_158bf10 (photo-mode-manager.cpp, TU 370: mode i32 +0x78, flags +0x6b,
  +0xd9, +0x19d, +0x1ec, +0x1f8, +0x1f9, values +0x148..+0x1f4) and the layout record
  LookupPointer(0x9353ed16) at +0x978..+0xf98: a full-screen quad (material 0xf518a1aa plus the
  manager texture sub_02f44b0; the draw returns when that pair cannot be bound), a help panel when
  +0x1f8 is set, then (only with +0xd9) the settings panel at the per-language position: the record
  at layout +0x978 is the object of sub_0617020 (its offsets at +0x580 = layout +0xef8), and
  sub_0616ed0 / sub_0616f50 / sub_0616fe0 are the inlined scaling helpers. Text boxes are 0x30 bytes
  followed by a common-db id. Mode switch: cases 3, 4, 6, 7 through a jump table, then 2 / 0 / 1 as
  an if chain, mode 5 adds two value lines, mode 8 a list text (ids 1..4 table at 0x10fc5d0). Kept
  as in the image: the suffix `snprintf(buf1 + len, 0x100, "  %s", ...)` passes 0x100 whatever len.
* **0x618f30 `sub_0618f30`** (icon draw of sub_061a980): sprite-sheet path (entry +0xa8 >= 0;
  sheet LookupPointer(0x068cd459), masks 1/3/7/15 from a = 1..4), the b path (pIcons +0x170 icon), or
  backing quads + the entry icon rotated by entry +0xec degrees, then two pip rows from the bar
  record at entry +0xb8 (counts / filled from a MeleeWeapon or a weapon pickup plus net buff
  0xa92deceb of player 0), then the second icon (+0x4c, alpha0) and the "%d" count.
* **Shared headers** (appended, render-81 sections): `unk/render.h` photo-mode callees sub_02f0b00,
  sub_02f0b90, sub_02f44b0; `unk/game-weapon.h` sub_06c93a0 (MeleeWeapon downcast), sub_06c97c0,
  sub_06c97d0, sub_06755c0 (pickup downcast), sub_06bf2a0. MeleeWeapon slots +0x740 / +0x748 return
  u32 fields (0x6cba70 / 0x6cba80) and are called through the vtable by hand because `Character`
  declares other functions at those offsets.
* **UNRESOLVED:** roles of the photo-mode fields and modes, the number buffer size in 0x6172a0, the
  pip counts' meaning; the three backing quads of 0x618f30 are written as a loop (INFERRED, unrolled
  in the image).

## render-78: TU 623 0x63de70 and 0x640d10 (`src/unsorted/tu_0623.cpp`)

- **0x63de70** `bool (void* pBatch, bool draw, Unk_HudVec2 off)`: the two-team score panel of
  layout LookupPointer(0xde5371c6).
  - Per-team words in g_15ff120: +0x5e4 [team] total, +0x5d4 [team] count, +0x5dc [team] float fraction (roles INFERRED).
  - Returns whether both totals are non-zero; draws only with `draw` set.
  - The third argument is a vec2 in xmm0 (stored with vmovlps; sub_0344380 passes a 16-byte constant), so 0x63fb30's call now passes (0, 0).
  - Original behaviour kept: the caption string is passed as the format; each side bar's fill uses the fraction of the other team's index.
- **0x640d10** `void (uint8_t* p)`, p = element +0xbb0: the map / compass markers of layout LookupPointer(0xaaf85af).
  - Markers are built by 0x644210 and drawn by 0x6448d0. The image inlines both; the source calls them (INFERRED: the inline code matches both bodies, including the tracker-less defaults that are later overwritten).
  - Order of drawing: own marker, enemy players during the respawn fade, NPCs (Unk_NpcManagerAccess, faction table g_1645f10), other net players, the team mates' recent records at tracker +0x6e0, the own marker again (timers at player +0x5f4 / +0x5fc / +0x600), and the p +0x400 entries of p.
  - Buff 0x6347be22 is queried and its result is discarded (original behaviour).
- **Builds:** both compile; MISMATCH with the default compiler.
- **Shared headers (render-78 sections):**
  - game-net.h: sub_03ee150, sub_0388d70.
  - game-player.h: sub_04695b0 (float result).
- **Proposal for the owner of game-net.h:** sub_03f5870 is declared as returning `const Unk_ProcessHandle*`, but TU 623 reads floats at +0x88 / +0x8c of the result, so the return type looks wrong.

## render-82: TU 608 draw 0x614f30 and TU 615 record draw 0x61d580

Both TUs are now complete (`tu_0608.cpp` 11/11, `tu_0615.cpp` 9/9; all compile, MISMATCH).

* **0x614f30** (`Unk_Hud14c7ac8::Draw`, slot +0x18): the DC record view `Unk_Tu608Def` (file-local)
  now covers +0x1c (flip u), +0x38..+0x58 (text id, offset, colour, scale), +0x70..+0xd8 (alpha,
  glow material cache, glow tint/colours/period/sizes, scale pulse) and +0xe0..+0x138 (spinner
  material cache and rect, speed, button-tracking flags, offset, screen offset, size). With a hud
  button frame (hud.cpp `sub_0612d80`) the element follows the projected frame point through a
  critically damped spring (omega 20) kept in element +0x90 / +0x98. Element +0x20 / +0x28 are
  position / size vectors. The DC +0x74 / +0xe0 `Unk_NdHudMatCache` entries are resolved in place
  by `sub_0af6800`. 39 DC look-ups, as in the image.
* **0x61d580** (`sub_061d580`, TU 615): a twin of TU 619's `sub_0626820` (layout
  *(LookupPointer(0x9353ed16) +0x80)). Record +0x24 / +0x28 / +0x2c are float timers, +0x08 / +0x10
  an icon `Unk_HudTexRef`, +0x21 a signed rank ('ranks/%i' icon via `g_16e6300`), +0x23 enables a
  countdown 1..5 drawn with the menu text code (`sub_031c850`, `sub_031e190`); the rank goes through
  `sub_031cd10`. texB (element +0x4c) is passed but not read. `GetMeNetPlayerTracker` is called
  and its result ignored.
* **Shared headers (render-82 sections):** `unk/game-hud.h` declares `sub_0612d80` and
  `sub_063f510`; `unk/game-menu.h` declares `sub_031c850`, `sub_031e190` and
  `Unk_031cd10Params`.
* **Proposals:** `Unk_HudPrioRec` (unk/render.h) could type +0x08/+0x10 as an `Unk_HudTexRef` and
  +0x24..+0x2c as floats. The `Unk_Hud14c7ac8` comments in game-hud.h ("not reconstructed" on
  vf_10 / Draw) are out of date. hud-inventory.cpp's file-local `Hinv_031cd10Params` and
  tu_0623.cpp's local `sub_063f510` declaration could use the shared declarations.

## render-77: TU 623 (`src/unsorted/tu_0623.cpp`) 0x63fc70, 0x640210, 0x644e10, 0x6454e0, 0x645a70

The five functions that render-68 released are now written out in full. They compile but do not match (modern clang).

* **0x63fc70**: in game mode 3 it draws the team-card captions with the screen's alpha, the partner's (sub_0388fc0) text +0xe0 tinted with GetTeamInfo m_08[0], and two coloured quads from layout block (LookupPointer(0x9353ed16) +0x78) +0x10. Then it clears element +0xfcc / +0xfc4 / +0xfc8.
* **0x640210**: in every tracker (net-player-tracker.cpp), +0x6e0 holds eight 0x18-byte entries: a process handle {rec, id} and a start stamp at +0x10 (1/300 s), live for layout +0x1dc seconds. For each entry it draws a marker through sub_0af7260 (Unk_NdHudScreenMarker m_38 scale), recolours enemies (faction matrix g_1645f10) and makes vtable calls +0x298 / +0x6c0 / +0x7f0 through Unk_NetVSlot.
* **0x644e10**: draws the round clock (`--:--` when sub_03eddd0 <= 0) and the two team panels. The image inlines 0x645a20 (respawn pool).
* **0x6454e0**: the image inlines 0x646a10 five times, once per threshold band of the sub_03fed30 record. The top band is selected by sub_03ff0e0 through jump table 0x10fe480. Both the position and the size include the hud vector +0x5c8.
* **0x645a70**: takes Unk_NetTeamInfo, Unk_NdHudTextBox (0x30) and Tu623_TeamPanel (0xe0, file-local) by value on the stack. It uses a guarded function-local static (0x1600450 / guard 0x1600470), written as Tu623_TeamStamps with a constructor. The four-entry local list and the static rows are not bounds-checked (original behaviour).
* **Shared header (game-net.h, render-77 section):** adds sub_03fc910, sub_03ff0e0, sub_03ee1f0 and sub_03d05d0. It also changes `sub_03fed30` to return `void*` instead of `I32`: 0x6454e0 tests the 64-bit result as a record pointer, and the only other caller (0x63fb30) discards the result.

## render-83: TU 1337 sub_0b8c520 (post-processing driver)

* **TU 1337** is now complete (8 of 8). `sub_0b8c520(pWin, pCtx, pView, pFrame)` (11.5 KB,
  caller sub_0a95470) continues render-73's notes; the outline is in the `tu_1337.cpp` header.
  - pFrame +0x870 == 0: technique-0 copy of colour target 4 into set 0, then return.
  - Settings +0xd94 > 0: a 0x3c-byte block from the `sub_0849a00` point (TU 858) through
    camera +0xc0 (refined reciprocal of w, edge fade by settings +0xdc0, depth term from
    camera +0xa8 / +0xb8 and settings +0xd98), drawn with post shader records 182 and 183
    (render globals +0x7d0; the record pointer is NULL-checked with cmove).
  - Luminance compute (render globals +0x58, +0x60, +0x148; buffers +0x6f8 / +0x700 / +0x718)
    with the 'Gpu Avg Lum' print; a function-local counter (0x1a78780) makes the second UAV
    count ~0 from the second call on.
  - Down-sample chain over the mips of set 0x53 (scales {1,2,2,2,2,2,2}, or {3,3,3} for 3 steps
    when g_181a770 +0x214), combine pass 0x6a into set 0x5a, technique 0x61 into set 0x54.
  - With pFrame +0x821 the sub_0b8bbd0 chain runs again on the graphics queue (waits through
    sub_0b2ecb0), unless pFrame +0xe8 -> +0x7d1 (then one wait on g_180cb98 +0x50); then two
    separable 64-wide passes (+0x458, +0x460). Otherwise one pass (+0x468) into colour target 37.
  - sub_0acc220, then technique 0x62 with 13 textures; its two byte flags come from one 16-bit
    load of g_179f820 +0x04.
* Defined in the TU: g_1538408 (u32, 3) and g_1538410 (float, 30.0), .data read only here.
* UNRESOLVED: rdx = settings is passed to the two-argument sub_0b88800; the types of the raw
  dword copies (settings +0xd9c, +0xda0, +0xdb0); what the shaders compute.
* Shared header: `unk/render.h` gets a `render-83` section declaring `sub_0849a00` (returns
  `Unk_Vec4` through sret).

## render-85: TU 1465 sub_0c59710 and wetfx.cpp UpdateWetness

* **sub_0c59710** (`src/unsorted/tu_1465.cpp`, compiles / MISMATCH) is the per-block force-field driver.
  - **Pre-pass:** keeps the global records (GlobalParams +0x308 of them, `UpdateJob::field_50`) that pass all of these: the definition float `+0x1cc + 4 * rec+0x9e` is non-zero, and either the definition's offset w (`+0x8c`) is -1, `rec+0x90 == 0`, or the world position of the offset is within `w + rec+0xf0` of `rec+0xe0`. The offset is placed through the instance's world locator.
  - **Main loop:** four particles at a time with the slot stride of `sub_0c4e950`. Position (`+0x10`) and velocity (`+0x20`) go to world space with `field_1060`. The job states run with strength 1, then the kept records with the definition float, and dt = frames / 300.
  - **Write-back:** the velocity is kept on valid lanes with `flags & 0x2800 == 0x2000`, goes back through `field_10a0`, and is stored with w = y, as in the image. Lanes in the kill mask get the inlined `sub_0c5a500`.
  - **Not written back:** the positions.
  - **Stack array:** the kept-record array is INFERRED as 64 entries (0x100 bytes of stack).
* **UpdateWetness** (`src/shared/ndlib/fx/wetfx.cpp`, compiles / MISMATCH): the steps are listed above the function.
  - **Argument records:** test points (0x60, 'testPoints' [N]), segments (0x58), rectangle links (0x1c), emitters (0x30) and counters. They are new types in `unk/ndlib-fx.h` (render-85 section). The declared `const void*` parameters are kept, and the definition casts them.
  - **Open questions:**
    - The dispatch points for the emitters are read from the segment records (kept as in the image).
    - The role of cast-probe byte +0x60 == 0x29 is UNRESOLVED.
  - **Proposal:** retype the UpdateWetness / `sub_0a35dd0` parameters to these record types and `Process*`.
* **Header (ndlib-fx.h, render-85 section):** the records above, plus declarations of the fxmgr.cpp functions `sub_0a37bb0`, `sub_0a37c00`, `sub_0a37c50` and `sub_0a35820` (same prototypes as their definitions; fxmgr.cpp rebuilt).

## render-79: TU 616 (src/unsorted/tu_0616.cpp) completed

* 0x61e200 (update of the Unk_14c8490 +0x40 sub-object, 5.7 KB) and 0x61fcb0 (one entry's draw,
  7.4 KB) reconstructed; the TU is complete (6/6, all `compiles`, MISMATCH with modern clang).
* Layout fix: the owner's fourteen material references are 12 bytes apart from +0x6e4 [V 0x61e090..];
  the shared `Unk_HudTexRef` is 16 bytes (8-byte aligned union), so the file now keeps them as the
  file-local 12-byte `Unk_Tu616TexRef` (0x61e010 and 0x61f840 adjusted accordingly).  The same
  problem affects any struct that embeds `Unk_HudTexRef` at a 12-byte stride (e.g. game-hud.h
  `m_a` / `m_b` at +0x00 / +0x0c): proposal for the render.h owner, give `Unk_HudTexRef` 4-byte
  alignment (it is passed in rax:edx, which a 12-byte 4-aligned struct also does).
* The 0xb0-byte entry layout is now established from both functions (file-local `Unk_Tu616Entry`).
  The hud layout record (`LookupPointer(0x9353ed16) +0x78`, also `sub_063d630`) is viewed as
  `Unk_Tu616Rec`: +0x78 NPC colour, +0x8c..+0x94 blink colour, +0x120 distance base / min / max
  scale followed by five {material ref, rectangle} pairs copied whole by 0x61fcb0.
* Shared-header additions (render-79 sections): render.h `sub_063d630`; game-net.h `sub_0388900`,
  `sub_0388930`, `sub_0388b70`, `sub_0388d70`, `sub_03adf10`, `sub_03f82c0`, `sub_03fce00`;
  camera.h `g_158a9b0`, `sub_028c7d0`; game-player.h `sub_04b4140`; game-object.h `sub_07e27b0`.
* Open: `sub_03f5870` is declared returning `const Unk_ProcessHandle*`, but 0x61e200 reads +0x88 /
  +0x8c of its result (a hash-map value record) - UNRESOLVED type; the int at `g_156a480 +0xa0`
  (frame counter [I]) is read by byte offset.

## render-80: hud-inventory.cpp 0x6327d0 (TU 620)

* sub_06327d0 (11768 bytes), the page vf_18 draws while the inventory is closed: lerped frame
  records (sub_0af7cb0) pulsing on obj +0x119c, a dial quad with shader parameters (pElem +0x40
  eased towards the count at L +0x27c per second), a second dial (network or below 1.0), a mode
  quad chosen by g_15f5110 +0x33c, record slots through sub_0635a70 (the current record, record 4,
  the first +0x2f0 record with id 0x2ce414c0), network count / stat / "+%d" texts, and two
  phase-driven panels (L +0x5c8 and L +0x5d0, the second mirrored) that slide, fade, pop with a
  sound (sub_07033f0 + SpawnProcess, once per flag) and scale their text boxes and icon about a
  point. Phase layouts are read by offset (roles INFERRED).
* Shared header: unk/game-net.h render-80 section declares GetDcNetStat (0x3d0040, existing
  string-evidence name), sub_03f0420, sub_03956d0, sub_0395830 (rdi passed but not read).

## render-95: render-settings.cpp 0xbd7420 (TU 1378)

- `sub_0bd7420(index, id, pA, pB, priority, pDuration, t)`, 17324 bytes, no callers in the image: a timed
  (name-keyed) blend of two settings blocks into g_1a85e50 [index], 136 calls.
  - 36 DC float groups, same definitions and offsets as 0xbd1af0: each field is `a * (1 - t) + b * t`, set
    through 0xbca690 with blend 1.
  - 98 single fields, the set of 0xbd1af0 without +0xe80. 15 ints (+0x36c +0x38c +0x390 +0x39c +0x478
    +0x47c +0xae8 +0xe7c +0xe84 +0xe88 +0xe94 +0xed8 +0xf38 +0xf3c +0xf78) are lerped through float and
    truncated; the other 83 take the value of `pB` with blend `t`.
  - The blend reference +0xb40 last (0xbdfe50 inlined), through 0xbca760 (16-byte value).
  - The duration is re-read from the pointer before every single field, but only once per float group.
- Check: the original and the recompiled code were interpreted side by side with stubbed callees (11 input
  sets, every original instruction reached). The ordered call logs (callee, id, field offset, value,
  priority, duration, blend) and the memory writes were equal. This was a scratch interpreter, not
  `tlou.py emu`, so no emulation status is recorded.

## ndgi-orbis-device.cpp: object creation (render-88)

Eleven functions of TU 1313, ported from the first pass by render-1 and re-verified against the code:
0xb3e360, 0xb3f430, 0xb3f960, 0xb3fe70, 0xb406d0, 0xb40c20, 0xb41260, 0xb41a50, 0xb425f0, 0xb42c70, 0xb43120.

* 2D texture description (two qwords): width, height (16 bits each), mip count, slice count (8 each), ndgi
  format (16); then sample count (8), usage (bits 16..31), bit 37 render target, 38 depth, 44 tile kind 1
  instead of 2, 50 cube, 61 memory type 0x6e instead of 0x6d, 62 linear (tile mode 8). The 3D description
  has a 16-bit depth, the mip count at +6 and the format at +8.
* Usages 4, 7 and 8 get no memory of their own; usage 5 objects are heap objects (context 0x44), all others
  come from the pools of `g_1961d20`. Usages 1 and 9 get Gnm memory type 0x10.
* A depth texture with a stencil plane returns a second texture object for the stencil surface.
* `g_1a391f0`: [0] textures, [1] buffers (MB), [2] render targets, [3] depth targets; high-water marks at
  +4. The stencil texture is not counted.
* Original bugs kept: the three `CreateMip` functions return true with an empty handle (and leak the view)
  when the texture pool is full; the buffer statistic in 0xb43120 reads the descriptor before it is built,
  so it always adds 0, while the release function 0xb43570 subtracts the real size.
* UNRESOLVED: 0xdf72d0 takes a sixth argument (r9, zero at 0xb426c0) that `unk/gnmx.h` does not declare;
  `sub_0b40c20`, `sub_0b41a50` and `sub_0b42c70` return a bool in al but `unk/render.h` declares uint32_t.

## render-94: render-settings.cpp 0xbd4360 and 0xbdb7d0 (TU 1378)

- `sub_0bd4360(index, pA, pB, priority, pOwner, t)`: owner-keyed set of block `g_1a85e50[index]` from the
  blend of two blocks. The floats of the 36 DC groups and 15 single ints (+0xae8 +0xe7c +0xe84 +0xe88
  +0xe94 +0xed8 +0xf38 +0xf3c +0xf78 +0x36c +0x38c +0x478 +0x47c +0x390 +0x39c) are lerped and set with
  blend 1. The other 85 single fields take the value of `pB` with blend `t`, so `pA` is not used for them.
  The pair +0xb40 is resolved as in `sub_0bdfe50` (inlined). The single +0xe80 is not set here.
- `sub_0bdb7d0(index, id, pSrc, priority, pDuration, t)`: the timed-setting version of `sub_0bd2f10`
  (36 float groups, then 102 single fields, +0xe80 included). `*pDuration` is read once per float group
  and again for each single field; every call gets the address of its own copy.
- Check: the original instructions and the compiled object were run in a small interpreter with the same
  random blocks and group definitions (192 runs: `t` inside and outside 0..1 and NaN, empty groups, missing
  definitions). The call sequences, destinations, values, priorities, durations and blends were equal. The
  DC definitions used were synthetic, not the game's.

## ndgi-orbis-device.cpp: page allocator and static initialiser (render-89)

Eleven functions of TU 1313: 0xb440c0, 0xb444e0, 0xb44a40, 0xb45740, 0xb466d0, 0xb46a30, 0xb46fe0, 0xb47ce0,
0xb48c00, 0xb48dc0 (ported from render-33 / render-21 to the live class `Unk_NdgiMemAllocator<kPageSize>`)
and 0xb48ed0 (new). The layout is as described in the render-33 section; the class now has all its fields.

* The total object sizes are 0x4d70 (16 KB pages) and 0x805a0 (256-byte pages). The first is exactly the
  distance from g_19b3a00 to g_19b8770.
* 0xb48ed0 builds both allocators (NULL name; +0x50, +0x58, +0x74..+0x83 and the page bit arrays cleared,
  +0x60..+0x73 not), registers their destructors, clears g_1a38d10..g_1a38d90 and the 'GpuEvent' mutex and
  condition variable (0x20 bytes each), and sets g_1a391a0 = 0x9829aa6a. No other function refers to
  g_1a38d10..g_1a38d88 or g_1a391a0: types and roles UNRESOLVED.
* Check: the ten allocator functions and the original instructions were run natively on the same objects
  with stubbed callees, in random sequences (400 runs of 400 calls for the 16 KB allocator, 60 of 400 for the
  other). Results, lock / assert / frame calls and the whole object were equal after every call. Not
  covered: the assert message path and the out-of-range read when no block is left. This was a scratch
  test, not `tlou.py emu`, so no emulation status is recorded. 0xb48ed0 was checked by reading only.
* Proposals: the `UNRESOLVED` comment at `vf_50` of that class is out of date (the base slot now has the
  allocate parameters, so it is an override); `unk/render.h` should type g_19b3a00 / g_19b8770 as the
  allocators once the class moves to a header.

## render-86: module-pool.cpp, screen-shot-ctrl.cpp, projectile-rendering.cpp completed

All `compiles`, MISMATCH with modern clang; the three TUs are now complete.

* **module-pool.cpp (TU 913)**: 0x8c1f70 (set-up), 0x8c3280 (unload of a slot), 0x8c35a0 (update).
  * Table +0x050 maps a module id to the frame number at which it became unwanted (int64 values
    inserted through 0x8c4b70 [V 0x8c3d70]). Proposal: type `m_050` as `int64_t` instead of `void*`;
    tables +0x170 and +0x1b8 are never initialised by the set-up, and their role stays UNRESOLVED.
  * Proposal: name the members now reached by byte offset: pool +0x840 / +0x848 (heap start / end),
    +0x860..+0x877 (cleared only); effect +0x20 and B symbol +0x08 (the table key).
  * UNRESOLVED: an unwanted module is unloaded when `counter <= -stamp` (signed); why the counter
    (`Unk_JobHandle` +0x20) would be negative is not visible in this TU.
* **screen-shot-ctrl.cpp (TU 605)**: Start 0x60e3f0 and the stage machine 0x60ef30 (22 stages, jump
  table 0x10fbc80). Stage 9 (used when g_181a770 +0x157 is set) never advances; nothing in the TU
  moves the controller past it (UNRESOLVED). Stages 13 and 14 are handled but never queued by Start.
* **projectile-rendering.cpp (TU 673)**: RenderGrenadeArc 0x69f890 draws 49 camera-facing quads
  along the arc found at frame parameters +0x140 (layout of `Unk_160f960`). Vertex layout: position
  float3 at 0, uv float2 at 0xc, colour float4 at 0x14, chosen by attribute semantic 0 / 1 / 4. As
  compiled, the first vertex pair uses half width 0.02 and alpha 0, and the material's first pass is
  NULL-tested but then used unconditionally.
* Shared header: unk/render.h, render-86 section, `RenderGrenadeArc` (caller 0x10590 in TU 4).

## render-87: ndgi-orbis-device.cpp, 19 functions ported (TU 1313)

- Ported from the earlier render-1 / render-21 / render-33 bodies, read again against the disassembly:
  0xb385a0, the string table (intern 0xb38dd0, splash.h Insert 0xb391b0, release 0xb39480), Compact
  0xb398a0, 0xb3aa70, EnqueueContext 0xb3ac80 and its compute overload 0xb3d630, the packet filter
  0xb3d300, the device initialisation 0xb3ae90, the page allocator's Initialize 0xb3b3e0 / 0xb3bd00,
  the 'FlipHandler' thread 0xb3c650, 0xb3ca90, InitSwapChain 0xb3cd30, WaitOnContextDone 0xb3d750, and the
  texture sizes 0xb3db40, 0xb3de10 and ComputeAlignemt 0xb3df70.
- Build (modern clang): 0xb3d630 is MATCH*, the other 18 are MISMATCH. They were compared by reading only;
  no emulation was run.
- Initialize is a member of `Unk_NdgiMemAllocator<kPageSize>`; Compact stays a free function (INFERRED: a
  member in the original) because only the 16 KB instance has it.
- Shared header: `unk/render.h`, section "render-87": `sub_0b2d120` and `sub_0b4eea0`, as defined in
  ndgi-orbis.cpp and tu_1317.cpp.
- Proposals: move `Unk_SubmitQueue` from submit-queue.cpp to `unk/render.h` (this file repeats its two Add
  overloads). kernel-exception-handling-ps4.cpp declares 0xb4eea0 with `void*` parameters, which is a
  different overload from the definition. `sub_0b3c620` is a thread entry and should be `void* (void*)`.

## render-91: lights/runtime-lights.cpp (TU 1193) 0xa62e10, 0xa63240, 0xa638b0, 0xa65f10

Registration of lights in a view's runtime light list. Roles are inferred; only `ApplyForLightIndex` has a name.

- `sub_0a63240` turns a `DynamicGameLight` into a description on the stack and calls the function of its type:
  0 point (`sub_0a638b0`, 0xa0-byte description), 1 cone (`sub_0a63ff0`, 0xc0 bytes), 2 (`sub_0a64e10`, the same
  layout). Other types add nothing. Types 0 and 1 are tinted by the view block's +0x10b4..+0x10bc unless +0x132 or
  +0x133 of the light is set; type 2 passes the raw colour. Render option +0x176 switches all of them off.
- `sub_0a638b0` and `sub_0a65f10` (runtime type 4, only called by 0xc1f220) share their steps: reject black or
  zero-intensity lights, near >= far, spheres outside the planes at list +0x530, faded-out lights and duplicates;
  then `ApplyForLightIndex` and the fields of the 0x260-byte light.
- `sub_0a62e10` writes the volume matrix (+0x120) and its transpose (+0x160).
- Original behaviour kept: the duplicate test compares radii without an absolute value; `sub_0a65f10` looks for
  type 0 duplicates although it adds type 4; light +0x70 is written twice in `sub_0a638b0`; unused flag bits of the
  descriptions are uninitialised in the image and 0 in the source (no difference seen by `sub_0a638b0`).
- Evidence: original and rebuilt code were run natively side by side on 20,000 random inputs per function with
  stubbed allocator, locator, clock, `tanf`, `AddGeometry`, `sub_0a63ff0` and `sub_0a64e10`: no differing bit in the
  lights, list or stub arguments (uninitialised bits masked). This is not `tlou.py emu`, which does not support these
  functions, so the recorded verification stays `compiles`.
- Header: `Unk_RuntimeLightFull`, `Unk_PointLightDesc`, `Unk_ConeLightDesc`, `Unk_BoxLightDesc` in
  `unk/ndlib-fx.h`. Proposal: merge `Unk_RuntimeLightFull` into `Unk_RuntimeLight`.

## render-92: lights/runtime-lights.cpp (TU 1193) 0xa63ff0, 0xa64e10, 0xa666a0

The remaining registrations. Roles are inferred.

- `sub_0a63ff0` (runtime type 2, cone) and `sub_0a64e10` (type 1; +0x4c / +0x50 of the description are a width and a
  height) follow the steps described for `sub_0a638b0`, then queue the light volume with `AddGeometry` (+0x248,
  +0x250). The cone queues mesh 1 scaled by the mesh's +0x0c factor, and a second one when light +0x70 / +0x74 differ
  from 1. Type 1 queues mesh 2 with eight explicit corners: parallel (description bit 16), or by the value at +0x74:
  above 1 (two forms, chosen by `g_1524a70` +0xd8) or not.
- `sub_0a666a0` (type 3, caller 0xa6a190) fills the second light table (list +0x428, count +0x78c, at most 32) with a
  parallelogram swept along `g_1a7b050` +0x10. The new pointer is stored before the frustum test, the count after it.
- Original behaviour kept: duplicate tests without absolute values; with `g_1524a70` +0xd8 set, the corners of type 1
  exchange width and height; the light kind (description byte +0x54) is compared unmasked with a 3-bit field.
- Evidence: the native comparison of the render-91 section, 100,000 random inputs per function, `_FSin`, `tanf`,
  allocator and `AddGeometry` stubbed (arguments compared): no differing bit. NaN inputs were not generated. Not
  `tlou.py emu`, so the recorded verification stays `compiles`.
- Header: prototypes of `sub_0a666a0`, `sub_0c72e30` and `sub_0b9aaa0` in `unk/ndlib-fx.h`. Proposals: add to
  `Unk_RuntimeLightFull` the floats +0xb8, +0xbc and +0x240 and the vectors +0x1a0[8] and +0x220; add to
  `Unk_RuntimeLightList` +0x428 (second table), +0x530 (plane set), +0x780 and +0x78c.

## render-90: lights/process-light.cpp (TU 1189) 0xa5cd50, 0xa5e2b0, 0xa5e9a0

Completes the TU. Roles are inferred; only `Init` (0xa5cd50, assert function name) has a name.

- `Init` (`vf_60`) reads the spawner's properties, or without a spawner the description at spawn info +0x28
  (`sub_0a5e2b0`). A light with a record type (+0x44c) is then bound to its static table record, found through the
  background of its level in the 0x20 slots at `g_179fe00` +0x668; the record's values replace the properties.
- `sub_0a5e9a0` is the per-frame update: script light functions (a request to TU 1192, whose result is read back from
  +0x588), then the float channels of the light skeleton's animation, then either a game light or the static record.
- Original behaviour kept: `Init` stores the 0xd3ff3c40 record's +0x40 in +0x408 unconverted, although the update
  scales the same value as degrees; the id of a float channel without '.' in its name stays uninitialised; the text
  of one debug `snprintf` is never used.
- Evidence: original and rebuilt code were run natively side by side on 20,000 random inputs per function with every
  callee stubbed: no difference in the object, tables, light, request, or callee arguments. The inputs reach every
  instruction of the original except alignment `nop`s and the two at 0xa5e2a6 (handle of a live process that points
  to nothing). The rebuilt code was compiled without SSE4a, which the test machine lacks. This is not `tlou.py emu`,
  so the recorded verification stays `compiles`.
- Header: `Unk_StaticLightEntry` and the light-function request types in `unk/ndlib-fx.h`, section "render-90".
- Proposals: fold the file-local `Unk_DynLightFields` into `ProcessDynLight`; extend `Unk_StaticLightRec` (+0x30 is a
  flag word, +0x40, +0x44); `Unk_RsxSkel` +0x10 is a U16 float channel count; merge `Unk_StaticLightEntry` with
  `Unk_LightSetSlot`; drop "(not reconstructed)" from the three declarations in `ProcessDynLight`.

## render-93: background light sets, light functions, sun flare and the game's runtime lights

TU 1190 (`src/unsorted/tu_1190.cpp`, 9 functions), TU 1192 (`src/unsorted/tu_1192.cpp`, 18), TU 858
(`src/unsorted/tu_0858.cpp`, 6) and TU 24 (`src/t1ps4/game/runtime-lights-collector.cpp`, 2), all reconstructed.
Roles are inferred; names with image evidence are `AddGameRuntimeLights` and `LightFuncManagerEvaluateLightFuncs`.

- **TU 1190, light sets** (`Unk_LightSet`, 0xe18 bytes; `g_179fe00` +0x650 and MenuTreasureScene +0x340): two linked
  lists of background light tables and 2 x 32 slots {background, table, five float arrays}. `sub_0a60830` adds a table,
  `sub_0a60990` allocates one 1.0 per light record and sets bit 4 of the record flags, `sub_0a60c20` removes a table.
- **TU 1192, light functions** (`g_1757da0`): `sub_0a62010` gives ProcessDynLight a 0x180-byte request (at most 0x100
  per frame); the job `LightFuncManagerEvaluateLightFuncs` evaluates twelve values per request through the table
  `g_1525c10` (base value, constant, sine minus noise, noise, sine, cosine, clamped noise, pulse). The eight
  parameters are half floats (`Unk_LightFuncRec::m_data`).
- **TU 858, sun flare** (`g_1520728`, class `Unk_14e4460`, vtable 0x14e4460): `sub_0849c30` queues one flare per frame
  through slot +0x08 of `*g_173f590`. `sub_0849a00` matches the prototype render-83 declared; its first
  parameter is the flare object.
- **TU 24**: the callback passed to `sub_0a96dc0` adds the 13 flashlight slots (cone lights; a flickering point light
  for torches), a light at the render camera (`g_181a770` +0x16b) and a debug light (+0x6dc).
- Original behaviour kept: with a caller's buffer the five kinds of `sub_0a60990` share that buffer; the second
  parameter override of `sub_0a62670` always goes to parameter 0; the flare id index is clamped to the count, not to
  count - 1; unused flag bits of the light descriptions are uninitialised.
- Evidence: original and rebuilt code run natively side by side (method of the render-91 section), 50,000 random
  inputs for each of `AddGameRuntimeLights`, `sub_0849a00`, `sub_0849c30`, `LightFuncManagerEvaluateLightFuncs` (with
  `sub_0a62670` and the eight functions) and sequences of `sub_0a60830` / `sub_0a60990` / `sub_0a60c20` /
  `sub_0a607c0`, callees stubbed: no differing bit. The other functions were only read against the disassembly. Not
  `tlou.py emu` (unicorn is not installed), so the recorded verification stays `compiles`.
- Headers (render-93 sections): `unk/ndlib-fx.h`, `unk/render.h`, `unk/game-player.h`. Proposals: merge
  `Unk_LightTableFull` with `Unk_BgLightTable` / `Unk_LightTreeData` / `Unk_StaticLightTable`, `Unk_LightSetSlot` with
  `Unk_StaticLightEntry`, `Unk_FlashlightSlotLight` with `Unk_FlashlightSlot`, `Unk_173f590Tu858` with the other views
  of `*g_173f590`; drop the second `sub_0a60830` declaration of `unk/render.h` (untyped pointers, used by
  menutreasurescene.cpp, an overload without a definition); declare `g_1520728` as `Unk_14e4460` and `g_1757da0` as
  `Unk_LightFuncMgr`; make `Unk_LightFuncRec::m_data` `I16[8]`.

## Water and rain TUs 1416-1426: two reconstructions merged

TUs 1416, 1417, 1418, 1420, 1422, 1424, 1425 and 1426 were reconstructed twice in parallel (o55-ndanim-13..16 and
render-96..105). The files keep the o55-ndanim code and `unk/ndlib-water.h` (it has byte matches) and take from the
render agents only the functions it left open: 0xc147d0, 0xc14e40 (TU 1417); 0xc15430, 0xc15fe0, 0xc16590 (TU 1418);
0xc17510, 0xc187e0, 0xc18af0, 0xc18eb0, 0xc18fc0, 0xc193e0, 0xc19680 (TU 1420); 0xc1a240 (TU 1422); 0xc1b3f0 (TU 1426).
The render-96..105 sections below describe findings about the objects; their statements about who wrote which function
of these TUs are superseded by this note.

Open: the objects have two sets of layouts, `unk/ndlib-water.h` (`Unk_RainMgr`, `Unk_RainUnit`, `Unk_RainDrawable`,
`Unk_WaterMgr`, `Unk_WaterMgrView`, `Unk_WaterBody`) and `unk/ndlib-fx.h` (the same names with the prefix `Unk_Fx`, and
`Unk_WaterUnit` for `Unk_WaterBody`). The second set has more fields. They should become one.

## render-98: rain unit set-up and draw (TU 1418)

`src/unsorted/tu_1418.cpp`, 6 of 6 functions. No path string; the module label ndlib/water is neighbour interpolation.
No names were added.

- The manager `g_1a94480` starts with two `Unk_RainUnit` (0x1280 bytes). `SetupRain` (TU 1417) selects the material
  (`sub_0c153e0`) and fills `Unk_RainParams` (unit +0x100, rain job object +0x80) from the settings block
  `*(sub_09b1f00() + 0xe0)`: unit 0 from +0xe60 with `sub_0c15430`, unit 1 from +0xf20 with `sub_0c15fe0`. Field
  roles come from the labels of the debug print in `sub_0c15430` (manager +0x255b, channel 2).
- `Unk_RainViewState` (0x1660 bytes per view, manager +0x2690; filled by `sub_0c0ef80`, TU 1412) keeps the position,
  time and matrix of the previous set-up.
- `sub_0c16590` uploads finished units into two vertex streams of a mesh and draws it in pass 3. It has the parameter
  list of `sub_0c145c0` (pass 0x1a).
- Original behaviour kept: the time step is 1/30 whenever the clock's step is positive; two integers are printed with
  `%5.3f`; only the first unit's mesh is drawn; the material index is updated even when the table entry is NULL.
- UNRESOLVED: no caller and no pointer to `sub_0c16590` found; the meaning of the 0x630-byte records of the symbol
  0x8d757763 and of the vector list at +0x48 of the object `sub_0abb190` returns; params +0x70, +0x74, +0x1d0.
- Evidence: original and rebuilt code run natively side by side (method of the render-91 section) with callees
  stubbed, 50,000 random inputs for each of the four functions: no differing bit; eight deliberate source errors were
  all detected. The two static helpers were not run. Not `tlou.py emu`, so the recorded verification stays `compiles`.
- Header: section render-98 of `unk/ndlib-fx.h`. Proposal: type the manager and state pointers of TU 1412
  (`sub_0c0ef80`) with these types.

## render-96: water surface queries (TU 1416) and water units (TU 1419)

`src/unsorted/tu_1416.cpp` (18 functions) and `src/unsorted/tu_1419.cpp` (15), both complete. No path string in either
TU; roles are inferred and no function has an evidenced name.

- **TU 1416, surface queries** of the water manager `g_1a999a0`: two buffers (`Unk_WaterQueryBuffer`, +0x3518 and
  +0x3548, current one at +0x3578), each with 0x708 point records of 0x24 bytes and 0x320 records of 0x20 bytes.
  `sub_0c129d0` adds points and gives a handle {index, stamp}; `sub_0c12d30` returns the record from the buffer with
  that stamp once its byte +0x00 is set. `sub_0c12710` / `sub_0c12840` allocate and release the records.
  The second record kind (`sub_0c12b80`, `sub_0c12d90`, `sub_0c12f00`) has no direct callers.
- **TU 1419, water units** (`Unk_WaterUnit`, 0x350 bytes, nodes of the manager's rings at +0x108 and +0x128): reset,
  plane and two points at the unit's position (`sub_0c16cd0`), and two lists of region references, at most 8 portals
  (+0x238) and 2 exclusion boxes (+0x300), edited by the script functions `add-water-portal` etc.
- Original behaviour kept: after releasing the second records, `sub_0c12840` clears the pointer of the first ones, so
  +0x20 of the buffer still points to released memory; `sub_0c12d30` does not check the index.
- Evidence: original and rebuilt code run natively side by side (method of the render-91 section), 20,000 random inputs
  per function, callees stubbed and their arguments compared: no difference in memory or results. Infinite and NaN
  coordinates were included for the queries, not for `sub_0c16cd0`. The four helper-pair functions were not run. Not
  `tlou.py emu`, so the recorded verification stays `compiles`.
- Header: section "render-96" of `unk/ndlib-fx.h`.
- Contradiction to resolve: `sub_0c129d0` returns a bool, its count is signed and its mask has 16 bits, but
  `unk/ndphys.h` and particle-multi-spawner.cpp declare `void (void*, uint32_t, const Unk_Float3*, int32_t*, uint32_t)`.
  The definition is an overload until those two declarations are corrected. The comment on `sub_0c12e00` ("query still
  pending") is too narrow: it only tests that the handle belongs to one of the two buffers.
- Proposals: type the +0x50 object of the unit (`Unk_WaterUnitBox`); replace `Unk_T1461WaterUnit` (tu_1461.cpp) and
  `Unk_WaterNode` (level.cpp) by `Unk_WaterUnit`.

## render-100: water manager accessors, water settings and the rain job's buffers (TUs 1421-1425)

All 54 functions of TU 1421 (3), 1422 (35), 1423 (4), 1424 (4) and 1425 (8), files `src/unsorted/tu_NNNN.cpp` (no
source-path strings). Roles are inferred unless a script native's name is quoted.

- **TU 1421 is water code**, although `tu_modules.csv` labels it plain ndlib: its only function, `sub_0c198a0`, sets the
  defaults of the 0x13c-byte settings block at `g_1a999a0` +0x13c (`Unk_WaterSettings`), called by the water manager's
  constructor `sub_0c17510`. Proposal: label it `ndlib/water`.
- **TU 1422, water manager accessors.** Units are found in the ring at +0x108 by index (+0x1c) or by a second key (+0x20).
  - Unit state, offset, parameter id, material and settings overrides. Flags at unit +0x130 and ids at +0x158 are indexed by
    kind (1 parameter id, 2 material, 3 and 4 open); `sub_0c1a450` does not check the kind.
  - Wave amplitudes (+0x3590), wave velocities (+0x36f0, stride 0x40), clipmap parameters (bits at +0x38e0, values from
    +0x38e4), flow direction (+0x38cc), animated grid (+0x36b0 / +0x36e0).
  - `sub_0c1a240` moves the Havok background bodies tagged with a unit's index.
  - Original behaviour kept: changing a parameter id clears only every second vector of the two grids at +0x35e8;
    `sub_0c1a240` uses the position of the level's frame and ignores its rotation; `sub_0c1a3d0` (height test asked by the
    player code of TUs 489 and 505) always returns false; `sub_0c1a4e0` ignores its index; `sub_0c19f10` and
    `sub_0c19fa0` are the same code.
- **TU 1423, water surface vertices.** `sub_0c1abb0` unpacks a 0x28-byte vertex (`Unk_PackedWaterVertex`) into the
  `Unk_FloatBlock15` that TU 1458 blends; its first 0xc bytes are the position. `sub_0c1ab30` is an uncalled copy.
- **TU 1424, the rain job** (`Unk_RainJob` = rain unit +0x80): initialisation and the body of `RainJob`, which clears seven
  counters at +0xc94 and calls TU 1426 (`sub_0c1b3f0`).
- **TU 1425, `Unk_RainBuffer`** (0x48 bytes): memory pointers, one value per half at +0x28, selector at +0x30.
- Evidence: the 44 functions other than the helper pairs were run natively against the original (method of the render-91
  section, callees stubbed), 20,000 random states each: no differing byte; seven deliberate errors were all detected. The
  ten helper copies were only compared by shape. Not `tlou.py emu`, so the recorded verification stays `compiles`.
- Headers (sections "render-100"): `unk/ndlib-fx.h`, `unk/ndphys.h` (`sub_0934130`, `sub_090b4b0`).
- Proposals: fold `Unk_WaterMgrTu1422` into the manager type of `water-mgr.cpp` and `Unk_WaterUnitOverrides` (+0x130) and
  the key at +0x20 into `Unk_WaterUnit`; use `Unk_RainBuffer` / `Unk_RainJob` in `Unk_RainUnit`; name the position in
  `Unk_FloatBlock15`; replace the local prototypes of nd-script-funcs.cpp by the shared ones.

## render-99: the water manager (TU 1420, `src/shared/ndlib/water/water-mgr.cpp`)

All 35 functions. Names from image text: `AllocateLevelMemory`, `WaterMgr`, `m_levelMemoryCount`; roles are inferred.

- **Object**: `g_1a999a0` (`Unk_WaterMgr`, `unk/ndlib-fx.h`, at least 0x3d60 bytes), constructed by 0xc17510 from the
  static initialiser 0xc19680. Description data (0x1da8 bytes, DC symbol at +0x628) is copied to `g_1aa07a8`.
- **Units**: 20 `Unk_WaterUnit` (0x350 bytes) on a used (+0x108) and a free ring (+0x128). `sub_0c184d0` logs a level's
  water data in (version 5, one 0x110-byte mesh record per unit); `sub_0c17750` / `sub_0c17a80` free the units of a
  level / of a data block. Units beyond 20 come from operator new.
- **Memory**: a unit of kind 4 gets two buffers (mesh +0xe8 bytes plus a 0x80-byte header); the first unit whose +0x28
  is 2 allocates the shared grids (+0x35d8, +0x35e8, +0x36b0, +0x36e0) and the query buffers. No function of the TU
  writes +0x28. `sub_0c18020` selects the buffers and one of two 40-entry slot tables (+0x3ba8); `sub_0c192c0` swaps.
- **Clock**: `sub_0c18da0` sets +0x5e8 = game ticks / 300 and +0x5ec = 1/60 or 1/30 (frame time below 0.02 s or not).
- **No callers**: 0xc18eb0, 0xc18fc0 (reflection planes), 0xc19370, 0xc193e0 (surface parameters under a point).
- Original behaviour kept: the triangle test of `sub_0c193e0` takes any common bit of the three edge products as a hit
  and blends with three weights of 0.5; a wrong data version leaves +0x38c0 set; `sub_0c18cf0` does not limit the view
  count to the two views.
- Evidence: original and rebuilt code run natively on the same memory, 20,000 random states for each function except the
  two per-TU helpers; external callees were stubbed and their arguments compared, the trap after the assert was removed
  on both sides. No difference. Not `tlou.py emu` (unicorn is not installed), so the recorded verification stays
  `compiles`.
- Proposals: in level.cpp 0x79bb80 replace the written-out unit loop by the tail call `sub_0c17750(g_1a999a0, pLevel)`
  that the image has (0x79bd74), and declare the third parameter of `sub_0c17860` as `bool` (0xc178b2 tests `r12b`);
  in common-drawscript-init.cpp the third parameter of `sub_0c18770` is `bool` (0xc18770 tests `dl`), not `int`; split
  the padding of `Unk_WaterUnit` (+0x28 U32, +0x1c8 / +0x1d0 U64, +0x1fc U32, +0x210 `Unk_WaterUnitBuffers`) and of
  `Unk_WaterSettings` (+0x08 / +0x0c unit ids); declare `g_1a999a0` as `Unk_WaterMgr` and fold `Unk_WaterMgrTu1422`
  into it; move the observer class of tu_1461.cpp to a header, so that `sub_0c536d0` becomes its constructor.

## render-101: background lights of a view and the god-ray list (TU 1434, TU 1195)

All 11 functions, `src/unsorted/tu_1434.cpp` and `src/unsorted/tu_1195.cpp`. No source-path strings; roles are inferred.

- **TU 1434** is renderer code. `sub_0abb470` calls `sub_0c1f080` with the background light set (`Unk_LightSet`, TU 1190);
  it passes each of the 64 slots to `sub_0c1f220`, which turns every enabled record (flag 0x10) into a description for
  `lights/runtime-lights.cpp`. The calls come in the order: table +0x30 to `sub_0a638b0` (point), +0x40 to `sub_0a63ff0`
  (cone), +0x50 to `sub_0a63ff0` or `sub_0a64e10` (textured), +0x38 to `sub_0a65f10` (type 4). The +0x48 records are skipped.
- A textured record becomes a cone light when its extra record has a non-zero first float, or when the view block's
  +0x424 is set. Its texture id (+0x40) is replaced by the pointer on first use (top bit of +0x88).
- The block at table +0x58 (optional) holds a format word (0..3) and one extra record per light, in the order of the
  counts +0x10, +0x14, +0x18, +0x1c, +0x20: near / far distance and fade ranges (`Unk_BgLightExtra`).
- A non-zero high byte in the count word +0x14 selects 0x54-byte records with their own up vector and radius.
- Render option +0x1f4 adds a white point light 10 m in front of the camera (intensity option +0x1f8).
- `sub_0c1efe0` is the phase of two blink rates at 300 ticks per second.
- **TU 1195** is renderer code (ndlib/lights): the 24-entry god-ray list `g_17585f0` (`Unk_GodRayList`), filled by
  `GodRayEmitter::Active::Update`, emptied by 0xef90 through `sub_0a6a220` and turned into type 3 lights by `sub_0a6a190`.
  The latter ignores the list it is given and reads count and quads from the frame block (+0x828, +0xf8).
- Original behaviour kept: `sub_0c1efe0` divides by zero for a rate above 300; a textured light of type 1 ignores the
  extra record's +0x28; the up vector of a 0x54-byte record is not rotated with its background.
- Deviation: the description of type 4 never sets +0x20 (copied to light +0x230), and the top flag bits of all
  descriptions are not set; both hold stack contents in the image and are 0 in the source.
- Evidence: original and rebuilt code run natively on the same memory, 100,000 random states per function (not the per-TU
  helper pairs), callees stubbed except `sub_0b43c70` and their arguments compared with the uninitialised parts masked: no
  difference. Rates above 300 were not generated. Not `tlou.py emu`, so the recorded verification stays `compiles`.
- Header: section "render-101" of `unk/ndlib-fx.h`.
- Proposals: add `m_58` (extra block) to `Unk_LightTableFull`; merge the `Unk_Bg*LightRec` types with `Unk_LightSrc` /
  `Unk_SpotLightSrc` (`unk/render.h`) and `Unk_StaticLightRec`; type the byte-pointer parameters of `sub_0c1f080` and
  `sub_0a6a190`; drop "not reconstructed" from the comments on TUs 1195 and 1434 in both headers. Module label
  `ndlib/lights` for TU 1195 and, less certain because of its position in the image, for TU 1434.

## render-102: particle block records (TU 1469) and water mesh helpers (TU 1470)

`src/unsorted/tu_1469.cpp` (5 functions) and `src/unsorted/tu_1470.cpp` (33), both complete. No source-path string in
either TU.

- **TU 1469 is particle code** (proposed label `ndlib/render/particle/ngen`). `sub_0c62260` is the builder the block cull
  (particle-cull.cpp 0xc4a687) calls for definition flag 0x100. For each live particle that passes the distance cull it
  writes one block record (`CullJob::sub_0c4d3f0`): position +0x10, rotation +0x30, colour +0x40, size +0x50 (x halved),
  view +0xf0 at +0x5c and a screen-size factor at +0x60. Definition byte +0x4c selects the space of position and rotation
  (1 parent space, 2 the emitter's frame, otherwise unchanged). `sub_0c62480` is the one-particle body, uncalled because
  it is inlined; `sub_0c62630` fills the record. What is drawn from these records is open.
- **TU 1470 is water mesh code**, not particle grid code (proposed label `ndlib/water`). Two debug printers name the
  parameter blocks `GridParams` (0x60 bytes) and `GerstnerParams` (0xe0 bytes) and most of their fields; these names are
  used in the source. Only `sub_0c63920` (TU 1461) and `sub_0c63970` / `sub_0c63ac0` (TU 1463) have callers.
  - `sub_0c63090` / `sub_0c63400`: per-frame constants of four Gerstner waves, then displacement, two tangents, normal and a
    weight at one position.
  - `sub_0c63dd0` / `sub_0c64060` / `sub_0c64200`: pack and unpack the 0x20-byte vertex (11:11:10 normal and tangent, byte
    colour, two dwords, position).
  - `sub_0c62c00` / `sub_0c62e10`: box and point against a plane set (0 outside, 1 inside, -1 crossing);
    `sub_0c62e80`: box against a list of plane sets.
  - Original behaviour kept: the unpackers `sub_0c63cd0` and `sub_0c64200` set z to 0 and divide by 1024 although the packer
    scales by 1023.5; `sub_0c63970` does not clamp negative values; the half conversion has no overflow handling.
- Evidence: original and rebuilt code run natively side by side (method of the render-91 section, callees stubbed and
  their arguments compared), 50,000 random inputs per function: no differing byte. Eight deliberate errors were all
  detected. NaN and infinite inputs were covered only for the single-value packers; the four helper-pair copies were not
  run, and the nine empty functions have nothing to compare. Not `tlou.py emu`, so the recorded verification stays `compiles`.
- Headers: none changed. The types are file-local. The comments "not reconstructed" on `sub_0c62260` in
  `unk/particle-ngen.h` and on the TU 1470 helpers in `unk/render.h` are now outdated.
- Open: the second argument of `sub_0c62630` and three of `sub_0c63dd0` are never read; `sub_0c642e0` prints a `%d` that is
  either its second argument or missing in the original; the arguments of the ten functions without a body.

## render-97: rain manager, water/rain-mgr.cpp (TU 1417)

All 36 functions, `src/shared/ndlib/water/rain-mgr.cpp` (path from the assert file string). Roles are inferred unless quoted.

- **Object.** `Unk_RainMgr` (`unk/ndlib-fx.h`, section render-97) is the layout of `g_1a94480`, 0x5500 bytes: two
  `Unk_RainUnit`, the material list and the materials found (+0x5358), the packages (+0x2540, +0x2548), one
  `Unk_RainViewState` per screen (+0x2690), the job counters (`m_counters`, assert text) and the intensity override
  (+0x5484). The shared declaration stays `uint8_t[]`.
- **Start-up.** `sub_0c135a0` makes one `Unk_RainDrawable` per unit (constants 0x8d0 bytes, 3000 elements of 0x40 bytes,
  indices of 200 quads). `sub_0c13750` ('Init') looks for materials whose name starts with a name of the DC list, and
  creates units 0 and 1.
- **Shader patch.** `sub_0c13830` changes the matched materials in place: in the pixel shader of every pass it lowers the
  first byte of each input-semantic entry by one when the first entry is 0x10.
- **Frame.** `sub_0c13e20` (RenderFrameJob) needs the water manager's byte +0x100, the unit's settings (+0xe60 / +0xf20 of
  the settings block) and the frame record's rain state (+0x188: distance 50, direction (0, -1, 0), two on/off bytes
  written by `$script::set-rain-state`). `SetupRain` fills the parameters (TU 1418) and starts `RainJob` (TU 1424).
- **Draw.** `sub_0c14450` waits for the jobs; `sub_0c145c0` uploads the units in pass 0x1a (`sub_0c147d0`, including the
  light that `sub_0b8a4f0` also uses) and adds their drawables to the draw list; `Unk_RainDrawable::vf_00` draws.
- Original behaviour kept: `sub_0c14520` writes through NULL without a frame record; every screen gets camera 0's
  position; once a unit was set up, `sub_0c144b0` ("it rains") stays true, since nothing in this TU clears the byte;
  the number of materials is not checked against the array; both messages of `sub_0c13bc0` print an empty name.
- Evidence: 30 functions run natively side by side with the original (method of the render-91 section), callees stubbed
  and their arguments compared, 20,000 random states each: no differing byte; 14 deliberate errors were all
  detected (two of them only after the inputs were extended to reach the limits concerned). Only read: the helper pair, the three
  empty functions and the static initialiser. Not `tlou.py emu`, so the recorded verification stays `compiles`.
- UNRESOLVED: the twelve records at unit +0xc60, the view-state fields +0x15d0 and +0x1628..+0x1650, manager +0x5400..
  +0x542c (a mesh set that this TU never fills), +0x5490 and +0x54a0.
- Proposals: `sub_0b6ad50`'s eighth parameter is 32 bits wide (`mov dword ptr [rsp + 8], 0` at 0xc1510d), material.cpp
  declares `void*` (not read); use the shared prototypes instead of the local ones in common-drawscript-init.cpp and
  nd-script-funcs.cpp.

## render-105: shared 2D drawing object, rain cells, laser drawing, whole-file reads (TUs 1369, 1426, 1432, 1433)

All open functions of the four TUs (8, 6, 3 and 6), files `src/unsorted/tu_NNNN.cpp` (no source-path strings). Roles are
inferred.

- **TU 1369 is renderer code** (proposal: label `ndlib/render`). It owns `g_1a7c208` (0x90 bytes): 19 shader sets
  {vertex, pixel, geometry} at +0x58, font texture views at +0x08, six constant buffers at +0x60..+0x88 of 0x40, 0x40,
  0x10, 0x30, 0x10 and 0x90 bytes.
  - `sub_0bb9090` creates it and `sub_0bb95b0` releases it (the font textures are not released). The byte at game
    interface +0x2e9c selects a second shader list and the font `main_0` instead of `main_00`.
  - `sub_0bb8f10` finds a font texture by path in the list at render manager +0x08, or without a list loads
    `data/fonts/<name>.tga`. The type and the writer of that list are UNRESOLVED.
  - `sub_0bb9640` is the static initialiser: it fills the two shader id lists `g_1a7c2a0` and `g_1a7c3d0`.
- **TU 1426 is the work of the rain job** (proposal: label `ndlib/water`). `sub_0c1b3f0` visits a cube of (2n+1)^3 cells
  around the camera and writes a 0x40-byte record for each cell that is at least 'Min dist' away and inside six planes
  (params +0x1f0). Positions drift with direction * time and wrap in the cube; each record also has the position one step
  earlier and two hashes. The number of records goes to job +0x18.
  - Original behaviour kept: the capacity is tested after a record is written; with no visible cell the old count stays;
    the step back in time is multiplied by the spacing, the drift is not; two values from `sub_0c53cb0` are not used.
  - UNRESOLVED: the offset at params +0x7c (three floats), which TU 1418 does not write.
- **TU 1432** (proposal: label `ndlib/fx`): `sub_0c1e9a0` draws the laser list of fxmgr.cpp with the empty immediate-mode
  functions of TU 1359; it has no caller.
- **TU 1433** is a general file helper that only renderer code calls (proposal: keep `ndlib`, or `ndlib/io`): read a whole
  file (`sub_0c1ed20`), free it (`sub_0c1ecf0`), file size, read into a given buffer. Original bug kept: the file stays
  open on every failure after the open.
- Evidence: the 13 non-empty functions other than the helper pairs were run natively against the original (method of the render-91
  section, callees stubbed), 30,000 random states each (the static initialiser once); the two empty functions of TU 1426 match byte for byte. One difference: for a NaN input
  `sub_0c1b3f0` stored a NaN of the other sign in one state. A second test found the exact distance threshold by
  bisection in 3,000 states, with equal results. Fourteen deliberate errors were all detected. The helper pairs have the
  code hashes of all other copies and were not run. Not `tlou.py emu`, so the recorded verification stays `compiles`.
- Header: section "render-105" of `unk/render.h` (three functions of TU 1359).
- Proposals: give `Unk_1a7c208` (`unk/render.h`) the full 0x90-byte layout (`Unk_T1369Lib`), after which the object can be
  defined in tu_1369.cpp and the offset accessors of tu_1347.cpp and tu_1351.cpp can go; merge `Unk_FileBuffer`
  (`unk/ndlib-io.h`; json-dom.cpp, json-mesh.cpp) into `Unk_FileData`, because their calls to `sub_0c1ed20` and
  `sub_0c1ecf0` name overloads that have no definition; add the count at +0x18 to `Unk_RainJob`.

## render-103: the ripple manager (TU 1415) and the mesh ambient-occluder table (TU 1109)

Files `src/unsorted/tu_1415.cpp` (23 functions) and `src/unsorted/tu_1109.cpp` (16); no source-path strings. Roles are inferred.

- **TU 1415 is water code.** `g_1a93220` (`Unk_RippleMgr`, 0x1160 bytes) wraps the ripple grid of TU 1459 (+0x30) and an
  override block (+0x940, `$script::set-ripples-values`). Proposal: label TUs 1415 and 1459 `ndlib/water`.
  - The frame's ripple block (`Unk_RippleFrame`, 0x840 bytes, context 0x31) hangs at `sub_09b1f00()` +0x180 and is created
    by whichever function needs it first. Its first 0x810 bytes are the constant buffer of the GPU work.
  - `sub_0c11ac0` (PreRenderFxWork) adds random rain ripples (interval and count from render settings +0xe80 / +0xe84),
    then publishes grid mode, size, time step and simulation values. `sub_0c12200` (RenderFrameJob) starts the GPU work.
  - `sub_0c10df0` adds the ripples of moving objects, rate-limited per kind with timers shared by all objects.
  - Original behaviour kept: a third test in kind 1 (more than 0.6 s) can never be reached; `sub_0c115d0` (no caller)
    accepts index 10 for a ten-entry table, which in the image lands on the guard and two timers behind the table.
- **TU 1109, mesh ambient-occluder table**, built like `ndlib/anim/mesh-table.cpp`: 512 records (`g_1725830`, count
  `g_172a830`) and a listener list (`g_172a838`). Login (`sub_09f43f0`, from LoginResItem) creates one volume texture and view
  per volume occluder, named 'ShadowOccluderVolume'; logout (`sub_09f46a0`) releases them and moves the last record into
  the gap. `draw-control.cpp` is the renderer user. The label `ndlib/anim` fits the neighbours and the shape: keep it.
  - Original behaviour kept: login does not check the count against 512; the listeners' copy of a removed record still holds
    the freed volume array.
- Evidence: every function except the helper pairs was run natively against the original on random states and call
  sequences with the callees stubbed (method of the render-91 section): 20,000 seeds per function and for mixed sequences
  of TU 1415, 40,000 sequences of TU 1109, no difference. Index 10 of `sub_0c115d0` was left out, because its effect
  depends on the memory layout. Fourteen deliberate errors were all detected. Not `tlou.py emu`: the recorded
  verification stays `compiles`.
- Headers (sections "render-103"): `unk/ndlib-fx.h` (ripple types, prototypes of TUs 1415 and 1459), `unk/render.h`
  (`Unk_MeshAoTableListener`, prototypes of TU 1109).
- Proposals: name the padding of `Unk_MeshAoRecord` (+0x08 volumes, +0x10 package name, +0x18 package id, +0x1c mesh id) and
  +0x00 of `Unk_MeshAoInfo` (mesh id, 0 = use the package id); declare the fourth parameter of `sub_0c119a0` as `bool`
  (0xc11a97 passes its low byte on) and `sub_0c12330` as returning the vector (it returns the result pointer in rax); in
  tu_1459.cpp `sub_0c51390` has a third float (0xc11aa2 passes the value again in xmm2, unread) and `sub_0c51800` /
  `sub_0c51810` take the grid (unread); use the shared `Unk_RippleValues` in nd-script-funcs.cpp.

## render-104: the render frame job (TU 4, `src/shared/common/common-drawscript.cpp`)

The whole TU (15 functions) is the driver between game frame and render frame; it draws nothing itself.

- **`KickJob`** (once per game frame): `sub_000ef90` copies game state into the current frame block, `RenderFrameJob`
  is started for it, then `PrepareNewRenderFrame` makes the next block current. The counter `g_17150b0` goes down by one
  per frame: the job of frame n waits for 1 - n. Option +0x7b8 is the allowed lag: 0 waits here, > 0 lets **`WaitForJob`**
  wait for the frame min(option, 4) back, a change of the value waits for the GPU.
- **`sub_000ef90`**, sources of the frame block fields (copies in allocator context 0x31): +0xd8 camera 0, +0xe0 render
  settings, +0xe8 render options, +0xf0 `g_1526120`, +0xf8 / +0x828 god rays, +0x100..+0x110 with counts +0x830..+0x840
  ambient-shadow occluder lists, +0x118 reflection plane 0, +0x120 foreground instances, +0x128 menu view snapshot,
  +0x130 particle manager result, +0x140 throw arc, +0x160 / +0x168 TU 1274 records, +0x1b0 flashlight slots, +0x810 /
  +0x818 pass and material named 'CloudShadow', +0x880 HUD draw list, +0x900 / +0x910 / +0x920 active camera position,
  camera manager position and z axis, +0x008 / +0x050 two clocks (time scale not copied). It also chooses the HDR mode
  (option +0x7ec) and the display mode (options +0xf0, +0x7d0, +0x21d).
- **`RenderFrameJob`**: resets allocator contexts 0x32, 0x33, 0x2f, 0x34; 'RenderFrameBegin' context; `BeginFrame`; movie,
  water and ripple updates; `sub_0a96dc0` (main draw, with the throw arc `sub_0010590`, `sub_00105e0` and the HUD hook
  `sub_000e540` as callbacks); 2D pass `sub_000e150`; emblem; screen shots; 'RenderFrameEnd' context; then
  `WaitOnContextDone` for the frame option +0x7bc back.
- **`BuildHudContext`** is a job of its own, started and awaited by `sub_000e540`.
- **`ReplayLastFrame`** (inlined; options +0xcf / +0xd0) submits the frame's command buffers again and asserts when a
  context does not finish within 2000 polls of 1 ms; it keeps waiting after the assert.
- No callers: 0xdf10 and 0xdfd0 (also inlined into 0xe3c0 and 0xe150).
- Evidence: original and rebuilt code run natively with all callees stubbed and their arguments, the frame block, the
  options and the allocated copies compared; 6,000 random states per entry point (KickJob, WaitForJob, RenderFrameJob,
  0xdf10, 0xdfd0; the rest is reached through them) and one run of the static initialiser. No difference; every original
  instruction except alignment padding was reached. Only struct padding is copied differently. Not `tlou.py emu`, so the recorded verification
  stays `compiles`.
- Proposals: `CameraControl` slot +0x220 takes an output position and returns bool (0xf35e); correct the `void*`
  declaration of `sub_0b4f020` to `const uint32_t*`; drop `sub_09b1a60` (startup.h) for `PrepareNewRenderFrame`; name the
  tail of `Unk_SubmitEntry` (+0x38 first label reset, +0x40 count, +0x48 marker count); move `Unk_ScreenShotCtrl`,
  `Unk_CutsceneCapture` and `Unk_CaptureSaveJob` to shared headers; one class for `*g_173f590` (slot +0x38 returns a
  pointer). `m_frameCount` is at +0x28 of the `g_156a480` object (assert text of KickJob).
- Unresolved: owner of `g_17150b0`, roles of frame +0x868 / +0x870 and of `g_1565b28`.

### Link audit

The 14 VideoOut imports in `unk/render.h` and four JPEG encoder imports in
`unk/sce-jpeg-enc.h` use C linkage to match their NID names. The two mesh
base destructors in `unk/render.h` are defaulted. The original derived
destructors have no corresponding out-of-line base destructor calls.
The selection state at 0x181a480 is shared with TU 1.
