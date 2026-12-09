// shared/src/gamelib/ndphys/buoyancy.cpp (TU 930, 0x8f3820..0x8f6837, 19 functions).
// Reconstruction by o55-gphys-4.  Path from the assert file string.
//
// Two parts:
//  * NoBuoyancyArea, a Process (type record g_16bc8d8, parent "Process", 0xe0 bytes, vtable
//    0x14e7a10 overriding the destructor and vf_60 Init) that registers the box spanned by the
//    spawners listed under property 0x47a6fba6 in a table of at most four areas
//    (g_16bc810 boxes, g_16bc890 owner handles, g_numNoBuoyancyAreas [N assert text]).
//  * The buoyancy controller (Unk_FloatCtrl, unk/game-object.h; class name UNRESOLVED) used by
//    NdBuoyantObject and NdRigidBodyObject: constructor, Init, relocation, support point and
//    bounding box of the body shape, sample addressing and SyncBuoyancyObjectDef.
//
// Names with image evidence: NoBuoyancyArea (type record), Init / GetSamplePointAddr /
// SyncBuoyancyObjectDef (assert function names).
//
// Left out (claims released): the simulation (Havok vector maths over the shape, not done
// faithfully in this batch):
//   0x8f4010 (3488 bytes, controller update 'Update'), 0x8f4ec0 UseExpensiveSimulation (575;
//   passes two undefined argument registers to 0x8f56c0, prototype UNRESOLVED),
//   0x8f5100 UseApproximationSimulation (1464), 0x8f56c0
//   CalculateBuoyancyCenterAndFractionUnderWaterExpensive (2547),
//   0x8f60c0 CalculateBuoyancyCenterAndFractionUnderWater (938).
//
// Shapes and the physics body are library objects; their members are reached through the
// offset helpers below (roles [I]): shape +0x0c type (8: list shape), +0x18 convex radius,
// list children at +0x28 (0x20-byte entries, shape first); slots +0x28 AABB, +0x48 support
// vertex, +0xb8 child count; body +0x10 world, +0x20 shape, +0x150 motion (slot +0x30 fills a
// 3x3 matrix), +0x214 / +0x216 half-precision damping values.
#include <stddef.h>
#include <stdint.h>
#include <float.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"    // Unk_TypeRecord, sub_0beb8e0
#include "unk/level.h"         // EntitySpawner, entity db, sub_07a0730, sub_0795d20, g_1524a70
#include "unk/game-object.h"   // Unk_FloatCtrl, Unk_BuoyancyDef
#include "unk/ndphys.h"

void* operator new(size_t size);
void* operator new[](size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }

#define BUOY_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/buoyancy.cpp"

// ---- library object views (offsets [V], roles [I]) ---------------------------------------------

template <class F> static inline F VSlot(const void* pObj, U32 off)
{
    return *(F*)(*(const U8* const*)pObj + off);
}

static inline U8 ShapeType(const void* pShape) { return *((const U8*)pShape + 0x0c); }
static inline float ShapeRadius(const void* pShape) { return *(const float*)((const U8*)pShape + 0x18); }
struct Unk_ListChildInfo                  // 0x20 bytes [V shl 5]
{
    const void* m_pShape;                // +0x00
    U8          pad_08[0x18];
};
static inline const void* ListChild(const void* pShape, I32 i)
{
    return (*(const Unk_ListChildInfo* const*)((const U8*)pShape + 0x28))[i].m_pShape;
}
static inline U32 NumChildShapes(const void* pShape)
{
    return VSlot<U32 (*)(const void*)>(pShape, 0xb8)(pShape);
}
static inline void ShapeSupport(const void* pShape, const __m128* pDir, __m128* pOut)
{
    VSlot<void (*)(const void*, const __m128*, __m128*)>(pShape, 0x48)(pShape, pDir, pOut);
}

// Collision dispatcher of the world (+0xc8): per shape type a 4-byte record at +0x220 whose byte
// +2 bit 7 marks convex shapes [I] (a one-bit field: `test byte, 0x80`).
struct Unk_ShapeTypeInfo                 // 4 bytes [V]
{
    U8 pad_00[2];
    U8 field_02_low : 7;
    U8 m_isConvex : 1;                   // [I]
    U8 pad_03;
};
static inline bool IsConvexShape(const void* pShape)
{
    const U8 type = ShapeType(pShape);
    const Unk_ShapeTypeInfo* pInfo =
        (const Unk_ShapeTypeInfo*)(*(const U8* const*)((const U8*)g_16982c0.m_pWorld + 0xc8) + 0x220);
    return pInfo[type].m_isConvex;
}

static inline Unk_HkWorld* BodyWorld(const Unk_HkRigidBody* pBody) { return *(Unk_HkWorld* const*)((const U8*)pBody + 0x10); }
static inline const void* BodyShape(const Unk_HkRigidBody* pBody) { return *(const void* const*)((const U8*)pBody + 0x20); }
static inline void* BodyMotion(Unk_HkRigidBody* pBody) { return (U8*)pBody + 0x150; }

// Library half: the upper 16 bits of the float.
static inline void SetHalf(Unk_HkRigidBody* pBody, U32 off, float f)
{
    union { float f; U32 u; } v;
    v.f = f;
    *(U16*)((U8*)pBody + off) = (U16)(v.u >> 16);
}

// ---- NoBuoyancyArea ----------------------------------------------------------------------------

void* operator new(size_t size);

class NoBuoyancyArea : public Process
{
public:
    NoBuoyancyArea() {}
    virtual ~NoBuoyancyArea();
    virtual I32 vf_60(Unk_ProcessSpawnInfo* pInfo);   // Init [N assert function name]

    U32 m_index;          // +0xc8 [N 'm_index < g_numNoBuoyancyAreas']
    U8  pad_cc[0xe0 - 0xcc];
};

struct Unk_NoBuoyancyBox                 // 0x20 bytes [V]
{
    Unk_Vec4 m_min;                      // +0x00
    Unk_Vec4 m_max;                      // +0x10
};
struct Unk_NoBuoyancyHandle : public Unk_ProcessHandle   // zeroed by the static initialiser [V]
{
    Unk_NoBuoyancyHandle() { m_pRec = NULL; m_id = 0; }
};

Unk_NoBuoyancyBox    g_16bc810[4];             // area boxes
Unk_NoBuoyancyHandle g_16bc890[4];             // owning processes
U32                  g_16bc8d0;                // g_numNoBuoyancyAreas [N assert text]
Unk_TypeRecord       g_16bc8d8;                // type record "NoBuoyancyArea"

// @func 0x008f3820
// Returns a zero vector through the hidden result pointer; no callers.  Role UNRESOLVED.
Unk_Vec4 sub_08f3820()
{
    Unk_Vec4 v;
    _mm_storeu_ps((float*)&v, _mm_setzero_ps());
    return v;
}

// @func 0x008f3830
// Init: box of the spawners named by every 0x47a6fba6 property, stored with this process's
// handle in the next free slot.  Process::vf_60's result is ignored; returns 0.
I32 NoBuoyancyArea::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    Process::vf_60(pInfo);
    __m128 vMin = g_1c06690[0x1e];
    __m128 vMax = _mm_xor_ps(vMin, _mm_castsi128_ps(_mm_set1_epi32((int)0x80000000)));
    const EntitySpawner* pSpawner = (const EntitySpawner*)((Unk_SpawnInfo_14ed1f0*)pInfo)->field_58;
    const Unk_EntityDbTable* pProps = pSpawner->m_pProps;
    for (Unk_EntityDbRecord* pRec = sub_079eae0(pProps, 0x47a6fba6); pRec != sub_079eb30(pProps); ++pRec) {
        if (pRec->m_key != 0x47a6fba6)
            continue;
        StringId32 def = 0;
        const StringId32 id = sub_079eba0(pRec->m_pValue, &def);
        const EntitySpawner* pArea = sub_07a0730(g_1524a70.field_48, id);
        if (pArea) {
            const Locator loc = sub_0795d20(pArea);
            vMin = _mm_min_ps(vMin, loc.m_pos.m);
            vMax = _mm_max_ps(vMax, loc.m_pos.m);
        }
    }
    m_index = g_16bc8d0++;
    RECON_ASSERT(m_index < g_16bc8d0, "m_index < g_numNoBuoyancyAreas", BUOY_FILE, "Init", 0x66);
    g_16bc810[m_index].m_min = vMin;
    g_16bc810[m_index].m_max = vMax;
    g_16bc890[m_index].m_pRec = m_pHandle;
    g_16bc890[m_index].m_id = field_8c;
    return 0;
}

// @func 0x008f39c0 sym=_ZN14NoBuoyancyAreaD2Ev
// @func 0x008f3ad0 sym=_ZN14NoBuoyancyAreaD0Ev
// Removes the area by moving the last one into its slot and telling that area's process its
// new index.
NoBuoyancyArea::~NoBuoyancyArea()
{
    const U32 last = --g_16bc8d0;
    g_16bc810[m_index] = g_16bc810[last];
    g_16bc890[m_index].m_id = g_16bc890[last].m_id;
    g_16bc890[m_index].m_pRec = g_16bc890[last].m_pRec;
    const U32 index = m_index;
    NoBuoyancyArea* pMoved = (NoBuoyancyArea*)Unk_ProcessFromHandle(g_16bc890[index].m_pRec, g_16bc890[index].m_id);
    if (pMoved)
        pMoved->m_index = index;
}

// @func 0x008f3af0
// Empty; no callers.  Signature UNRESOLVED.
void sub_08f3af0()
{
}

// @func 0x008f3b00 sym=_ZL22NoBuoyancyArea_FactoryPvS_
// Name: DB 'NoBuoyancyArea::$TypeFactory' [string-evidence: type record].
static void* NoBuoyancyArea_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(NoBuoyancyArea));
    return new (b) NoBuoyancyArea();
}

// ---- buoyancy controller -----------------------------------------------------------------------

// @func 0x008f3b40
// Constructor (out of line; Unk_FloatCtrl's inline constructor calls it).
void sub_08f3b40(Unk_FloatCtrl* p)
{
    p->m_pBody = NULL;
    p->m_pHkShape = NULL;
    p->field_14 = 0;
    p->field_16 = 0;
    ::new (p->m_triangle) Unk_HkTriangleShape();
    p->field_100 = -1;
    p->field_104 = 0;
    p->field_140 = 0.0f;
    p->field_170 = -1.0f;
    p->field_17c = 1.0f;
}

// @func 0x008f3be0
// Init: keeps the body and its shape (convex, or a list of convex shapes; anything else leaves
// field_184 false), copies the def (defaults without one) and the damping values into the body,
// and allocates the sample table for the expensive simulation.
void sub_08f3be0(Unk_FloatCtrl* pCtrl, Unk_HkRigidBody* pBody, const Unk_BuoyancyDef* pDef, float buoyancy, float scale)
{
    RECON_ASSERT(pDef, "pDef", BUOY_FILE, "Init", 0x90);
    RECON_ASSERT(pBody, "pBody", BUOY_FILE, "Init", 0x91);
    pCtrl->m_pHkShape = BodyShape(pBody);
    RECON_ASSERT(pCtrl->m_pHkShape, "m_pHkShape", BUOY_FILE, "Init", 0x94);
    if (IsConvexShape(pCtrl->m_pHkShape)) {
        pCtrl->field_10 = ShapeRadius(pCtrl->m_pHkShape);
    } else if (ShapeType(pCtrl->m_pHkShape) == 8) {
        RECON_ASSERT(!pDef->m_useFirstChildShape, "!pDef->m_useFirstChildShape", BUOY_FILE, "Init", 0x9c);
        const void* pList = pCtrl->m_pHkShape;
        pCtrl->field_10 = 0.0f;
        for (I32 i = 0; (U32)i < NumChildShapes(pList); i++) {
            const void* pChild = ListChild(pList, i);
            if (!IsConvexShape(pChild)) {
                pCtrl->field_184 = false;
                return;
            }
            const float r = ShapeRadius(pChild);
            pCtrl->field_10 = r > pCtrl->field_10 ? r : pCtrl->field_10;
        }
    } else {
        pCtrl->field_184 = false;
        return;
    }

    pCtrl->field_184 = true;
    *(float*)&pCtrl->field_150 = buoyancy;
    pCtrl->m_pBody = pBody;
    pCtrl->field_174 = scale;
    pCtrl->field_178 = 0.0f;
    pCtrl->field_140 = 0.0f;
    pCtrl->field_144 = 0.0f;
    Unk_HkWorld* pWorld = BodyWorld(pBody);
    if (pDef) {
        pCtrl->field_10c = pDef->field_08;
        pCtrl->field_110 = pDef->field_0c;
        pCtrl->field_114 = pDef->field_10;
        pCtrl->field_118 = pDef->field_14;
        pCtrl->field_11c = pDef->field_18;
        pCtrl->field_120 = pDef->field_1c;
        pCtrl->m_useExpensiveSimulation = pDef->m_useExpensiveSimulation;
        pCtrl->field_124 = pDef->field_24;
        pCtrl->field_128 = pDef->field_28;
        pCtrl->field_12c = pDef->field_2c;
        pCtrl->field_130 = pDef->field_30->m;
    } else {
        pCtrl->field_10c = 0.25f;
        pCtrl->field_110 = 1.0f;
        pCtrl->field_114 = 1.1f;
        pCtrl->field_118 = 4.0f;
        pCtrl->field_11c = 0.0f;
        pCtrl->field_120 = 0.0f;
        pCtrl->m_useExpensiveSimulation = false;
        pCtrl->field_124 = 0.0f;
        pCtrl->field_128 = 0.0f;
        pCtrl->field_12c = 0.0f;
        pCtrl->field_130 = _mm_setzero_ps();
    }
    if (pCtrl->field_11c > 0.0f)
        SetHalf(pBody, 0x214, pCtrl->field_11c);
    if (pCtrl->field_120 > 0.0f)
        SetHalf(pBody, 0x216, pCtrl->field_120);

    if (pWorld)
        sub_08e4320();
    __m128 inertia[3];
    void* pMotion = BodyMotion(pCtrl->m_pBody);
    VSlot<void (*)(void*, __m128*)>(pMotion, 0x30)(pMotion, inertia);   // result unused
    pCtrl->field_f0 = _mm_setzero_ps();
    pCtrl->field_d0 = _mm_setzero_ps();
    pCtrl->field_100 = -1;
    pCtrl->field_104 = 0;
    pCtrl->field_108_0 = 0;
    pCtrl->field_108_2 = 0;
    if (pCtrl->m_useExpensiveSimulation)
        pCtrl->m_fractionSamplesLocal = new Unk_Vec4[0x200];
    pCtrl->field_180 = *(const U32*)((const U8*)g_1524a70.field_18 + 0x38);   // UNRESOLVED member
    if (pWorld)
        sub_08e43c0();
}

// @func 0x008f3fe0
// Relocation of m_fractionSamplesLocal (caller 0x2dadf0).
void sub_08f3fe0(Unk_FloatCtrl* pCtrl, I64 delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)pCtrl->m_fractionSamplesLocal;
    if (q < (char*)hi && q >= (char*)lo && q)
        pCtrl->m_fractionSamplesLocal = (Unk_Vec4*)(q + delta);
}

// @func 0x008f4db0
// Supporting vertex of the shape in direction *pDir: the shape's own for a convex shape; for a
// list shape the child vertex with the largest projection (start: *pDir * FLT_MIN, projection
// FLT_MIN).  Other shapes leave *pOut unchanged.
void sub_08f4db0(const Unk_FloatCtrl* pCtrl, const __m128* pDir, __m128* pOut)
{
    const void* pShape = pCtrl->m_pHkShape;
    if (IsConvexShape(pShape)) {
        ShapeSupport(pShape, pDir, pOut);
        return;
    }
    if (ShapeType(pShape) != 8)
        return;
    *pOut = _mm_mul_ps(*pDir, _mm_set1_ps(FLT_MIN));
    float best = FLT_MIN;
    for (I32 i = 0; (U32)i < NumChildShapes(pShape); i++) {
        __m128 v;
        ShapeSupport(ListChild(pShape, i), pDir, &v);
        const float d = _mm_cvtss_f32(_mm_dp_ps(v, *pDir, 0x7f));
        if (d > best) {
            *pOut = v;
            best = d;
        }
    }
}

// @func 0x008f6470
// Address of sample (ii, jj, kk) in a dimLength x dimHeight x dimWidth grid (ii fastest).
Unk_Vec4* GetSamplePointAddr(Unk_Vec4* pSamples, I32 ii, I32 jj, I32 kk, I32 dimLength, I32 dimHeight, I32 dimWidth)
{
    RECON_ASSERT(ii >= 0 && ii < dimLength, "ii >= 0 && ii < dimLength", BUOY_FILE, "GetSamplePointAddr", 0x32f);
    RECON_ASSERT(jj >= 0 && jj < dimHeight, "jj >= 0 && jj < dimHeight", BUOY_FILE, "GetSamplePointAddr", 0x330);
    RECON_ASSERT(kk >= 0 && kk < dimWidth, "kk >= 0 && kk < dimWidth", BUOY_FILE, "GetSamplePointAddr", 0x331);
    return pSamples + ((dimWidth * jj + kk) * dimLength + ii);
}

// @func 0x008f6580
// Bounding box of the shape in the game body's space: centre (rotated and placed with the body's
// locator) and rotation in *pLoc, size in *pExtent.  No callers in the image.
void sub_08f6580(const Unk_FloatCtrl* pCtrl, Locator* pLoc, Unk_Vec4* pExtent)
{
    const RigidBody* pGameBody = sub_0904fa0(pCtrl->m_pBody);
    __m128 identity = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    sub_08e4320();
    const void* pShape = pCtrl->m_pHkShape;
    void (*getAabb)(const void*, const Unk_HkTransform*, float, __m128*) =
        VSlot<void (*)(const void*, const Unk_HkTransform*, float, __m128*)>(pShape, 0x28);
    Unk_HkTransform xf;
    xf.m_translation = _mm_setzero_ps();
    sub_0e20300(xf.m_col, &identity);
    __m128 aabb[2];
    getAabb(pShape, &xf, 0.0f, aabb);
    sub_08e43c0();
    const __m128 vMin = aabb[0];
    const __m128 vMax = aabb[1];
    const __m128 rot = pGameBody->m_loc.m_rot.m;
    const __m128 centre = _mm_mul_ps(_mm_add_ps(vMin, vMax), _mm_set1_ps(0.5f));
    pLoc->m_pos.m = _mm_add_ps(UnkQ_Rotate(rot, centre), pGameBody->m_loc.m_pos.m);
    pLoc->m_rot.m = rot;
    pExtent->m = _mm_sub_ps(vMax, vMin);
}

// @func 0x008f66a0
void SyncBuoyancyObjectDef(Unk_FloatCtrl* pCtrl, const Unk_BuoyancyDef* pDef)
{
    RECON_ASSERT(pDef, "pDef", BUOY_FILE, "SyncBuoyancyObjectDef", 0x3d6);
    pCtrl->field_10c = pDef->field_08;
    pCtrl->field_110 = pDef->field_0c;
    pCtrl->field_114 = pDef->field_10;
    pCtrl->field_118 = pDef->field_14;
    pCtrl->field_11c = pDef->field_18;
    pCtrl->field_120 = pDef->field_1c;
    pCtrl->m_useExpensiveSimulation = pDef->m_useExpensiveSimulation;
    pCtrl->field_124 = pDef->field_24;
    pCtrl->field_128 = pDef->field_28;
    pCtrl->field_12c = pDef->field_2c;
    pCtrl->field_130 = pDef->field_30->m;
    *(float*)&pCtrl->field_150 = pDef->field_04;
}

// @func 0x008f6780 sym=_GLOBAL__sub_I_buoyancy.cpp
// Static initialiser: the owner handles (above), then type "NoBuoyancyArea" (parent Process,
// 0x10000).
static void RegisterTypes()
{
    static const char kName[] = "NoBuoyancyArea";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_16bc8d8, (void*)kName, id, NoBuoyancyArea_Factory, 0x10000,
                StringToStringId("Process", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_16bc8d8, g_1520448);
}
static struct Unk_Init930 { Unk_Init930() { RegisterTypes(); } } s_init930;
