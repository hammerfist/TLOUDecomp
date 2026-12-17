// shared/src/gamelib/ndphys/havok-data.cpp (TU 931, 0x8f6840..0x8f9b65, 39 functions).
// Reconstruction by o55-gphys-7.  Path from the assert file string (0x1141184).
//
// Logs the Havok data of levels and actors into the physics world and out of it: level background
// collision (g_havok.m_backgrounds, at most 64), body / breakable body / constraint protos of an
// actor's collision resource, the shapes inside them (per-key PAT palette remapped to material
// indices) and the breakable-body destruction settings.  The proto packfiles are checked and loaded
// in place by the library (sub_0ff9b70 / sub_0ffa010); an invalid one is reported through the
// function pointer g_15208e8.
//
// Names with image evidence: the functions whose name is passed as the assert function name
// (HavokLoginLevel, HavokLoginProtoBody, HavokLoginProtoConstraint, HavokLogoutProtoBody,
// CheckObjectRegistry, HavokLoginShape, HavokLoginBreakableShapeHierarchy).
//
// The library class Unk_14e7ba0 has its inline destructors emitted at the end of this TU
// (0x8f9aa0 / 0x8f9af0, added by opus-fin-1).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/level.h"        // Level, sub_0bedd70 (ndlib-util.h)
#include "unk/script.h"       // StringToStringId, sub_0be8610, LookupPointerOrDefault
#include "unk/anim-layer.h"   // Unk_AnimSkelInfo, sub_09d13b0, g_17164d0, g_171fad0
#include "unk/ndphys.h"

#define HAVOK_DATA_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/havok-data.cpp"

// .data slot holding sub_08f6840 (called through it with the item name).  [V 0x8f710f, 0x8f7ab1]
void (*g_15208e8)(const char* name) = sub_08f6840;

// Material index of a PAT entry.  Expanded inline in HavokLoginLevelInternal and HavokLoginShape
// (same test sequence, different fall-back value).  [V 0x8f8533..0x8f8570]
static inline uint32_t Unk_PatMaterial(uint64_t pat, uint32_t fallback)
{
    if (pat & 0x8000000)
        return 0x13;
    uint32_t a = (pat & 0x400) ? 0xd : 2;
    uint32_t b = (pat & 0x800000000ull) == 0 ? fallback : 0x15;
    return (pat & 0x4400) ? a : b;
}

// Rigid body fields outside Unk_HkRigidBody's declared members (library layout).  [V 0x8f8740]
static inline uint8_t& Unk_BodyByte4a(Unk_HkRigidBody* p)    { return *((uint8_t*)p + 0x4a); }
static inline void*    Unk_BodyMotion(Unk_HkRigidBody* p)    { return (uint8_t*)p + 0x150; }
static inline uint8_t  Unk_BodyMotionType(Unk_HkRigidBody* p) { return *((uint8_t*)p + 0x15c); }
static inline uint16_t& Unk_BodyField280(Unk_HkRigidBody* p) { return *(uint16_t*)((uint8_t*)p + 0x280); }

// Filter info repacking applied to every loaded body: system bits 4..9 move to 6..11 and bits
// 10..15 to 13..18; the layer (bits 0..3) stays.  [V 0x8f87ba, 0x8f911f]
static inline uint32_t Unk_RepackFilterInfo(uint32_t fi)
{
    return (fi & 0xf) + (fi & 0x3f0) * 4 + (fi & 0xfc00) * 8;
}

// @func 0x008f6840
void sub_08f6840(const char* name)
{
    sub_0bedd70("!!! Out of date Havok data on actor '%s'. Run 'ba %s forcecollbo'. This will probably crash!\n",
                name, name);
}

// @func 0x008f6860
// Calls sub_0f68980 on every entity of the world's islands: field_30, then field_50, then field_40.
void sub_08f6860(Unk_HkWorldView* pWorld)
{
    Unk_HkSimIsland* pFixed = pWorld->field_30;
    for (int32_t i = 0; i < pFixed->field_68; i++)
        sub_0f68980(pFixed->field_60[i]);

    for (int32_t i = 0; i < pWorld->field_58; i++) {
        Unk_HkSimIsland* pIsland = pWorld->field_50[i];
        for (int32_t j = 0; j < pIsland->field_68; j++)
            sub_0f68980(pIsland->field_60[j]);
    }

    for (int32_t i = 0; i < pWorld->field_48; i++) {
        Unk_HkSimIsland* pIsland = pWorld->field_40[i];
        for (int32_t j = 0; j < pIsland->field_68; j++)
            sub_0f68980(pIsland->field_60[j]);
    }
}

// @func 0x008f6ec0
void HavokLoginLevel(Level* pLevel, Unk_HavokBackgroundData* pData)
{
    if (pData == NULL)
        return;

    if (pData->m_version <= 4) {
        sub_0bedd70("Out of date havok data on level %s. Please run 'bl force %s'\n", pLevel->m_name,
                    pLevel->m_name);
        return;
    }

    RECON_ASSERT(g_16982c0.m_numBackgrounds < 64, "g_havok.m_numBackgrounds < Havok::MAX_BACKGROUNDS",
                 HAVOK_DATA_FILE, "HavokLoginLevel", 0x154);
    g_16982c0.m_backgrounds[g_16982c0.m_numBackgrounds++] = pData;
    pData->m_pLevel = pLevel;

    if (sub_08e4250())
        HavokLoginLevelInternal(pLevel, pData);
    else
        pData->m_pBody = NULL;
}

// @func 0x008f7580
// Removes pData from g_havok.m_backgrounds (the last entry takes its place), then logs it out
// of the world when there is one.
void sub_08f7580(Level* pLevel, Unk_HavokBackgroundData* pData)
{
    if (pData == NULL)
        return;

    for (uint32_t i = 0; i < g_16982c0.m_numBackgrounds; i++) {
        if (g_16982c0.m_backgrounds[i] == pData) {
            g_16982c0.m_backgrounds[i] = g_16982c0.m_backgrounds[--g_16982c0.m_numBackgrounds];
            break;
        }
    }

    if (sub_08e4250())
        sub_08f7600(pLevel, pData);
}

// @func 0x008f7820
// Logs in every proto of the collection; false as soon as one fails.  The destruction settings
// of the breakable bodies are attached only when the skeleton id resolves.
bool sub_08f7820(Unk_HavokProtoCollection* pColl, uint32_t skelId, const char* name)
{
    for (uint32_t i = 0; i < pColl->m_numPieces; i++) {
        Unk_HavokProtoBody* pProto = pColl->field_28[i]->field_30;
        if (pProto != NULL && !HavokLoginProtoBody(pProto, name))
            return false;
    }

    Unk_AnimSkelInfo* pSkel = NULL;
    if (skelId != 0)
        pSkel = sub_09d13b0(skelId);

    for (uint32_t i = 0; i < pColl->m_numBreakableBodies; i++) {
        Unk_HavokProtoBreakable* pProto = pColl->field_38[i];
        if (pProto != NULL) {
            if (!HavokLoginProtoBreakableBody(pProto, name))
                return false;
            if (pSkel != NULL)
                sub_08f7d70(pProto, name, pSkel);
        }
    }

    for (uint32_t i = 0; i < pColl->field_44; i++) {
        Unk_HavokProtoConstraint* pProto = pColl->field_48[i];
        if (pProto != NULL && !HavokLoginProtoConstraint(pProto, name, pColl))
            return false;
    }
    return true;
}

// @func 0x008f7970
bool HavokLoginProtoBody(Unk_HavokProtoBody* pProto, const char* name)
{
    bool ok = true;
    bool hasWorld = sub_08e4250();
    if (pProto == NULL || !hasWorld)
        return ok;

    sub_0917680(1);
    ok = true;
    if (pProto->m_pRoot == NULL) {
        RECON_ASSERT(pProto->m_version >= 2, "pProto->m_version >= 2", HAVOK_DATA_FILE, "HavokLoginProtoBody",
                     0x36e);
        RECON_ASSERT(pProto->m_size < 512 * 1024, "pProto->m_size < 512 * 1024", HAVOK_DATA_FILE,
                     "HavokLoginProtoBody", 0x36f);
        RECON_ASSERT(((uintptr_t)pProto & 0xFu) == 0u, "((uintptr_t)pProto & 0xFu) == 0u", HAVOK_DATA_FILE,
                     "HavokLoginProtoBody", 0x370);
        RECON_ASSERT(((uintptr_t)pProto->m_data & 0xFu) == 0u, "((uintptr_t)pProto->m_data & 0xFu) == 0u",
                     HAVOK_DATA_FILE, "HavokLoginProtoBody", 0x371);

        pProto->field_10 = NULL;
        if (sub_0ff9b70(pProto->m_data, 0) != 0) {
            g_15208e8(name);
            ok = false;
        } else {
            pProto->m_pRoot = (Unk_HkRigidBody*)sub_0ffa010(pProto->m_data, pProto->m_size, 0, 0);
            if (pProto->m_pRoot != NULL)
                sub_08f8740(pProto, name);
        }
    }
    sub_0917690();
    return ok;
}

// @func 0x008f7d70
// Attaches the destruction settings looked up by "<name>-destruction" and "<name>-destruction-fx".
void sub_08f7d70(Unk_HavokProtoBreakable* pProto, const char* name, Unk_AnimSkelInfo* pSkel)
{
    if (!sub_08e4250())
        return;

    void* pDestruction   = sub_08f8860(StringToStringId(name, true));
    void* pDestructionFx = sub_08f8880(StringToStringId(name, true));

    Unk_HavokBreakableRoot* pRoot = pProto->m_pRoot;
    Unk_HavokBreakableShape* pBShape = pRoot->field_18;
    int32_t v = -1;
    if (pBShape->field_68 == 0)
        v = Unk_BodyMotionType(pRoot->field_30) == 5 ? 1 : -1;

    Unk_HavokDestructionParams params;
    params.field_00 = pDestruction;
    params.field_08 = 0;
    params.field_10 = 0;
    params.field_14 = -1.0f;
    params.field_18 = -1;
    params.field_1c = v;
    params.field_20 = -1.0f;
    params.field_24 = -1.0f;
    params.field_28 = -1.0f;
    params.field_2c = 1;
    params.field_30 = 0;
    params.field_34 = 0;
    params.field_38 = -1;
    params.field_3c = 5;
    params.field_40 = 0;
    params.field_44 = 0;
    params.field_48 = pDestructionFx;
    params.field_50 = 0;
    params.field_58 = 0;
    params.field_60 = 0;
    sub_08f8aa0(pBShape, pProto, name, pSkel, &pProto->field_3c, params);
}

// @func 0x008f7ef0
bool HavokLoginProtoConstraint(Unk_HavokProtoConstraint* pProto, const char* name,
                               Unk_HavokProtoCollection* pColl)
{
    bool ok = true;
    if (sub_08e4250() && pProto != NULL && pProto->m_pRoot == NULL) {
        RECON_ASSERT(pProto->m_size < 512 * 1024, "pProto->m_size < 512 * 1024", HAVOK_DATA_FILE,
                     "HavokLoginProtoConstraint", 0x578);
        RECON_ASSERT(((uintptr_t)pProto & 0xFu) == 0u, "((uintptr_t)pProto & 0xFu) == 0u", HAVOK_DATA_FILE,
                     "HavokLoginProtoConstraint", 0x579);
        RECON_ASSERT(((uintptr_t)pProto->m_data & 0xFu) == 0u, "((uintptr_t)pProto->m_data & 0xFu) == 0u",
                     HAVOK_DATA_FILE, "HavokLoginProtoConstraint", 0x57a);

        if (sub_0ff9b70(pProto->m_data, 0) != 0) {
            g_15208e8(name);
            ok = false;
        } else {
            pProto->m_pRoot = sub_0ffa010(pProto->m_data, pProto->m_size, 0, 0);
            // UNRESOLVED: the original does not set rsi for this call (the callee never reads its
            // second argument); passing name is INFERRED.
            sub_08f9290(pProto, name, pColl);
        }
    }
    return ok;
}

// @func 0x008f8030
void sub_08f8030(Unk_HavokProtoCollection* pColl)
{
    for (uint32_t i = 0; i < pColl->m_numPieces; i++) {
        Unk_HavokProtoBody* pProto = pColl->field_28[i]->field_30;
        if (pProto != NULL)
            HavokLogoutProtoBody(pProto);
    }
    for (uint32_t i = 0; i < pColl->m_numBreakableBodies; i++) {
        Unk_HavokProtoBreakable* pProto = pColl->field_38[i];
        if (pProto != NULL)
            sub_08f8180(pProto);
    }
}

// @func 0x008f80b0
void HavokLogoutProtoBody(Unk_HavokProtoBody* pProto)
{
    sub_06e73d0(g_161f5d8, pProto->field_18);
    if (!sub_08e4250())
        return;

    Unk_HkRigidBody* pRoot = pProto->m_pRoot;
    if (pRoot == NULL)
        return;

    Unk_HkShape* pShape = (Unk_HkShape*)pRoot->m_collidable.m_shape;
    if (pShape->m_type == 0x16 && pShape->pad_18[0] == 4) {   // byte +0x18 [V 0x8f80f5]
        Unk_HkReferencedObject* pRef = (Unk_HkReferencedObject*)pShape;
        RECON_ASSERT((int16_t)pRef->m_refCount > 0, "pShape->getReferenceCount() > 0", HAVOK_DATA_FILE,
                     "HavokLogoutProtoBody", 0x39d);
        pRef->sub_0e26d90();
        pRoot->m_collidable.m_shape = NULL;
    }
    // The shape is passed even when its reference was just dropped (as compiled).
    sub_08e30d0(pShape);

    if (pProto->field_10 != NULL) {
        pProto->field_10->sub_0e26d90();
        pProto->m_pRoot  = NULL;
        pProto->field_10 = NULL;
    }
}

// @func 0x008f83c0
// Empty, unreferenced.  Parameters UNRESOLVED.
void sub_08f83c0()
{
}

// @func 0x008f83d0
void CheckObjectRegistry(const Unk_HkVariantArray* pObjects)
{
    for (int32_t i = 0; i < pObjects->m_size; i++) {
        const char* className = sub_0e27610(pObjects->m_data[i].m_class);
        RECON_ASSERTF(g_1c1f6d0->vf_28()->vf_28(className) != NULL,
                      "hkBuiltinTypeRegistry::getInstance().getClassNameRegistry()->getClassByName(className)",
                      HAVOK_DATA_FILE, "CheckObjectRegistry", 0x2d8,
                      "Havok Class %s is not in the registry, please add it", className);
    }
}

// Shape slots used by HavokLoginShape for a container shape (type 8).  [V 0x8f84ec, 0x8f851d, 0x8f8588]
typedef uint32_t (*Unk_ShapeFirstKeyFn)(Unk_HkShape* pShape);
typedef Unk_HkShape* (*Unk_ShapeChildFn)(Unk_HkShape* pShape, uint32_t key, void* pBuffer);
typedef uint32_t (*Unk_ShapeNextKeyFn)(Unk_HkShape* pShape, uint32_t key);
static inline void** Unk_ShapeVtbl(Unk_HkShape* pShape) { return *(void***)pShape; }

// Mesh shape (type 0x11) per-key PAT index table.  [V 0x8f86ac..0x8f8715]
static inline uint32_t*& Unk_MeshKeyTable(Unk_HkShape* p) { return *(uint32_t**)((uint8_t*)p + 0x30); }
static inline uint32_t   Unk_MeshKeyCount(Unk_HkShape* p) { return *(uint32_t*)((uint8_t*)p + 0x38); }

// @func 0x008f84b0
void HavokLoginShape(Unk_HkShape* pShape, const char* name, Unk_HavokProtoBody* pProtoBody)
{
    switch (pShape->m_type) {
    case 8: {
        uint8_t buffer[0x200] __attribute__((aligned(16)));
        for (uint32_t key = ((Unk_ShapeFirstKeyFn)Unk_ShapeVtbl(pShape)[0xc0 / 8])(pShape); key != 0xffffffffu;
             key = ((Unk_ShapeNextKeyFn)Unk_ShapeVtbl(pShape)[0xc8 / 8])(pShape, key)) {
            Unk_HkShape* pChild = ((Unk_ShapeChildFn)Unk_ShapeVtbl(pShape)[0xa8 / 8])(pShape, key, buffer);
            HavokLoginShape(pChild, name, NULL);
            sub_0f3d790(pShape, key, Unk_PatMaterial(pChild->m_userData, 0));
        }
        break;
    }
    case 0x11: {
        if (pShape->field_2e == 0)
            return;

        RECON_ASSERTF(pProtoBody != NULL, "pProtoBody", HAVOK_DATA_FILE, "HavokLoginShape", 0x2f9,
                      "Do you have mesh shape inside breakable hierarchy or inside a compound shape?");
        RECON_ASSERTF(pProtoBody->m_version >= 4, "pProtoBody->m_version >= 4", HAVOK_DATA_FILE,
                      "HavokLoginShape", 0x2fa, "Old collision data in actor %s. Please do ba force %s", name,
                      name);
        RECON_ASSERT(pProtoBody->m_pPatPalette != NULL, "pProtoBody->m_pPatPalette", HAVOK_DATA_FILE,
                     "HavokLoginShape", 0x2fc);

        const uint64_t* pPalette = pProtoBody->m_pPatPalette;
        uint32_t* pKeys = Unk_MeshKeyTable(pShape);
        for (uint32_t n = Unk_MeshKeyCount(pShape); n != 0; n--, pKeys++)
            *pKeys = Unk_PatMaterial(pPalette[*pKeys], 0);
        pShape->m_pKeyUserData = pPalette;
        break;
    }
    }
}

// @func 0x008f8730
// Empty, unreferenced.  Parameters UNRESOLVED.
void sub_08f8730()
{
}

typedef void (*Unk_MotionFn_e8)(void* pMotion, int32_t a);

// @func 0x008f8740
// Shapes, filter info and flags of a body proto after its packfile was loaded.
void sub_08f8740(Unk_HavokProtoBody* pProto, const char* name)
{
    Unk_HkRigidBody* pBody = pProto->m_pRoot;
    Unk_HkShape* pShape = (Unk_HkShape*)pBody->m_collidable.m_shape;
    if (pShape != NULL) {
        HavokLoginShape(pShape, name, pProto);
        sub_0929bc0(pBody);
        uint64_t type = pShape->m_type;
        if (type != 8) {
            const uint8_t* pTable = ((Unk_HkWorldView*)g_16982c0.m_pWorld)->field_c8;
            if (!(((const uint32_t*)(pTable + 0x220))[type] & 0x800000) && Unk_BodyMotionType(pBody) == 4) {
                void* pMotion = Unk_BodyMotion(pBody);
                (*(Unk_MotionFn_e8*)(*(uint8_t**)pMotion + 0xe8))(pMotion, 0);
            }
        }
    }

    uint32_t fi = pBody->m_collidable.m_filterInfo;
    uint8_t motionType = Unk_BodyMotionType(pBody);
    uint32_t layer = fi & 0xf;
    pBody->m_collidable.m_filterInfo = Unk_RepackFilterInfo(fi);

    uint32_t l8 = layer | 8;
    pProto->field_20 = (pProto->field_20 & 0xfd) | ((l8 == 0xf) ? 2 : 0);
    if (pShape != NULL && l8 == 0xf)
        *((uint8_t*)pShape + 0x13) |= 4;   // m_userData bit 26

    if (l8 == 0xe) {
        if ((motionType & 0xfe) == 4)
            Unk_BodyField280(pBody) = 7;
        else
            Unk_BodyByte4a(pBody) = 7;
    }

    if (layer == 9 || (layer | 1) == 7)
        pProto->field_20 = (pProto->field_20 & 0xc3) | 0x24;
}

// @func 0x008f8860
void* sub_08f8860(uint32_t nameId)
{
    return LookupPointerOrDefault(sub_0be8610(nameId, "-destruction", true), NULL);
}

// @func 0x008f8880
void* sub_08f8880(uint32_t nameId)
{
    return LookupPointerOrDefault(sub_0be8610(nameId, "-destruction-fx", true), NULL);
}

// @func 0x008f89c0
// flag is only passed down the recursion.
void HavokLoginBreakableShapeHierarchy(Unk_HavokBreakableShape* pBShape, Unk_HavokProtoBreakable* pProto,
                                       const char* name, bool flag)
{
    RECON_ASSERT(pBShape->field_68 != 0 || pBShape->field_70 != NULL,
                 "!pBShape->isLeaf() || pBShape->getGraphicsShape()", HAVOK_DATA_FILE,
                 "HavokLoginBreakableShapeHierarchy", 0x3d2);

    HavokLoginShape(pBShape->field_10, name, NULL);

    if (pBShape->field_88 != 0)
        pBShape->field_88 = (uintptr_t)&pProto->field_18[pBShape->field_88];

    for (uint32_t i = 0; i < pBShape->field_68; i++)
        HavokLoginBreakableShapeHierarchy(pBShape->field_60[(int32_t)i].field_20, pProto, name, flag);
}

// @func 0x008f90f0
// Unreferenced; the same steps as the tail of HavokLoginProtoBreakableBody.
void sub_08f90f0(Unk_HavokProtoBreakable* pProto, const char* name, bool flag)
{
    Unk_HavokBreakableRoot* pRoot = pProto->m_pRoot;
    Unk_HkRigidBody* pBody = pRoot->field_30;
    HavokLoginBreakableShapeHierarchy(pRoot->field_18, pProto, name, flag);
    sub_0929bc0(pBody);
    uint32_t fi = pBody->m_collidable.m_filterInfo;
    pBody->m_collidable.m_filterInfo = Unk_RepackFilterInfo(fi);
    pProto->field_20 = (pProto->field_20 & 0xf0) | (fi & 9);
}

// @func 0x008f9160
// Empty, unreferenced.  Parameters UNRESOLVED.
void sub_08f9160()
{
}

// @func 0x008f9170
void sub_08f9170(Unk_HavokProtoCollection* pColl, Unk_AnimSkelInfo* pSkel, const char* name)
{
    for (uint32_t i = 0; i < pColl->m_numBreakableBodies; i++) {
        Unk_HavokProtoBreakable* pProto = pColl->field_38[i];
        if (pProto != NULL)
            sub_08f7d70(pProto, name, pSkel);
    }
}

// Mesh resource skeleton id (+0x28) and skeleton info id (+0x50).  [V 0x8f920c, 0x8f920f] [I roles]
static inline uint32_t Unk_MeshSkelId(const Unk_MeshRes* p) { return *(const uint32_t*)((const uint8_t*)p + 0x28); }
static inline uint32_t Unk_SkelId(const Unk_AnimSkelInfo* p) { return *(const uint32_t*)((const uint8_t*)p + 0x50); }

// @func 0x008f91c0
// Attaches the destruction settings of every mesh-table entry whose mesh uses this skeleton.
void sub_08f91c0(Unk_AnimSkelInfo* pSkel)
{
    for (uint32_t i = 0; i < (uint32_t)g_171fad0; i++) {
        Unk_MeshTableEntry* pEntry = &g_17164d0[i];
        Unk_HavokProtoCollection* pColl = (Unk_HavokProtoCollection*)pEntry->m_pCollision;
        if (pColl == NULL || pEntry->m_pMesh == NULL || Unk_MeshSkelId(pEntry->m_pMesh) != Unk_SkelId(pSkel))
            continue;
        for (uint32_t j = 0; j < pColl->m_numBreakableBodies; j++) {
            Unk_HavokProtoBreakable* pProto = pColl->field_38[j];
            if (pProto != NULL)
                sub_08f7d70(pProto, pEntry->m_pPackageName, pSkel);
        }
    }
}

// @func 0x008f9a40
// False when the level's background body has motion-type bit 2 set; true otherwise (also when
// the level has no background).
bool sub_08f9a40(const Level* pLevel)
{
    bool result = true;
    for (uint64_t i = 0; i < g_16982c0.m_numBackgrounds; i++) {
        Unk_HavokBackgroundData* pData = g_16982c0.m_backgrounds[i];
        if (pData->m_pLevel == pLevel && pData->m_pBody != NULL) {
            result = (sub_0909540(pData->m_pBody) & 4) == 0;
            break;
        }
    }
    return result;
}


static inline void AssignConstraintEntity(void* constraint,int bodyIndex,Unk_HavokProtoCollection* pColl)
{
    Unk_HkRigidBody* body;
    if ((uint32_t)bodyIndex < pColl->m_numPieces)
        body = pColl->field_28[bodyIndex]->field_30->m_pRoot;
    else {
        RECON_ASSERT(bodyIndex - pColl->m_numPieces < pColl->m_numBreakableBodies,
                     "bodyIndex - pColl->m_numPieces < pColl->m_numBreakableBodies",
                     HAVOK_DATA_FILE,"AssignConstraintEntity",0x5a2);
        body = pColl->field_38[bodyIndex-pColl->m_numPieces]->m_pRoot->field_30;
    }
    sub_0f5eff0(constraint,0,body);
}

// @func 0x008f9290
void sub_08f9290(Unk_HavokProtoConstraint* p,const char*,Unk_HavokProtoCollection* coll)
{
    auto* indices = (int16_t*)p->pad_10;
    AssignConstraintEntity(p->m_pRoot,indices[0],coll);
    if (indices[1]>=0) AssignConstraintEntity(p->m_pRoot,indices[1],coll);
}

// @func 0x008f93c0
void sub_08f93c0(void* constraint,int,int index,Unk_HavokProtoCollection* coll)
{
    AssignConstraintEntity(constraint,index,coll);
}

struct Unk_931Skel {
    uint8_t pad[0x18];
    const int16_t* parents;
    uint8_t pad20[0x10];
    int32_t count;
};
struct Unk_931Instance {
    uint8_t pad[0x10];
    Unk_HkRigidBody** bodies;
    uint32_t count;
    uint8_t pad1c[0x14];
    int32_t* indices;
    uint8_t pad38[8];
    Unk_931Skel* skel;
};
struct Unk_931Ragdoll {
    uint32_t size, version;
    void* root;
    Unk_HkReferencedObject* ref;
    uint8_t pad18[8];
    int16_t* children;
    uint8_t pad28[8];
    uint8_t data[16];
};
static_assert(offsetof(Unk_931Instance,skel)==0x40,"ragdoll skeleton");
static_assert(offsetof(Unk_931Ragdoll,data)==0x30,"ragdoll packfile");

// @func 0x008f9460
void sub_08f9460(Unk_931Instance* instance,void*,uint32_t version)
{
    uint32_t n = instance->skel->count;
    for (uint32_t i=0;i<n;++i) {
        int32_t index = instance->indices[i];
        if (index<0) continue;
        auto* body = instance->bodies[index];
        if (!body) continue;
        sub_09340d0();
        uint8_t* shape = (uint8_t*)body->m_collidable.m_shape;
        uint32_t fi = body->m_collidable.m_filterInfo;
        if (shape[12]==10 || shape[12]==11) {
            uint8_t* child = *(uint8_t**)(shape+0x28);
            __builtin_memcpy(shape+0x10,child+0x10,8);
        }
        if (version)
            body->m_collidable.m_filterInfo = ((fi<<4)&0x3ff00000) + ((fi&0x3f0)<<2) + ((fi&0xfc00)<<3) + 9;
        else
            body->m_collidable.m_filterInfo = ((fi>>16)<<20) + ((fi&0x3e0)<<1) + ((fi&0x7c00)<<3) + 0x2049;
    }
}

// @func 0x008f95a0
void sub_08f95a0(Unk_931Instance* instance)
{
    int16_t first[32];
    __builtin_memset(first,-1,sizeof(first));
    auto* skel = instance->skel;
    for (int i=0;i<skel->count;++i) {
        int16_t b = (int16_t)instance->indices[i];
        if (b<0) continue;
        if (first[b]==-1) first[b]=(int16_t)i;
        else {
            int j=i+1;
            while (j<skel->count && skel->parents[j]!=i) ++j;
            // [V 0x8f964c,0x8f985c] This branch actually indexes the table by i, not b.
            int remove = j<skel->count ? first[i] : i;
            instance->indices[remove]=-1;
        }
    }
}

static inline Unk_931Instance* RagdollInstance(void* root,Unk_931Instance* prev=NULL)
{
    return (Unk_931Instance*)sub_0ffa970(root,"RagdollInstance",prev);
}

// @func 0x008f9690
bool HavokLoginRagdoll(void* data,const char* name)
{
    bool live = sub_08e4250();
    if (!data || !live) return true;
    auto* p = (Unk_931Ragdoll*)data;
    sub_0917680(2);
    void* root = p->root;
    if (!root) {
        p->ref = NULL;
        if (sub_0ff9b70(p->data,0)) {
            g_15208e8(name);
            sub_0917690();
            return false;
        }
        root = sub_0ffa010(p->data,p->size,0,0);
        if (root) {
            int i=0;
            for (auto* r=RagdollInstance(root);r;r=RagdollInstance(root,r),++i) {
                RECON_ASSERT(i==0,"i==0",HAVOK_DATA_FILE,"HavokLoginRagdoll",0x649);
                sub_08f9460(r,NULL,p->version);
                for (uint32_t j=0;j<r->count;++j) sub_0929bc0(r->bodies[j]);
                sub_08f95a0(r);
            }
        }
        p->root = root;
    }
    if (root) {
        auto* instance = RagdollInstance(root);
        auto* skel = instance->skel;
        uint32_t n = skel->count;
        p->children = (int16_t*)sub_0914e20()->BlockAlloc(2*n);
        for (uint32_t i=0;i<n;++i) {
            p->children[i]=-1;
            uint32_t count=0;
            int16_t child=-1;
            for (uint32_t j=i+1;j<n;++j)
                if ((uint32_t)skel->parents[j]==i) { ++count; child=(int16_t)j; }
            if (count==1) {
                int index=instance->indices[child];
                if (index>=0 && instance->bodies[index]) p->children[i]=child;
            }
        }
    }
    sub_0917690();
    return true;
}

// @func 0x008f99c0
void sub_08f99c0(void* data,const char*)
{
    auto* p = (Unk_931Ragdoll*)data;
    if (p->children) {
        int n=RagdollInstance(p->root)->skel->count;
        sub_0914e20()->BlockFree(p->children,2*n);
        p->children=NULL;
    }
    void* root = p->root;
    if (sub_08e4250() && root && p->ref) {
        p->ref->sub_0e26d90();
        p->root = NULL;
        p->ref = NULL;
    }
}


template<class T> static inline T& DataAt(void* p,unsigned offset)
{
    return *(T*)((uint8_t*)p+offset);
}
static inline Unk_HkReferencedObject* NewDataProperty(int bytes,void** vt)
{
    void* obj = tls_m018->m_pHeap->BlockAlloc(bytes);
    DataAt<uint16_t>(obj,8) = (uint16_t)bytes;
    DataAt<uint16_t>(obj,10) = 1;
    DataAt<void**>(obj,0) = vt+2;
    return (Unk_HkReferencedObject*)obj;
}

// @func 0x008f7b00
bool HavokLoginProtoBreakableBody(Unk_HavokProtoBreakable* pProto,const char* name)
{
    bool live = sub_08e4250();
    if (!pProto || !live) return true;
    sub_0917680(1);
    bool ok = true;
    if (pProto->m_pRoot) {
        void* binding = DataAt<void*>(pProto->m_pRoot,0x10);
        if (binding) {
            auto* p = NewDataProperty(16,vt_014fcba0);
            sub_0e26c80(p);
            auto& prev = DataAt<Unk_HkReferencedObject*>(binding,0x18);
            if (prev) prev->sub_0e26d90();
            prev = p;
            p->sub_0e26d90();
        }
    } else {
        RECON_ASSERTF(pProto->m_version>=4,"pProto->m_version >= 4",HAVOK_DATA_FILE,
                      "HavokLoginProtoBreakableBody",0x4f9,
                      "!!! Out of date Havok data, rebuild the actor with this cygwin command: ba forcecollbo %s !!!\n",name);
        RECON_ASSERT(pProto->m_size < 512*1024,"pProto->m_size < 512 * 1024",HAVOK_DATA_FILE,
                     "HavokLoginProtoBreakableBody",0x4fa);
        RECON_ASSERT(!((uintptr_t)pProto&15),"((uintptr_t)pProto & 0xFu) == 0u",HAVOK_DATA_FILE,
                     "HavokLoginProtoBreakableBody",0x4fb);
        RECON_ASSERT(!((uintptr_t)pProto->m_data&15),"((uintptr_t)pProto->m_data & 0xFu) == 0u",HAVOK_DATA_FILE,
                     "HavokLoginProtoBreakableBody",0x4fc);
        pProto->field_10=0;
        if (sub_0ff9b70(pProto->m_data,0)) {
            g_15208e8(name);
            ok=false;
        } else {
            pProto->m_pRoot=(Unk_HavokBreakableRoot*)sub_0ffa010(pProto->m_data,pProto->m_size,0,0);
            sub_08f90f0(pProto,name,false);
        }
    }
    sub_0917690();
    return ok;
}

static inline void ReleaseDataArray(void* array)
{
    auto& data = DataAt<void*>(array,0);
    auto& flags = DataAt<uint16_t>(array,10);
    if (!(flags & 0x8000))
        tls_m018->m_pHeap->BlockFree(data,(flags&0x3fff)*8);
    data=NULL;
    DataAt<uint16_t>(array,8)=0;
    flags=0x8000|(flags&0x4000);
}

// @func 0x008f8180
void sub_08f8180(Unk_HavokProtoBreakable* p)
{
    if (!sub_08e4250() || !p->m_pRoot) return;
    auto* shape = p->m_pRoot->field_18;
    if (DataAt<uint8_t>(shape,0x20)&4) {
        auto& ref=DataAt<Unk_HkReferencedObject*>(shape,0xb8);
        ref->sub_0e26d90();
        ref=NULL;
        sub_0e3f6d0(shape,NULL);
        ((Unk_HkReferencedObject*)p->m_pRoot->field_30->m_collidable.m_shape)->sub_0e26d90();
        p->m_pRoot->field_30->m_collidable.m_shape=NULL;
    }
    for (uint32_t i=0;i<p->field_38;++i)
        sub_06e73d0(g_161f5d8,DataAt<void*>(&p->field_18[i],0));
    auto* binding=DataAt<uint8_t*>(p->m_pRoot,0x10);
    if (binding) {
        auto& prev=DataAt<Unk_HkReferencedObject*>(binding,0x18);
        if (prev) prev->sub_0e26d90();
        prev=NULL;
    }
    ReleaseDataArray((uint8_t*)p->m_pRoot+0x50);
    if (binding) ReleaseDataArray(binding+0x20);
    if (p->field_10) {
        ((Unk_HkReferencedObject*)p->field_10)->sub_0e26d90();
        p->m_pRoot=NULL;
        p->field_10=0;
    }
}

// @func 0x008f88a0
void sub_08f88a0(Unk_HavokBreakableShape* shape,uint32_t key,uint64_t value,uint64_t fallback)
{
    auto* props=(uint8_t*)shape+0x78;
    auto* p=(Unk_HkReferencedObject*)sub_0e3afc0(props,0xf0001013);
    if (!p) {
        p=NewDataProperty(32,vt_014e7ba0);
        DataAt<uint64_t>(p,16)=0;
        DataAt<uint64_t>(p,24)=0x8000000000000000ull;
        sub_0e3ac50(props,0xf0001013,p);
        p->sub_0e26d90();
    }
    auto* array=(uint8_t*)p+16;
    if (sub_0e3aac0(array,key)) {
        if (value==fallback) sub_0e3aaf0(array,key);
        else sub_0e3ab60(array,key,value);
    } else if (value!=fallback) sub_0e3abf0(array,key,value);
}


#include "unk/startup.h"

static inline uint8_t* FindDestructionGroup(void* table,unsigned stride,uint32_t joint,bool last)
{
    uint8_t* match=NULL;
    if (table) {
        auto groups=DataAt<uint8_t*>(table,0);
        int count=DataAt<int>(table,8);
        for (int i=0;i<count;++i) {
            uint8_t* group=groups+i*stride;
            const auto* ids=DataAt<const uint32_t*>(group,0);
            for (int j=0;j<DataAt<int>(group,8);++j) {
                if (ids[j]!=joint) continue;
                if (!last) return group;
                match=group;
                break;
            }
        }
    }
    return match;
}
static inline int HiddenJoint(Unk_AnimSkelInfo* skel,uint32_t id,const char* name,bool broken)
{
    if (!id) return -1;
    int index=sub_09de540(DataAt<void*>(skel,0x38),DataAt<uint32_t>(skel,0x24),id);
    if (index>=0) return index;
    sub_0c84610(6);
    sub_0c84a70(broken ?
        "Invalid joint specified for destruction hide-joint-broken attribute: joint %s actor %s\n" :
        "Invalid joint specified for destruction hide-joint-unbroken attribute: joint %s actor %s\n",
        "",name);
    return -1;
}
static inline uint32_t DataFloatBits(float v)
{
    uint32_t bits;
    __builtin_memcpy(&bits,&v,4);
    return bits;
}

// @func 0x008f8aa0
// Settings are passed by value to let child overrides shadow the parent's values.
void sub_08f8aa0(Unk_HavokBreakableShape* shape,Unk_HavokProtoBreakable* proto,const char* name,
                 Unk_AnimSkelInfo* skel,uint32_t* total,Unk_HavokDestructionParams params)
{
    int unbroken=-1,broken=-1;
    uint32_t joint=0;
    void* graphics=shape->field_70;
    if (graphics && DataAt<int>(graphics,0x20)==1) {
        int index=*DataAt<int*>(graphics,0x18);
        if (index>=0 && (uint32_t)index<DataAt<uint32_t>(skel,0x24))
            joint=DataAt<uint32_t>(DataAt<void*>(skel,0x38),index*16);
    }
    auto* fx=(uint8_t*)params.field_48;
    if (joint && fx) {
        if (auto* g=FindDestructionGroup(fx,24,joint,true)) params.field_50=(uintptr_t)g;
        if (auto* g=FindDestructionGroup(fx+16,32,joint,true)) params.field_58=(uintptr_t)g;
    }
    auto* g=joint ? FindDestructionGroup(params.field_00,64,joint,false) : NULL;
    if (g) {
        if (DataAt<float>(g,12)>=0) params.field_14=DataAt<float>(g,12);
        if (DataAt<int>(g,16)>=0) params.field_18=DataAt<int>(g,16);
        if (DataAt<int>(g,20)>=0) params.field_1c=DataAt<int>(g,20);
        if (DataAt<float>(g,24)>=0) params.field_20=DataAt<float>(g,24);
        if (DataAt<float>(g,28)>=0) params.field_24=DataAt<float>(g,28);
        if (DataAt<float>(g,32)>=-1) params.field_28=DataAt<float>(g,32);
        if (DataAt<int>(g,36)>=0) params.field_2c=DataAt<int>(g,36);
        if (DataAt<int>(g,48)>=0) params.field_38=DataAt<int>(g,48);
        if (DataAt<int>(g,52)!=4) params.field_3c=DataAt<int>(g,52);
        if (shape->field_68) {
            unbroken=HiddenJoint(skel,DataAt<uint32_t>(g,40),name,false);
            broken=HiddenJoint(skel,DataAt<uint32_t>(g,44),name,true);
        }
        if (DataAt<int>(g,56)>=2) sub_08f88a0(shape,0xf0240009,DataAt<int>(g,56),1);
        if (DataAt<int>(g,60)>=2) sub_08f88a0(shape,0xf024000a,DataAt<int>(g,60),1);
    }
    bool special = DataAt<uint8_t>(shape,0x23)==1;
    if (!special) {
        if (params.field_14>=0) sub_08f88a0(shape,0x738a1447,DataFloatBits(params.field_14),0x3f800000);
        if (params.field_20>=0) sub_08f88a0(shape,0xf0240001,DataFloatBits(params.field_20),0);
        if (params.field_24>=0) sub_08f88a0(shape,0xf0240002,DataFloatBits(params.field_24),0x3f800000);
        if (params.field_28>-1) sub_08f88a0(shape,0xf0240006,DataFloatBits(params.field_28),0x3e99999a);
        if (params.field_1c>=0) sub_08f88a0(shape,0x49ee3a9b,params.field_1c,0);
        if (params.field_38>=0) sub_08f88a0(shape,0xf0240008,params.field_38,0);
    }
    if (params.field_18>=0) sub_08f88a0(shape,0x550e7a0d,params.field_18,1);
    sub_08f88a0(shape,0xf0240007,params.field_2c,0);
    if (auto* entry=(uint8_t*)shape->field_88) {
        special=DataAt<uint8_t>(shape,0x23)==1;
        if (!shape->field_68 && !special) DataAt<uint64_t>(entry,16)=params.field_50;
        if (shape->field_68 || !special) DataAt<uint64_t>(entry,24)=params.field_58;
        if (fx) DataAt<uint64_t>(entry,32)=DataAt<uint64_t>(fx,32);
        uint32_t mode=params.field_3c;
        if (mode==4) mode=special ? 2 : (entry[12]&1);
        else if (mode==5) mode=special ? 2 : 0;
        entry[12]=(entry[12]&0x8f)|((mode&7)<<4);
    }
    if (params.field_58 && !DataAt<uint8_t>((void*)params.field_58,24)) params.field_58=0;
    *total=0;
    for (uint32_t i=0;i<shape->field_68;++i) {
        uint32_t childCount;
        sub_08f8aa0(shape->field_60[i].field_20,proto,name,skel,&childCount,params);
        *total+=childCount;
    }
    if (unbroken>=0 || broken>=0 || *total) {
        uint64_t value=((uint64_t)(uint16_t)(broken+1)<<32) |
                       ((uint32_t)(unbroken+1)<<16) | (*total!=0);
        sub_08f88a0(shape,0xf0240005,value,0);
        *total+=(unbroken>=0)+(broken>=0);
    }
}


struct Unk_931Broadphase {
    struct Slots {
        void* pad[18];
        void (*bounds)(Unk_931Broadphase*,__m128*,__m128*);
    };
    const Slots* vt;
};
static inline bool InsideXYZ(__m128 a,__m128 b)
{
    return (_mm_movemask_ps(_mm_cmplt_ps(a,b)) & 7)==7;
}

// @func 0x008f6970
// MoveBroadphase [N]. Touching any outer face also forces a recenter.
void sub_08f6970(const Unk_HkAabb* bounds,const char* name)
{
    sub_08e4320();
    __m128 lo,hi;
    auto* bp=DataAt<Unk_931Broadphase*>(g_16982c0.m_pWorld,0x88);
    bp->vt->bounds(bp,&lo,&hi);
    sub_08e43c0();
    if (InsideXYZ(bounds->m_max,hi) && InsideXYZ(lo,bounds->m_min)) return;
    sub_08e3df0();
    __m128 size=_mm_sub_ps(hi,lo);
    __m128 need=_mm_sub_ps(bounds->m_max,bounds->m_min);
    if (!InsideXYZ(need,size)) {
        const float* s=(const float*)&size;
        const float* n=(const float*)&need;
        RECON_ASSERTF(0,"0",HAVOK_DATA_FILE,"MoveBroadphase",0xfd,
                      "When loading '%s', the background collision has become too big (given size %f, %f, %f, needed size %f, %f, %f)",
                      name,s[0],s[1],s[2],n[0],n[1],n[2]);
    }
    __m128 half=_mm_set1_ps(.5f);
    __m128 center=_mm_add_ps(lo,_mm_mul_ps(_mm_sub_ps(hi,lo),half));
    __m128 desired=_mm_add_ps(bounds->m_max,_mm_mul_ps(_mm_sub_ps(bounds->m_min,bounds->m_max),half));
    __m128 shift=_mm_sub_ps(desired,center),applied;
    sub_0f79080(g_16982c0.m_pWorld,&shift,&applied,0);
    if (sub_0f797b0(g_16982c0.m_pWorld) && DataAt<void*>(sub_0f797b0(g_16982c0.m_pWorld),0x30)) {
        for (int i=0;i<6;++i) {
            void* border=DataAt<void*>(sub_0f797b0(g_16982c0.m_pWorld),0x30+i*8);
            auto& box=DataAt<Unk_HkAabb>(border,0xf0);
            box.m_min=_mm_add_ps(box.m_min,applied);
            box.m_max=_mm_add_ps(box.m_max,applied);
        }
    }
    sub_08f6860((Unk_HkWorldView*)g_16982c0.m_pWorld);
    sub_08e40f0();
}
struct Unk_931Shape {
    struct Slots {
        void* pad[5];
        void (*bounds)(const Unk_931Shape*,const __m128*,float,Unk_HkAabb*);
    };
    const Slots* vt;
};
static inline void BackgroundBounds(Unk_HkRigidBody* body,Unk_HkAabb* box)
{
    __m128 transform[]={g_1c06690[26],g_1c06690[27],g_1c06690[28],body->field_1a0};
    auto* shape=(const Unk_931Shape*)body->m_collidable.m_shape;
    shape->vt->bounds(shape,transform,20.f,box);
}

// @func 0x008f6cc0
void sub_08f6cc0(Unk_HkRigidBody* body,const char* name)
{
    sub_08e4320();
    Unk_HkAabb bounds;
    if (body) BackgroundBounds(body,&bounds);
    else {
        bounds.m_min=g_1c06690[30];
        bounds.m_max=_mm_xor_ps(bounds.m_min,_mm_set1_ps(-0.f));
    }
    for (uint32_t i=0;i<g_16982c0.m_numBackgrounds;++i) {
        RigidBody* bg=g_16982c0.m_backgrounds[i]->m_pBody;
        if (!bg || !sub_0909540(bg)) continue;
        Unk_HkAabb b;
        BackgroundBounds(((Unk_RigidBodyData*)g_16982c0.m_backgrounds[i]->m_pBody)->m_pHkBody,&b);
        bounds.m_min=_mm_min_ps(_mm_min_ps(bounds.m_min,b.m_min),b.m_max);
        bounds.m_max=_mm_max_ps(_mm_max_ps(bounds.m_max,b.m_min),b.m_max);
    }
    sub_08e43c0();
    sub_08f6970(&bounds,name);
}


static inline uint32_t BackgroundMaterials(Unk_HkShape* shape,Unk_HavokBackgroundData* data,
                                           uint32_t fallback,const char* name)
{
    if (!shape->field_2e) return Unk_PatMaterial(shape->m_userData,fallback);
    RECON_ASSERTF(data->m_version>=7,"pBackgroundData->m_version >= 7",HAVOK_DATA_FILE,
                  "HavokLoginLevelInternal",0x1aa,"Old collision data in level %s. Please do bl force %s",name,name);
    RECON_ASSERT(data->m_pPatPalette,"pBackgroundData->m_pPatPalette",HAVOK_DATA_FILE,
                 "HavokLoginLevelInternal",0x1ac);
    const auto* palette=data->m_pPatPalette;
    uint32_t count=DataAt<uint32_t>(shape,0x38);
    uint32_t* keys=DataAt<uint32_t*>(shape,0x30);
    uint32_t first=0;
    bool same=true;
    for (uint32_t i=0;i<count;++i) {
        uint32_t value=Unk_PatMaterial(palette[keys[i]],fallback);
        keys[i]=value;
        if (!i) first=value;
        else if (first!=value) same=false;
    }
    shape->m_pKeyUserData=palette;
    return same ? first : 0;
}

// @func 0x008f6fa0
void HavokLoginLevelInternal(Level* level,Unk_HavokBackgroundData* data)
{
    sub_0917680(3);
    bool deferred=data->field_04==3;
    uint32_t fallback=data->field_04==1 ? 2 : (data->field_04==2 ? 14 : 1);
    uint32_t filter=0;
    if (data->field_38) sub_0e26c80(data->field_38);
    else {
        RECON_ASSERT(data->m_pHavokShapeData,"pBackgroundData->m_pHavokShapeData",HAVOK_DATA_FILE,
                     "HavokLoginLevelInternal",0x185);
        RECON_ASSERT(!((uintptr_t)data->m_pHavokShapeData&15),
                     "((uintptr_t)pBackgroundData->m_pHavokShapeData & 0xFu) == 0u",HAVOK_DATA_FILE,
                     "HavokLoginLevelInternal",0x186);
        data->field_18=NULL;
        if (sub_0ff9b70(data->m_pHavokShapeData,0)) {
            g_15208e8(level->m_name);
            sub_0917690();
            return;
        }
        auto* shape=(Unk_HkShape*)sub_0ffa010(data->m_pHavokShapeData,data->field_0c,0,0);
        RECON_ASSERT(shape && shape->m_type==0x11,
                     "pShape && pShape->getType() == hkcdShapeType::BV_COMPRESSED_MESH",
                     HAVOK_DATA_FILE,"HavokLoginLevelInternal",0x19d);
        filter=BackgroundMaterials(shape,data,fallback,level->m_name);
        data->field_38=shape;
    }
    alignas(16) uint8_t info[0xe0];
    sub_0f6bb90(info);
    DataAt<Unk_HkShape*>(info,8)=data->field_38;
    info[0xb4]=5;
    auto* frame=level->field_1b0;
    __m128 pos=level->m_origin.m;
    if (frame) {
        Unk_c6acc0_out job;
        pos=(sub_0c6acc0(&job) && job.field_38<0 ? frame->m_locB0 : frame->m_loc90).m_pos.m;
    }
    DataAt<__m128>(info,16)=pos;
    DataAt<__m128>(info,32)=g_1c06690[29];
    auto* hk=(Unk_HkRigidBody*)Unk_HkReferencedObject::operator new(0x2d0);
    sub_0f6a120(hk,info);
    sub_09340d0();
    ((Unk_HkReferencedObject*)data->field_38)->sub_0e26d90();
    data->m_waterBody=hk;
    hk->m_collidable.m_filterInfo=filter;
    sub_0e1ddf0((uint8_t*)hk+0xb0,level->m_name);
    sub_08e3df0();
    if (DataAt<uint8_t>(level,2)&4) {
        if (!deferred) sub_08f6cc0(hk,level->m_name);
        uint32_t saved=hk->m_collidable.m_filterInfo;
        RECON_ASSERT(saved!=0xffffffff,"filterInfo != 0xffffffff",HAVOK_DATA_FILE,
                     "HavokLoginLevelInternal",0x1f5);
        if (deferred) hk->m_collidable.m_filterInfo=0xffffffff;
        sub_0f74940(g_16982c0.m_pWorld,hk,1);
        hk->m_collidable.m_filterInfo=saved;
        DataAt<uint8_t>(level,2)|=16;
    }
    auto* body=(RigidBody*)HavokAllocBackgroundRigidBody();
    InitFixed(body,hk,data,level);
    auto& flags=DataAt<uint16_t>(body,0x104);
    flags=(flags&~8u)|(deferred?8:0);
    uint64_t bits=DataAt<uint64_t>(hk,0x18);
    switch (data->field_04) {
    case 0: bits=(bits&~12ull)|4; break;
    case 1: bits=(bits&~12ull)|8; break;
    case 2: {
        bits|=12;
        auto* obj=(Unk_HkReferencedObject*)Unk_HkReferencedObject::operator new(0x38);
        sub_0fdb0e0(obj,hk,.07f,30.f,0);
        obj->sub_0e26d90();
        Unk_BodyByte4a(hk)=2;
        break;
    }
    }
    DataAt<uint64_t>(hk,0x18)=bits&~0x30ull;
    data->m_pBody=body;
    unsigned index=DataAt<uint16_t>(body,0x54);
    uint64_t mask=1ull<<(index&63);
    if ((DataAt<uint8_t>(level,2)&4) && deferred) g_16cdf28[index>>6]|=mask;
    else g_16cdf28[index>>6]&=~mask;
    sub_08e40f0();
    sub_0917690();
}

// @func 0x008f7600
void sub_08f7600(Level* level,Unk_HavokBackgroundData* data)
{
    if (!data->m_pBody) return;
    sub_08e3df0();
    auto* hk=((Unk_RigidBodyData*)data->m_pBody)->m_pHkBody;
    HavokFreeBackgroundRigidBody(data->m_pBody);
    data->m_pBody=NULL;
    ((Unk_HkReferencedObject*)hk->m_collidable.m_shape)->sub_0e26d90();
    hk->m_collidable.m_shape=NULL;
    sub_08f6cc0(NULL,level->m_name);
    sub_08e40f0();
    if (data->field_18) {
        data->field_18->sub_0e26d90();
        data->field_18=NULL;
        data->field_38=NULL;
    }
    data->m_waterBody=NULL;
}

// ---- opus-fin-1: inline destructors of the library class Unk_14e7ba0 (vtable 0x14e7ba0) ----
// Emitted here because this TU builds the object (NewDataProperty(32, vt_014e7ba0)).  The deleting
// destructor returns the object to the TLS Havok heap through the base's operator delete.
// @func 0x008f9aa0
// @func 0x008f9af0 sym=_ZN11Unk_14e7ba0D0Ev
Unk_14e7ba0::~Unk_14e7ba0()
{
}
