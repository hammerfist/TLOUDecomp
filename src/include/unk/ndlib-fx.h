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
    void  sub_0a38df0();                                       // empty
    void  sub_0a38e00();                                       // empty
    void  sub_0a38e10(Unk_GfxContext* pCtx);                   // render both lists, reset
    void  sub_0a38fa0(Unk_GfxContext* pCtx, const Unk_FxRect* pRects, I32 count, bool unused);
    void  sub_0a39230(Unk_GfxContext* pCtx);                   // bind each target of the set
    void  sub_0a392b0(float x0, float y0, float x1, float y1, float a);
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
void  sub_0abd6e0(U8* pTargets, Unk_GfxContext* pCtx, uint32_t set, void* b, void* c, void* d);   // bind target set
void  sub_0b309c0(Unk_GfxContext* pCtx, void* pSurface, U32 slot, U32 a);   // reads only dl of slot [V]                       // ndgi-orbis-device-context.cpp
// The callee never reads r8; the callers pass the target index there [V 0xa38779].
void  ClearRenderSurface(Unk_GfxContext* pCtx, void* pSurface, const void* pColor, U32 a, U32 index);
void  SetPsTextures(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* ppTextures);
// SetVsConstantBuffers: declared in unk/render.h.
void  SetPsConstantBuffers(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* ppBuffers);
void* RequestBlendState(void* pCache, bool a, bool b, U32 c, U32 d, U32 e, U32 f, U32 g, U32 h, I32 i);
void* sub_0b436b0(void** pAlloc, uint32_t size, void** ppGpu);
void  sub_0b437d0(void** pAlloc, Unk_GfxContext* pCtx, void* p, uint32_t size);
void  sub_0b4b920(Unk_GfxContext* pCtx, void* p, uint32_t a);
void  sub_0b4b980(Unk_GfxContext* pCtx, void* p);
// pBlendFactor: NULL here; ssr.cpp passes a pointer to four floats (1, 1, 1, 1) [V 0xb11f4e]
// (o55-rnd-4).  Arguments 3 and 4 are pointers (rdx defaulted with cmovne, rcx dereferenced as a
// dword by the device setter 0xb2f730) and 5 a byte [V 0xb4b850, 0xb4b8b8, 0xb4b8ad, 0xb2f7c7];
// signature corrected by render-1 (cached-device-context.cpp).
void  sub_0b4b840(Unk_GfxContext* pCtx, void* pBlendState, const float* pBlendFactor, const uint32_t* pMask,
                  uint8_t targetMask);
void  sub_0b90ea0(void* pQuad, Unk_GfxContext* pCtx, uint32_t a, uint32_t b, uint32_t c,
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

#endif // UNK_NDLIB_FX_H
