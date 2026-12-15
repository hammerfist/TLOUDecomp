// TU 592 (no source path; 0x5eb9e0..0x5ede71, 32 functions).  Reconstruction by o55-gunk-4.
//
// Why the path is unknown: no __FILE__ or other path string.  It sits after the path-less TU 591
// (the Player::Melee state) and before the rest of the t1ps4/src/game/player/melee directory run
// (TUs 575..596, e.g. process-melee-action.cpp TU 588) [I].
//
// Contents: free melee utilities on characters and their melee action (player slot +0x7f8, the
// process-melee-action.cpp process): joint-order tests, record float clamps, the melee DC table
// lookup, predicates on the action's records, the opponent of a character, the handles kept in
// the action's snapshot, and a difficulty damage scale.  Most take the process write lock
// (0xa76a80 / 0xa76c10) around the action.  Roles are [I] unless stated.
//
// Names: none (all placeholders).
#include <stddef.h>
#include <stdint.h>
#include "unk/leg-ik.h"
#include "unk/ndphys.h"

#include "unk/simd-vec.h"
#include "unk/process.h"          // Process, ProcessSnapshot, Unk_TypeRecordIsA, Unk_ProcessFromHandle
#include "unk/process-handle.h"   // Unk_ProcessHandle
#include "unk/bound-frame.h"      // Locator, UnkQ_InvRotate
#include "unk/game-object.h"      // NdGameObject, Character, g_1645f10, sub_0062a50, sub_07dcc00, sub_07be670
#include "unk/gamelib-script.h"   // sub_07e00e0, sub_09f6a80
#include "unk/anim-layer.h"       // sub_09f88d0, sub_09f99e0, sub_09dc500
#include "unk/script.h"           // LookupPointerOrDefault, sub_0bbdbf0
#include "unk/game-ai.h"          // g_15dfea8, g_156feb0, sub_04aac00, sub_04aac60
#include "unk/game-net.h"         // Unk_ScopedProcessWriteLock, g_15dee08, g_15d5d40, sub_03eb200, Unk_NetAttack
#include "unk/game-interactable.h"   // g_15198f8
#include "unk/gamelib-tasks.h"    // g_164a9c8
#include "unk/game-player.h"      // TU 592 / 588 declarations

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

// Is-a test of the type registry in the mask form compiled here: word (index >> 6) of the
// record's parent bits (+0x20) and-ed with 1 << index (index: class +0x14).  INFERRED helper
// (same test as Unk_TypeRecordIsA of unk/process.h) [V 0x5ec406..0x5ec42d, 0x5ed7b6..0x5ed7e0].
static inline U64 Unk_TypeMask(const void* pClass)
{
    const U64 index = *(const U32*)((const U8*)pClass + 0x14);
    return 1ull << index;
}
static inline U64 Unk_TypeWord(const void* pRecord, const void* pClass)
{
    const U64 index = *(const U32*)((const U8*)pClass + 0x14);
    return ((const U64*)((const U8*)pRecord + 0x20))[index >> 6];
}

// Handle {record, id} equal to the process's own handle.  INFERRED helper.
static inline bool Unk_IsHandleOf(Unk_ProcessHandleRec* pRec, U32 id, const Process* p)
{
    return pRec == p->m_pHandle && id == p->field_8c;
}

// @func 0x005ebde0
// Joint 0xf273a70c lies before joint 0xc00a46f7 along the object's local z: both joint
// positions (joint cache) are brought into the object's world locator and their z compared.
bool sub_05ebde0(NdGameObject* pObj)
{
    I32 ia = sub_07e00e0(pObj, 0xc00a46f7);
    I32 ib = sub_07e00e0(pObj, 0xf273a70c);
    __m128 a = sub_09f6a80(sub_09f88d0(sub_07dcc00(pObj)), ia)->m_pos.m;
    __m128 b = sub_09f6a80(sub_09f88d0(sub_07dcc00(pObj)), ib)->m_pos.m;
    Locator la = pObj->m_boundFrame.GetLocatorWs();
    a = UnkQ_InvRotate(la.m_rot.m, _mm_sub_ps(a, la.m_pos.m));
    Locator lb = pObj->m_boundFrame.GetLocatorWs();
    b = UnkQ_InvRotate(lb.m_rot.m, _mm_sub_ps(b, lb.m_pos.m));
    return UnkV_AllTrue(_mm_cmplt_ps(UnkV_Splat2(b), UnkV_Splat2(a)));
}

// @func 0x005ebf70
// Mode 2: b; mode 1: !b; otherwise false.
bool sub_05ebf70(int mode, bool b)
{
    if (mode == 2)
        return b;
    if (mode == 1)
        return !b;
    return false;
}

// @func 0x005ebf90
bool sub_05ebf90(int mode, NdGameObject* pObj)
{
    return sub_05ebf70(mode, sub_05ebde0(pObj));
}

// @func 0x005ec140
// Without the record's byte +0x25 the default; else sub_05ebf90 with the record's mode (+3).
// (The original inlines sub_05ebf90 / sub_05ebde0 here; clang 3.8.1 keeps the call.)
bool sub_05ec140(bool def, const uint8_t* pRec, NdGameObject* pObj)
{
    if (!pRec[0x25])
        return def;
    return sub_05ebf90(pRec[3], pObj);
}

// @func 0x005ec300
// a raised to the record object's (+0x10) sub_05d2340(b) when its byte +4 has bit 1.
float sub_05ec300(const uint8_t* pRec, float a, float b)
{
    void* p = *(void* const*)(pRec + 0x10);
    if (p != NULL && (((const uint8_t*)p)[4] & 2)) {
        float r = sub_05d2340(p, b);
        return a > r ? a : r;
    }
    return a;
}

// @func 0x005ec340
// a lowered to the record object's (+0x10) sub_05d23c0(a) when its byte +4 is set.
float sub_05ec340(const uint8_t* pRec, float a)
{
    void* p = *(void* const*)(pRec + 0x10);
    if (p != NULL && ((const uint8_t*)p)[4]) {
        float r = sub_05d23c0(p, a);
        return a < r ? a : r;
    }
    return a;
}

// @func 0x005ec380
// (f / 30) divided by the sub_09dc500 value of the object's animation animId.
float sub_05ec380(NdGameObject* pObj, uint32_t animId, float f)
{
    Unk_9f99e0_Entry* pAnim = sub_09f99e0(sub_07dcc00(pObj), animId);
    f = f / 30.0f;
    return f / sub_09dc500(pAnim);
}

// @func 0x005ec3d0
// Melee DC table id: 0x63fc7097 in a network game when sub_03eb200 fails or both processes are
// of the g_15dfea8 type; 0x8d5064db otherwise.
StringId32 sub_05ec3d0(Process* a, Process* b)
{
    if (Unk_NetIsNetGame()) {
        if (!sub_03eb200(g_15d5d40))
            return 0x63fc7097;
        if (a != NULL && b != NULL && (Unk_TypeWord(a->field_38, g_15dfea8) & Unk_TypeMask(g_15dfea8)) &&
            (Unk_TypeWord(b->field_38, g_15dfea8) & Unk_TypeMask(g_15dfea8)))
            return 0x63fc7097;
    }
    return 0x8d5064db;
}

// @func 0x005ec450
// Entry id of the table sub_05ec3d0(a, b), falling back to the global lookup of id.
const void* sub_05ec450(StringId32 id, Process* a, Process* b)
{
    const Unk_DcHashTable* pTable = (const Unk_DcHashTable*)LookupPointerOrDefault(sub_05ec3d0(a, b), NULL);
    if (pTable != NULL) {
        const void* p = sub_0bbdbf0(pTable, id);
        if (p != NULL)
            return p;
    }
    return LookupPointerOrDefault(id, NULL);
}

// @func 0x005ec6e0
// NULL: true.  False when vf_110(0x3dd315c) answers true with its flag set; otherwise the
// answer of event 0xbb73ab79 sent to p (true unless a bool false comes back).
bool sub_05ec6e0(Process* p)
{
    if (p == NULL)
        return true;
    bool flag = false;
    if (UNK_VCALL(bool, p, 0x110, StringId32, bool*)(p, 0x3dd315c, &flag) && flag)
        return false;
    Unk_BoxedValue ret, p0, p1, p2, p3;
    p0.m_type = 0;
    p1.m_type = 0;
    p2.m_type = 0;
    p3.m_type = 0;
    p0.m_value = 0;
    p1.m_value = 0;
    p2.m_value = 0;
    p3.m_value = 0;
    sub_0a71ca0(&ret, NULL, 0, 0xbb73ab79, p->m_pHandle, p->field_8c, &p0, &p1, &p2, &p3);
    return ret.m_type == 0 || *(const U8*)&ret.m_value != 0;
}

// @func 0x005ec7c0
// 0..4 -> 1, 2, 4, 8, 16; anything else 1.
uint8_t sub_05ec7c0(uint32_t kind)
{
    switch (kind) {
    case 0: return 1;
    case 1: return 2;
    case 2: return 4;
    case 3: return 8;
    case 4: return 16;
    default: return 1;
    }
}

// @func 0x005ec7f0
// sub_05ec7c0 of byte +5 of the record of p's melee control (1 without one).
uint8_t sub_05ec7f0(Process* p)
{
    uint8_t r = 1;
    if (p != NULL) {
        Unk_ScopedProcessWriteLock lock("", 0, "");
        r = 1;
        void* pAction = UNK_VCALL(void*, p, 0x7f8)(p);
        if (pAction != NULL) {
            Unk_14c4430* pControl = sub_05e17c0(pAction, p);
            if (pControl != NULL) {
                const uint8_t* pRec = pControl->sub_05b3160();
                if (pRec != NULL)
                    r = sub_05ec7c0(pRec[5]);
            }
        }
    }
    return r;
}

// @func 0x005ec880
// True when slot +0x40 or +0x48 of the vf_e0 object of (+0x610 -> +8 -> +0x18) holds; else
// bit 5 of byte +0x18 of the melee action's record (false without an action).
bool sub_05ec880(Character* p)
{
    if (p == NULL)
        return false;
    Unk_ScopedProcessWriteLock lock("", 0, "");
    bool r = true;
    void* q = UNK_AT(void*, UNK_AT(void*, UNK_AT(void*, p, 0x610), 8), 0x18);
    void* o = UNK_VCALL(void*, q, 0xe0)(q);
    if (!UNK_VCALL(bool, o, 0x40)(o)) {
        q = UNK_AT(void*, UNK_AT(void*, UNK_AT(void*, p, 0x610), 8), 0x18);
        o = UNK_VCALL(void*, q, 0xe0)(q);
        if (!UNK_VCALL(bool, o, 0x48)(o)) {
            if (UNK_VCALL(void*, p, 0x7f8)(p) != NULL)
                r = (sub_05d4110((Process*)UNK_VCALL(void*, p, 0x7f8)(p))[0x18] & 0x20) != 0;
            else
                r = false;
        }
    }
    return r;
}

// @func 0x005ec950
// Entry of the list at +0x40 ({entries, U32 count}) whose 32-bit word before it equals id.
void* sub_05ec950(void* pObj, uint32_t id)
{
    void** pList = UNK_AT(void**, pObj, 0x40);
    if (pList == NULL)
        return NULL;
    uint32_t count = *(const uint32_t*)((U8*)pList + 8);
    void** pEntries = (void**)pList[0];
    for (void** it = pEntries, **end = pEntries + count; it != end; ++it) {
        void* p = *it;
        if (((const uint32_t*)p)[-1] == id)
            return p;
    }
    return NULL;
}

// @func 0x005ecfe0
// When the vf_800 handle is live: sub_05b3820 on the control sub_05d5290 of the melee action.
void sub_05ecfe0(Character* p)
{
    if (p == NULL)
        return;
    Unk_ProcessHandle h = UNK_VCALL(Unk_ProcessHandle, p, 0x800)(p);
    if (h.m_pRec == NULL || h.m_id == 0 || h.m_pRec->m_pProcess == NULL ||
        h.m_pRec->m_pProcess->field_8c != h.m_id)
        return;
    Unk_ScopedProcessWriteLock lock("", 0, "");
    void* pAction = UNK_VCALL(void*, p, 0x7f8)(p);
    Unk_14c4430* pControl = (Unk_14c4430*)sub_05d5290((Process*)pAction, p);
    if (pControl != NULL)
        pControl->sub_05b3820();
}

// @func 0x005ed060
// The vf_e0 object of (+0x610 -> +8 -> +0x18): its slot +0xb8 when slot +0xb0(pOther) holds,
// else p's slot +0xd70(pOther).
int32_t sub_05ed060(Character* p, Process* pOther)
{
    void* q = UNK_AT(void*, UNK_AT(void*, UNK_AT(void*, p, 0x610), 8), 0x18);
    void* o = UNK_VCALL(void*, q, 0xe0)(q);
    if (UNK_VCALL(bool, o, 0xb0, Process*)(o, pOther))
        return UNK_VCALL(int32_t, o, 0xb8)(o);
    return UNK_VCALL(int32_t, p, 0xd70, Process*)(p, pOther);
}

// @func 0x005ed0d0
// The opponent of p: the other character of its melee action; without an action, the
// character of slot +0x78 of the player's +0x1178 object, or the horse (sub_06682d0) when
// sub_04a0870 holds.  NULL when it is pExclude.
Character* sub_05ed0d0(Process* pExclude, Process* p)
{
    Character* r = NULL;
    if (p != NULL) {
        Unk_ScopedProcessWriteLock lock("", 0, "");
        void* pAction = UNK_VCALL(void*, p, 0x7f8)(p);
        if (pAction != NULL) {
            if ((Process*)sub_05d51c0(pAction) == p) {
                r = sub_05d51e0(pAction);
            } else {
                r = sub_05d51c0(pAction);
                if (r == NULL) {
                    r = NULL;
                    if ((Process*)sub_05d51e0(pAction) == p)
                        r = sub_05d51a0(pAction);
                }
            }
        } else {
            Process* pPlayer = sub_049c990(p);
            r = NULL;
            if (pPlayer != NULL) {
                void* o = UNK_AT(void*, pPlayer, 0x1178);
                r = (Character*)sub_07be670(UNK_VCALL(Process*, o, 0x78)(o));
                if (r == NULL) {
                    r = NULL;
                    if (sub_04a0870(pPlayer))
                        r = (Character*)sub_06682d0(sub_04af130(pPlayer), 1);
                }
            }
        }
    }
    return (Process*)r != pExclude ? r : NULL;
}

// Melee action snapshot (the vf_800 process's ProcessSnapshot of class sub_05e3330): handle
// pairs at +0x58 / +0x68 (the two characters [I]) and +0x78 / +0x88.  [V 0x5ed7f0, 0x5ed904]
static inline ProcessSnapshot* Unk_MeleeSnapshotOf(Process* q)
{
    if (q->field_80 == NULL || !sub_0a73a90((const ProcessSnapshot*)q->field_80))
        return NULL;
    const void* pClass = sub_05e3330();
    ProcessSnapshot* s = (ProcessSnapshot*)q->field_80;
    const U64 mask = Unk_TypeMask(pClass);
    if (s == NULL || !(Unk_TypeWord(s->m_pTypeRecord, pClass) & mask))
        return NULL;
    return s;
}

// @func 0x005ed730
// From the snapshot of p's vf_800 process: the handle of the other character ({NULL, 0} when p
// is neither).
Unk_ProcessHandle sub_05ed730(Process* p)
{
    Unk_ProcessHandle r;
    r.m_pRec = NULL;
    r.m_id = 0;
    Unk_ProcessHandle h = UNK_VCALL(Unk_ProcessHandle, p, 0x800)(p);
    if (h.m_pRec == NULL || h.m_id == 0)
        return r;
    Process* q = h.m_pRec->m_pProcess;
    if (q == NULL || q->field_8c != h.m_id)
        return r;
    ProcessSnapshot* s = Unk_MeleeSnapshotOf(q);
    if (s == NULL)
        return r;
    Unk_ProcessHandle a, b;
    a.m_pRec = UNK_AT(Unk_ProcessHandleRec*, s, 0x58);
    a.m_id = UNK_AT(U32, s, 0x60);
    b.m_pRec = UNK_AT(Unk_ProcessHandleRec*, s, 0x68);
    b.m_id = UNK_AT(U32, s, 0x70);
    if (Unk_IsHandleOf(a.m_pRec, a.m_id, p))
        return b;
    if (Unk_IsHandleOf(b.m_pRec, b.m_id, p))
        return a;
    return r;
}

// @func 0x005ed840
// sub_05ed730 when its process is live; else the snapshot's +0x78 / +0x88 handle of p's side;
// else sub_04aac00(0) when the sub_04aac60(0) snapshot's handle (+0x178) is p's.
Unk_ProcessHandle sub_05ed840(Process* p)
{
    Unk_ProcessHandle h = sub_05ed730(p);
    if (h.m_pRec && h.m_id && h.m_pRec->m_pProcess && h.m_pRec->m_pProcess->field_8c == h.m_id)
        return h;
    Unk_ProcessHandle a = UNK_VCALL(Unk_ProcessHandle, p, 0x800)(p);
    if (a.m_pRec && a.m_id && a.m_pRec->m_pProcess && a.m_pRec->m_pProcess->field_8c == a.m_id) {
        ProcessSnapshot* s = Unk_MeleeSnapshotOf(a.m_pRec->m_pProcess);
        if (s != NULL) {
            if (Unk_IsHandleOf(UNK_AT(Unk_ProcessHandleRec*, s, 0x58), UNK_AT(U32, s, 0x60), p)) {
                h.m_pRec = UNK_AT(Unk_ProcessHandleRec*, s, 0x78);
                h.m_id = UNK_AT(U32, s, 0x80);
            } else if (Unk_IsHandleOf(UNK_AT(Unk_ProcessHandleRec*, s, 0x68), UNK_AT(U32, s, 0x70), p)) {
                h.m_pRec = UNK_AT(Unk_ProcessHandleRec*, s, 0x88);
                h.m_id = UNK_AT(U32, s, 0x90);
            }
            return h;
        }
    }
    const NdGameObjectSnapshot* g = sub_04aac60(0);
    if (g != NULL && Unk_IsHandleOf(UNK_AT(Unk_ProcessHandleRec*, g, 0x178), UNK_AT(U32, g, 0x180), p))
        return sub_04aac00(0);
    return h;
}

// @func 0x005ed970
// p is the second character (sub_05d51e0) of its melee action and the record's byte +0x1a has
// bit 6.
bool sub_05ed970(Process* p)
{
    if (p == NULL)
        return false;
    {
        Unk_ScopedProcessWriteLock lock("", 0, "");
        void* pAction = UNK_VCALL(void*, p, 0x7f8)(p);
        if (pAction != NULL && (Process*)sub_05d51e0(pAction) == p &&
            (sub_05d4110((Process*)pAction)[0x1a] & 0x40))
            return true;
    }
    return false;
}

// @func 0x005ed9f0
// As sub_05ed970 with bit 0 of byte +0x1c.
bool sub_05ed9f0(Process* p)
{
    if (p == NULL)
        return false;
    {
        Unk_ScopedProcessWriteLock lock("", 0, "");
        void* pAction = UNK_VCALL(void*, p, 0x7f8)(p);
        if (pAction != NULL && (Process*)sub_05d51e0(pAction) == p &&
            (sub_05d4110((Process*)pAction)[0x1c] & 1))
            return true;
    }
    return false;
}

// @func 0x005eda70
// Attack kind 1 whose id pair (+0x880) is the melee action's (+0x3b0).
bool sub_05eda70(Character* pPlayer, Unk_NetAttack* pAttack)
{
    if (pAttack == NULL)
        return false;
    if (pAttack->m_kind != 1 || pPlayer == NULL)
        return false;
    {
        Unk_ScopedProcessWriteLock lock("", 0, "");
        void* pAction = UNK_VCALL(void*, pPlayer, 0x7f8)(pPlayer);
        if (pAction != NULL &&
            sub_05e3010((const uint32_t*)((U8*)pAction + 0x3b0), (const uint32_t*)((U8*)pAttack + 0x880)))
            return true;
    }
    return false;
}

// @func 0x005edb00
// As sub_05eda70 without the kind test.
bool sub_05edb00(NetCharacter* p, Unk_NetAttack* pAttack)
{
    if (p == NULL || pAttack == NULL)
        return false;
    {
        Unk_ScopedProcessWriteLock lock("", 0, "");
        void* pAction = UNK_VCALL(void*, p, 0x7f8)(p);
        if (pAction != NULL &&
            sub_05e3010((const uint32_t*)((U8*)pAction + 0x3b0), (const uint32_t*)((U8*)pAttack + 0x880)))
            return true;
    }
    return false;
}

// @func 0x005edb80
// In the vf_820 record (ids at +0, values at +0x80, count at +0x100): the value of id
// 0xb5ffb05a is 1.
bool sub_05edb80(Process* p)
{
    const U8* pRec = UNK_VCALL(const U8*, p, 0x820)(p);
    bool r = false;
    if (pRec != NULL) {
        uint32_t count = *(const uint32_t*)(pRec + 0x100);
        for (uint32_t i = 0; i < count; i++) {
            if (((const uint32_t*)pRec)[i] == 0xb5ffb05a) {
                r = ((const uint32_t*)(pRec + 0x80))[i] == 1;
                break;
            }
        }
    }
    return r;
}

// @func 0x005edbe0
// The melee status id is set and is not p's user id.
bool sub_05edbe0(Process* p)
{
    Unk_MeleeStatus status;
    sub_05ed1d0(p, &status);
    if (status.field_00 == 0)
        return false;
    return status.field_00 != p->field_a8;
}

// @func 0x005edc10
// sub_05e2ec0 on p's melee action (false without one).
bool sub_05edc10(Character* pPlayer)
{
    if (pPlayer == NULL)
        return false;
    bool r = false;
    Unk_ScopedProcessWriteLock lock("", 0, "");
    void* pAction = UNK_VCALL(void*, pPlayer, 0x7f8)(pPlayer);
    if (pAction != NULL)
        r = sub_05e2ec0(pAction, pPlayer);
    return r;
}

// @func 0x005edc80
// Damage dealt to a non-friendly NPC, scaled by the difficulty settings' float +0x38 and, while
// the task graph's process has bit 3 of (+0xc8)->+0x8c, by the entry of the float table +0x60
// for the difficulty index (1.0 otherwise).
int32_t sub_05edc80(Process* p, int32_t damage)
{
    if (p == NULL || !Unk_TypeRecordIsA(p->field_38, g_156feb0))
        return damage;
    if (g_1645f10.sub_07ce520(((NdGameObject*)p)->field_178, sub_0062a50()))
        return damage;
    const U8* pDc = g_15198f8.sub_0072830();
    if (pDc == NULL)
        return damage;
    float scale = *(const float*)(pDc + 0x38);
    float f = 1.0f;
    if (sub_0072e80(&g_15198f8) > 0) {
        Process* q = Unk_ProcessFromHandle(g_164a9c8.m_pRec, g_164a9c8.m_id);
        if (q != NULL) {
            const U8* pInfo = UNK_AT(const U8*, q, 0xc8);
            if (pInfo != NULL && (pInfo[0x8c] & 8)) {
                const U8* pDc2 = g_15198f8.sub_0072830();
                if (pDc2 == NULL) {
                    f = 1.0f;
                } else {
                    const float* pTable = *(const float* const*)(pDc2 + 0x60);
                    f = 1.0f;
                    if (pTable != NULL) {
                        float v = sub_0072e80(&g_15198f8) > 0 ? pTable[0] : 1.0f;
                        if (sub_0072e80(&g_15198f8) >= 2)
                            v = pTable[1];
                        f = v;
                        if (sub_0072e80(&g_15198f8) >= 3)
                            f = pTable[2];
                    }
                }
            }
        }
    }
    return (int32_t)((float)damage * (f * scale));
}

// @func 0x005eb9e0
void sub_05eb9e0(BoundFrame* frame, BoundFrame* other, const Unk_Vec4& pivot, const Unk_Vec4& axis)
{
    __m128 a = frame->GetLocatorWs().m_pos.m - pivot.m;
    __m128 b = other->GetLocatorWs().m_pos.m - pivot.m;
    if (UnkV_Dot3(a - b, axis.m)[0] < 0)
        return;
    a *= UnkV_RsqrtNR(UnkV_Dot3(a, a));
    b *= UnkV_RsqrtNR(UnkV_Dot3(b, b));
    float dot = UnkV_Dot3(a, b)[0];
    __m128 rotation = _mm_setr_ps(0, 0, 0, 1);
    if (dot < 0.999999f) {
        __m128 cross = _mm_permute_ps(a * _mm_permute_ps(b, 9) - b * _mm_permute_ps(a, 9), 9);
        float length = UnkV_SafeSqrt(UnkV_Dot3(cross, cross))[0];
        if (length > 0.00001f) {
            float cos2 = 0.5f + 0.5f * dot;
            float sin2 = 0.5f - 0.5f * dot;
            float scale = (sin2 > 0 ? __builtin_sqrtf(sin2) : 0) / length;
            rotation = cross * _mm_set1_ps(scale);
            rotation[3] = cos2 > 0 ? __builtin_sqrtf(cos2) : 0;
        } else if (dot < 0) {
            rotation = _mm_setr_ps(0, 1, 0, 0);
        }
    }
    Locator loc = frame->GetLocatorWs();
    loc.m_pos = pivot.m + UnkQ_Rotate(rotation, loc.m_pos.m - pivot.m);
    loc.m_rot = UnkQ_Mul(rotation, loc.m_rot.m);
    frame->SetLocatorWs(loc);
}

// [V] Non-const overload of GetModifier, as in TU 595.
void* sub_0a0d160(void*, int) __asm__("_ZN18Unk_JointModifiers11GetModifierEi");

// @func 0x005ec500
float sub_05ec500(Process** objects, uint32_t count)
{
    // [I] Caller supplies a nonempty array of characters with leg IK.
    auto* ranges = (Unk_LegIkRange*)__builtin_alloca(count * sizeof(Unk_LegIkRange));
    for (uint32_t i = 0; i < count; ++i) {
        Process* p = objects[i];
        if (!p)
            continue;
        if (Unk_TypeRecordIsA(p->field_38, g_156feb0)) {
            void* mods = UNK_VCALL(void*, p, 0x308)(p);
            void* leg = sub_0a0d160(mods, 1);
            ranges[i] = sub_07f1860(UNK_VCALL(Unk_LegIkHeights, leg, 0x88)(leg));
            float offset = UNK_AT(float, p, 0x6a4);
            ranges[i].m_0 += offset;
            ranges[i].m_4 += offset;
            ranges[i].m_8 += offset;
        } else if (UNK_AT(U32, p, 0x30) == 0xa5a63e9b) {
            void* leg = UNK_AT(void*, p, 0x10b0);
            ranges[i] = sub_07f1860(UNK_VCALL(Unk_LegIkHeights, leg, 0xf0)(leg));
        }
    }
    float high = ranges[0].m_4;
    float sum = 0;
    for (uint32_t i = 0; i < count; ++i) {
        sum += ranges[i].m_8;
        if (ranges[i].m_4 > high)
            high = ranges[i].m_4;
    }
    float mean = sum / count;
    float result = mean > high ? mean : high;
    float last = ranges[count - 1].m_0;
    float cap = high < last ? high : last;
    return result < cap ? result : cap;
}

// @func 0x005ec990
void sub_05ec990(Unk_Aabb* box, const uint8_t* record, const Locator*, Process* actor)
{
    box->min = _mm_set1_ps(__FLT_MAX__);
    box->max = _mm_set1_ps(-__FLT_MAX__);
    auto* anim = sub_09f99e0(sub_07dcc00(actor), UNK_AT(U32, record, 8));
    if (!anim)
        return;
    void* channel = (void*)sub_09f2960(anim, 0xeb87513f);
    if (!channel || !*(uint16_t*)channel)
        return;
    // [V] The index starts at the last sample, then advances until the channel count.
    uint16_t i = *(uint16_t*)channel - 1;
    do {
        Unk_AnimJointXform xform;
        sub_09f27d0(channel, i, &xform);
        __m128 p = UnkQ_InvRotate(xform.m_rot.m, _mm_setzero_ps() - xform.m_trans.m);
        box->min = _mm_min_ps(box->min.m, p);
        box->max = _mm_max_ps(box->max.m, p);
    } while (++i < *(uint16_t*)channel);
}

// @func 0x005ecaf0
void sub_05ecaf0(Unk_Aabb* box, const uint8_t* record, const Locator* loc, Process* a, Process* b, Process* other)
{
    box->min = _mm_set1_ps(__FLT_MAX__);
    box->max = _mm_set1_ps(-__FLT_MAX__);
    auto merge = [&](int offset, Process* actor) {
        auto* entry = UNK_AT(const uint8_t*, record, offset);
        if (!entry)
            return;
        Unk_Aabb bounds;
        sub_05ec990(&bounds, entry, loc, actor);
        box->min = _mm_min_ps(box->min.m, bounds.min.m);
        box->max = _mm_max_ps(box->max.m, bounds.max.m);
    };
    merge(0x28, b);
    merge(0x20, a);
    merge(0x30, other);
}

Unk_TypeRecord* sub_07c27b0();

static inline ProcessSnapshot* Unk_MeleeLookup(Unk_ProcessHandle handle, bool action)
{
    if (!handle.m_pRec || !handle.m_id)
        return NULL;
    Process* p = handle.m_pRec->m_pProcess;
    if (!p || p->field_8c != handle.m_id)
        return NULL;
    if (action)
        return Unk_MeleeSnapshotOf(p);
    if (!p->field_80 || !sub_0a73a90((const ProcessSnapshot*)p->field_80))
        return NULL;
    const void* type = sub_07c27b0();
    auto* snapshot = (ProcessSnapshot*)p->field_80;
    if (snapshot && (Unk_TypeWord(snapshot->m_pTypeRecord, type) & Unk_TypeMask(type)))
        return snapshot;
    return NULL;
}

// @func 0x005ed1d0
void sub_05ed1d0(Process* p, Unk_MeleeStatus* pOut)
{
    pOut->field_00 = pOut->field_04 = pOut->field_08 = 0;
    if (!p)
        return;
    auto readId = [](Unk_ProcessHandle h) -> U32 {
        auto* s = Unk_MeleeLookup(h, false);
        return s ? UNK_AT(U32, s, 0x20) : 0;
    };
    auto action = UNK_VCALL(Unk_ProcessHandle, p, 0x800)(p);
    if (auto* snapshot = Unk_MeleeLookup(action, true)) {
        pOut->field_08 = UNK_AT(U32, snapshot, 0x98);
        pOut->field_0c = UNK_AT(U32, snapshot, 0x9c);
        pOut->field_04 = readId(UNK_AT(Unk_ProcessHandle, snapshot, 0x68));
        if (!pOut->field_04)
            pOut->field_04 = readId(UNK_AT(Unk_ProcessHandle, snapshot, 0x78));
        pOut->field_00 = readId(UNK_AT(Unk_ProcessHandle, snapshot, 0x58));
        if (!pOut->field_00)
            pOut->field_00 = readId(UNK_AT(Unk_ProcessHandle, snapshot, 0x88));
        return;
    }

    auto same = [](Unk_ProcessHandle a, Unk_ProcessHandle b) {
        return a.m_pRec == b.m_pRec && a.m_id == b.m_id;
    };
    Unk_ProcessHandle self = {UNK_AT(Unk_ProcessHandleRec*, p, 0x78), p->field_8c};
    auto* current = Unk_MeleeLookup(self, false);
    auto* manager = (Unk_CharacterManager*)g_1645d10;
    int count = manager->m_characterCount;
    for (int i = 0; i < count; ++i) {
        auto candidate = manager->GetCharacterHandle(i);
        if (same(candidate, self))
            continue;
        auto* other = Unk_MeleeLookup(candidate, false);
        if (!other)
            continue;
        auto handle = UNK_VCALL(Unk_ProcessHandle, other, 0x10)(other);
        auto* snapshot = Unk_MeleeLookup(handle, true);
        if (!snapshot || !same(UNK_AT(Unk_ProcessHandle, snapshot, 0x58), candidate))
            continue;
        if (same(UNK_AT(Unk_ProcessHandle, snapshot, 0x68), self) ||
            same(UNK_AT(Unk_ProcessHandle, snapshot, 0x78), self)) {
            pOut->field_08 = UNK_AT(U32, snapshot, 0x98);
            pOut->field_0c = UNK_AT(U32, snapshot, 0x9c);
            pOut->field_00 = UNK_AT(U32, other, 0x20);
            pOut->field_04 = UNK_AT(U32, current, 0x20);
            return;
        }
    }
}
