// t1ps4/src/game/anim/gesture-util.cpp (TU 324, 0x27eb20..0x27fb2d, 26 functions).
// Path: the assert file string 'c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/anim/
// gesture-util.cpp' (GetGestureAngleLimits 0x27ee32, Deref 0x27f6b7).
// Reconstruction by o55-ganim-1.
//
// Gesture helpers: lookup of DC gesture definitions (symbol type 0xaadf2adc, modules 0xec7867e6
// then 0x39dfbeaf), their angle limits, a search of the gesture whose 3x3 grid of animation ids
// matches the blend tree of an anim state snapshot, and reference locators / directions of the
// gesture target (joint, attach point, nav character, weapon).  A script observer flags the
// gesture symbols as changed whenever a gesture symbol is imported (gesture-menu.cpp rebuilds
// its menu then).  Names from strings: GetGestureAngleLimits, Deref (assert function names).
// Everything else INFERRED; shared types in unk/game-anim.h.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/anim-layer.h"
#include "unk/assert.h"
#include "unk/bound-frame.h"
#include "unk/game-anim.h"
#include "unk/game-net.h"        // sub_049c990
#include "unk/game-object.h"     // sub_07be6b0, sub_07e3df0, NdGameObject
#include "unk/gamelib-script.h"  // sub_07e00e0, sub_07dcc00, sub_09f6a80
#include "unk/nav.h"             // sub_0866f70, sub_086bdf0
#include "unk/ndlib-io.h"        // sub_0bcb980
#include "unk/script.h"          // sub_0bc4d50, sub_0bba720, sub_0bbf910
#include "unk/startup.h"         // g_1524d10

#define GESTURE_UTIL_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/anim/gesture-util.cpp"

static const U32 kGestureSymbolType = 0xaadf2adc;   // [V 0x27fb20, 0x27f9b0]
static const U32 kGestureModuleA    = 0xec7867e6;   // [V 0x27ec86, 0x27f7d2]
static const U32 kGestureModuleB    = 0x39dfbeaf;   // [V 0x27eca0, 0x27f7f9]

// ---------------------------------------------------------------------------
// Script observer base (script-manager.cpp, TU 1372); the same copy as ai-process.cpp's.
// ---------------------------------------------------------------------------
struct Unk_ScriptObserverArg
{
    uint32_t m_value;
    Unk_ScriptObserverArg() {}
    Unk_ScriptObserverArg(const Unk_ScriptObserverArg& o) : m_value(o.m_value) {}
};
class Unk_ScriptObserver
{
public:
    Unk_ScriptObserver(const char* file, uint32_t line, const char*, uint32_t key)
        : m_next(NULL), m_prev(NULL), m_key(key), m_file(file), m_line(line) {}
    virtual ~Unk_ScriptObserver() {}
    virtual void vf_10(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e,
                       Unk_ScriptObserverArg arg);
    virtual void vf_18(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e, uint64_t f,
                       uint64_t g, Unk_ScriptObserverArg arg);
    virtual void vf_20(uint32_t a, uint32_t b, uint32_t key, uint64_t d, Unk_ScriptObserverArg arg);
    virtual void vf_28(uint32_t a, Unk_ScriptObserverArg arg);
    virtual void vf_30(uint32_t a, Unk_ScriptObserverArg arg, I64 delta, uintptr_t lo, uintptr_t hi);
    virtual void vf_38(uint32_t a, Unk_ScriptObserverArg arg);

    Unk_ScriptObserver* m_next;    // +0x08
    Unk_ScriptObserver* m_prev;    // +0x10
    uint32_t            m_key;     // +0x18
    const char*         m_file;    // +0x20
    uint32_t            m_line;    // +0x28
};

// The gesture observer: vtable vt_149b6b8 (8 slots: 0x27eb20, 0x27fb10, 0x27fb20, 0x17f00,
// 0x2de70, 0x17f10, 0x56680, 0x17f20; slots 3..7 are base defaults emitted in other TUs).
// 0x30 bytes, statically initialised in .data (key 0xaadf2adc, file "", line 0, m_dirty true);
// the TU has no static initialiser.  Our build keeps one (construction + __cxa_atexit of the
// empty destructor): with -ffreestanding LLVM does not know __cxa_atexit, so GlobalOpt can
// neither drop the empty-destructor registration nor fold the constructor into .data.  A
// toolchain difference, not a source one.  Class name UNRESOLVED.
class Unk_GestureObserver : public Unk_ScriptObserver
{
public:
    Unk_GestureObserver() : Unk_ScriptObserver("", 0, "", kGestureSymbolType), m_dirty(true) {}
    virtual ~Unk_GestureObserver();
    virtual void vf_10(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e,
                       Unk_ScriptObserverArg arg);

    bool m_dirty;   // +0x2c [V] set when a gesture symbol is imported [I]
};

// Debug-name callback slot of g_1524d10 (+0x90) [V 0x27eb4d]: (node, snapshot, buffer, size).
typedef void (*Unk_GestureNameFn)(Unk_AnimSnapshotNode* pNode, Unk_AnimStateSnapshot* pSnap,
                                  char* pBuf, U32 size);

extern Unk_GestureObserver g_151a1e0;   // lea+load access [V 0x27ebf0]
Unk_GestureObserver g_151a1e0;
bool g_151a210 = true;


// Context of the symbol walk sub_027f9b0 [V 0x27f7d7]: the 3x3 grid and the matching symbol.
struct Unk_GestureMatchCtx
{
    const U32* m_pGrid;    // +0x00 [V]
    U32        m_result;   // +0x08 [V] name id of the matching gesture, 0 when none
};

// File-local view: +0x2c of the node returned by sub_09d96f0 (anim-layer.h's Unk_9d96f0_Node
// declares only +0x38).  INFERRED: an animation id.
struct Unk_GestureAnimNode
{
    U8  pad_00[0x2c];
    U32 m_2c;   // +0x2c [V 0x27f74b, 0x27f977]
};

// Z axis of a rotation quaternion (x, y, z, w), as inlined (the same sequence as player-flame.cpp's
// QuatAxisZ).
static inline __m128 Unk_QuatAxisZ(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 sq = _mm_mul_ps(q, q);
    __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 c = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 n = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, n), c);
    v = _mm_add_ps(v, v);
    return _mm_add_ps(v, _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}

// Virtual slots of the character / weapon / nav character called here (no shared declaration
// with these signatures).  The weapon is the character's slot 0x718 result (as in
// bow-aim-control.cpp); slot 0x728 returns a locator, slot 0x9a8 a position (both sret).
typedef void* (*Unk_GetWeaponFn)(const Process* pChar);
typedef void  (*Unk_GetLocatorFn)(Locator* pOut, void* pWeapon);
typedef void  (*Unk_GetPosFn)(Unk_Vec4* pOut, NdGameObject* pChar);
#define UNK_VSLOT(T, obj, off) ((T)((*(void* const* const*)(obj))[(off) / 8]))

// @func 0x0027eb20 sym=_ZN19Unk_GestureObserverD2Ev
// @func 0x0027fb10 sym=_ZN19Unk_GestureObserverD0Ev
Unk_GestureObserver::~Unk_GestureObserver()
{
}

// @func 0x0027eb30
// INFERRED: init (GameInitInternal): install the gesture name callback, flag the gestures as
// changed, register the observer and the 1-byte setting g_151a210 (default true).
void sub_027eb30()
{
    *(Unk_GestureNameFn*)(g_1524d10 + 0x90) = sub_027eb80;
    g_151a1e0.m_dirty = true;
    sub_0bba720(&g_151a1e0);
    U8 value = 1;
    sub_0bcb980((uint8_t*)&g_151a210, &value);
}

// @func 0x0027eb80
// INFERRED: name of the gesture playing under pNode.  The name formatting is compiled out of the
// final build: a match clears the buffer, no match writes "???"; the buffer is always terminated.
void sub_027eb80(Unk_AnimSnapshotNode* pNode, Unk_AnimStateSnapshot* pSnap, char* pBuf, U32 size)
{
    Unk_GestureQuery query = {};
    query.m_pNode = pNode;
    if (sub_027f6f0(&query, pSnap) != 0)
        memset(pBuf, 0, size);
    else
        strncpy(pBuf, "???", size);
    if (size != 0)
        pBuf[size - 1] = 0;
}

// @func 0x0027ebe0
// INFERRED: shutdown (GameCloseInternal); empty.
void sub_027ebe0()
{
}

// @func 0x0027ebf0
bool sub_027ebf0()
{
    return g_151a1e0.m_dirty;
}

// @func 0x0027ec00
void sub_027ec00()
{
    g_151a1e0.m_dirty = false;
}

// @func 0x0027ec10
void sub_027ec10()
{
    g_151a1e0.m_dirty = true;
}

// @func 0x0027ec20 sym=_ZN20Unk_GestureDefHolderaSERK14Unk_GestureDef
Unk_GestureDefHolder& Unk_GestureDefHolder::operator=(const Unk_GestureDef& def)
{
    // Q14: three groups (kind, entries, last three floats) as in the original's member-wise copy.
    m_def.m_kind = def.m_kind;
    memcpy(m_def.m_entries, def.m_entries, sizeof(def.m_entries));
    memcpy(&m_def.m_70, &def.m_70, 12);
    return *this;
}

// @func 0x0027ec70 sym=_ZN15Unk_GestureVec2aSERKS_
Unk_GestureVec2& Unk_GestureVec2::operator=(const Unk_GestureVec2& o)
{
    m_x = o.m_x;
    m_y = o.m_y;
    return *this;
}

// @func 0x0027ec80
// INFERRED: gesture definition of gestureId: module 0xec7867e6 first, then 0x39dfbeaf.
const Unk_GestureDef* sub_027ec80(U32 gestureId)
{
    const Unk_GestureDef* pDef = (const Unk_GestureDef*)sub_0bc4d50(gestureId, kGestureModuleA, NULL);
    if (pDef)
        return pDef;
    return (const Unk_GestureDef*)sub_0bc4d50(gestureId, kGestureModuleB, NULL);
}

// @func 0x0027ecc0
// INFERRED: the anim control's refresh of track `cur` (sub_09f9790) with its id d (0 for
// 0x63d128db); an empty track when cur has no id.
Unk_GestureAnimTrack sub_027ecc0(const Unk_AnimTrack& cur, void* pAnimControl)
{
    if (cur.a == 0)   // Q14: early return gives the original's in-place empty result
        return Unk_GestureAnimTrack();
    Unk_GestureAnimTrack t;
    const Unk_AnimTrack r = sub_09f9790(pAnimControl, cur);   // Q14: copied field by field as in the original
    t.m_track.a = r.a;
    t.m_track.b = r.b;
    t.m_track.c = r.c;
    t.m_track.d = r.d;
    t.m_track.m_10 = r.m_10;
    t.m_track.m_18 = r.m_18;
    t.m_20 = r.d != 0x63d128db ? r.d : 0;
    return t;
}

// @func 0x0027eda0
// GetGestureAngleLimits [N: assert function].  Limit pairs by the gesture kind (3, 5 or 9 entries).
Unk_GestureAngleLimits GetGestureAngleLimits(const Unk_GestureDef* pDef)
{
    Unk_GestureAngleLimits limits;
    switch (pDef->m_kind) {
    case 3:
        limits.m_00 = pDef->m_entries[0].m_angle;
        limits.m_04 = pDef->m_entries[2].m_angle;
        limits.m_08 = -90.0f;
        limits.m_0c = 90.0f;
        return limits;
    case 5:
        limits.m_00 = pDef->m_entries[0].m_angle;
        limits.m_04 = pDef->m_entries[4].m_angle;
        limits.m_08 = -90.0f;
        limits.m_0c = 90.0f;
        return limits;
    case 9:
        limits.m_00 = pDef->m_entries[0].m_angle;
        limits.m_04 = pDef->m_entries[2].m_angle;
        limits.m_08 = pDef->m_70;
        limits.m_0c = pDef->m_78;
        return limits;
    }
    RECON_ASSERTF(false, "false", GESTURE_UTIL_FILE, "GetGestureAngleLimits", 0xae,
                  "Unexpected gesture encountered.");
    limits.m_00 = 0.0f;
    limits.m_04 = 0.0f;
    limits.m_08 = 0.0f;
    limits.m_0c = 0.0f;
    return limits;
}

// @func 0x0027ee60
// INFERRED: gesture direction for the target id 0xe83a8507 (other ids: the invalid default).
// With an aim record whose +0x50 is set: the Z axis of aim rotation * (weapon locator rotation
// relative to the weapon's world rotation; identity without a weapon).  Otherwise the weapon
// locator's Z axis expressed in pLoc's rotation space.
Unk_GestureOptDir sub_027ee60(const Unk_GestureTargetInfo* pInfo, Process* pObj, const Locator* pLoc,
                              const Unk_GestureAim* pAim)
{
    static Unk_GestureOptDir s_invalid;
    const Process* pChar = sub_07be6b0(pObj);
    if (pInfo->m_80 == 0xe83a8507) {
        if (pAim && pAim->m_50) {
            __m128 q = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
            if (pChar) {
                void* pWeapon = UNK_VSLOT(Unk_GetWeaponFn, pChar, 0x718)(pChar);
                if (pWeapon) {
                    Locator loc;
                    UNK_VSLOT(Unk_GetLocatorFn, pWeapon, 0x728)(&loc, pWeapon);
                    Locator ws = ((NdGameObject*)pWeapon)->m_boundFrame.GetLocatorWs();
                    q = UnkQ_Mul(UnkQ_Conj(ws.m_rot.m), loc.m_rot.m);
                }
            }
            Unk_GestureOptDir r;
            r.m_valid = true;
            r.m_dir = Unk_QuatAxisZ(UnkQ_Mul(pAim->m_70.m, q));
            return r;
        }
        if (pChar) {
            void* pWeapon = UNK_VSLOT(Unk_GetWeaponFn, pChar, 0x718)(pChar);
            if (pWeapon) {
                Locator loc;
                UNK_VSLOT(Unk_GetLocatorFn, pWeapon, 0x728)(&loc, pWeapon);
                Unk_GestureOptDir r;
                r.m_valid = true;
                r.m_dir = UnkQ_InvRotate(pLoc->m_rot.m, Unk_QuatAxisZ(loc.m_rot.m));
                return r;
            }
        }
    }
    return s_invalid;
}

// @func 0x0027f190
// INFERRED: object-space locator of the gesture's reference joint (0xada8e344 for target id
// 0xa399fa92, 0xe21b3ec8 for 0xe83a8507) evaluated on pInst; m_valid false otherwise.
Unk_GestureJointLoc sub_027f190(const Unk_GestureTargetInfo* pInfo, const Unk_AnimStateInstance* pInst)
{
    Unk_GestureJointLoc r;
    // UNRESOLVED: the type of the second word; the joint id sits in an 8-byte slot [V 0x27f1c1].
    struct { U32 value; U32 unk; } jointId;
    U32 id = 0xada8e344;
    if (pInfo->m_80 != 0xa399fa92) {
        id = 0xe21b3ec8;
        if (pInfo->m_80 != 0xe83a8507) {
            r.m_valid = false;
            return r;
        }
    }
    jointId.value = id;
    Unk_AnimJointSqt sqt;
    bool ok = false;
    if (sub_09b6a50(pInst, &jointId.value, 1, &sqt, false, NULL, false)) {
        r.m_loc.m_pos = sqt.m_trans;
        r.m_loc.m_rot = sqt.m_rot;
        ok = true;
    }
    r.m_valid = ok;
    return r;
}

// @func 0x0027f220
// INFERRED: the same joint locator evaluated on the current instance of pLayer.
Unk_GestureOptLocator sub_027f220(const Unk_GestureTargetInfo* pInfo, const Unk_AnimStateLayer* pLayer)
{
    Unk_GestureOptLocator r;
    const Unk_AnimStateInstance* pInst = sub_09fbd30(pLayer);
    if (pInst) {
        // UNRESOLVED: the type of the second word; the joint id sits in an 8-byte slot [V 0x27f25e].
        struct { U32 value; U32 unk; } jointId;
        U32 id = 0xada8e344;
        if (pInfo->m_80 != 0xa399fa92) {
            id = 0xe21b3ec8;
            if (pInfo->m_80 != 0xe83a8507)
                goto none;
        }
        jointId.value = id;
        Unk_AnimJointSqt sqt;
        if (sub_09b6a50(pInst, &jointId.value, 1, &sqt, false, NULL, false)) {
            r.m_valid = true;
            r.m_loc.m_pos = sqt.m_trans;
            r.m_loc.m_rot = sqt.m_rot;
            return r;
        }
    }
none:
    r.m_valid = false;
    return r;
}

// @func 0x0027f2c0
// INFERRED: position of the gesture target in pObj's space, by target id:
//   0x6cc50261, 0xe83a8507  nav character's slot 0x9a8 position, relative to pObj's parent-space
//                           locator (BoundFrame m_loc, not the world locator);
//   0xa399fa92              nav character locator (sub_086bdf0), else player attach point
//                           0x9c4fb3b0, else joint 0x12249e7c, relative to the world locator;
//   other                   nav character locator, else player attach point 0x4f62cd9d.
// Zero when nothing applies.
Unk_Vec4 sub_027f2c0(const Unk_GestureTargetInfo* pInfo, NdGameObject* pObj)
{
    __m128 d;
    __m128 q;
    switch (pInfo->m_80) {
    case 0x6cc50261: {
        NdGameObject* pNav = sub_0866f70(pObj);
        if (pNav == NULL)
            return Unk_Vec4(_mm_setzero_ps());
        Unk_Vec4 pos;
        UNK_VSLOT(Unk_GetPosFn, pNav, 0x9a8)(&pos, pNav);
        d = _mm_sub_ps(pos.m, pObj->m_boundFrame.m_loc.m_pos.m);
        q = pObj->m_boundFrame.m_loc.m_rot.m;
        break;
    }
    case 0xe83a8507: {
        NdGameObject* pNav = sub_0866f70(pObj);
        if (pNav == NULL)
            return Unk_Vec4(_mm_setzero_ps());
        Unk_Vec4 pos;
        UNK_VSLOT(Unk_GetPosFn, pNav, 0x9a8)(&pos, pNav);
        d = _mm_sub_ps(pos.m, pObj->m_boundFrame.m_loc.m_pos.m);
        q = pObj->m_boundFrame.m_loc.m_rot.m;
        break;
    }
    case 0xa399fa92: {
        if (NdGameObject* pNav = sub_0866f70(pObj)) {
            Locator ws = pObj->m_boundFrame.GetLocatorWs();
            Locator loc = sub_086bdf0(pNav);
            d = _mm_sub_ps(loc.m_pos.m, ws.m_pos.m);
            q = ws.m_rot.m;
        } else if (NdGameObject* pPlayer = (NdGameObject*)sub_049c990(pObj)) {
            U8 index = FindPointIndexById((const Unk_AttachSystem*)sub_07e3df0(pPlayer), 0x9c4fb3b0);
            Locator ws = pObj->m_boundFrame.GetLocatorWs();
            Locator loc = GetLocator(sub_07e3df0(pPlayer), index);
            d = _mm_sub_ps(loc.m_pos.m, ws.m_pos.m);
            q = ws.m_rot.m;
        } else {
            I32 joint = sub_07e00e0(pObj, 0x12249e7c);
            if (joint < 0)
                return Unk_Vec4(_mm_setzero_ps());
            void* pJoints = sub_09f88d0(sub_07dcc00((Process*)pObj));
            Locator ws = pObj->m_boundFrame.GetLocatorWs();
            d = _mm_sub_ps(sub_09f6a80(pJoints, joint)->m_pos.m, ws.m_pos.m);
            q = ws.m_rot.m;
        }
        break;
    }
    default: {
        if (NdGameObject* pNav = sub_0866f70(pObj)) {
            Locator ws = pObj->m_boundFrame.GetLocatorWs();
            Locator loc = sub_086bdf0(pNav);
            d = _mm_sub_ps(loc.m_pos.m, ws.m_pos.m);
            q = ws.m_rot.m;
        } else {
            NdGameObject* pPlayer = (NdGameObject*)sub_049c990(pObj);
            if (pPlayer == NULL)
                return Unk_Vec4(_mm_setzero_ps());
            U8 index = FindPointIndexById((const Unk_AttachSystem*)sub_07e3df0(pPlayer), 0x4f62cd9d);
            Locator ws = pObj->m_boundFrame.GetLocatorWs();
            Locator loc = GetLocator(sub_07e3df0(pPlayer), index);
            d = _mm_sub_ps(loc.m_pos.m, ws.m_pos.m);
            q = ws.m_rot.m;
        }
        break;
    }
    }
    return Unk_Vec4(UnkQ_InvRotate(q, d));
}

// @func 0x0027f5c0
// INFERRED: child A of a blend node (NULL when pNode is not a blend node).
Unk_AnimSnapshotNode* sub_027f5c0(Unk_AnimSnapshotNode* pNode, Unk_AnimStateSnapshot* pSnap)
{
    if (const Unk_AnimSnapshotNodeBlend* pBlend = sub_09c9b40(pNode))
        return pSnap->GetNodeByIndex(pBlend->m_childA);
    return NULL;
}

// @func 0x0027f5f0
// INFERRED: child B of a blend node.
Unk_AnimSnapshotNode* sub_027f5f0(Unk_AnimSnapshotNode* pNode, Unk_AnimStateSnapshot* pSnap)
{
    if (const Unk_AnimSnapshotNodeBlend* pBlend = sub_09c9b40(pNode))
        return pSnap->GetNodeByIndex(pBlend->m_childB);
    return NULL;
}

// @func 0x0027f620
// Deref [N: assert function].  Node `which` of a gesture blend tree: 0 = A, 1 = B.A, 2 = B.B.
Unk_AnimSnapshotNode* Deref(Unk_AnimSnapshotNode* pNode, I32 which, Unk_AnimStateSnapshot* pSnap)
{
    switch (which) {
    case 0:
        return sub_027f5c0(pNode, pSnap);
    case 1:
        return sub_027f5c0(sub_027f5f0(pNode, pSnap), pSnap);
    case 2:
        return sub_027f5f0(sub_027f5f0(pNode, pSnap), pSnap);
    }
    RECON_ASSERT(false, "false", GESTURE_UTIL_FILE, "Deref", 0x189);
    return pNode;
}

// @func 0x0027f6f0
// INFERRED: name id of the 9-entry gesture whose animation grid matches the 3x3 blend tree under
// the query node (Deref(Deref(node, row), column)); 0 when the node is NULL or nothing matches.
// Grid cells whose node is not an anim node are left uninitialised (as in the original).
U32 sub_027f6f0(const Unk_GestureQuery* pQuery, Unk_AnimStateSnapshot* pSnap)
{
    if (pQuery->m_pNode == NULL)
        return 0;
    U32 grid[3][3];
    for (U64 row = 0; row < 3; row++) {
        for (I32 col = 0; col < 3; col++) {
            const Unk_GestureAnimNode* pAnim = (const Unk_GestureAnimNode*)sub_09d96f0(
                Deref(Deref(pQuery->m_pNode, (I32)row, pSnap), col, pSnap));
            if (pAnim)
                grid[row][col] = pAnim->m_2c;
        }
    }
    return sub_027f820(&grid[0][0]);
}

// @func 0x0027f820
// INFERRED: walk the gesture symbols of both modules for one matching the 9 animation ids.
U32 sub_027f820(const U32* pGrid)
{
    Unk_GestureMatchCtx ctx;
    ctx.m_pGrid = pGrid;
    ctx.m_result = 0;
    sub_0bbf910(sub_027f9b0, kGestureModuleA, &ctx);
    if (ctx.m_result != 0)
        return ctx.m_result;
    sub_0bbf910(sub_027f9b0, kGestureModuleB, &ctx);
    return ctx.m_result;
}

// @func 0x0027f870
// INFERRED: sub_027f8a0 from the snapshot's root node.
Unk_GestureBlendHit sub_027f870(Unk_AnimStateSnapshot* pSnap)
{
    return sub_027f8a0(pSnap->GetNodeByIndex(pSnap->m_rootIndex), pSnap, NULL, NULL);
}

// @func 0x0027f8a0
// INFERRED: depth-first search (child A first) for a blend node with flag 0x80; returns it with
// the anim id of the A sibling handed down (pAnimNode) and the parent blend's m_blend.
Unk_GestureBlendHit sub_027f8a0(Unk_AnimSnapshotNode* pNode, Unk_AnimStateSnapshot* pSnap,
                                const void* pAnimNode, const Unk_AnimSnapshotNodeBlend* pParent)
{
    Unk_GestureBlendHit hit;
    const Unk_AnimSnapshotNodeBlend* pBlend = sub_09c9b40(pNode);
    if (pBlend == NULL) {
        hit.m_pNode = NULL;
        hit.m_animId = 0;
        hit.m_blend = 0.0f;
        return hit;
    }
    if (pBlend->m_flags & 0x80) {
        hit.m_pNode = pNode;
        hit.m_animId = pAnimNode ? ((const Unk_GestureAnimNode*)pAnimNode)->m_2c : 0;
        hit.m_blend = pParent ? pParent->m_blend : 0.0f;
        return hit;
    }
    hit = sub_027f8a0(sub_027f5c0(pNode, pSnap), pSnap, NULL, pBlend);
    if (hit.m_pNode == NULL) {
        Unk_AnimSnapshotNode* pB = sub_027f5f0(pNode, pSnap);
        hit = sub_027f8a0(pB, pSnap, sub_09d96f0(sub_027f5c0(pNode, pSnap)), pBlend);
    }
    return hit;
}

// @func 0x0027f9b0
// INFERRED: symbol-walk callback: a 9-entry gesture definition matches when all of its first
// animation ids, or all of its second ones, equal the grid; the walk keeps the last match.
void sub_027f9b0(void* pCtx, U32 nameId, U32 typeId, U64 value)
{
    Unk_GestureMatchCtx* pMatch = (Unk_GestureMatchCtx*)pCtx;
    const Unk_GestureDef* pDef = (const Unk_GestureDef*)value;
    if (typeId != kGestureSymbolType || pDef->m_kind != 9)
        return;
    bool diffA = false;
    bool diffB = false;
    for (I32 i = 0; i < 9; i++) {
        if (pDef->m_entries[i].m_animA != pMatch->m_pGrid[i])
            diffA = true;
        if (pDef->m_entries[i].m_animB != pMatch->m_pGrid[i])
            diffB = true;
    }
    if (!(diffA && diffB))
        pMatch->m_result = nameId;
}

// @func 0x0027fb20 sym=_ZN19Unk_GestureObserver5vf_10Ejjjmm21Unk_ScriptObserverArg
// INFERRED: a gesture symbol (type 0xaadf2adc) was imported: flag the gestures as changed.
void Unk_GestureObserver::vf_10(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e,
                                Unk_ScriptObserverArg arg)
{
    (void)a; (void)b; (void)d; (void)e; (void)arg;
    if (key == kGestureSymbolType)
        m_dirty = true;
}
