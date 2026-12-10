# ndlib/render

Original `shared/src/ndlib/render/` (TUs 1233-1471 with gaps). Shared declarations: `src/include/unk/render.h`.
This page starts with the `ndgi` submission path; add sections as TUs land.

## ndgi/frame-submission.cpp (TU 1315, render-1)

7 functions, 0xb49c70..0xb4a91d, all `reconstructed` / `compiles` (modern clang: 1 MATCH*, 6 MISMATCH;
the differences seen are compiler-only: lea+load of the extern globals, `strcpy` not folded).

**Request queue.** `sub_0b49e50` appends an `Unk_FrameSubmitRequest*` to a 4-slot FIFO (`g_1a39250`,
count `g_1a39270`) under `g_1a39290` and signals `g_1a392b0`. There is no capacity check. Callers:
0xb28810, 0xb28a30 (not reconstructed). `sub_0b49eb0` creates the mutex, condition variable and the
"Frame Submission" thread (stack 0x10000, priority 699, all CPUs, joinable); `sub_0b4a740` joins and
destroys them, but nothing tells the thread to stop.

**PerformSubmissionThread** (0xb49f60) pops one request at a time and first waits for frame
`m_frameNumber - 3` (`sub_09b2060`, 1 ms sleeps). Then one of three paths:

| Request | What it does |
|---|---|
| `m_flip` (+0x00) | `sceGnmSubmitAndFlipCommandBuffers` with the request's own buffer/flip fields, assert `status == SCE_GNM_OK` (line 0x21e), then `sub_0abb870` (submit-done keep-alive) and an rdtsc into the frame record +0x9d0 |
| `m_batch` (+0x01) | Groups consecutive entries with the same target into scratch arrays (ScopedTempAllocator); the graphics ring goes through `sceGnmSubmitCommandBuffers`, a queue through the local ring writer `sub_0b4a780`, except the final group, which uses the SDK queue submit 0xdd0420 |
| neither | One submit per entry. With the debug byte `g_181a770[+0x34]` set, spins until the entry's label equals the frame number; more than 2 s (time inside `sub_09b33b0` excluded) prints "Context '%s' did not complete in %.2f sec." on channel 6, dumps the buffer (`sub_0b4f020`) and breaks with `int 0x41` |

**Ring writer** `sub_0b4a780`: writes indirect-buffer calls (`sub_0e0cab0`) into `Unk_GpuQueue::m_ring`,
padding and wrapping when fewer than 4 dwords remain, waiting while full (read offset == write + 1), and
ringing `sceGnmDingDong` for each new write offset. Its "last kicked" offset starts at `(write - end)`, so
the first comparison always differs.

**Layouts** (`unk/render.h`): `Unk_FrameSubmitRequest` (0x60 used), `Unk_FrameSubmitEntry` (0x50),
`Unk_FrameSubmitFrame` (+0x00, +0x9d0), `Unk_GpuQueue` (+0x08, +0x10, ring at +0x18), `Unk_GpuRing`.

### Open questions

* Who fills requests (0xb28810 / 0xb28a30, probably ndgi-orbis) and what sets `m_batch`.
* `sub_09b2060` (frame-params.cpp) and `sub_09b33b0` (TU 1062): roles inferred only.
* Whether `Unk_GpuQueue` is the `Unk_ComputeQueue` of `ngen/compute-queue-mgr.cpp`.
* The `ppNames` array in the batch path is filled and never read.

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

## ndgi/cached-device-context.cpp (TU 1316, render-1)

Redundant-state filters over the device context: blend (state, factor; mask not cached), depth
and stencil reference, raster, three single-pointer states (+0xf308/+0xf310/+0xf318), and the
array setters `Set{Vs,Ps}{ConstantBuffers,Samplers,Textures}` (16 / 16 / 128 slots,
`m_ahCurrent*` arrays from +0xe908, names from assert text). The filter is on when
`g_181a770 +0x7b3` (`Unk_RenderOptions::field_7b3`) is set. Array setters assert that neither
array is in Garlic memory (an inline `IsGarlicPtr` over the areas of `sub_0c7d240` / `sub_0c7d270`).
Texture setters also pass every non-NULL texture to `sub_0b43d00` with +0xe8c0. The cached layout
is a file-local overlay (`Unk_CachedDeviceContext`) of the incomplete `Unk_GfxContext`. The five
reset/init routines (0xb4ab00..0xb4b5b0) are not reconstructed.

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

## post/post-shape-win.cpp (TU 1339, render-1)

All 17 functions. `Unk_PostShapes` (`unk/render.h`) holds the shared post-processing geometry:
* a unit quad, a full-screen triangle, a quad at z = 1 and a ±1 cube, copied from stack arrays;
* a 10 x 10 sphere built at run time in 16-aligned `alloca` arrays (TU 1261 callees).

Buffers are created through TU 1314 (`sub_0b49220` vertex, `sub_0b49360` index). The draw
functions bind a vertex layout from `g_179fb98.m_1d0[]` (0, 6 or 11), then the index buffer, then
a primitive type (8 for strip, 5 for list), then the technique's shaders, and draw.
`DrawQuadCore` (string evidence) looks the technique up in the post-shading array at
`g_1a75f30+0x7d0` and asserts "pTech".

The quad constant buffer (0x60 bytes) is the product of diag(±1, ±1, 1, 1) and a scale/offset
matrix, followed by (2, -2, -1, 1) and (0.5, -0.5, 1, 1). It is reconstructed by value; the
original shuffle sequences are not reproduced.

Original behaviour kept: the release function `sub_0b916d0` frees eight buffers but not the
sphere's (+0x40 / +0x48).

Open:
* the roles of the buffer-creation arguments;
* the parameter block of `sub_0b90ab0` (only +0x00..+0x3f, +0x80 and +0x94 are read).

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

## post/post-geometry.cpp (TU 1340, render-1)

4 of 12 functions: the helper pair, `FindEdge` (string-evidence) and an unreferenced
plane-distance helper.

* **Shapes.** Convex shapes for post effects are vertex, edge and polygon lists of at most 1024
  each, built for a hard-coded cube (0xb91fa0) and for spheres (`CreateSphere`).
* **Edge packing.** An edge packs vertex 0 in bits 0-10 and vertex 1 in bits 11-21. `FindEdge`
  returns the edge index, with bit 11 set when the edge is stored reversed.
* **Not reconstructed.** Buffer creation (0xb91e30, 0xb933c0) uses the buffer classes that
  `ngen/buffers.cpp` keeps file-local. **Proposal:** move `Unk_Buffer` / `Unk_RwBuffer` into
  `unk/render.h` so other TUs can call `CreateRawBuffer`.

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
