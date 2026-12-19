// Shared provisional declarations for ndlib effects: shared/src/ndlib/lights/ (TU 1191
// god-ray-emitter.cpp) and shared/src/ndlib/fx/ (TU 1164 wetmask.cpp).
// NOT an original header.  Owner: o55-ndfx-1.  Others may append; do not reorder.
//
// Evidence tags: [V] read/written as described (address given), [N] name from image text
// (type / state registration strings, assert text), [I] inferred.
#ifndef UNK_NDLIB_FX_H
#define UNK_NDLIB_FX_H

#include <stddef.h>
#include <stdint.h>

#include "unk/simd-vec.h"
#include "unk/process.h"
#include "unk/game-object.h"   // NdLocatableObject, Unk_ProcessStateObj, Unk_StateRecord
#include "unk/render.h"        // Unk_179fb98 g_179fb98, SetVsConstantBuffers

struct Unk_Region;   // unk/region.h

// ===========================================================================
// ndlib/lights/god-ray-emitter.cpp (TU 1191)
// ===========================================================================

// GodRayEmitter [N: type record "GodRayEmitter", parent "NdLocatableObject", heap 0x10000,
// static initialiser 0xa61cb0].  vtable 0x14ecc78 (59 slots: the 58 of NdLocatableObject plus
// +0x1d0); sizeof 0x180 [V: factory 0xa61980 allocates 0x180].  Members start at
// NdLocatableObject's data size 0x13c.  Field roles [I]; spawner property keys [V 0xa61520].
class GodRayEmitter : public NdLocatableObject
{
public:
    GodRayEmitter();                                             // 0xa61870
    virtual ~GodRayEmitter();                                    // +0x000 D1 0xa618a0, +0x008 D0 0xa618b0
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x010 0xa618d0 (Process::vf_10)
    virtual void vf_58();                                        // +0x058 0xa619f0 request state "Active"
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);             // +0x060 0xa61520 Init
    virtual void vf_70();                                        // +0x070 0xa611f0 [N assert function name 'GoInitialState']
    virtual void vf_78(Unk_Event* pEvent);                       // +0x078 0xa618e0 region enter / exit events
    // --- slot introduced by GodRayEmitter ---
    virtual void vf_1d0();                                       // +0x1d0 0xa61a30 request state "Off"

    bool     field_13c;     // +0x13c [V] property 0x37cacd11 != 0: initial state "Off" (vf_70) [I role]
    bool     field_13d;      // +0x13d [V] property 0x1f7a72c5 (I32) != 0; passed to sub_0a6a110
    U8       pad_13e[2];
    I32      field_140;  // +0x140 [V] regions entered minus regions exited (vf_78)
    float    field_144;    // +0x144 [V] property 0x58ac65bd: scale of the local X axis [I role]
    float    field_148;   // +0x148 [V] property 0x081fe4df: scale of the local Y axis [I role]
    float    field_14c;      // +0x14c [V] property 0xc1924e9a
    float    field_150;      // +0x150 [V] property 0x07db7c79
    U8       pad_154[0xc];
    Unk_Vec4 field_160;        // +0x160 [V] property 0x3bc11f95 (vector), default (1,1,1,1) [I role]
    float    field_170;      // +0x170 [V] property 0x4468f46d
    float    field_174;      // +0x174 [V] property 0x214d140d
    float    field_178;      // +0x178 [V] property 0xf600c20a
    float    field_17c;      // +0x17c [V] property 0xb393b95f

    class Active;            // [N state record "Active", g_1757d60, priority 6] vtable 0x14ece60
    class Off;               // [N state record "Off",    g_1757d80, priority 6] vtable 0x14ecea8
};

class GodRayEmitter::Active : public Unk_ProcessStateObj
{
public:
    virtual ~Active();                                   // 0xa61a40 / 0xa61a50
    virtual void OnEvent(Unk_Event* pEvent);             // +0x10 0xa61a70
    virtual void Enter();                                // +0x18 0xa61a90 empty
    virtual void Exit();                                 // +0x20 0xa61aa0 empty
    virtual void Update();                               // +0x28 0xa61ab0 submit the god-ray quad
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0xa619c0
};

class GodRayEmitter::Off : public Unk_ProcessStateObj
{
public:
    virtual ~Off();                                      // 0xa61c40 / 0xa61c50
    virtual void OnEvent(Unk_Event* pEvent);             // +0x10 0xa61c70
    virtual void Enter();                                // +0x18 0xa61c90 empty
    virtual void Update();                               // +0x28 0xa61ca0 empty (Exit inherited, 0x1bca0)
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0xa61a00
};

extern Unk_TypeRecord  g_1757cd0;   // type record "GodRayEmitter"
extern Unk_StateRecord g_1757d60;   // GodRayEmitter "Active"
extern Unk_StateRecord g_1757d80;   // GodRayEmitter "Off"

// Called by the region system (TU 831) when a region is entered / exited: send event
// 0x3d4eeb79 / 0xce553a5c to every process named by the region's 0xcbf8d2ce tags.
// [N: assert function names 'RegionEntered' / 'RegionExited'].
void RegionEntered(Unk_Region* pRegion);   // 0xa60ed0
void RegionExited(Unk_Region* pRegion);    // 0xa61060

// TU 1195 (no path; not reconstructed): append one god-ray quad to a 24-entry list
// (count U32 at +0, 0x80-byte entries from +0x10: corners +0x10..+0x4f, id +0x50, a +0x54,
// b +0x58, colour +0x60, c..f +0x70..+0x7c, flag +0x80); ignored when the list is full
// [V 0xa6a110].  Roles [I].
void sub_0a6a110(void* pList, U32 id, const Unk_Vec4* pCorners, const Unk_Vec4* pColor,
                 float a, float b, float c, float d, float e, float f, bool flag);
extern U8 g_17585f0[];   // the god-ray list passed by GodRayEmitter::Active::Update [V]

// ===========================================================================
// ndlib/fx/wetmask.cpp (TU 1164).  The three classes are embedded in the fx manager
// (fxmgr.cpp, TU 1162, not reconstructed): eight Unk_0a38bc0 from +0xc4 (stride 0x374) and
// Unk_0a385b0 from +0x1ca0 (stride 0x170) [V 0xa33bb0].  Class names are placeholders named
// after their first initialiser, except DameMask [N: assert message 'DameMask::Init too many
// rows/cols' in InitMemory].
// ===========================================================================

struct Unk_GfxContext;   // graphics device context (ndgi; same incomplete type as movie-rendering.cpp)

// Screen-space rectangle with a value and an alpha, 0x1c bytes.  'v' / 'a' [N: printf format
// '   %d t:%d  v: %f a: %f (%f, %f) (%f, %f)' in 0xa38e10, which prints t, v, a, (x0, y0), (x1, y1)].
struct Unk_FxRect
{
    I32   m_type;   // +0x00 [V] 't': 0 / 1 / 2 selects the blend state (0xa38fa0)
    float field_04;     // +0x04 [V]
    float field_08;     // +0x08 [V]
    float field_0c;     // +0x0c [V]
    float field_10;     // +0x10 [V]
    float m_v;      // +0x14 [V] written to the colour constant as (v, v, v, a)
    float m_a;      // +0x18 [V]
};

// 0x170 bytes [V stride in 0xa33bb0].  Draws its rectangles into the render-target set
// field_04 of g_17a1290.  Roles [I].
class Unk_0a385b0
{
public:
    void  sub_0a385b0();                                       // initial values
    void  sub_0a385e0(I32 a, U32 target);                      // set target, reset
    void  sub_0a38600();                                       // reset
    void  sub_0a38620();                                       // field_04 = -1
    bool  sub_0a38630() const;                                 // has rectangles
    void  sub_0a38640(Unk_GfxContext* pCtx);                   // bind each target of the set
    void  sub_0a386c0(Unk_GfxContext* pCtx);                   // render
    void  sub_0a389c0(Unk_GfxContext* pCtx, const Unk_FxRect* pRects, I32 count, bool blend);
    void  sub_0a38b40(bool second, float x0, float y0, float x1, float y1, float v, float a);
    void* sub_0a38ba0() const;                                 // texture of the set's first target
    void  sub_0a397e0(I32 a, U32 target);                      // set target, reset, +0x16c = 0
    void  sub_0a39810();                                       // field_18 = true
    void  sub_0a39820(float v);                                // full-screen rectangle 1 - v

    U8         field_00;       // +0x00 [V] 1
    U8         field_01;       // +0x01 [V] 1
    U8         pad_02[2];
    U32        field_04;       // +0x04 [V] render-target set index into g_17a1290 (+0x4850, 0x50 each); -1 none
    U8         pad_08[4];
    I32        field_0c;       // +0x0c [V] -1 / init argument
    I32        field_10;     // +0x10 [V] at most 10
    I32        field_14;    // +0x14 [V] at most 2
    bool       field_18;        // +0x18 [V] clear the targets on the next render
    U8         pad_19[3];
    Unk_FxRect field_1c[10];    // +0x1c [V]
    Unk_FxRect field_134[2];    // +0x134 [V] drawn with a blend state from RequestBlendState
    U32        field_16c;      // +0x16c [V] 0
};

// 0x374 bytes [V stride in 0xa33bb0].  Rectangles that add to (m_add) or subtract from
// (m_sub, 'substract' [N printf text]) the render-target set field_08 + 0x5d of g_17a1290.
class Unk_0a38bc0
{
public:
    void  sub_0a38bc0();                                       // initial values
    void  sub_0a38bf0(U32 index);                              // set index, reset
    void  sub_0a38c10();                                       // reset
    void  sub_0a38c20();                                       // empty
    void  sub_0a38c30();                                       // reset with one full-screen rectangle
    void  sub_0a38c80(float v);                                // full-screen rectangle (v, 1)
    bool  sub_0a38cc0();                                       // periodic fade; has rectangles
    void  sub_0a38d60(bool sub, bool type1, float x0, float y0, float x1, float y1, float v, float a);
    bool  sub_0a38de0();                                       // true
    void  sub_0a38df0(bool a);                                 // empty; fxmgr passes a bool [V 0xa358a4] (render-42)
    void  sub_0a38e00(float a, float b, float c);              // empty; fxmgr passes xmm0-2 [V 0xa35992..0xa359b0] (render-42)
    void  sub_0a38e10(Unk_GfxContext* pCtx);                   // render both lists, reset
    void  sub_0a38fa0(Unk_GfxContext* pCtx, const Unk_FxRect* pRects, I32 count, bool unused);
    void  sub_0a39230(Unk_GfxContext* pCtx);                   // bind each target of the set
    // fxmgr.cpp passes two bools (esi, edx) and six floats like sub_0a38d60 [V 0xa35aab..0xa35ad0];
    // the callee reads only xmm0-4 (render-42, signature widened, codegen unchanged).
    void  sub_0a392b0(bool sub, bool type1, float x0, float y0, float x1, float y1, float a,
                      float unused);
    void  sub_0a39300(float v);                                // full-screen type-1 rectangle (v, v)
    void  sub_0a39340(float a);                                // full-screen rectangle (0, a)
    void  sub_0a39380(float v);                                // rate-limited sub_0a39300
    void* sub_0a393e0() const;                                 // preset texture field_08 + 0x4f

    U8         field_00;       // +0x00 [V] 1
    U8         field_01;       // +0x01 [V] 1
    U8         pad_02[6];
    U32        field_08;        // +0x08 [V]
    float      field_0c;     // +0x0c [V] time of the last periodic rectangle (0xa38cc0)
    float      field_10; // +0x10 [V] 0.15 / 0.1
    float      field_14;  // +0x14 [V] 0.07 (0xa39380)
    float      field_18;     // +0x18 [V] time of the last 0xa39380 call
    bool       field_1c;         // +0x1c [V] 1: periodic rectangles enabled
    U8         field_1d;       // +0x1d [V] 0
    U8         field_1e;       // +0x1e [V] 0
    U8         pad_1f;
    float      field_20;      // +0x20 [V] time of the last 0xa39380 rectangle
    I32        m_numAdd;       // +0x24 [V] at most 20
    I32        m_numSub;       // +0x28 [V] at most 10
    Unk_FxRect m_add[20];      // +0x2c [V]
    Unk_FxRect m_sub[10];      // +0x25c [V]
};

// DameMask [N]: two byte grids of m_rows x m_cols (at most 32 x 32) ['m_rows', 'm_cols' N].
class DameMask
{
public:
    void InitMemory(U16 cols, U16 rows);                       // 0xa39400 [N assert function name]
    void sub_0a394f0(U32 x, U32 y, float v);                   // set one cell
    void sub_0a39530(float x0, float y0, float x1, float y1, float v);   // fill a rectangle
    void sub_0a39660(float x0, float y0, float x1, float y1, float v);   // add to a rectangle
    void sub_0a39760(float v);                                 // fill all
    void sub_0a397a0();                                        // release the two textures

    U8    pad_00[6];
    U16   field_06;      // +0x06 [V] m_rows * m_cols
    U16   m_cols;      // +0x08 [V]
    U16   m_rows;      // +0x0a [V]
    U8    pad_0c[4];
    void* field_10;     // +0x10 [V] released by sub_0afa960 (0xa397a0)
    void* field_18;     // +0x18 [V]
    U8    pad_20[8];
    U8*   field_28;    // +0x28 [V] written when g_172e520 +0xa0 == 0 (0xa394f0)
    U8*   field_30;    // +0x30 [V]
};
U8 sub_0a39640(U8 a, U8 b);   // 0xa39640 saturating byte add

// ---- callees outside ndlib/fx used by wetmask.cpp (render: ndgi TUs 1312-1316 and others;
// not reconstructed; prototypes follow movie-rendering.cpp where it declares the same callee).
// Roles [I].
extern U8 g_17a1290[];   // render targets: 0x58-byte presets from +0 (texture +0x08); 0x50-byte
                         // target sets from +0x4850 (U32 count, then target pointers; target +0x08
                         // texture, +0x20 surface) [V 0xa38640, 0xa38ba0, 0xa393e0]
extern U8 g_1a75f30[];   // render globals: +0x550 / +0x568 constant allocators [V]
// g_179fb98 (render states read at +0x108, +0x130, +0x148, +0x1a0 [V]): Unk_179fb98 in unk/render.h.
extern U8 g_1a51360[];   // blend-state cache passed to RequestBlendState [V]
extern U8 g_1a79368[];   // screen-quad helper of sub_0b90ea0 [V]
extern U8 g_172e520[];   // frame state: +0x08 float time, +0x9a debug print, +0xa0 U32 [V]
void  sub_0abd6e0(U8* pTargets, Unk_GfxContext* pCtx, uint32_t set, uint32_t slice, uint32_t mip,
                  bool useDefaultDepth);   // bind target set (render-1: was void* b, c, d) [V 0xabd6f4]
void  sub_0b309c0(Unk_GfxContext* pCtx, void* pSurface, U32 slot, U32 a);   // reads only dl of slot [V]                       // ndgi-orbis-device-context.cpp
// The callee never reads r8; the callers pass the target index there [V 0xa38779].
void  ClearRenderSurface(Unk_GfxContext* pCtx, void* pSurface, const void* pColor, U32 a, U32 index);
// SetPsTextures, SetPsConstantBuffers, sub_0b4b920, sub_0b4b980 (cached-device-context.cpp): declared
// in unk/render.h (moved by o55-rnd-5).
// SetVsConstantBuffers: declared in unk/render.h.
void* RequestBlendState(void* pCache, bool a, bool b, U32 c, U32 d, U32 e, U32 f, U32 g, U32 h, I32 i);
void* sub_0b436b0(void** pAlloc, uint64_t size, void** ppGpu);
void  sub_0b437d0(void** pAlloc, Unk_GfxContext* pCtx, void* p, uint32_t size);
// sub_0b4b840 (pFactor: const float*; o55-rnd-4: was uint32_t, the callee reads the full rdx):
// declared in unk/render.h with the other cached-device-context.cpp functions (moved by o55-rnd-5).
// post-shape-win.cpp (TU 1339).  b and c are tested as bytes [V 0xb90f1b, 0xb90f2a] (o55-rnd-6:
// were uint32_t); x0..y1 are scale x/y and offset x/y of the quad in [0, 1] screen space.
void  sub_0b90ea0(void* pQuad, Unk_GfxContext* pCtx, uint32_t a, U8 b, U8 c,
                  float x0, float y0, float x1, float y1);
// texture-map.cpp 0xafa960 (Unk_TextureMap::Release there, which takes no argument).
// UNRESOLVED: 0xa397a0 passes esi = 1, which the body never reads (identical-code folding
// of a one-argument function cannot be excluded).
void  sub_0afa960(void* pTex, U32 a);

// ---- appended by o55-rnd-4 (render/lighting/ssr.cpp, render/cubemap-set.cpp) ----
// Render-target sets of g_17a1290 (0x50 bytes each from +0x4850; the same layout wetmask.cpp
// keeps file-local).  The assert texts of UpdateConstBuffer (0xb11b43..) read
// 'g_renderTargetMgr.GetColorSurfaceByRenderTargetId(kRtPrimaryNoDepth)->GetWidth(0)' for the
// first target of set 6 (kRtGBuffer: set 46, kRtSsrTempBuffer0..2: sets 72..74) [N].
struct Unk_RtTarget
{
    U8    pad_00[8];
    void* m_08;        // +0x08 texture [V]
    U8    pad_10[0x10];
    void* m_20;        // +0x20 surface [V]
    U8    pad_28[0x1e];
    U16   m_46;        // +0x46 width; GetWidth(0) is m_46, or 1 when 0 [V 0xb11b04]
    U16   m_48;        // +0x48 height; GetHeight(0) likewise [V 0xb11b14]
};
struct Unk_RtTargetSet
{
    U32           m_count;        // +0x00 [V]
    U32           pad_04;
    Unk_RtTarget* m_targets[9];   // +0x08 [V]
};
static inline Unk_RtTargetSet& UnkR_TargetSet(U32 id)
{
    return ((Unk_RtTargetSet*)(g_17a1290 + 0x4850))[id];
}
// Render-target manager calls (render-target-mgr, TU UNRESOLVED; not reconstructed).  Roles [I].
void sub_0abeb80(U8* pTargets, Unk_GfxContext* pCtx, U32 set, U32 a, U32 b, U32 c);
void sub_0abdd50(U8* pTargets, Unk_GfxContext* pCtx, U32 set, U32 a, U32 b);   // rdi never read [V]
// Full-screen pass with a shader pair (rcx never read; r8 read as a byte) [V 0xb90ca0].
void sub_0b90ca0(void* pQuad, Unk_GfxContext* pCtx, void* pPass, U32 unused, U8 b);
extern U8 g_1961b80[];   // object whose +0x08 is bound as a texture by ssr.cpp [V 0xb12340]
extern U8 g_181db24[];   // byte +0x0f gates sub_0abdd50 in ssr.cpp [V 0xb123f0]

// ===========================================================================
// ndlib/fx/wetfx.cpp (TU 1165).  Appended by o55-ndfx-2.  The object is owned by the fx manager
// (fxmgr.cpp, TU 1162, not reconstructed; constructor called from 0xa33bb0).  Class name is a
// placeholder named after its initialiser; the TU's only image names are UpdateWetness and
// 'm_numWaterDetectors < kMaxWaterDetectors' / 'testPoints' (assert text in UpdateWetness).
// ===========================================================================

#include "unk/ndphys.h"   // Unk_CastJob, Unk_CastProbe90, Unk_WaterDetector (complete types needed)

// Output block of sub_0c0f680 (unk/render.h), 0x288 bytes on the caller's stack (0xa3a030).
// Only the members the caller initialises or reads are declared.  Roles [I].
struct Unk_0c0f680Out
{
    U8       pad_000[0xc0];
    Unk_Vec4 field_c0[4];      // +0x0c0 [V] 4x4 matrix rows read by 0xa3a123
    U8       pad_100[0x150];
    float    field_250;        // +0x250 [V] FLT_MAX
    U32      field_254;        // +0x254 [V] 0
    U8       pad_258[8];
    float    field_260[4];     // +0x260 [V] (1, 1, 0, 0)
    U8       field_270;        // +0x270 [V] 0
    U8       field_271;        // +0x271 [V] 0
    U8       pad_272;
    U8       field_273;        // +0x273 [V] 0
    U8       field_274;        // +0x274 [V] 0
    U8       field_275;        // +0x275 [V] 1
    U8       field_276;        // +0x276 [V] 0
    U8       pad_277;
    float    field_278[4];     // +0x278 [V] (-1, -1, 1, 1)

    // INFERRED: an inline constructor (the caller stores these before the call, 0xa3a08e..0xa3a0bc).
    Unk_0c0f680Out()
        : field_250(3.4028235e38f), field_254(0), field_270(0), field_271(0), field_273(0),
          field_274(0), field_275(1), field_276(0)
    {
        field_260[0] = 1.0f;  field_260[1] = 1.0f;  field_260[2] = 0.0f; field_260[3] = 0.0f;
        field_278[0] = -1.0f; field_278[1] = -1.0f; field_278[2] = 1.0f; field_278[3] = 1.0f;
    }
};

// Read-back buffer slot: an Unk_RwBuffer (0x18 bytes) at a 0x20 stride [V 0xa39c97..0xa39ed0].
struct Unk_WetFxBuffer
{
    Unk_RwBuffer m_buf;        // +0x00
    U8           pad_18[8];
};

class Unk_0a39a40
{
public:
    enum { kNumProbes = 80, kNumSlots = 5, kNumPoints = 300 };   // [V loop bounds]

    void  sub_0a39a40();                                   // initial values (from the fx manager)
    void  sub_0a39b50();                                   // reset, then create the GPU buffers
    void  sub_0a39bd0();                                   // reset the detectors and the job
    void  sub_0a39c40();                                   // create the GPU buffers once
    void  sub_0a39ed0(Unk_RwBuffer* pBuf, Unk_GpuFormat fmt, U32 a, U32 b, const char* bufName,
                      const char* viewName);               // create one read-back buffer (this unread)
    void  sub_0a39f60();                                   // kick the probes
    void  sub_0a3a030(Unk_GfxContext* pCtx);               // dispatch the wetness compute shader
    void  sub_0a3a340();                                   // collect the probes, next slot
    void  sub_0a3a3f0(const U8* pFrame);                   // copy a slot's read-back values
    Unk_CastJob* Job() { return (Unk_CastJob*)m_job; }

    alignas(16) U8    m_job[0xd0];                        // +0x0000 [V] sphere cast job (TU 958, ctor sub_0936f00)
    U8                field_d0;                           // +0x00d0 [V] probes kicked (tested != 0, 0xa3a366)
    U8                pad_d1[0xf];
    Unk_CastProbe90   field_e0[kNumProbes];               // +0x00e0 [V]
    Unk_WaterDetector field_2de0[kNumProbes];             // +0x2de0 [V] (unk/ndphys.h)
    Unk_Vec4          field_5ae0[kNumSlots][kNumPoints];  // +0x5ae0 [V] copied into the constant buffer
    float             field_b8a0[kNumSlots][kNumPoints];  // +0xb8a0 [V] read-back values; -1.2345 = pending
    I32               field_d010;                         // +0xd010 [V] probes queued
    I32               field_d014;                         // +0xd014 [V] probes of the kicked job
    I32               field_d018;                         // +0xd018 [V]
    U8                pad_d01c[0xc];
    I32               field_d028;                         // +0xd028 [V]
    bool              field_d02c;                         // +0xd02c [V] probe results collected
    U8                pad_d02d[3];
    U64               field_d030;                         // +0xd030 [V]
    U32               field_d038;                         // +0xd038 [V] 0..2
    bool              field_d03c;                         // +0xd03c [V] GPU buffers created
    U8                pad_d03d[3];
    void*             field_d040;                         // +0xd040 [V] constant buffer (sub_0b49500)
    U8                pad_d048[8];
    Unk_WetFxBuffer   field_d050[kNumSlots];              // +0xd050 [V]
    void*             field_d0f0[kNumSlots];              // +0xd0f0 [V] dispatch labels
};
bool sub_0a3a6d0(float v);   // v > 0.5
extern U16 g_173f531;        // [V 0xa39b79] cleared by sub_0a39b50; role UNRESOLVED

// ===========================================================================
// ndlib/lights/runtime-lights.cpp (TU 1193).  Appended by o55-ndfx-2.  Names are placeholders
// except ApplyForLightIndex and farDistIndex [N assert text in 0xa65c20].
// ===========================================================================

// Runtime light, 0x260 bytes [V: allocated with sub_0c81270(0x260, {0x34}, 16) in 0xa65c20].
// Roles [I].
struct Unk_RuntimeLight
{
    Unk_Vec4f m_pos;          // +0x00 [V 0xa62c71]
    U8        pad_10[0x10];
    Unk_Vec4f m_dir;          // +0x20 [V] w: near distance (0xa62c84)
    Unk_Vec4f m_up;           // +0x30 [V] w: far distance (0xa62c94)
    U8        pad_40[0x18];
    float     m_58;           // +0x58 [V] cone angle (tanf(m_58 * 0.5)) [I]
    float     m_5c;           // +0x5c [V]
    U16       m_flags;        // +0x60 [V] bits 0-3 type (1, 2 [I] point / spot), bits 4-6 shadow
                              //       slot kind (ApplyForLightIndex), bit 10 [V 0xa62d74]
    U8        pad_62[0x12];
    float     m_74;           // +0x74 [V]
    U8        pad_78[4];
    float     m_7c;           // +0x7c [V] distance compared by ApplyForLightIndex
    U8        pad_80[0x60];   // (Unk_Vec4f members: every access is vmovups)
    Unk_Vec4f m_e0;           // +0xe0 [V] copied by sub_0a63190 (vmovups)
    U8        pad_f0[0x170];
};

// Light list: count, 64 vectors, light pointers [V 0xa63190, 0xa65c3a].  At most 0x1fa0 lights
// are added [V 0xa65ce3].
struct Unk_RuntimeLightList
{
    U32                m_count;       // +0x000 [V]
    U8                 pad_004[0x1c];
    Unk_Vec4f          m_vecs[64];    // +0x020 [V] m_e0 of each light (sub_0a63190)
    Unk_RuntimeLight** m_lights;      // +0x420 [V]
};

// Fade ranges: four (start, end) pairs, 0x20 bytes, returned through sret [V 0xa629e0].
struct Unk_LightFadeRange { float m_start; float m_end; };
struct Unk_LightFade      { Unk_LightFadeRange m_r[4]; };

// Culling frustum holder of sub_0a63100: plane count +0x530, planes +0x540 [V].
struct Unk_LightCullFrustum
{
    U8        pad_000[0x530];
    U32       m_numPlanes;    // +0x530 [V]
    U8        pad_534[0xc];
    Unk_Vec4f m_planes[8];    // +0x540 [V] (capacity UNRESOLVED)
};

// Object tested by sub_0a65ea0 (10 render-pass callers): I32 at +0x780 [V].  Type UNRESOLVED.
struct Unk_0a65ea0Obj
{
    U8  pad_000[0x780];
    I32 m_780;                // +0x780 [V] -1: none
};

struct Unk_LocalShadowInfo;   // unk/render.h
U32           ApplyForLightIndex(Unk_RuntimeLightList* pList, const Unk_Vec4f* pDist, U32 kind);   // 0xa65c20 [N]
Unk_LightFade sub_0a629e0(float* pFade0, float* pFade1, const float* pDist, const Unk_LightFade* pA,
                          const Unk_LightFade* pB);
void          sub_0a62c60(const Unk_RuntimeLight* pLight, const Unk_LocalShadowInfo* pInfo,
                          Unk_RenderCamera* pCam);
void          sub_0a63100(Unk_LightCullFrustum* pFrustum, Unk_RenderCamera* pCam, float farDist);
void          sub_0a63190(Unk_RuntimeLightList* pList);
void          sub_0a631d0(const Unk_RuntimeLightList* pList, U32* pIndex, Unk_Vec4f* pDist, U8 kind);
bool          sub_0a65ea0(const Unk_0a65ea0Obj* p);
void          sub_0a66580(Unk_Vec4f* pOut, const Unk_Vec4f* pA, const Unk_Vec4f* pB);

// ===========================================================================
// ndlib/lights/process-light.cpp (TU 1189).  Appended by o55-ndfx-2.
// ===========================================================================

// Static light table record written back by ~ProcessDynLight (stride 0x3c / 0x44 / 0x48 / 0xa8 by
// light type; m_3c only in the 0x48-byte kind) [V 0xa5e7e6..0xa5e862].  Roles [I].
struct Unk_StaticLightRec
{
    Unk_Float3 m_00;   // +0x00 [V]
    Unk_Float3 m_0c;   // +0x0c [V]
    Unk_Float3 m_18;   // +0x18 [V]
    Unk_Float3 m_24;   // +0x24 [V] same value as m_0c
    float      m_30;   // +0x30 [V]
    float      m_34;   // +0x34 [V]
    float      m_38;   // +0x38 [V]
    float      m_3c;   // +0x3c [V] (type 0xd3ff3c40 only)
};
// Static light table of a level: per-type record counts (low 24 bits) and arrays [V 0xa5e743..].
struct Unk_StaticLightTable
{
    U8                  pad_00[0x10];
    U32                 m_count10;   // +0x10 [V] type 0xe7070802
    U32                 m_count14;   // +0x14 [V] type 0xea2e0d72
    U32                 m_count18;   // +0x18 [V] type 0xd3ff3c40
    U32                 m_count1c;   // +0x1c [V] type 0x74068ba2
    U32                 m_count20;   // +0x20 [V] type 0x77ae3d26
    U8                  pad_24[0xc];
    U8*                 m_recs30;    // +0x30 [V] 0x3c-byte records
    U8*                 m_recs38;    // +0x38 [V] 0x44-byte records
    U8*                 m_recs40;    // +0x40 [V] 0x48-byte records
    U8*                 m_recs48;    // +0x48 [V] 0x3c-byte records
    U8*                 m_recs50;    // +0x50 [V] 0xa8-byte records
};
// Background levels (0x38-byte entries, table pointer at +0x670) [V 0xa5e6f9]; also declared with
// other types in level.cpp and nd-bg-anim-object.cpp (file-local).
extern U8 g_179fe00[];

// ProcessDynLight [N: type record "ProcessDynLight", parent "NdGameObject", heap 0x10000,
// static initialiser 0xa60430].  vtable 0x14ec580 (203 slots: NdGameObject's 201 plus +0x648,
// +0x650); sizeof 0x5a0 [V factory 0xa60130].  Members start at NdGameObject's data size 0x3b8.
// Subclass ProcessMeleeCameraLight (game, 0x5e0).  Field roles [I].
class ProcessDynLight : public NdGameObject
{
public:
    ProcessDynLight();                                           // 0xa5e630
    virtual ~ProcessDynLight();                                  // +0x000 D1 0xa5e6d0, +0x008 D0 0xa5e870
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x010 0xa5e950
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);             // +0x060 0xa5cd50 Init [N assert function name] (not reconstructed)
    virtual void vf_70();                                        // +0x070 0xa5cd30 initial state
    virtual void vf_78(Unk_Event* pEvent);                       // +0x078 0xa5fd10
    virtual void vf_128();                                       // +0x128 0xa5fe50 empty
    virtual void vf_1a8(U64 a1);                                 // +0x1a8 0xa5e890
    // --- slots introduced by ProcessDynLight ---
    virtual void vf_648();                                       // +0x648 0xa60210 request state "On"
    virtual void vf_650();                                       // +0x650 0xa60250 request state "Off"

    void sub_0a5e2b0(const void* pScript);                       // 0xa5e2b0 (not reconstructed)
    void sub_0a5e9a0();                                          // 0xa5e9a0 per-frame light update (not reconstructed)

    Unk_ParticleRef       field_3b8;    // +0x3b8 [V] particle spawned by On::Update
    Unk_ProcessHandleRec* field_3c8;    // +0x3c8 [V] sound process spawned by On::Enter
    U32                   field_3d0;    // +0x3d0 [V] its id
    U8                    pad_3d4[0xc];
    Locator               field_3e0;    // +0x3e0 [V] applied by event 0x9bf51f1b
    float                 field_400;    // +0x400 [V] fade 0..1 (On raises, Off lowers)
    U8                    pad_404[0xc];
    U8                    field_410;    // +0x410 [V] events 0xc6daffde (1) / 0xa198cb5c (0)
    U8                    pad_411[0x1f];
    float                 field_430;    // +0x430 [V] fade rate (per second)
    U8                    pad_434[8];
    float                 field_43c;    // +0x43c [V] timer (mode 0xe8b3d8ff)
    StringId32            field_440;    // +0x440 [V] mode; 0xe8b3d8ff: timed on / off
    U8                    pad_444;
    U8                    field_445;    // +0x445 [V] initial state "Off" when set (vf_70)
    U8                    pad_446[6];
    StringId32            field_44c;    // +0x44c [V] light type (selects the static table array)
    I32                   field_450;    // +0x450 [V] index in the static table; -1 none
    U32                   field_454;    // +0x454 [V] background level index (g_179fe00)
    U8                    pad_458[8];
    Unk_Float3            field_460;    // +0x460 [V] written back to the table record
    float                 field_46c;    // +0x46c [V]
    float                 field_470;    // +0x470 [V]
    Unk_Float3            field_474;    // +0x474 [V]
    Unk_Float3            field_480;    // +0x480 [V]
    float                 field_48c;    // +0x48c [V]
    float                 field_490;    // +0x490 [V]
    U8                    field_494;    // +0x494 [V] event 0x6242c309
    U8                    pad_495[3];
    float                 field_498;    // +0x498 [V] on time (mode 0xe8b3d8ff)
    StringId32            field_49c;    // +0x49c [V] sound started by On::Enter
    StringId32            field_4a0;    // +0x4a0 [V] sound started (and kept) by On::Enter
    StringId32            field_4a4;    // +0x4a4 [V] particle effect of On::Update
    StringId32            field_4a8;    // +0x4a8 [V] sound started by Off::Enter
    float                 field_4ac;    // +0x4ac [V] off time (mode 0xe8b3d8ff)
    Locator               field_4b0;    // +0x4b0 [V] parent-space locator of the particle
    Unk_ProcessHandleRec* field_4d0;    // +0x4d0 [V] process of the body set by vf_1a8
    U32                   field_4d8;    // +0x4d8 [V]
    U8                    pad_4dc[4];
    bool                  field_4e0;    // +0x4e0 [V] that handle was valid
    U8                    pad_4e1[0x2f];
    U64                   field_510;    // +0x510 [V] 0
    I32                   field_518;    // +0x518 [V] -1
    U32                   field_51c;    // +0x51c [V] 0
    U64                   field_520;    // +0x520 [V] 0
    U8                    pad_528[0x30];
    void*                 field_558;    // +0x558 [V] relocated by vf_10
    U8                    pad_560[0x28];
    void*                 field_588;    // +0x588 [V] relocated by vf_10
    U8                    pad_590[0x10];

    class On;                // [N state record "On",  g_1757c90, priority 6] vtable 0x14ecbe8, 0x20 bytes
    class Off;               // [N state record "Off", g_1757cb0, priority 6] vtable 0x14ecc30, 0x18 bytes
};

class ProcessDynLight::On : public Unk_ProcessStateObj
{
public:
    virtual ~On() {}                                    // 0xa60260 / 0xa60270
    virtual void OnEvent(Unk_Event* pEvent);             // +0x10 0xa600f0
    virtual void Enter();                                // +0x18 0xa5fe60
    virtual void Exit();                                 // +0x20 0xa5ff50
    virtual void Update();                               // +0x28 0xa5ffb0
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0xa601e0

    bool m_particleStarted;  // +0x18 [V] cleared by Enter, set by the first Update
};

class ProcessDynLight::Off : public Unk_ProcessStateObj
{
public:
    virtual ~Off();                                      // 0xa60290 / 0xa602a0
    virtual void OnEvent(Unk_Event* pEvent);             // +0x10 0xa602c0
    virtual void Enter();                                // +0x18 0xa60300
    virtual void Update();                               // +0x28 0xa60390 (Exit inherited, 0x1bca0)
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0xa60220
};

extern Unk_TypeRecord  g_1757c00;   // type record "ProcessDynLight"
extern Unk_StateRecord g_1757c90;   // ProcessDynLight "On"
extern Unk_StateRecord g_1757cb0;   // ProcessDynLight "Off"

// Deferred kill list: up to 8 process handles, filled by sub_0a5cc70, killed and emptied by
// sub_0a5ccc0 (called by ExecuteProcesses) [V].
extern Unk_ProcessHandle g_1757b70[8];
extern I32               g_1757bf0;   // entries requested (may exceed 8) [V lock xadd]
void sub_0a5cc70(Process* p);
void sub_0a5ccc0();


// ===========================================================================
// ndlib/lights/dynamic-light-game-interface.cpp (TU 1194).  Appended by o55-ndfx-3.
// Names with image evidence: DynamicGameLight, GameDynamicLightMgr, kMaxNumGameDynamicLights,
// kMaxDynamicLightsInBuffer (assert text 0xa690e4, 0xa685d6); AddLight, UpdateGameLights,
// InitMgr (assert function names).  Field roles [I].
// ===========================================================================

#include "unk/memory.h"   // Unk_SpinLock, Unk_SpinLockAcquire / Release
#include "../../shared/corelib/containers/fixedsizeheap.h"   // FixedSizeHeap (TU 1474)

struct DynamicGameLight;

// Intrusive list node embedded in each light at +0x170 [V 0xa67bc4..0xa67bea, 0xa67dd0].
struct Unk_DynLightNode
{
    DynamicGameLight* m_owner;   // +0x00 [V] the light itself
    Unk_DynLightNode* m_next;    // +0x08 [V]
    Unk_DynLightNode* m_prev;    // +0x10 [V]
};
// List head (8 bytes): manager +0x50, and the per-frame list returned by UpdateGameLights
// (allocated with sub_0c81190(8, {0x31}) and cleared, 0xa68206).
struct Unk_DynLightList
{
    Unk_DynLightNode* m_head;    // +0x00 [V]
    Unk_DynLightList() : m_head(NULL) {}
};

// DynamicGameLight [N 'sizeof(DynamicGameLight)'], 0x190 bytes [V: heap element size 0xa69120,
// double-buffer allocation 0xa6758e].  Constructor 0xa68e10 (also inlined into AddLight and
// UpdateGameLights).  Every access to the vectors is vmovups, hence float members.
struct DynamicGameLight
{
    DynamicGameLight();                  // 0xa68e10

    U32               m_00;          // +0x000 [V] 0, or 1 when the light has a cone angle (spot [I])
    U32               m_04;          // +0x004 [V] 1: attached to a joint of m_90 (local locator m_a0)
    I32               m_08;          // +0x008 [V] -1 (AddLight), script id (0xa69a6c)
    I32               m_0c;          // +0x00c [V] -1; compared by the duplicate check
    BoundFrame        m_frame;       // +0x010 [V]
    Unk_Vec4f         m_70[2];       // +0x070 [V] world locator (pos, rot) cached when m_134 is set
    Unk_ProcessHandle m_90;          // +0x090 [V] process of the joint (+0x90 record, +0x98 id)
    Unk_Vec4f         m_a0[2];       // +0x0a0 [V] joint-space locator (pos, rot); identity by default
    I32               m_c0;          // +0x0c0 [V] joint index
    float             m_c4;          // +0x0c4 [V] intensity [I]; the light is skipped when 0
    float             m_c8[3];       // +0x0c8 [V] colour [I]
    float             m_d4;          // +0x0d4 [V]
    float             m_d8[4];       // +0x0d8 [V]
    float             m_e8;          // +0x0e8 [V] skipped when 0
    float             m_ec;          // +0x0ec [V]
    float             m_f0;          // +0x0f0 [V] cone angle in radians [I]
    float             m_f4;          // +0x0f4 [V] inner cone angle in radians [I]
    float             m_f8;          // +0x0f8 [V]
    float             m_fc;          // +0x0fc [V]
    float             m_100;         // +0x100 [V] 1.0 (0xa69bf5)
    float             m_104;         // +0x104 [V] 1.0
    float             m_108;         // +0x108 [V] 0.2
    U8                m_10c;         // +0x10c [V] 0
    U8                m_10d;         // +0x10d [V] 1; 0..3 from a kind argument (0xa69660)
    U8                m_10e;         // +0x10e [V] 0 / 1 / 2 (shadow mode [I], 0xa69aca)
    U8                m_10f;         // +0x10f [V]
    U32               m_110;         // +0x110 [V]
    U32               m_114;         // +0x114 [V]
    U32               m_118[6];      // +0x118 [V] cleared by the constructor
    U8                m_130;         // +0x130 [V] inner cone uses 0.9 instead of g_1a85e50 +0x3dc
    U8                m_131;         // +0x131 [V]
    U8                m_132;         // +0x132 [V] cleared
    U8                m_133;         // +0x133 [V] cleared
    U8                m_134;         // +0x134 [V] m_70 holds the world locator
    U8                pad_135[3];
    U64               m_138;         // +0x138 [V]
    U8                m_140;         // +0x140 [V] timed: removed after m_144 ticks
    U8                pad_141[3];
    I32               m_144;         // +0x144 [V] lifetime in 1/300 s ticks
    I32               m_148;         // +0x148 [V] clock frame when added
    I32               m_14c;         // +0x14c [V] ticks
    U8                m_150;         // +0x150 [V] kept while m_158 >= the UpdateGameLights key
    U8                m_151;         // +0x151 [V] kept while m_158 <= the key, then removed
    U8                m_152;         // +0x152 [V] double-buffer memory (not from the heap)
    U8                pad_153[5];
    U64               m_158;         // +0x158 [V] key passed to AddLight
    I32               m_160;         // +0x160 [V] script id (FindById)
    U32               pad_164;
    const char*       m_168;         // +0x168 [V] "" (0x11655d0) for script lights
    Unk_DynLightNode  m_node;        // +0x170 [V]
    U8                pad_188[8];
};

// GameDynamicLightMgr [N 'GameDynamicLightMgr::kMaxNumGameDynamicLights'], the single instance
// g_1758570 (static initialiser 0xa69ef0).  0x80 bytes [I: lock + 0x20].
class GameDynamicLightMgr
{
public:
    enum { kMaxNumGameDynamicLights = 0x20 };     // [N][V 0xa6911b; 0x20 * 0x190 = 0x3200]
    enum { kMaxDynamicLightsInBuffer = 0x100 };   // [N][V 0xa685bf]

    GameDynamicLightMgr();                                        // 0xa674d0
    DynamicGameLight* AddLight(bool doubleBuffer, U64 key);       // 0xa67510 [N]
    void              sub_0a67dd0(DynamicGameLight* pLight);      // unlink and free, no lock
    bool              sub_0a67e10(const DynamicGameLight* pLight);   // false: duplicate (warning)
    DynamicGameLight* sub_0a67f00(I32 id);                        // find by m_160
    void              sub_0a67f30(I32 id);                        // remove by id
    void              sub_0a68020(DynamicGameLight* pLight);      // remove
    void              sub_0a680e0();                              // remove every light without m_151
    Unk_DynLightList* UpdateGameLights(bool clearAll, U64 key);   // 0xa681d0 [N]

    FixedSizeHeap     m_heap;    // +0x00 [V] kMaxNumGameDynamicLights lights
    Unk_DynLightList  m_list;    // +0x50 [V]
    U8                m_58;      // +0x58 [V] "too many lights" warning printed
    U8                pad_59[7];
    Unk_SpinLock      m_lock;    // +0x60 [V]
};

void              sub_0a67500();                               // empty (role UNRESOLVED)
Locator           sub_0a67c10(DynamicGameLight* pLight);       // world locator of a light
DynamicGameLight* sub_0a68f90(U64 key);                        // double-buffered, m_150
DynamicGameLight* sub_0a68ff0(U64 key);                        // double-buffered, m_151
DynamicGameLight* sub_0a69060(U64 key, I32 id);
void              InitMgr();                                   // 0xa690c0 [N]
void              sub_0a69140();
bool              sub_0a69150(const DynamicGameLight* pLight);
void              sub_0a69240(DynamicGameLight* pLight);
void              sub_0a69300(I32 id);
void              sub_0a693f0();
DynamicGameLight* sub_0a694f0(const I32* pTicks, U64 key);
DynamicGameLight* sub_0a69530(U64 key, const Unk_Vec4f* pPos, const Unk_Vec4f* pColor, U32 kind,
                              const I32* pTicks, const I32* pTicks14c, float intensity, float f8,
                              float fc);
// Light description read by sub_0a696c0 / sub_0a69860 [V].
struct Unk_DynLightDesc
{
    float m_00;      // +0x00 [V] seconds -> m_144 ticks
    float m_04[4];   // +0x04 [V] copied to light +0xc4..+0xd3
    float m_14;      // +0x14 [V] -> m_f8
    float m_18;      // +0x18 [V] -> m_fc
    U32   m_1c;      // +0x1c [V] kind 0..3 -> m_10d
    float m_20;      // +0x20 [V] seconds -> m_14c ticks
};
DynamicGameLight* sub_0a696c0(U64 key, const Unk_Vec4f* pPos, const Unk_DynLightDesc* pDesc);
DynamicGameLight* sub_0a69860(U64 key, const BoundFrame* pFrame, const Unk_DynLightDesc* pDesc);
DynamicGameLight* sub_0a699a0(U64 key, I32 id, const BoundFrame* pFrame, const Unk_Vec4f* pColor,
                              bool castShadows, float intensity, float coneDeg);
DynamicGameLight* sub_0a69af0(U64 key, I32 id, Process* pObj, I32 joint, BoundFrame* pFrameWs,
                              const Unk_Vec4f* pColor, float intensity, float coneDeg,
                              bool castShadows, bool flag);
void              sub_0a69db0(I32 id, const BoundFrame* pFrame, const Unk_Vec4f* pColor,
                              float intensity, float coneDeg);
bool              sub_0a69e80(I32 id, const Unk_Vec4f* pColor, float e8);
Unk_DynLightList* sub_0a69ed0(U64 key, bool clearAll);
extern U8 g_1a85e50[];   // +0x3dc float: inner cone fraction [V 0xa69aa2]; owner UNRESOLVED

// ---- render-42 (lensflare.cpp, TU 1167) ----
// Data object with a vtable (0x14e4460) at .data 0x1520728; lensflare.cpp's debug menu edits the
// ints +0x10 (sun-flare sample type) and +0x14 (sun-flare location) [V 0xa423a8]; also passed to
// sub_0849c30 by the main loop (0x3c31).  Owner UNRESOLVED.
extern U8 g_1520728[];
// TU 1010 (not reconstructed): text of count floats for debug output (lensflare.cpp prints it with
// %s; count 4 for a colour, 0 for a position [V 0xa41304, 0xa3fb79]); abi: rdi, esi, rax returned.
const char* sub_0985790(const float* pValues, int32_t count);
// ---- end render-42 ----

// ---- render-42 (tu_1163.cpp, TU 1163) ----
// 4D-noise wrappers of corelib/math TU 1492 (defined in src/unsorted/tu_1492.cpp, no header there);
// they scale *pos in place by posScale.  Prototypes copied from the definitions.
struct Unk_Vec4;
Unk_Vec4 sub_0c720e0(Unk_Vec4 &pos, const Unk_Vec4 &a, const Unk_Vec4 &b,
                     const Unk_Vec4 &posScale, const Unk_Vec4 &outScale);
Unk_Vec4 sub_0c721f0(Unk_Vec4 &pos, const Unk_Vec4 &a, const Unk_Vec4 &b,
                     const Unk_Vec4 &posScale, const Unk_Vec4 &outScale);
// TU 1163 (src/unsorted/tu_1163.cpp): noise-driven factor / offset, called by fxmgr.cpp
// (sub_0a37710 -> sub_0a37f50; sub_0a37520, sub_0a378e0 -> sub_0a38190).  Layout of the
// parameter block is in tu_1163.cpp.
struct Unk_1163Params;
Unk_Vec4 sub_0a37f50(const Unk_Vec4* pPos, const Unk_1163Params* pParams, float t);
Unk_Vec4 sub_0a38190(const Unk_Vec4* pPos, const Unk_Vec4* pDir, const Unk_1163Params* pParams,
                     float t);
// ---- end render-42 (TU 1163) ----
// ---- render-42 (tu_1166.cpp, TU 1166) ----
// Callees used by the fx debug menu of TU 1166.  Not reconstructed; prototypes from the abi
// register dataflow and the TU 1166 call sites.  Argument roles [I]; return values unused there.
// fxmgr.cpp (TU 1162); pFx is always g_172e520.
void GetMaterials(U8* pFx, I32 a);   // 0xa340c0 [N]; esi = 1 at every call here, abi sees only rdi read
void sub_0a35a10(U8* pFx, U32 charId, bool sub, bool type1, float u0, float v0, float u1, float v1,
                 float value);       // 0xa35a10 (bools: test of r15b / r14b [V 0xa35acc])
void sub_0a35b40(U8* pFx, U32 charId, float value, bool all); // 0xa35b40 (all: every mask) [V 0xa35bc5]
void sub_0a35cc0(U8* pFx, I32 index, float delta);           // 0xa35cc0 (index 0 / 1, +-0.1)
I32  sub_0a35f40(U8* pFx, I32 id);                           // 0xa35f40 returns an id (-1 none)
void sub_0a360b0(U8* pFx, I32 id);                           // 0xa360b0 release id
I32  sub_0a361a0(U8* pFx, I32 id);                           // 0xa361a0 lookup, -1 when absent
void sub_0a36380(U8* pFx);                                   // 0xa36380
void sub_0a36400(U8* pFx, U32 charId, float value);          // 0xa36400
void sub_0a365d0(U8* pFx, U32 charId, float u0, float v0, float u1, float v1, float value); // 0xa365d0
// script-material-param.cpp (TU 1371): prototypes copied from the definitions.
union Unk_ScriptValue;
Unk_ScriptValue sub_0bb9f90(int argc, Unk_ScriptValue* argv, const void* self);
Unk_ScriptValue sub_0bba260(int argc, Unk_ScriptValue* argv, const void* self);
// gamelib/fx/splashers.cpp (TU 857), not reconstructed.
struct Unk_DMenu;
struct Unk_DMenuItem;
void SplasherUpdateDebugObjectMenu(Unk_DMenu* pMenu);        // 0x8452f0 [N]
bool sub_08452d0(Unk_DMenuItem* pItem, I32 msg);             // 0x8452d0 submenu-item callback
// lensflare.cpp (TU 1167): the 'Lens Flare' debug menu.
Unk_DMenu* sub_0a421e0();
// bss byte written by TU 1165 (0xa3bfba) and shown by the TU 1166 menu ('Reset Char Rain
// Particles'); owner probably wetfx.cpp (it sits before g_173f531) [I].
extern bool g_173f530;
// TU 1166 (src/unsorted/tu_1166.cpp)
void sub_0a3c200(Unk_DMenu* pMenu);   // fills the 'Fx' debug menu [I: no caller found]
void sub_0a3d870(U8* pFx);            // 'Animate Material Param' tick (called by sub_0a34ac0)
void sub_0a3d940();                   // reload materials when g_172e520[0] is set
// ---- end render-42 (TU 1166) ----
// ---- render-42 (fxmgr.cpp, TU 1162) ----
// TU 1432 (not reconstructed): called on g_172e520 + 0xf980 by sub_0a34e10 with the caller's
// rdx..r9 and xmm0 passed through and 1 on the stack [abi: six integer args, xmm0].  Roles [I].
void sub_0c1e940(void* pObj, U32 index, const void* a, const void* b, const void* c, const void* d,
                 float f, U8 e);   // e: byte stack argument [V 0xc1e94d]
// ---- end render-42 (TU 1162) ----

// ---- render-57 (fxmgr.cpp, TU 1162) ----
// fxmgr.cpp entry points (pFx is the manager g_172e520 at every known call site).  Signatures
// from the abi register dataflow; roles [I].
void  sub_0a33bb0(U8* pFx);                     // 0xa33bb0 constructor of g_172e520 (static init 0xa37d30)
void  sub_0a33dc0(U8* pFx);                     // 0xa33dc0 destructor (registered with __cxa_atexit)
void  sub_0a33ed0(U8* pFx, const U8* pRef);     // 0xa33ed0 init; pRef = {U32 script id, pointer} (caller 0x404c0)
void  sub_0a345e0(U8* pFx);                     // 0xa345e0 reset all masks (caller 0x6490e0)
void  sub_0a34730(U8* pFx, U32 index, bool value, bool all);   // 0xa34730 mask byte +0x01 [V 0xa347a9 ja, 0xa347b2 test r12b]
void  sub_0a348e0(U8* pFx);                     // 0xa348e0 per-frame update (GameLoopUpdate)
void  sub_0a34ac0(U8* pFx, bool skip);          // 0xa34ac0 (PreRenderFxWork)
void  sub_0a350c0(U8* pFx);                     // 0xa350c0 'FxWork' render pass (RenderFrameJob)
struct Unk_RenderCamera;
void* ComputeLaserVertexStream(U8* pFx, U32* pNumVerts, const Unk_RenderCamera* pCam);   // 0xa368d0 [N]
float sub_0a378e0(U8* pFx, Unk_Float3 pos);    // 0xa378e0 (caller 0x711420)
// wetfx.cpp (TU 1165), not reconstructed: called by fxmgr.cpp 0xa35dd0 on g_172e520 + 0x2830 with
// the caller's arguments passed through [V 0xa35e67..0xa35ee0]: six register and twelve stack
// arguments (dword, qword, dword, qword, qword, dword, qword, then five bytes).  Declared as a
// free function: whether it is a member of Unk_0a39a40 is UNRESOLVED.  Roles [I].
void  UpdateWetness(Unk_0a39a40* pWet, const void* a, U32 b, const void* c, U32 d, const void* e,
                    U32 f, const void* g, U32 h, const void* i, const void* j, U32 k, const void* l,
                    bool m, bool n, bool o, bool p, bool q);   // 0xa3a6e0 [N assert function name]
// tu_1166.cpp: the constructor of the file-local observer class Unk_14ec310 (0xa3d960), called
// by sub_0a33bb0 on g_172e520 + 0x10fe0.  The class (and its file-local Unk_ScriptObserver base,
// also copied in lensflare.cpp and others) is not in a header, so the constructor is reached by its
// symbol.  UNRESOLVED: move Unk_14ec310 to a header and call it as a constructor.
void  sub_0a3d960(void* pThis) __asm__("_ZN11Unk_14ec310C2Ev");
// ---- end render-57 (TU 1162) ----

// ---- render-71 (TU 857 splashers.cpp) ----
// Callees of gamelib/fx/splashers.cpp outside its TU.  Prototypes match the local declarations
// in character.cpp (sub_09c78a0) and nd-script-funcs.cpp (ripples); roles [I].
struct Unk_Vec3f;   // unk/gamelib-script.h
I16  sub_09c78a0(void* pSkel, StringId32 jointId);            // 0x9c78a0 joint index, < 0 when absent
extern U8 g_1a93220[];                                        // ripples
void sub_0c119a0(void* pRipples, const Unk_Vec3f* pPos, int a, int b, float f0, float f1);   // 0xc119a0 add a ripple
// ---- end render-71 ----

// ---- render-85 (wetfx.cpp UpdateWetness, TU 1165) ----
// Records passed to UpdateWetness (0xa3a6e0) by its six game callers through fxmgr.cpp
// sub_0a35dd0 (not reconstructed).  Offsets and strides [V 0xa3a6e0]; names and roles [I] unless
// marked.  The declaration of UpdateWetness above keeps its const void* parameters; the definition
// casts them (argument letters of that declaration in brackets).
// Test point, 0x60 bytes [c, count b; parameter name 'testPoints' N assert text 0xa3a7f6].
struct Unk_WetTestPoint
{
    U32      m_attachId;     // +0x00 [V] attach point id (sub_0a058f0)
    U32      m_charId;       // +0x04 [V] mask index for sub_0a35a10
    float    m_pos[3];       // +0x08 [V] attach point position (written)
    float    m_surface[3];   // +0x14 [V] water surface from the detector (written)
    float    m_world[3];     // +0x20 [V] m_pos + local y * m_offY + local z * m_offZ (written)
    U32      pad_2c;
    Unk_Vec4 m_rot;          // +0x30 [V] attach point rotation (written)
    bool     m_inWater;      // +0x40 [V] written from the water detector
    bool     m_useDetector;  // +0x41 [V] gets a water detector
    bool     m_applyOffset;  // +0x42 [V]
    U8       pad_43[5];
    float    m_offY;         // +0x48 [V]
    float    m_offZ;         // +0x4c [V]
    I32      m_detector;     // +0x50 [V] water detector index of the last update
    U8       pad_54[0xc];
};
// Segment between two test points, 0x58 bytes [e, count d].
struct Unk_WetSegment
{
    U32   m_i0;              // +0x00 [V] test point
    U32   m_i1;              // +0x04 [V] test point (== m_i0: the point itself)
    float m_t;               // +0x08 [V] lerp factor
    U32   pad_0c;
    float m_pos[3];          // +0x10 [V] lerp of the two m_world (written)
    float m_time;            // +0x1c [V] read and written on the first record only: clock time of
                             //       the last read-back wet rectangle
    U32   pad_20;
    U32   m_numRects;        // +0x24 [V]
    float m_rects[3][4];     // +0x28 [V] rectangles for a cast hit of kind 0x29 (3: the room to 0x58) [I]
};
// Rectangle between two test points, 0x1c bytes [g, count f].
struct Unk_WetRectLink
{
    U32   m_i0;              // +0x00 [V]
    U32   m_i1;              // +0x04 [V]
    float m_rect[4];         // +0x08 [V] x0, y0, x1, y1 of sub_0a35a10
    U32   m_mode;            // +0x18 [V] 0..5: which edges follow the wet fraction
};
// Particle effect at a test point or between two, 0x30 bytes [i, count h].
struct Unk_WetEmitter
{
    U32             m_i0;      // +0x00 [V]
    U32             m_i1;      // +0x04 [V]
    U8              pad_08[0xc];
    float           m_cosMin;  // +0x14 [V] the direction's y must be above this
    float           m_cosMax;  // +0x18 [V] and at most this
    StringId32      m_effect;  // +0x1c [V] sub_08cffe0
    Unk_ParticleRef m_ref;     // +0x20 [V]
};
// [j]: +0x00 receives field_d028, +0x04 the first cast probe of the segments [V].
struct Unk_WetCounters
{
    U32 m_00;
    U32 m_firstProbe;
};
// fxmgr.cpp (TU 1162) functions called by UpdateWetness, same prototypes as the definitions there.
bool sub_0a37bb0(U8* pFx);                       // 0xa37bb0 snow from ground
bool sub_0a37c00(U8* pFx);                       // 0xa37c00 snow from sky
bool sub_0a37c50(U8* pFx);                       // 0xa37c50 snow from water
void sub_0a35820(U8* pFx, U32 index, bool b);    // 0xa35820 mask sub_0a38df0(b)
// ---- end render-85 ----

// ---- render-91: runtime-lights.cpp (TU 1193), registration of lights ----
// Roles [I] unless marked [N]; every vector access is vmovups, hence Unk_Vec4f.
// Full view of the 0x260-byte runtime light (Unk_RuntimeLight above declares the fields its first
// users touch; same object, to be merged by the owner).
struct Unk_RuntimeLightFull
{
    Unk_Vec4f m_00;           // +0x000 [V] position, w: radius
    Unk_Vec4f m_10;           // +0x010 [V] colour * intensity * fade, w: light +0xf8
    Unk_Vec4f m_20;           // +0x020 [V] direction, w: near distance
    Unk_Vec4f m_30;           // +0x030 [V] up, w: far distance
    float     m_40[4];        // +0x040 [V] 1 / radius, 0, (2 * kind + 1) / 8, shadow fade
    float     m_50;           // +0x050 [V] copied dword (light +0xfc)
    float     m_54;           // +0x054 [V] copied dword (light +0xec)
    float     m_58;           // +0x058 [V] cone angle, or box-light width
    float     m_5c;           // +0x05c [V] aspect ratio
    U16       m_flags;        // +0x060 [V] bits 0-3 type, 4-6 shadow slot kind, 7-9 kind, 10
    U8        pad_062[2];
    U8        m_64;           // +0x064 [V] 0xff
    U8        pad_065[3];
    U32       m_68;           // +0x068 [V]
    U32       m_6c;           // +0x06c [V] flag bits
    float     m_70;           // +0x070 [V]
    float     m_74;           // +0x074 [V]
    float     m_78;           // +0x078 [V]
    float     m_7c;           // +0x07c [V] distance
    float     m_80;           // +0x080 [V] 1 / (end - start) of fade range 1
    float     m_84;           // +0x084 [V] -start * m_80
    U32       m_88;           // +0x088 [V]
    U32       m_8c;           // +0x08c [V]
    U32       m_90;           // +0x090 [V]
    Unk_LightFadeRange m_94[2];   // +0x094 [V] fade ranges 2 and 3 of sub_0a629e0
    U32       m_a4;           // +0x0a4 [V]
    U32       m_a8;           // +0x0a8 [V]
    U32       m_ac;           // +0x0ac [V]
    U8        pad_0b0[0x18];
    U64       m_c8;           // +0x0c8 [V] copied qword (light +0x120)
    U64       m_d0;           // +0x0d0 [V] copied qword, or 0
    U8        pad_0d8[8];
    Unk_Vec4f m_e0;           // +0x0e0 [V] culling sphere
    Unk_Vec4f m_f0;           // +0x0f0 [V] position, w: -1 / radius^2
    Unk_Vec4f m_100;          // +0x100 [V] (0, 1, 0, 0)
    Unk_Vec4f m_110;          // +0x110 [V] position - camera position, w: -1 / radius^2
    Unk_Vec4f m_120[4];       // +0x120 [V 0xa63093] volume matrix rows
    Unk_Vec4f m_160[4];       // +0x160 [V 0xa630d3] the same matrix transposed
    U8        pad_1a0[0x90];
    Unk_Vec4f m_230;          // +0x230 [V]
    U8        pad_240[8];
    void*     m_248;          // +0x248 [V] Unk_PostGeoItem of the light volume
    void*     m_250;          // +0x250 [V]
    U8        pad_258[8];
};
// Description of a point light (type 0), 0xa0 bytes [V: built by sub_0a63240 0xa634ba and 0xc1f080].
struct Unk_PointLightDesc
{
    Unk_Vec4f     m_00;       // +0x00 [V] position
    Unk_Vec4f     m_10;       // +0x10 [V] colour
    Unk_Vec4f     m_20;       // +0x20 [V] -> light +0x230
    float         m_30;       // +0x30 [V] radius
    float         m_34;       // +0x34 [V] intensity
    float         m_38;       // +0x38 [V] -> light +0x54
    U32           m_3c;       // +0x3c [V] bits 0-7 kind, 8-15 shadow mode, 20-23 flags
    U32           m_40;       // +0x40 [V] -> light +0x68; -1 by default
    float         m_44;       // +0x44 [V] near distance; 0.15 when not positive
    float         m_48;       // +0x48 [V] far distance; the radius when not positive
    float         m_4c;       // +0x4c [V] -> light +0x1c
    float         m_50;       // +0x50 [V] -> light +0x50
    Unk_LightFade m_54;       // +0x54 [V] fade ranges; (0, 0) takes the view's
    U8            pad_74[4];
    U64           m_78;       // +0x78 [V] -> light +0xc8
    U32           m_80;       // +0x80 [V] -> light +0xa8
    U32           m_84;       // +0x84 [V] -> light +0xac
    U32           m_88;       // +0x88 [V] -> light +0xa4
    float         m_8c;       // +0x8c [V] -> light +0x70 (then overwritten with 0)
    float         m_90;       // +0x90 [V] written by sub_0a63240
    U32           m_94;       // +0x94 [V] -> light +0x88
    U32           m_98[2];    // +0x98 [V] -> light +0x8c, +0x90 (read as one qword)
};
// Description of a cone light (DynamicGameLight type 1: sub_0a63ff0) or type 2 (sub_0a64e10),
// 0xc0 bytes [V: built by sub_0a63240 0xa635ee, 0xa63731].  The flag bits differ between the two.
struct Unk_ConeLightDesc
{
    Unk_Vec4f     m_00;       // +0x00 [V] position
    Unk_Vec4f     m_10;       // +0x10 [V] colour
    Unk_Vec4f     m_20;       // +0x20 [V] direction
    Unk_Vec4f     m_30;       // +0x30 [V] zero (type 1), (0, 1, 0, 0) (type 2)
    float         m_40;       // +0x40 [V] radius
    float         m_44;       // +0x44 [V] intensity
    float         m_48;       // +0x48 [V] light +0xec
    float         m_4c;       // +0x4c [V] cone angle
    float         m_50;       // +0x50 [V] inner cone angle (type 1), the cone angle again (type 2)
    U32           m_54;       // +0x54 [V] flags
    U32           m_58;       // +0x58 [V] -1
    float         m_5c;       // +0x5c [V] near distance: 0 (type 1), 0.1 (type 2)
    float         m_60;       // +0x60 [V] far distance: 0 (type 1), the radius (type 2)
    float         m_64;       // +0x64 [V] light +0xf8
    float         m_68;       // +0x68 [V] light +0xfc
    Unk_LightFade m_6c;       // +0x6c [V] fade ranges (zero)
    U8            pad_8c[4];
    U64           m_90;       // +0x90 [V] light +0x128
    U64           m_98;       // +0x98 [V] light +0x120
    float         m_a0;       // +0xa0 [V] light +0x100
    float         m_a4;       // +0xa4 [V] light +0x104
    float         m_a8;       // +0xa8 [V] light +0x108
    U32           m_ac[3];    // +0xac [V] zero
    float         m_b8;       // +0xb8 [V] written by sub_0c1efe0
    float         m_bc;       // +0xbc [V] written by sub_0c1efe0
};
// Description of a light of runtime type 4, as built by 0xc1f220.  Size at least 0xc8 [V 0xa663fc].
struct Unk_BoxLightDesc
{
    Unk_Vec4f     m_00;       // +0x00 [V] position
    Unk_Vec4f     m_10;       // +0x10 [V] colour
    Unk_Vec4f     m_20;       // +0x20 [V] -> light +0x230
    Unk_Vec4f     m_30;       // +0x30 [V] direction
    Unk_Vec4f     m_40;       // +0x40 [V] up
    float         m_50;       // +0x50 [V] radius
    float         m_54;       // +0x54 [V] intensity
    float         m_58;       // +0x58 [V] -> light +0x54
    float         m_5c;       // +0x5c [V] light +0x58 = 100 * this
    float         m_60;       // +0x60 [V] light +0x5c = this / m_5c
    float         m_64;       // +0x64 [V] near distance; 0.15 when not positive
    float         m_68;       // +0x68 [V] far distance; the radius when not positive
    U32           m_6c;       // +0x6c [V] bits 0-7 kind, 8-15 shadow mode, 16-18 flags
    U32           m_70;       // +0x70 [V] -> light +0x68
    float         m_74;       // +0x74 [V] -> light +0x1c
    float         m_78;       // +0x78 [V] -> light +0x50
    U32           m_7c;       // +0x7c [V] -> light +0x88
    U32           m_80[2];    // +0x80 [V] -> light +0x8c, +0x90 (read as one qword)
    U32           m_88;       // +0x88 [V] -> light +0xa4
    U32           m_8c;       // +0x8c [V] -> light +0xa8
    U32           m_90;       // +0x90 [V] -> light +0xac
    Unk_LightFade m_94;       // +0x94 [V] fade ranges
    U8            pad_b4[0xc];
    U64           m_c0;       // +0xc0 [V] -> light +0xc8
};
struct Unk_RenderViewCtx;   // unk/render.h
void sub_0a62e10(Unk_RuntimeLight* pLight);    // 0xa62e10 fills light +0x120..+0x19f
// The last argument is passed by every caller; 0xa638b0 and 0xa65f10 never read it [V].
void sub_0a638b0(Unk_RuntimeLightList* pList, const Unk_RenderViewCtx* pView, const Unk_PointLightDesc* pDesc, U8 flag);
void sub_0a63ff0(Unk_RuntimeLightList* pList, const Unk_RenderViewCtx* pView, const Unk_ConeLightDesc* pDesc, U8 flag);
void sub_0a64e10(Unk_RuntimeLightList* pList, const Unk_RenderViewCtx* pView, const Unk_ConeLightDesc* pDesc, U8 flag);
void sub_0a65f10(Unk_RuntimeLightList* pList, const Unk_RenderViewCtx* pView, const Unk_BoxLightDesc* pDesc, U8 flag);
// corelib math TU 1494 (src/unsorted/tu_1494.cpp): sphere against a plane set: 0 outside, 1 inside, -1 across.
struct Unk_PlaneSet;           // count +0x00, planes +0x10: the shape of Unk_LightCullFrustum +0x530
int  sub_0c72e30(const Unk_PlaneSet *self, const Unk_Vec4 &sphere);
// TU 1434 (not reconstructed): phase in [0, 1) of *pTick for two rates (300 / rate ticks; 0 gives 0).
void sub_0c1efe0(const I32* pTick, float* pOut0, float* pOut1, float rate0, float rate1);
// ---- end render-91 ----

// ---- render-90: process-light.cpp (TU 1189) ----
// Entry of the static light part of g_179fe00: 0x20 entries of 0x38 bytes from +0x668
// [V 0xa5db90 search, 0xa5f643].  The five arrays hold one float per record of the table's
// record arrays; sub_0a5e9a0 writes the light's scale there.  Roles [I].
struct Unk_StaticLightEntry
{
    void*                 m_pBg;     // +0x00 [V] compared with Level +0x1b0
    Unk_StaticLightTable* m_pTable;  // +0x08 [V]
    float*                m_10;      // +0x10 [V] type 0xe7070802
    float*                m_18;      // +0x18 [V] type 0xea2e0d72
    float*                m_20;      // +0x20 [V] type 0xd3ff3c40
    float*                m_28;      // +0x28 [V] type 0x74068ba2
    float*                m_30;      // +0x30 [V] type 0x77ae3d26
};
static_assert(sizeof(Unk_StaticLightEntry) == 0x38, "Unk_StaticLightEntry size");

// TU 1192 (no path; one of its functions is 'LightFuncManagerEvaluateLightFuncs' [N]): animates
// light values with script functions.  A request holds the values, one function record per channel
// and the address that receives the result.  Offsets [V 0xa5ec97..0xa5eefe, 0xa62370]; roles [I].
struct Unk_LightFuncResult       // 0x50 bytes, allocated by ProcessDynLight::Init [V 0xa5dddd]
{
    Unk_Vec4 m_pos;        // +0x00 [V] position
    float    m_10;         // +0x10 [V]
    float    m_14;         // +0x14 [V]
    U8       pad_18[8];
    Unk_Vec4 m_color;      // +0x20 [V] colour, w: intensity
    float    m_30;         // +0x30 [V] scale
    float    m_34;         // +0x34 [V]
    float    m_38;         // +0x38 [V] cone angle in degrees
    U8       pad_3c[0x14];
};
struct Unk_LightFuncRec          // 0x18 bytes
{
    U32   m_type;          // +0x00 [V]
    U32   m_04;            // +0x04 [V]
    float m_data[4];       // +0x08 [V]
};
struct Unk_LightFuncRequest      // 0x180 bytes [V stride 0xa62052]
{
    Unk_Vec4             m_pos;        // +0x00 [V]
    float                m_10;         // +0x10 [V]
    float                m_14;         // +0x14 [V]
    float                m_18;         // +0x18 [V] time offset
    float                m_1c;         // +0x1c [V] seconds since the light was created
    Unk_Vec4             m_color;      // +0x20 [V]
    float                m_30;         // +0x30 [V]
    float                m_34;         // +0x34 [V]
    float                m_38;         // +0x38 [V]
    float                m_params[4];  // +0x3c [V]
    U8                   pad_4c[4];
    Unk_LightFuncResult* m_pResult;    // +0x50 [V]
    Unk_LightFuncRec     m_funcs[12];  // +0x58 [V]
    U8                   pad_178[8];
};
static_assert(sizeof(Unk_LightFuncRequest) == 0x180, "Unk_LightFuncRequest size");
struct Unk_LightFuncMgr;         // layout belongs to TU 1192
extern U8 g_1757da0[];           // the manager object [V 0xa5ec7d]
Unk_LightFuncRequest* sub_0a62010(Unk_LightFuncMgr* pMgr);   // 0xa62010 next request, cleared; NULL when 0x100 are in use
// ---- end render-90 ----

// ---- render-92: runtime-lights.cpp (TU 1193), lights of types 1, 2 and 3 ----
struct Unk_PlaneSet;         // plane count, then planes from +0x10 (tu_1494.cpp)
int  sub_0c72e30(const Unk_PlaneSet* self, const Unk_Vec4& sphere);   // TU 1494: 0 outside, 1 inside, -1 crossing
void sub_0b9aaa0(uint8_t* pShadow, float* pNear, float* pFar, const Unk_RenderViewCtx* pView);   // TU 1345; pShadow = &g_1a7b050
// Type 3 light from three corners of a parallelogram (caller 0xa6a190, TU 1195).  The third
// argument is passed by the caller and never read [V].
void sub_0a666a0(Unk_RuntimeLightList* pList, const Unk_RenderViewCtx* pView, U32 unread,
                 const Unk_Vec4f* pCorners, const Unk_Vec4f* pVec, bool useDistance, float depth,
                 float intensity, float fadeInStart, float fadeInEnd, float fadeOutEnd, float fadeOutStart);
// ---- end render-92 ----

// ---- render-93: ndlib/lights TU 1190 (src/unsorted/tu_1190.cpp) and TU 1192 (tu_1192.cpp) ----
// Background light table as TU 1190 uses it: five record arrays with 24-bit counts, and the links
// of the two table lists.  Same object as Unk_BgLightTable / Unk_LightTreeData (unk/render.h) and
// Unk_StaticLightTable (above), to be merged by their owners.  [V 0xa60990, 0xa60830, 0xa60c20]
struct Unk_LightTableFull
{
    U8  pad_00[0x10];
    U32 m_10 : 24;                // +0x10 records at m_30 (0x3c bytes each)
    U32 m_10hi : 8;
    U32 m_14 : 24;                // +0x14 records at m_38 (0x44 bytes)
    U32 m_14hi : 8;
    U32 m_18 : 24;                // +0x18 records at m_40 (0x48 bytes)
    U32 m_18hi : 8;
    U32 m_1c : 24;                // +0x1c records at m_48 (0x3c bytes)
    U32 m_1chi : 8;
    U32 m_20 : 24;                // +0x20 records at m_50 (0xa8 bytes)
    U32 m_20hi : 8;
    U8  pad_24[0xc];
    U8* m_30;                     // +0x30 every record has a flag word at +0x30
    U8* m_38;                     // +0x38
    U8* m_40;                     // +0x40
    U8* m_48;                     // +0x48
    U8* m_50;                     // +0x50
    U8  pad_58[0x30];
    Unk_LightTableFull* m_next;   // +0x88 [V 0xa60845]
    Unk_LightTableFull* m_prev;   // +0x90 [V 0xa60851]
};
// Light set of the background manager (+0x650) and of MenuTreasureScene (+0x340): 0xe18 bytes
// [V 0xa60780].  Unk_LightTreeSlot (unk/render.h) is an overlay of the same slots that starts 0x18
// bytes earlier, at the set itself; Unk_StaticLightEntry (above) is the same slot.  Roles [I].
struct Unk_LightSetSlot           // 0x38 bytes [V stride]
{
    Unk_Background*     m_bg;     // +0x00
    Unk_LightTableFull* m_table;  // +0x08 NULL: slot free
    float*              m_10[5];  // +0x10 one float per record of each kind, 1.0 (sub_0a60990)
};
struct Unk_LightSet
{
    Unk_LightTableFull* m_heads[2];     // +0x000 list heads (second one: kind 1)
    U8                  pad_10[8];      // not cleared by sub_0a60780 / sub_0a607a0 [V]
    Unk_LightSetSlot    m_slots[2][32]; // +0x018 (second half: kind != 0)
};
const U8* sub_0a607c0(const Unk_LightSet* pSet);          // +0x48 records of the first used slot, or NULL
float*    sub_0a607f0(I32 count, float* pBuffer);         // pBuffer, or count new floats
void      sub_0a60990(Unk_LightTableFull* pTable, float** ppOut, float* pBuffer, const Unk_AllocContext* pCtx);

// Light functions, TU 1192 ('LightFuncManagerEvaluateLightFuncs' [N job name]).  The request, result
// and function records and g_1757da0 are declared in the render-90 section above.
// Unk_LightFuncRec::m_data is read by 0xa62670 as eight half floats [V 0xa6267c]; m_04 is a flag
// word: bits 0, 1 for the functions, 2, 3 time, 16..31 parameter overrides.
struct Unk_LightFuncMgr           // g_1757da0, 0x20 bytes [V 0xa61f80]
{
    volatile I32          m_count;     // +0x00 (at most 0x100) [V 0xa62037]
    U8                    pad_04[0xc];
    Unk_LightFuncRequest* m_requests;  // +0x10 0x18000 bytes
    struct Unk_JobHandle* m_handle;    // +0x18
};
typedef float (*Unk_LightFunc)(const float* pParams, U32 flags, float t, float base);
extern Unk_LightFunc g_1525c10[8];
void  sub_0a61f80(Unk_LightFuncMgr* pMgr);
void  sub_0a61f90(Unk_LightFuncMgr* pMgr);    // wait for the job
void  sub_0a61fc0(Unk_LightFuncMgr* pMgr);    // PreProcessUpdate: wait, new request array
void  LightFuncManagerEvaluateLightFuncs(uint64_t arg);   // 0xa62370 [N]
void  sub_0a625e0(Unk_LightFuncMgr* pMgr);    // PostRenderCameraFinalized: start the job
float sub_0a62670(const Unk_LightFuncRec* pFunc, const Unk_LightFuncRequest* pReq, float t, float base);
// TU 1493 (tu_1493.cpp; same prototype as the definition): fBm of 2D gradient noise.
struct Unk_GradientNoise2D;
extern Unk_GradientNoise2D g_1aa4950;
float sub_0c72a80(const Unk_GradientNoise2D* self, float x, float y, float persistence, unsigned int octaves);
// ---- end render-93 ----

// The water and rain managers have a second set of views in unk/ndlib-water.h (Unk_RainMgr, Unk_RainUnit,
// Unk_RainDrawable, Unk_WaterMgr, Unk_WaterMgrView, Unk_WaterBody), which owns the prototypes of TUs 1416-1426.
// The Unk_Fx... types below are layouts of the same objects with the further fields that the functions
// listed here read; a file may include both headers.  Open: merging the two sets into one.
// ---- render-98 (TU 1418, src/unsorted/tu_1418.cpp: set-up and draw of the two rain units) ----
// Field roles marked [N] are the labels of the debug print in sub_0c15430; the others are [I] or
// open.  Offsets [V] at 0xc15430 / 0xc15fe0 / 0xc16590 unless another address is given.
struct Unk_RainParams             // unit +0x100 (= rain job object +0x80, SetupRain passes unit +0x80)
{
    uint32_t  m_000;              // +0x000 unit id [V SetupRain 0xc14316]
    uint32_t  m_004;              // +0x004 0 [V 0xc1431e]
    uint32_t  m_008;              // +0x008 'Type' [N]
    float     m_00c;              // +0x00c 'Time' [N]
    float     m_010;              // +0x010 'Time prev' [N]
    float     m_014;              // +0x014 'Delta time' [N]
    float     m_018;              // +0x018 'Turbulence' [N]
    float     m_01c;              // +0x01c 'Width' [N]
    float     m_020;              // +0x020 'Height' [N]
    uint32_t  m_024;              // +0x024 'Num cells' [N], never 0
    float     m_028;              // +0x028 'Min dist' [N]
    float     m_02c;              // +0x02c 'numTextureSlots' [N] (converted from an integer)
    float     m_030;              // +0x030 'Spacing' [N]
    float     m_034;              // +0x034 'Cell size' [N]
    float     m_038;              // +0x038 'Scale' [N]
    float     m_03c[3];           // +0x03c 'Dir' [N]: view state +0x15e0, or direction * speed
    float     m_048[3];           // +0x048 view state +0x15f0, or 0
    float     m_054;              // +0x054 'Speed' [N]
    float     m_058;              // +0x058 'directionPeriod' [N]
    float     m_05c;              // +0x05c 'directionScale' [N]
    uint32_t  m_060;              // +0x060 'motionBlurActive' [N]
    float     m_064;              // +0x064 'motionBlurCell' [N]
    float     m_068;              // +0x068 'motionBlurDistance' [N]
    float     m_06c;              // +0x06c 'motionBlurCurve' [N]
    uint32_t  m_070;              // +0x070 raw copy, type open
    uint32_t  m_074;              // +0x074 raw copy, type open
    uint8_t   pad_078[0x10];
    float     m_088;              // +0x088 'inCurveScale' [N]
    float     m_08c;              // +0x08c time * (turbulence + epsilon)
    float     m_090;              // +0x090 (time - delta time) * (turbulence + epsilon)
    float     m_094;              // +0x094 spacing * cell size
    uint8_t   pad_098[8];
    Unk_Vec4f m_0a0[4];           // +0x0a0 'mtx vw' [N]: camera +0x00
    Unk_Vec4f m_0e0[4];           // +0x0e0 camera +0xc0, transposed
    Unk_Vec4f m_120[4];           // +0x120 camera +0x40 of the previous set-up
    Unk_Vec4f m_160[4];           // +0x160 'mtx wv' [N]: camera +0x40
    void*     m_1a0[2];           // +0x1a0 unit +0x11f0 (16 bytes) [V SetupRain 0xc1433b]
    uint32_t  m_1b0;              // +0x1b0 unit +0x1200 [V 0xc1434d]
    uint32_t  m_1b4;              // +0x1b4 unit +0x1204 [V 0xc14359]
    uint8_t   pad_1b8[0x10];
    float     m_1c8;              // +0x1c8 'motionBlurIn' [N]
    float     m_1cc;              // +0x1cc 'motionBlurOut' [N]
    uint32_t  m_1d0;              // +0x1d0 raw copy, type open
    uint8_t   pad_1d4[0xc];
    uint32_t  m_1e0;              // +0x1e0 number of vectors at +0x1f0
    uint8_t   pad_1e4[0xc];
    Unk_Vec4f m_1f0[36];          // +0x1f0 (capacity from the gap to +0x430 [I]; no bound check)
    float     m_430[3];           // +0x430 'Pos' [N]
    float     m_43c[3];           // +0x43c 'PPos' [N]: position of the previous set-up
    float     m_448[3];           // +0x448 'Dir' (second one) [N]
    float     m_454[3];           // +0x454 view state +0x118
    uint8_t   pad_460[0xc];
    uint32_t  m_46c;              // +0x46c 'Num quads' [N], never 0
    Unk_Vec4f m_470[99];          // +0x470 one 0x630-byte record of the symbol 0x8d757763
};
static_assert(sizeof(Unk_RainParams) == 0xaa0, "Unk_RainParams");

// Rain settings of unit 0, at +0xe60 of the settings block *(sub_09b1f00() +0xe0) [V 0xc142a1].
struct Unk_RainSettings0
{
    int32_t  m_00;                // +0x00 unit enabled [V 0xc13f04]
    uint8_t  pad_04[0xc];
    uint32_t m_10;                // +0x10 'Type' [N]
    uint32_t m_14;                // +0x14 material index, sub_0c153e0 [V 0xc14294]
    int32_t  m_18;                // +0x18 record index in the symbol 0x8d757763
    uint8_t  pad_1c[0xc];
    uint32_t m_28;                // +0x28 'Num cells' [N]
    uint8_t  pad_2c[8];
    uint32_t m_34;                // +0x34 'Num quads' [N]
    uint8_t  pad_38[8];
    float    m_40;                // +0x40 'Min dist' [N]
    float    m_44;                // +0x44 'Width' [N]
    float    m_48;                // +0x48 'Height' [N]
    float    m_4c;                // +0x4c 'Cell size' [N]
    float    m_50;                // +0x50 'Spacing' [N]
    uint8_t  pad_54[0xc];
    float    m_60;                // +0x60 'Speed' [N]
    float    m_64;                // +0x64 'directionPeriod' [N]
    float    m_68;                // +0x68 'directionScale' [N]
    float    m_6c;                // +0x6c 'inCurveScale' [N]
    float    m_70;                // +0x70 'Turbulence' [N]
    float    m_74;                // +0x74 'Scale' [N]
    int32_t  m_78;                // +0x78 'numTextureSlots' [N]
    uint32_t m_7c;                // +0x7c -> params +0x1d0
    uint32_t m_80;                // +0x80 'motionBlurActive' [N]
    uint8_t  pad_84[8];
    float    m_8c;                // +0x8c 'motionBlurDistance' [N]
    float    m_90;                // +0x90 'motionBlurCell' [N]
    float    m_94;                // +0x94 'motionBlurCurve' [N]
    float    m_98;                // +0x98 'motionBlurIn' [N]
    float    m_9c;                // +0x9c 'motionBlurOut' [N]
    uint32_t m_a0;                // +0xa0 -> params +0x70
    uint8_t  pad_a4[8];
    uint32_t m_ac;                // +0xac -> params +0x74
};
// Rain settings of unit 1, at +0xf20 of the same block [V 0xc142db].  Roles from the Unk_RainParams
// fields they are copied to [I].
struct Unk_RainSettings1
{
    int32_t  m_00;                // +0x00 unit enabled [V 0xc13f35]
    uint8_t  pad_04[8];
    uint32_t m_0c;                // +0x0c type
    uint32_t m_10;                // +0x10 material index, sub_0c153e0 [V 0xc142ce]
    int32_t  m_14;                // +0x14 record index in the symbol 0x8d757763
    uint32_t m_18;                // +0x18 cells
    uint32_t m_1c;                // +0x1c quads
    float    m_20;                // +0x20 minimum distance
    float    m_24;                // +0x24 width
    float    m_28;                // +0x28 height
    float    m_2c;                // +0x2c cell size
    float    m_30;                // +0x30 spacing
    float    m_34[3];             // +0x34 direction (normalised by the reader)
    float    m_40;                // +0x40 speed
    float    m_44;                // +0x44 direction period
    float    m_48;                // +0x48 direction scale
    float    m_4c;                // +0x4c in-curve scale
    float    m_50;                // +0x50 turbulence
    float    m_54;                // +0x54 scale
    int32_t  m_58;                // +0x58 texture slots
    uint32_t m_5c;                // +0x5c -> params +0x1d0
    uint32_t m_60;                // +0x60 motion blur active
    float    m_64;                // +0x64 motion blur distance
    float    m_68;                // +0x68 motion blur cell
    float    m_6c;                // +0x6c motion blur curve
    float    m_70;                // +0x70 motion blur in
    float    m_74;                // +0x74 motion blur out
    uint32_t m_78;                // +0x78 -> params +0x70
    uint32_t m_7c;                // +0x7c -> params +0x74
};
// Per-view rain state, manager +0x2690, stride 0x1660 [V 0xc13faa]; filled by sub_0c0ef80 (pOut).
struct Unk_RainViewState
{
    uint8_t   pad_0000[0x100];
    float     m_0100[3];          // +0x0100 camera position [V 0xc13ff8]
    float     m_010c[3];          // +0x010c -camera +0x220 [V 0xc1401b]
    float     m_0118[3];          // +0x0118 -camera +0x200 [V 0xc1403d]
    uint8_t   pad_0124[0x4c];
    bool      m_0170;             // +0x0170 the previous-frame fields below are valid
    uint8_t   pad_0171[3];
    float     m_0174[3];          // +0x0174 previous position
    float     m_0180;             // +0x0180 previous time
    uint8_t   pad_0184[0xc];
    Unk_Vec4f m_0190[4];          // +0x0190 previous camera +0x40
    uint8_t   pad_01d0[0x1390];
    const Unk_RenderViewCtx* m_1560;   // +0x1560 [V 0xc13fc8]
    uint8_t   pad_1568[0x68];
    uint8_t   m_15d0;             // +0x15d0..+0x15d2 cleared by the manager's constructor [V 0xc13512]
    uint8_t   m_15d1[2];          //         (render-97; roles UNRESOLVED)
    uint8_t   pad_15d3[0xd];
    Unk_Vec4f m_15e0;             // +0x15e0 rain velocity (TU 1412)
    Unk_Vec4f m_15f0;             // +0x15f0 its change over one step (TU 1412)
    uint8_t   pad_1600[0x28];     // +0x1600, +0x1610: see sub_0c0ef80
    uint8_t   m_1628;             // +0x1628 cleared by the constructor [V 0xc1350b] (render-97)
    uint8_t   pad_1629[7];
    uint64_t  m_1630[4];          // +0x1630 likewise [V 0xc13524], type open
    uint32_t  m_1650;             // +0x1650 likewise [V 0xc1352c]
    uint8_t   pad_1654[0xc];
};
static_assert(sizeof(Unk_RainViewState) == 0x1660, "Unk_RainViewState");

// One rain unit: the manager g_1a94480 starts with two of them [V stride 0x1280, 0xc165f0].  Only
// the fields TU 1418 and SetupRain use; +0x80 is the job object of TUs 1424-1426.
struct Unk_FxRainUnit
{
    uint32_t       m_0000;        // +0x0000 'm_id' [N SetupRain assert]: selects the settings
    uint32_t       m_0004;        // +0x0004 name id given by 0xc13750 [V 0xc13b14] (render-97)
    uint8_t        pad_0008[4];
    uint8_t        m_000c;        // +0x000c cleared every frame [V 0xc13de0] (render-97)
    bool           m_000d;        // +0x000d set by SetupRain [V 0xc14310]
    uint8_t        m_000e;        // +0x000e cleared with m_000d [V 0xc13efa] (render-97)
    bool           m_000f;        // +0x000f set up and not yet drawn [I]
    uint32_t       m_0010;        // +0x0010 material index (manager +0x5358)
    uint8_t        m_0014;        // +0x0014 cleared at reset [V 0xc131c9] (render-97)
    uint8_t        pad_0015[3];
    int32_t        m_0018;        // +0x0018 sub-mesh index in m_0040
    uint8_t        pad_001c[4];
    bool           m_0020;        // +0x0020 index buffer filled
    uint8_t        pad_0021[7];
    uint8_t*       m_0028;        // +0x0028 package [V 0xc13b29] (render-97)
    void*          m_0030;        // +0x0030 material [V 0xc15414]
    void*          m_0038;        // +0x0038 material-table entry (0x28 bytes) [V 0xc13c89] (render-97)
    Unk_NgenMesh*  m_0040;        // +0x0040
    uint64_t       m_0048;        // +0x0048 copied from the manager [V 0xc13cf6], type open (render-97)
    uint8_t        pad_0050[0xb0];
    Unk_RainParams m_0100;        // +0x0100
    uint8_t        pad_0ba0[0x28];
    uint8_t*       m_0bc8;        // +0x0bc8 8-byte vertices, used while m_0bf0 is 0
    uint8_t*       m_0bd0;        // +0x0bd0 the other buffer
    uint8_t        pad_0bd8[0x18];
    int32_t        m_0bf0;        // +0x0bf0
    uint8_t        pad_0bf4[0x12c];
    uint32_t       m_0d20;        // +0x0d20 quad count
    uint8_t        pad_0d24[4];
    uint32_t       m_0d28;        // +0x0d28 vertex count
    uint8_t        pad_0d2c[0x15c];
    bool           m_0e88;        // +0x0e88 unit has been set up [V 0xc1407b, 0xc144b0] (render-97)
    uint8_t        pad_0e89[0x367];
    void*          m_11f0[2];     // +0x11f0 -> params +0x1a0 [V 0xc1432d]
    uint32_t       m_1200;        // +0x1200 [V 0xc131d7]
    uint32_t       m_1204;        // +0x1204 [V 0xc131dd]
    bool           m_1208;        // +0x1208 set by sub_0c135d0 [V 0xc1372b]
    uint8_t        pad_1209[7];
    class Unk_FxRainDrawable* m_1210;   // +0x1210 drawable made by sub_0c135d0 [V 0xc1363a] (typed by render-97)
    uint8_t        pad_1218[0x68];
};
static_assert(sizeof(Unk_FxRainUnit) == 0x1280, "Unk_FxRainUnit");

// TU 1418.  pRainMgr = g_1a94480.
void sub_0c16590(uint8_t* pRainMgr, Unk_GfxContext* pCtx, Unk_GfxContext* pCtx2, Unk_DrawItemTable* pItems,
                 Unk_MeshInstJobTable* pJobs, void* a5, void* a6, void* a7, void* a8, uint32_t view,
                 uint32_t pass, void* a11, Unk_NgenDrawState* pState);
// ---- end render-98 ----

// ---- render-96: water units (TU 1419) and the water surface query buffers (TU 1416) ----
// Query record of TU 1416, 0x24 bytes [V stride 0xc12a94].  Written by sub_0c129d0; the users of
// sub_0c12d30 read the result in place (surface point at +0x00, normal at +0x10).
struct Unk_WaterQueryPoint
{
    float      m_00;     // +0x00 [V] query x; result x
    float      m_04;     // +0x04 [V] query z; result y
    float      m_08;     // +0x08 [V] result z (not written by sub_0c129d0)
    uint16_t   m_0c;     // +0x0c [V] mask argument of sub_0c129d0
    uint16_t   m_0e;     // +0x0e [V] 0
    Unk_Float3 m_10;     // +0x10 [V] (0, 1, 0); result normal
    uint32_t   m_1c;     // +0x1c [V] 0
    uint32_t   m_20;     // +0x20 [V] 0
};
// Second record kind, 0x20 bytes [V stride 0xc12c48].  Written by sub_0c12b80 (no callers).
struct Unk_WaterQueryRec2
{
    Unk_Float3 m_00;     // +0x00 [V] from the first array
    uint32_t   m_0c;     // +0x0c [V] last argument of sub_0c12b80
    Unk_Float3 m_10;     // +0x10 [V] from the second array
    uint32_t   m_1c;     // +0x1c not written by TU 1416
};
// One of the two buffers of the water manager (+0x3518, +0x3548; current one at +0x3578) [V].
struct Unk_WaterQueryBuffer
{
    bool                 m_00;   // +0x00 [V] results can be read; the next query empties the buffer [I]
    int32_t              m_04;   // +0x04 [V] records in m_18, at most 0x707
    int32_t              m_08;   // +0x08 [V] compared with the second word of a query handle
    uint32_t             pad_0c;
    int32_t              m_10;   // +0x10 [V] records in m_20, at most 0x31f
    uint32_t             pad_14;
    Unk_WaterQueryPoint* m_18;   // +0x18 [V] 0xfd20 bytes
    Unk_WaterQueryRec2*  m_20;   // +0x20 [V] 0x6400 bytes
    bool                 m_28;   // +0x28 [V] no query accepted while set
    uint8_t              pad_29[7];
};
// TU 1416, pMgr = the water manager g_1a999a0 [V callers].  Queries: unk/ndphys.h.

// Region of a water unit: the region and, to validate it, its level and that level's id.
struct Unk_WaterUnitRegion        // 0x18 bytes [V]
{
    Unk_Region* m_pRegion;        // +0x00 [V] sub_07a0120 result
    Level*      m_pLevel;         // +0x08 [V] Unk_Region::m_pLevel
    uint32_t    m_levelId;        // +0x10 [V] Level::m_uniqueId
    uint32_t    pad_14;
};
// Object at Unk_WaterUnit +0x50; only its box is read by TU 1419 (type UNRESOLVED).
struct Unk_WaterUnitBox
{
    uint8_t    pad_00[0x30];
    Unk_Float3 m_30;              // +0x30 [V] added to the unit's position for pOutA
    Unk_Float3 m_3c;              // +0x3c [V] added to the unit's position for pOutB
};
// Water unit, 0x350 bytes [V operator new 0xc185e6, stride 0xc17c1c]: node of the manager's used
// (+0x108) and free (+0x128) rings.  Only offsets touched by TU 1419 and by the allocation at
// 0xc18620..0xc186af are declared; roles [I].
struct Unk_WaterUnit
{
    Unk_WaterUnit*      m_pNext;        // +0x000 [V]
    Unk_WaterUnit*      m_pPrev;        // +0x008 [V]
    Unk_Float3          m_10;           // +0x010 [V] position, added to m_f0
    int32_t             m_1c;           // +0x01c [V 0xc1865f]
    uint8_t             pad_20[4];
    uint32_t            m_24;           // +0x024 [V] kind: 1, 2 and 4 pass sub_0c16e50
    uint8_t             pad_28[4];
    bool                m_2c;           // +0x02c [V] "Active" count of tu_1461.cpp
    bool                m_2d;           // +0x02d [V] "Visible" count of tu_1461.cpp
    bool                m_2e;           // +0x02e [V]
    uint8_t             pad_2f;
    uint32_t            m_30;           // +0x030 [V] copied to m_e8
    uint32_t            m_34;           // +0x034 [V 0xc1869e]
    bool                m_38;           // +0x038 [V] returned by sub_0c16cd0
    uint8_t             pad_39[7];
    Level*              m_pLevel;       // +0x040 [V] (level.cpp 0x79bb80)
    void*               m_48;           // +0x048 [V 0xc1868e]
    Unk_WaterUnitBox*   m_50;           // +0x050 [V]
    uint8_t             pad_58[0xe8 - 0x58];
    uint32_t            m_e8;           // +0x0e8 [V]
    uint8_t             pad_ec[4];
    Unk_Float3          m_f0;           // +0x0f0 [V] added to m_10
    uint8_t             pad_fc[0x118 - 0xfc];
    float               m_118[6];       // +0x118 [V] cleared by sub_0c16e00
    uint8_t             pad_130[0x180 - 0x130];
    Unk_Vec4            m_180;          // +0x180 [V] plane at the local origin
    bool                m_190;          // +0x190 [V 0xc18697]
    bool                m_191;          // +0x191 [V]
    uint8_t             pad_192[6];
    uint64_t            m_198;          // +0x198 [V] type UNRESOLVED
    uint32_t            m_1a0;          // +0x1a0 [V]
    Unk_Float3          m_1a4;          // +0x1a4 [V] pOutA without m_50
    Unk_Float3          m_1b0;          // +0x1b0 [V] pOutB without m_50
    uint32_t            m_1bc;          // +0x1bc [V] 5
    uint64_t            m_1c0;          // +0x1c0 [V] type UNRESOLVED
    uint8_t             pad_1c8[0x200 - 0x1c8];
    bool                m_200;          // +0x200 [V]
    uint8_t             pad_201[7];
    uint64_t            m_208;          // +0x208 [V] type UNRESOLVED
    uint8_t             pad_210[0x22c - 0x210];
    bool                m_22c;          // +0x22c [V] set by $script::enable-water-portal-culling
    int32_t             m_230;          // +0x230 [V] entries of m_238
    Unk_WaterUnitRegion m_238[8];       // +0x238 [V] $script::add-water-portal
    bool                m_2f8;          // +0x2f8 [V] set by $script::enable-water-exclusion-boxes
    int32_t             m_2fc;          // +0x2fc [V] entries of m_300
    Unk_WaterUnitRegion m_300[2];       // +0x300 [V] $script::add-water-exclusion-box
    float               m_330[6];       // +0x330 [V]
    uint8_t             pad_348[8];
};
// TU 1419.  The four script entry points keep the void* of their caller (nd-script-funcs.cpp).
void sub_0c16b80(Unk_WaterUnit* pUnit);            // initialise, list links included
void sub_0c16c20(Unk_WaterUnit* pUnit);            // the same without the list links
bool sub_0c16cd0(const Unk_WaterUnit* pUnit, Unk_Vec4* pPlane, Unk_Vec4* pOutA, Unk_Vec4* pOutB);
void sub_0c16e00(Unk_WaterUnit* pUnit);            // clear m_f0, m_118, m_330; m_e8 = m_30
bool sub_0c16e50(const Unk_WaterUnit* pUnit, uint32_t a1);
bool sub_0c16e90(void* pUnit, StringId32 id);      // add portal region
void sub_0c16f50(void* pUnit, StringId32 id);      // remove portal region
bool sub_0c17020(void* pUnit, StringId32 id);      // add exclusion box region
void sub_0c170e0(void* pUnit, StringId32 id);      // remove exclusion box region
void sub_0c171b0(Unk_WaterUnit* pUnit);            // drop portal regions of levels that went away
void sub_0c17250(Unk_WaterUnit* pUnit);            // no portals, culling off
void sub_0c17270(Unk_WaterUnit* pUnit);            // drop exclusion regions of levels that went away
void sub_0c17310(Unk_WaterUnit* pUnit);            // no exclusion boxes, off
// ---- end render-96 ----

// ---- render-100: water manager accessors (TUs 1421, 1422, 1423) and the rain job's buffers (TUs 1424, 1425) ----
// Settings block of the water manager, +0x13c (g_1a99adc) [V 0xc176b0]; defaults set by sub_0c198a0
// (TU 1421).  Offsets and values [V 0xc198a0]; adjacent bytes cleared by one wider store are split
// into bools [I]; roles open.
struct Unk_WaterSettings
{
    bool     m_000, m_001, m_002, m_003, m_004, m_005, m_006, m_007;
    uint8_t  pad_008[0xc];
    bool     m_014, m_015, m_016;
    bool     m_017;               // +0x017 unit table of the debug text (tu_1461.cpp, manager +0x153)
    uint32_t m_018;               // +0x018 debug text mode (tu_1461.cpp, manager +0x154)
    uint32_t m_01c;
    bool     m_020, m_021;
    uint8_t  pad_022[2];
    uint32_t m_024;
    bool     m_028, m_029, m_02a;
    uint8_t  pad_02b;
    uint32_t m_02c, m_030;
    bool     m_034[4];
    bool     m_038;
    uint8_t  pad_039[3];
    float    m_03c;
    bool     m_040, m_041, m_042, m_043, m_044, m_045, m_046;
    uint8_t  pad_047;
    uint32_t m_048;
    bool     m_04c;
    uint8_t  pad_04d[3];
    float    m_050, m_054;
    bool     m_058;
    uint8_t  pad_059[3];
    uint32_t m_05c, m_060;
    bool     m_064, m_065, m_066, m_067;
    uint32_t m_068;
    bool     m_06c, m_06d, m_06e;
    uint8_t  pad_06f;
    uint32_t m_070, m_074, m_078, m_07c, m_080;
    bool     m_084;
    uint8_t  pad_085[3];
    uint32_t m_088;
    float    m_08c;
    uint32_t m_090, m_094, m_098;
    bool     m_09c, m_09d, m_09e;
    uint8_t  pad_09f;
    uint32_t m_0a0;
    bool     m_0a4, m_0a5, m_0a6;
    uint8_t  pad_0a7;
    float    m_0a8;
    uint32_t m_0ac;
    uint8_t  pad_0b0[2];
    bool     m_0b2[4];
    bool     m_0b6, m_0b7;
    float    m_0b8, m_0bc, m_0c0, m_0c4, m_0c8;
    uint32_t m_0cc;
    bool     m_0d0, m_0d1, m_0d2;
    uint8_t  pad_0d3;
    float    m_0d4[4];
    float    m_0e4, m_0e8;
    float    m_0ec[4];
    bool     m_0fc, m_0fd, m_0fe, m_0ff, m_100;
    uint8_t  pad_101[3];
    float    m_104;
    uint32_t m_108;
    bool     m_10c, m_10d, m_10e, m_10f;
    uint8_t  pad_110[4];
    bool     m_114, m_115;
    uint8_t  pad_116[2];
    float    m_118;
    float    m_11c[4];
    uint32_t m_12c;
    float    m_130, m_134;
    bool     m_138;
    uint8_t  pad_139[3];
};
static_assert(sizeof(Unk_WaterSettings) == 0x13c, "Unk_WaterSettings");
void sub_0c198a0(Unk_WaterSettings* p);   // TU 1421: defaults (caller sub_0c17510, the manager's constructor)

// Fields of Unk_WaterUnit (render-96 section) that TU 1422 uses inside its padding, +0x130.  Index
// 1..4 is the kind argument of sub_0c1a450; kind 1 is the parameter id, kind 2 the material [I].
struct Unk_WaterUnitOverrides
{
    bool     m_130[5];            // +0x130 override in use, by kind
    uint8_t  pad_135[3];
    uint32_t m_138;               // +0x138 parameter id that counts as "no override" [V 0xc19f42]
    uint8_t  pad_13c[0x1c];
    uint32_t m_158;               // +0x158 kind 1: parameter id
    uint32_t m_15c;               // +0x15c kind 2: unit the material comes from
    uint32_t m_160;               // +0x160 kind 3
    uint32_t m_164;               // +0x164 kind 4
};
// Wave record of the water manager, +0x36f0, 0x40 bytes [V 0xc1a697].
struct Unk_WaterWave
{
    bool      m_00;               // +0x00 [V]
    uint8_t   pad_01[0xf];
    Unk_Vec4f m_10;               // +0x10 [V] velocity ($script::set-water-waves-velocity)
    uint8_t   pad_20[0x20];       // +0x20 grid position (tu_1461.cpp)
};
// The water manager g_1a999a0 as TU 1422 accesses it (overlay; water-mgr.cpp owns the object).
struct Unk_WaterMgrTu1422
{
    bool           m_0000;        // +0x0000 [V 0xc1a52f] the next four fields are valid [I]
    uint8_t        pad_0001[0xf];
    Unk_Vec4f      m_0010;        // +0x0010 position [I]
    Unk_Vec4f      m_0020;        // +0x0020 (cos, 0, -sin, 0)
    Unk_Vec4f      m_0030;        // +0x0030 (sin, 0, cos, 0)
    Unk_Vec4f      m_0040;        // +0x0040
    uint8_t        pad_0050[0xb8];
    Unk_WaterUnit* m_0108;        // +0x0108 [V] ring of used units; the head node is this field
    uint8_t        pad_0110[0x3480];
    float          m_3590[6];     // +0x3590 [V] wave amplitudes ($script::set-water-waves-amplitude)
    uint8_t        pad_35a8[0x28];
    bool           m_35d0;        // +0x35d0 [V]
    uint8_t        pad_35d1[0x17];
    Unk_Vec4f*     m_35e8[2];     // +0x35e8 [V] two grids of 0x2000 vectors
    uint8_t        pad_35f8[8];
    bool           m_3600;        // +0x3600 [V] joint grid active [I]
    bool           m_3601;        // +0x3601 [V]
    uint8_t        pad_3602[0x2e];
    Unk_Vec4f      m_3630[4][2];  // +0x3630 [V] vector pairs, stride 0x20 (capacity from the gap [I])
    Unk_Vec4f*     m_36b0;        // +0x36b0 [V] animated grid of 0x400 vectors
    uint8_t        pad_36b8[0x28];
    Unk_Vec4f*     m_36e0;        // +0x36e0 [V] second grid, same size
    int32_t        m_36e8;        // +0x36e8 [V] pairs in m_3630 (highest index + 1)
    uint8_t        pad_36ec[4];
    Unk_WaterWave  m_36f0[7];     // +0x36f0 [V] 0..5 can be set by TU 1422
    uint8_t        pad_38b0[0x1c];
    bool           m_38cc;        // +0x38cc [V] flow direction set
    uint8_t        pad_38cd[3];
    float          m_38d0[3];     // +0x38d0 [V] flow direction ($script::set-water-flow-direction)
    uint8_t        pad_38dc[4];
    // +0x38e0 [V 0xc1a790]: clipmap parameters in use, one bit each
    uint16_t       m_38e0_0 : 1;  // m_38e4
    uint16_t       m_38e0_1 : 1;  // m_38e8
    uint16_t       m_38e0_2 : 1;  // m_38ec
    uint16_t       m_38e0_3 : 1;  // m_38ed
    uint16_t       m_38e0_4 : 1;  // m_390c
    uint16_t       m_38e0_5 : 1;  // m_3910
    uint16_t       m_38e0_6 : 1;  // not used by TU 1422
    uint16_t       m_38e0_7 : 1;  // m_38f0
    uint16_t       m_38e0_8 : 1;  // m_3900
    uint16_t       m_38e0_9 : 1;  // m_38f4
    uint16_t       m_38e0_10 : 1; // not used by TU 1422
    uint16_t       m_38e0_11 : 1; // m_3914
    uint16_t       m_38e0_12 : 4; // not used by TU 1422
    uint8_t        pad_38e2[2];
    float          m_38e4;
    float          m_38e8;
    bool           m_38ec;
    bool           m_38ed;
    uint8_t        pad_38ee[2];
    float          m_38f0;
    float          m_38f4[3];
    float          m_3900[3];
    float          m_390c;
    float          m_3910;
    float          m_3914[3];     // +0x3914 [V] $script::set-water-clipmap-direction-distances
    uint8_t        pad_3920[0x270];
    float          m_3b90[6];     // +0x3b90 [V]
};
static_assert(offsetof(Unk_WaterMgrTu1422, m_0108) == 0x108 && offsetof(Unk_WaterMgrTu1422, m_3590) == 0x3590 &&
              offsetof(Unk_WaterMgrTu1422, m_35e8) == 0x35e8 && offsetof(Unk_WaterMgrTu1422, m_3630) == 0x3630 &&
              offsetof(Unk_WaterMgrTu1422, m_36e0) == 0x36e0 && offsetof(Unk_WaterMgrTu1422, m_36f0) == 0x36f0 &&
              offsetof(Unk_WaterMgrTu1422, m_38cc) == 0x38cc && offsetof(Unk_WaterMgrTu1422, m_38e4) == 0x38e4 &&
              offsetof(Unk_WaterMgrTu1422, m_3914) == 0x3914 && offsetof(Unk_WaterMgrTu1422, m_3b90) == 0x3b90,
              "Unk_WaterMgrTu1422");

// TU 1422 (src/unsorted/tu_1422.cpp).  pMgr = g_1a999a0.  The prototypes of the functions that
// nd-script-funcs.cpp declares locally are the same as there (void* manager and unit).
struct Unk_Vec3f;                                                        // unk/gamelib-script.h
void      sub_0c1a240(void* pMgr, int32_t index, const Locator* pLoc);   // move the Havok background bodies of a unit
// xmm0 / integer argument order UNRESOLVED (not visible in the ABI); index is never read.
// The caller (TU 47, 0x41450) passes a sixth argument, the address of a local, that is never read.

// TU 1423 (src/unsorted/tu_1423.cpp): water surface vertices.  Unpacked form: Unk_FloatBlock15
// (unk/render.h), whose first 0xc bytes are the position.
struct Unk_PackedWaterVertex      // 0x28 bytes [V 0xc1abb0; caller index * 0x28, 0xc195e8]
{
    uint32_t m_00[3];             // +0x00 position, copied as dwords
    int16_t  m_0c, m_0e;          // / 16384
    uint16_t m_10;                // / 4096
    uint16_t m_12;                // / 16384
    uint16_t m_14, m_16, m_18;    // / 32768
    uint8_t  m_1a, m_1b, m_1c;    // / 128
    uint8_t  pad_1d;
    int16_t  m_1e, m_20;          // / 4096
    int16_t  m_22, m_24, m_26;    // / 16384
};
static_assert(sizeof(Unk_PackedWaterVertex) == 0x28, "Unk_PackedWaterVertex");
void sub_0c1ab30(Unk_FloatBlock15* pOut, const uint64_t* pIn);               // copy of 9 qwords, dword by dword
void sub_0c1abb0(Unk_FloatBlock15* pOut, const Unk_PackedWaterVertex* pIn);   // unpack

// TU 1425: double buffer, 0x48 bytes (rain unit +0xbc0 and +0xc08, and the second unit's) [V 0xc13140].
// Unk_FxRainUnit's m_0bc8 / m_0bd0 / m_0bf0 are m_08 / m_10 / m_30 of the first one.
struct Unk_RainBuffer
{
    bool     m_00;                // +0x00 [V] initialised
    uint8_t  pad_01[7];
    void*    m_08;                // +0x08 [V] memory
    void*    m_10;                // +0x10 [V] 0
    uint32_t m_18[4];             // +0x18 [V 0xc1b1c2] written by index (no bound check; length [I])
    uint32_t m_28[2];             // +0x28 [V 0xc1b1f0]
    uint32_t m_30;                // +0x30 [V] which of the two
    uint32_t m_34;                // +0x34 [V] size in bytes
    uint8_t  pad_38[0xc];
    bool     m_44, m_45;          // +0x44 [V] cleared by one 16-bit store [I two bools]
    uint8_t  pad_46[2];
};
static_assert(sizeof(Unk_RainBuffer) == 0x48, "Unk_RainBuffer");
void sub_0c1b1a0(Unk_RainBuffer* p);                                         // m_00 = false
void sub_0c1b1d0(Unk_RainBuffer* p);                                         // clear

// TU 1424: the rain job object, Unk_FxRainUnit +0x80 (argument of RainJob).
struct Unk_RainJob
{
    uint8_t        pad_000[0xb30];   // +0x080 is Unk_RainParams (render-98 section)
    uint32_t       m_b30;            // +0xb30 [V 0xc1aed2]
    uint32_t       m_b34;            // +0xb34 [V] buffer size
    uint32_t       m_b38;            // +0xb38 [V]
    uint32_t       m_b3c;            // +0xb3c [V]
    Unk_RainBuffer m_b40;            // +0xb40 [V 0xc1316d] not touched by TU 1424
    Unk_RainBuffer m_b88;            // +0xb88 [V 0xc1aef3]
    uint8_t        pad_bd0[0xc4];
    uint32_t       m_c94[7];         // +0xc94 [V 0xc1af25] cleared before every run
};
static_assert(offsetof(Unk_RainJob, m_b88) == 0xb88 && offsetof(Unk_RainJob, m_c94) == 0xc94, "Unk_RainJob");
// The callers (rain-mgr.cpp 0xc13190, 0xc13a40) also store a zero qword as a stack argument, never read.
// ---- end render-100 ----

// ---- render-97: the rain manager g_1a94480 (TU 1417, src/shared/ndlib/water/rain-mgr.cpp) ----
// The shared declaration of g_1a94480 stays uint8_t[] (unk/movie.h, unk/render.h); this is its layout.
// Offsets [V] from the constructor 0xc13230 unless another address is given; roles [I].
// Entry of the DC list of rain materials [V 0xc138e7, 0xc13c27].
struct Unk_RainMaterialDef
{
    const char* m_00;             // +0x00 material name prefix, compared without case
    uint32_t    m_08;             // +0x08 material-table id
    uint32_t    pad_0c;
};
struct Unk_RainMaterialList
{
    int32_t                    m_00;   // +0x00 entries (signed compare 0xc138cb, unsigned 0xc13c01)
    uint32_t                   pad_04;
    const Unk_RainMaterialDef* m_08;   // +0x08
};
struct Unk_RainMaterialRef        // also the second argument of 0xc13750 / 0xc13810
{
    uint32_t                    m_00;  // +0x00 symbol id
    uint32_t                    pad_04;
    const Unk_RainMaterialList* m_08;  // +0x08 LookupPointer(m_00)
};
struct Unk_FxRainMgr
{
    Unk_FxRainUnit          m_0000[2];     // +0x0000
    uint32_t              m_2500;        // +0x2500 units set up by sub_0c13a40 [V 0xc13a55]
    bool                  m_2504;        // +0x2504 enabled; true at construction
    uint8_t               pad_2505[3];
    uint32_t              m_2508;        // +0x2508 cleared every frame
    uint8_t               pad_250c[4];
    Unk_RainMaterialRef   m_2510;        // +0x2510 [V 0xc13810]
    bool                  m_2520;        // +0x2520 cleared every frame; m_2530 set (TU 1412)
    uint8_t               pad_2521[0xf];
    Unk_Vec4f             m_2530;        // +0x2530 (TU 1412)
    uint8_t*              m_2540;        // +0x2540 package that holds the rain materials [V 0xc13e00]
    uint8_t*              m_2548;        // +0x2548 package searched first [V 0xc13ba4]
    bool                  m_2550;        // +0x2550 run the vertex job as a job; true at construction
    uint8_t               pad_2551[0x13f];
    Unk_RainViewState     m_2690[2];     // +0x2690 per screen
    int32_t               m_5350;        // +0x5350 materials found [V 0xc139ea]
    uint32_t              pad_5354;
    Unk_NgenMaterial*     m_5358[20];    // +0x5358 by index in the material list (capacity [I])
    const struct Unk_MaterialTable* m_53f8;   // +0x53f8 [V 0xc13877]
    uint32_t              m_5400;        // +0x5400 0: the three arrays below are not used [V 0xc13849]
    uint32_t              pad_5404;
    Unk_NgenMesh*         m_5408[2];     // +0x5408 -> unit +0x40 [V 0xc13ce1]
    uint64_t              m_5418[2];     // +0x5418 -> unit +0x48
    int32_t               m_5428[2];     // +0x5428 -> unit +0x18
    bool                  m_5430;        // +0x5430 set when a job is started [V 0xc14375]
    uint8_t               pad_5431[7];
    struct Unk_JobHandle* m_counters[2]; // +0x5438 [N SetupRain assert 'm_counters[rainUnit.m_id] == NULL']
    bool                  m_5448;        // +0x5448 forces both units on [V 0xc13e53]
    uint8_t               pad_5449[0x3b];// +0x5450..: script override of TU 1412
    float                 m_5484;        // +0x5484 intensity override (movie-player.cpp, script)
    float                 m_5488;        // +0x5488 previous value of m_5484
    bool                  m_548c;        // +0x548c m_5484 is set
    bool                  m_548d;        // +0x548d previous value of m_548c
    uint8_t               pad_548e[2];
    volatile uint64_t     m_5490;        // +0x5490 cleared with xchg
    uint8_t               pad_5498[8];
    uint32_t              m_54a0;        // +0x54a0
    uint8_t               pad_54a4[0x5c];
};
static_assert(sizeof(Unk_FxRainMgr) == 0x5500, "Unk_FxRainMgr");   // [I] from the next object, 0x1a99980
static_assert(offsetof(Unk_FxRainMgr, m_2690) == 0x2690 && offsetof(Unk_FxRainMgr, m_5358) == 0x5358 &&
              offsetof(Unk_FxRainMgr, m_counters) == 0x5438 && offsetof(Unk_FxRainMgr, m_5490) == 0x5490, "Unk_FxRainMgr");

// The drawable of one unit, 0x48 bytes (Unk_FxRainUnit::m_1210) [V 0xc135d0]; vtable 0x14f2c00, one slot.
class Unk_FxRainDrawable
{
public:
    Unk_FxRainDrawable() : m_20(NULL), m_28(NULL), m_30(NULL), m_38(NULL), m_40(NULL) {}
    virtual void vf_00(Unk_GfxContext* pCtx, int32_t pass, int32_t techId, Unk_NgenCbView* views,
                       void* const* texA);   // +0x00 0xc14e40 draw

    uint32_t          m_08;   // +0x08 type, Unk_RainParams::m_008: selects the vertex shader
    uint32_t          m_0c;   // +0x0c instance count [I], unit +0x98
    uint32_t          m_10;   // +0x10 quads
    uint32_t          pad_14;
    Unk_NgenMaterial* m_18;   // +0x18 [V 0xc14e30]
    void*             m_20;   // +0x20 constant buffer, 0x8d0 bytes
    void*             m_28;   // +0x28 structured buffer, g_153d4d0 elements of 0x40 bytes
    void*             m_30;   // +0x30 GPU block of m_20
    void*             m_38;   // +0x38 GPU block of m_28
    void*             m_40;   // +0x40 index buffer, 200 quads
};
static_assert(sizeof(Unk_FxRainDrawable) == 0x48, "Unk_FxRainDrawable");

void  sub_0c13140(void* pRain);                          // destructor (registered with __cxa_atexit)
void  sub_0c13230(Unk_FxRainMgr* pMgr);                    // constructor
void  sub_0c13750(uint8_t* pRain, const Unk_RainMaterialRef* pList);   // 'Init' [N assert function]
void  SetupRain(Unk_FxRainMgr* pMgr, Unk_FxRainUnit* pUnit); // 0xc14220 [N]
void  RainJob(uint64_t arg);                             // 0xc144d0 [N] arg = Unk_RainJob*
// Callees.  ngen/material.cpp and lighting/light-rendering-win.cpp: same prototypes as the definitions.
bool  sub_0b6ad50(Unk_NgenMatParam* pass, Unk_GfxContext* pCtx, const Unk_NgenCbView* views, void* const* texA,
                  void* const* texB, Unk_NgenRuntimeTex* const* pRuntime, const Unk_NgenDrawState* state,
                  void* a7, void** textures, const void* p4, uint8_t mask, void* blend);
void* sub_0b126e0(void);
// ---- end render-97 ----

// ---- render-99: ndlib/water/water-mgr.cpp (TU 1420) ----
// Water level data of a package item (0xc184d0) and its 0x110-byte mesh records.  Roles [I].
struct Unk_WaterMesh              // 0x110 bytes [V stride 0xc18577]
{
    uint8_t    pad_00[0xc];
    uint32_t   m_0c;              // +0x0c [V] -> Unk_WaterUnit::m_30
    uint32_t   m_10;              // +0x10 [V] -> Unk_WaterUnit::m_1c
    uint32_t   m_type;            // +0x14 [N "Water type is 'None'" for 0] -> Unk_WaterUnit::m_24
    uint8_t    m_18;              // +0x18 [V] -> Unk_WaterUnit::m_190
    uint8_t    pad_19[3];
    uint32_t   m_1c;              // +0x1c [V] != 0 -> Unk_WaterUnit::m_38
    float      m_20[4];           // +0x20 [V] -> Unk_WaterUnit::m_180 (plane)
    uint8_t    pad_30[0x1c];      // +0x30 / +0x3c: the box of Unk_WaterUnitBox
    uint32_t   m_4c;              // +0x4c [V] triangle count
    Unk_PackedWaterVertex* m_50;  // +0x50 [V] 0x28-byte vertices
    uint8_t    pad_58[8];
    uint16_t*  m_60;              // +0x60 [V] three indices per triangle
    uint8_t    pad_68[0x80];
    uint32_t   m_e8;              // +0xe8 [V] byte size of the unit's buffers, 0 = none
    uint8_t    pad_ec[0x24];
};
struct Unk_WaterLevelData
{
    uint32_t       m_version;     // +0x00 [N 'Water level version %d'] 5 expected
    uint32_t       m_count;       // +0x04 [V]
    Unk_WaterMesh* m_meshes;      // +0x08 [V]
};
// Description record handed to sub_0c17ba0 (caller 0x40450): DC symbol and its data.
struct Unk_WaterDescRef
{
    uint32_t    m_id;             // +0x00 [V]
    uint32_t    pad_04;
    const void* m_data;           // +0x08 [V] 0x1da8 bytes, or NULL
};
// Unk_WaterUnit +0x210: two buffers (m_e8 + 0x80 bytes, rounded) and the current one [V 0xc183e0].
struct Unk_WaterUnitBuffers
{
    uint8_t* m_buf[2];            // +0x00 header words: +0x04 = 0x80, +0x14 = size
    uint8_t* m_cur;               // +0x10
};
// One of two 40-entry tables of the manager.
struct Unk_WaterUnitSlot          // 0x30 bytes [V]
{
    Unk_WaterUnit* m_pUnit;       // +0x00 [V]
    uint8_t        m_flags;       // +0x08 [V] bit 0 cleared with m_pUnit
    uint8_t        pad_09[0x27];
};
struct Unk_WaterUnitRing          // list anchor, cast to Unk_WaterUnit* (same first two members)
{
    Unk_WaterUnit* m_pNext;
    Unk_WaterUnit* m_pPrev;
};
struct Unk_FxWaterMgrView           // 0x1740 bytes [V stride 0xc18a53]
{
    uint8_t  pad_0000[0x250];
    bool     m_0250;              // +0x0250 [V 0xc19220]
    uint8_t  pad_0251[0x16b0 - 0x251];
    bool     m_16b0;              // +0x16b0 [V 0xc175e5]
    bool     m_16b1;
    bool     m_16b2;
    uint8_t  pad_16b3[0x1708 - 0x16b3];
    bool     m_1708;              // +0x1708 [V] cleared every frame by sub_0c18cf0
    uint8_t  pad_1709[7];
    uint64_t m_1710[4];           // +0x1710 [V] zeroed together; types UNRESOLVED
    uint32_t m_1730;              // +0x1730 [V]
    uint8_t  pad_1734[0xc];
};
// The water manager g_1a999a0 ('WaterMgr' [N: the observer's puts strings in tu_1461.cpp]; declared
// as bytes in unk/ndphys.h).  Only offsets touched by TU 1420; Unk_WaterMgrTu1422 above is another
// view of the same object (waves, clipmap parameters).
struct Unk_FxWaterMgr
{
    bool                 m_0000;           // +0x0000 [V 0xc18d4b]
    uint8_t              pad_0001[0xff];
    bool                 m_0100;           // +0x0100 [V] true
    bool                 m_0101;           // +0x0101 [V] set by sub_0c17ba0
    uint8_t              pad_0102[6];
    Unk_WaterUnitRing    m_used;           // +0x0108 [V] units of loaded levels
    Unk_WaterUnit*       m_units;          // +0x0118 [V] 20 units
    uint32_t             m_unitCapacity;   // +0x0120 [V] 20
    uint32_t             pad_0124;
    Unk_WaterUnitRing    m_free;           // +0x0128 [V]
    int32_t              m_usedCount;      // +0x0138 [V]
    Unk_WaterSettings    m_013c;           // +0x013c [V] (render-100 section); two unit ids at +0x08 / +0x0c, in its padding
    bool                 m_0278;           // +0x0278 [V 0xc1850e] check the water level version
    uint8_t              pad_0279[3];
    bool                 m_027c;           // +0x027c [V]
    uint8_t              pad_027d[3];
    uint32_t             m_0280;           // +0x0280 [V]
    uint8_t              pad_0284[8];
    uint32_t             m_028c[7];        // +0x028c [V 0xc17db7..0xc17e14] sizes or counts [I]
    uint8_t              pad_02a8[0x2c0 - 0x2a8];
    float                m_02c0[4];        // +0x02c0 [V]
    Locator              m_02d0;           // +0x02d0 [V 0xc18eb0] frame that reflection planes are moved by
    float                m_02f0[4];        // +0x02f0 [V] previous m_02c0
    uint64_t             m_0300;           // +0x0300 [V] low word: id of the three blocks below
    uint8_t              pad_0308[8];
    uint8_t              m_0310[3][0xf0];  // +0x0310 [V] Unk_Obj53980 (unk/render.h), 0xf0 bytes each
    uint8_t              pad_05e0[8];
    float                m_05e8;           // +0x05e8 [V] time in seconds (game clock ticks / 300)
    float                m_05ec;           // +0x05ec [V] 1/30 or 1/60
    float                m_05f0;           // +0x05f0 [V] time offset (sub_0c19230)
    float                m_05f4;           // +0x05f4 [V] m_05e8 + m_05f0
    uint32_t             m_05f8;           // +0x05f8 [V]
    bool                 m_05fc;           // +0x05fc [V]
    uint8_t              pad_05fd[3];
    void*                m_0600;           // +0x0600 [V] package pointer (flag false)
    void*                m_0608;           // +0x0608 [V] the same with the flag set
    uint8_t              pad_0610[0xc];
    bool                 m_061c;           // +0x061c [V]
    uint8_t              pad_061d[3];
    uint32_t             m_levelMemoryCount;   // +0x0620 [N assert 'm_levelMemoryCount == 0']
    uint32_t             pad_0624;
    uint32_t             m_0628;           // +0x0628 [V] DC symbol of m_0630
    uint32_t             pad_062c;
    const void*          m_0630;           // +0x0630 [V] copied to g_1aa07a8
    int32_t              m_0638;           // +0x0638 [V] index of the current buffers (0 / 1)
    int32_t              m_063c;           // +0x063c [V 0xc18dbc] index for sub_0c12e60
    Unk_FxWaterMgrView     m_0640[2];        // +0x0640 [V]
    uint8_t              pad_34c0[4];
    int32_t              m_34c4[4];        // +0x34c4 [V] -1, 0, -1, 0 (two query handles [I])
    uint8_t              pad_34d4[0x10];
    uint32_t             m_34e4;           // +0x34e4 [V] 1
    uint8_t              pad_34e8[0x3518 - 0x34e8];
    Unk_WaterQueryBuffer m_3518[2];        // +0x3518 [V]
    uint8_t              pad_3578[8];
    int32_t              m_3580[4];        // +0x3580 [V] -1, 0, -1, 0
    float                m_3590[6];        // +0x3590 [V 0xc18c05] all 1
    uint8_t              pad_35a8[0x35d0 - 0x35a8];
    bool                 m_35d0;           // +0x35d0 [V]
    bool                 m_35d1;           // +0x35d1 [V]
    uint8_t              pad_35d2[6];
    void*                m_35d8;           // +0x35d8 [V] 0x3200 bytes
    uint8_t              pad_35e0[8];
    float*               m_35e8[2];        // +0x35e8 [V] 0x20000 bytes each, 0x20-byte records
    uint8_t              pad_35f8[8];
    bool                 m_3600;           // +0x3600 [V] m_35e8 / m_36b0 allocated
    bool                 m_3601;           // +0x3601 [V] set by sub_0c19670
    uint8_t              pad_3602[2];
    uint32_t             m_3604;           // +0x3604 [V] 0x20
    uint32_t             m_3608;           // +0x3608 [V] 0x4000
    uint8_t              pad_360c[4];
    float                m_3610[4];        // +0x3610 [V] box minimum (1e5 when empty) [I]
    float                m_3620[4];        // +0x3620 [V] box maximum (-1e5 when empty) [I]
    uint8_t              pad_3630[0x80];
    float*               m_36b0;           // +0x36b0 [V] 0x4000 bytes
    bool                 m_36b8;           // +0x36b8 [V] previous m_3601
    uint8_t              pad_36b9[7];
    float                m_36c0[4];        // +0x36c0 [V] previous m_3610
    float                m_36d0[4];        // +0x36d0 [V] previous m_3620
    float*               m_36e0;           // +0x36e0 [V] 0x4000 bytes
    uint32_t             m_36e8;           // +0x36e8 [V]
    uint32_t             pad_36ec;
    Unk_WaterWave        m_36f0[7];        // +0x36f0 [V] (render-100 section)
    uint64_t             m_38b0;           // +0x38b0 [V]
    uint8_t              pad_38b8[8];
    Level*               m_38c0;           // +0x38c0 [V] level being logged in (sub_0c184d0)
    uint8_t              pad_38c8[4];
    bool                 m_38cc;           // +0x38cc [V]
    uint8_t              pad_38cd[3];
    float                m_38d0[3];        // +0x38d0 [V] (1, 0, 0) by default
    bool                 m_38dc;           // +0x38dc [V] true
    uint8_t              pad_38dd[3];
    uint16_t             m_38e0;           // +0x38e0 [V] flag bits
    uint8_t              pad_38e2[2];
    float                m_38e4;           // +0x38e4 [V] 1
    float                m_38e8;           // +0x38e8 [V] 1
    bool                 m_38ec;           // +0x38ec [V]
    uint8_t              pad_38ed[0x3939 - 0x38ed];
    bool                 m_3939;           // +0x3939 [V] larger m_028c sizes
    uint8_t              pad_393a[0x3ba8 - 0x393a];
    Unk_WaterUnitSlot*   m_3ba8[2];        // +0x3ba8 [V] 40 slots each
    Unk_WaterUnitSlot*   m_3bb8;           // +0x3bb8 [V] the table of m_0638
    uint8_t              pad_3bc0;
    bool                 m_3bc1;           // +0x3bc1 [V]
    uint8_t              pad_3bc2[6];
    bool                 m_3bc8[4];        // +0x3bc8 [V] [0] -> m_35d1, [1] -> sub_0c12e60
    uint8_t              pad_3bcc[0xc];
    bool                 m_3bd8;           // +0x3bd8 [V]
    uint8_t              pad_3bd9[0x3d30 - 0x3bd9];
    uint8_t              m_3d30[0x30];     // +0x3d30 [V] Unk_WaterMaterialDescObserver (tu_1461.cpp)
};
static_assert(sizeof(Unk_WaterMesh) == 0x110 && sizeof(Unk_FxWaterMgrView) == 0x1740 &&
              sizeof(Unk_FxWaterMgr) == 0x3d60 && sizeof(Unk_WaterUnit) == 0x350, "water-mgr.cpp types");
// TU 1420.  Functions whose callers already use a void* prototype keep it; sub_0c18790 and
// sub_0c19650 are declared in unk/render.h.
void  sub_0c17510(Unk_FxWaterMgr* pMgr);                                // constructor
void  sub_0c17720(Unk_FxWaterMgr* pMgr);                                // destructor
void  AllocateLevelMemory(Unk_FxWaterMgr* pMgr, Unk_WaterUnit* pUnit);  // 0xc18170 [N assert function name]
void  sub_0c187e0(Unk_FxWaterMgr* pMgr);                                // reset (caller 0x6490e0)
void  sub_0c18af0(Unk_FxWaterMgr* pMgr);                                // hand the state over to the "previous" copies
void  sub_0c18eb0(const Unk_FxWaterMgr* pMgr, Unk_Vec4* pPlane);        // plane moved by m_02d0
void  sub_0c18fc0(Unk_FxWaterMgr* pMgr);                                // reflection records of the units
bool  sub_0c193e0(Unk_FxWaterMgr* pMgr, const Unk_Float3* pPos, Unk_FloatBlock15* pOut);
// Callees without another declaration.
// TU 1461: constructor of the file-local class Unk_WaterMaterialDescObserver.
void  sub_0c536d0(void* pObserver);
// Reflection plane manager (src/unsorted/tu_1238.cpp, typed there; same declaration as nd-script-funcs.cpp).
extern uint8_t g_179ca70[];
// ---- end render-99 ----

// ---- render-101: TU 1195 (src/unsorted/tu_1195.cpp) and TU 1434 (src/unsorted/tu_1434.cpp) ----
// God-ray list g_17585f0 [V 0xa6a110]: 24 entries at most.  Entry roles from the parameters of
// sub_0a666a0 [I].
struct Unk_GodRayQuad            // 0x80 bytes [V stride]
{
    Unk_Vec4 m_corners[4];       // +0x00
    U32      m_id;               // +0x40
    float    m_44;               // +0x44 depth
    float    m_48;               // +0x48 intensity
    U8       pad_4c[4];
    Unk_Vec4 m_color;            // +0x50
    float    m_60;               // +0x60 fade in: start, end; fade out: end, start
    float    m_64;
    float    m_68;
    float    m_6c;
    bool     m_70;               // +0x70 distance from the camera position (else view depth)
    U8       pad_71[0xf];
};
struct Unk_GodRayList
{
    U32            m_count;      // +0x00
    U8             pad_04[0xc];
    Unk_GodRayQuad m_quads[24];  // +0x10
};
static_assert(sizeof(Unk_GodRayQuad) == 0x80 && sizeof(Unk_GodRayList) == 0xc10, "Unk_GodRayList");
void sub_0a6a220(U32* pCount);   // TU 1195: empty the list unless the game is paused [I] (caller 0xef90)

// Records of the background light tables (Unk_LightTableFull), as TU 1434 reads them.  The head is
// the same in all five kinds.  Offsets [V 0xc1f220], roles [I].
struct Unk_BgLightRec            // 0x3c bytes: tables +0x30 (point lights) and +0x48
{
    float m_00[3];               // +0x00 colour
    float m_0c[3];               // +0x0c position
    float m_18[3];               // +0x18 direction
    U8    pad_24[0xc];
    U32   m_30;                  // +0x30 flags: bits 0-2 kind, 0x8, 0x10 enabled, 0x80, 0x200 not tinted
                                 //       by the view, 11-13
    float m_34;                  // +0x34 radius
    float m_38;                  // +0x38 intensity
};
struct Unk_BgConeLightRec : Unk_BgLightRec     // 0x48 bytes: table +0x40
{
    float m_3c;                  // +0x3c cone angle
    float m_40;                  // +0x40 inner cone angle
    U32   m_44;                  // not read here
};
struct Unk_BgBoxLightRec : Unk_BgLightRec      // table +0x38; 0x44 bytes, or 0x54 when Unk_LightTableFull::m_14hi != 0
{
    float m_3c;                  // +0x3c
    float m_40;                  // +0x40
    float m_44[3];               // +0x44 up (0x54-byte records only)
    float m_50;                  // +0x50 radius (0x54-byte records only)
};
struct Unk_BgTexLightRec : Unk_BgLightRec      // 0xa8 bytes: table +0x50
{
    U8    pad_3c[4];
    union {
        U32                m_texId;   // +0x40 texture id while m_loaded is 0
        Unk_LoadedTexture* m_pTex;    // +0x40 [V 0xc2021c]
    };
    float m_48;                  // +0x48 angle in radians
    float m_4c;                  // +0x4c
    float m_50[2];               // +0x50 rates of sub_0c1efe0
    U8    pad_58[0x30];
    U32   m_mode : 31;           // +0x88 compared with 1
    U32   m_loaded : 1;
    float m_8c[3];               // +0x8c up
    float m_98;                  // +0x98 width [I]
    float m_9c;                  // +0x9c height [I]
    float m_a0;                  // +0xa0 near distance
    float m_a4;                  // +0xa4 far distance
};
static_assert(sizeof(Unk_BgLightRec) == 0x3c && sizeof(Unk_BgConeLightRec) == 0x48 &&
              sizeof(Unk_BgBoxLightRec) == 0x54 && sizeof(Unk_BgTexLightRec) == 0xa8, "background light records");
// Optional second record of every light, in the block at Unk_LightTableFull +0x58: U32 format, then from
// +0x20 one record per light in the order of the counts +0x10, +0x14, +0x18, +0x1c, +0x20 [V 0xc1f2c6..].
// Formats 0..3 have 0x20, 0x30, 0x30 and 0x40 bytes per record and hold the fields up to +0x1c, +0x28,
// +0x30 and +0x40; missing fields count as 0.
struct Unk_BgLightExtra
{
    float m_00;                  // +0x00
    float m_04;                  // +0x04 near distance
    float m_08;                  // +0x08 far distance
    float m_0c[4];               // +0x0c fade ranges 0 and 1
    U32   m_1c;                  // +0x1c
    U32   m_20;                  // +0x20
    U32   m_24;                  // +0x24
    U32   m_28;                  // +0x28
    U32   m_2c;                  // +0x2c bits 0-1
    float m_30[4];               // +0x30 fade ranges 2 and 3
};
static_assert(sizeof(Unk_BgLightExtra) == 0x40, "Unk_BgLightExtra");
// TU 1434: registers the lights of one slot of a Unk_LightSet in the view's list.
void sub_0c1f220(Unk_RuntimeLightList* pList, const Unk_RenderViewCtx* pView, const Unk_LightSetSlot* pSlot, U8 flag);
// ---- end render-101 ----

// ---- render-103: the water ripple manager g_1a93220 (TU 1415, src/unsorted/tu_1415.cpp) ----
// The shared declarations of g_1a93220 stay byte arrays (above and unk/render.h); this is its layout.
// Offsets [V]; roles [I] from the code of TUs 1415 and 1459.
// Ripple parameters, 0x810 bytes: the part of a frame block that is uploaded as a constant buffer (TU
// 1459), and the override block $script::set-ripples-values writes (same name as the local copy in
// nd-script-funcs.cpp).
struct Unk_RippleValues
{
    uint32_t m_00;          // +0x000 frame block: ripple work wanted; manager copy: override in use
    uint32_t m_04;          // +0x004 grid mode (1: water setting +0x0b2 or the manager's m_1150)
    float    m_08;          // +0x008 grid size
    uint32_t m_0c;          // +0x00c
    uint32_t m_10[4];       // +0x010 cell shift x / z, n, n * n (0xc52a30)
    float    m_20[5];       // +0x020 simulation values (script defaults 0.96, 0.8, 10, 0.8, 0.8)
    uint8_t  pad_34[0xc];
    uint32_t m_40;          // +0x040 number of points
    uint32_t m_44;          // +0x044 number of segments
    uint8_t  pad_48[4];
    float    m_4c;          // +0x04c 1.0 when the frame time is 0, else 0.0
    uint8_t  pad_50[8];
    float    m_58;          // +0x058 time step
    float    m_5c;          // +0x05c 30.0 when the frame time is above 0 (fixed-step case), else 0.0
    float    m_60[40][4];   // +0x060 points
    float    m_2e0[40][4];  // +0x2e0 segments
    float    m_560[40][4];  // +0x560 [i][0] value of point i, [i][1] value of segment i
    uint8_t  pad_7e0[0x30];

    Unk_RippleValues()      // [V 0xc10d01, 0xc10e95] the members not listed stay uninitialised
        : m_00(0), m_04(0), m_0c(0), m_10(), m_40(0), m_44(0)
    {
        m_20[0] = m_20[1] = 0.0f;
        m_20[2] = m_20[3] = m_20[4] = 1.0f;
    }
};
// Per-frame ripple block, 0x840 bytes, context 0x31; pointer at sub_09b1f00() +0x180.
struct Unk_RippleFrame : Unk_RippleValues
{
    void*    m_810;         // +0x810 graphics context of the ripple work (0xc52af0)
    uint8_t  pad_818[8];
    float    m_820[4];      // +0x820 grid corner, size in w
    uint8_t  pad_830[4];
    float    m_834[3];      // +0x834 grid position
    Unk_RippleFrame();      // inline in tu_1415.cpp
};
struct Unk_RippleMgr
{
    uint8_t          pad_0000[0xc];
    float            m_000c;          // +0x000c water time of the last random ripples / of the reset
    bool             m_0010;          // +0x0010 set by the per-frame update
    uint8_t          pad_0011[3];
    float            m_0014[3];       // +0x0014 position of the last moving-object ripple
    float            m_0020[3];       // +0x0020 grid centre ($script::set-ripples-center-and-scale)
    uint8_t          pad_002c[4];
    uint8_t          m_0030[0x910];   // +0x0030 Unk_T1459RippleGrid (tu_1459.cpp); end UNRESOLVED
    Unk_RippleValues m_0940;          // +0x0940 override values
    bool             m_1150;          // +0x1150 ($script::set-rain-ripples-state)
    bool             m_1151;          // +0x1151
    uint8_t          pad_1152[2];
    float            m_1154;          // +0x1154 grid size used with the override
    uint8_t          pad_1158[8];
};
static_assert(sizeof(Unk_RippleValues) == 0x810 && sizeof(Unk_RippleFrame) == 0x840 &&
              sizeof(Unk_RippleMgr) == 0x1160, "ripple types");
// TU 1415.  sub_0c119a0 is declared above, sub_0c12330 and sub_0c12370 in unk/render.h.
void             sub_0c10ce0(Unk_RippleMgr* pMgr);                         // constructor
void             sub_0c10d70(Unk_RippleMgr* pMgr);                         // caller 0x40450: set up the grid
void             sub_0c10d90(Unk_RippleMgr* pMgr);                         // release the grid's resources
void             sub_0c10da0(Unk_RippleMgr* pMgr, const Unk_Vec4f* pPos, const Unk_Vec4f* pVel, int32_t kind,
                             uint32_t frames, uint32_t unread5, uint32_t unread6, float value);
void             sub_0c10df0(Unk_RippleMgr* pMgr, const float* pPos, const float* pVel, int32_t kind,
                             uint32_t frames, uint32_t unread5, uint32_t unread6, float value);
void             sub_0c115d0(Unk_RippleMgr* pMgr, uint32_t index, const Unk_Vec4f* pPos, float value);
void             sub_0c11ac0(Unk_RippleMgr* pMgr);                         // caller PreRenderFxWork
void             sub_0c12010(Unk_RippleMgr* pMgr, uint32_t count);         // random ripples
Unk_RippleFrame* sub_0c12110(Unk_RippleMgr* pMgr, bool create);            // frame block
void             sub_0c12200(Unk_RippleMgr* pMgr);                         // caller RenderFrameJob: ripple work
void             sub_0c12240(Unk_RippleMgr* pMgr);                         // reset (caller 0x6490e0)
void             sub_0c122a0(Unk_RippleMgr* pMgr);                         // caller PreProcessUpdate
void             sub_0c122b0(Unk_RippleMgr* pMgr);                         // empty (caller PreProcessUpdate)
void             sub_0c122c0(Unk_RippleMgr* pMgr);                         // caller RenderFrameJob (empty callee)
void             sub_0c122d0(void* pRipples, const Unk_RippleValues* pValues);             // set the override
void             sub_0c12300(void* pRipples, const Unk_Vec3f* pCenter);
void             sub_0c12380(void* pRipples, const Unk_Vec3f* pA, const Unk_Vec3f* pB, float value);
// TU 1459 (src/unsorted/tu_1459.cpp): the ripple grid, same prototypes as the definitions.
struct Unk_T1459RippleGrid;
void     sub_0c51000(Unk_T1459RippleGrid* p);
void     sub_0c51090(Unk_T1459RippleGrid* p, uint32_t n, float size);
void     sub_0c510e0(Unk_T1459RippleGrid* p, float size);
void     sub_0c51150(Unk_T1459RippleGrid* p);
void     sub_0c51160(Unk_T1459RippleGrid* p);
void     sub_0c51210(Unk_T1459RippleGrid* p, uint32_t count, uint8_t* pBlock);
void     sub_0c51390(Unk_T1459RippleGrid* p, const float* pos, bool skip, float unused, float value);
void     sub_0c51760(Unk_T1459RippleGrid* p, const float* a, const float* b, float value);
void     sub_0c51800(Unk_T1459RippleGrid* p);   // empty; 0xc122c0 passes pMgr+0x30
Unk_Vec4 sub_0c51810();
void     sub_0c518b0(Unk_T1459RippleGrid* p, const float* pos);
void     sub_0c52a30(Unk_T1459RippleGrid* p, uint8_t* pOut);
void     sub_0c52af0(Unk_T1459RippleGrid* p, uint8_t* pBlock);
void*    sub_0c52ba0(const Unk_T1459RippleGrid* p);
void     sub_0c52bc0(Unk_T1459RippleGrid* p, int32_t mode, float size);
// ---- end render-103 ----

#endif // UNK_NDLIB_FX_H
