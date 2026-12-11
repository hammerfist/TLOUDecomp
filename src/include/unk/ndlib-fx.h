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
void* sub_0b436b0(void** pAlloc, uint32_t size, void** ppGpu);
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
    virtual ~On();                                       // 0xa60260 / 0xa60270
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
void sub_0a35b40(U8* pFx, U32 charId, bool all, float value); // 0xa35b40 (all: every mask) [V 0xa35bc5]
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
                 float f, I32 e);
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

#endif // UNK_NDLIB_FX_H
