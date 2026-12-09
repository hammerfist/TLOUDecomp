// nd-game-object-collector.cpp
//
// TU 814, 8 functions, 0x007d8740 .. 0x007da37f.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nd-game-object-collector.cpp
//
// Collects game objects: every live object of the process tree (sub_07d8740), or the
// objects whose animation bounding sphere overlaps a sphere or a cylinder.  The shape
// queries walk the animation manager's slots (anim-mgr.cpp g_172ad80, iterator
// sub_09ffcc0) with FindNdGameObjectsInShapeFunctor as callback; an optional type list
// (type-record is-a test) and an excluded name id filter the results.
//
// Names: FindNdGameObjectsInShapeFunctor and 'pSearchData' (__FUNCTION__ / assert text).
// Everything else is sub_ / Unk_ / INFERRED.
#include "unk/assert.h"
#include "unk/game-object.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nd-game-object-collector.cpp";

// ---------------------------------------------------------------------------
// Types
// ---------------------------------------------------------------------------

// Y-axis cylinder of corelib/math (same declaration as src/unsorted/tu_1487.cpp).
struct Unk_Cylinder {
    Unk_Vec4 center;   // +0x00
    float radius;      // +0x10
    float halfHeight;  // +0x14
};
Unk_Vec4 sub_0c6f090(const Unk_Cylinder& c);                        // bounding sphere
bool     sub_0c6f230(const Unk_Cylinder& c, const Unk_Vec4& sphere); // cylinder / sphere overlap
bool     sub_0c743f0(const Unk_Vec4& a, const Unk_Vec4& b);         // sphere / sphere overlap

// Animation data slot of the animation manager (NdGameObject +0x158 points at one).
struct Unk_AnimBoundInfo
{
    U8       pad_00[0x20];
    Unk_Vec4 m_sphere;          // +0x20 [V] bounding sphere (centre, radius)
};
struct Unk_AnimData
{
    U8                 pad_00[0xa0];
    Unk_ProcessHandle  m_hOwner;   // +0xa0 [V] owning game object
    U8                 pad_b0[0x40];
    Unk_AnimBoundInfo* m_pBound;   // +0xf0 [V]
};

// Search state passed to the functor (0x58 bytes on the callers' stacks).  [V]
struct Unk_GoSearchData
{
    Unk_Vec4       m_sphere;       // +0x00 [V] query sphere (bounding sphere of m_cylinder)
    Unk_Cylinder   m_cylinder;     // +0x10 [V] exact shape when m_useCylinder
    NdGameObject** m_ppOut;        // +0x30 [V]
    I32            m_count;        // +0x38 [V]
    I32            m_max;          // +0x3c [V]
    const U32*     m_pTypes;       // +0x40 [V] type ids (0 ends the list early: accept)
    U32            m_numTypes;     // +0x48 [V]
    StringId32     m_excludeName;  // +0x4c [V] objects with this name (Process+0x30) are skipped
    bool           m_useCylinder;  // +0x50 [V]
};

// Animation manager slot bitmaps (g_172ad80): 4096-bit arrays at +0x000, +0x200, +0x800.
struct Unk_AnimMgrBits
{
    U64 m_bits0[64];     // +0x000 [V]
    U64 m_bits1[64];     // +0x200 [V]
    U8  pad_400[0x400];
    U64 m_bits2[64];     // +0x800 [V]
};
extern U8 g_172ad80[];   // anim-data pool (anim-mgr.cpp)

// Bit array of anim slots handed to the iterator.  INFERRED: a corelib bit array whose
// constructor clears it; the queries select (bits1 & ~bits0) & ~bits2.
struct Unk_AnimSlotMask
{
    U64 m_words[64];
    Unk_AnimSlotMask()
    {
        for (int i = 0; i < 64; i++)
            m_words[i] = 0;
    }
    void SetQuerySlots(const Unk_AnimMgrBits* pBits)
    {
        for (int i = 0; i < 64; i++)
            m_words[i] = ~pBits->m_bits0[i] & pBits->m_bits1[i];
        for (int i = 0; i < 64; i++)
            m_words[i] = ~pBits->m_bits2[i] & m_words[i];
    }
};

bool sub_0bebb00(const void* pRecord, U32 typeId);   // type-record is-a test (TU 1385)

typedef void (*Unk_AnimDataFn)(Unk_AnimData* pAnim, void* pData);
// anim-mgr.cpp: call fn for every slot set in the mask.
void sub_09ffcc0(void* pAnimMgr, const Unk_AnimSlotMask* pMask, Unk_AnimDataFn fn, void* pData);
Unk_ProcessHandleRec* sub_0a7e140(Unk_ProcessHandleRec* rec, Unk_ProcessHandleRec* root);   // tree walk

void FindNdGameObjectsInShapeFunctor(Unk_AnimData* pAnim, void* pData);

static inline I32 Unk_RunShapeQuery(Unk_GoSearchData* pData)
{
    Unk_AnimSlotMask mask;
    mask.SetQuerySlots((const Unk_AnimMgrBits*)g_172ad80);
    sub_09ffcc0(g_172ad80, &mask, FindNdGameObjectsInShapeFunctor, pData);
    return pData->m_count;
}

// ---------------------------------------------------------------------------
// Functions
// ---------------------------------------------------------------------------

// Every game object of the process tree that is not dying (flags & 6), up to max.  [V]
// UNRESOLVED: the object comes from the walked record's first qword (record +0x00).
// @func 0x007d8740
I32 sub_07d8740(NdGameObject** ppOut, I32 max)
{
    I64 count = 0;
    if (max > 0)
    {
        Unk_ProcessHandleRec* pRoot = g_1769bb0.field_a0->m_pHandle;
        Unk_ProcessHandleRec* pRec = pRoot;
        while ((pRec = sub_0a7e140(pRec, pRoot)) != NULL)
        {
            NdGameObject* pObj = sub_07dbfd0((Process*)pRec->field_00);
            if (pObj && !(pObj->m_flags & 6))
            {
                ppOut[count++] = pObj;
                if (count >= max)
                    break;
            }
        }
    }
    return (I32)count;
}

// Objects of one type overlapping a sphere.  [V]
// @func 0x007d87d0
I32 sub_07d87d0(const Unk_Vec4* pSphere, U32 type, StringId32 excludeName, NdGameObject** ppOut, I32 max)
{
    Unk_GoSearchData data;
    data.m_sphere = *pSphere;
    data.m_cylinder.center = Unk_Vec4();
    data.m_cylinder.radius = 0.0f;
    data.m_cylinder.halfHeight = 0.0f;
    data.m_useCylinder = false;
    data.m_ppOut = ppOut;
    data.m_count = 0;
    data.m_max = max;
    data.m_pTypes = &type;
    data.m_numTypes = 1;
    data.m_excludeName = excludeName;
    return Unk_RunShapeQuery(&data);
}

// @func 0x007d8c10
void FindNdGameObjectsInShapeFunctor(Unk_AnimData* pAnim, void* pVoid)
{
    Unk_GoSearchData* pSearchData = (Unk_GoSearchData*)pVoid;
    RECON_ASSERT(pSearchData != NULL, "pSearchData != NULL", s_file,
                 "FindNdGameObjectsInShapeFunctor", 0x3e);

    if (pSearchData->m_count >= pSearchData->m_max)
        return;

    NdGameObject* pObj =
        sub_07dbfd0(Unk_ProcessFromHandle(pAnim->m_hOwner.m_pRec, pAnim->m_hOwner.m_id));

    bool hit;
    if (pSearchData->m_useCylinder)
    {
        Unk_Vec4 sphere = pAnim->m_pBound->m_sphere;
        hit = sub_0c743f0(pSearchData->m_sphere, sphere)
            ? sub_0c6f230(pSearchData->m_cylinder, sphere)
            : false;
    }
    else
    {
        hit = sub_0c743f0(pSearchData->m_sphere, pAnim->m_pBound->m_sphere);
    }
    if (!pObj || !hit)
        return;

    if (pSearchData->m_excludeName != 0 && pObj->field_30 == pSearchData->m_excludeName)
        return;

    if (pSearchData->m_pTypes)
    {
        for (U32 i = 0;;)
        {
            if (i >= pSearchData->m_numTypes)
                return;
            U32 type = pSearchData->m_pTypes[i];
            if (type == 0)
                break;
            bool isA = sub_0bebb00(pObj->field_38, type);
            i++;
            if (isA)
                break;
        }
    }
    pSearchData->m_ppOut[pSearchData->m_count++] = pObj;
}

// Objects of any listed type overlapping a sphere.  [V]
// @func 0x007d8dc0
I32 sub_07d8dc0(const Unk_Vec4* pSphere, const U32* pTypes, U32 numTypes, NdGameObject** ppOut, I32 max)
{
    Unk_GoSearchData data;
    data.m_sphere = *pSphere;
    data.m_cylinder.center = Unk_Vec4();
    data.m_cylinder.radius = 0.0f;
    data.m_cylinder.halfHeight = 0.0f;
    data.m_useCylinder = false;
    data.m_ppOut = ppOut;
    data.m_count = 0;
    data.m_max = max;
    data.m_pTypes = pTypes;
    data.m_numTypes = numTypes;
    data.m_excludeName = 0;
    return Unk_RunShapeQuery(&data);
}

// All objects overlapping a sphere (type list {0}).  [V]
// @func 0x007d9200
I32 sub_07d9200(const Unk_Vec4* pSphere, NdGameObject** ppOut, I32 max)
{
    U32 anyType = 0;
    Unk_GoSearchData data;
    data.m_sphere = *pSphere;
    data.m_cylinder.center = Unk_Vec4();
    data.m_cylinder.radius = 0.0f;
    data.m_cylinder.halfHeight = 0.0f;
    data.m_useCylinder = false;
    data.m_ppOut = ppOut;
    data.m_count = 0;
    data.m_max = max;
    data.m_pTypes = &anyType;
    data.m_numTypes = 1;
    data.m_excludeName = 0;
    return Unk_RunShapeQuery(&data);
}

// Objects of one type overlapping a cylinder.  [V]
// @func 0x007d9640
I32 sub_07d9640(const Unk_Cylinder* pCyl, U32 type, StringId32 excludeName, NdGameObject** ppOut, I32 max)
{
    Unk_GoSearchData data;
    data.m_sphere = sub_0c6f090(*pCyl);
    data.m_cylinder = *pCyl;
    data.m_useCylinder = true;
    data.m_ppOut = ppOut;
    data.m_count = 0;
    data.m_max = max;
    data.m_pTypes = &type;
    data.m_numTypes = 1;
    data.m_excludeName = excludeName;
    return Unk_RunShapeQuery(&data);
}

// Objects of any listed type overlapping a cylinder.  [V]
// @func 0x007d9ab0
I32 sub_07d9ab0(const Unk_Cylinder* pCyl, const U32* pTypes, U32 numTypes, NdGameObject** ppOut, I32 max)
{
    Unk_GoSearchData data;
    data.m_sphere = sub_0c6f090(*pCyl);
    data.m_cylinder = *pCyl;
    data.m_useCylinder = true;
    data.m_ppOut = ppOut;
    data.m_count = 0;
    data.m_max = max;
    data.m_pTypes = pTypes;
    data.m_numTypes = numTypes;
    data.m_excludeName = 0;
    return Unk_RunShapeQuery(&data);
}

// All objects overlapping a cylinder (type list {0}).  [V]
// @func 0x007d9f20
I32 sub_07d9f20(const Unk_Cylinder* pCyl, NdGameObject** ppOut, I32 max)
{
    U32 anyType = 0;
    Unk_GoSearchData data;
    data.m_sphere = sub_0c6f090(*pCyl);
    data.m_cylinder = *pCyl;
    data.m_useCylinder = true;
    data.m_ppOut = ppOut;
    data.m_count = 0;
    data.m_max = max;
    data.m_pTypes = &anyType;
    data.m_numTypes = 1;
    data.m_excludeName = 0;
    return Unk_RunShapeQuery(&data);
}
