# NDLib camera

## Final-camera initialization

`sub_0a253d0` initializes the render-camera defaults in both `g_172db10` records. Each record
has a stride of `0x2e0`: the function writes `0x7f7fffff` at `+0x290`, zero at `+0x294`, the
bytes at `+0x2b0`, `+0x2b1`, `+0x2b3`, `+0x2b4`, `+0x2b5`, and `+0x2b6` to `0, 0, 0, 0, 1, 0`,
the vector `{-1, -1, 1, 1}` at `+0x2a0`, and `{1, 1, 0, 0}` at `+0x2b8`. The unlisted byte
`+0x2b2` is not written.

The shared declaration of `g_172db10` and its per-screen stride are in `unk/camera.h`. This
function compiles with `MISMATCH`; no behavioral verification was run.

## `Set` at 0xa25050 — dependency proposal

The assert strings identify `sub_0a25050` as `Set`. Its disassembly copies a `Unk_CameraLocation`
locator, normalizes its quaternion, gets and wraps the location FOV, builds the render-camera
matrix and projection values, writes the caller-supplied camera parameters, obtains scale/offset
through `GetCameraScaleOffset`, updates the render camera, and asserts if `sub_0aaafd0` rejects it.
The ABI shows `this`, a location pointer, and four scalar float arguments; the caller-specific
roles of those floats remain placeholders.

`GetCameraScaleOffset` is declared in `unk/render.h`, but the validity helper has no shared
declaration. Its ABI supports `bool sub_0aaafd0(const Unk_RenderCamera* pCamera);`. That header is
owned by another agent, so the declaration is proposed rather than added. The function remains
unreconstructed until the shared declaration is available.
