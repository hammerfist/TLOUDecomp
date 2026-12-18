// nd-game-object.cpp
//
// TU 818, 264 functions, 0x007dbfc0 .. 0x007eb550.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nd-game-object.cpp
//
// What it is: NdGameObject, the base game-object process (type record "NdGameObject",
// parent "NdLocatableObject", null factory = abstract), and its snapshot
// NdGameObjectSnapshot.  A game object owns a draw control (+0x148), anim control
// (+0x150), anim/skeleton data (+0x158), a composite physics body (+0x210), a nav-mesh
// blocker (+0x260), a nav-poly handle (+0x270), a platform control (+0x278), an embedded
// state-script action (+0x288), probe-tree weight controls (+0x2f8), a shimmer setting
// (+0x308) and audio resources (+0x2e8).  Most of the 201-slot vtable is introduced here
// (src/include/unk/game-object.h).
//
// Names with image evidence: the class names (type / state registration records) and the
// __FUNCTION__ strings listed on each function.  Everything else is sub_ / INFERRED.
// Shared declarations: src/include/unk/game-object.h (class NdGameObject, section TU 818).
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/bound-frame.h"
#include "unk/script.h"         // StringToStringId
#include "unk/state-script.h"   // Unk_SsAction (embedded at +0x288)
#include "unk/startup.h"        // sub_0c84610 / sub_0c84a70 (msg.cpp)
#include "unk/ndlib-util.h"     // Unk_BitStream
#include "unk/game-object.h"
#include "unk/msg.h"            // ScopedTempAllocator (wave 3, recon-obj-g)
#include "unk/nav.h"            // NavPolyHandle, sub_089a6e0 (nav-mesh manager)
#include "unk/spline.h"         // g_1643670, sub_0782a70 / sub_0782ba0 (catmull-rom-manager.cpp)
#include "unk/anim-layer.h"     // Unk_AttachSystem, sub_0a05da0 / sub_0a05dc0, sub_09d14d0, sub_09cb420/4d0/5f0, sub_09fa9e0

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nd-game-object.cpp";

// ---------------------------------------------------------------------------
// Callees outside this TU (roles from their use here; signatures provisional).
// ---------------------------------------------------------------------------
// NavPolyHandle, sub_08991d0 (nav-mesh-handle.cpp): unk/nav.h.  The object keeps the handle
// as a U64 (field_270).
void  sub_0883d70(void* pPoly, bool block);          // nav-mesh.cpp: block / unblock a poly [I]
// sub_089a6e0, Unk_FindNavMeshParams, g_1520860 (nav-mesh-mgr.cpp): unk/nav.h.
void  sub_0898520(void* pList, const void* value);                 // child list head init
Process* sub_0898540(U32* pList);                         // first child of the list (next at +0xa0)
void  sub_078aff0(void* p) __asm__("_Z11sub_078aff0P20Unk_CatmullRomHandle");                               // catmull-rom.cpp: spline object ctor
void  sub_0acd990(void* pDrawControl);                    // draw-control.cpp: destroy
void  sub_09d1650(void* p);                               // skel-table.cpp: release
extern U8 g_172ad80[];                                    // anim-data pool (anim-mgr.cpp)
void  sub_09ff1a0(void* pPool, void* p);                  // anim-mgr.cpp: free anim data
void  sub_08a15a0(void* pPlatform, NdGameObject* pOwner); // platform-control.cpp: release
// g_167b450: nav blocker manager object (unk/nav.h; passed by address)
void  sub_0887c50(void* pMgr, NdGameObject* pOwner, void* pBlocker); // nav-blocker-mgr.cpp: release
void  DestroyCompositeBody(void* pBody);                  // 0x91c7d0 [N: DB name]
void  sub_091a310(void* pBody);                           // composite-body.cpp: destructor
void  sub_08e4280(U32 handle);                            // havok-base.cpp: release handle
void  sub_07fe060(void* p, NdGameObject* pOwner);         // release (TU of 0x7fe060)
extern void* g_1961b78;                                   // g_pProbeTreeWeightControlManager [N: assert text]
void  sub_0b22a30(void* pMgr, void* pControl);            // probetree-weight-control.cpp: free
extern U8 g_1622210[];                                    // audio resource manager (arm.cpp)
I32   sub_0723d70(void* pMgr, U64 ticket) __asm__("_Z11sub_0723d70P11Unk_1622210m");                   // arm.cpp: release
U32   sub_0be8610(U32 seed, const char* str, bool flag);  // tu_1381.cpp: string id from seed
extern I32 g_15206c0;                                     // running suffix counter

// ---------------------------------------------------------------------------
// Local helpers.
// ---------------------------------------------------------------------------
static inline NdGameObject* AsGameObject(Process* p)
{
    return (p && Unk_TypeRecordIsA(p->field_38, g_1646278)) ? (NdGameObject*)p : NULL;
}

static inline NdGameObjectSnapshot* AsGameObjectSnapshot(ProcessSnapshot* p)
{
    return (p && Unk_TypeRecordIsA(p->m_pTypeRecord, g_1646308)) ? (NdGameObjectSnapshot*)p : NULL;
}

// INFERRED: inline header helper (also inlined in the destructor): release the nav poly
// the object blocks.
static inline void ReleaseNavPoly(U64* pHandle)
{
    if (void* pPoly = sub_08991d0((const NavPolyHandle*)pHandle)) {
        sub_0883d70(pPoly, false);
        *(NavPolyHandle*)pHandle = NavPolyHandle(NULL);
    }
}

// ===========================================================================
// Type factory, checked casts
// ===========================================================================

// @func 0x007dbfc0 sym=_ZL24NdGameObject_TypeFactoryPvS_
// Name: DB 'NdGameObject::$TypeFactory' [string-evidence]; abstract: returns NULL.
__attribute__((used)) static void* NdGameObject_TypeFactory(void* a, void* b)
{
    (void)a;
    (void)b;
    return NULL;
}

// @func 0x007dbfd0
// Checked downcast to NdGameObject (type record g_1646278).
NdGameObject* sub_07dbfd0(Process* p)
{
    NdGameObject* r = NULL;
    if (p && Unk_TypeRecordIsA(p->field_38, g_1646278))
        r = (NdGameObject*)p;
    return r;
}

// @func 0x007dc010
// Same body as 0x7dbfd0 (INFERRED: the const overload).
const NdGameObject* sub_07dc010(const Process* p)
{
    const NdGameObject* r = NULL;
    if (p && Unk_TypeRecordIsA(p->field_38, g_1646278))
        r = (const NdGameObject*)p;
    return r;
}

// ===========================================================================
// Construction / destruction
// ===========================================================================

// @func 0x007dc050
NdGameObject::NdGameObject()
{
    const __m128 fltMax = _mm_set1_ps(3.4028234663852886e+38f);
    field_13c = 4;
    field_140 = 1;
    field_148 = NULL;
    field_150 = NULL;
    field_158 = NULL;
    field_160 = NULL;
    field_168 = NULL;
    field_170 = NULL;
    field_178 = 0xff;
    field_180 = 0;
    field_188 = 0;
    field_190 = 0;
    field_194 = 0;
    field_198 = NULL;
    field_1a0 = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
    field_1d0 = 0xffffffff;
    field_20c = 0;
    field_210 = NULL;
    field_1e0[0] = field_1e0[1] = field_1e0[2] = field_1e0[3] = 0;
    field_220 = fltMax;
    field_230 = _mm_setzero_ps();
    field_240 = fltMax;
    field_250 = _mm_setzero_ps();
    field_260 = NULL;
    field_268 = 0;
    field_270 = 0;
    field_278 = NULL;
    sub_0898520(&field_280, 0);
    sub_076e9c0((Unk_SsAction*)field_288);
    sub_078aff0(field_2b0);
    field_2c0 = 0;
    field_2c8 = NULL;
    field_2d8 = 0;
    field_2e0 = 0;
    field_2e8 = NULL;
    field_2f0 = 0x20;
    field_2f8 = NULL;
    field_300 = 0;
    field_308 = NULL;
    field_310 = 0xffffffff;
    field_314 = 0;
    field_318 = NULL;
    field_3b0 = NULL;
    field_144 = 0;
    field_338 = field_340 = field_348 = 0;
    field_350 = field_354 = 0;
    field_358 = field_360 = field_368 = field_370 = 0;
    vf_3a8();
}

// @func 0x007dc210
U32 NdGameObject::vf_80()
{
    return 0x18;
}

// @func 0x007dc720
// INFERRED: send "go Die" (vf_50) to every attached child when the object came from a
// spawner whose +0x58 is set; collects up to 256 children first (list through +0xa0).
void sub_07dc720(NdGameObject* pObj)
{
    void* pSpawner = (void*)pObj->vf_138();
    if (!pSpawner || !*(void**)((U8*)pSpawner + 0x58))
        return;
    Process* p = sub_0898540(&pObj->field_280);
    if (!p)
        return;
    Process* list[256];
    U32 n = 0;
    do {
        if (n <= 0xff)
            list[n++] = p;
        p = *(Process**)((U8*)p + 0xa0);
    } while (p);
    for (U32 i = 0; i < n; i++)
        list[i]->vf_50();
}

// @func 0x007dc7b0
// Body named by the assert __FUNCTION__ 'FreeProbeTreeWeightControls' (inlined in the
// destructor too); not recorded as the name (the string may belong to an inlined callee).
void sub_07dc7b0(NdGameObject* pObj)
{
    void* pControl = pObj->field_2f8;
    if (pControl && !g_1961b78)
        RECON_ASSERT_FAIL("currControl == NULL || g_pProbeTreeWeightControlManager != NULL",
                          s_file, "FreeProbeTreeWeightControls", "", 0x1b0e);
    while (pControl) {
        void* pNext = *(void**)((U8*)pControl + 0x10);
        sub_0b22a30(g_1961b78, pControl);
        pControl = pNext;
    }
    pObj->field_2f8 = NULL;
}

// @func 0x007dc220 sym=_ZN12NdGameObjectD2Ev
// @func 0x007dc850 sym=_ZN12NdGameObjectD0Ev
NdGameObject::~NdGameObject()
{
    ReleaseNavPoly(&field_270);
    sub_07dc720(this);
    if (field_148) {
        sub_0acd990(field_148);
        field_148 = NULL;
    }
    if (field_158) {
        if (void* p = *(void**)((U8*)field_158 + 0x98))
            sub_09d1650(p);
        sub_09d1650(*(void**)((U8*)field_158 + 0x18));
        sub_09ff1a0(g_172ad80, field_158);
        field_158 = NULL;
    }
    if (field_278) {
        sub_08a15a0(field_278, this);
        field_278 = NULL;
    }
    if (field_260) {
        sub_0887c50(&g_167b450, this, field_260);
        field_260 = NULL;
    }
    if (field_210) {
        DestroyCompositeBody(field_210);
        if (void* pBody = field_210) {
            sub_091a310(pBody);
            operator delete(pBody);
        }
        field_210 = NULL;
    }
    sub_08e4280(field_20c);
    if (field_2c8) {
        sub_07fe060(field_2c8, this);
        field_2c8 = NULL;
    }
    sub_07dc7b0(this);
    if (void** pRes = field_2e8) {
        for (int i = 0; i < 8; i++) {
            if (field_2e8[i]) {
                sub_0723d70(g_1622210, (U64)field_2e8[i]);
                field_2e8[i] = NULL;
            }
        }
        (void)pRes;
    }
}

// @func 0x007dc5c0
// INFERRED: block (b) / unblock the nav poly under the object.  Releases the current poly,
// then (b) looks up the poly at the world position and blocks it when the closest point
// lies within 0.35 m horizontally.
void sub_07dc5c0(NdGameObject* pObj, bool b)
{
    ReleaseNavPoly(&pObj->field_270);
    if (!b)
        return;
    Unk_FindNavMeshParams q;
    q.field_1c = 0;
    q.m_pPoly = NULL;
    q.m_pMesh = NULL;
    Locator loc = pObj->m_boundFrame.GetLocatorWs();
    q.m_pos = loc.m_pos;
    q.m_radius = 0.35f;
    q.m_yThreshold = 1.0f;
    q.m_bindSpawnerId = pObj->m_bindSpawnerId;
    sub_089a6e0(g_1520860, &q);
    Unk_NavPoly* pPoly = q.m_pPoly;
    if (!pPoly)
        return;
    // xz distance: rsqrt estimate with one Newton step, zero below FLT_MIN [V]
    __m128 d = _mm_sub_ps(q.m_nearestPos.m, q.m_pos.m);
    d = _mm_mul_ps(d, d);
    __m128 len2 = _mm_add_ps(_mm_permute_ps(d, 0), _mm_permute_ps(d, 0xaa));
    __m128 r = _mm_rsqrt_ps(len2);
    __m128 h = _mm_mul_ps(r, _mm_set1_ps(0.5f));
    __m128 e = _mm_add_ps(_mm_mul_ps(_mm_mul_ps(r, r), len2), _mm_set1_ps(-1.0f));
    r = _mm_add_ps(r, _mm_mul_ps(h, _mm_sub_ps(_mm_setzero_ps(), e)));
    __m128 len = _mm_and_ps(_mm_mul_ps(len2, r), _mm_cmple_ps(_mm_set1_ps(1.1754943508222875e-38f), len2));
    if (_mm_cvtss_f32(len) < 0.35f) {
        sub_0883d70(pPoly, true);
        *(NavPolyHandle*)&pObj->field_270 = NavPolyHandle(pPoly);
    }
}

// ===========================================================================
// NdGameObjectSnapshot
// ===========================================================================

NdGameObjectSnapshot::NdGameObjectSnapshot(Process* pOwner)
    : NdLocatableSnapshot(pOwner, StringToStringId("NdGameObjectSnapshot", true))
{
    field_d0 = _mm_setzero_ps();
    field_e0 = 0;
    field_f0 = _mm_setzero_ps();
    field_100 = 0;
    field_104 = 0;
    field_108 = NULL;
    field_118 = NULL;
}

// @func 0x007dc870 sym=_ZL32NdGameObjectSnapshot_TypeFactoryPvS_
// Name: DB 'NdGameObjectSnapshot::$TypeFactory' [string-evidence].
__attribute__((used)) static void* NdGameObjectSnapshot_TypeFactory(void* a, void* b)
{
    if (b == NULL)
        b = operator new(sizeof(NdGameObjectSnapshot));
    return new (b) NdGameObjectSnapshot((Process*)a);
}

// @func 0x007dc940
// INFERRED: create the snapshot of a game object through the type record.
ProcessSnapshot* sub_07dc940(NdGameObject* pObj)
{
    return (ProcessSnapshot*)sub_0bebbc0((Unk_TypeRecord*)g_1646308, pObj, NULL);
}

// @func 0x007dc960
// Type record of NdGameObjectSnapshot.
void* sub_07dc960()
{
    return g_1646308;
}

// @func 0x007dc970
// Checked downcast to NdGameObjectSnapshot.
NdGameObjectSnapshot* sub_07dc970(ProcessSnapshot* p)
{
    NdGameObjectSnapshot* r = NULL;
    if (p && Unk_TypeRecordIsA(p->m_pTypeRecord, g_1646308))
        r = (NdGameObjectSnapshot*)p;
    return r;
}

// @func 0x007dc9b0
// Same body (INFERRED: const overload).
const NdGameObjectSnapshot* sub_07dc9b0(const ProcessSnapshot* p)
{
    const NdGameObjectSnapshot* r = NULL;
    if (p && Unk_TypeRecordIsA(p->m_pTypeRecord, g_1646308))
        r = (const NdGameObjectSnapshot*)p;
    return r;
}

// @func 0x007dc9f0
ProcessSnapshot* NdGameObject::vf_170()
{
    return (ProcessSnapshot*)sub_0bebbc0((Unk_TypeRecord*)g_1646308, this, NULL);
}

// @func 0x007dca10
U32 NdGameObjectSnapshot::vf_00(Process* pOwner)
{
    if (NdGameObject* pObj = AsGameObject(pOwner)) {
        // Slots +0x270, +0x260 and +0x4b8 [V: call [rax+0x270] / [rax+0x260] / [rax+0x4b8]].
        field_104 = pObj->vf_270();
        field_108 = pObj->field_260;
        field_118 = pObj->field_158;
        field_e0 = pObj->vf_260();
        field_120 = pObj->vf_4b8();
    }
    return ProcessSnapshot::vf_00(pOwner);
}

// @func 0x007dcab0
// INFERRED: anim/skeleton data of the object.
void* sub_07dcab0(NdGameObject* pObj)
{
    return pObj->field_158;
}

// @func 0x007dcac0
// Assert text 'pSnapshot' in 'RefreshSnapshot' [N].
void NdGameObject::RefreshSnapshot(ProcessSnapshot* pSnapshot)
{
    NdGameObjectSnapshot* s;
    if (pSnapshot) {
        s = AsGameObjectSnapshot(pSnapshot);
    } else {
        RECON_ASSERT_FAIL("pSnapshot", s_file, "RefreshSnapshot", "", 0x144);
        s = NULL;
    }
    s->field_100 = field_178;
    if (field_158) {
        s->field_d0 = *(Unk_Vec4*)(*(U8**)((U8*)field_158 + 0xf0) + 0x20);
    } else {
        Locator loc = m_boundFrame.GetLocatorWs();
        s->field_d0 = _mm_blend_ps(loc.m_pos.m, _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f), 8);
    }
    s->field_f0 = field_230;
    s->field_110 = field_144;
    s->field_128 = field_150 != NULL;
    NdLocatableObject::RefreshSnapshot(pSnapshot);
}

// @func 0x007dcbe0
// Bounding sphere of the object (xyz centre, w radius) from the anim data [I].
Unk_Vec4 sub_07dcbe0(NdGameObject* pObj)
{
    return *(Unk_Vec4*)(*(U8**)((U8*)pObj->field_158 + 0xf0) + 0x20);
}

// @func 0x007dcc00
// INFERRED: anim control of the object (+0x150).
void* sub_07dcc00(NdGameObject* pObj)
{
    return pObj->field_150;
}

// @func 0x007dcc10
// INFERRED: unique id "<base>-<n>": appends "-%d" of a running counter to the string id.
U32 sub_07dcc10(U32 baseId, I32* pIndexOut)
{
    char buf[16];
    I32 n = g_15206c0;
    g_15206c0 = n + 1;
    *pIndexOut = n;
    sprintf(buf, "-%d", n);
    return sub_0be8610(baseId, buf, true);
}

// ===========================================================================
// Draw control helpers.  The draw control (+0x148, draw-control.cpp) holds an array of
// 0x210-byte mesh entries (+0x18) and their count (+0x20); an entry holds up to 16
// 0x20-byte instance slots (instance pointer first) and their count in byte +0x205
// (same layout as described in look-utils.cpp) [V].
// ===========================================================================
struct Unk_GoMeshInstSlot { void* m_pInst; U8 pad_08[0x18]; };
struct Unk_GoMeshEntry
{
    Unk_GoMeshInstSlot m_inst[16];   // +0x000
    U32                field_200;    // +0x200 RGBA8 (look-utils.cpp)
    U8                 field_204;    // +0x204 enabled (look-utils.cpp)
    U8                 m_numInst;    // +0x205 [V]
    U8                 pad_206[10];
};
struct Unk_GoDrawControl
{
    U8               pad_00[0x18];
    Unk_GoMeshEntry* m_pEntries;     // +0x18 [V]
    U32              m_numEntries;   // +0x20 [V]
};

void  sub_0acf4e0(Unk_GoDrawControl* pDc);                              // draw-control.cpp
void  sub_0afc1b0(void* pInst, const Unk_Vec4* pValue);                  // instance: set vector param [I]
bool  sub_0afc910(void* pInst);                                          // instance ready [I]
bool  sub_0afcdb0(void* pInst, U32 index, const Unk_Vec4* pValue);       // instance: set vector param [I]
bool  sub_0afcba0(void* pInst, U32 a, U32 b, float value);              // instance: set float param [I]
bool  sub_08a0420(U64 spawner);                                         // TU of 0x8a0420: spawner test [I]
void  sub_07e7310(NdGameObject* pObj, U32 a, bool b, I32 c);            // this TU
bool  sub_08e1c40();                                                    // havok-base.cpp [I]
void  sub_0909880(void* p);                                             // per rigid body (0x120 bytes) [I]
extern I32 g_15206bc;                                                   // debug override (< 0: use the object flag)
extern const float g_1121244[2];                                        // { FLT_MAX, 1.0 }

// Typed calls of Unk_ProcessSpawnInfo getter slots that process.h declares without
// parameters (slot +0x20: int getter (key, pDefault) [V: 0x7deeb9]).
static inline I32 InfoGetI32(Unk_ProcessSpawnInfo* pInfo, StringId32 key, const I32* pDef)
{
    typedef I32 (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const I32*);
    return ((Fn)(*(void***)pInfo)[0x20 / 8])(pInfo, key, pDef);
}

// @func 0x007dea80
// INFERRED: set field_2c8 (released by sub_07fe060 in the destructor).
void sub_07dea80(NdGameObject* pObj, void* p)
{
    pObj->field_2c8 = p;
}

// @func 0x007dea90
// INFERRED: anim / skeleton data (field_158); same body as sub_07dcab0.
void* sub_07dea90(Process* pObj)
{
    return ((NdGameObject*)pObj)->field_158;
}

// @func 0x007deaa0
// INFERRED: store a vector (+0x380) and push it to every mesh instance of the draw control.
void sub_07deaa0(NdGameObject* pObj, const Unk_Vec4* pValue)
{
    Unk_GoDrawControl* pDc = (Unk_GoDrawControl*)pObj->field_148;
    if (!pDc)
        return;
    pObj->field_380 = *pValue;
    sub_0acf4e0(pDc);
    I32 n = (I32)pDc->m_numEntries;
    for (I32 i = 0; i < n; i++) {
        Unk_GoMeshEntry* e = &pDc->m_pEntries[i];
        for (I64 j = 0; j < e->m_numInst; j++) {
            if (e->m_inst[j].m_pInst)
                sub_0afc1b0(e->m_inst[j].m_pInst, pValue);
        }
    }
}

// @func 0x007deb60
// Slot +0x1e0: asks the given object for key 0x39769c80 through its slot +0x10 with a
// zero default.  UNRESOLVED: the original returns that value (eax); the frozen slot
// signature is void, so it is dropped here.
void NdGameObject::vf_1e0(U64 a1)
{
    struct Unk_KeyQuery { virtual void vf_00(); virtual void vf_08(); virtual U32 vf_10(StringId32 key, const U32* pDef); };
    Unk_KeyQuery* p = (Unk_KeyQuery*)a1;
    if (p) {
        U32 def = 0;
        p->vf_10(0x39769c80, &def);
    }
}

// @func 0x007deba0
U32 NdGameObject::vf_4c8()
{
    return 0xffffffff;
}

// @func 0x007dee60
// INFERRED: read the spawn options (keys 0xf8256afd bool, 0xf21a191d int, 0x819d335d bool);
// with a qualifying spawner set up via sub_07e7310 and flag 0x2000; with flag 0x2000
// reparent to the platform tree (when the bucket is >= 3) and run sub_0909880 on every
// rigid body of the composite body.
void sub_07dee60(NdGameObject* pObj, Unk_ProcessSpawnInfo* pInfo)
{
    if (sub_08a0420(pObj->vf_138())) {
        char d = 0;
        char b = pInfo->vf_08(0xf8256afd, &d);
        I32 di = 0;
        I32 v = InfoGetI32(pInfo, 0xf21a191d, &di);
        bool x = true;
        if (!b)
            x = (bool)pObj->vf_548();
        sub_07e7310(pObj, 0, x, v);
        pObj->field_144b[1] |= 0x20;
    }
    char d2 = 0;
    char b2 = pInfo->vf_08(0x819d335d, &d2);
    U32 flags = pObj->field_144;
    if (b2) {
        flags |= 0x2000;
        pObj->field_144 = flags;
    }
    if (!(flags & 0x2000))
        return;
    if ((I32)sub_0a7a0e0(&g_1769bb0, pObj) >= 3)
        pObj->ChangeParentProcess(g_1769bb0.field_b8);
    U8* pBody = (U8*)pObj->field_210;
    if (pBody && !sub_08e1c40() && *(U32*)(pBody + 0x10)) {
        for (U32 i = 0; i < *(U32*)(pBody + 0x10); i++)
            sub_0909880(*(U8**)(pBody + 0x48) + (U64)i * 0x120);
    }
}

// @func 0x007defa0
// INFERRED: apply the "visible" state: flag 0x200000 (or the debug override g_15206bc)
// into flag 0x100000 and push FLT_MAX / 1.0 into every mesh instance (float param 0/1);
// an instance that is not ready defers the work to slot +0x640.
void sub_07defa0(NdGameObject* pObj)
{
    U32 flags = pObj->field_144;
    if (!(flags & 0x80000))
        return;
    U32 want = (flags >> 21) & 1;
    if (g_15206bc >= 0)
        want = g_15206bc;
    U32 on = want != 0;
    if (on == ((flags >> 20) & 1))
        return;
    pObj->field_144 = (flags & 0xffefffff) | (on << 20);
    Unk_GoDrawControl* pDc = (Unk_GoDrawControl*)pObj->field_148;
    if (!pDc || !pDc->m_numEntries)
        return;
    float value = g_1121244[want != 0];
    for (U32 i = 0; i < pDc->m_numEntries; i++) {
        Unk_GoMeshEntry* e = &pDc->m_pEntries[i];
        for (U32 j = 0; j < e->m_numInst; j++) {
            void* pInst = e->m_inst[j].m_pInst;
            if (!pInst || !sub_0afc910(pInst)) {
                pObj->vf_640();
                return;
            }
            if (!sub_0afcba0(pInst, 0, 1, value))
                return;
        }
    }
}

// ===========================================================================
// Shimmer setting (+0x308 reference, +0x320 enabled, +0x324 intensity)
// ===========================================================================
struct Unk_GoSettingRef          // layout of NdGameObject +0x308..+0x31f [V]
{
    void* m_p;        // +0x00 resolved setting
    U32   m_gen;      // +0x08 generation of the owner when resolved
    U32   m_id;       // +0x0c setting id
    void* m_pOwner;   // +0x10 owner (generation at +0x58)
};
void sub_002e8f0(Unk_GoSettingRef* pRef) __asm__("_Z11sub_002e8f0P17Unk_ScriptPointer");   // vox.cpp: resolve a setting reference [I]

// INFERRED: inline accessor (resolves again when the owner's generation changed).
static inline void* GetSetting(Unk_GoSettingRef* r)
{
    if (r->m_id == 0)
        r->m_p = NULL;
    else if (!(r->m_pOwner && r->m_gen == *(U32*)((U8*)r->m_pOwner + 0x58)))
        sub_002e8f0(r);
    return r->m_p;
}

// @func 0x007dde20
// INFERRED: select the shimmer setting by id (0 = none); message
// "Shimmer setting was not found[%s]!!" [string] when it does not resolve; `apply`
// calls slot +0x288.
void sub_07dde20(NdGameObject* pObj, U32 id, bool apply)
{
    if (pObj->field_314 == id)
        return;
    Unk_GoSettingRef* ref = (Unk_GoSettingRef*)&pObj->field_308;
    if (id) {
        Unk_GoSettingRef r;
        r.m_p = NULL;
        r.m_gen = 0xffffffff;
        r.m_id = id;
        r.m_pOwner = NULL;
        sub_002e8f0(&r);
        *ref = r;
        if (GetSetting(ref)) {
            pObj->field_320 = 1;
            if (apply)
                pObj->vf_288();
            return;
        }
        sub_0c84610(6);
        sub_0c84a70("Shimmer setting was not found[%s]!!\n", "");
    } else {
        Unk_GoSettingRef r;
        r.m_p = NULL;
        r.m_gen = 0xffffffff;
        r.m_id = 0;
        r.m_pOwner = NULL;
        sub_002e8f0(&r);
        *ref = r;
        pObj->field_320 = 0;
    }
}

// @func 0x007ddf80
// Shimmer intensity (role from the script native that calls it, nd-script-funcs.cpp).
// Zero clears the four shimmer parameters of every ready mesh instance.
void sub_07ddf80(NdGameObject* pObj, float intensity)
{
    pObj->field_324 = intensity;
    if (intensity != 0.0f)
        return;
    if (!GetSetting((Unk_GoSettingRef*)&pObj->field_308))
        return;
    Unk_GoDrawControl* pDc = (Unk_GoDrawControl*)pObj->field_148;
    if (!pDc || !pDc->m_numEntries)
        return;
    for (U32 i = 0; i < pDc->m_numEntries; i++) {
        Unk_GoMeshEntry* e = &pDc->m_pEntries[i];
        for (U32 j = 0; j < e->m_numInst; j++) {
            void* pInst = e->m_inst[j].m_pInst;
            if (pInst && sub_0afc910(pInst)) {
                for (U32 k = 0; k < 4; k++) {
                    Unk_Vec4 zero = _mm_setzero_ps();
                    sub_0afcdb0(e->m_inst[j].m_pInst, k, &zero);
                }
            }
        }
    }
}

// ===========================================================================
// Joints, physics body, script instance, events
// ===========================================================================
I16   sub_09c78a0(void* pAnimData, StringId32 jointId);       // anim: joint index (< 0: none)
void  sub_09c7650(void* pAnimData, U32 mode);                 // anim [I]
void  sub_0922720(void* pBody, U32 a, I32 joint, U32 d);      // composite-body.cpp [I]
void  sub_0922520(void* pBody, bool a, I32 joint);            // composite-body.cpp [I]
void  sub_0922620(void* pBody, bool a, I32 joint);            // composite-body.cpp [I]
void  sub_0920610(void* pBody);                               // composite-body.cpp [I]
void  sub_0947be0(void* pRigidBody, void* p, const Unk_Vec4* pV, bool a, bool b, float f); // rigid body (0x120) [I]
void  sub_0947cb0(void* pRigidBody, void* p, const Unk_Vec4* pV);                         // rigid body [I]
bool  IsAsyncUpdateEnabled(void* pAnimControl, U32 mask);    // 0x9f8810 [N: DB name]
void  sub_07e2fb0(NdGameObject* pObj);                        // this TU
void  sub_07684a0(SsInstance* self, Unk_Event* pEvent, bool immediate);   // ss-instance.cpp
bool  sub_0768760(SsInstance* self);                                       // ss-instance.cpp: go to the initial state
Process* sub_0a77060(Process* pOwner, const Unk_Vec4* pPos, const char* pMessage, float timeout); // tu_1216.cpp ProcessError3d

// Joint description passed to 0x7e0060 / 0x7e0180 / 0x7e01f0: joint id at +0x28,
// a signed 16-bit count at +0x428 [V].
static inline StringId32 JointDescId(const void* p) { return *(const StringId32*)((const U8*)p + 0x28); }
static inline I16        JointDescCount(const void* p) { return *(const I16*)((const U8*)p + 0x428); }

// @func 0x007e0050
// Draw control of the object (role from nd-script-funcs.cpp: mesh set).
void* sub_07e0050(Process* pObj)
{
    return ((NdGameObject*)pObj)->field_148;
}

// @func 0x007e0060
// INFERRED: apply `a` to the composite body at the described joint, or to the whole
// object through slot +0x390 when there is no joint / body.
void sub_07e0060(NdGameObject* pObj, U32 a, const void* pJoint)
{
    if (JointDescCount(pJoint) > 0 && pObj->field_210 && JointDescId(pJoint)) {
        if (!pObj->field_158)
            return;
        I16 j = sub_09c78a0(pObj->field_158, JointDescId(pJoint));
        if (j < 0)
            return;
        sub_0922720(pObj->field_210, a, j, 0);
        return;
    }
    pObj->vf_390(a);
}

// @func 0x007e00e0
// Joint index of a joint id, < 0 when absent (role from its script callers).
I32 sub_07e00e0(Process* pObj, StringId32 jointId)
{
    void* pAnim = ((NdGameObject*)pObj)->field_158;
    if (!pAnim)
        return -1;
    return sub_09c78a0(pAnim, jointId);
}

// @func 0x007e0100
// Enable / disable the nav blocker (role from the script natives); keeps bit 0x20 of
// +0x2f0 and refreshes through sub_07e2fb0 unless async update (0x20) is enabled.
void sub_07e0100(NdGameObject* pObj, bool b)
{
    U16 w = *(U16*)&pObj->field_2f0;
    w = ((U16)b << 5) | (w & 0xffdf);
    *(U16*)&pObj->field_2f0 = w;
    if (b && !pObj->field_260)
        return;
    if (!pObj->field_150) {
        *(U16*)&pObj->field_2f0 = w | 0x40;
    } else {
        bool async = IsAsyncUpdateEnabled(pObj->field_150, 0x20);
        pObj->field_2f0 |= 0x40;
        if (async)
            return;
    }
    sub_07e2fb0(pObj);
}

// @func 0x007e0180
// INFERRED: composite-body call (sub_0922520) for the described joint (-1: whole body).
void sub_07e0180(NdGameObject* pObj, bool a, const void* pJoint)
{
    if (!pObj->field_210)
        return;
    I32 j = -1;
    if (JointDescCount(pJoint) > 0 && JointDescId(pJoint)) {
        if (!pObj->field_158)
            return;
        I16 k = sub_09c78a0(pObj->field_158, JointDescId(pJoint));
        if (k < 0)
            return;
        j = k;
    }
    sub_0922520(pObj->field_210, a, j);
}

// @func 0x007e01f0
// Same shape as 0x7e0180 with sub_0922620.
void sub_07e01f0(NdGameObject* pObj, bool a, const void* pJoint)
{
    if (!pObj->field_210)
        return;
    I32 j = -1;
    if (JointDescCount(pJoint) > 0 && JointDescId(pJoint)) {
        if (!pObj->field_158)
            return;
        I16 k = sub_09c78a0(pObj->field_158, JointDescId(pJoint));
        if (k < 0)
            return;
        j = k;
    }
    sub_0922620(pObj->field_210, a, j);
}

// @func 0x007e0260
// INFERRED: apply (splat(f0), p, f1, a, b) to every rigid body of the composite body.
void sub_07e0260(NdGameObject* pObj, float f0, void* p, float f1, bool a, bool b)
{
    U8* pBody = (U8*)pObj->field_210;
    if (!pBody || !*(U32*)(pBody + 0x10))
        return;
    __m128 v = _mm_set1_ps(f0);
    for (U64 i = 0; i < *(U32*)(pBody + 0x10); i++) {
        Unk_Vec4 t = v;
        sub_0947be0(*(U8**)(pBody + 0x48) + i * 0x120, p, &t, a, b, f1);
    }
}

// @func 0x007e0300
// INFERRED: apply (p, splat(f)) to every rigid body of the composite body.
void sub_07e0300(NdGameObject* pObj, float f, void* p)
{
    U8* pBody = (U8*)pObj->field_210;
    if (!pBody || !*(U32*)(pBody + 0x10))
        return;
    __m128 v = _mm_set1_ps(f);
    for (U64 i = 0; i < *(U32*)(pBody + 0x10); i++) {
        Unk_Vec4 t = v;
        sub_0947cb0(*(U8**)(pBody + 0x48) + i * 0x120, p, &t);
    }
}

struct Unk_GoEventFwd { Unk_Event* m_pEvent; bool m_immediate; };

// @func 0x007e0400
// Walk callback of NdGameObject::vf_c0: forwards the event to child processes whose type
// id is 0xc013a7cd (INFERRED: SsProcess, SsInstance at +0xc8 as in SsProcess).
static bool sub_07e0400(Process* p, void* pData)
{
    if (p->field_30 == 0xc013a7cd) {
        Unk_GoEventFwd* f = (Unk_GoEventFwd*)pData;
        sub_07684a0((SsInstance*)((U8*)p + 0xc8), f->m_pEvent, f->m_immediate);
    }
    return true;
}

// @func 0x007e0380
// Event dispatch: the script instance (field_198) first, then state-script child
// processes (unless m_flags 0x2), then Process::vf_c0.
void NdGameObject::vf_c0(Unk_Event* pEvent, bool a2)
{
    if (field_198 && !(m_flags & 2))
        sub_07684a0((SsInstance*)field_198, pEvent, a2);
    if (!(m_flags & 2)) {
        Unk_GoEventFwd f;
        f.m_pEvent = pEvent;
        f.m_immediate = a2;
        sub_0a7a750(&g_1769bb0, this, sub_07e0400, &f);
    }
    Process::vf_c0(pEvent, a2);
}

// @func 0x007e0430
// Failure message ('NdGameObject::ProcessDispatchError: (type %s) unable to spawn
// ProcessError.' [string]): marks the spawner (+0x50 |= 0x20), clears anim-control
// flags, prints "<name> pkg '': <msg>", spawns a ProcessError 0.1 m above the object and
// kills the tree.
void NdGameObject::vf_168(const char* pMessage)
{
    if (void* pSpawner = (void*)vf_138())
        *((U8*)pSpawner + 0x50) |= 0x20;
    if (field_150)
        **(U16**)((U8*)field_150 + 0x18) &= 0xffc7;
    vf_260();
    char buf[0x200];
    sprintf(buf, "%s%s%s%s: %s\n", vf_30(), " pkg '", "", "'", pMessage);
    sub_0c84610(6);
    sub_0c84a70(buf);
    Unk_Vec4 pos = _mm_add_ps(m_boundFrame.GetLocatorWs().m_pos.m, _mm_set_ps(0.1f, 0.0f, 0.1f, 0.0f));
    if (!sub_0a77060(this, &pos, buf, 0.0f)) {
        sub_0c84610(6);
        sub_0c84a70("NdGameObject::ProcessDispatchError: (type %s) unable to spawn ProcessError.\n", field_28);
    }
    sub_0a7f5b0(this);
}

// @func 0x007e0540
// GoToInitialScriptState [N: __FUNCTION__ string]; asserts 'm_pScriptInst' and
// 'IsScriptUpdateEnabled()' (m_flags 0x200000).
void NdGameObject::vf_1d8()
{
    if (field_170)
        ((Unk_Targetable*)field_170)->sub_07b0c60(field_168);
    if (!field_198)
        RECON_ASSERT_FAIL("m_pScriptInst", s_file, "GoToInitialScriptState", "", 0x541);
    if (!(m_flags & 0x200000))
        RECON_ASSERT_FAIL("IsScriptUpdateEnabled()", s_file, "GoToInitialScriptState", "", 0x542);
    sub_0768760((SsInstance*)field_198);
}

// @func 0x007e05f0
// INFERRED: attach system of the object (+0x168).
void* sub_07e05f0(Process* pObj)
{
    return ((NdGameObject*)pObj)->field_168;
}

// @func 0x007e0830
// INFERRED: `mode` is passed through to sub_09c7650 in esi untouched [V].
void sub_07e0830(NdGameObject* pObj, U32 mode)
{
    sub_09c7650(pObj->field_158, mode);
    if (pObj->field_210)
        sub_0920610(pObj->field_210);
}

// ===========================================================================
// Animation enable / disable, platform, look / skeleton
// ===========================================================================
extern U8 g_1524c08[];                                        // debug options (byte +1)
void  sub_09ff2d0(void* pPool, void* pAnimData, U32 a);       // anim-mgr.cpp [I]
void  sub_09ff3b0(void* pPool, void* pAnimData, U32 a);       // anim-mgr.cpp [I]
void  sub_09ff4a0(void* pPool, void* pAnimData);              // anim-mgr.cpp [I]
void  sub_0920650(struct Unk_CompositeBodyData* pBody, bool enable);                        // composite-body.cpp [I]
void* sub_0bee120(U32 lookId);                                // look record (+4 skeleton name id) [I]
void  sub_08453c0(void* p);                                   // destructor of the +0x180 object [I]
void  sub_0764790(SsInstance* p);                             // ss-instance.cpp: destroy [I]
void  sub_0ad2480(void* pDrawControl);                        // draw-control.cpp [I]
void* sub_09fab20(void* pAnimControl, StringId32 layer);      // anim control: layer [I]
U32   sub_09cd890(void* pLayer);                              // [I]
void* sub_09b5ee0(void* pLayer) __asm__("_Z11sub_09b5ee0PK19Unk_AnimSimpleLayer");                              // [I]
void* sub_09fbd30(void* pLayer);                              // [I]
void* sub_0a06150(void* p, U32 id);                           // [I]
void* sub_09d96f0(void* p);                                   // anim (+0x2c id) [I]

// @func 0x007e10a0
// INFERRED: set (when allowed) or clear the 0x100 flag of the anim data and notify the
// anim manager.
void sub_07e10a0(NdGameObject* pObj)
{
    if (!g_1524c08[1] && !(pObj->field_144 & 0x800000) && pObj->vf_338()) {
        U16* pAnim = (U16*)pObj->field_158;
        *pAnim |= 0x100;
        sub_09ff2d0(g_172ad80, pAnim, 0);
        return;
    }
    *(U16*)pObj->field_158 &= 0xfeff;
}

// @func 0x007e1110
// INFERRED: enable animation (counterpart of DisableAnimation, slot +0x230).
void NdGameObject::vf_238()
{
    sub_09c7650(field_158, 2);
    if (field_210)
        sub_0920610(field_210);
    *(U16*)field_158 |= 0x38;
    sub_09ff2d0(g_172ad80, field_158, 0);
    sub_09ff3b0(g_172ad80, field_158, 0);
    if (field_210)
        sub_0920650((Unk_CompositeBodyData*)field_210, true);
}

// @func 0x007e1190
// INFERRED: freeze: flag 0x40000, remember the world locator (+0x390); clears the update
// flag (m_flags 0x100000) unless a mesh entry has two or more instances; without a
// platform control calls DisableAnimation (slot +0x230).
void NdGameObject::vf_240()
{
    field_144b[2] |= 4;
    field_390 = m_boundFrame.GetLocatorWs();
    Unk_GoDrawControl* pDc = (Unk_GoDrawControl*)field_148;
    bool clear = true;
    if (pDc && pDc->m_numEntries) {
        U8 n;
        U32 i = 1;
        Unk_GoMeshEntry* e = pDc->m_pEntries;
        for (;;) {
            n = e->m_numInst;
            bool lt2 = n < 2;
            if (i >= pDc->m_numEntries || !lt2)
                break;
            i++;
            e++;
        }
        clear = n <= 1;
    }
    if (clear)
        m_flags &= ~0x100000u;
    if (!field_278)
        vf_230();
}

// @func 0x007e1250
// INFERRED: unfreeze (flag 0x40000 -> m_flags 0x100000); re-enables animation (slot
// +0x238) unless byte +2 of the anim data is set.
void NdGameObject::vf_248()
{
    U32 f = field_144;
    if (f & 0x40000) {
        field_144 = f & 0xfffbffff;
        m_flags |= 0x100000;
    }
    if (!((U8*)field_158)[2])
        vf_238();
}

// @func 0x007e1290
// INFERRED: register as a platform once (bit 0 of +0x2f0) when the body (+0x50) or the
// slot +0x388 record (+0xae & 3) says so.
void sub_07e1290(NdGameObject* pObj)
{
    if (pObj->field_2f0 & 1)
        return;
    U32 v;
    if (pObj->field_210) {
        v = *(U32*)((U8*)pObj->field_210 + 0x50);
    } else {
        U8* r = (U8*)pObj->vf_388();
        if (!r)
            return;
        v = *(U16*)(r + 0xae) & 3;
    }
    if (!v)
        return;
    pObj->field_2f0 |= 1;
    sub_0782a70(&g_1643670, pObj);
}

// @func 0x007e1300
// INFERRED: "is a platform" test of 0x7e1290 (level.h declares a second parameter that
// is not read).
bool sub_07e1300(NdGameObject* pObj)
{
    U32 v;
    if (pObj->field_210) {
        v = *(U32*)((U8*)pObj->field_210 + 0x50);
    } else {
        U8* r = (U8*)pObj->vf_388();
        v = r ? (*(U16*)(r + 0xae) & 3) : 0;
    }
    return v != 0;
}

// @func 0x007e1340
void sub_07e1340(NdGameObject* pObj)
{
    sub_0782a70(&g_1643670, pObj);
}

// @func 0x007e1360
// INFERRED: the platform value of 0x7e1300 itself.
U32 sub_07e1360(NdGameObject* pObj)
{
    if (pObj->field_210)
        return *(U32*)((U8*)pObj->field_210 + 0x50);
    U8* r = (U8*)pObj->vf_388();
    return r ? (*(U16*)(r + 0xae) & 3) : 0;
}

// @func 0x007e13a0
// UNRESOLVED: slot +0x258 returns the world locator through a hidden pointer
// (rdi = result, rsi = object); with the frozen signature `this` is the result buffer
// and a1 the object.  Proposed: Locator vf_258() const.
U64 NdGameObject::vf_258(U64 a1, U64 a2)
{
    (void)a2;
    *(Locator*)this = ((NdGameObject*)a1)->m_boundFrame.GetLocatorWs();
    return (U64)this;
}

// @func 0x007e13c0
U32 NdGameObject::vf_268()
{
    return 0;
}

// @func 0x007e13d0
// INFERRED: skeleton name id of the object's look (look id from slot +0x260).
U32 NdGameObject::vf_270()
{
    U32 id = vf_260();
    U32 r = 0;
    if (id) {
        if (U8* pLook = (U8*)sub_0bee120(id))
            r = *(U32*)(pLook + 4);
    }
    return r;
}

// @func 0x007e1860
// OnKillProcess (Process slot +0x158): deletes the +0x180 object, notifies +0x2d8
// (slot +0x28), unregisters the platform, destroys the script instance, the composite
// body, the draw control and the anim data, then Process::vf_158.
void NdGameObject::vf_158()
{
    if (void* p = (void*)field_180) {
        sub_08453c0(p);
        operator delete(p);
        field_180 = 0;
    }
    if (field_2d8) {
        struct Unk_KillListener { virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3(); virtual void v4(); virtual void vf_28(NdGameObject* p); };
        ((Unk_KillListener*)field_2d8)->vf_28(this);
    }
    sub_0782ba0(&g_1643670, this);
    if (field_198) {
        sub_0764790((SsInstance*)field_198);
        field_198 = NULL;
    }
    if (field_210)
        DestroyCompositeBody(field_210);
    if (field_148)
        sub_0ad2480(field_148);
    sub_09ff4a0(g_172ad80, field_158);
    Process::vf_158();
}

// @func 0x007e1920
// INFERRED: pointer to a table inside the skeleton data (base + offset at +0x30).
void* sub_07e1920(NdGameObject* pObj)
{
    U8* p = *(U8**)(*(U8**)((U8*)pObj->field_158 + 0x18) + 0x28);
    return p + *(U32*)(p + 0x30);
}

// @func 0x007e1940
// GetSkeletonId [N: __FUNCTION__ string; assert 'pFoundLook->m_skelNameId !=
// INVALID_STRING_ID'].  Skeleton id of a look id; error code 0xcf60009 into *pErr when
// the skeleton or mesh is not loaded.
U32 GetSkeletonId(U32 lookId, U32* pErr)
{
    if (!lookId)
        return 0;
    U8* pLook = (U8*)sub_0bee120(lookId);
    if (pLook) {
        if (*(U32*)(pLook + 4) == 0)
            RECON_ASSERT_FAIL("pFoundLook->m_skelNameId != INVALID_STRING_ID", s_file,
                              "GetSkeletonId", "", 0x66d);
        U8* pSkel = (U8*)sub_09d14d0(*(U32*)(pLook + 4));
        if (pSkel) {
            U32 id = *(U32*)(pSkel + 0x50);
            if (id)
                return id;
        } else if (pErr) {
            sub_0c84610(6);
            sub_0c84a70("Skeleton '%s specified in look '%s is not loaded\n", "", "");
            *pErr = 0xcf60009;
        }
    }
    if (U8* p = (U8*)sub_09cb420(lookId)) {
        U32 id = *(U32*)(p + 0x28);
        if (id)
            return id;
    }
    if (U8* p = (U8*)sub_09d14d0(lookId)) {
        U32 id = *(U32*)(p + 0x50);
        if (id)
            return id;
    }
    sub_0c84610(6);
    sub_0c84a70("Skeleton can't find mesh '%s\n", "");
    if (pErr)
        *pErr = 0xcf60009;
    return 0;
}

// @func 0x007e1a60
// Skeleton id of the object's own look (slot +0x260); tail call to GetSkeletonId.
U32 NdGameObject::vf_2c0(U32* pErr)
{
    return GetSkeletonId(vf_260(), pErr);
}

// @func 0x007e1a90
// INFERRED: value of anim layer 0x7339d08c when it is of kind 2.
U32 sub_07e1a90(NdGameObject* pObj)
{
    if (!pObj->field_150)
        return 0;
    U8* pLayer = (U8*)sub_09fa9e0(pObj->field_150, 0x7339d08c);
    if (pLayer && *(U32*)(pLayer + 8) == 2)
        return sub_09cd890(pLayer);
    return 0;
}

// @func 0x007e1ad0
// INFERRED: current animation id of layer 0x7339d08c (kind 1 or 2).
U32 sub_07e1ad0(NdGameObject* pObj, bool b)
{
    U32 r = 0;
    if (!pObj->field_150)
        return 0;
    U8* pLayer = (U8*)sub_09fab20(pObj->field_150, 0x7339d08c);
    if (!pLayer)
        return 0;
    U32 kind = *(U32*)(pLayer + 8);
    if (kind == 2) {
        U8* p = (U8*)sub_09fbd30(pLayer);
        if (b) {
            if (p)
                r = *(U32*)(p + 0x108);
        } else if (p) {
            U8* q = (U8*)sub_0a06150(p + 0x90, *(U32*)(p + 0x128));
            if (q) {
                typedef void* (*Fn)(void*, void*, U32);
                void* a = ((Fn)(*(void***)q)[0xe8 / 8])(q, p + 0x90, 0x44c2799a);
                if (U8* d = (U8*)sub_09d96f0(a))
                    r = *(U32*)(d + 0x2c);
            }
        }
    } else if (kind == 1) {
        if (U8* p = (U8*)sub_09b5ee0(pLayer))
            r = *(U32*)(p + 0x68);
    }
    return r;
}

struct Unk_GoAnimIdMatch { U32 m_id; bool m_found; };

// @func 0x007e1b90
// INFERRED: callback: marks the match when the entry's id (+0x2c) equals the wanted id.
void sub_07e1b90(void* pUnused, void* pEntry, Unk_GoAnimIdMatch* pData)
{
    (void)pUnused;
    if (*(U32*)((U8*)sub_09d96f0(pEntry) + 0x2c) == pData->m_id)
        pData->m_found = true;
}

// ===========================================================================
// Anim data / anim control creation, layer queries, effects
// ===========================================================================
struct Unk_AnimMgr; struct Unk_AnimData;
Unk_AnimData* AllocateAnimData(Unk_AnimMgr* pPool, U32 a, void* pOwner);      // 0x9fec10 [N: DB name]
void  sub_09c7490(void* pAnimData, U64 a, const Unk_Mat44* pXform, U32 b); // anim data init [I]
void  sub_09d1600(void* p);                                            // skel-table.cpp [I]
U32   sub_09d1470(U32 skelId);                                         // skel-table.cpp [I]
void* sub_079f6c0(Unk_LevelMgr* pMgr, U32 id);                         // level-mgr lookup (+0x320 vec*, +0x328, +0x32c) [I]
void  sub_09f85d0(void* pAnimControl);                                 // AnimControl ctor (0x290 bytes) [I]
void  sub_09f8630(void* pAnimControl, void* pAnimData, void* pSkel, U32 n, U32 m); // anim control init [I]
const char* sub_0c86840(const I32* pErr);                              // error-code text [I]
void  sub_0a7f2f0(Process* p, const char* fmt, ...);                   // process.cpp: process error
extern U8 g_1524d10[];                                                 // debug options (+0x38 enable, +0x40 value)
void  sub_09d77e0(U32 skelId, bool b);                                 // [I]
I32   sub_09d7600(U32 skelId);                                         // [I]
void  sub_09f8a20(void* pAnimControl, StringId32 layer, U32 a, U32 b, U32 c); // add layer [I]
void  sub_09f8c60(void* pAnimControl, StringId32 layer, U32 a, U32 b); // add layer [I]
AnimLayer* sub_09f9c90(void* pAnimControl, StringId32 layer);               // [I]
void* sub_09e1360(void* pLayer, U32 i);                                // [I]
bool  sub_09d0780(void* p) __asm__("_Z11sub_09d0780PK22Unk_AnimSimpleInstance");                                            // [I]
void  sub_0ad0930(void* pDrawControl, U32 flags);                      // draw-control.cpp set flags [I]
void  sub_0ad09c0(void* pDrawControl, U32 flags);                      // draw-control.cpp clear flags [I]
bool  sub_07feed0(void* p, U32 a);                                     // [I]
extern U8 g_1647396[];                                                 // effect table [I]
bool  sub_0804610(void* pTable, U32 id, const Unk_Vec4* pPos, U32 a, const void* pObj, float f); // spawn effect [I]
void  sub_07fefa0(void* p, void* pLevel, NdGameObject* pObj);          // [I]
void  sub_091e840(void* pBody);                                        // composite-body.cpp [I]
U64   sub_090d510(void* p);                                            // [I]

// @func 0x007e1d90
// INFERRED: allocate the anim data (pool g_172ad80, size class from slot +0x280) and
// initialise it with the object's world transform (rotation matrix rows from the
// quaternion, translation row with w = 1).
U64 NdGameObject::vf_5c0(U64 a1)
{
    void* pAnim = AllocateAnimData((Unk_AnimMgr*)g_172ad80, vf_280(), this);
    Locator loc = m_boundFrame.GetLocatorWs();
    float q[4], t[4];
    _mm_storeu_ps(q, loc.m_rot.m);
    _mm_storeu_ps(t, loc.m_pos.m);
    float x2 = q[0] + q[0], y2 = q[1] + q[1], z2 = q[2] + q[2];
    float xx = q[0] * x2, yy = q[1] * y2, zz = q[2] * z2;
    float xy = q[0] * y2, xz = q[0] * z2, yz = q[1] * z2;
    float wx = q[3] * x2, wy = q[3] * y2, wz = q[3] * z2;
    Unk_Mat44 m;
    m.row[0] = _mm_set_ps(0.0f, xz - wy, xy + wz, 1.0f - (yy + zz));
    m.row[1] = _mm_set_ps(0.0f, yz + wx, 1.0f - (xx + zz), xy - wz);
    m.row[2] = _mm_set_ps(0.0f, 1.0f - (xx + yy), yz - wx, xz + wy);
    m.row[3] = _mm_set_ps(1.0f, t[2], t[1], t[0]);
    sub_09c7490(pAnim, a1, &m, 2);
    sub_09d1600(*(void**)((U8*)pAnim + 0x18));
    return (U64)pAnim;
}

// @func 0x007e1eb0
// INFERRED: copy per-skeleton settings (vector +0x320, ints +0x328 / +0x32c of the level
// record of the skeleton, else of the look) into the object's anim data +0x70/+0x80/+0x90.
U32 NdGameObject::vf_5c8(U64 a1)
{
    U8* pAnimArg = (U8*)a1;
    U32 skel = sub_09d1470(*(U32*)(*(U8**)(pAnimArg + 0x18) + 0x50));
    U8* rec = (U8*)sub_079f6c0(g_1524a70.field_48, skel);
    Unk_Vec4 v = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);   // default (0,0,0,1) [V: 0x1120e60]
    U32 a = 0xffffffff;
    U32 b;
    bool fallback = true;
    if (rec) {
        b = *(U32*)(rec + 0x32c);
        if (*(Unk_Vec4**)(rec + 0x320)) {
            v = **(Unk_Vec4**)(rec + 0x320);
            a = *(U32*)(rec + 0x328);
            fallback = false;
        }
    } else {
        b = 0xffffffff;
    }
    U32 look = vf_260();
    if (fallback && look) {
        U8* rec2 = (U8*)sub_079f6c0(g_1524a70.field_48, look);
        if (rec2 && *(Unk_Vec4**)(rec2 + 0x320)) {
            v = **(Unk_Vec4**)(rec2 + 0x320);
            a = *(U32*)(rec2 + 0x328);
        }
    }
    U8* pAnim = (U8*)field_158;
    *(Unk_Vec4*)(pAnim + 0x70) = v;
    *(U32*)(pAnim + 0x80) = a;
    *(U32*)(pAnim + 0x90) = b;
    return 0;
}

// File-local: the error code of vf_5d0 sits in its own 8-aligned slot (a one-member class).
struct Unk_GoErrWord { I32 m_value; };

// @func 0x007e1fc0
// INFERRED: create the anim control (0x290 bytes) and initialise it (slot +0x630 picks
// 10 or 30 by flag bit 7 of +0x144); slot +0x5d8 sets up its layers; an error is reported
// through sub_0a7f2f0.
U32 NdGameObject::vf_5d0(U64 a1)
{
    void* pCtrl = operator new(0x290);
    sub_09f85d0(pCtrl);
    field_150 = pCtrl;
    *(void**)((U8*)field_158 + 0x10) = pCtrl;
    U32 n = vf_630() ? ((field_144b[0] & 0x80) ? 0x1e : 0xa) : 0;   // UNRESOLVED: rsi (a1) is still live at the call
    sub_09f8630(field_150, field_158, *(void**)((U8*)field_158 + 0x18), n, field_13c);
    Unk_GoErrWord err = { (I32)vf_5d8((U64)field_150) };
    if (err.m_value > 0) {
        sub_0a7f2f0(this, sub_0c86840(&err.m_value));
        return err.m_value;
    }
    if (g_1524d10[0x38])
        sub_09d77e0(*(U32*)(*(U8**)((U8*)field_158 + 0x18) + 0x50), *(bool*)&g_1524d10[0x40]);   // INFERRED: a bool byte (loaded without a test)
    return 0;
}

// @func 0x007e20b0
// INFERRED: default layers of a new anim control: 0x7339d08c (1 or 2 by skeleton),
// 0xdf446d1d when the skeleton has +0x48.
U32 NdGameObject::vf_5d8(U64 a1)
{
    void* pCtrl = (void*)a1;
    I32 k = sub_09d7600(*(U32*)(*(U8**)((U8*)field_158 + 0x18) + 0x50));
    sub_09f8a20(pCtrl, 0x7339d08c, 1, 0, (k > 1) + 1);
    if (*(void**)(*(U8**)((U8*)field_158 + 0x18) + 0x48))
        sub_09f8c60(pCtrl, 0xdf446d1d, 1, 0xf);
    sub_09f9c90(pCtrl, 0x7339d08c);
    return 0;
}

// @func 0x007e2130
// INFERRED: query of layer 0x7339d08c by kind.  UNRESOLVED: the slot returns the value
// (declared void).
void NdGameObject::vf_2e0()
{
    if (!field_150)
        return;
    U8* pLayer = (U8*)sub_09fa9e0(field_150, 0x7339d08c);
    if (!pLayer)
        return;
    U32 kind = *(U32*)(pLayer + 8);
    if (kind == 2) {
        if (sub_09fbd30(pLayer))
            ((const Unk_AnimStateInstance*)sub_09fbd30(pLayer))->sub_09b7080();
    } else if (kind == 1) {
        if (*(U32*)(pLayer + 0x84))
            sub_09d0780(sub_09e1360(pLayer, 0));
    }
}

bool sub_09e0ee0(const Unk_AnimSimpleLayer*, BoundFrame*);

// @func 0x007e21c0
// INFERRED: per-kind query of layer 0x7339d08c with an argument.  UNRESOLVED: returns the
// value in the original (declared void).
void NdGameObject::vf_2f0(U64 a1)
{
    if (!field_150)
        return;
    U8* pLayer = (U8*)sub_09fa9e0(field_150, 0x7339d08c);
    if (!pLayer)
        return;
    U32 kind = *(U32*)(pLayer + 8);
    if (kind == 2)
        sub_09ce530((const Unk_AnimStateLayer*)pLayer, (BoundFrame*)a1);
    else if (kind == 1)
        sub_09e0ee0((const Unk_AnimSimpleLayer*)pLayer, (BoundFrame*)a1);
}

// @func 0x007e2220
// INFERRED: world locator of a bound frame filled by slot +0x2f0 (UNRESOLVED: slot
// +0x2f0 is called with the frame as argument and its bool result returned).
bool NdGameObject::vf_2e8(U64 a1)
{
    BoundFrame frame;
    typedef bool (*Fn)(NdGameObject*, BoundFrame*);
    bool r = ((Fn)(*(void***)this)[0x2f0 / 8])(this, &frame);
    *(Locator*)a1 = frame.GetLocatorWs();
    return r;
}

// @func 0x007e26c0
// INFERRED: flags 0x4000000 / 0x8000000 of +0x144 from the per-mesh records of DC map
// 0x1b405df2, each also handed to the +0x160 object (slot +0x18).
void NdGameObject::vf_5e8()
{
    field_144b[3] &= 0xf3;
    const Unk_DcMap* map = (const Unk_DcMap*)LookupPointerOrDefault(0x1b405df2, NULL);
    if (!map)
        return;
    Unk_GoDrawControl* pDc = (Unk_GoDrawControl*)field_148;
    if (!pDc)
        return;
    void* pSink = field_160;
    if (!pSink)
        return;
    U32 n = pDc->m_numEntries;
    if (!n)
        return;
    U64 off = 0x10;
    do {
        U8* pMesh = *(U8**)((U8*)pDc->m_pEntries + off);
        U8* rec = (U8*)sub_0bc4820(map, *(U32*)(pMesh + 0x18));
        if (rec) {
            struct Unk_MeshSink { virtual void v0(); virtual void v1(); virtual void v2(); virtual void vf_18(void* p); };
            ((Unk_MeshSink*)pSink)->vf_18(rec);
            if (*(U16*)(rec + 0x18) & 1)
                field_144b[3] |= 4;
            if (*(U16*)(rec + 0x18) & 2)
                field_144b[3] |= 8;
        }
        off += 0x210;
    } while (--n);
}

// @func 0x007e27a0
// INFERRED: set the targetable (+0x170).
void sub_07e27a0(NdGameObject* pObj, void* pTargetable)
{
    pObj->field_170 = pTargetable;
}

// @func 0x007e27b0
// INFERRED: targetable (+0x170).
void* sub_07e27b0(NdGameObject* pObj)
{
    return pObj->field_170;
}

// @func 0x007e27c0
// INFERRED: set / clear draw-control flag 0x4000 and mirror it in bit 5 of +0x144.
void sub_07e27c0(NdGameObject* pObj, bool b)
{
    if (b)
        sub_0ad0930(pObj->field_148, 0x4000);
    else
        sub_0ad09c0(pObj->field_148, 0x4000);
    pObj->field_144 = ((U32)b << 5) | (pObj->field_144 & 0xffffffdf);
}

// @func 0x007e29c0
void* sub_07e29c0(NdGameObject* pObj)
{
    return pObj->field_2c8;
}

// @func 0x007e29d0
// INFERRED: trigger `a` on the +0x2c8 object, or spawn effect (table g_1647396, id from
// slot +0x460) at the object.
bool sub_07e29d0(NdGameObject* pObj, U32 a)
{
    if (pObj->field_2c8) {
        return sub_07feed0(pObj->field_2c8, a);
    }
    U32 id = pObj->vf_460();
    Locator loc = pObj->m_boundFrame.GetLocatorWs();
    Unk_Vec4 pos = loc.m_pos;
    return sub_0804610(g_1647396, id, &pos, a, pObj, 0.0f);
}

// @func 0x007e2a50
// INFERRED: id of the object: +0x2c8 object's +8, else +0x2d0, else the user id.
U32 NdGameObject::vf_460()
{
    if (field_2c8)
        return *(U32*)((U8*)field_2c8 + 8);
    if (field_2d0)
        return field_2d0;
    return field_a8;
}

// @func 0x007e2a90
void NdGameObject::vf_e0()
{
    if (field_2c8 && m_pLevel)
        sub_07fefa0(field_2c8, m_pLevel, this);
}

// @func 0x007e2ac0
// Empty (slot +0x340 returns nothing; the declaration was corrected to void in Phase 3d).
void NdGameObject::vf_340()
{
}

// @func 0x007e2ad0
void NdGameObject::vf_348()
{
    if (field_210)
        sub_091e840(field_210);
    if (void* p = (void*)vf_388())
        sub_090d510(p); return;
}

// ===========================================================================
// Anim-data driven effects, cloth, serialisation, IGC bookkeeping, attach points
// ===========================================================================
void* sub_0a0ccd0(void* pList, U32 i);                       // [I] entry i
void* sub_0a0c330(void* p, StringId32 key) __asm__("_Z11sub_0a0c330PKvj");                  // [I]
U32   sub_09d4640(void* p) __asm__("_Z11sub_09d4640PKv");                                  // [I]
void* sub_07b9030(void* pSink, NdGameObject* pObj, U64 a, void* pEntry, U32 b); // TU 795 [I]
void  sub_0ad1d30(void* pDrawControl, const Locator* pLoc, void* p); // draw-control.cpp [I]
void  sub_07640e0(SsInstance* self, Unk_BitStream* pStream);   // ss-instance.cpp: serialise
void  Deserialize(SsInstance* self, Unk_BitStream* pStream);   // ss-instance.cpp [N]
void  UpdateCloth(void* pBody);                              // 0x9207b0 [N: DB name]
extern U8 g_1520548[];
// Same prototype as unk/gamelib-script.h (attach-system.cpp, 0xa053b0); that header is not
// included because its sub_07eaa10 declaration (Process*) conflicts with this file's definition.
bool  sub_0a053b0(void* p, void* pOut, StringId32 id);

// @func 0x007e2eb0
// INFERRED: per-entry update of a list (count at +0xc): refresh the entry (+0x10 = +8),
// optionally replace it through the +0x160 object (key 0x4d95edb1, slot +0x300), then
// hand it to slot +0x2f8.  Skipped when time is stopped or flag 0x4000 is set.
void sub_07e2eb0(NdGameObject* pObj, void* pList)
{
    if (pObj->field_144b[1] & 0x40)
        return;
    if (!(GetProcessDeltaTime() > 0.0f))
        return;
    U32 n = *(U32*)((U8*)pList + 0xc);
    for (U32 i = 0; i != n; i++) {
        U8* e = (U8*)sub_0a0ccd0(pList, i);
        if (!e || !*(void**)(e + 8))
            continue;
        void* src = *(void**)(e + 8);
        *(void**)(e + 0x10) = src;
        if (void* pSink = pObj->field_160) {
            if (void* x = sub_0a0c330(src, 0x4d95edb1)) {
                if (U32 y = sub_09d4640(x))
                    e = (U8*)sub_07b9030(pSink, pObj, pObj->vf_300(), e, y);
            }
        }
        pObj->vf_2f8((U64)e);
    }
}

// @func 0x007e3910
// INFERRED: hand the object's slot +0x618 locator and the anim data (+0x28) to the draw
// control.
void sub_07e3910(NdGameObject* pObj)
{
    Locator loc = pObj->vf_618();
    U8* pAnim = (U8*)pObj->field_158;
    sub_0ad1d30(pObj->field_148, &loc, pAnim ? pAnim + 0x28 : NULL);
}

// @func 0x007e3b70
void NdGameObject::vf_358()
{
    if (field_210)
        UpdateCloth(field_210);
}

// @func 0x007e3b90
// UNRESOLVED: returns the vector (0,1,0,0) through a hidden pointer; with the frozen
// signature `this` is that pointer.  Proposed: Unk_Vec4 vf_410() const.
U64 NdGameObject::vf_410()
{
    *(Unk_Vec4*)this = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    return (U64)this;
}

// @func 0x007e3ce0
// Save: serialise the script instance (Unk_BitStream).
void NdGameObject::vf_118(void* pStream)
{
    if (field_198)
        sub_07640e0((SsInstance*)field_198, (Unk_BitStream*)pStream);
}

// @func 0x007e3d00
// Load: Deserialize the script instance.
void NdGameObject::vf_120(void* pStream)
{
    if (field_198)
        Deserialize((SsInstance*)field_198, (Unk_BitStream*)pStream);
}

// @func 0x007e3d20
bool NdGameObject::vf_368()
{
    return true;
}

// @func 0x007e3d30
// INFERRED: IGC bookkeeping: name id (+0x1e0), active (+0x1e4), value (+0x1e8) and the
// start time in seconds (clock ticks / 300) at +0x1ec.
void sub_07e3d30(NdGameObject* pObj, U32 nameId, U32 active, float f)
{
    pObj->field_1e0[0] = nameId;
    pObj->field_1e0[1] = active;
    *(float*)&pObj->field_1e0[2] = f;
    *(float*)&pObj->field_1e0[3] = (float)*(I32*)((U8*)g_1524a70.field_18 + 0xa0) / 300.0f;
}

// @func 0x007e3d70
// IGC name id of a game object (role from ss-menu.cpp).
U32 sub_07e3d70(Process* pObj)
{
    return ((NdGameObject*)pObj)->field_1e0[0];
}

// @func 0x007e3d80
// IGC object is active (role from ss-manager.cpp).
int sub_07e3d80(Process* pObj)
{
    return (int)((NdGameObject*)pObj)->field_1e0[1];
}

// @func 0x007e3d90
// Seconds since the IGC started (sort key in ss-manager.cpp).
float sub_07e3d90(Process* pObj)
{
    return (float)*(I32*)((U8*)g_1524a70.field_18 + 0xa0) / 300.0f
         - *(float*)&((NdGameObject*)pObj)->field_1e0[3];
}

// @func 0x007e3dc0
U64 NdGameObject::vf_370()
{
    return (U64)g_1520548;
}

// @func 0x007e3dd0
U64 sub_07e3dd0(NdGameObject* pObj)
{
    return pObj->vf_370();
}

// @func 0x007e3de0
void NdGameObject::vf_378(U64 a1)
{
    (void)a1;
}

// @func 0x007e3df0
// INFERRED: attach system (+0x168); same body as 0x7e05f0.
void* sub_07e3df0(NdGameObject* pObj)
{
    return pObj->field_168;
}

// @func 0x007e3e00
// FindAttachPoint [N: __FUNCTION__ string; assert 'found', message "Couldn't find attach
// point %s"].  Index of an attach point id (0xff when missing).
U8 FindAttachPoint(NdGameObject* pObj, StringId32 id)
{
    U8 index = 0xff;
    if (!sub_0a053b0(pObj->field_168, &index, id)) {
        sub_0c84610(6);
        sub_0c84a70("Couldn't find attach point %s", "");
        RECON_ASSERT_FAIL("found", s_file, "FindAttachPoint", "", 0xa6a);
    }
    return index;
}

// @func 0x007e3e80
void sub_07e3e80(NdGameObject* pObj, U8 index, U32 value)
{
    if (pObj->field_168)
        sub_0a05dc0((Unk_AttachSystem*)pObj->field_168, index, value);
}

// @func 0x007e3ea0
U32 sub_07e3ea0(NdGameObject* pObj, U8 index)
{
    if (!pObj->field_168)
        return 0;
    return sub_0a05da0((const Unk_AttachSystem*)pObj->field_168, index);
}

// ===========================================================================
// Shader-instance parameters (per mesh instance of the draw control)
// ===========================================================================
float sub_0afc9c0(void* pInst, U32 a, U32 b);                         // instance: float param [I]
struct Unk_FgInstance;
struct Unk_Vec4f;
bool sub_0afccf0(Unk_FgInstance* pInst, Unk_Vec4f* p, U32 a);
void  AllocateShaderInstanceParams(void* pInst);                      // 0xafb640 [N: DB name]
void  sub_0afc3d0(void* pInst, const Unk_Vec4* pA, const void* pB, const void* pC, U32 d); // instance [I]

// Parameter request kept at NdGameObject +0x1a0 (and in other objects): three vectors,
// a parameter id (-1: none) and a kind byte (0: one vector, 1: three) [V: 0x7e4650..0x7e4700].
struct Unk_GoParamRequest
{
    Unk_Vec4 m_a;      // +0x00
    Unk_Vec4 m_b;      // +0x10
    Unk_Vec4 m_c;      // +0x20
    U32      m_id;     // +0x30
    U8       m_three;  // +0x34
    U8       pad_35[0xb];
};

// Q14: the unused world-locator read goes through this helper so that its Locator sits
// above the message buffer, as in the original frame.
static inline void sub_07e3ec0_ReadLocatorWs(BoundFrame* pFrame)
{
    Locator unused = pFrame->GetLocatorWs();
    (void)unused;
}

// @func 0x007e3ec0
// INFERRED: complain once (flag 0x400000) that the spawner lacks
// 'use-shader-instance-params = 1' [string].  The world locator read at the end is unused.
void NdGameObject::vf_640()
{
    char buf[0x100];
    const char* name = m_pSpawner ? *(const char**)((U8*)m_pSpawner + 0x20) : "<unknown>";
    snprintf(buf, sizeof(buf), "Spawner \"%s\" is missing tag: 'use-shader-instance-params = 1'\n", name);
    if (!(field_144b[2] & 0x40)) {
        sub_0c84610(6);
        sub_0c84a70(buf);
        field_144b[2] |= 0x40;
    }
    sub_07e3ec0_ReadLocatorWs(&m_boundFrame);
}

// @func 0x007e3f50
// INFERRED: float parameter (a, b) of the first instance of the first non-empty mesh
// entry; 0 (after slot +0x640) when that instance is not ready.
float sub_07e3f50(NdGameObject* pObj, U32 a, U32 b)
{
    Unk_GoDrawControl* pDc = (Unk_GoDrawControl*)pObj->field_148;
    if (!pDc || !pDc->m_numEntries)
        return 0.0f;
    U32 i = 0;
    while (pDc->m_pEntries[i].m_numInst == 0) {
        if (++i >= pDc->m_numEntries)
            return 0.0f;
    }
    Unk_GoMeshEntry* e = &pDc->m_pEntries[i];
    void* pInst = e->m_inst[0].m_pInst;
    if (!pInst || !sub_0afc910(pInst)) {
        pObj->vf_640();
        return 0.0f;
    }
    return sub_0afc9c0(e->m_inst[0].m_pInst, a, b);
}

// @func 0x007e4000
// INFERRED: per-entry instance query (first instance of entry `entry`).
bool sub_07e4000(NdGameObject* pObj, void* p, U32 entry, U32 a)
{
    Unk_GoDrawControl* pDc = (Unk_GoDrawControl*)pObj->field_148;
    if (!pDc)
        return false;
    if (pDc->m_numEntries <= entry)
        return false;
    Unk_GoMeshEntry* e = &pDc->m_pEntries[entry];
    void* pInst = e->m_inst[0].m_pInst;
    if (!pInst || !sub_0afc910(pInst)) {
        pObj->vf_640();
        return false;
    }
    return sub_0afccf0((Unk_FgInstance*)e->m_inst[0].m_pInst, (Unk_Vec4f*)p, a);
}

// @func 0x007e4080
// Shader-instance parameter [row][col] = value on every instance (role from the script
// native in nd-script-funcs.cpp).  False when there is no draw control or a set fails.
bool sub_07e4080(Process* pProc, int row, int col, float value)
{
    NdGameObject* pObj = (NdGameObject*)pProc;
    Unk_GoDrawControl* pDc = (Unk_GoDrawControl*)pObj->field_148;
    if (!pDc)
        return false;
    for (U32 i = 0; i < pDc->m_numEntries; i++) {
        Unk_GoMeshEntry* e = &pDc->m_pEntries[i];
        for (U32 j = 0; j < e->m_numInst; j++) {
            void* pInst = e->m_inst[j].m_pInst;
            if (!pInst || !sub_0afc910(pInst)) {
                pObj->vf_640();
                return false;
            }
            if (!sub_0afcba0(e->m_inst[j].m_pInst, row, col, value))
                return false;
        }
    }
    return true;
}

// @func 0x007e42b0
// INFERRED: set vector parameter `param` = (rgb of *pColor, 1) on every instance of mesh
// entry `entry` (used by look-utils.cpp).
bool sub_07e42b0(NdGameObject* pObj, U32 entry, U32 param, const Unk_Vec4* pColor)
{
    Unk_GoDrawControl* pDc = (Unk_GoDrawControl*)pObj->field_148;
    if (!pDc)
        return false;
    Unk_GoMeshEntry* e = &pDc->m_pEntries[entry];
    for (U32 j = 0; j < e->m_numInst; j++) {
        void* pInst = e->m_inst[j].m_pInst;
        if (!pInst || !sub_0afc910(pInst)) {
            pObj->vf_640();
            return false;
        }
        Unk_Vec4 v = _mm_blend_ps(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), pColor->m, 7);
        if (!sub_0afcdb0(e->m_inst[j].m_pInst, param, &v))
            return false;
    }
    return true;
}

// @func 0x007e4390
// INFERRED: allocate shader-instance parameters for every instance.  The draw control is
// re-read for every entry [V].
U64 NdGameObject::vf_288()
{
    Unk_GoDrawControl* pDc = (Unk_GoDrawControl*)field_148;
    if (!pDc || !pDc->m_numEntries)
        return 0;
    for (U32 i = 0; i < pDc->m_numEntries; i++) {
        Unk_GoDrawControl* d = (Unk_GoDrawControl*)field_148;
        if (!d)
            continue;
        Unk_GoMeshEntry* e = &d->m_pEntries[i];
        for (U32 j = 0; j < e->m_numInst; j++)
            AllocateShaderInstanceParams(e->m_inst[j].m_pInst);
    }
    return 0;   // UNRESOLVED: no defined return value in the original
}

// @func 0x007e4450
// INFERRED: allocate shader-instance parameters for the instances of one mesh entry.
void sub_07e4450(NdGameObject* pObj, U32 entry)
{
    Unk_GoDrawControl* pDc = (Unk_GoDrawControl*)pObj->field_148;
    if (!pDc)
        return;
    Unk_GoMeshEntry* e = &pDc->m_pEntries[entry];
    for (U32 j = 0; j < e->m_numInst; j++)
        AllocateShaderInstanceParams(e->m_inst[j].m_pInst);
}

// @func 0x007e44c0
// One-vector form of slot +0x2a0 with two function-local constant vectors
// (-0.5, 0.5, 1.1, 2.0) and (0.3, 5.0, 1.1, 1.0) [V].
void NdGameObject::vf_298(U64 a1, U64 a2)
{
    static const Unk_Vec4 s_b = _mm_setr_ps(-0.5f, 0.5f, 1.1f, 2.0f);
    static const Unk_Vec4 s_c = _mm_setr_ps(0.3f, 5.0f, 1.1f, 1.0f);
    vf_2a0(a1, (U64)&s_b, (U64)&s_c, (U32)a2);
}

// @func 0x007e4570
// INFERRED: set the three-vector parameter on every instance (sub_0afc3d0).
void NdGameObject::vf_2a0(U64 a1, U64 a2, U64 a3, U64 a4)
{
    Unk_GoDrawControl* pDc = (Unk_GoDrawControl*)field_148;
    if (!pDc)
        return;
    I32 n = (I32)pDc->m_numEntries;
    for (I32 i = 0; i < n; i++) {
        Unk_GoMeshEntry* e = &pDc->m_pEntries[i];
        for (I64 j = 0; j < e->m_numInst; j++) {
            if (e->m_inst[j].m_pInst) {
                Unk_Vec4 a = *(const Unk_Vec4*)a1;
                sub_0afc3d0(e->m_inst[j].m_pInst, &a, (const void*)a2, (const void*)a3, (U32)a4);
            }
        }
    }
}

// @func 0x007e4650
// INFERRED: queue a one-vector parameter request (+0x1a0).
void sub_07e4650(NdGameObject* pObj, const Unk_Vec4* pA, U32 id)
{
    Unk_GoParamRequest* r = (Unk_GoParamRequest*)&pObj->field_1a0;
    r->m_a = *pA;
    r->m_id = id;
    r->m_three = 0;
}

// @func 0x007e4670
void sub_07e4670(Unk_GoParamRequest* r, const Unk_Vec4* pA, U32 id)
{
    r->m_a = *pA;
    r->m_id = id;
    r->m_three = 0;
}

// @func 0x007e4680
// INFERRED: queue a three-vector parameter request (+0x1a0).
void sub_07e4680(NdGameObject* pObj, const Unk_Vec4* pA, const Unk_Vec4* pB, const Unk_Vec4* pC, U32 id)
{
    Unk_GoParamRequest* r = (Unk_GoParamRequest*)&pObj->field_1a0;
    r->m_a = *pA;
    r->m_b = *pB;
    r->m_c = *pC;
    r->m_id = id;
    r->m_three = 1;
}

// @func 0x007e46c0
void sub_07e46c0(Unk_GoParamRequest* r, const Unk_Vec4* pA, const Unk_Vec4* pB, const Unk_Vec4* pC, U32 id)
{
    r->m_a = *pA;
    r->m_b = *pB;
    r->m_c = *pC;
    r->m_id = id;
    r->m_three = 1;
}

// @func 0x007e46f0
void sub_07e46f0(Unk_GoParamRequest* r)
{
    r->m_id = 0xffffffff;
}

// @func 0x007e4700
// INFERRED: apply a pending request to the object (slot +0x2a0 or +0x298) and clear it.
void sub_07e4700(Unk_GoParamRequest* r, NdGameObject* pObj)
{
    U32 id = r->m_id;
    if (id == 0xffffffff)
        return;
    if (r->m_three)
        pObj->vf_2a0((U64)r, (U64)&r->m_b, (U64)&r->m_c, id);
    else
        pObj->vf_298((U64)r, id);
    r->m_id = 0xffffffff;
}

// @func 0x007e4900
// INFERRED: first loaded mesh of the object's look (list at look +0x10), else the mesh
// of the look id itself.
void* sub_07e4900(NdGameObject* pObj)
{
    U32 look = pObj->vf_260();
    U8* pLook = (U8*)sub_0bee120(look);
    if (!pLook || !*(void**)(pLook + 0x10))
        return sub_09cb4d0(look);
    U8* list = *(U8**)(pLook + 0x10);
    U32 n = *(U32*)(list + 8);
    void* found = NULL;
    for (U64 i = 0; i != n; i++) {
        U8* e = (*(U8***)(pLook + 0x10))[i];
        if (!e)
            continue;
        void* m = sub_09cb4d0(*(U32*)(e + 4));
        if (!m)
            m = found;
        if (!found)
            found = m;
    }
    return found;
}

// @func 0x007e49a0
// INFERRED: rigid body of the nearest object in the binding chain flagged 0x2000
// (platform); starts with slot +0x418(0) of this object.
RigidBody* sub_07e49a0(NdGameObject* pObj)
{
    typedef RigidBody* (*Fn)(NdGameObject*, U64);
    RigidBody* body = ((Fn)(*(void***)pObj)[0x418 / 8])(pObj, 0);   // UNRESOLVED: slot declared U32
    NdGameObject* p = pObj;
    while (p) {
        if (p->field_144b[1] & 0x20)
            return body;
        body = p->sub_07cdf20();
        p = (NdGameObject*)p->sub_07cdfc0();
    }
    return NULL;
}

// ===========================================================================
// Physics: havok handle, rigid bodies, binding, platform motion
// ===========================================================================
U32   sub_08e4270();                                     // havok-base.cpp: allocate handle [I]
void* sub_0933eb0(U32 id);                               // [I]
void* sub_0933f00(U32 id);                               // [I]
void  sub_091c500(void* pBody, U64 a);                   // composite-body.cpp [I]
bool  sub_0908d70(RigidBody* pRigidBody, U32 a);              // rigid body [I]
void  sub_091dd60(void* pBody, U32 a);                   // composite-body.cpp [I]
void  sub_0909670(void* pRigidBody, U32 a);              // rigid body [I]
U32   sub_091e340(void* pBody, U32 id);                  // composite-body.cpp: body index by id [I]
U32   sub_091e1e0(void* pBody);                          // composite-body.cpp: default body index [I]
Process* sub_0a6c2d0(void* p);                           // [I] owner process
void  sub_08a1c00(void* pPlatform, NdGameObject* pObj);  // platform-control.cpp [I]
void* sub_0a6c290(RigidBody* pBody);                     // [I] havok body
Unk_Vec4 sub_0909b20(void* pHkBody);                     // linear velocity [I]
Unk_Vec4 sub_0909ab0(void* pHkBody);                     // angular velocity [I]

// @func 0x007e4e70
// INFERRED: release the havok handle (+0x20c).
void sub_07e4e70(NdGameObject* pObj)
{
    sub_08e4280(pObj->field_20c);
    pObj->field_20c = 0;
}

// @func 0x007e51a0
// INFERRED: the single rigid body of a one-body composite, else slot +0x388.
U64 sub_07e51a0(NdGameObject* pObj)
{
    U8* pBody = (U8*)pObj->field_210;
    if (pBody && *(U32*)(pBody + 0x10) == 1)
        return *(U64*)(pBody + 0x48);
    return pObj->vf_388();
}

// @func 0x007e51c0
// INFERRED: does the object have collision data (by look id, then by skeleton id)?
// Called at the end of the constructor.  UNRESOLVED: returns that value (declared void).
void NdGameObject::vf_3a8()
{
    U32 look = vf_260();
    if (look) {
        void** p = (void**)sub_0933eb0(look);
        if (p && *p)
            return;
    }
    U32 skel = vf_270();
    if (skel)
        sub_0933f00(skel);
}

// @func 0x007e5330
void NdGameObject::vf_390(U64 a1)
{
    if (field_210) {
        sub_091c500(field_210, (U32)a1);
        return;
    }
    if (void* rb = (void*)vf_388())
        sub_0908d70((RigidBody*)rb, (U32)a1);
}

// @func 0x007e5380
void sub_07e5380(NdGameObject* pObj, U32 a)
{
    void* rb = (void*)pObj->vf_388();
    if (pObj->field_210) {
        sub_091dd60(pObj->field_210, a);
        return;
    }
    if (rb)
        sub_0909670(rb, a);
}

// @func 0x007e53d0
// INFERRED: havok handle of the object, allocated on first use (bit 3 of +0x2f0).
U32 sub_07e53d0(NdGameObject* pObj)
{
    U16 w = *(U16*)&pObj->field_2f0;
    if (w & 8)
        return pObj->field_20c;
    *(U16*)&pObj->field_2f0 = w | 8;
    U32 h = sub_08e4270();
    pObj->field_20c = h;
    return h;
}

// @func 0x007e5410
// INFERRED: move the havok handle from pSrc to pDst.
void sub_07e5410(NdGameObject* pDst, NdGameObject* pSrc)
{
    U32 h = sub_07e53d0(pSrc);
    pDst->field_20c = h;
    pDst->field_2f0 |= 8;
    pSrc->field_20c = 0;
    pSrc->field_2f0 &= 0xf7;
}

// @func 0x007e5470
// INFERRED: rigid body by attach / body id (a1 != 0) or the default body; slot +0x388
// without a composite body.  UNRESOLVED: returns a pointer (declared U32).
U32 NdGameObject::vf_418(U64 a1)
{
    U8* pBody = (U8*)field_210;
    if (!pBody || !*(U32*)(pBody + 0x10))
        return (U32)vf_388();
    U32 i = a1 ? sub_091e340(pBody, (U32)a1) : sub_091e1e0(pBody);
    if (i == 0xffffffff)
        return 0;
    return (U32)(U64)(*(U8**)((U8*)field_210 + 0x48) + (U64)i * 0x120);
}

// @func 0x007e54d0
// INFERRED: rigid body of the platform control (+0x278, handle at +0x428).
RigidBody* sub_07e54d0(NdGameObject* pObj)
{
    if (!pObj->field_278)
        return NULL;
    return ((RigidBodyHandle*)((U8*)pObj->field_278 + 0x428))->ToBody();
}

// @func 0x007e54f0
// INFERRED: nearest object of the binding chain flagged 0x2000 (platform).
U64 NdGameObject::vf_438()
{
    NdGameObject* p = this;
    do {
        if (p->field_144b[1] & 0x20)
            return (U64)p;
        p = (NdGameObject*)p->sub_07cdfc0();
    } while (p);
    return 0;
}

// @func 0x007e5540
// Binding to the rigid body of an attach id (role from entity-spawner.cpp).
Unk_Binding sub_07e5540(NdGameObject* pObj, StringId32 attachId)
{
    typedef RigidBody* (*Fn)(NdGameObject*, U64);
    return Unk_Binding(((Fn)(*(void***)pObj)[0x418 / 8])(pObj, attachId));   // UNRESOLVED: slot declared U32
}

// @func 0x007e5570
// INFERRED: binding to the platform control's rigid body.
Unk_Binding sub_07e5570(NdGameObject* pObj)
{
    RigidBody* b = NULL;
    if (pObj->field_278)
        b = ((RigidBodyHandle*)((U8*)pObj->field_278 + 0x428))->ToBody();
    return Unk_Binding(b);
}

// @func 0x007e55b0
// Slot +0x1b8 (NdLocatableObject): unregister from the platform control of the process
// owning the old body, then the NdLocatableObject implementation.
void NdGameObject::vf_1b8(U64 a1, U64 a2)
{
    if (a1) {
        if (Process* p = sub_0a6c2d0((void*)a1)) {
            void* pPlat = ((NdGameObject*)p)->field_278;
            if (pPlat)
                sub_08a1c00(pPlat, this);
        }
    }
    NdLocatableObject::vf_1b8(a1, a2);
}

// @func 0x007e5a40
// INFERRED: velocity of the platform carrying the object at the object's position:
// v + w x (pos - centre) (zero when not on a moving platform).
Unk_Vec4 sub_07e5a40(NdGameObject* pObj)
{
    typedef RigidBody* (*Fn)(NdGameObject*, U64);
    RigidBody* rb = ((Fn)(*(void***)pObj)[0x418 / 8])(pObj, 0);
    NdGameObject* p = pObj;
    while (p) {
        if (p->field_144b[1] & 0x20) {
            if (!rb)
                break;
            U8* hk = (U8*)sub_0a6c290(rb);
            if (!hk)
                break;
            Unk_Vec4 lin = sub_0909b20(hk);
            Locator loc = pObj->m_boundFrame.GetLocatorWs();
            __m128 r = _mm_sub_ps(loc.m_pos.m, *(__m128*)hk);
            Unk_Vec4 ang = sub_0909ab0(hk);
            __m128 c = _mm_sub_ps(_mm_mul_ps(ang.m, _mm_permute_ps(r, 9)),
                                  _mm_mul_ps(r, _mm_permute_ps(ang.m, 9)));
            return _mm_add_ps(_mm_permute_ps(c, 9), lin.m);
        }
        rb = p->sub_07cdf20();
        p = (NdGameObject*)p->sub_07cdfc0();
    }
    return _mm_setzero_ps();
}

// ===========================================================================
// Flags, listeners (+0x2d8 kill listener, +0x2e0 interaction), nav blocker
// ===========================================================================
// Raw-slot helper: a listener object whose slots are called by offset [V].
struct Unk_GoListener
{
    virtual void v_00();
    virtual void v_08();
    virtual U32  vf_10(NdGameObject* pObj);   // U32: vf_4b0 tail-calls it [V]
    virtual U64  vf_18(NdGameObject* pObj);
    virtual void v_20();
    virtual void v_28();
    virtual U64  vf_30(NdGameObject* pObj, U64 a);
    virtual U64  vf_38(NdGameObject* pObj, U64 a);
};
// Spawn-info style key queries (slot +8: bool getter, slot +0x10: int getter) [V].
struct Unk_GoInfo
{
    virtual void v_00();
    virtual bool vf_08(StringId32 key, const bool* pDef);
    virtual I32  vf_10(StringId32 key, const I32* pDef);
};
void  sub_0c04300(void* p, NdGameObject* pObj, U64 a);   // [I]
bool  sub_0c04330(void* p, NdGameObject* pObj);          // [I]
struct Unk_NetCtrlTarget;
bool  sub_0c04390(void* p, NdGameObject* pObj, const Unk_NetCtrlTarget* a)
    asm("_ZN17Unk_NetController11sub_0c04390EP12NdGameObjectPK17Unk_NetCtrlTarget");
void  sub_0c04680(void* p, NdGameObject* pObj);          // [I]
void  sub_0c049f0(void* p, NdGameObject* pObj);          // [I]
void* sub_079ea80(void* pMap, StringId32 key);           // [I] tag lookup
bool  sub_079eb50(void* pTag, const bool* pDef);         // [I] tag as bool
void* sub_08879e0(void* pMgr, NdGameObject* pObj, U32 a, U32 b);   // nav blocker alloc (g_167b450) [I]
void  sub_07e2fb0(NdGameObject* pObj);                   // nav blocker: update from the body [I] (801 bytes)

// @func 0x007e62b0
void sub_07e62b0(NdGameObject* pObj, bool b)
{
    U16* w = (U16*)&pObj->field_2f0;
    *w = ((U16)b << 4) | (*w & 0xffef);
}

// @func 0x007e62d0
void NdGameObject::vf_3b8(U64 a1)
{
    field_178 = (U8)a1;
}

// @func 0x007e62e0
U64 NdGameObject::vf_470(U64 a1)
{
    if (field_2d8)
        return ((Unk_GoListener*)field_2d8)->vf_30(this, a1);
    return 0;   // UNRESOLVED: no defined return value in the original
}

// @func 0x007e6310
U32 NdGameObject::vf_478(U64 a1)
{
    if (field_2d8)
        return (U32)((Unk_GoListener*)field_2d8)->vf_38(this, a1);
    return 0;
}

// @func 0x007e6340
// INFERRED: slot +0x498 or +0x488, else the bool key 0xbaa50d5b of the info object.
bool NdGameObject::vf_480(U64 a1)
{
    if (vf_498())
        return 1;
    if (vf_488(a1))
        return 1;
    bool def = false;
    return ((Unk_GoInfo*)a1)->vf_08(0xbaa50d5b, &def);
}

// @func 0x007e63a0
// INFERRED: int key 0x97587862 of the info object is non-zero.
bool NdGameObject::vf_488(U64 a1)
{
    I32 def = 0;
    return ((Unk_GoInfo*)a1)->vf_10(0x97587862, &def) != 0;
}

// @func 0x007e63d0
bool NdGameObject::vf_490(U64 a1)
{
    bool def = false;
    return ((Unk_GoInfo*)a1)->vf_08(0xbaa50d5b, &def);
}

// @func 0x007e6400
U32 NdGameObject::vf_4b0()
{
    if (field_2e0)
        return ((Unk_GoListener*)field_2e0)->vf_10(this);
    return 0;
}

// @func 0x007e6420
U64 NdGameObject::vf_4b8()
{
    if (field_2e0)
        return ((Unk_GoListener*)field_2e0)->vf_18(this);
    return 0;
}

// @func 0x007e6440
void sub_07e6440(NdGameObject* pObj, U64 a)
{
    if (pObj->field_2e0)
        sub_0c04300((void*)pObj->field_2e0, pObj, a);
}

// @func 0x007e6460
bool sub_07e6460(NdGameObject* pObj)
{
    if (!pObj->field_2e0)
        return true;
    return sub_0c04330((void*)pObj->field_2e0, pObj);
}

// @func 0x007e6480
bool sub_07e6480(NdGameObject* pObj, U64 a)
{
    if (!pObj->field_2e0)
        return false;
    return sub_0c04390((void*)pObj->field_2e0, pObj, reinterpret_cast<const Unk_NetCtrlTarget*>(a));
}

// @func 0x007e64b0
void sub_07e64b0(NdGameObject* pObj)
{
    if (pObj->field_2e0)
        sub_0c04680((void*)pObj->field_2e0, pObj);
}

// @func 0x007e64d0
void sub_07e64d0(NdGameObject* pObj)
{
    if (pObj->field_2e0)
        sub_0c049f0((void*)pObj->field_2e0, pObj);
}

// @func 0x007e64f0
// INFERRED: false when the spawner's tag 0xa88f1ca6 is set (true without that tag);
// false without a spawner (slot +0x138).
bool sub_07e64f0(NdGameObject* pObj)
{
    U8* pSpawner = (U8*)pObj->vf_138();
    if (!pSpawner)
        return false;
    bool def = false;
    void* tag = sub_079ea80(*(void**)(pSpawner + 0x68), 0xa88f1ca6);
    if (!tag)
        return true;
    return !sub_079eb50(tag, &def);
}

// @func 0x007e6540
// SetNavBlocker [N: __FUNCTION__ string; assert 'm_pNavBlocker == NULL'].
void SetNavBlocker(NdGameObject* pObj, void* pBlocker)
{
    if (pObj->field_260)
        RECON_ASSERT_FAIL("m_pNavBlocker == NULL", s_file, "SetNavBlocker", "", 0xf02);
    pObj->field_260 = pBlocker;
}

// @func 0x007e65a0
// INFERRED: create the nav blocker (needs a composite body), store the polygon type and
// set flag 0x40 of +0x2f0; -1 also updates it from the body at once.
bool sub_07e65a0(NdGameObject* pObj, U32 type, U64 a)
{
    pObj->field_268 = a;
    if (!pObj->field_210)
        return false;
    void* pBlocker = sub_08879e0(&g_167b450, pObj, 3, 0);
    SetNavBlocker(pObj, pBlocker);
    *(U32*)((U8*)pBlocker + 8) = type;
    pObj->field_2f0 |= 0x40;
    if (type == 0xffffffff)
        sub_07e2fb0(pObj);
    return true;
}

// ===========================================================================
// Platform control, child list, spawner tag queries, debug text
// ===========================================================================
void  sub_08a15a0(void* pPlatform, NdGameObject* pObj);   // platform-control.cpp: release [I]
void  sub_08a24a0(void* pPlatform, NdGameObject* pObj);   // platform-control.cpp [I]
void  sub_07c6f80(void* p);                               // ctor of a 0x190-byte object [I]
void  sub_0768630(void* pScriptInst);                     // ss-instance.cpp [I]
void  sub_0c04bb0(void* p, NdGameObject* pObj);           // [I]
void  sub_07fe830(void* p, const void* pBox, const Unk_Vec4* pPos, NdGameObject* pObj, U32 a, float f0, float f1); // [I]
I32   sub_079eba0(void* pTag, const I32* pDef);           // tag as string id [I]
U64   sub_079ebd0(void* pTag, const U64* pDef);           // tag as 64-bit value [I]
float sub_079ebe0(void* pTag, const float* pDef);         // tag as float [I]
I32   sub_079eb40(void* pTag, const I32* pDef);           // tag as int [I]
bool  sub_07650d0(void* pScriptInst, StringId32 key, I32* pOut);   // ss-instance.cpp: script var [I]
bool  sub_07652b0(void* pScriptInst, StringId32 key, U64* pOut);   // [I]
bool  sub_0765430(void* pScriptInst, StringId32 key, float* pOut); // [I]
bool  sub_0765640(void* pScriptInst, StringId32 key, I32* pOut);   // [I]
void  sub_0904440(struct Unk_RigidBodyData* pRigidBody);                      // [I]
void  sub_0a7f140(Process* p);                            // process.cpp [I]
void* sub_09fade0(void* pAnimControl);                    // [I]

// @func 0x007e74c0
// INFERRED: release the platform control (+0x278).
void sub_07e74c0(NdGameObject* pObj)
{
    if (pObj->field_278) {
        sub_08a15a0(pObj->field_278, pObj);
        pObj->field_278 = NULL;
    }
}

// @func 0x007e74f0
void sub_07e74f0(NdGameObject* pObj)
{
    if (pObj->field_278)
        sub_08a24a0(pObj->field_278, pObj);
}

// @func 0x007e7510
// Refresh the cached parent space of the bound frame.
void NdGameObject::vf_408(U64 a1)
{
    (void)a1;
    m_boundFrame.sub_0a7b7f0();
}

// @func 0x007e7520
void sub_07e7520(NdGameObject* pObj)
{
    pObj->field_2f0 |= 0x80;
}

// File-local: the handle built by 0x7e7660 sits in an 8-byte stack slot.
struct Unk_GoApHandleSlot
{
    U32 m_value;
    U32 m_unk;          // UNRESOLVED: never written here
};

// @func 0x007e7660
// INFERRED: append a process to the child list (+0x280, next link at +0xa0) unless it is
// already there.
void sub_07e7660(NdGameObject* pObj, Process* p)
{
    Process* head = sub_0898540(&pObj->field_280);
    Process* newHead = p;
    if (head != p) {
        Process* cur = head;
        Process** link = &head;
        for (;;) {
            if (!cur) {
                *link = p;
                newHead = head;
                break;
            }
            link = (Process**)((U8*)cur + 0xa0);
            cur = *link;
            if (cur == p) {
                newHead = head;
                break;
            }
        }
    }
    Unk_GoApHandleSlot h;
    sub_0898520(&h.m_value, newHead);
    pObj->field_280 = h.m_value;
}

// @func 0x007e76d0
// INFERRED: copy up to `max` children into pOut; returns the number copied.
U32 sub_07e76d0(NdGameObject* pObj, Process** pOut, U32 max)
{
    U32 n = 0;
    for (Process* p = sub_0898540(&pObj->field_280); p; p = *(Process**)((U8*)p + 0xa0)) {
        if (n < max)
            pOut[n++] = p;
    }
    return n;
}

// @func 0x007e7710
bool NdGameObject::vf_5f0(U64 a1)
{
    I32 def = 0;
    return ((Unk_GoInfo*)a1)->vf_10(0x56da20e1, &def) != 0;
}

// @func 0x007e7740
// INFERRED: create the +0x2c0 object (0x190 bytes) on first use.
void NdGameObject::vf_448()
{
    if (field_2c0)
        return;
    void* p = operator new(0x190);
    sub_07c6f80(p);
    field_2c0 = (U64)p;
}

// @func 0x007e7a80
void NdGameObject::vf_98()
{
    if (field_198)
        sub_0768630(field_198);
}

// @func 0x007e7aa0
void NdGameObject::vf_228()
{
    if (!field_2e0 || (I16)*(U16*)&field_144 < 0)
        return;
    sub_0c04bb0((void*)field_2e0, this);
    if (!vf_4c0())
        sub_0c049f0((void*)field_2e0, this);
}

// @func 0x007e7b00
void NdGameObject::vf_a0()
{
    void* p = field_2c8;
    const void* pBox = &field_220;
    Locator loc = m_boundFrame.GetLocatorWs();
    Unk_Vec4 pos = loc.m_pos;
    sub_07fe830(p, pBox, &pos, this, 0, 0.0f, 0.0f);
}

// Slots +0xf0 .. +0x110 are typed lookups (key, out) -> found: spawner tag first, then
// the script instance's variable.  Process declares them without parameters (frozen), so
// they are reconstructed as free functions with the observed signatures.
// Proposed: bool vf_f0(StringId32 key, I32* pOut) etc.

// @func 0x007e7b60
// Slot +0xf0: string-id lookup.
bool sub_07e7b60(NdGameObject* pObj, StringId32 key, I32* pOut)
{
    if (pObj->vf_138()) {
        I32 def = 0;
        void* tag = sub_079ea80(*(void**)((U8*)pObj->m_pSpawner + 0x68), key);
        if (!tag) {
            *pOut = 0;
        } else {
            I32 v = sub_079eba0(tag, &def);
            *pOut = v;
            if (v)
                return true;
        }
    }
    if (!pObj->field_198)
        return false;
    return sub_07650d0(pObj->field_198, key, pOut);
}

// @func 0x007e7bf0
// Slot +0xf8: 64-bit lookup.
bool sub_07e7bf0(NdGameObject* pObj, StringId32 key, U64* pOut)
{
    if (U8* pSpawner = (U8*)pObj->vf_138()) {
        U64 def = 0;
        void* tag = sub_079ea80(*(void**)(pSpawner + 0x68), key);
        if (!tag) {
            *pOut = 0;
        } else {
            U64 v = sub_079ebd0(tag, &def);
            *pOut = v;
            if (v)
                return true;
        }
    }
    if (!pObj->field_198)
        return false;
    return sub_07652b0(pObj->field_198, key, pOut);
}

// @func 0x007e7c80
// Slot +0x100: float lookup (default -1).
bool sub_07e7c80(NdGameObject* pObj, StringId32 key, float* pOut)
{
    if (U8* pSpawner = (U8*)pObj->vf_138()) {
        if (void* tag = sub_079ea80(*(void**)(pSpawner + 0x68), key)) {
            float def = -1.0f;
            *pOut = sub_079ebe0(tag, &def);
            return true;
        }
    }
    if (!pObj->field_198)
        return false;
    return sub_0765430(pObj->field_198, key, pOut);
}

// @func 0x007e7d00
// Slot +0x108: int lookup (default -1).
bool sub_07e7d00(NdGameObject* pObj, StringId32 key, I32* pOut)
{
    if (U8* pSpawner = (U8*)pObj->vf_138()) {
        if (void* tag = sub_079ea80(*(void**)(pSpawner + 0x68), key)) {
            I32 def = -1;
            *pOut = sub_079eb40(tag, &def);
            return true;
        }
    }
    if (!pObj->field_198)
        return false;
    return sub_0765640(pObj->field_198, key, pOut);
}

// File-local: the string-id result of sub_07e7d80 sits in its own 8-aligned slot.
struct Unk_GoSidWord { I32 m_value; };

// @func 0x007e7d80
// Slot +0x110: bool lookup through the int, float and string-id slots; a string id is
// true unless it is one of four "false" ids (0xac705629, 0xc6690151, 0xd4326d90,
// 0xe46be2d0).
bool sub_07e7d80(NdGameObject* pObj, StringId32 key, bool* pOut)
{
    typedef bool (*FnI)(NdGameObject*, StringId32, I32*);
    typedef bool (*FnF)(NdGameObject*, StringId32, float*);
    I32 i = 0;
    float f = 0.0f;
    Unk_GoSidWord s = { 0 };
    if (((FnI)(*(void***)pObj)[0x108 / 8])(pObj, key, &i)) {
        *pOut = i != 0;
        return true;
    }
    if (((FnF)(*(void***)pObj)[0x100 / 8])(pObj, key, &f)) {
        *pOut = f != 0.0f;
        return true;
    }
    if (!((FnI)(*(void***)pObj)[0xf0 / 8])(pObj, key, &s.m_value))
        return false;
    switch ((U32)s.m_value) {
    case 0xac705629: case 0xc6690151: case 0xd4326d90: case 0xe46be2d0:
        *pOut = false;
        break;
    default:
        *pOut = true;
        break;
    }
    return true;
}

// @func 0x007e7e50
// INFERRED: slot +0x5a0.  Single rigid body: sub_0904440 unless keyframed without
// +0xf8; the composite-body loop has no effect [V].  UNRESOLVED: returns a value
// (declared void).
void NdGameObject::vf_5a0()
{
    U8* rb = (U8*)vf_388();
    if (rb) {
        if ((*(U32*)(rb + 0xac) & 0xe000) == 0x6000 || *(void**)(rb + 0xf8))
            sub_0904440((Unk_RigidBodyData*)rb);
        return;
    }
    U8* pBody = (U8*)field_210;
    if (!pBody)
        return;
    U32 n = *(U32*)(pBody + 0x10);
    U8* bodies = *(U8**)(pBody + 0x48);
    for (U32 i = 0; i < n; i++) {
        U8* b = bodies + (U64)i * 0x120;
        if ((*(U32*)(b + 0xac) & 0xe000) == 0x6000 || *(void**)(b + 0xf8))
            return;
    }
}

// @func 0x007e7ef0
// Debug text: " @{x,y,z}" of the world position [string].
void NdGameObject::vf_130(char* buf, int size)
{
    if (!buf || size <= 0)
        return;
    Locator loc = m_boundFrame.GetLocatorWs();
    float p[4];
    _mm_storeu_ps(p, loc.m_pos.m);
    snprintf(buf, (I64)size, " @{%6.2f,%6.2f,%6.2f}", (double)p[0], (double)p[1], (double)p[2]);
    buf[(I64)size - 1] = 0;
}

// @func 0x007e7f60
// INFERRED: initialise a 0x44-byte settings block: zero, +0x28 = 1.0, +0x40 = 0.5.
void sub_07e7f60(U8* p)
{
    memset(p, 0, 0x40);
    *(float*)(p + 0x40) = 0.5f;
    *(float*)(p + 0x28) = 1.0f;
}

// @func 0x007e8050
void NdGameObject::vf_88()
{
    sub_0a7f140(this);
}

// @func 0x007e8060
void NdGameObject::vf_590()
{
}

// @func 0x007e8070
// INFERRED: debug text of the base anim layer: "apReference" unless the layer's
// +0x180 is set.
const char* sub_07e8070(NdGameObject* pObj)
{
    const char* pName = "apReference";
    if (pObj && pObj->field_150) {
        if (void* l = sub_09fade0(pObj->field_150)) {
            if (U8* s = (U8*)sub_09fbd30(l)) {
                if (*(U32*)(s + 0x180))
                    pName = "";
            }
        }
    }
    return pName;
}

// ===========================================================================
// Draw-control forwarding, anim data copy, debug flags, rigid-body iteration
// ===========================================================================
U64   sub_0acf0d0(void* pDrawControl, U64 a, U64 b, U64 c, U32 d);   // draw-control.cpp [I]
void  sub_09ff2d0(void* pPool, void* pAnimData, U32 a);              // anim-mgr [I]
void* sub_0c812c0(U64 size, const U32* pAlign, U32 a);               // allocator [I]
void  sub_0a7e430(Process* p, char* flagsOut);                       // process.cpp: Process slot +0x148 [I]
U32   sub_0921e90(void* pBody);                                      // composite-body.cpp [I]
bool  sub_090f070(void* pRigidBody);                                 // [I]
void* sub_0aa82a0(U32 a);                                            // [I]
bool  sub_0aaa8a0(void* p, const Unk_Vec4* pPos);                    // [I]
void  sub_0a802a0(Process* p, void* pState);                         // process.cpp: go to state [I]
extern U8 g_1646488[];                                               // NdGameObject state "Active" descriptor [I]
U32   sub_08d2850(void* p);                                          // element count [I]
void* AllocEntry(void* manager) __asm__("_ZN29Unk_ProbeTreeWeightControlMgr10AllocEntryEv"); // 0xb229c0
extern void* g_1961b78;                                              // probe-tree weight-control allocator [I]
void  sub_0afbf50(void* pInst, void* pControls);                     // [I]
void  sub_0afb9e0(void* pInst, U64 a, U64 b);                        // [I]
bool  sub_0afc500(void* pInst, float a, float b, float c, float d);  // [I]

// @func 0x007e2990
// Forward to the draw control; the fifth argument comes from the stack [V].
// UNRESOLVED: the declared slot has four arguments.
U32 NdGameObject::vf_2c8(U64 a1, U64 a2, U64 a3, U64 a4)
{
    if (!field_148)
        return 0;
    return (U32)sub_0acf0d0(field_148, a1, a3, a4, 0);
}

// @func 0x007e80c0
void sub_07e80c0()
{
}

// @func 0x007e83e0
void sub_07e83e0()
{
}

// @func 0x007e94c0
// INFERRED: give an anim data block its own copy of the joint array
// (0x30 bytes per joint, count at (+0x28)->+0xc): the old one moves to +0x110.
void sub_07e94c0(U8* pAnim)
{
    sub_09ff2d0(g_172ad80, pAnim, 0);
    U64 size = (U64)*(U16*)(*(U8**)(pAnim + 0x28) + 0xc) * 0x30;
    // Q14: Align the local to match its stack slot.
    alignas(16) U32 align = 0x31;
    void* p = sub_0c812c0(size, &align, 0x10);
    memcpy(p, *(void**)(pAnim + 0x108), size);
    *(void**)(pAnim + 0x110) = *(void**)(pAnim + 0x108);
    *(void**)(pAnim + 0x108) = p;
    *(U64*)(pAnim + 0x130) = 0;
    *(U32*)(pAnim + 0x138) = 0;
}

// @func 0x007e97d0
// Debug flag letters: Process flags, then A/B/J from the anim control's skeleton flags
// and e/E for the physics state.
void NdGameObject::vf_148(char* flagsOut)
{
    sub_0a7e430(this, flagsOut);
    if (field_150) {
        U16 f = **(U16**)((U8*)field_150 + 0x18);
        if (f & 8)
            flagsOut[3] = 'A';
        if (f & 0x10)
            flagsOut[4] = 'B';
        if (f & 0x20)
            flagsOut[5] = 'J';
    }
    void* pBody = field_210;
    void* rb = (void*)vf_388();
    if (pBody) {
        U32 n = *(U32*)((U8*)pBody + 0x10);
        U32 k = sub_0921e90(pBody);
        if (n == k)
            flagsOut[6] = 'E';
        else if (k)
            flagsOut[6] = 'e';
    } else if (rb && sub_090f070(rb)) {
        flagsOut[6] = 'E';
    }
}

// @func 0x007e9870
// INFERRED: debug text of the body count when the position passes a test; the text is
// not used [V].
void NdGameObject::vf_598()
{
    Locator loc = m_boundFrame.GetLocatorWs();
    void* pBody = field_210;
    void* rb = (void*)vf_388();
    if (!pBody && !rb)
        return;
    Unk_Vec4 pos = _mm_blend_ps(loc.m_pos.m, _mm_set1_ps(1.0f), 8);   // w from 0x1121170
    if (!sub_0aaa8a0(sub_0aa82a0(0), &pos))
        return;
    char buf[0x40];
    snprintf(buf, 0x3f, "%u", pBody ? *(U32*)((U8*)pBody + 0x10) : 1u);
}

// @func 0x007e9920
void NdGameObject::vf_128()
{
}

// @func 0x007e9930
// INFERRED: find entry 0x3d27700 in the anim data's (+0x148) list (0x18-byte stride)
// and link it with the +0x360 / +0x368 objects.
void sub_07e9930(NdGameObject* pObj)
{
    U8* e = *(U8**)((U8*)pObj->field_158 + 0x148);
    if (!e)
        return;
    for (; *(U32*)e; e += 0x18) {
        if (*(U32*)e == 0x3d27700) {
            *(U32*)(e + 0x10) = 0x10;
            U64 p = pObj->field_368;
            *(U64*)(e + 8) = p;
            e[0x14] = (e[0x14] & 0xfc) | 1;
            *(U64*)(p + 8) = pObj->field_360;
            return;
        }
    }
}

// @func 0x007e9990
void sub_07e9990()
{
}

// @func 0x007e99a0
// INFERRED: forward to slot +0x5b8 of the owner object at +8 (state helper).
void sub_07e99a0(U8* pState)
{
    NdGameObject* pObj = *(NdGameObject**)(pState + 8);
    pObj->vf_5b8();
}

// @func 0x007e9f20
// Pointer array at +0x338 (three entries).
U64 sub_07e9f20(NdGameObject* pObj, int i)
{
    return (&pObj->field_338)[i];
}

// @func 0x007e9f30
// INFERRED: store p into array i slot j; when i+1 equals slot +0x4f0 count the +0x350
// counter.
void sub_07e9f30(NdGameObject* pObj, int i, U32 j, U64 p)
{
    if (!p)
        return;
    ((U64*)(&pObj->field_338)[i])[j] = p;
    if (i + 1 == (int)pObj->vf_4f0())
        pObj->field_350++;
}

// @func 0x007e9f70
void sub_07e9f70()
{
}

// State object of NdGameObject::Active (vtable at 0x14e1b18, owner at +0x10) [V].
struct NdGameObject_ActiveState
{
    virtual void vf_00();
    U64   m_08;
    void* m_pOwner;   // +0x10
};

// @func 0x007e9f80
// NdGameObject::Active::$StateFactory [N: DB name].
void* NdGameObject_Active_StateFactory(void* pOwner)
{
    NdGameObject_ActiveState* s = (NdGameObject_ActiveState*)operator new(0x18);
    new (s) NdGameObject_ActiveState;
    s->m_pOwner = pOwner;
    return s;
}

// @func 0x007e9fb0
// INFERRED: go to the Active state.
void NdGameObject::vf_58()
{
    sub_0a802a0(this, g_1646488);
}

// @func 0x007e9fc0
// INFERRED: number of rigid bodies plus composite sub-elements (1 for a single body).
U32 sub_07e9fc0(NdGameObject* pObj)
{
    U8* pBody = (U8*)pObj->field_210;
    if (!pBody)
        return pObj->vf_388() != 0;
    U32 n = *(U32*)(pBody + 0x10);
    for (U64 i = 0; i < *(U32*)(pBody + 0x2c); i++) {
        void** arr = *(void***)(pBody + 0x78);
        n += sub_08d2850(arr ? arr[i] : NULL);
    }
    return n;
}

// Iterator over the rigid bodies of an object and then the elements of its composite
// sub-objects [V: 0x7ea040 / 0x7ea140 / 0x7ea240].
struct Unk_GoBodyIter
{
    NdGameObject* m_pObj;   // +0x00
    U32 m_body;             // +0x08
    U32 m_sub;              // +0x0c
    U32 m_elem;             // +0x10
};

// @func 0x007ea040
// INFERRED: start the iteration; returns the first element.
void* sub_07ea040(Unk_GoBodyIter* it, NdGameObject* pObj)
{
    it->m_pObj = pObj;
    *(U64*)&it->m_body = 0;
    it->m_elem = 0;
    U8* pBody = (U8*)pObj->field_210;
    U32 b = it->m_body;
    if (!pBody) {
        if (b)
            return NULL;
        it->m_body = 1;
        return (void*)pObj->vf_388();
    }
    if (b < *(U32*)(pBody + 0x10)) {
        it->m_body = b + 1;
        return *(U8**)(pBody + 0x48) + (U64)b * 0x120;
    }
    while (it->m_sub < *(U32*)(pBody + 0x2c)) {
        void** arr = *(void***)(pBody + 0x78);
        U8* s = arr ? (U8*)arr[it->m_sub] : NULL;
        if (sub_08d2850(s)) {
            U32 e = it->m_elem++;
            U8* base = *(U8**)(s + 0x58);
            return base ? base + (U64)e * 0x60 : NULL;
        }
        it->m_elem = 0;
        it->m_sub++;
    }
    return NULL;
}

// @func 0x007ea140
// INFERRED: next element.
void* sub_07ea140(Unk_GoBodyIter* it)
{
    NdGameObject* pObj = it->m_pObj;
    U8* pBody = (U8*)pObj->field_210;
    U32 b = it->m_body;
    if (!pBody) {
        if (b)
            return NULL;
        it->m_body = 1;
        return (void*)pObj->vf_388();
    }
    if (b < *(U32*)(pBody + 0x10)) {
        it->m_body = b + 1;
        return *(U8**)(pBody + 0x48) + (U64)b * 0x120;
    }
    while (it->m_sub < *(U32*)(pBody + 0x2c)) {
        void** arr = *(void***)(pBody + 0x78);
        U8* s = arr ? (U8*)arr[it->m_sub] : NULL;
        U32 e = it->m_elem;
        if (e < sub_08d2850(s)) {
            it->m_elem = it->m_elem + 1;
            U8* base = *(U8**)(s + 0x58);
            return base ? base + (U64)it->m_elem * 0 + (U64)e * 0x60 : NULL;
        }
        it->m_elem = 0;
        it->m_sub++;
    }
    return NULL;
}

// @func 0x007ea240
// INFERRED: current composite sub-object.
void* sub_07ea240(Unk_GoBodyIter* it)
{
    U32 idx = it->m_sub;
    U8* pBody = (U8*)it->m_pObj->field_210;
    void* pResult = NULL;
    void** arr = *(void***)(pBody + 0x78);
    if (arr && *(U32*)(pBody + 0x2c) > idx)
        pResult = arr[idx];
    return pResult;
}

// @func 0x007ea3a0
// World locator of the object, returned by value (sret).
Locator NdGameObject::vf_618()
{
    return m_boundFrame.GetLocatorWs();
}

// Probe-tree weight control entry (list at +0x2f8, linked through +0x10) [V].
struct Unk_GoWeightControl
{
    StringId32 m_id;       // +0x00
    float      m_target;   // +0x04
    float      m_current;  // +0x08 (1.0 when created)
    float      m_speed;    // +0x0c
    Unk_GoWeightControl* m_pNext;   // +0x10
};

// @func 0x007ea3c0
// INFERRED: set probe-tree weight control `id` (created on demand); speed 0 applies it
// at once to every instance.
void NdGameObject::vf_580(U64 a1, float f1, float f2)
{
    StringId32 id = (StringId32)a1;
    if (!id || !g_1961b78)
        return;
    Unk_GoWeightControl* c = (Unk_GoWeightControl*)field_2f8;
    while (c && c->m_id != id)
        c = c->m_pNext;
    if (!c) {
        c = (Unk_GoWeightControl*)AllocEntry(g_1961b78);
        c->m_id = id;
        c->m_pNext = (Unk_GoWeightControl*)field_2f8;
        c->m_current = 1.0f;
        field_2f8 = c;
    }
    c->m_target = f1;
    c->m_speed = f2;
    if (f2 != 0.0f)
        return;
    c->m_current = f1;
    Unk_GoDrawControl* pDc = (Unk_GoDrawControl*)field_148;
    if (!pDc)
        return;
    for (U32 i = 0; i < pDc->m_numEntries; i++) {
        Unk_GoMeshEntry* e = &pDc->m_pEntries[i];
        for (U32 j = 0; j < e->m_numInst; j++)
            if (e->m_inst[j].m_pInst)
                sub_0afbf50(e->m_inst[j].m_pInst, field_2f8);
    }
}

// @func 0x007ea530
// INFERRED: re-apply the probe-tree weight controls to every instance.
void sub_07ea530(NdGameObject* pObj)
{
    Unk_GoDrawControl* pDc = (Unk_GoDrawControl*)pObj->field_148;
    if (!pDc)
        return;
    for (U32 i = 0; i < pDc->m_numEntries; i++) {
        Unk_GoMeshEntry* e = &pDc->m_pEntries[i];
        for (U32 j = 0; j < e->m_numInst; j++)
            if (e->m_inst[j].m_pInst)
                sub_0afbf50(e->m_inst[j].m_pInst, pObj->field_2f8);
    }
}

// @func 0x007ea770
void sub_07ea770(NdGameObject* pObj, U64 a, U64 b)
{
    Unk_GoDrawControl* pDc = (Unk_GoDrawControl*)pObj->field_148;
    if (!pDc)
        return;
    for (U32 i = 0; i < pDc->m_numEntries; i++) {
        Unk_GoMeshEntry* e = &pDc->m_pEntries[i];
        for (U32 j = 0; j < e->m_numInst; j++)
            if (e->m_inst[j].m_pInst)
                sub_0afb9e0(e->m_inst[j].m_pInst, a, b);
    }
}

// @func 0x007ea820
void sub_07ea820()
{
}

// @func 0x007ea830
// INFERRED: apply four floats to every instance; true when any accepted.
bool sub_07ea830(NdGameObject* pObj, float a, float b, float c, float d)
{
    Unk_GoDrawControl* pDc = (Unk_GoDrawControl*)pObj->field_148;
    if (!pDc)
        return false;
    bool any = false;
    for (U32 i = 0; i < pDc->m_numEntries; i++) {
        Unk_GoMeshEntry* e = &pDc->m_pEntries[i];
        for (U32 j = 0; j < e->m_numInst; j++)
            if (e->m_inst[j].m_pInst)
                any |= sub_0afc500(e->m_inst[j].m_pInst, a, b, c, d);
    }
    return any;
}

// ===========================================================================
// Process lookup helpers, ambient occluders, misc slots
// ===========================================================================
Process* sub_0a7a540(Unk_ProcessMgr* pMgr, StringId32 id);      // process-mgr.cpp [I]
void  sub_0c81070(void* p);                                     // operator delete[]
float sub_0afc6d0(void* pInst, float a, float b);               // [I]
extern void* g_1961cd8;                                         // ambient-occluder manager [I]
void  sub_0b25a10(void* pMgr, void* pList, U32 a);              // [I] enable
void  sub_0b25b70(void* pMgr, void* pList);                     // [I]
void  sub_0b25c30(void* pMgr, void* pList, U32 a);              // [I]
void  sub_0b25ad0(void* pMgr, void* pList);                     // [I] disable
void  sub_0b25bd0(void* pMgr, void* pList);                     // [I]
void  sub_0b25cf0(void* pMgr, void* pList);                     // [I]
void  sub_0845390(void* p);                                     // ctor (0x110 bytes) [I]
void  sub_0845450(void* p, NdGameObject* pObj, U32 a);          // [I]
void  sub_08478e0(void* p);                                     // ctor (0x14a0 bytes) [I]
void  sub_0847970(void* p, NdGameObject* pObj);                 // [I]
void  sub_0847a80(void* p, U32 a);                              // [I]
void  sub_08477a0(void* pDst, void* pSrc);                      // [I] relocate
void  sub_08479c0(void* pDst, void* pSrc);                      // [I] relocate
void  sub_0ad2400(void* pDrawControl, bool b);                  // draw-control.cpp [I]
void  sub_0ad2480(void* pDrawControl);                          // draw-control.cpp [I]

// @func 0x007ea930
// INFERRED: walk every instance while sub_0afc6d0(a, b) stays below the constant at
// 0x1121238 (result unused) [V].
void sub_07ea930(NdGameObject* pObj, float a, float b)
{
    Unk_GoDrawControl* pDc = (Unk_GoDrawControl*)pObj->field_148;
    if (!pDc)
        return;
    for (U32 i = 0; i < pDc->m_numEntries; i++) {
        Unk_GoMeshEntry* e = &pDc->m_pEntries[i];
        for (U32 j = 0; j < e->m_numInst; j++) {
            if (e->m_inst[j].m_pInst && sub_0afc6d0(e->m_inst[j].m_pInst, a, b) >= 1.0f)   // UNRESOLVED: constants 0x1121234/0x1121238
                return;
        }
    }
}

// @func 0x007eaa10
// INFERRED: game object by user id (NULL when the process is not an NdGameObject).
NdGameObject* sub_07eaa10(StringId32 id)
{
    Process* p = sub_0a7a3d0(&g_1769bb0, id);
    return sub_07dbfd0(p);   // inlined [V]
}

// @func 0x007eaa60
Process* sub_07eaa60(StringId32 id)
{
    return sub_0a7a540(&g_1769bb0, id);
}

// @func 0x007eaa70
// INFERRED: game object by name.
NdGameObject* sub_07eaa70(const char* name)
{
    Process* p = sub_0a7a3d0(&g_1769bb0, StringToStringId(name, true));
    return sub_07dbfd0(p);   // inlined [V]
}

// Ambient-occluder lists of an object (three kinds); the enabled flags are named by the
// asserts in Shutdown [N: '!m_ambientOccludersEnabled', '!m_cubemapAmbientOccludersEnabled',
// '!m_volumeAmbientOccludersEnabled'].
struct Unk_GoAmbientOccluders
{
    void* m_pItems;              // +0x00 (0x40 bytes each)
    U32   m_numItems;            // +0x08
    U32   m_maxItems;            // +0x0c
    U8    pad_10[0x10];
    void* m_pAux;                // +0x20 (0x30 bytes each)
    bool  m_ambientOccludersEnabled;          // +0x28
    U8    pad_29[7];
    void* m_pCubemapItems;       // +0x30 (0xa0 bytes each)
    U32   m_numCubemapItems;     // +0x38
    U32   m_maxCubemapItems;     // +0x3c
    U8    pad_40[0x10];
    void* m_pCubemapAux;         // +0x50 (0x30 bytes each)
    bool  m_cubemapAmbientOccludersEnabled;   // +0x58
    U8    pad_59[7];
    void* m_pVolumeItems;        // +0x60 (0x90 bytes each)
    U32   m_numVolumeItems;      // +0x68
    U32   m_maxVolumeItems;      // +0x6c
    U8    pad_70[0x10];
    void* m_pVolumeAux;          // +0x80 (0x30 bytes each)
    bool  m_volumeAmbientOccludersEnabled;    // +0x88
};

// @func 0x007eaad0
void sub_07eaad0(Unk_GoAmbientOccluders* ao)
{
    ao->m_pAux = NULL;
    ao->m_ambientOccludersEnabled = false;
    ao->m_pCubemapAux = NULL;
    ao->m_cubemapAmbientOccludersEnabled = false;
    ao->m_pVolumeAux = NULL;
    ao->m_volumeAmbientOccludersEnabled = false;
    ao->m_pItems = NULL;
    ao->m_numItems = 0;
    ao->m_pCubemapItems = NULL;
    ao->m_numCubemapItems = 0;
    ao->m_pVolumeItems = NULL;
    ao->m_numVolumeItems = 0;
}

void Shutdown(Unk_GoAmbientOccluders* ao);

// @func 0x007eab30
void sub_07eab30(Unk_GoAmbientOccluders* ao)
{
    Shutdown(ao);
}

// @func 0x007eab40
// Shutdown [N: __FUNCTION__ string]: free the lists under allocator context 0x2f.
void Shutdown(Unk_GoAmbientOccluders* ao)
{
    Unk_AllocContext ctx = { 0x2f };
    PushAllocator(&ctx, "", 0, "");
    if (ao->m_ambientOccludersEnabled)
        RECON_ASSERT_FAIL("!m_ambientOccludersEnabled", s_file, "Shutdown", "", 0x1c5c);
    if (ao->m_cubemapAmbientOccludersEnabled)
        RECON_ASSERT_FAIL("!m_cubemapAmbientOccludersEnabled", s_file, "Shutdown", "", 0x1c5d);
    if (ao->m_volumeAmbientOccludersEnabled)
        RECON_ASSERT_FAIL("!m_volumeAmbientOccludersEnabled", s_file, "Shutdown", "", 0x1c5e);
    if (ao->m_pAux)
        sub_0c81070(ao->m_pAux);
    ao->m_pAux = NULL;
    if (ao->m_pCubemapAux)
        sub_0c81070(ao->m_pCubemapAux);
    ao->m_pCubemapAux = NULL;
    if (ao->m_pVolumeAux)
        sub_0c81070(ao->m_pVolumeAux);
    ao->m_pVolumeAux = NULL;
    if (ao->m_pItems)
        sub_0c81070(ao->m_pItems);
    ao->m_pItems = NULL;
    ao->m_numItems = 0;
    if (ao->m_pCubemapItems)
        sub_0c81070(ao->m_pCubemapItems);
    ao->m_pCubemapItems = NULL;
    ao->m_numCubemapItems = 0;
    if (ao->m_pVolumeItems)
        sub_0c81070(ao->m_pVolumeItems);
    ao->m_pVolumeItems = NULL;
    ao->m_numVolumeItems = 0;
    PopAllocator();
}

// @func 0x007eacc0
// INFERRED: register the non-empty lists with the ambient-occluder manager.
void sub_07eacc0(Unk_GoAmbientOccluders* ao, U32 a)
{
    U32 nc = ao->m_numCubemapItems;
    U32 nv = ao->m_numVolumeItems;
    if (ao->m_numItems && !ao->m_ambientOccludersEnabled) {
        sub_0b25a10(g_1961cd8, ao, a);
        ao->m_ambientOccludersEnabled = true;
    }
    if (nc && !ao->m_cubemapAmbientOccludersEnabled) {
        sub_0b25b70(g_1961cd8, &ao->m_pCubemapItems);
        ao->m_cubemapAmbientOccludersEnabled = true;
    }
    if (nv && !ao->m_volumeAmbientOccludersEnabled) {
        sub_0b25c30(g_1961cd8, &ao->m_pVolumeItems, a);
        ao->m_volumeAmbientOccludersEnabled = true;
    }
}

// @func 0x007ead60
// INFERRED: unregister the lists.
void sub_07ead60(Unk_GoAmbientOccluders* ao)
{
    U32 nc = ao->m_numCubemapItems;
    U32 nv = ao->m_numVolumeItems;
    if (ao->m_numItems && ao->m_ambientOccludersEnabled) {
        sub_0b25ad0(g_1961cd8, ao);
        ao->m_ambientOccludersEnabled = false;
    }
    if (nc && ao->m_cubemapAmbientOccludersEnabled) {
        sub_0b25bd0(g_1961cd8, &ao->m_pCubemapItems);
        ao->m_cubemapAmbientOccludersEnabled = false;
    }
    if (nv && ao->m_volumeAmbientOccludersEnabled) {
        sub_0b25cf0(g_1961cd8, &ao->m_pVolumeItems);
        ao->m_volumeAmbientOccludersEnabled = false;
    }
}

// @func 0x007eb060
// INFERRED: allocate the three lists (allocator context 0x2f).
void sub_07eb060(Unk_GoAmbientOccluders* ao, U32 n, U32 nc, U32 nv)
{
    Unk_AllocContext ctx = { 0x2f };
    PushAllocator(&ctx, "", 0, "");
    if (n) {
        ao->m_pAux = sub_0c810b0((U64)n * 0x30, 0x10);
        ao->m_pItems = sub_0c810b0((U64)n << 6, 0x10);
        ao->m_numItems = 0;
        ao->m_maxItems = n;
    }
    if (nc) {
        ao->m_pCubemapAux = sub_0c810b0((U64)nc * 0x30, 0x10);
        ao->m_pCubemapItems = sub_0c810b0((U64)nc * 0xa0, 0x10);
        ao->m_numCubemapItems = 0;
        ao->m_maxCubemapItems = nc;
    }
    if (nv) {
        ao->m_pVolumeAux = sub_0c810b0((U64)nv * 0x30, 0x10);
        U8* p = (U8*)sub_0c810b0((U64)nv * 0x90, 0x10);
        for (U64 off = 0; off != (U64)nv * 0x90; off += 0x90)
            *(U64*)(p + off + 0x88) = 0;
        ao->m_pVolumeItems = p;
        ao->m_numVolumeItems = 0;
        ao->m_maxVolumeItems = nv;
    }
    PopAllocator();
}

// The four slots below belong to a derived class whose fields start at +0x180 (or to
// NdGameObject slots +0x3c0 / +0x3c8 overridden there); they use the vtable map entries.

// @func 0x007eb190
// INFERRED: create the +0x180 (0x110 bytes) and optional +0x188 (0x14a0 bytes) helpers.
void NdGameObject::vf_3c0(U64 a1, U64 a2)
{
    U8* self = (U8*)this;
    // Q14: Test the existing helper pointer separately from the creation request.
    const int hasHelper = *(void**)(self + 0x180) != NULL;
    if (!(U32)a1 || hasHelper)
        return;
    *(U32*)(self + 0x190) = (U32)a1;
    *(U32*)(self + 0x194) = (U32)a2;
    void* p = operator new(0x110);
    sub_0845390(p);
    *(void**)(self + 0x180) = p;
    sub_0845450(p, this, *(U32*)(self + 0x190));
    if (!*(U32*)(self + 0x194))
        return;
    void* q = operator new(0x14a0);
    sub_08478e0(q);
    *(void**)(self + 0x188) = q;
    sub_0847970(q, this);
    sub_0847a80(*(void**)(self + 0x188), *(U32*)(self + 0x194));
}

// @func 0x007eb240
// INFERRED: relocate the +0x180 / +0x188 helpers.
void NdGameObject::vf_3c8(U64 a1)
{
    U8* self = (U8*)this;
    U8* src = (U8*)a1;
    sub_08477a0(*(void**)(self + 0x180), *(void**)(src + 0x180));
    sub_08479c0(*(void**)(self + 0x188), *(void**)(src + 0x188));
}

// @func 0x007eb280
U64 NdGameObject::vf_500()
{
    if (field_2e0)
        return ((Unk_GoListener*)field_2e0)->vf_38(this, 0);
    return 0;
}

// @func 0x007eb2a0
// INFERRED: hide (flag 0x1000000 of +0x144) and tell the draw control.
void sub_07eb2a0(NdGameObject* pObj, bool b)
{
    pObj->field_144b[3] |= 1;
    if (pObj->field_148)
        sub_0ad2400(pObj->field_148, b);
}

// @func 0x007eb2c0
void NdGameObject::vf_428()
{
    field_144b[3] |= 1;
    if (field_148)
        sub_0ad2400(field_148, false);
}

// @func 0x007eb2e0
void sub_07eb2e0(NdGameObject* pObj)
{
    pObj->field_144b[3] &= 0xfe;
    if (pObj->field_148)
        sub_0ad2480(pObj->field_148);
}

// @func 0x007eb300
void NdGameObject::vf_430()
{
    field_144b[3] &= 0xfe;
    if (field_148)
        sub_0ad2480(field_148);
}

// @func 0x007eb320
// INFERRED: false for type ids 0x129e4c10 / 0x775bef07 (+0x30), else true unless flag
// 0x20000000 of +0x144 is set.
bool NdGameObject::vf_588()
{
    U32 t = *(U32*)((U8*)this + 0x30);
    if (t == 0x129e4c10 || t == 0x775bef07)
        return 0;
    return !(field_144b[3] & 0x20);
}

// ===========================================================================
// NdGameObject::Active state destructors [N: DB names]
// ===========================================================================
void sub_0a7d4a0(void* pState);   // process.cpp: base state destructor [I]

// @func 0x007eb340
// NdGameObject::Active::~Active (complete): the base state destructor.
void NdGameObject_Active_Dtor(NdGameObject_ActiveState* s)
{
    sub_0a7d4a0(s);
}

// @func 0x007eb350
// NdGameObject::Active::~Active (deleting).
void NdGameObject_Active_DeletingDtor(NdGameObject_ActiveState* s)
{
    sub_0a7d4a0(s);
    operator delete(s);
}

// ===========================================================================
// Phase 3d wave 3 (recon-obj-g): functions left `named` by recon-obj-a.
// ===========================================================================
extern U8 g_1643645[];                                    // debug toggles (two bytes) [I]
extern U8 g_156a579[];                                    // debug toggle [I]

// @func 0x007e7f80
// INFERRED: true when any debug-draw option of the settings block `p` (or of the global
// debug option sets g_1524c08 / g_1524d10) is on.  No callers in the image (table use).
bool sub_07e7f80(const U8* p)
{
    if (g_1524c08[0])
        return true;
    if (*(const U32*)p)
        return true;
    U32 c = *(const U32*)(p + 4);
    if (c & 0xffffff)
        return true;
    if (*(const U32*)(p + 8))
        return true;
    if (c > 0xffffff)
        return true;
    if (*(const U32*)(p + 0xc))
        return true;
    if (*(const U32*)(p + 0x10) & 0xff00ffff)
        return true;
    if (p[0x16] | g_1524d10[0xd4] | g_1524d10[0xd5])
        return true;
    if (*(const U32*)(p + 0x2c))
        return true;
    if (*(const U32*)(p + 0x30) & 0xffffff)
        return true;
    if (*(const U32*)(p + 0x34))
        return true;
    U16 d = *(const U16*)(p + 0x38);
    if ((U8)d)
        return true;
    if (d > 0xff)
        return true;
    if (p[0x3d] | g_1524d10[0xc8] | g_1524d10[0xc9])
        return true;
    if (g_1643645[0] && !g_1643645[1])
        return true;
    return g_156a579[0] != 0;
}

void  ChangeBucket(void* pPool, void* pAnimData, U32 bucket);   // 0x9ff710 [N: DB name] (anim-mgr.cpp)
void  sub_091dd10(void* pCompositeBody, U32 bucket);           // composite body: move to bucket [I]
void  sub_09076a0(void* pBody, U32 bucket);                    // rigid body: move to bucket [I]

// @func 0x007e61e0
// Reparent; when the new parent is in a real bucket (sub_0a7a0e0 != 8) the anim data,
// the composite body (or the single rigid body of slot +0x388) follow it.
void NdGameObject::ChangeParentProcess(Process* pNewParent)
{
    if (!pNewParent) {
        Process::ChangeParentProcess(NULL);
        return;
    }
    if ((I16)m_flags < 0)
        sub_0a7a0e0(&g_1769bb0, this);   // UNRESOLVED: result unused [V]
    U32 bucket = sub_0a7a0e0(&g_1769bb0, pNewParent);
    Process::ChangeParentProcess(pNewParent);
    if (bucket == 8)
        return;
    ChangeBucket(g_172ad80, field_158, bucket);
    void* pBody = field_210;
    void* pRigid = (void*)vf_388();
    if (pBody)
        sub_091dd10(pBody, bucket);
    else if (pRigid)
        sub_09076a0(pRigid, bucket);
}

void* sub_07c6560(void* pSpline);                         // spline-tracker.cpp: spline data [I]
float sub_07c6370(void* pSpline, U32 a);                  // spline-tracker.cpp: distance/length [I]
void  sub_078b000(void* pOut, void* pSplineData) __asm__("_Z11sub_078b000P20Unk_CatmullRomHandlePK14Unk_CatmullRom");         // catmull-rom.cpp: build 16-byte reference

// @func 0x007e79a0
// INFERRED: start following the spline of slot +0x440 (state-script action +0x288 waits on
// process a1, a2 passed through) when `f1` exceeds its current distance.  Stores the curve
// reference at +0x2b0 and the target at +0x284 (FLT_MAX when not started).
bool NdGameObject::vf_458(U64 a1, U64 a2, float f1)
{
    Process* pWait = (Process*)a1;
    void* pTracker = (void*)vf_440();
    if (!pTracker)
        return false;
    void* pData = sub_07c6560(pTracker);
    float cur = sub_07c6370(pTracker, 1);
    if (pData && f1 > cur) {
        sub_076ea40((Unk_SsAction*)field_288, pWait->m_pHandle, pWait->field_8c, (U32)a2);
        U8 ref[16];
        sub_078b000(ref, pData);
        memcpy(field_2b0, ref, 16);
        memcpy(&field_284, &f1, 4);
        return true;
    }
    field_284 = 0x7f7fffff;   // FLT_MAX
    U8 ref[16];
    sub_078b000(ref, NULL);
    memcpy(field_2b0, ref, 16);
    return false;
}

U8*   sub_09b6a30(void* pItem);                           // resource / package lookup [I]; +0x30 -> {count, ids*}
void  sub_0be86a0(U32 id, U32* pList, U32 max);           // add id to a bounded id list [I]
void* sub_09c5c20();                                      // singleton (manager) [I]
struct Unk_IdArray { U32 m_count; U32 m_capacity; U32* m_pData; };
void  sub_09c5f80(void* pMgr, U8* pRes, Unk_IdArray* pOut); // collect ids of a resource [I]

// @func 0x007e80d0
// INFERRED: enumeration callback of sub_07e81d0: collect the skeleton/look ids of one item
// (ids other than 0x76655cc5) plus those the manager sub_09c5c20 reports, into pOut
// (max 32).  The temp id array is allocated in a scoped temp allocator and never freed.
static bool sub_07e80d0(void* pItem, void* pUnused, U32* pOut)
{
    (void)pUnused;
    if (!pItem)
        return true;
    U8* pRes = sub_09b6a30(pItem);
    if (!pRes)
        return true;
    U32* pList = *(U32**)(pRes + 0x30);
    U32 n = pList[0];
    if (n) {
        const U32* pIds = *(U32**)(pList + 2);
        do {
            if (*pIds != 0x76655cc5)
                sub_0be86a0(*pIds, pOut, 0x20);
            ++pIds;
        } while (--n);
    }
    if (sub_09c5c20()) {
        ScopedTempAllocator alloc("", 0, "");
        Unk_IdArray ids;
        ids.m_count = 0;
        ids.m_capacity = 0x20;
        ids.m_pData = (U32*)operator new[](0x80);
        sub_09c5f80(sub_09c5c20(), pRes, &ids);
        for (U32 i = 0; i < ids.m_count; ++i)
            sub_0be86a0(ids.m_pData[i], pOut, 0x20);
    }
    return true;
}

extern U8 g_1121080[];                                     // (0,0,0,1) identity quaternion constant
void  sub_09fe630(void* pRoot, bool (*fn)(void*, void*, U32*), U32* pOut); // walk items [I]
void  sub_09e5630(Locator* pOut, U32 id, const Locator* pLoc);  // [I]
Locator sub_00e8b30(const Locator* pA, void* pArg, const Locator* pWs) __asm__("_Z11sub_00e8b30P27Unk_AnimLayerLocatorVisitorPK18Unk_AnimStateLayerPK7Locator"); // [I]

// @func 0x007e81d0
// INFERRED: for every id collected by sub_07e80d0 from pArg (up to 32), build a locator
// for that id and combine it with the object's world locator.  Returns the number of ids.
U32 sub_07e81d0(NdGameObject* pObj, void* pArg)
{
    if (!pArg)
        return 0;
    Locator unused = pObj->m_boundFrame.GetLocatorWs();   // UNRESOLVED: result unused [V]
    (void)unused;
    U32 ids[32];
    ids[0] = 0;
    sub_09fe630(pArg, sub_07e80d0, ids);
    U32 id = ids[0];
    if (!id)
        return 0;
    U32 n = 1;
    for (;;) {
        Locator l0(_mm_setzero_ps(), _mm_loadu_ps((const float*)g_1121080));
        Locator a;
        sub_09e5630(&a, id, &l0);
        Locator ws = pObj->m_boundFrame.GetLocatorWs();
        Locator b = sub_00e8b30(&a, pArg, &ws);
        if (n > 0x1f)
            break;
        id = ids[n];
        if (!id)
            break;
        ++n;
    }
    return n;
}

struct Unk_PartRequest                // argument of sub_09f3640 (0x30 bytes at least) [V: 0x7e8383..]
{
    U64   field_00;   // UNRESOLVED: not written by 0x7e82d0
    void* m_pDef;     // +0x08
    U32   m_id;       // +0x10
    float m_value;    // +0x14
    U64   field_18;   // +0x18 0
    U8    m_flag;     // +0x20
    U8    field_21;   // +0x21 0
    U8    pad_22[6];
};
bool sub_09f3640(U32 skelId, Unk_PartRequest* pReq, void* pOut) __asm__("_Z11sub_09f3640jPK22Unk_AnimChannelRequestP16Unk_AnimJointSqt");   // [I]

// @func 0x007e82d0
// INFERRED: issue one request (sub_09f3640) per id of the definition's id list (+0x30,
// ids 0x76655cc5 skipped) for the object's skeleton (slot +0x2c0); returns how many
// succeeded.
U32 sub_07e82d0(NdGameObject* pObj, U8* pDef, U32 flag, float value)
{
    U32 n = 0;
    U32* pList = *(U32**)(pDef + 0x30);
    U32 cnt = pList[0];
    if (!cnt)
        return 0;
    const U32* pIds = *(U32**)(pList + 2);
    do {
        if (*pIds != 0x76655cc5) {
            // UNRESOLVED: slot +0x2c0 is declared void; its U32 result is used here [V].
            typedef U32 (*Fn)(NdGameObject*, U64);
            U32 skel = ((Fn)(*(void***)pObj)[0x2c0 / 8])(pObj, 0);
            U32 id = *pIds;
            Locator unused = pObj->m_boundFrame.GetLocatorWs();   // UNRESOLVED: unused [V]
            (void)unused;
            Unk_PartRequest req;
            req.m_pDef = pDef;
            req.m_id = id;
            req.m_value = value;
            req.field_18 = 0;
            req.field_21 = 0;
            req.m_flag = (U8)flag;
            U8 out[0x30];
            n += sub_09f3640(skel, &req, out);
        }
        ++pIds;
    } while (--cnt);
    return n;
}

extern U8 g_11210a0[], g_11210b0[], g_11210c0[], g_11210d0[];   // 0.5 / default sphere / -1 / FLT_MIN splats
bool sub_0c6d560(void* pBounds);                         // bounds valid [I]

// @func 0x007e83f0
// INFERRED: world bounding sphere of an anim-data block (pData +0xf0 -> {min, max,
// sphere}): centre = locator applied to the box centre; radius = half the box diagonal
// (or the default constant when sub_0c6d560 rejects the box).
void sub_07e83f0(void* pUnused, U8* pData, const Locator* pLoc)
{
    (void)pUnused;
    __m128 half = _mm_loadu_ps((const float*)g_11210a0);
    __m128 q = pLoc->m_rot.m;
    __m128* pBox = *(__m128**)(pData + 0xf0);
    __m128 c = _mm_mul_ps(_mm_add_ps(_mm_loadu_ps((float*)pBox), _mm_loadu_ps((float*)(pBox + 1))), half);
    __m128 centre = _mm_add_ps(UnkQ_Rotate(q, c), pLoc->m_pos.m);
    __m128 r;
    bool ok = sub_0c6d560(pBox);
    pBox = *(__m128**)(pData + 0xf0);
    if (ok) {
        __m128 d = _mm_sub_ps(_mm_loadu_ps((float*)(pBox + 1)), _mm_loadu_ps((float*)pBox));
        __m128 x = UnkV_Splat0(UnkV_HSum3(_mm_mul_ps(d, d)));
        r = _mm_mul_ps(UnkV_SafeSqrt(x), half);
    } else {
        r = _mm_loadu_ps((const float*)g_11210b0);
    }
    _mm_storeu_ps((float*)(pBox + 2), _mm_blend_ps(r, centre, 7));
}

// Physics-fx block created by InitPhysFx (0x110 bytes) [V: 0x7e527c stores].
struct Unk_PhysFx
{
    U64 field_00;  U32 field_08;  U32 pad_0c;
    U64 field_10;  U32 field_18;  U8  pad_1c[0xa8 - 0x1c];
    U64 field_a8;  U32 field_b0;  U32 pad_b4;
    U64 field_b8;  U32 field_c0;  U32 pad_c4;
    U64 field_c8;  U32 field_d0;  U32 pad_d4;
    U64 field_d8;  U32 field_e0;  U32 pad_e4;
    U64 field_e8;  U32 field_f0;  U8  pad_f4[0x110 - 0xf4];
    Unk_PhysFx()
        : field_00(0), field_08(0), field_10(0), field_18(0), field_a8(0), field_b0(0),
          field_b8(0), field_c0(0), field_c8(0), field_d0(0), field_d8(0), field_e0(0),
          field_e8(0), field_f0(0) {}
};
void sub_0930aa0(Unk_PhysFx* pFx, void* pTarget, void* pDesc);   // phys-fx init [I]

// @func 0x007e5220
// Name: DB 'InitPhysFx' [string-evidence: assert function name].  Creates the physics-fx
// block of pTarget (+0x48) from the single entry of the object's phys-fx set (slot +0x3a8).
void InitPhysFx(NdGameObject* pObj, U8* pTarget)
{
    // UNRESOLVED: slot +0x3a8 is declared void; it returns the phys-fx set here [V].
    typedef U8* (*Fn)(NdGameObject*);
    U8* pSet = ((Fn)(*(void***)pObj)[0x3a8 / 8])(pObj);
    if (!pSet)
        return;
    if (*(U32*)(pSet + 8) != 1)
        RECON_ASSERT_FAIL("pPhysFxSet->m_count == 1", s_file, "InitPhysFx", "", 0xc82);
    Unk_PhysFx* pFx = new Unk_PhysFx;
    sub_0930aa0(pFx, pTarget, *(void**)pSet);
    *(Unk_PhysFx**)(pTarget + 0x48) = pFx;
}

extern U8 g_1120ef0[];                                   // w-lane constant of the parameter vector
bool sub_0afc910(void* pInst);                           // shader instance has parameters [I]
bool sub_0afcdb0(void* pInst, U32 paramId, Unk_Vec4* pVal); // set vector parameter [I]

// @func 0x007e4180
// INFERRED: set the vector shader parameter `paramId` (w taken from a constant) on every
// shader instance of every mesh of the draw control (+0x148; mesh entries 0x210 bytes,
// instance count at +0x205, instances 0x20 bytes apart).  An instance without parameters
// triggers the slot +0x640 warning.  Returns false when there is no draw control or a set
// fails.
bool sub_07e4180(NdGameObject* pObj, U32 paramId, const Unk_Vec4* pVal)
{
    U8* pDc = (U8*)pObj->field_148;
    if (!pDc)
        return false;
    if (*(U32*)(pDc + 0x20) == 0)
        return true;
    U32 i = 0;
    for (;;) {
        __m128 v = _mm_loadu_ps((const float*)pVal);
        U8* e = *(U8**)(pDc + 0x18) + (U64)i * 0x210;
        if (e[0x205]) {
            v = _mm_blend_ps(v, _mm_loadu_ps((const float*)g_1120ef0), 8);
            U32 j = 0;
            do {
                void* pInst = *(void**)(e + (U64)j * 0x20);
                if (!pInst || !sub_0afc910(pInst)) {
                    pObj->vf_640();
                    return false;
                }
                Unk_Vec4 tmp(v);
                if (!sub_0afcdb0(pInst, paramId, &tmp))
                    return false;
            } while (++j < e[0x205]);
        }
        if (++i >= *(U32*)(pDc + 0x20))
            return true;
        pDc = (U8*)pObj->field_148;
        if (!pDc)
            return false;
    }
}

// @func 0x007e7530
// INFERRED: kill child entries of the +0x280 list.  id >= 0: unlink and kill (slot +0x50)
// every entry of type 0xac710200 (+8) whose id (+0xd0) equals `id`, then store the new list
// head.  id < 0: when the spawner (slot +0x138) has +0x58, kill every entry (up to 256
// collected first).
void sub_07e7530(NdGameObject* pObj, I32 id)
{
    typedef void (*FnKill)(U8*);
    if (id >= 0) {
        U8* head = (U8*)sub_0898540(&pObj->field_280);
        U8** pLink = &head;
        U8* c = head;
        while (c) {
            if (*(U32*)(c + 8) == 0xac710200) {
                U8* d = *pLink;
                if (*(I32*)(d + 0xd0) == id) {
                    *pLink = *(U8**)(c + 0xa0);
                    ((FnKill)(*(void***)d)[0x50 / 8])(d);
                    c = *pLink;
                    continue;
                }
                c = d;
            }
            pLink = (U8**)(c + 0xa0);
            c = *pLink;
        }
        Unk_GoApHandleSlot h;
        sub_0898520(&h.m_value, head);
        pObj->field_280 = h.m_value;
        return;
    }
    sub_07dc720(pObj);   // inlined in the original
}

struct IDrawControl;
struct Unk_CapsuleOccluderSet;
void sub_0ad1a40(IDrawControl*, Process*, const Unk_CapsuleOccluderSet*, Unk_AttachSystem*);
bool MeshesUseAmbientOccluders(void* pDrawCtrl, U32* pId);              // 0xad1260 [N: DB name]
void InitMeshAmbientOccluders(void* pDrawCtrl);                         // 0xad18d0 [N: DB name]
void sub_0ad11e0(void* pDrawCtrl, U32 id);                              // draw-control.cpp [I]

// @func 0x007ea270
// Name: DB 'AddAmbientOccludersToDrawControl' [string-evidence: assert function name].
// Slot +0x610.  The occluder set is looked up by `id`, else through the DC map
// (0x894e0ea7 in module 0x8b12d629), else by the id of slot +0x278.
void NdGameObject::vf_610(U64 a1)
{
    U32 id = (U32)a1;
    void* pOccluders = LookupPointerOrDefault(id, NULL);
    if (!pOccluders) {
        const Unk_DcMap* pMap = (const Unk_DcMap*)sub_0bc4d50(0x894e0ea7, 0x8b12d629, NULL);
        if (pMap) {
            I32 idx = sub_0bc48a0(pMap, id);
            if (idx != -1)
                pOccluders = LookupPointerOrDefault(*(const U32*)((const U8*)pMap->m_values[idx] + 4), NULL);
        }
        if (!pOccluders) {
            U32 alt = vf_278();
            pOccluders = NULL;
            if (alt)
                pOccluders = LookupPointerOrDefault(alt, NULL);
        }
    }
    U32 localId = id;
    bool added = false;
    if (pOccluders && field_168) {
        sub_0ad1a40((IDrawControl*)field_148, this, (const Unk_CapsuleOccluderSet*)pOccluders,
                     (Unk_AttachSystem*)field_168);
        added = true;
    }
    if (MeshesUseAmbientOccluders(field_148, &localId)) {
        if (added) {
            sub_09cb5f0(localId);
            RECON_ASSERT_FAIL("false", s_file, "AddAmbientOccludersToDrawControl", "", 0x1a80);
        }
        InitMeshAmbientOccluders(field_148);
    }
    sub_0ad11e0(field_148, localId);
}

extern void* g_1961cd8;                       // ambient-occluder manager [I]

// @func 0x007eadf0
// INFERRED: remove the cubemap occluder whose key (+0x80) is pKey: the last record
// (0xa0 bytes, aux 0x30) moves into its place; the manager hears about it when the list
// becomes empty.
void sub_07eadf0(Unk_GoAmbientOccluders* ao, void* pKey)
{
    U32 n = ao->m_numCubemapItems;
    if (!n)
        return;
    U8* items = (U8*)ao->m_pCubemapItems;
    U32 i = 0;
    while (*(void**)(items + (U64)i * 0xa0 + 0x80) != pKey) {
        if (++i >= n)
            return;
    }
    U32 last = n - 1;
    if (i < last) {
        U8* d = items + (U64)i * 0xa0;
        U8* src = items + (U64)last * 0xa0;
        memcpy(d, src, 0x80);
        *(U32*)(d + 0x90) = *(U32*)(src + 0x90);
        memcpy(d + 0x80, src + 0x80, 0x10);
        U8* aux = (U8*)ao->m_pCubemapAux;
        memcpy(aux + (U64)i * 0x30, aux + (U64)last * 0x30, 0x24);
        n = ao->m_numCubemapItems;
    }
    ao->m_numCubemapItems = --n;
    if (n == 0 && ao->m_cubemapAmbientOccludersEnabled) {
        sub_0b25bd0(g_1961cd8, &ao->m_pCubemapItems);
        ao->m_cubemapAmbientOccludersEnabled = false;
    }
}

// @func 0x007eaf30
// INFERRED: as sub_07eadf0 for the volume occluders (records 0x90 bytes, key at +0x70).
void sub_07eaf30(Unk_GoAmbientOccluders* ao, void* pKey)
{
    U32 n = ao->m_numVolumeItems;
    if (!n)
        return;
    U8* items = (U8*)ao->m_pVolumeItems;
    U32 i = 0;
    while (*(void**)(items + (U64)i * 0x90 + 0x70) != pKey) {
        if (++i >= n)
            return;
    }
    U32 last = n - 1;
    if (i < last) {
        U8* d = items + (U64)i * 0x90;
        U8* src = items + (U64)last * 0x90;
        memcpy(d, src, 0x90);
        U8* aux = (U8*)ao->m_pVolumeAux;
        memcpy(aux + (U64)i * 0x30, aux + (U64)last * 0x30, 0x24);
        n = ao->m_numVolumeItems;
    }
    ao->m_numVolumeItems = --n;
    if (n == 0 && ao->m_volumeAmbientOccludersEnabled) {
        sub_0b25cf0(g_1961cd8, &ao->m_pVolumeItems);
        ao->m_volumeAmbientOccludersEnabled = false;
    }
}

// @func 0x007e3ba0
// INFERRED: apply spawn options (a1 = definition): +0x28 bucket (0..4) -> reparent under
// the manager's bucket root; +0xc bit 0x20 draw-control flag 0x4000000, bit 8 create the
// slot +0x448 object when slot +0x440 has none, bit 4 create the targetable (+0x170) with
// one spot per attach point (+0x168 count at +4).  Returns 0.
U32 NdGameObject::vf_360(U64 a1)
{
    U8* pDef = (U8*)a1;
    U32 bucket = *(U32*)(pDef + 0x28);
    if (bucket <= 4)
        ChangeParentProcess(*(Process**)((U8*)&g_1769bb0 + 0x128 + (U64)(bucket + 2) * 8));
    U32 f = *(U32*)(pDef + 0xc);
    if ((f & 0x20) && field_148) {
        sub_0ad0930(field_148, 0x4000000);
        f = *(U32*)(pDef + 0xc);
    }
    if ((f & 8) && !vf_440())
        vf_448();
    if ((*(U8*)(pDef + 0xc) & 4) && !field_170) {
        Unk_Targetable* pT = new Unk_Targetable(this);
        field_170 = pT;
        U8* pAttach = (U8*)field_168;
        if (pAttach && *(U32*)(pAttach + 4)) {
            Unk_TargetSpot spot;
            spot.m_attachIdx = 0;
            pT->AddSpot(0, spot);
            for (U32 i = 1; i < *(U32*)(pAttach + 4); ++i) {
                Unk_TargetSpot sp;
                sp.m_attachIdx = (U8)i;
                ((Unk_Targetable*)field_170)->AddSpot(i, sp);
            }
        }
    }
    return 0;
}

extern U8 g_1120f70[];                       // (-0,-0,-0,+0) sign mask (quaternion conjugate)

// INFERRED: walk up the binding chain to the first object with the platform flag
// (+0x145 bit 0x20); returns its rigid body (the object's own one from slot +0x418 if
// it is the platform itself).
static inline RigidBody* FindPlatformBody(NdGameObject* pObj)
{
    typedef RigidBody* (*Fn)(NdGameObject*, U64);
    RigidBody* pBody = ((Fn)(*(void***)pObj)[0x418 / 8])(pObj, 0);
    while (pObj) {
        if (pObj->field_144b[1] & 0x20)
            return pBody;
        pBody = pObj->sub_07cdf20();
        pObj = (NdGameObject*)pObj->sub_07cdfc0();
    }
    return NULL;
}

// @func 0x007e6080
// INFERRED: platform-relative locator -> world (identity when not on a platform).
Locator sub_07e6080(NdGameObject* pObj, const Locator* pIn)
{
    Locator r = *pIn;
    RigidBody* pBody = FindPlatformBody(pObj);
    if (pBody) {
        __m128 q = pBody->m_loc.m_rot.m;
        r.m_pos = _mm_add_ps(UnkQ_Rotate(q, pIn->m_pos.m), pBody->m_loc.m_pos.m);
        r.m_rot = UnkQ_Mul(q, pIn->m_rot.m);
    }
    return r;
}

// @func 0x007e5f20
// INFERRED: world locator -> relative to the platform body (inverse of sub_07e6080).
Locator sub_07e5f20(NdGameObject* pObj, const Locator* pIn)
{
    Locator r = *pIn;
    RigidBody* pBody = FindPlatformBody(pObj);
    if (pBody) {
        __m128 q = pBody->m_loc.m_rot.m;
        __m128 d = _mm_sub_ps(pIn->m_pos.m, pBody->m_loc.m_pos.m);
        r.m_pos = UnkQ_InvRotate(q, d);
        r.m_rot = UnkQ_Mul(_mm_xor_ps(q, _mm_loadu_ps((const float*)g_1120f70)), pIn->m_rot.m);
    }
    return r;
}

U32   sub_0a0c2a0(void* pEventData) __asm__("_Z11sub_0a0c2a0PKv");                      // event-data type id [I]
void* sub_0a0c330(void* pEventData, U32 key) __asm__("_Z11sub_0a0c330PKvj");             // event-data parameter by key [I]
U32   sub_09d4640(void* pParam) __asm__("_Z11sub_09d4640PKv");                          // parameter -> string id [I]
void  sub_084b110(I32 p, U32 id, bool q, float a, float b);   // [I]
// The sink event of vf_2f8 is an Unk_EffInfo (constructor 0x7b8050, 0x190 bytes; unk/game-object.h).

// File-local: the four message parameters of vf_2f8 are call temporaries (their stack
// slots are never shared with the event record).  INFERRED: a boxed-value class whose
// constructors write the type and the low word (user id) or the whole value (empty).
struct Unk_GoBoxArg : Unk_BoxedValue
{
    explicit Unk_GoBoxArg(U32 v) { m_type = 3; *(U32*)&m_value = v; }
    Unk_GoBoxArg() { m_type = 0; m_value = 0; }
};

static inline void sub_07e2810_Broadcast(U32 id, const Unk_GoBoxArg& p0, const Unk_GoBoxArg& p1,
                                         const Unk_GoBoxArg& p2, const Unk_GoBoxArg& p3)
{
    sub_0777390(&g_1642b90, id, &p0, &p1, &p2, &p3);
}

// @func 0x007e2810
// INFERRED: per-entry handler (a1 = entry with event data at +8).  Data of type 0x861f7f79
// forwards the string id parameter 0x89e96364 to the state-script manager (kind 3) and
// stops; type 0x73813f32 first calls sub_084b110(id, 1, -1).  Then the sink object (+0x160)
// gets the entry through its slots +0x38 / +0x40.
// Message broadcast via sub_0777390 (ss-manager.cpp).
void NdGameObject::vf_2f8(U64 a1)
{
    U8* pEntry = (U8*)a1;
    U32 type = sub_0a0c2a0(*(void**)(pEntry + 8));
    // Q14: the two type tests are written in the reverse of the order the code compares them.
    if (type == 0x861f7f79) {
        void* pParam = sub_0a0c330(*(void**)(pEntry + 8), 0x89e96364);
        if (!pParam)
            return;
        U32 id = sub_09d4640(pParam);
        if (!id)
            return;
        // broadcast message `id` with the object's user id (boxed type 3) [V]
        sub_07e2810_Broadcast(id, Unk_GoBoxArg(field_a8), Unk_GoBoxArg(), Unk_GoBoxArg(), Unk_GoBoxArg());
        return;
    } else if (type == 0x73813f32) {
        void* pParam = sub_0a0c330(*(void**)(pEntry + 8), 0x89e96364);
        U32 id;
        if (pParam && (id = sub_09d4640(pParam)) != 0)
            sub_084b110(0, id, false, 1.0f, -1.0f);
    }
    Unk_EffInfo ev;
    void* pSink = field_160;
    typedef void (*Fn38)(void*, Unk_EffInfo*, U8*, NdGameObject*, U64, U64, void*, void*, U32, U32, U32, U32);
    typedef void (*Fn40)(void*, Unk_EffInfo*);
    ((Fn38)(*(void***)pSink)[0x38 / 8])(pSink, &ev, pEntry, this, 0, 0, NULL, NULL, 0, 0, 1, 0);
    ((Fn40)(*(void***)field_160)[0x40 / 8])(field_160, &ev);
}

// Unk_CompositeBodyDesc: unk/game-object.h (shared with nd-cutscene-actor.cpp).

bool  sub_08e4250();                                       // havok world ready [I]
void  sub_091a260(void* pBody);                            // composite body constructor [I]
I32   sub_091b1d0(void* pBody, Unk_CompositeBodyDesc* pDesc); // composite body init: 0 or error
void  FindClothPrototypes(NdGameObject* pObj, Unk_CompositeBodyDesc* pDesc);

static inline void InitDesc(Unk_CompositeBodyDesc* d, NdGameObject* pObj, const I32* pSrc)
{
    memset(d, 0, 0x40);
    d->field_60 = _mm_setzero_ps();
    memset(&d->m_pSrcA, 0, 0x10);
    d->field_50 = 1.0f;
    d->field_54 = -1.0f;
    d->field_58 = 0;  d->field_59 = 1;  d->field_5a = 0;  d->field_5b = 1;  d->field_5c = 0;
    d->field_70 = 1;
    d->field_74 = 0;
    d->field_78 = 0;
    d->m_pOwner = pObj;
    d->m_count = *pSrc;
    d->field_10 = 8;
    typedef void* (*Fn)(NdGameObject*);
    d->m_pPhysFxSet = ((Fn)(*(void***)pObj)[0x3a8 / 8])(pObj);   // slot +0x3a8 declared void [UNRESOLVED]
}

// Shared tail of 0x7e4ea0 / 0x7e5020.  Original bug kept: the new body is not freed when
// its init fails or yields no bodies (only the pointer is cleared).
static inline I32 FinishCompositeBody(NdGameObject* pObj, Unk_CompositeBodyDesc* d)
{
    FindClothPrototypes(pObj, d);
    I32 rc = sub_091b1d0(pObj->field_210, d);
    if (rc > 0) {
        pObj->field_210 = NULL;
        sub_08e4280(pObj->field_20c);
        pObj->field_20c = 0;
        return rc;
    }
    if (*(U32*)((U8*)pObj->field_210 + 0x10) == 0) {
        pObj->field_210 = NULL;
        sub_08e4280(pObj->field_20c);
        pObj->field_20c = 0;
    }
    return 0;
}

// @func 0x007e4ea0
// INFERRED: create the composite physics body (+0x210) from source A (count at +0);
// 0xcf60005 when the physics world is not ready.
I32 sub_07e4ea0(NdGameObject* pObj, I32* pSrc)
{
    if (!sub_08e4250())
        return 0xcf60005;
    if (pObj->field_210 || *pSrc <= 0)
        return 0;
    void* pBody = operator new(0x138);
    sub_091a260(pBody);
    pObj->field_210 = pBody;
    Unk_CompositeBodyDesc d;
    InitDesc(&d, pObj, pSrc);
    d.m_pSrcA = pSrc;
    return FinishCompositeBody(pObj, &d);
}

// @func 0x007e5020
// INFERRED: as sub_07e4ea0 with the source stored in the second slot (+0x48).
I32 sub_07e5020(NdGameObject* pObj, I32* pSrc)
{
    if (!sub_08e4250())
        return 0xcf60005;
    if (pObj->field_210 || *pSrc <= 0)
        return 0;
    void* pBody = operator new(0x138);
    sub_091a260(pBody);
    pObj->field_210 = pBody;
    Unk_CompositeBodyDesc d;
    InitDesc(&d, pObj, pSrc);
    d.m_pSrcB = pSrc;
    return FinishCompositeBody(pObj, &d);
}

void* sub_0a577b0(void* pPackageMgr, const char* name);  // package by name (unk/ndlib-io.h)
U8*   sub_0a5c4f0(void* pPackage, U32 typeId);           // resource item of a loaded package (unk/ndlib-io.h)

// @func 0x007e4c20
// Name: DB 'FindClothPrototypes' [string-evidence: assert function name].  Collect the
// cloth prototypes (item 0x5cca4e9d, version 3) of every mesh package into the body
// description (at most kMaxCloths = 32).
void FindClothPrototypes(NdGameObject* pObj, Unk_CompositeBodyDesc* pDesc)
{
    U8* pDc = (U8*)pObj->field_148;
    if (!pDc)
        return;
    U32 nMeshes = *(U32*)(pDc + 0x20);
    if (!nMeshes)
        return;
    void* protos[32];
    U32 numCloths = 0;
    for (U64 i = 0; i != nMeshes; ++i) {
        const char* name = **(const char***)(*(U8**)(pDc + 0x18) + i * 0x210 + 0x10);
        void* pPkg = sub_0a577b0(*(void**)((U8*)&g_1524a70 + 0x38), name);
        if (!pPkg)
            continue;
        U8* pCloth = sub_0a5c4f0(pPkg, 0x5cca4e9d);
        if (!pCloth)
            continue;
        if (*(U32*)(pCloth + 0x20) != 3) {
            sub_0c84610(6);
            sub_0c84a70("Cloth piece %s is the wrong version (need version %d, found version %d) - please force build the actor",
                        name, 3, *(U32*)(pCloth + 0x20));
            continue;
        }
        U32 n = *(U32*)(pCloth + 0x30);
        if (!n)
            continue;
        U32 j = 0;
        do {
            RECON_ASSERTF(numCloths + j < 0x20, "numCloths < kMaxCloths", s_file, "FindClothPrototypes", 0xc49,
                          "Too many cloth pieces in object %s", pObj->vf_30());
            protos[numCloths + j] = (*(void***)(pCloth + 0x28))[j];
            ++j;
        } while (j < *(U32*)(pCloth + 0x30));
        numCloths += j;
    }
    if (!numCloths)
        return;
    U64 bytes = (U64)numCloths * 8;
    Unk_AllocContext ctx = { 0xb };
    pDesc->m_pCloths = (void**)sub_0c811e0(bytes, &ctx);
    Unk_AllocContext ctx2 = { 0xb };
    pDesc->m_pClothInst = (void**)sub_0c811e0(bytes, &ctx2);
    pDesc->m_numCloths = numCloths;
    memcpy(pDesc->m_pCloths, protos, bytes);
    memset(pDesc->m_pClothInst, 0, bytes);
}

void* sub_0afb8b0(void* pInst, U32 a, U32 b);             // shader instance -> material block (+0x10 material table) [I]
void  sub_0afbb40(void* pInst, U32 a, U32 b);             // apply a material parameter pair [I]

// @func 0x007ea5e0
// INFERRED: apply a DC map of material parameters (key = material id at +8 of each
// 0x28-byte material record; value {a, b}) to every shader instance of every mesh.  The
// bounds check is GetMaterial's, inlined from material-table.h [N: assert text].
void sub_07ea5e0(NdGameObject* pObj, const Unk_DcMap* pMap)
{
    U8* pDc = (U8*)pObj->field_148;
    if (!pDc)
        return;
    U32 nMeshes = *(U32*)(pDc + 0x20);
    for (U32 i = 0; i < nMeshes; ++i) {
        U8* e = *(U8**)(pDc + 0x18) + (U64)i * 0x210;
        for (U32 j = 0; j < e[0x205]; ++j) {
            void* pInst = *(void**)(e + (U64)j * 0x20);
            if (!pInst)
                continue;
            U8* pTable = *(U8**)((U8*)sub_0afb8b0(pInst, 0, 0) + 0x10);
            if (!pTable || !*(U16*)(pTable + 2))
                continue;
            for (I64 k = 0; k < *(U16*)(pTable + 2); ++k) {
                if ((U64)*(U16*)(pTable + 2) <= (U64)k)
                    RECON_ASSERT_FAIL("index < m_numMaterials", ".\ndlib/render/interface/material-table.h",
                                      "GetMaterial", "", 0xa6);
                U32 key = *(U32*)(*(U8**)(pTable + 8) + 8 + k * 0x28);
                I32 idx = sub_0bc48a0(pMap, key);
                if (idx != -1) {
                    const U32* v = (const U32*)pMap->m_values[idx];
                    sub_0afbb40(*(void**)(e + (U64)j * 0x20), v[0], v[1]);
                }
            }
        }
        nMeshes = *(U32*)(pDc + 0x20);
    }
}

struct Unk_HkShape;
bool  InitLinkedToObject(RigidBody* pBody, NdGameObject* pObj, Unk_CompositeBodyData* a, void* pProto, Unk_HkShape* b);  // 0x905680 [N: DB name]
void  sub_0909890(void* pBody, RigidBody* pPlatform);    // attach to the platform body [I]

// @func 0x007e4760
// INFERRED: initialise rigid body pBody linked to the object from the collision prototype
// of its look (slot +0x260; first prototype found in the look's list, else by id), attach
// it to the platform body, and register the object with g_1643670 once (+0x2f0 bit 0) when
// the composite body / single body (slot +0x388) has the relevant flags.  0xcf60005 on
// failure.
I32 sub_07e4760(NdGameObject* pObj, void* pBody)
{
    if (!sub_08e4250())
        return 0xcf60005;
    U32 id = pObj->vf_260();
    U8* pLook = (U8*)sub_0bee120(id);
    void* pProto;
    if (pLook && *(U8**)(pLook + 0x10)) {
        U8* pArr = *(U8**)(pLook + 0x10);
        U32 n = *(U32*)(pArr + 8);
        if (!n)
            return 0xcf60005;
        pProto = NULL;
        for (U32 k = 0; k != n; ++k) {
            void* e = (*(void***)*(U8**)(pLook + 0x10))[k];
            if (e) {
                void* r = sub_09cb4d0(*(U32*)((U8*)e + 4));
                if (!r)
                    r = pProto;
                if (!pProto)
                    pProto = r;
            }
        }
    } else {
        pProto = sub_09cb4d0(id);
    }
    if (!pProto)
        return 0xcf60005;
    if (!InitLinkedToObject(static_cast<RigidBody*>(pBody), pObj, nullptr, pProto, nullptr))
        return 0xcf60005;
    if (RigidBody* pPlatform = FindPlatformBody(pObj))
        sub_0909890(pBody, pPlatform);
    if (!(pObj->field_2f0 & 1)) {
        U32 v;
        if (pObj->field_210) {
            v = *(U32*)((U8*)pObj->field_210 + 0x50);
        } else {
            U8* pRb = (U8*)pObj->vf_388();
            if (!pRb)
                return 0;
            v = *(U16*)(pRb + 0xae) & 3;
        }
        if (v) {
            pObj->field_2f0 |= 1;
            sub_0782a70(&g_1643670, pObj);
        }
    }
    return 0;
}

void* sub_09faab0(void* pAnimControl, U32 index);          // anim layer by index [I]
void  sub_09c5650(void* pTree, void* pRoot, U32 key, void (*fn)(void*, void*, Unk_GoAnimIdMatch*),
                  Unk_GoAnimIdMatch* pData);               // walk entries of a blend tree [I]

// @func 0x007e1bc0
// INFERRED: true when anim `animId` plays in a layer of the anim control (+0x150): layer
// kind 1 (simple layer, id at +0x68) or kind 2 (state layer, searched through its tree with
// sub_07e1b90).  layerId != 0 restricts the search to layers with that id (+0x20).
bool sub_07e1bc0(NdGameObject* pObj, U32 animId, U32 layerId)
{
    void* pCtrl = pObj->field_150;
    if (!pCtrl)
        return false;
    U32 n = *(U32*)((U8*)pCtrl + 0x20);
    for (U32 i = 0; i < n; ++i) {
        U8* pLayer = (U8*)sub_09faab0(pCtrl, i);
        if (!pLayer)
            continue;
        if (layerId && *(U32*)(pLayer + 0x20) != layerId)
            continue;
        U32 kind = *(U32*)(pLayer + 8);
        if (kind == 1) {
            U8* p = (U8*)sub_09b5ee0(pLayer);
            if (p && *(U32*)(p + 0x68) == animId)
                return true;
        } else if (kind == 2) {
            U8* q = (U8*)sub_09fbd30(pLayer);
            if (!q)
                continue;
            void* pTree = sub_0a06150(q + 0x90, *(U32*)(q + 0x128));
            Unk_GoAnimIdMatch m;
            m.m_found = false;
            m.m_id = animId;
            sub_09c5650(pTree, q + 0x90, 0x44c2799a, sub_07e1b90, &m);
            if (m.m_found)
                return true;
        }
    }
    return false;
}

void  sub_08a0470(void* pPlatformCtrl);                    // platform-control.cpp: constructor (0x440 bytes) [I]
void  sub_08a09c0(void* pPlatformCtrl, NdGameObject* pObj, void* pBody, U32 a, U32 b); // platform-control.cpp: init [I]
void  sub_0bedc00(const char* fmt, ...);                   // error print [I]
extern U8 g_112120c[];                                     // 0.999 (initial best alignment)

// @func 0x007e7310
// Name: DB 'InitPlatformControl' [string-evidence: its own message prefix].  Create the
// platform control (+0x278) for the composite body: bind to the body of `jointId`, else to
// the body whose rotation is most aligned with the object's (|w| of the relative
// quaternion above 0.999); otherwise print the error.
void InitPlatformControl(NdGameObject* pObj, bool a, bool b, U32 jointId)
{
    U8* pCb = (U8*)pObj->field_210;
    if (!pCb || !*(U32*)(pCb + 0x10))
        return;
    if (!pObj->field_278) {
        void* p = operator new(0x440);
        sub_08a0470(p);
        pObj->field_278 = p;
    }
    Locator loc = pObj->m_boundFrame.GetLocatorWs();
    I32 idx = sub_091e340(pObj->field_210, jointId);
    pCb = (U8*)pObj->field_210;
    U8* pBest = NULL;
    if (idx != -1)
        pBest = *(U8**)(pCb + 0x48) + (U64)(U32)idx * 0x120;
    if (!pBest) {
        U64 n = *(U32*)(pCb + 0x10);
        if (n) {
            U8* pBody = *(U8**)(pCb + 0x48);
            float best = *(const float*)g_112120c;
            __m128 inv = UnkQ_Conj(loc.m_rot.m);
            for (U64 k = 0; k < n; ++k, pBody += 0x120) {
                __m128 rel = UnkQ_Mul(_mm_loadu_ps((const float*)(pBody + 0x10)), inv);
                float w = _mm_cvtss_f32(UnkV_Abs(_mm_permute_ps(rel, 0xe7)));
                if (w > best)
                    pBest = pBody;
                best = w > best ? w : best;
            }
        }
    }
    if (pBest) {
        sub_08a09c0(pObj->field_278, pObj, pBest, (U8)a, (U8)b);
        return;
    }
    sub_0bedc00("InitPlatformControl: Error %s skeleton has no joints suitable for navmesh binding\n", pObj->vf_30());
}

void  sub_08990b0(U64* pOut, void* pPoly);                 // nav-mesh-handle.cpp: handle constructor [I]
bool  sub_0907730(void* pBody, Unk_Vec4* pMin, Unk_Vec4* pMax, const Locator* pSpace); // grow box by body [I]

// @func 0x007e7130
// Name: 'UpdateNavBlockerPolyFromCollision' [string-evidence: assert function name with
// '!IsPushObject()'].  Slot +0x608.  a1 = composite body description (+0x10 count, +0x48
// bodies of 0x120 bytes).  Clears the nav blocker's poly handle, accumulates the bounds of
// every body (optionally filtered by the callback at +0x268) in the object's space (or the
// single body's), then passes locator and box to slot +0x600.
void NdGameObject::vf_608(U64 a1)
{
    U8* pSrc = (U8*)a1;
    if ((U8)vf_548())
        RECON_ASSERTF(false, "!IsPushObject()", s_file, "UpdateNavBlockerPolyFromCollision", 0xff9,
                      "PushObject override this function, and it changes collision shape in run time!");
    if (U8* pBlocker = (U8*)field_260) {
        U64 h;
        sub_08990b0(&h, NULL);
        *(U64*)(pBlocker + 0x10) = h;
    }
    U32 n = *(U32*)(pSrc + 0x10);
    if (!n)
        return;
    typedef bool (*Filter)(NdGameObject*, U8*, U32);
    Filter filter = (Filter)field_268;
    Unk_Vec4 mn(_mm_set1_ps(3.40282347e+38f));
    Unk_Vec4 mx(_mm_set1_ps(-3.40282347e+38f));
    Locator loc = m_boundFrame.GetLocatorWs();
    if (n == 1 && *(Locator**)(pSrc + 0x48))
        loc = **(Locator**)(pSrc + 0x48);
    U32 hits = 0;
    for (U32 i = 0; i < n; ++i) {
        U8* pBody = *(U8**)(pSrc + 0x48) + (U64)i * 0x120;
        if (!pBody)
            continue;
        if (filter && !filter(this, pSrc, i))
            continue;
        hits += sub_0907730(pBody, &mn, &mx, &loc);
    }
    if (hits)
        vf_600((U64)&loc, (U64)&mn, (U64)&mx);
}

extern U8 g_1646190[];   // 10 x {U64, U32} records zeroed by the static initialiser [V]
extern U8 g_1646234[];   // 0x44-byte settings block: zero, +0x28 = 1.0f, +0x40 = 0.5f [V]
extern U8 g_1646488[];

// @func 0x007eb370 sym=_GLOBAL__sub_I_nd_game_object.cpp
// Static initialiser: zero the 10 records at g_1646190 and the block at g_1646234 (two
// floats set), register types "NdGameObject" (parent NdLocatableObject, 0x10000) and
// "NdGameObjectSnapshot" (parent NdLocatableSnapshot, 0x130), and the state "Active" (6).
// INFERRED: the two blocks are globals of this TU with constructors; written here directly.
static void RegisterTypes818()
{
    for (int i = 0; i < 10; ++i) {
        *(U64*)(g_1646190 + i * 0x10) = 0;
        *(U32*)(g_1646190 + i * 0x10 + 8) = 0;
    }
    memset(g_1646234, 0, 0x40);
    *(float*)(g_1646234 + 0x40) = 0.5f;
    *(float*)(g_1646234 + 0x28) = 1.0f;
    static const char kName[] = "NdGameObject";
    StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0((Unk_TypeRecord*)g_1646278, (void*)kName, id, NdGameObject_TypeFactory, 0x10000,
                StringToStringId("NdLocatableObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, g_1646278, g_1520448);
    static const char kSnap[] = "NdGameObjectSnapshot";
    id = StringToStringId(kSnap, true);
    sub_0beb8e0((Unk_TypeRecord*)g_1646308, (void*)kSnap, id, NdGameObjectSnapshot_TypeFactory, 0x130,
                StringToStringId("NdLocatableSnapshot", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, g_1646308, g_1520448);
    sub_001b9a0((Unk_StateRecord*)g_1646488, kName, "Active",
                (Unk_StateFactoryFn)NdGameObject_Active_StateFactory, StringToStringId("Active", true), 6);
}
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Unk_Init818 { Unk_Init818() { RegisterTypes818(); } } s_init818;
}  // namespace

void  sub_0c6f650(Locator* pOut, const Unk_Mat44* pM);    // locator from a 4x4 matrix [I]
Locator sub_090b000(void* pHkBody);                      // havok body locator [I]

// @func 0x007e5850
// INFERRED: world locator of attach point `attachId`: for a body of slot +0x418 whose havok
// body is keyframed by a joint (flags 0xe000 == 0x2000), the body locator combined with the
// joint's 3x4 matrix from the anim data (+0x158); otherwise the object's world locator.
// Declared in unk/level.h as sub_07e5850(Unk_AttachObj*, StringId32).
Locator sub_07e5850(NdGameObject* pObj, StringId32 attachId)
{
    typedef RigidBody* (*Fn)(NdGameObject*, U64);
    RigidBody* rb = ((Fn)(*(void***)pObj)[0x418 / 8])(pObj, attachId);
    if (rb) {
        U8* hk = (U8*)sub_0a6c290(rb);
        if (hk && (*(U32*)(hk + 0xac) & 0xe000) == 0x2000) {
            U8* pJoints = *(U8**)(*(U8**)((U8*)pObj->field_158 + 0x18) + 0x28);
            const __m128* r = (const __m128*)(pJoints + *(U32*)(pJoints + 0x30)
                                              + (I64)*(I32*)(*(U8**)(hk + 0xe8) + 0x20) * 0x30);
            __m128 r0 = _mm_loadu_ps((const float*)&r[0]);
            __m128 r1 = _mm_loadu_ps((const float*)&r[1]);
            __m128 r2 = _mm_loadu_ps((const float*)&r[2]);
            __m128 c = _mm_unpackhi_ps(r2, _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f));
            __m128 lo = _mm_unpacklo_ps(r0, r1);
            __m128 z = _mm_insert_ps(r2, r2, 0x6a);
            __m128 hi = _mm_unpackhi_ps(r0, r1);
            Unk_Mat44 m;
            m.row[0] = _mm_castpd_ps(_mm_unpacklo_pd(_mm_castps_pd(lo), _mm_castps_pd(z)));
            m.row[1] = _mm_castpd_ps(_mm_unpackhi_pd(_mm_castps_pd(lo), _mm_castps_pd(z)));
            m.row[2] = _mm_castpd_ps(_mm_unpacklo_pd(_mm_castps_pd(hi), _mm_castps_pd(c)));
            m.row[3] = _mm_castpd_ps(_mm_unpackhi_pd(_mm_castps_pd(hi), _mm_castps_pd(c)));
            Locator j;
            sub_0c6f650(&j, &m);
            Locator b = sub_090b000(hk);
            __m128 q = b.m_rot.m;
            return Locator(_mm_add_ps(UnkQ_Rotate(q, j.m_pos.m), b.m_pos.m), UnkQ_Mul(q, j.m_rot.m));
        }
    }
    return pObj->m_boundFrame.GetLocatorWs();
}

// @func 0x007e5b40
// INFERRED: world velocity -> platform space: mode 1 first removes the platform's point
// velocity (sub_07e5a40, inlined in the original), then rotates by the inverse platform
// rotation.  Unchanged when not on a platform.
Unk_Vec4 sub_07e5b40(NdGameObject* pObj, const Unk_Vec4* pVel, U32 mode)
{
    Unk_Vec4 out = *pVel;
    __m128 v = pVel->m;
    RigidBody* pBody = FindPlatformBody(pObj);
    if (!pBody)
        return out;
    if (mode == 1) {
        v = _mm_sub_ps(v, sub_07e5a40(pObj).m);
        out = v;
    }
    out = UnkQ_InvRotate(pBody->m_loc.m_rot.m, v);
    return out;
}

// @func 0x007e5d30
// INFERRED: inverse of sub_07e5b40: platform-space velocity -> world (rotate, then mode 1
// adds the platform's point velocity).
Unk_Vec4 sub_07e5d30(NdGameObject* pObj, const Unk_Vec4* pVel, U32 mode)
{
    Unk_Vec4 out = *pVel;
    RigidBody* pBody = FindPlatformBody(pObj);
    if (!pBody)
        return out;
    __m128 v = UnkQ_Rotate(pBody->m_loc.m_rot.m, pVel->m);
    out = v;
    if (mode != 1)
        return out;
    out = _mm_add_ps(sub_07e5a40(pObj).m, v);
    return out;
}

// @func 0x007e3960
// Name: DB 'UpdateProbeTreeWeightControls' [string-evidence: assert function name].
// Move every weight control (+0x2f8 list) towards its target by speed * dt, clamped to
// [0, 1]; a control that reaches 1.0 while rising is unlinked and freed.  Then re-apply the
// list to every shader instance.
void UpdateProbeTreeWeightControls(NdGameObject* pObj, float dt)
{
    static const float kSign[2] = { 1.0f, -1.0f };
    Unk_GoWeightControl* c = (Unk_GoWeightControl*)pObj->field_2f8;
    if (c && !g_1961b78)
        RECON_ASSERT_FAIL("currControl == NULL || g_pProbeTreeWeightControlManager != NULL", s_file,
                          "UpdateProbeTreeWeightControls", "", 0x1ac8);
    Unk_GoWeightControl* pPrev = NULL;
    while (c) {
        Unk_GoWeightControl* pNext = c->m_pNext;
        float target = c->m_target;
        float cur = c->m_current;
        float sign = kSign[cur > target];
        float v = cur + dt * c->m_speed * sign;
        v = 1.0f < v ? 1.0f : v;
        v = v <= 0.0f ? 0.0f : v;
        c->m_current = v;
        float lim = target < v ? target : v;
        if (!(sign > 0.0f))
            lim = v;
        float r = target <= cur ? (target < lim ? lim : target) : target;
        if (target < lim)
            r = lim;
        c->m_current = r;
        if (r >= 1.0f && sign > 0.0f) {
            if (pPrev)
                pPrev->m_pNext = pNext;
            else
                pObj->field_2f8 = pNext;
            sub_0b22a30(g_1961b78, c);
        }
        pPrev = c;
        c = pNext;
    }
    sub_07ea530(pObj);
}

// @func 0x007e4a00
// INFERRED: slot +0x380: create the composite body (+0x210) from description a1 (copied;
// owner defaults to this, look id to SID(spawner name), phys-fx set to slot +0x3a8, cloths
// found when none given), then register the object with g_1643670 once (+0x2f0 bit 0) as
// sub_07e4760 does.  Returns 0 or the body's error (0xcf60005 when physics is not ready).
U32 NdGameObject::vf_380(U64 a1)
{
    const Unk_CompositeBodyDesc* pSrc = (const Unk_CompositeBodyDesc*)a1;
    if (!sub_08e4250())
        return 0xcf60005;
    if (!field_210) {
        void* pBody = operator new(0x138);
        sub_091a260(pBody);
        field_210 = pBody;
        Unk_CompositeBodyDesc d;
        memset(&d, 0, 0x3c);   // field_3c is left unwritten here
        memset(&d.m_pSrcA, 0, 0x10);
        d.field_50 = 1.0f;
        d.field_54 = -1.0f;
        d.field_58 = 0;  d.field_59 = 1;  d.field_5a = 0;  d.field_5b = 1;  d.field_5c = 0;
        d.field_60 = _mm_setzero_ps();
        d.field_70 = 1;
        d.field_74 = 0;
        d.field_78 = 0;
        if (pSrc)
            d = *pSrc;
        if (!d.m_pOwner)
            d.m_pOwner = this;
        if (!(U32)d.field_08 && vf_138()) {
            const char* name = *(const char**)((U8*)vf_138() + 0x48);
            d.field_08 = (d.field_08 & ~0xffffffffull) | StringToStringId(name, true);
        }
        if (!d.m_pPhysFxSet) {
            typedef void* (*Fn)(NdGameObject*);
            d.m_pPhysFxSet = ((Fn)(*(void***)this)[0x3a8 / 8])(this);
        }
        if (!d.m_numCloths)
            FindClothPrototypes(this, &d);
        I32 rc = sub_091b1d0(field_210, &d);
        if (rc > 0) {
            field_210 = NULL;
            sub_08e4280(field_20c);
            field_20c = 0;
            return rc;
        }
    }
    if (!(field_2f0 & 1)) {
        U32 v;
        if (field_210) {
            v = *(U32*)((U8*)field_210 + 0x50);
        } else {
            U8* pRb = (U8*)vf_388();
            if (!pRb)
                return 0;
            v = *(U16*)(pRb + 0xae) & 3;
        }
        if (v) {
            field_2f0 |= 1;
            sub_0782a70(&g_1643670, this);
        }
    }
    return 0;
}

#include "unk/nd-game-object-update.h"

static inline Unk_Mat44 GameObjectMatrix(__m128 pos, __m128 q)
{
    Unk_Mat44 matrix;
    for (U32 i = 0; i < 3; ++i) {
        __m128 axis = _mm_setr_ps(i == 0, i == 1, i == 2, 0);
        matrix.row[i].m = _mm_blend_ps(UnkQ_Rotate(q, axis), _mm_setzero_ps(), 8);
    }
    matrix.row[3].m = _mm_blend_ps(pos, _mm_set1_ps(1), 8);
    return matrix;
}

// [V] Test each row of the packed 3x4 skinning matrices against identity.
// The shared buffer holds at most 225 joints.
static bool CanShareSkinningMatrices(Unk_AnimData* anim)
{
    U32 count = *(U16*)((U8*)anim->m_20 + 12);
    if (count > 225)
        return false;
    auto* rows = (const Unk_Vec4*)anim->m_f8.m_10;
    for (U32 i = 0; i < count; ++i) {
        for (U32 j = 0; j < 3; ++j) {
            __m128 axis = _mm_setr_ps(j == 0, j == 1, j == 2, 0);
            __m128 d = _mm_sub_ps(rows[3 * i + j].m, axis);
            if (!_mm_movemask_ps(_mm_sub_ps(UnkV_Dot4(d, d), _mm_set1_ps(1e-6f))))
                return false;
        }
    }
    return true;
}

static inline void StoreBlockerPosition(void* blocker, const Unk_Vec4& pos)
{
    // Packed half precision coordinates with truncation and flushed subnormals [V].
    for (U32 i = 0; i < 3; ++i) {
        U32 bits;
        memcpy(&bits, (U8*)&pos + 4 * i, 4);
        U32 exp = (bits >> 23) & 0xff;
        U32 magnitude = exp <= 112 ? 0 : exp > 142 ? 0x7c00 : ((exp - 112) << 10) | ((bits >> 13) & 0x3ff);
        ((U16*)blocker)[i] = (U16)(((bits >> 16) & 0x8000) | magnitude);
    }
}

// [V] Reader count in the low 63 bits. Take a separate read lock for each access.
template <typename T> static inline T ReadBackground(U32 offset)
{
    volatile U64* lock = (volatile U64*)(g_179fe00 + 0x190);
    U64 readers;
    do {
        readers = *lock & 0x7fffffffffffffffULL;
    } while (!__sync_bool_compare_and_swap(lock, readers, readers + 1));
    _mm_lfence();
    T value = *(T*)(g_179fe00 + offset);
    _mm_sfence();
    __sync_fetch_and_sub(lock, 1);
    return value;
}

template<class T> static T& GoAt(void* p, size_t offset)
{
    return *(T*)((U8*)p + offset);
}
template<class T> static T GoSlot(void* p, size_t offset)
{
    return (T)(*(void***)p)[offset / 8];
}

// @func 0x007dcc60 sym=_ZN12NdGameObject5vf_60EP20Unk_ProcessSpawnInfo
I32 NdGameObject::vf_60(Unk_ProcessSpawnInfo* info)
{
    // [V] SpawnInfo +0x58 is the optional entity spawner, +0x88 a pre-resolved look.
    auto flag = [info](U32 key, char def = 0) { return info->vf_08(key, &def) != 0; };
    auto integer = [info](U32 key, I32 def = 0) {
        return GoSlot<I32(*)(Unk_ProcessSpawnInfo*, U32, const I32*)>(info, 0x10)(info, key, &def);
    };
    auto number = [info](U32 key, const float& def = 0) {
        return GoSlot<float(*)(Unk_ProcessSpawnInfo*, U32, const float*)>(info, 0x18)(info, key, &def);
    };
    auto id = [info](U32 key) {
        U32 def = 0;
        return GoSlot<U32(*)(Unk_ProcessSpawnInfo*, U32, const U32*)>(info, 0x20)(info, key, &def);
    };
    auto setFlag = [this](U32 mask, bool value) {
        field_144 = (field_144 & ~mask) | (value ? mask : 0);
    };
    field_370 = 0;
    field_3b0 = field_198 = nullptr;
    field_2f0 &= ~1;
    field_220.m = field_240.m = _mm_set1_ps(__FLT_MAX__);
    field_230.m = field_250.m = _mm_setzero_ps();
    bool initial = flag(0x5205e230);
    field_2f0 = (field_2f0 & ~0x10) | (initial << 4);
    setFlag(0x10000, flag(0xf492370d));
    setFlag(0x80, flag(0x545152e8, (field_144 >> 7) & 1));
    setFlag(0x10000000, flag(0xfdbec3f4, true));
    field_390.m_pos.m = _mm_set1_ps(__FLT_MAX__);
    field_390.m_rot.m = _mm_setr_ps(0, 0, 0, 1);
    field_2f1 &= ~3;
    GoAt<float>(this, 0x1f0) = 1;
    GoAt<float>(this, 0x1f8) = number(0x65ae6c86);
    GoAt<float>(this, 0x1fc) = number(0x616f7131);
    GoAt<float>(this, 0x200) = number(0x6c2c57e8);
    GoAt<float>(this, 0x204) = number(0x08cd1ec5);
    field_208 = integer(0x481042ae, -1);
    field_1f4 = GoAt<float>(this, 0x204) != 0;
    _mm_storeu_ps((float*)&field_180, _mm_setzero_ps());
    setFlag(0x20000000, flag(0xbc959d81));
    field_144 |= 0x40000000;
    I32 result = NdLocatableObject::vf_60(info);
    if (result > 0)
        return result;
    if (vf_138() && !(GoAt<U16>((void*)vf_138(), 0x50) & 0x1000))
        vf_1f8();
    setFlag(0x20000, flag(0x63388eaa));
    if (field_144 & 0x20000)
        sub_0a35b40(g_172e520, 0, false, 0);

    field_358 = 0;
    if (U32 level = id(0xccead8d1)) {
        field_358 = (U64)::operator new(0x80);
        ((Unk_BgAttacher*)field_358)->Init(level);
        U32 extra = id(0xd371c3a6);
        for (I32 i = 2; extra; ++i) {
            ((Unk_BgAttacher*)field_358)->AddLevel(extra);
            extra = id(sub_0be8750(0x2bb0eace, i, true));
        }
    }
    sub_076e9f0((Unk_SsAction*)field_288);
    GoAt<float>(this, 0x284) = __FLT_MAX__;
    Unk_CatmullRomHandle handle;
    sub_078b000(&handle, nullptr);
    *(Unk_CatmullRomHandle*)field_2b0 = handle;
    field_144 &= ~0x40;
    U32 base = info->GetNameId(field_a8);
    U32 user = GoAt<U32>(info, 0x64);
    I32 index = GoAt<I32>(info, 0x68);
    auto spawner = [info]() { return GoAt<void*>(info, 0x58); };
    if (!user) {
        user = base;
        if (spawner() && (GoAt<U16>(spawner(), 0x50) & 0x1000))
            user = sub_07dcc10(base, &index);
    }
    if (index != -1) {
        const char* name = info->vf_00(vf_30());
        char suffix[16];
        snprintf(suffix, sizeof(suffix), "-%d", index);
        U32 size = strlen(name) + strlen(suffix) + 1;
        ScopedTempAllocator temp("", 0, "");
        char* full = new char[size];
        snprintf(full, size, "%s%s", name, suffix);
        sub_0a6ef30(this, full);
        if (base)
            sub_0be8610(base, suffix, true);
    }
    sub_0a802f0(this, user);
    field_ac = index;

    ResolvedLook resolved;
    sub_0bee270(&resolved);
    auto* look = GoAt<ResolvedLook*>(info, 0x88);
    I32 extraCount = integer(0xdb989e7c);
    field_168 = nullptr;
    U32 error = 0;
    IDrawControl* draw = nullptr;
    U32 skel = vf_2c0(&error);
    if (!skel) {
        if ((I32)error > 0)
            return error;
    } else {
        auto* skeleton = sub_09d13b0(skel);
        if (!skeleton) {
            sub_0c84610(6);
            sub_0c84a70("Skeleton 0x%08X (%s) not found!\n", skel, "");
            return 0xcf60009;
        }
        field_158 = (void*)vf_5c0((U64)skeleton);
        result = vf_5c8((U64)field_158);
        if (result > 0) {
            sub_0a7f2f0(this, sub_0c86840(&result));
            return result;
        }
        result = vf_5d0((U64)info);
        if (result > 0)
            return result;
        if (!look) {
            U32 lookId = vf_260();
            auto* source = (const Unk_Look*)sub_0bee120(lookId);
            // [V] Slot +268 supplies a pointer fallback, +1e0 the variation index in eax.
            // game-object.h currently declares those results as U32 and void.
            if (!source)
                source = GoSlot<const Unk_Look*(*)(NdGameObject*)>(this, 0x268)(this);
            I32 variation = GoSlot<I32(*)(NdGameObject*, Unk_ProcessSpawnInfo*)>(this, 0x1e0)(this, info);
            auto& overrideIndex = GoAt<I32>(g_181a770, 0x744);
            if (g_181a770[0x748])
                ++overrideIndex;
            sub_0bee3c0(&resolved, field_a8, overrideIndex >= 0 ? overrideIndex : variation, lookId, source);
            look = &resolved;
        }
        if (look->m_numMeshes > field_140)
            field_140 = look->m_numMeshes;
        draw = (IDrawControl*)::operator new(0x80);
        sub_0acd760(draw, (Unk_AnimData*)field_158, field_140);
        field_148 = draw;
        if (GoAt<U64>(look, 0x658)) {
            field_2e8 = (void**)sub_0c810b0(0x40, 4);
            if (field_2e8)
                memset(field_2e8, 0, 0x40);
        }
        vf_5f8((U64)look);
        result = vf_5e0((U64)info, (U64)look);
        if (result > 0) {
            sub_0a7f2f0(this, sub_0c86840(&result));
            return result;
        }
        if ((U8)vf_638()) {
            auto* attach = (Unk_AttachSystem*)::operator new(0x18);
            sub_0a04e10(attach);
            field_168 = attach;
            sub_0a051c0(attach, (Unk_AnimData*)field_158);
            vf_378((U64)info);
        }
        if (flag(0xeb85972a))
            *(U16*)field_158 |= 4;
        if (flag(0x871aab05))
            sub_0ad0930(draw, 0x820);
        vf_610(look->field_04);
        GoAt<U64>(this, 0x190) = 0;
        U32 first = vf_270();
        U32 second = vf_260();
        auto tag = [&spawner](U32 key) {
            U32 def = 0;
            auto* v = sub_079ea80(GoAt<const Unk_EntityDbTable*>(spawner(), 0x68), key);
            return v ? sub_079eba0(v, &def) : def;
        };
        U32 a = 0, b = 0;
        if (spawner()) {
            a = tag(0x862cfb3e);
            b = tag(0xfdecf2af);
        }
        struct Entry { U32 id, a, b, task; };
        struct Table { I32 count; const Entry* entries; };
        auto* table = (const Table*)LookupPointerInModule(0x39b67eba, 0x4afa8a51);
        for (I32 i = 0; table && i < table->count; ++i) {
            const auto& row = table->entries[i];
            if (row.id != first && row.id != second)
                continue;
            if (row.task) {
                auto* task = sub_0835010(g_164a780, row.task);
                if (!task || !sub_0837a60(task))
                    continue;
            }
            if (!a)
                a = table->entries[i].a;
            if (!b)
                b = table->entries[i].b;
            break;
        }
        vf_3c0(a, b);
    }
    if (vf_5f0((U64)info))
        vf_448();
    field_320 = 0;
    GoAt<U32>(this, 0x330) = 0;
    field_324 = 1;
    GoAt<float>(this, 0x328) = 1;
    Unk_GoSettingRef ref = {nullptr, ~0u, 0, nullptr};
    sub_002e8f0(&ref);
    *(Unk_GoSettingRef*)&field_308 = ref;
    GoAt<float>(this, 0x32c) = 1;
    U32 shimmer = id(0xbe2ac4b1);
    sub_07dde20(this, shimmer, true);
    if (shimmer)
        field_324 = 1;
    else
        sub_07ddf80(this, 0);
    GoAt<float>(this, 0x32c) = number(0x264e61a9, GoAt<float>(this, 0x32c));
    if (integer(0x31c48ebd) || field_1f4) {
        vf_288();
        sub_07de110(this, info);
    }
    void* owner = spawner();
    if (owner && (GoAt<U16>(owner, 0x50) & 0x2400) == 0x400)
        ChangeParentProcess(g_1769bb0.field_b8);
    if (flag(0xdcc499db) && draw) {
        sub_0acf840(draw, 0);
        sub_0acf840(draw, 1);
    }
    if (flag(0x6817d2c0) && draw)
        sub_0ad0930(draw, 0x40000);
    if (flag(0xfcb51123) && draw)
        sub_0ad0930(draw, 0x8000);
    if (flag(0xc867d993))
        field_2f0 |= 2;
    if (flag(0x3376948e))
        field_2f0 |= 4;
    if (flag(0xc87fbb93))
        field_144 |= 0x40;

    auto services = []() { return GoAt<void*>(&g_1524a70, 0); };
    auto network = []() { return GoAt<void*>(&g_1524a70, 0x10); };
    if (GoSlot<bool(*)(NdGameObject*, Unk_ProcessSpawnInfo*)>(this, 0x630)(this, info)) {
        field_160 = GoSlot<void*(*)(void*)>(services(), 0x98)(services());
        if (field_160) {
            bool enabled = (U8)vf_620() != 0;
            if (owner) {
                auto* value = sub_079ea80(GoAt<const Unk_EntityDbTable*>(owner, 0x68), 0xa0e04115);
                if (value)
                    enabled = sub_079eb50(value, &enabled);
            }
            void* control = field_160;
            if (enabled) {
                // [V] +628 returns a float in xmm0 at 0x388f0, forwarded at 0x7dd9f4.
                auto start = GoSlot<void(*)(void*, float)>(control, 0x50);
                start(control, GoSlot<float(*)(NdGameObject*)>(this, 0x628)(this));
            } else
                GoSlot<void(*)(void*)>(control, 0x58)(control);
        }
    }
    static const char file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nd-game-object.cpp";
    if ((U8)vf_468()) {
        field_2d8 = GoSlot<U64(*)(void*, NdGameObject*)>(services(), 0xa0)(services(), this);
        RECON_ASSERT(field_2d8, "m_pAttackHandler", file, "Init", 0x2f9);
        if (!field_2d8)
            return 0xcf10004;
        auto init = GoSlot<I32(*)(void*, NdGameObject*, Unk_ProcessSpawnInfo*)>((void*)field_2d8, 0x10);
        result = init((void*)field_2d8, this, info);
        if (result > 0)
            return result;
    }
    InitTextureInstanceTable(this);
    field_2e0 = 0;
    if (GoAt<U8>(network(), 0x32) && (U8)vf_480((U64)info)) {
        field_2e0 = GoSlot<U64(*)(void*, NdGameObject*)>(network(), 0x28)(network(), this);
        RECON_ASSERT(field_2e0, "m_pNetController", file, "Init", 0x30f);
        result = ((Unk_NetController*)field_2e0)->Init(this, (Unk_NetCtrlInfo*)info);
        if (result > 0)
            return result;
    }
    field_300 = GoAt<U32>(field_b0, 0x10);
    field_2d0 = id(0x55ca219f);
    if (field_2d0) {
        auto* region = (Unk_07fde00*)::operator new(0x40);
        sub_07fde00(region, field_2d0, true);
        field_2c8 = region;
        field_144 |= 0x1000;
        m_flags = (m_flags & ~0x2000000) | 0x400000;
    }
    if (extraCount > 0 && field_158 && !GoAt<void*>(field_158, 0x148)) {
        auto* data = (U8*)sub_0c810b0(0x30, 4);
        GoAt<void*>(field_158, 0x148) = data;
        data[0x14] &= ~1;
        GoAt<U32>(data, 0) = 0x3d27700;
        GoAt<U64>(data, 8) = 0;
        GoAt<U32>(data, 0x10) = 0;
        data[0x14] &= ~2;
        GoAt<U32>(data, 0x18) = 0;
        field_360 = (U64)sub_0c81090(0x270, 16);
        field_368 = (U64)sub_0c81090(0x10, 16);
        memset((void*)field_360, 0xff, 0x20);
    }
    setFlag(0x1000000, flag(0x72156d9e));
    setFlag(0x2000000, flag(0x0ee437dc));
    if (field_144 & 0x1000000) {
        vf_288();
        Unk_Vec4 value = _mm_setr_ps(1, 1, 0, 0);
        sub_07deaa0(this, &value);
    }
    GoSlot<void(*)(NdGameObject*, Unk_ProcessSpawnInfo*, ResolvedLook*)>(this, 0x5e8)(this, info, look);
    return result;
}

// @func 0x007de110
void sub_07de110(Process* process, Unk_ProcessSpawnInfo* props)
{
    auto* obj = (NdGameObject*)process;
    if (obj->field_2f1 & 2)
        return;
    const U32 keys[] = {0x91067870, 0x95c765c7, 0x9884431e, 0x9c455ea9};
    for (U32 i = 0; i != 4; ++i) {
        Unk_Vec4 def(i == 1 ? _mm_set1_ps(1) : _mm_setzero_ps());
        auto get = GoSlot<Unk_Vec4(*)(Unk_ProcessSpawnInfo*, U32, const Unk_Vec4&)>(props, 0x30);
        Unk_Vec4 value = get(props, keys[i], def);
        auto* draw = (Unk_GoDrawControl*)obj->field_148;
        if (draw)
            for (U32 j = 0; j < draw->m_numEntries; ++j)
                if (!sub_07e42b0(obj, j, i, &value))
                    break;
    }
    obj->field_2f1 |= 2;
}

// @func 0x007de6b0
void InitTextureInstanceTable(NdGameObject* obj)
{
    if (obj->field_338)
        return;
    obj->field_144 &= ~0x700;
    auto* draw = (Unk_GoDrawControl*)obj->field_148;
    if (!draw)
        return;
    // All four feature checks in this image reduce to a non-null mesh instance.
    bool hasInstance = false;
    for (U32 i = 0; i < draw->m_numEntries; ++i) {
        auto& e = draw->m_pEntries[i];
        for (U32 j = 0; j < e.m_numInst; ++j)
            hasInstance |= e.m_inst[j].m_pInst != nullptr;
    }
    if (!hasInstance)
        return;

    U8** resource = nullptr;
    U32 count = ReadBackground<U32>(0x180);
    for (U32 i = 0; i < count; ++i) {
        U8* bg = ReadBackground<U8*>(8 * i);
        U8* probes = *(U8**)(bg + 0xe0);
        if (probes && *(U32*)probes) {
            resource = (U8**)(probes + 8);
            break;
        }
    }
    auto table = (void***)&obj->field_338;
    for (I32 i = 0; i < (I32)obj->vf_4f0(); ++i) {
        auto* slots = (void**)::operator new(0x40);
        memset(slots, 0, 0x40);
        table[i] = slots;
        slots[0] = resource && *resource ? *(void**)(*resource + 0x10) : g_1a39240;
    }
    obj->field_350 = 0;
    obj->field_144 |= 0x700;
    draw = (Unk_GoDrawControl*)obj->field_148;
    for (U32 i = 0; i < draw->m_numEntries; ++i) {
        auto& e = draw->m_pEntries[i];
        I32 index = obj->vf_4f8(i);
        for (U32 j = 0; j < e.m_numInst; ++j) {
            auto& inst = e.m_inst[j].m_pInst;
            if (inst) {
                auto* slots = table[index];
                *(void**)((U8*)sub_0afb770((Unk_FgInstance*)inst) + 0x130) = slots;
                *(U32*)((U8*)sub_0afb770((Unk_FgInstance*)inst) + 0xd4) = 1;
            }
        }
        draw = (Unk_GoDrawControl*)obj->field_148;
    }
}

// @func 0x007debb0
I32 NdGameObject::vf_68(Unk_ProcessSpawnInfo* info)
{
    auto* spawn = (Unk_SpawnInfo_14ed1f0*)info;
    I32 rc = Process::vf_68(info);
    if (rc <= 0) {
        if (!*((U8*)&g_1524a70 + 0xd8))
            sub_07dee60(this, info);
        auto tags = [spawn]() { return *(const Unk_EntityDbTable**)((U8*)spawn->field_58 + 0x68); };
        if (spawn->field_58 && sub_079ea80(tags(), 0x45c51f9f)) {
            auto* instance = new SsInstance;
            field_198 = instance;
            rc = sub_0763720(instance, spawn, this, 0, nullptr);
            if (rc > 0)
                return 0xcf60007;
            auto get = [this]() { return sub_0763bc0((SsInstance*)field_198); };
            bool flag = field_198 && get() && *(void**)((U8*)get() + 0x18)
                      && (*(U8*)(*(U8**)((U8*)get() + 0x18) + 12) & 0x80);
            m_flags = (m_flags & ~0xa00000) | 0x200000 | (flag ? 0x800000 : 0);
        }
        if (field_198)
            vf_1d8();
        if (spawn->field_58) {
            StringId32 ids[16], def = 0;
            I32 count = 0;
            auto* it = sub_079eae0(tags(), 0x7b9fb860);
            while (it != sub_079eb30(tags()) && it->m_key == 0x7b9fb860) {
                if (it->m_pValue) {
                    StringId32 id = sub_079eba0(it->m_pValue, &def);
                    if (count < 16 && id != def)
                        ids[count++] = id;
                }
                ++it;
            }
            for (I32 i = 0; i < count; ++i) {
                if (ids[i]) {
                    SsProcess* child = sub_07762f0(&g_1642b90, ids[i], nullptr, nullptr, true, 0, nullptr);
                    if (child)
                        child->ChangeParentProcess(this);
                }
            }
        }
        char def = 0;
        if (info->vf_08(0x9258bfbb, &def)) {
            if (field_210)
                sub_091dd60(field_210, 9);
            else if (auto* body = (RigidBody*)vf_388())
                sub_0909670(body, 9);
        }
        if ((U8)vf_420())
            vf_428();
        sub_07defa0(this);
    }
    if (field_148)
        sub_0acec90((IDrawControl*)field_148);
    return rc;
}

// @func 0x007df110
void NdGameObject::vf_78(Unk_Event* event)
{
    if (field_2e0)
        ((Unk_NetController*)field_2e0)->sub_0c04150(this, event);
    if (field_2d8)
        GoSlot<void(*)(void*, NdGameObject*, Unk_Event*)>((void*)field_2d8, 0x20)((void*)field_2d8, this, event);

    auto param = [event](I32 i) -> const Unk_BoxedValue& {
        return event->m_numParams > i ? event->m_params[i] : g_17697c0;
    };
    auto respond = [event](bool b) {
        *(U8*)&event->m_response.m_value = b;
        event->m_response.m_type = 1;
    };
    auto* body = (Composite939*)field_210;
    U32 message = event->m_message;
    switch (message) {
    case 0x0b9a9b84:
    case 0x5513ad34: {
        Unk_Vec4 point = _mm_setzero_ps();
        float value = 0;
        bool reset = message == 0x0b9a9b84;
        bool flag = false;
        if (!reset && event->m_numParams >= 2) {
            point = *(const Unk_Vec4*)param(0).m_value;
            value = *(const float*)&param(1).m_value;
            flag = event->m_numParams >= 3 && (U8)param(2).m_value;
        }
        sub_07e0260(this, value, &point, 10001.0f, reset, flag);
        break;
    }
    case 0x506d18c1: {
        Unk_Vec4 point = _mm_setzero_ps() + *(const __m128*)param(0).m_value;
        if (body && GoAt<U32>(body, 0x10))
            sub_07e0300(this, *(const float*)&param(1).m_value, &point);
        break;
    }
    case 0x1057d1ca:
        if (body) {
            U32 index = sub_091e340((const Composite939*)body, param(0).m_value);
            if (index != ~0u)
                sub_090ad80((RigidBody*)(GoAt<U8*>(field_210, 0x48) + (U64)index * 0x120));
        } else if (auto* p = (RigidBody*)vf_388())
            sub_090ad80(p);
        break;
    case 0x78c12319: {
        if (!body)
            return;
        I32 index = -1;
        if (event->m_numParams > 0) {
            if (!field_158 || (index = sub_09c78a0(field_158, param(0).m_value)) < 0)
                break;
        }
        sub_09223b0((Composite939*)field_210, index);
        break;
    }
    case 0x5a997d9d:
    case 0x1c74bdde:
    case 0x5db69b72:
    case 0x620cffde: {
        if (!body)
            break;
        I32 index = -1;
        U32 joint = event->m_numParams > 0 ? (U32)param(0).m_value : 0;
        if (joint && (!field_158 || (index = sub_09c78a0(field_158, joint)) < 0))
            break;
        if (message == 0x5a997d9d || message == 0x1c74bdde)
            sub_0922620((Composite939*)field_210, message == 0x5a997d9d, index);
        else
            sub_0922520((Composite939*)field_210, message == 0x5db69b72, index);
        break;
    }
    case 0xa51f87ea:
    case 0xc77d26ae:
    case 0x8548ce15:
    case 0xad4bb9d5:
    case 0xed1ff2a0: {
        U32 mode = message == 0xa51f87ea ? 8 : message == 0xc77d26ae ? 0 :
                   message == 0x8548ce15 ? 2 : message == 0xad4bb9d5 ? 3 : 1;
        U32 joint = event->m_numParams > 0 && body ? (U32)param(0).m_value : 0;
        if (!joint)
            vf_390(mode);
        else if (field_158) {
            I32 index = sub_09c78a0(field_158, joint);
            if (index >= 0)
                sub_0922720((Composite939*)field_210, mode, index, false);
        }
        break;
    }
    case 0x64ccaa8b:
        respond(false);
        if (body && GoAt<U32>(body, 0x10)) {
            auto* first = GoAt<void*>(body, 0x48);
            if (first && sub_0a6c4c0(first))
                respond(true);
        }
        break;
    case 0x7f0311e4: GoAt<U8>(this, 0x145) |= 0x40; break;
    case 0xceae8edb: GoAt<U8>(this, 0x145) &= ~0x40; break;
    case 0x0ceb848a: field_2f0 |= 2; break;
    case 0x8d4bd02a: field_2f0 &= ~2; break;
    case 0x7ba8ed16: sub_07dc5c0(this, true); break;
    case 0x7e5ad594: sub_07dc5c0(this, false); break;
    case 0xf4b16e40: sub_07e0100(this, true); break;
    case 0xc9127c6b: sub_07e0100(this, false); break;
    case 0xb6907664:
        if (field_148)
            sub_0acfd80((IDrawControl*)field_148);
        break;
    case 0x196ae292:
        if (field_148)
            sub_0acf930((IDrawControl*)field_148);
        break;
    case 0xf57ba7ff:
    case 0x271af020:
    case 0x223e0be4:
    case 0x2d7f5d3e:
        if (void* draw = field_148) {
            I32 view = event->m_numParams > 0 ? (I32)param(0).m_value : -1;
            if (message == 0xf57ba7ff) {
                sub_0acf840(draw, view);
                sub_0ad1250(draw);
            } else if (message == 0x271af020) {
                sub_0acfc90(draw, view);
                sub_0ad11e0(draw, field_a8);
            } else if (message == 0x223e0be4)
                sub_0ad0450(draw, view);
            else
                sub_0ad0350(draw, view);
        }
        break;
    case 0xdc3d0961:
        if (auto* tracker = (Unk_SplineTracker*)vf_440()) {
            event->m_response.m_value = tracker->sub_07c65c0();
            event->m_response.m_type = 3;
        }
        break;
    case 0xf515bd98: {
        bool ok = false;
        if (event->m_numParams >= 2) {
            U32 name = param(0).m_value;
            I32 mode = param(1).m_value;
            if (auto* tracker = (Unk_SplineTracker*)vf_440()) {
                if (!name) {
                    tracker->vf_08(nullptr, false);
                    ok = true;
                } else if (auto* spline = sub_07824a0(&g_1643670, name, 0))
                    ok = tracker->sub_07c5660(spline, mode);
            }
        }
        respond(ok);
        return;
    }
    case 0xdbb01bf4: {
        Unk_BoxedValue result;
        result.m_type = 9;
        sub_0becb40((void**)&result.m_value, field_198);
        event->m_response = result;
        return;
    }
    case 0x9f72cde2:
        if (GoAt<U8>(this, 0x144) & 0x40) {
            respond(false);
            return;
        }
        break;
    case 0xbf0420a2:
        if (GoAt<U8>(this, 0x146) & 1) {
            Process* sender = Unk_ProcessFromHandle(event->m_senderRec, event->m_senderPid);
            Unk_BoxedValue result, args[4] = {};
            sub_0a71ca0(&result, nullptr, 0, 0x538f5230, sender ? sender->m_pHandle : nullptr,
                        sender ? sender->field_8c : 0, &args[0], &args[1], &args[2], &args[3]);
        }
        break;
    }
    Process::vf_78(event);
}

// @func 0x007e0600
void NdGameObject::vf_230()
{
    if (!field_158)
        return;
    static const char file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nd-game-object.cpp";
    auto skinning = [this]() { return *(U8**)((U8*)field_158 + 0x108); };
    RECON_ASSERTF(skinning(), "m_pAnimData->m_pSkinningBoneMats", file, "DisableAnimation", 0x54d,
                  "DisableAnimation(): Object '%s' has no m_pSkinningBoneMats!\n", vf_30());
    ((Unk_AnimData*)field_158)->SetMode(0);
    if (field_210)
        sub_0920610((Composite939*)field_210);
    sub_09ff3b0((Unk_AnimMgr*)g_172ad80, (Unk_AnimData*)field_158, (void*)sub_07e0860);
    *(U16*)field_158 &= ~0x38;
    if (field_210)
        sub_0920650((Composite939*)field_210, false);
    if (!skinning())
        return;

    field_144 &= ~0x800000;
    U32 joints = *(U16*)(*(U8**)((U8*)field_158 + 0x28) + 12);
    I32 hidden[16];
    I32 count = (I32)vf_330((U64)hidden);
    if (count > 0) {
        U8* matrices = skinning();
        field_144 |= 0x800000;
        for (I32 i = 0; i < count; ++i) {
            I32 index = hidden[i];
            RECON_ASSERT(index >= 0 && (U32)index < joints, "hiddenIndex >= 0 && hiddenIndex < numJoints",
                         file, "DisableAnimation", 0x568);
            memset(matrices + index * 0x30, 0, 0x30);
        }
    }
    if (!g_1524c08[1] && !(field_144 & 0x800000) && (U8)vf_338()) {
        *(U16*)field_158 |= 0x100;
        sub_09ff2d0((Unk_AnimMgr*)g_172ad80, (Unk_AnimData*)field_158, false);
    } else {
        *(U16*)field_158 &= ~0x100;
    }
}

// @func 0x007e0860
void sub_07e0860(Unk_AnimData* anim)
{
    auto* process = Unk_ProcessFromHandle((Unk_ProcessHandleRec*)anim->m_hOwnerRec, anim->m_hOwnerId);
    auto* obj = AsGameObject(process);
    auto* simple = sub_07ba100(process);
    if (simple && !g_1524c08[7] && simple->field_320 && simple->field_324 > 0)
        sub_07e8f60(simple);
    Locator loc = obj->m_boundFrame.GetLocatorWs();
    bool moved = (_mm_movemask_ps(_mm_cmpeq_ps(loc.m_pos.m, obj->field_390.m_pos.m)) & 7) != 7
              || _mm_movemask_ps(_mm_cmpeq_ps(loc.m_rot.m, obj->field_390.m_rot.m)) != 15;
    obj->field_390 = loc;
    auto* mgr = (Unk_AnimMgr*)g_172ad80;
    if (obj->field_210 && !g_1524c08[6] && sub_091e840((Composite939*)obj->field_210)) {
        FastAnimDataUpdateBoundAndSkinning(obj, anim);
    } else {
        if (moved) {
            if (obj->field_210) {
                auto* parents = (Locator*)anim->m_28.m_10;
                for (U32 i = 0; i < *(U16*)((U8*)anim->m_28.m_00 + 14); ++i) {
                    I32 parent = sub_09f6e20(&anim->m_28, i);
                    Locator root = parent < 0 ? loc : parents[parent];
                    auto* pose = sub_09f6c50(&anim->m_28, i);
                    Locator world(_mm_add_ps(UnkQ_Rotate(root.m_rot.m, pose->m_trans.m), root.m_pos.m),
                                  UnkQ_Mul(root.m_rot.m, pose->m_rot.m));
                    sub_09f6c30(&anim->m_28, i, &world);
                }
            }
            anim->SetLocator(loc);
            if (!(anim->m_flags & 1))
                sub_07e83f0(obj, (U8*)anim, &loc);
        }
        if ((anim->m_flags & 0x200) && (void*)anim->m_f8.m_10 != g_1716430) {
            sub_09ff2d0(mgr, anim, false);
            anim->m_flags |= 0x100;
        }
        if (!(anim->m_flags & 0x200))
            sub_07e94c0((U8*)anim);
    }
    if (obj->field_210) {
        sub_09206a0((Composite939*)obj->field_210);
        UpdateCloth((Composite939*)obj->field_210);
    }
    if ((anim->m_flags & 0x100) && anim->m_f8.m_10) {
        bool share = CanShareSkinningMatrices(anim);
        if (share) {
            anim->m_f8.m_10 = anim->m_f8.m_18 = (U64)g_1716430;
            anim->m_128.m_08 = 0;
            anim->m_138 = 0;
        }
        sub_09ff2d0(mgr, anim, share);
        anim->m_flags &= ~0x100;
    }
    if (simple) {
        if (simple->field_1f4)
            sub_07e9550(simple);
        if (simple->field_148) {
            Locator root = simple->vf_618();
            sub_0ad1d30((IDrawControl*)simple->field_148, &root, &anim->m_28);
        }
    }
    sub_0a7db10(obj);
}

// @func 0x007e1400
void NdGameObject::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    auto move = [=](size_t offset) {
        auto& p = GoAt<uintptr_t>(this, offset);
        if (p && p >= lo && p < hi)
            p += delta;
    };
    auto component = [=](size_t offset, size_t slot) {
        if (auto* p = GoAt<void*>(this, offset)) {
            GoSlot<void(*)(void*, I64, uintptr_t, uintptr_t)>(p, slot)(p, delta, lo, hi);
            move(offset);
        }
    };
    move(0x3b0);
    move(0x338);
    move(0x340);
    move(0x348);
    if (field_148) {
        sub_0acf560((IDrawControl*)field_148, delta, lo, hi);
        move(0x148);
    }
    if (field_150) {
        sub_09f9a30(field_150, delta, lo, hi);
        move(0x150);
    }
    if (field_158)
        ((Unk_AnimData*)field_158)->Relocate(delta, lo, hi);
    move(0x360);
    move(0x368);
    move(0x170);
    component(0x2d8, 0x18);
    if (field_198) {
        sub_0764080((SsInstance*)field_198, delta, lo, hi);
        move(0x198);
    }
    if (field_210) {
        sub_0920aa0((Composite939*)field_210, delta, lo, hi);
        move(0x210);
    }
    if (field_278) {
        sub_08a1570((Unk_PlatformControl*)field_278, delta, lo, hi);
        move(0x278);
    }
    if (field_168) {
        sub_0a051e0((Unk_AttachSystem*)field_168, delta, lo, hi);
        move(0x168);
    }
    component(0x2c8, 0);
    if (field_2c0) {
        ((Unk_SplineTracker*)field_2c0)->sub_07c4dd0(delta, lo, hi);
        move(0x2c0);
    }
    component(0x160, 0);
    if (field_2e0) {
        ((Unk_NetController*)field_2e0)->sub_0c04110(delta, lo, hi);
        move(0x2e0);
    }
    move(0x2e8);
    if (field_180) {
        sub_0845b00((Unk_SplasherJoints*)field_180, delta, lo, hi);
        move(0x180);
    }
    if (field_188) {
        sub_0847980((Unk_Splashers*)field_188, delta, lo, hi);
        move(0x188);
    }
    move(0x358);
    Process::vf_10(delta, lo, hi);
}

// @func 0x007e2290
U32 NdGameObject::vf_5e0(U64 a1, U64 a2)
{
    void* props = (void*)a1;
    void* data = (void*)a2;
    auto* ids = &GoAt<U32>(data, 0x218);
    for (U32 i = 0; i < GoAt<U32>(data, 0x10); ++i) {
        U32 id = ids[i];
        auto* mesh = GoAt<Unk_MeshRes*>(data, 0x18 + 8*i);
        U32 color = GoAt<U32>(data, 0x518 + 4*i);
        U64 mask = U64(1) << (i & 63);
        bool enabled = (GoAt<U64>(data, 0x618 + 8*(i >> 6)) & mask) != 0;
        if (AddMesh((IDrawControl*)field_148, mesh, enabled, color) > 0) {
            sub_0c84610(6);
            sub_0c84a70("Could not add mesh '%s' to the draw control!\n", "");
        } else if (GoAt<U64>(data, 0x620 + 8*(i >> 6)) & mask)
            sub_0acf9a0(field_148, id, -1);
    }
    if (GoAt<U8>(data, 0xd)) {
        vf_288();
        bool empty = !GoAt<U64>(data, 0x628);
        field_144 = ((field_144 & 0xffc7ffff) | (empty ? 0x300000 : 0)) ^ 0x280000;
    }
    float def = -1;
    auto& scale = GoAt<float>(this, 0x1f0);
    scale = GoSlot<float(*)(void*, U32, float*)>(props, 0x18)(props, 0xa7527a3b, &def);
    if (scale != -1) {
        for (U32 i = 0; i < ((Unk_GoDrawControl*)field_148)->m_numEntries; ++i) {
            auto& mesh = ((Unk_GoDrawControl*)field_148)->m_pEntries[i];
            for (U32 j = 0; j < mesh.m_numInst; ++j)
                sub_0afc070((Unk_FgInstance*)mesh.m_inst[j].m_pInst, scale);
        }
    }
    U32 first = 1, second = 1;
    GoSlot<U32(*)(void*, U32, U32*)>(props, 0x10)(props, 0x23d80cb2, &first);
    GoSlot<U32(*)(void*, U32, U32*)>(props, 0x10)(props, 0x310080be, &second);
    if (GoAt<U32>(data, 0x14)) {
        if (!field_3b0) {
            auto* list = (U32*)operator new(0x104);
            *list = 0;
            field_3b0 = list;
        }
        auto* list = (U32*)field_3b0;
        for (U32 i = 0; list && i < GoAt<U32>(data, 0x14) && *list < 64; ++i)
            list[++*list] = ids[63 - i];
    }
    if (field_2e8) {
        for (int i = 0; i < 8; ++i)
            if (field_2e8[i]) {
                sub_0723d70(g_1622210, (U64)field_2e8[i]);
                field_2e8[i] = nullptr;
            }
        int n = 0;
        for (int i = 0; i < 8 && n < 8; ++i) {
            auto* name = GoAt<const char*>(data, 0x658 + 8*i);
            if (name && *name)
                if (void* res = sub_0723d50(g_1622210, name))
                    field_2e8[n++] = res;
        }
    }
    return 0;
}

// @func 0x007e2b10
void NdGameObject::vf_350()
{
    if (field_180 && vf_250()) {
        sub_0845b80((Unk_SplasherJoints*)field_180);
        if (field_188)
            sub_0847c20((Unk_Splashers*)field_188);
    }
    if (field_150)
        sub_07e2eb0(this, sub_09fb580(field_150));
    if (field_358)
        ((Unk_BgAttacher*)field_358)->Update((Unk_BgAttachedObject*)this);

    __m128 pos = m_boundFrame.GetLocatorWs().m_pos.m;
    Locator loc = m_boundFrame.GetLocatorWs();
    __m128 tip = _mm_add_ps(loc.m_pos.m, UnkQ_Rotate(loc.m_rot.m, _mm_setr_ps(0, 0, 1, 0)));
    float dt = *(float*)((U8*)g_1524a70.field_18 + 0xa8);
    if (dt > 0) {
        __m128 d = _mm_sub_ps(pos, field_220.m);
        if (!(_mm_cvtss_f32(UnkV_Dot3(d, d)) >= 64.0f)) {
            __m128 inv = UnkV_RecipNR(_mm_set1_ps(dt));
            field_230.m = _mm_mul_ps(d, inv);
            __m128 rel = _mm_sub_ps(_mm_mul_ps(_mm_sub_ps(tip, field_240.m), inv), field_230.m);
            __m128 arm = _mm_sub_ps(tip, pos);
            field_250.m = _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(arm, _mm_permute_ps(rel, 9)),
                                                   _mm_mul_ps(rel, _mm_permute_ps(arm, 9))), 9);
        }
    }
    field_220.m = pos;
    field_240.m = tip;
    if (field_210)
        sub_0920a90((Composite939*)field_210);
    if (auto* body = (RigidBody*)vf_388())
        sub_090d670(body);
    if (field_278)
        sub_08a1de0((Unk_PlatformControl*)field_278, this);
    if (field_260)
        sub_07e2fb0(this);
    if (field_2f0 & 0x80) {
        if (!field_278 || !*(U32*)((U8*)field_278 + 0x418)) {
            auto* spawner = (U8*)vf_138();
            if (spawner && *(void**)(spawner + 0x58)) {
                Process* children[256];
                U32 count = 0;
                for (auto* p = sub_0898540(&field_280); p; p = *(Process**)((U8*)p + 0xa0)) {
                    if (count < 256)
                        children[count++] = p;
                }
                for (U32 i = 0; i < count; ++i)
                    children[i]->vf_50();
            }
            auto* parent = (NdGameObject*)sub_07cdfc0();
            sub_07e32e0(this, parent, sub_07cdf20());
        }
        field_2f0 &= ~0x80;
    }
    if (field_170)
        ((Unk_Targetable*)field_170)->sub_07b0c60(field_168);
    if (field_148) {
        Locator root = vf_618();
        sub_0ad1d30((IDrawControl*)field_148, &root, field_158 ? (U8*)field_158 + 0x28 : nullptr);
    }
    float elapsed = GetProcessDeltaTime();
    if (elapsed > 0)
        UpdateProbeTreeWeightControls(this, elapsed);
}

// @func 0x007e2fb0
void sub_07e2fb0(NdGameObject* obj)
{
    if (!obj->field_260)
        return;
    Unk_Vec4 pos = obj->m_boundFrame.m_loc.m_pos;
    if (obj->field_150) {
        U32 joint = *(U32*)((U8*)obj->field_260 + 8);
        auto* cache = (Unk_AnimDataSub28*)sub_09f88d0(obj->field_150);
        if (joint < *(U16*)((U8*)cache->m_00 + 12)) {
            auto* location = sub_09f6a80(cache, joint);
            auto* parent = obj->m_boundFrame.GetParentSpace();
            pos.m = UnkQ_InvRotate(parent->m_rot.m, _mm_sub_ps(location->m, parent->m_pos.m));
        }
    }
    StoreBlockerPosition(obj->field_260, pos);
    if (!(obj->field_2f0 & 0x40))
        return;
    obj->field_2f0 &= ~0x40;
    void* poly = sub_08991d0((const NavPolyHandle*)&obj->field_270);
    bool blocked = false;
    if (poly) {
        blocked = *((U8*)poly + 0x61) & 0x10;
        sub_0883d70(poly, false);
    }
    if (!(obj->field_2f0 & 0x20)) {
        sub_08990b0((U64*)((U8*)obj->field_260 + 0x10), nullptr);
        return;
    }
    if (obj->field_210 && !(*((U8*)obj->field_260 + 0x24) & 2)) {
        obj->vf_608((U64)obj->field_210);
    } else {
        Unk_FindNavMeshParams query = {};
        query.m_radius = 0.5f;
        query.m_yThreshold = 2.0f;
        query.m_pos = obj->m_boundFrame.GetLocatorWs().m_pos;
        query.m_bindSpawnerId = obj->m_bindSpawnerId;
        sub_089a6e0(g_1520860, &query);
        if (query.m_pPoly) {
            sub_08990b0((U64*)((U8*)obj->field_260 + 0x10), query.m_pMesh);
            auto& flags = *((U8*)obj->field_260 + 0x24);
            flags = (flags & ~0x40) | (*((U8*)query.m_pPoly + 0x61) & 0x40);
        }
    }
    if (blocked)
        sub_0883d70(poly, true);
}

// @func 0x007e32e0
void sub_07e32e0(NdGameObject* obj, NdGameObject* parent, RigidBody* anchor)
{
    // Shared registration lock, local static guard at 0x7e3317.
    struct RegistrationLock {
        Unk_SpinLock lock;
        RegistrationLock() {
            __atomic_store_n(&lock.m_word, I64(0), __ATOMIC_SEQ_CST);
            lock.field_10 = 0;
        }
    };
    static RegistrationLock guard;
    auto* spawner = (void*)obj->vf_138();
    if (!spawner || !obj->field_210)
        return;
    auto* level = GoAt<Level*>(spawner, 0x58);
    if (!level)
        return;
    U32 bindId = 0;
    if (parent)
        if (auto* p = (void*)parent->vf_138())
            bindId = GoAt<U32>(p, 0x28);
    I32 count = GoAt<I32>(obj->field_210, 0x10);
    for (I32 i = 0; i < count; ++i) {
        auto* body = (RigidBody*)(GoAt<uintptr_t>(obj->field_210, 0x48) + i * 0x120ull);
        if (!body)
            continue;
        Locator loc = body->m_loc;
        U32 joint = sub_0907c10(body);
        Locator base(_mm_setzero_ps(), _mm_setr_ps(0,0,0,1));
        if (parent) {
            base = anchor->m_loc;
            if (body == anchor)
                loc = Locator(_mm_setzero_ps(), _mm_setr_ps(0,0,0,1));
            else {
                loc.m_pos = UnkQ_InvRotate(base.m_rot.m, _mm_sub_ps(loc.m_pos.m, base.m_pos.m));
                loc.m_rot = UnkQ_Mul(UnkQ_Conj(base.m_rot.m), loc.m_rot.m);
            }
        }
        Unk_Mat34 matrix;
        sub_0c6f390(&matrix, (const Unk_PosQuat&)loc);
        void* features = sub_0a6c4d0(body);
        if (!features)
            continue;
        for (U32 j = 0; j < GoAt<U32>(features, 0x18); ++j) {
            auto* corner = GoAt<Unk_FeatureCorner*>(features, 0x10) + j;
            if (!sub_06e75c0(corner, matrix))
                continue;
            Unk_CoverApInfo info;
            info.field_00 = 0;
            Locator local;
            if (!sub_08a7890(&loc, corner, &info, &local))
                continue;
            Unk_SpinLockAcquire(&guard.lock.m_word);
            Locator world(_mm_add_ps(UnkQ_Rotate(base.m_rot.m, local.m_pos.m), base.m_pos.m),
                          UnkQ_Mul(base.m_rot.m, local.m_rot.m));
            BoundFrame frame(world, Unk_Binding(anchor));
            if (void* slot = sub_0799a00(level)) {
                auto* pack = new (slot) Unk_CoverActionPack(frame, level, info, joint);
                GoAt<U8>(pack, 0xb4) |= 4;
                Unk_ApRegisterParams params;
                params.pLevel = level;
                params.m_bindSpawnerId = bindId;
                params.m_yThreshold = 1;
                if (pack->TryRegisterSelf(params))
                    sub_07e7660(obj, (Process*)pack);
                else
                    GoSlot<void(*)(void*)>(pack, 0)(pack);
            }
            Unk_SpinLockRelease(&guard.lock.m_word);
        }
    }
}

// @func 0x007e5610
void NdGameObject::vf_1c0(U64 a1, U64 a2, U64 a3)
{
    const auto* old = (const Locator*)a2;
    Locator copy = *old;
    NdLocatableObject::vf_1c0(a1, (U64)&copy, a3);
    auto* body = (const RigidBody*)a3;
    if (body && sub_0a6c2d0(body)) {
        auto* owner = (NdGameObject*)sub_0a6c2d0(body);
        if (owner->field_278)
            sub_08a19a0((Unk_PlatformControl*)owner->field_278, this);
    }
    if (a1 == a3)
        return;
    Locator now = *m_boundFrame.GetParentSpace();
    __m128 pos = UnkQ_InvRotate(now.m_rot.m, _mm_sub_ps(old->m_pos.m, now.m_pos.m));
    __m128 rot = UnkQ_Mul(UnkQ_Conj(now.m_rot.m), old->m_rot.m);
    Unk_Mat44 m = GameObjectMatrix(pos, rot);
    if (field_260)
        sub_08a8d70((Unk_NavQuad906*)field_260, &m);
}

// @func 0x007e6650
bool sub_07e6650(NdGameObject* obj, const Unk_Vec4* offset, float halfX, float halfZ)
{
    if (halfX < __FLT_EPSILON__ || halfZ < __FLT_EPSILON__)
        return false;
    Locator local = obj->m_boundFrame.m_loc;
    const Locator* parent = obj->m_boundFrame.GetParentSpace();
    Unk_FindNavMeshParams query = {};
    query.m_pos.m = _mm_add_ps(UnkQ_Rotate(parent->m_rot.m, local.m_pos.m), parent->m_pos.m);
    query.m_radius = 0.5f;
    query.m_yThreshold = 2.0f;
    query.m_bindSpawnerId = obj->m_bindSpawnerId;
    sub_089a6e0(g_1520860, &query);
    if (!query.m_pPoly)
        return false;
    auto* blocker = (Unk_NavQuad906*)((NavBlockerMgr*)&g_167b450)->Allocate(obj, 3, query.m_pMesh);
    Unk_Mat44 m = GameObjectMatrix(_mm_setzero_ps(), local.m_rot.m);
    __m128 center = _mm_add_ps(_mm_mul_ps(m.row[0].m, UnkV_Splat0(offset->m)),
                               _mm_mul_ps(m.row[1].m, UnkV_Splat1(offset->m)));
    center = _mm_add_ps(center, _mm_mul_ps(m.row[2].m, UnkV_Splat2(offset->m)));
    center = _mm_blend_ps(center, _mm_set1_ps(1), 8);
    Unk_Vec4 points[4];
    for (U32 i = 0; i < 4; ++i) {
        __m128 x = _mm_mul_ps(m.row[0].m, _mm_set1_ps(i == 1 || i == 2 ? -halfX : halfX));
        __m128 z = _mm_mul_ps(m.row[2].m, _mm_set1_ps(i >= 2 ? -halfZ : halfZ));
        points[i].m = _mm_add_ps(_mm_add_ps(x, z), center);
    }
    sub_08a8d20(blocker, points);
    StoreBlockerPosition(blocker, local.m_pos);
    auto& flags = *((U8*)blocker + 0x24);
    flags = (flags & ~0x40) | (*((U8*)query.m_pPoly + 0x61) & 0x40);
    RECON_ASSERT(!obj->field_260, "m_pNavBlocker == NULL",
                 "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nd-game-object.cpp",
                 "SetNavBlocker", 0xf02);
    obj->field_260 = blocker;
    return true;
}

// @func 0x007e6a60
void NdGameObject::vf_600(U64 a1, U64 a2, U64 a3)
{
    if (!field_260)
        return;
    auto* blocker = (Unk_NavQuad906*)field_260;
    const Locator* parent = m_boundFrame.GetParentSpace();
    auto unpack = [blocker]() {
        // [V] Packed half triples. Nonzero subnormals take the normal exponent bias.
        auto expand = [](U16 h) {
            U32 mag = h & 0x7fff;
            U32 bits = ((U32)(h & 0x8000) << 16) | (mag ? (mag << 13) + 0x38000000 : 0);
            if (mag > 0x7bff)
                bits |= 0x7f800000;
            return _mm_cvtss_f32(_mm_castsi128_ps(_mm_cvtsi32_si128(bits)));
        };
        const U16* v = (const U16*)blocker;
        return _mm_setr_ps(expand(v[0]), expand(v[1]), expand(v[2]), expand(v[1]));
    };
    Unk_FindNavMeshParams query = {};
    query.m_pos.m = UnkQ_Rotate(parent->m_rot.m, unpack()) + parent->m_pos.m;
    query.m_radius = 0.5f;
    query.m_yThreshold = 2.0f;
    query.m_bindSpawnerId = m_bindSpawnerId;
    sub_089a6e0(g_1520860, &query);
    if (!query.m_pPoly)
        return;

    __m128 low = *(const __m128*)a2;
    __m128 ext = *(const __m128*)a3 - low;
    __m128 center = low + ext * _mm_set1_ps(0.5f);
    __m128 half = _mm_max_ps(_mm_andnot_ps(_mm_set1_ps(-0.0f), ext), _mm_set1_ps(0.251f)) * _mm_set1_ps(0.5f);
    __m128 bounds[] = {center - half, center + half};
    Locator pose = *(const Locator*)a1;
    Unk_Mat44 m = GameObjectMatrix(UnkQ_InvRotate(parent->m_rot.m, pose.m_pos.m - parent->m_pos.m),
                                    UnkQ_Mul(UnkQ_Conj(parent->m_rot.m), pose.m_rot.m));
    // [V] 0x1121af0. Pick the face most closely aligned with parent Y.
    static const U8 faces[6][4] = {
        {1,3,7,5}, {4,6,2,0}, {2,6,7,3}, {1,5,4,0}, {4,5,7,6}, {2,3,1,0}
    };
    U32 axis = 0;
    for (U32 i = 1; i < 3; ++i)
        if (__builtin_fabsf(m.row[i].m[1]) > __builtin_fabsf(m.row[axis].m[1]))
            axis = i;
    const U8* face = faces[2 * axis + (m.row[axis].m[1] < 0)];
    __m128 origin = unpack();
    Unk_Vec4 points[4];
    for (U32 i = 0; i < 4; ++i) {
        U32 j = face[i];
        __m128 x = UnkV_Splat0(bounds[j & 1]);
        __m128 y = UnkV_Splat1(bounds[(j >> 1) & 1]);
        __m128 z = UnkV_Splat2(bounds[j >> 2]);
        points[i].m = m.row[0].m * x + m.row[1].m * y + m.row[2].m * z + m.row[3].m - origin;
    }
    sub_08a8d20(blocker, points);
    sub_08990b0((U64*)((U8*)blocker + 0x10), query.m_pMesh);
    auto& flags = *((U8*)blocker + 0x24);
    flags = (flags & ~0x40) | (*((U8*)query.m_pPoly + 0x61) & 0x40);
}

// @func 0x007e7780
void NdGameObject::vf_450()
{
    auto* tracker = (AutoSplineTracker*)field_2c0;
    bool reached = false;
    tracker->sub_07c7160(&reached);
    if (reached) {
        Unk_BoxedValue p0 = {}, p1 = {}, p2 = {}, p3 = {};
        p0.m_type = p1.m_type = 3;
        *(U32*)&p0.m_value = field_a8;
        *(U32*)&p1.m_value = tracker->sub_07c65c0();
        sub_0777390(&g_1642b90, 0x2a9f3c12, &p0, &p1, &p2, &p3);
    }
    Unk_Vec4 point = tracker->GetCurrentPoint();
    Unk_Vec4 tangent = tracker->GetCurrentTangent();
    Unk_Vec4 up(_mm_setr_ps(0, 1, 0, 0));
    Unk_Vec4 q = sub_0c6e230(tangent, up, true);
    Unk_Mat44 m = GameObjectMatrix(point.m, q.m);
    Unk_Vec4 rot;
    sub_0cd1060(&rot, m);
    sub_07cdd90(Locator(m.row[3].m, rot.m));
}

// @func 0x007e8520
void FastAnimDataUpdateBoundAndSkinning(NdGameObject* obj, Unk_AnimData* anim)
{
    Locator world = obj->m_boundFrame.GetLocatorWs();
    auto* joints = (const Locator*)anim->m_28.m_10;
    Unk_Mat44 inverse = GameObjectMatrix(UnkQ_InvRotate(world.m_rot.m, _mm_setzero_ps() - world.m_pos.m),
                                          UnkQ_Conj(world.m_rot.m));
    anim->SetLocator(world);
    auto jointCount = [anim]() { return GoAt<U16>(anim->m_28.m_00, 0xc); };
    if (!(anim->m_flags & 1)) {
        U32 count = jointCount();
        Locator loc = obj->m_boundFrame.GetLocatorWs();
        sub_0a1f8d0(anim->m_pBound, &loc, joints, count, anim->m_80, (U8*)anim + 0x70, &anim->m_140);
    }
    sub_09ff2d0((Unk_AnimMgr*)g_172ad80, anim, false);
    Unk_AllocContext ctx = {0x31};
    auto* next = (__m128*)sub_0c812c0(48 * jointCount(), &ctx, 16);
    RECON_ASSERT(next, "pNextFrameSkinningBoneMats",
                 "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nd-game-object.cpp",
                 "FastAnimDataUpdateBoundAndSkinning", 0x16e5);
    auto& skin = GoAt<__m128*>(anim, 0x108);
    GoAt<__m128*>(anim, 0x110) = skin;
    skin = next;
    GoAt<U64>(anim, 0x130) = 0;
    anim->m_138 = 0;
    U32 count = jointCount();
    U32 scaled = GoAt<U16>(anim->m_28.m_00, 0xe);
    for (U32 i = 0; i < scaled || i < count; ++i) {
        // [V] Each inverse bind transform is stored as three packed rows.
        const __m128* bind = sub_09f6910(&anim->m_28) + 3 * i;
        Unk_Mat44 joint = GameObjectMatrix(joints[i].m_pos.m, joints[i].m_rot.m);
        __m128 col[4];
        for (U32 j = 0; j < 4; ++j) {
            __m128 v = joint.row[0].m * _mm_set1_ps(bind[0][j]) +
                       joint.row[1].m * _mm_set1_ps(bind[1][j]) +
                       joint.row[2].m * _mm_set1_ps(bind[2][j]) +
                       joint.row[3].m * _mm_set1_ps(j == 3);
            col[j] = inverse.row[0].m * UnkV_Splat0(v) + inverse.row[1].m * UnkV_Splat1(v) +
                     inverse.row[2].m * UnkV_Splat2(v) + inverse.row[3].m * UnkV_Splat3(v);
        }
        _MM_TRANSPOSE4_PS(col[0], col[1], col[2], col[3]);
        if (i < scaled) {
            __m128 scale = UnkV_Splat0(sub_09f6c50(&anim->m_28, i)->m_scale.m);
            for (U32 j = 0; j < 3; ++j)
                col[j] *= scale;
        }
        for (U32 j = 0; j < 3; ++j)
            _mm_storeu_ps((float*)&skin[3 * i + j], col[j]);
    }
    anim->m_flags |= 0x1000;
}

// @func 0x007e8f60
void sub_07e8f60(NdGameObject* obj)
{
    if (!obj->field_320 || !(obj->field_324 > 0))
        return;
    auto* ref = (Unk_GoSettingRef*)&obj->field_308;
    if (!GetSetting(ref))
        return;
    auto param = [ref](U32 offset) {
        return (U8*)sub_00fad40((Unk_ScriptPointer*)ref) + offset;
    };
    auto scalar = [param](U32 offset) { return *(float*)param(offset); };
    float fade = 1.0f;
    alignas(16) U8 storage[sizeof(BoundFrame)];
    auto* player = (BoundFrame*)storage;
    sub_0a7b8e0(player);
    auto* game = Unk_GetGameIface();
    using PlayerFrame = bool (*)(Unk_GameIface*, I32, BoundFrame*);
    if (((PlayerFrame)(*(void***)game)[0x70 / 8])(game, 0, player)) {
        __m128 pos = obj->m_boundFrame.GetLocatorWs().m_pos.m;
        __m128 v = _mm_sub_ps(player->GetLocatorWs().m_pos.m, pos);
        float d = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(v, v)));
        fade = 0.0f;
        if (scalar(0x30) > d) {
            float end = scalar(0x30);
            float span = end - scalar(0x34);
            float dist = d - scalar(0x34);
            __m128 inv = UnkV_RecipNR(_mm_set1_ps(span > 0.01f ? span : 0.01f));
            fade = 1.0f - (dist > 0 ? dist : 0.0f) * _mm_cvtss_f32(inv);
        }
    }
    __m128 rgb = _mm_loadu_ps((float*)param(0));
    float gain = *(float*)(g_1a85e50 + 0x10c0);
    float a = scalar(0x28);
    float b = scalar(0x2c);
    __m128 aux = _mm_loadu_ps((float*)param(0x10));
    float w = *(float*)(g_181a770 + 0x738);
    __m128 pos = obj->m_boundFrame.GetParentSpace()->m_pos.m;
    Unk_Vec4 color(_mm_setzero_ps());
    if (!g_181a770[0x408]) {
        gain *= obj->field_324;
        gain *= *(float*)&obj->field_328;
        gain *= *(float*)&obj->field_32c;
        color.m = _mm_mul_ps(_mm_blend_ps(rgb, _mm_setzero_ps(), 8), _mm_set1_ps(gain * fade));
    }
    Unk_Vec4 extra(_mm_blend_ps(aux, _mm_setzero_ps(), 8));
    Unk_Vec4 parent(_mm_blend_ps(pos, _mm_set1_ps(w), 8));
    auto* draw = (Unk_GoDrawControl*)obj->field_148;
    auto& phase = *(float*)&obj->field_330;
    for (U32 i = 0; i < draw->m_numEntries; ++i) {
        auto& e = draw->m_pEntries[i];
        for (U32 j = 0; j < e.m_numInst; ++j) {
            auto& inst = e.m_inst[j].m_pInst;
            if (!inst || !sub_0afc910(inst))
                continue;
            sub_0afcdb0(inst, 0, &color);
            void* p = inst;
            float value = scalar(0x24);
            Unk_Vec4 params(_mm_setr_ps(value, phase, a, b));
            sub_0afcdb0(p, 1, &params);
            sub_0afcdb0(inst, 2, &extra);
            sub_0afcdb0(inst, 3, &parent);
        }
    }
    float rate = scalar(0x20);
    phase = __builtin_fmodf(phase + GetProcessDeltaTime() * rate, 6.28318548f);
}

// @func 0x007e9550
void sub_07e9550(NdGameObject* obj)
{
    auto* cache = obj->field_158 ? (Unk_AnimDataSub28*)((U8*)obj->field_158 + 0x28) : nullptr;
    Locator loc = obj->field_158 && obj->field_208 != 0xffffffff
                ? *(const Locator*)sub_09f6a80(cache, obj->field_208)
                : obj->m_boundFrame.GetLocatorWs();
    auto* draw = (Unk_GoDrawControl*)obj->field_148;
    if (!draw || !draw->m_numEntries)
        return;
    __m128 delta = _mm_sub_ps(g_172db10[0].m_loc.m_pos.m, loc.m_pos.m);
    __m128 local = UnkQ_InvRotate(loc.m_rot.m, delta);
    __m128 bounds = _mm_loadu_ps((const float*)&obj->field_1f8);
    __m128 zero = _mm_setzero_ps();
    __m128 hi = _mm_max_ps(_mm_sub_ps(local, bounds), zero);
    __m128 lo = _mm_max_ps(_mm_sub_ps(_mm_sub_ps(zero, bounds), local), zero);
    __m128 dist = _mm_max_ps(lo, hi);
    float d = __builtin_sqrtf(_mm_cvtss_f32(UnkV_Dot3(dist, dist)));
    float fade = d / (*(float*)&obj->field_204 + 0.001f);
    fade = fade < 0 ? 0 : fade > 1 ? 1 : fade;
    for (U32 i = 0; i < draw->m_numEntries; ++i) {
        auto& e = draw->m_pEntries[i];
        for (U32 j = 0; j < e.m_numInst; ++j) {
            void* inst = e.m_inst[j].m_pInst;
            if (inst && sub_0afc910(inst))
                sub_0afcba0(e.m_inst[j].m_pInst, 2, 0, fade);
        }
    }
}

// @func 0x007e99b0
void NdGameObject::vf_5b8()
{
    auto* draw = (Unk_GoDrawControl*)field_148;
    auto* tracker = (AutoSplineTracker*)vf_440();
    if (tracker && tracker->sub_07c6560()) {
        if (field_144b[3] & 0x40)
            m_boundFrame.GetLocatorWs();
        vf_450();
        if (field_144b[3] & 0x40)
            m_boundFrame.GetLocatorWs();
        float distance = tracker->sub_07c6370(true);
        auto* spline = tracker->sub_07c6560();
        U32 index = GoAt<U32>(field_2b0, 0);
        const Unk_CatmullRom* expected = nullptr;
        if (index != ~0u) {
            auto* entry = &sub_0782cd0(&g_1643670)[index];
            if (GoAt<U64>(entry, 0x20) == GoAt<U64>(field_2b0, 8))
                expected = &sub_0782cd0(&g_1643670)[GoAt<U32>(field_2b0, 0)].m_spline;
        }
        auto& threshold = GoAt<float>(this, 0x284);
        if (expected == spline && threshold != 3.402823466e38f && distance >= threshold) {
            threshold = 3.402823466e38f;
            Unk_CatmullRomHandle h;
            sub_078b000(&h, (const Unk_CatmullRom*)nullptr);
            *(Unk_CatmullRomHandle*)field_2b0 = h;
            sub_076ec60((Unk_SsAction*)field_288);
        }
        tracker->sub_07c6f70();
    }

    auto* anim = field_150;
    auto* body = (Composite939*)field_210;
    if (sub_08e4250() && vf_398() && body && GoAt<U32>(body, 0x2c)) {
        auto* layer = sub_09fa230(anim, 0xdf446d1d);
        if (sub_0920e40(body)) {
            if (!layer) {
                layer = sub_09fa160(anim, 0xdf446d1d, (U8*)body + 0x98);
                if (layer)
                    sub_09f5120(layer, 1, 0, 1);
            }
            sub_0920fd0(body);
        } else if (layer)
            sub_09c6e90(layer, 1, 0);
    }
    if (field_144b[3] & 0x40)
        m_boundFrame.GetLocatorWs();
    if (!(field_2f0 & 1)) {
        U32 enabled = 0;
        if (field_210)
            enabled = GoAt<U32>(field_210, 0x50);
        else if (void* data = (void*)vf_388())
            enabled = GoAt<U16>(data, 0xae) & 3;
        if (enabled) {
            field_2f0 |= 1;
            sub_0782a70(&g_1643670, this);
        }
    }
    vf_228();
    if (field_338) {
        field_350 = 0;
        if (field_144 & 0x100)
            vf_500();
        auto bind = [this](void* texture, size_t offset) {
            if (!texture)
                return;
            for (I32 i = 0; i < (I32)vf_4f0(); ++i) {
                GoAt<void*>(GoAt<void*>(this, 0x338 + i * 8), offset) = texture;
                if (U32(i + 1) == vf_4f0())
                    ++field_350;
            }
        };
        if (field_144 & 0x200) {
            void* mask = sub_0a362d0();
            if (vf_508() == 1) {
                I32 index = vf_4c8();
                if (index >= 0)
                    mask = sub_0a35610(g_172e520, index);
            }
            bind(mask, 0x10);
        }
        if (field_144 & 0x400) {
            void* wet = sub_0a362d0();
            if (g_172e520[4])
                wet = sub_0a361d0(g_172e520, vf_4d0());
            bind(wet, 0x18);
        }
        RECON_ASSERT(draw, "pDrawCtrl", "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nd-game-object.cpp",
                     "ProcessUpdateInternal", 0x18df);
        I32 entries = draw->m_numEntries;
        for (I32 i = 0; i < entries; ++i) {
            auto& mesh = draw->m_pEntries[i];
            for (U32 j = 0; j < mesh.m_numInst; ++j) {
                if (auto* inst = (Unk_FgInstance*)mesh.m_inst[j].m_pInst) {
                    U32 count = field_350;
                    GoAt<U32>(sub_0afb770(inst), 0xd4) = count;
                }
            }
        }
    }
    if (field_360) {
        auto* slot = GoAt<U8*>(field_158, 0x148);
        for (; slot && GoAt<U32>(slot, 0); slot += 0x18) {
            if (GoAt<U32>(slot, 0) == 0x03d27700) {
                GoAt<U32>(slot, 0x10) = 16;
                GoAt<U64>(slot, 8) = field_368;
                slot[0x14] = (slot[0x14] & 0xfc) | 1;
                GoAt<U64>((void*)field_368, 8) = field_360;
                break;
            }
        }
    }
    if (field_1f4)
        sub_07e9550(this);
    sub_07defa0(this);
}
