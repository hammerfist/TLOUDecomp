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
// Update selects the sample-grid or support-point simulation. Both pass the plane normal
// and origin. The grid calculation uses its cached water state instead of the two arguments.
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
    __m128 aabb[2];
    Unk_HkTransform xf;
    xf.m_translation = _mm_setzero_ps();
    sub_0e20300(xf.m_col, &identity);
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


#include "unk/msg.h"

static inline float BuoyClamp(float v) { return v>0.f ? (v<1.f?v:1.f) : 0.f; }
static inline __m128 BuoyRecip(__m128 v)
{
    __m128 r=_mm_rcp_ps(v);
    return _mm_mul_ps(r,_mm_sub_ps(_mm_set1_ps(2.f),_mm_mul_ps(v,r)));
}
static inline float BuoyLength(__m128 v)
{
    __m128 sq=_mm_dp_ps(v,v,0x7f);
    __m128 inv=_mm_rsqrt_ps(sq);
    __m128 adjust=_mm_sub_ps(_mm_set1_ps(3),_mm_mul_ps(inv,_mm_mul_ps(sq,inv)));
    inv=_mm_mul_ps(_mm_mul_ps(inv,_mm_set1_ps(.5f)),adjust);
    return _mm_cvtss_f32(_mm_andnot_ps(_mm_cmple_ps(sq,_mm_setzero_ps()),_mm_mul_ps(sq,inv)));
}

// @func 0x008f60c0
void CalculateBuoyancyCenterAndFractionUnderWater(Unk_FloatCtrl* p,const __m128* normal,
                                                  const __m128* origin,Unk_Vec4* center,float* fraction)
{
    RECON_ASSERT(!p->m_useExpensiveSimulation,"!m_useExpensiveSimulation",BUOY_FILE,
                 "CalculateBuoyancyCenterAndFractionUnderWater",0x303);
    __m128 n=*normal;
    if (_mm_cvtss_f32(UnkV_Splat1(n))<0.f) n=_mm_xor_ps(n,_mm_set1_ps(-0.f));
    __m128 up,high,low;
    sub_0e24cf0(&up,(const __m128*)((const U8*)p->m_pBody+0x1e0),&n);
    __m128 down=_mm_xor_ps(up,_mm_set1_ps(-0.f));
    sub_08f4db0(p,&up,&high);
    sub_08f4db0(p,&down,&low);
    sub_0e249e0(&high,(const Unk_HkTransform*)((const U8*)p->m_pBody+0x170),&high);
    high=_mm_add_ps(high,_mm_mul_ps(n,_mm_set1_ps(p->field_10)));
    sub_0e249e0(&low,(const Unk_HkTransform*)((const U8*)p->m_pBody+0x170),&low);
    low=_mm_add_ps(low,_mm_mul_ps(n,_mm_set1_ps(-p->field_10)));
    __m128 bottom=_mm_dp_ps(n,low,0x7f);
    __m128 depth=_mm_sub_ps(_mm_dp_ps(n,*origin,0x7f),bottom);
    __m128 height=_mm_sub_ps(_mm_dp_ps(n,high,0x7f),bottom);
    float t=BuoyClamp(_mm_cvtss_f32(_mm_mul_ps(depth,BuoyRecip(height))));
    *fraction=t;
    center->m=_mm_add_ps(low,_mm_mul_ps(_mm_sub_ps(high,low),_mm_set1_ps(.5f*t)));
}

static inline __m128 BuoyForce(Unk_FloatCtrl* p,float depthScale)
{
    float mass=sub_0f6d530(BodyMotion(p->m_pBody));
    U32 bits=(U32)*(const U16*)((const U8*)p->m_pBody+0x282)<<16;
    float gravityFactor,buoyancy;
    __builtin_memcpy(&gravityFactor,&bits,4);
    __builtin_memcpy(&buoyancy,&p->field_150,4);
    __m128 lift=_mm_mul_ps(_mm_set1_ps(-mass*gravityFactor),g_16982c0.field_5c0);
    lift=_mm_mul_ps(_mm_set1_ps(depthScale),lift);
    lift=_mm_mul_ps(_mm_set1_ps(p->field_144),lift);
    lift=_mm_mul_ps(_mm_set1_ps(buoyancy),lift);
    __m128 flow=_mm_loadu_ps((const float*)((const U8*)p+0x20));
    __m128 force=_mm_add_ps(_mm_mul_ps(_mm_set1_ps(p->field_144*p->field_174),flow),lift);
    sub_0e24cf0(&force,&g_16982c0.m_ws.m_qTrans.m_rotation,&force);
    return force;
}
static inline bool BuoyDebug() { return ((const U8*)&g_16982c0)[0x604]!=0; }

// @func 0x008f5100
void UseApproximationSimulation(Unk_FloatCtrl* p,const __m128* normal,const __m128* origin,bool overrideDepth)
{
    Unk_Vec4 center(_mm_setzero_ps());
    CalculateBuoyancyCenterAndFractionUnderWater(p,normal,origin,&center,&p->field_144);
    float t=BuoyClamp((p->field_170-p->field_10c)/(p->field_110-p->field_10c));
    float fade=BuoyClamp(p->field_170/-.3f);
    float scale=(1.f-fade)*(t*p->field_118+(1.f-t)*p->field_114);
    if (BuoyDebug()) {
        sub_0c84610(2);
        sub_0c84640("depth = %f\n",p->field_170);
        sub_0c84610(2);
        sub_0c84640("depthForceScale = %f\n",scale);
    }
    __m128 force=BuoyForce(p,overrideDepth ? 1.1f : scale);
    float dt=g_16982c0.field_5a0;
    RECON_ASSERT(dt!=0.f,"g_havok.m_dt != 0.0f",BUOY_FILE,"UseApproximationSimulation",0x2a5);
    __m128 step=_mm_set1_ps(dt);
    if (auto* jointed=sub_08da690(p->m_pBody)) {
        __m128 a=_mm_mul_ps(force,_mm_set1_ps(p->field_178));
        __m128 b=_mm_mul_ps(force,_mm_set1_ps(1.f-p->field_178));
        U32 iBody=GetBodyIndex(jointed,p->m_pBody);
        RECON_ASSERT(iBody<256,"iBody < 256",BUOY_FILE,"UseApproximationSimulation",0x2ba);
        if (BuoyLength(a)>.0001f) {
            Unk_Vec4 impulse(_mm_mul_ps(a,step)),point(p->m_pBody->field_1a0);
            sub_08d5100(jointed,p->m_pBody,&point,&impulse);
        }
        if (BuoyLength(b)>.0001f) {
            Unk_Vec4 impulse(_mm_mul_ps(_mm_mul_ps(b,step),_mm_set1_ps(.5f)));
            sub_08d5100(jointed,p->m_pBody,&center,&impulse);
        }
    } else {
        auto* body=sub_0904fa0(p->m_pBody);
        RECON_ASSERT(body,"pBody",BUOY_FILE,"UseApproximationSimulation",0x2cc);
        __m128 a=_mm_mul_ps(force,_mm_set1_ps(p->field_178));
        __m128 b=_mm_mul_ps(force,_mm_set1_ps((1.f-p->field_178)*p->field_17c));
        Unk_Vec4 direct(_mm_mul_ps(step,a)),atPoint(_mm_mul_ps(_mm_mul_ps(step,b),_mm_set1_ps(.5f)));
        if (BuoyLength(a)>.0001f) {
            if (BuoyDebug()) {
                const float* v=(const float*)&direct.m;
                sub_0c84610(2);
                sub_0c84640("CheapMode: ApplyImpulse = %f %f %f\n",v[0],v[1],v[2]);
            }
            sub_090bda0(body,direct,_mm_setzero_ps());
        }
        if (BuoyLength(b)>.0001f) sub_090c2c0(body,&center,&atPoint);
    }
    if (BuoyDebug()) {
        __m128 zero=_mm_setzero_ps();
        sub_0e24c70(&zero,&g_16982c0.m_ws.m_qTrans.m_rotation,&zero);
    }
}


#include "unk/memory.h"

// The definition's three resolution words are integers in the grid loops [V 0x8f58f1].
static inline I32 BuoyResolution(const float& slot)
{
    I32 value;
    __builtin_memcpy(&value,&slot,4);
    return value;
}
static inline bool BuoyFinite(__m128 v)
{
    __m128 mask=_mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    return (_mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(v,mask),mask))&7)==0;
}
#define BUOY_GRID "CalculateBuoyancyCenterAndFractionUnderWaterExpensive"

// @func 0x008f56c0
void CalculateBuoyancyCenterAndFractionUnderWaterExpensive(Unk_FloatCtrl* p,const __m128*,const __m128*,
                                                           Unk_Vec4* center,float* fraction)
{
    RECON_ASSERT(p->m_useExpensiveSimulation,"m_useExpensiveSimulation",BUOY_FILE,BUOY_GRID,0x33e);
    Locator loc;
    Unk_Vec4 extent;
    sub_08f6580(p,&loc,&extent);
    float* size=(float*)&extent.m;
    if (size[1]<.4f) {
        __m128 delta=_mm_mul_ps(_mm_set1_ps(size[1]-.4f),BuoyRecip(_mm_set1_ps(2)));
        size[1]=.4f;
        delta=_mm_unpackhi_ps(_mm_setzero_ps(),delta);
        loc.m_pos.m=_mm_add_ps(loc.m_pos.m,UnkQ_Rotate(loc.m_rot.m,delta));
    }
    I32 nx=BuoyResolution(p->field_124),ny=BuoyResolution(p->field_128),nz=BuoyResolution(p->field_12c);
    if (!nz) {
        nz=8;
        __builtin_memcpy(&p->field_12c,&nz,4);
    }
    RECON_ASSERT(nx>0 && nx<=8,"lengthResolution > 0 && lengthResolution <= sc_maxLengthResolution",
                 BUOY_FILE,BUOY_GRID,0x363);
    RECON_ASSERT(ny>0 && ny<=8,"heightResolution > 0 && heightResolution <= sc_maxHeightResolution",
                 BUOY_FILE,BUOY_GRID,0x364);
    RECON_ASSERT(nz>0 && nz<=8,"widthResolution > 0 && widthResolution <= sc_maxWidthResolution",
                 BUOY_FILE,BUOY_GRID,0x365);
    I32 count=nx*ny*nz;
    if (!p->field_108_2) {
        float dx=size[0]/nx,dy=size[1]/ny,dz=size[2]/nz;
        for (I32 i=0;i<nx;++i) for (I32 j=0;j<ny;++j) for (I32 k=0;k<nz;++k) {
            float x=(i+.5f)*dx-size[0]*.5f;
            float y=(j+.5f)*dy-size[1]*.5f;
            float z=(k+.5f)*dz-size[2]*.5f;
            float rx=sub_0c6f700()*dx-dx*.5f;
            float ry=sub_0c6f700()*dy-dy*.5f;
            float rz=sub_0c6f700()*dz-dz*.5f;
            __m128 pt=_mm_add_ps(_mm_setr_ps(x,y,z,y),_mm_setr_ps(rx,ry,rz,ry));
            pt=_mm_add_ps(pt,p->field_130);
            auto* address=GetSamplePointAddr(p->m_fractionSamplesLocal,i,j,k,nx,ny,nz);
            RECON_ASSERT(address<=p->m_fractionSamplesLocal+count,"address <= m_fractionSamplesLocal + numTotalSampes",
                         BUOY_FILE,BUOY_GRID,0x382);
            address->m=pt;
        }
        p->field_108_2=1;
    }
    __m128 sum=_mm_setzero_ps();
    I32 submerged=0;
    for (I32 i=0;i<nx;++i) for (I32 j=0;j<ny;++j) for (I32 k=0;k<nz;++k) {
        auto* address=GetSamplePointAddr(p->m_fractionSamplesLocal,i,j,k,nx,ny,nz);
        RECON_ASSERT(address<=p->m_fractionSamplesLocal+count,"address <= m_fractionSamplesLocal + numTotalSampes",
                     BUOY_FILE,BUOY_GRID,0x393);
        RECON_ASSERT(BuoyFinite(address->m),"IsFinite(samplePtLocal)",BUOY_FILE,BUOY_GRID,0x395);
        __m128 world=_mm_add_ps(UnkQ_Rotate(loc.m_rot.m,address->m),loc.m_pos.m);
        RECON_ASSERT(BuoyFinite(world),"IsFinite(samplePtWorld)",BUOY_FILE,BUOY_GRID,0x397);
        if (_mm_cvtss_f32(UnkV_Splat1(world))<=*(const float*)((const U8*)p+0x164)) {
            ++submerged;
            sum=_mm_add_ps(sum,world);
        }
    }
    if (submerged>0) {
        __m128 n=_mm_set1_ps((float)submerged);
        __m128 r=_mm_rcp_ps(n);
        r=_mm_add_ps(r,_mm_mul_ps(r,_mm_sub_ps(_mm_set1_ps(1),_mm_mul_ps(n,r))));
        center->m=_mm_mul_ps(r,sum);
        *fraction=(float)submerged/count;
    } else {
        center->m=_mm_setzero_ps();
        *fraction=0;
    }
}

// @func 0x008f4ec0
void UseExpensiveSimulation(Unk_FloatCtrl* p,const __m128* normal,const __m128* origin)
{
    float dt=g_16982c0.field_5a0;
    RECON_ASSERT(dt!=0.f,"g_havok.m_dt != 0.0f",BUOY_FILE,"UseExpensiveSimulation",0x226);
    Unk_Vec4 center(_mm_setzero_ps());
    float fraction;
    CalculateBuoyancyCenterAndFractionUnderWaterExpensive(p,normal,origin,&center,&fraction);
    float omega=*(const float*)((const U8*)&g_16982c0+0x608);
    float x=dt*omega;
    float decay=1.f/(((x+1.f)+x*(x*.48f))+x*(x*(x*.235f)));
    float error=p->field_144-fraction;
    float step=dt*(p->field_140+omega*error);
    p->field_140=decay*(p->field_140-omega*step);
    p->field_144=fraction+decay*(error+step);
    __m128 force=BuoyForce(p,1.f);
    auto* body=sub_0904fa0(p->m_pBody);
    RECON_ASSERT(body,"pBody",BUOY_FILE,"UseExpensiveSimulation",0x250);
    Unk_Vec4 impulse(_mm_mul_ps(_mm_set1_ps(dt),force));
    __m128 v=_mm_mul_ps(impulse.m,impulse.m);
    float sq=_mm_cvtss_f32(_mm_add_ps(_mm_permute_ps(v,0x4e),_mm_add_ps(v,_mm_permute_ps(v,0x39))));
    if (sq>.0001f) sub_090c2c0(body,&center,&impulse);
}


// The controller caches both a two-point query and the triangle used by the mesh fallback.
struct BuoyRay {
    __m128 start,end;
    U32 filter;
    void* extra[2];
};
struct BuoyHit {
    __m128 normal;
    float fraction;
    int extra;
    U64 pad;
    int keys[8];
    int depth;
};
struct BuoyKeys { U32* data; int count,capacity; };
static inline __m128& BuoyVector(Unk_FloatCtrl* p,int offset)
{
    return *(__m128*)((U8*)p+offset);
}
static inline __m128 BuoyRotate(__m128 q,__m128 v,bool inverse)
{
    __m128 half=_mm_xor_ps(g_1c06690[16],_mm_set1_ps(-0.f));
    __m128 a=_mm_mul_ps(v,_mm_add_ps(half,UnkV_Splat3(_mm_mul_ps(q,q))));
    __m128 b=_mm_mul_ps(q,_mm_dp_ps(q,v,0x7f));
    __m128 x=_mm_mul_ps(_mm_permute_ps(q,0xc9),_mm_permute_ps(v,0xd2));
    __m128 y=_mm_mul_ps(_mm_permute_ps(q,0xd2),_mm_permute_ps(v,0xc9));
    __m128 c=_mm_mul_ps(UnkV_Splat3(q),inverse?_mm_sub_ps(y,x):_mm_sub_ps(x,y));
    __m128 r=_mm_add_ps(c,_mm_add_ps(b,a));
    return _mm_add_ps(r,r);
}
static inline bool BuoyInside(__m128 v,__m128 a,__m128 b)
{
    return (_mm_movemask_ps(_mm_and_ps(_mm_cmple_ps(a,v),_mm_cmple_ps(v,b)))&7)==7;
}
static inline bool BuoyQuery(Unk_FloatCtrl* p,__m128 pos,BuoyHit& hit,__m128& point,__m128& delta)
{
    if (!g_1a999a0[0x34e0] || !g_1a999a0[0x38dc] || !g_1a999a0[0x38dd]) {
        p->field_d0=p->field_f0=_mm_setzero_ps();
        p->field_100=-1;
        p->field_104=0;
        return false;
    }
    void* result;
    bool valid=p->field_100>=0 && sub_0c12d30(g_1a999a0,&p->field_100,&result);
    auto& previous=BuoyVector(p,0xb0);
    auto& current=BuoyVector(p,0xc0);
    auto& last=BuoyVector(p,0xe0);
    if (valid) {
        auto* r=(const float*)result;
        point=_mm_setr_ps(r[0],r[1],r[2],r[2]);
        p->field_d0=_mm_add_ps(_mm_sub_ps(previous,point),p->field_d0);
        hit.normal=_mm_setr_ps(r[4],r[5],r[6],0);
        BuoyVector(p,0x20)=_mm_setr_ps(r[7],0,r[8],0);
        delta=_mm_sub_ps(_mm_sub_ps(_mm_setr_ps(r[9],r[10],r[11],r[11]),last),p->field_f0);
        p->field_f0=_mm_sub_ps(point,current);
        if (!p->field_108_0) delta=_mm_setzero_ps();
        p->field_108_0=1;
    }
    previous=pos;
    __m128 adjusted=_mm_add_ps(pos,p->field_d0);
    const auto* a=(const float*)&adjusted;
    const auto* b=(const float*)&current;
    Unk_Float3 points[]={{a[0],0,a[2]},{b[0],b[1],b[2]}};
    last=current;
    current=_mm_blend_ps(adjusted,_mm_setzero_ps(),2);
    sub_0c129d0(g_1a999a0,2,points,&p->field_100,0x104d);
    return valid;
}
static inline __m128 BuoyRayPoint(const BuoyRay& ray,float t)
{
    return _mm_add_ps(ray.start,_mm_mul_ps(_mm_sub_ps(ray.end,ray.start),_mm_set1_ps(t)));
}
static inline bool BuoyMesh(Unk_FloatCtrl* p,__m128 bottom,BuoyHit& hit,__m128& point)
{
    const __m128 up=_mm_setr_ps(0,20,0,0);
    bool found=false;
    if (p->field_14) {
        BuoyRay ray={_mm_add_ps(bottom,up),bottom,0,{NULL,NULL}};
        if (sub_0f47010((const Unk_HkTriangleShape*)p->m_triangle,&ray,&hit)) {
            point=BuoyRayPoint(ray,hit.fraction);
            found=true;
            if (p->field_14) return true;
        } else p->field_14=0;
    }
    auto& lo=BuoyVector(p,0x30);
    auto& hi=BuoyVector(p,0x40);
    if (p->field_16 && BuoyInside(bottom,lo,hi) && BuoyInside(_mm_add_ps(bottom,up),lo,hi))
        return found;
    lo=_mm_add_ps(bottom,_mm_set1_ps(-.5f));
    hi=_mm_add_ps(bottom,_mm_setr_ps(.5f,20.5f,.5f,.5f));
    p->field_16=1;
    for (U32 i=0;i<g_16982c0.m_numBackgrounds;++i) {
        auto* bg=g_16982c0.m_backgrounds[i];
        if (!bg || bg->m_pLevel->m_state!=8 || !bg->m_waterBody || bg->field_04!=1) continue;
        Unk_HkTransform transform,ws;
        __builtin_memcpy(&transform,(const U8*)bg->m_waterBody+0x170,sizeof(transform));
        ws.m_translation=g_16982c0.m_ws.m_qTrans.m_translation;
        sub_0e20300(ws.m_col,&g_16982c0.m_ws.m_qTrans.m_rotation);
        transform.sub_0e20990(ws,transform);
        __m128 a,b;
        sub_0e24a20(&a,transform.m_col,&lo);
        sub_0e24a20(&b,transform.m_col,&hi);
        __m128 limit=g_1c06690[30];
        Unk_HkAabb box,shapeBounds;
        box.m_min=_mm_min_ps(_mm_min_ps(limit,a),b);
        box.m_max=_mm_max_ps(_mm_max_ps(_mm_xor_ps(limit,_mm_set1_ps(-0.f)),a),b);
        const void* shape=bg->field_38;
        VSlot<void(*)(const void*,const __m128*,float,Unk_HkAabb*)>(shape,0x28)(
            shape,&g_1c06690[26],0,&shapeBounds);
        if (!BuoyInside(shapeBounds.m_min,_mm_set1_ps(-__builtin_inff()),box.m_max) ||
            (_mm_movemask_ps(_mm_cmple_ps(box.m_min,shapeBounds.m_max))&7)!=7) continue;
        BuoyKeys keys={NULL,0,(int)0x80000000u};
        VSlot<void(*)(const void*,const Unk_HkAabb*,BuoyKeys*)>(shape,0x90)(shape,&box,&keys);
        shape=bg->field_38;
        auto container=VSlot<const void*(*)(const void*)>(shape,0x78)(shape);
        int n=keys.count;
        if (n) {
            p->field_16=0;
            __m128 local;
            sub_0e24a20(&local,transform.m_col,&bottom);
            BuoyRay ray={_mm_add_ps(local,up),_mm_add_ps(local,_mm_setr_ps(0,-1,0,0)),0,{NULL,NULL}};
            for (int j=0;j<n;++j) {
                alignas(16) U8 buffer[512];
                auto child=VSlot<const U8*(*)(const void*,U32,void*)>(container,0x30)(container,keys.data[j],buffer);
                if (!VSlot<bool(*)(const void*,const BuoyRay*,BuoyHit*)>(child,0x30)(child,&ray,&hit)) continue;
                RECON_ASSERT(ShapeType(child)==2,"pSubShape->getType() == HK_SHAPE_TRIANGLE",BUOY_FILE,"Update",0x1bb);
                __builtin_memcpy(p->m_triangle+12,child+12,0x54);
                for (int k=0;k<3;++k) {
                    __m128 v=BuoyVector(p,0x70+k*16);
                    sub_0e249e0(&v,&transform,&v);
                    BuoyVector(p,0x70+k*16)=v;
                }
                BuoyVector(p,0x20)=_mm_setzero_ps();
                p->field_14=1;
                point=BuoyRayPoint(ray,hit.fraction);
                sub_0e249e0(&point,&transform,&point);
                sub_0e24970(&hit.normal,&transform,&hit.normal);
                found=true;
            }
        }
        int cap=keys.capacity;
        keys.count=keys.capacity=0;
        if (cap>=0) g_1c06680.m_vptr->vf_28(&g_1c06680,keys.data,cap*4u);
    }
    return found;
}


// @func 0x008f4010
// Update [N 0x8f4a3f]. Prefer the asynchronous surface results and fall back to water meshes.
void sub_08f4010(Unk_FloatCtrl* p)
{
    auto* body=p->m_pBody;
    if (!body || !BodyWorld(body) || (((U8*)body)[0x15c]|1)==5) return;
    auto& ws=g_16982c0.m_ws.m_qTrans;
    __m128 pos=_mm_add_ps(BuoyRotate(ws.m_rotation,body->field_1a0,false),ws.m_translation);
    __m128 rotation=UnkQ_Mul(ws.m_rotation,*(__m128*)((U8*)body+0x1e0));
    bool disabled=false;
    for (U32 i=0;i<g_16bc8d0;++i) {
        const auto& box=g_16bc810[i];
        if (BuoyInside(pos,box.m_min.m,box.m_max.m)) { disabled=true; break; }
    }
    if (disabled || !p->field_184 || ((const U8*)g_1524a70.field_00)[0x2ea8]) {
        p->field_14=p->field_16=0;
        p->field_170=-1.f;
        return;
    }
    I32 first=(I32)p->field_180;
    bool initial=first>0 && *(const I64*)((const U8*)g_1524a70.field_18+0x38)-first < g_16bc808;
    __m128 down=_mm_setr_ps(0,-1,0,0),bottom;
    sub_0e24cf0(&down,&rotation,&down);
    sub_08f4db0(p,&down,&bottom);
    sub_0e249e0(&bottom,(const Unk_HkTransform*)((U8*)p->m_pBody+0x170),&bottom);
    bottom=_mm_add_ps(bottom,_mm_setr_ps(0,-p->field_10,0,0));
    BuoyHit hit;
    hit.fraction=1.f;
    hit.extra=hit.keys[0]=-1;
    hit.depth=0;
    __m128 point=_mm_setzero_ps(),delta=_mm_setzero_ps();
    if (!BuoyQuery(p,pos,hit,point,delta) && !BuoyMesh(p,bottom,hit,point)) {
        p->field_170=-1.f;
        return;
    }
    BuoyVector(p,0x160)=point;
    p->field_170=_mm_cvtss_f32(UnkV_Splat1(_mm_sub_ps(point,bottom)));
    point=BuoyRotate(ws.m_rotation,_mm_sub_ps(point,ws.m_translation),true);
    sub_0e24cf0(&hit.normal,&ws.m_rotation,&hit.normal);
    sub_08e4320();
    delta=_mm_mul_ps(delta,_mm_set1_ps(g_16982c0.field_59c));
    sub_0e24cf0(&delta,&ws.m_rotation,&delta);
    if (p->m_useExpensiveSimulation) UseExpensiveSimulation(p,&hit.normal,&point);
    else UseApproximationSimulation(p,&hit.normal,&point,initial);
    sub_08e43c0();
}
