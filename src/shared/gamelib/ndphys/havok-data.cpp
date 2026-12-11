// shared/src/gamelib/ndphys/havok-data.cpp (TU 931, 0x8f6840..0x8f9b65, 39 functions; 23 reconstructed).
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
// Not reconstructed (claims released): HavokLoginLevelInternal 0x8f6fa0, 0x8f6970, 0x8f6cc0,
// 0x8f7600, HavokLoginProtoBreakableBody 0x8f7b00, 0x8f8180, 0x8f88a0, 0x8f8aa0, 0x8f9290,
// 0x8f93c0, 0x8f9460, 0x8f95a0, HavokLoginRagdoll 0x8f9690, 0x8f99c0, and the two library
// array-object destructors 0x8f9aa0 / 0x8f9af0 (vtable 0x14e7ba0, Havok template code).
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
    if (!sub_08e4250() || pProto == NULL || pProto->m_pRoot != NULL)
        return ok;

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
    uint32_t type = pShape->m_type;
    if (type == 8) {
        uint8_t buffer[0x200] __attribute__((aligned(16)));
        for (uint32_t key = ((Unk_ShapeFirstKeyFn)Unk_ShapeVtbl(pShape)[0xc0 / 8])(pShape); key != 0xffffffffu;
             key = ((Unk_ShapeNextKeyFn)Unk_ShapeVtbl(pShape)[0xc8 / 8])(pShape, key)) {
            Unk_HkShape* pChild = ((Unk_ShapeChildFn)Unk_ShapeVtbl(pShape)[0xa8 / 8])(pShape, key, buffer);
            HavokLoginShape(pChild, name, NULL);
            sub_0f3d790(pShape, key, Unk_PatMaterial(pChild->m_userData, 0));
        }
    } else if (type == 0x11) {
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
