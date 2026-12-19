// t1ps4/src/game/ai/agent/body-manager.cpp (TU 110, 0xd8840..0xdab78, 23 functions; 23 here).
// Reconstruction by o55-gagt-1 and pending3.  Path from the assert file string; TryToStoreBody, RemoveAt,
// SaveCheckpoint, 'slot < kMaxStoredBodies', 'availableSlot < kMaxStoredBodies' and
// 'pBodyManagerState' from the assert text.
//
// The body manager keeps up to kMaxStoredBodies (10) dead bodies: each slot holds a pose
// description (a root rotation and position, 32 joint locators and a few ids), the level it
// belongs to, a storage priority (0xfe = free slot) and the handle of the body's process.
// When a slot is reused, the process it holds is flagged (+0x609) and killed.  A full manager
// reuses the slot farthest from the camera among those whose priority does not exceed the
// manager's own.  Class and member names are INFERRED (no type registration).
//
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"           // Process, Unk_ProcessFromHandle, sub_0a7f5c0
#include "unk/bound-frame.h"       // Locator, BoundFrame
#include "unk/simd-vec.h"          // Unk_Vec4, UnkV_HSum3
#include "unk/corelib-memory.h"    // sub_0c814f0
#include "unk/startup.h"           // g_1524a70, sub_0c84610, sub_0c84a70
#include "unk/level.h"             // Unk_GetLevelMgr, sub_079f680
#include "unk/camera.h"            // g_172db10
#include "unk/game-object.h"       // NdLocatableObject
#include "unk/game-ai.h"           // sub_0062a30, g_15761d0
#include "unk/ndphys.h"            // sub_08e4250, sub_08d26c0, sub_08d2e90

#define BODY_MANAGER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/agent/body-manager.cpp"

#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

inline void* operator new(size_t, void* p) noexcept { return p; }
// The memory-map id overload of operator new[] (0xc814f0). [I wrapper]
inline void* operator new[](size_t size, U32 memId) { return sub_0c814f0(size, memId); }

static const U32 kMaxStoredBodies = 10;   // [N assert text] value from the loops [V]
static const U8  kFreeSlot = 0xfe;        // priority of an empty slot [V]

// ---------------------------------------------------------------------------
// Layout.  Offsets [V] from the functions below; roles [I].
// ---------------------------------------------------------------------------

// Pose of a stored body (0x436 bytes of data; copied member by member).
struct Unk_BodyDesc
{
    Unk_Vec4 field_00;          // +0x000 (0,0,0,1): a rotation [I]
    Unk_Vec4 field_10;          // +0x010 position, w = 1
    Locator  m_joints[32];      // +0x020 joint locators (ragdoll, 0xd9be0)
    U8       field_420;         // +0x420
    U8       field_421;         // +0x421
    U32      field_424;         // +0x424 skeleton id input (GetSkeletonId, 0xd8c90)
    U32      field_428;         // +0x428
    U32      field_42c;         // +0x42c
    U32      field_430;         // +0x430
    bool     field_434;         // +0x434 sub_0062a30()
    U8       field_435;         // +0x435

    // Inlined in 0xd8850, 0xd8a70 and RemoveAt. [V]
    Unk_BodyDesc()
        : field_00(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f)),
          field_10(_mm_setzero_ps()),
          field_420(0),
          field_421(0),
          field_424(0),
          field_428(0),
          field_42c(0),
          field_430(0),
          field_434(sub_0062a30()),
          field_435(0)
    {
        field_10.m = _mm_blend_ps(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), field_10.m, 7);   // w = 1
        for (int i = 0; i < 32; i++)
            m_joints[i] = Locator(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    }
};

// One slot (0x470 bytes).
struct Unk_StoredBody
{
    Unk_BodyDesc      m_desc;       // +0x000
    U32               m_levelId;    // +0x440 level name id (sub_079f680); 0 when removed
    U32               field_444;    // +0x444 (compared by 0xd8a70)
    U8                m_priority;   // +0x448 kFreeSlot when empty
    Unk_ProcessHandle m_hProcess;   // +0x450 the body's process {rec, id}
    U8                field_460;    // +0x460 set by sub_00d9ec0

    Unk_StoredBody()
    {
        m_hProcess.m_pRec = NULL;
        m_hProcess.m_id = 0;
    }
};

// Argument of TryToStoreBody 0xd9100.
struct Unk_BodyStoreRequest
{
    Unk_BodyDesc m_desc;            // +0x000
    U8           pad_440[0x10];
    U32          m_levelId;         // +0x450
    U8           pad_454[8];
    I32          m_priority;        // +0x45c requested priority
};

class Unk_BodyManager
{
public:
    Unk_BodyManager();
    void Init();
    void Clear();
    U32  sub_00d8f00(U32 key) const;
    void RemoveAt(U32 slot);
    bool TryToStoreBody(const Unk_BodyStoreRequest* pReq);
    I32  GetAvailableSlot() const;
    bool sub_00d9be0(Process* pChar);
    void sub_00d9dd0(Process* pChar);
    void sub_00d9ec0(Process* pChar);
    void SetPriority(U8 priority);
    Process* sub_00d8a70(U32 id);
    bool TryToStoreBody(Process* pChar);
    U32 sub_00d9ff0(U32* out, U32 limit);
    void sub_00da2a0(U32 index, void* entry);
    void sub_00da370(const void* pEntry);
    void SaveCheckpoint(U8* data);
    void sub_00da730(const U8* pData);

    Unk_StoredBody* m_pSlots;     // +0x00 kMaxStoredBodies entries
    U8              m_priority;   // +0x08 10 after Init; at most 0xfd
    bool            m_enabled;    // +0x09 1 after Init
};

// Key/value table read by 0xd8f00 and 0xd8a70 (nothing in the image writes it: only the
// zero terminator is ever seen).  Size UNRESOLVED.
struct Unk_BodyKeyValue
{
    U32 m_key;
    U32 m_value;
};
// UNRESOLVED: the image reads it rip-relative (internal linkage), but a static that nothing
// writes is folded to zero by the compiler; it stays external so the lookups are kept.
Unk_BodyKeyValue g_1575568[1];

// Squared 3D distance (lane 0), as inlined in 0xd94c0 / 0xda210.
static inline float Unk_DistSqr3(__m128 a, __m128 b)
{
    __m128 d = _mm_sub_ps(a, b);
    return _mm_cvtss_f32(UnkV_HSum3P(_mm_mul_ps(d, d)));   // Q14: swapped-pair add order
}

// The process of a slot's handle, with the access hooks (inlined everywhere).
static inline Process* Unk_SlotProcess(const Unk_StoredBody& s)
{
    return Unk_ProcessFromHandle(s.m_hProcess);
}

// ===========================================================================

// @func 0x000d8840
// UNRESOLVED: stores 16 zero bytes at its argument (no callers or references).
void sub_00d8840(void* p)
{
    _mm_storeu_ps((float*)p, _mm_setzero_ps());
}

// @func 0x000d8850
// Allocates the slots (memory id 0x2f), empties them and enables storage at priority 10.
// Caller GameInitInternal.
void Unk_BodyManager::Init()
{
    m_pSlots = new (0x2fu) Unk_StoredBody[kMaxStoredBodies];
    Clear();
    m_priority = 10;
    m_enabled = true;
}

// @func 0x000d8950
// Kills every stored body's process (flagging it at +0x609 first) and empties every slot.
// Callers include $script::clear-harvested-bodies.
void Unk_BodyManager::Clear()
{
    if (m_pSlots == NULL)
        return;
    for (U32 i = 0; i < kMaxStoredBodies; i++) {
        Unk_StoredBody& slot = m_pSlots[i];   // the array pointer is read once per slot [V 0xd8980]
        Process* p = Unk_SlotProcess(slot);
        if (p) {
            UNK_AT(U8, p, 0x609) = 1;
            sub_0a7f5c0(slot.m_hProcess.m_pRec, slot.m_hProcess.m_id);
        }
        RemoveAt(i);
    }
}

// @func 0x000d8a50 sym=_ZN15Unk_BodyManagerC2Ev
Unk_BodyManager::Unk_BodyManager()
{
    m_priority = 0;
    m_enabled = false;
    m_pSlots = NULL;
}

// @func 0x000d8a60
// Same as Clear (tail call); callers 0x6490e0, 0x6517a0.
void sub_00d8a60(Unk_BodyManager* pMgr)
{
    pMgr->Clear();
}

// @func 0x000d8f00
// Value of `key` in g_1575568 (zero-terminated pairs), 0 when absent (no callers).
U32 Unk_BodyManager::sub_00d8f00(U32 key) const
{
    for (U32 i = 0; g_1575568[i].m_key != 0; i++) {
        if (g_1575568[i].m_key == key)
            return g_1575568[i].m_value;
    }
    return 0;
}

// @func 0x000d8f40 sym=_ZN15Unk_BodyManager8RemoveAtEj
// Name: RemoveAt [string-evidence: assert function name].
void Unk_BodyManager::RemoveAt(U32 slot)
{
    if (slot < kMaxStoredBodies) {
        Unk_StoredBody& s = m_pSlots[slot];
        s.m_levelId = 0;
        s.m_desc = Unk_BodyDesc();
        m_pSlots[slot].m_priority = kFreeSlot;
        m_pSlots[slot].m_hProcess.m_pRec = NULL;
        m_pSlots[slot].m_hProcess.m_id = 0;
        m_pSlots[slot].field_460 = 0;
    } else {
        RECON_ASSERT_FAIL("slot < kMaxStoredBodies", BODY_MANAGER_FILE, "RemoveAt", "", 0x1a1);
    }
}

// @func 0x000d9100 sym=_ZN15Unk_BodyManager14TryToStoreBodyEPK20Unk_BodyStoreRequest
// Name: TryToStoreBody [string-evidence: assert function name; a second function 0xd9610 uses
// the same assert].  Stores a body description in a free (or reusable) slot.
bool Unk_BodyManager::TryToStoreBody(const Unk_BodyStoreRequest* pReq)
{
    if (g_15761d0[0xe5])
        return false;
    if (!m_enabled)
        return false;
    sub_079f680(Unk_GetLevelMgr(), pReq->m_levelId);   // result unused [V]
    I32 availableSlot = GetAvailableSlot();
    if (availableSlot == -1)
        return false;
    if ((U32)availableSlot >= kMaxStoredBodies) {
        RECON_ASSERT_FAIL("availableSlot < kMaxStoredBodies", BODY_MANAGER_FILE, "TryToStoreBody", "", 0xa3);
        return false;
    }

    Process* p = Unk_SlotProcess(m_pSlots[availableSlot]);
    if (p) {
        UNK_AT(U8, p, 0x609) = 1;
        sub_0a7f5c0(m_pSlots[availableSlot].m_hProcess.m_pRec, m_pSlots[availableSlot].m_hProcess.m_id);
    }
    Unk_StoredBody& s = m_pSlots[availableSlot];
    s.m_desc = pReq->m_desc;

    I32 requested = pReq->m_priority;
    U8 priority = (U8)requested;
    if ((U32)requested >= kFreeSlot)
        priority = m_priority;
    if (requested < 0)
        priority = m_priority;
    I32 forced = UNK_AT(I32, g_15761d0, 0xec);   // debug override [I]
    if (forced < 0)
        forced = priority;
    m_pSlots[availableSlot].m_priority = (U8)forced;
    m_pSlots[availableSlot].m_levelId = pReq->m_levelId;
    m_pSlots[availableSlot].field_460 = 0;
    return true;
}

// @func 0x000d94c0
// First free slot; otherwise the slot farthest from the camera among those whose priority is
// at most the manager's; -1 when none (inlined in the two TryToStoreBody).
I32 Unk_BodyManager::GetAvailableSlot() const
{
    for (U32 i = 0; i < kMaxStoredBodies; i++) {
        if (m_pSlots[i].m_priority == kFreeSlot)
            return i;
    }
    I32 best = -1;
    float maxDist = 0.0f;
    __m128 camPos = g_172db10[0].m_loc.m_pos.m;
    for (U32 i = 0; i < kMaxStoredBodies; i++) {
        if (m_priority >= m_pSlots[i].m_priority) {
            float d = Unk_DistSqr3(camPos, m_pSlots[i].m_desc.field_10.m);
            if (d > maxDist)
                best = i;
            maxDist = d > maxDist ? d : maxDist;
        }
    }
    return best;
}

// @func 0x000d9be0
// When pChar's first ragdoll (kind 3) exists and pChar is a stored body: refresh the slot's
// joint locators from the ragdoll (with physics running) and its position / rotation from the
// character's world locator.  Returns whether a slot was refreshed.
bool Unk_BodyManager::sub_00d9be0(Process* pChar)
{
    void* pComposite = UNK_AT(void*, pChar, 0x210);
    if (pComposite == NULL)
        return false;
    void** ppList = UNK_AT(void**, pComposite, 0x78);
    if (ppList == NULL || UNK_AT(U32, pComposite, 0x2c) == 0)
        return false;
    void* pRagdoll = ppList[0];
    if (pRagdoll == NULL || UNK_AT(I32, pRagdoll, 0x7c) != 3)
        return false;

    for (U64 i = 0; i < kMaxStoredBodies; i++) {
        Unk_StoredBody* pSlots = m_pSlots;
        if (Unk_SlotProcess(pSlots[i]) != pChar)
            continue;
        if (sub_08e4250()) {
            U32 n = sub_08d26c0(pRagdoll);
            n = n < 32 ? n : 32;
            for (U64 j = 0; j < n; j++)
                pSlots[i].m_desc.m_joints[j] = sub_08d2e90(pRagdoll, (U32)j);
        }
        BoundFrame* pFrame = &((NdLocatableObject*)pChar)->m_boundFrame;
        Locator loc = pFrame->GetLocatorWs();
        // x, y, z from the locator, w kept (the image builds it with blendpd + two shufps).
        pSlots[i].m_desc.field_10.m = _mm_blend_ps(loc.m_pos.m, pSlots[i].m_desc.field_10.m, 8);
        pSlots[i].m_desc.field_00 = pFrame->GetLocatorWs().m_rot;
        return true;
    }
    return false;
}

// @func 0x000d9dd0
// Empties every slot whose process is pChar.  Caller 0x49aa0.
void Unk_BodyManager::sub_00d9dd0(Process* pChar)
{
    for (U32 i = 0; i < kMaxStoredBodies; i++) {
        Process* p = Unk_SlotProcess(m_pSlots[i]);
        if (p == pChar)
            RemoveAt(i);
    }
}

// @func 0x000d9ec0
// Sets field_460 of the first slot whose process is pChar.  Callers 0x47da0 and
// $script::kill-all-ragdolls-in-region.
void Unk_BodyManager::sub_00d9ec0(Process* pChar)
{
    for (U64 i = 0; i <= kMaxStoredBodies - 1; i++) {
        Unk_StoredBody* pSlots = m_pSlots;
        if (Unk_SlotProcess(pSlots[i]) == pChar) {
            pSlots[i].field_460 = 1;
            return;
        }
    }
}

// @func 0x000d9fb0
// Caller $script::set-harvesting-priority.  0xfe and above are refused (0xfd is used).
void Unk_BodyManager::SetPriority(U8 priority)
{
    if (priority >= kFreeSlot) {
        sub_0c84610(6);
        sub_0c84a70("Tried to set body storage priority of %d, setting to 253\n", priority);
        priority = 0xfd;
    }
    m_priority = (U8)priority;
}

// @func 0x000da210
// Sort order of the checkpoint save (passed to the sort in 0xd9ff0): higher priority first,
// then the body nearer the camera first.
I32 sub_00da210(const Unk_StoredBody* a, const Unk_StoredBody* b)
{
    if (a->m_priority > b->m_priority)
        return -1;
    if (a->m_priority < b->m_priority)
        return 1;
    __m128 camPos = g_172db10[0].m_loc.m_pos.m;
    float da = Unk_DistSqr3(camPos, a->m_desc.field_10.m);
    float db = Unk_DistSqr3(camPos, b->m_desc.field_10.m);
    if (db > da)
        return -1;
    return da > db;
}

// @func 0x000da730
// Restore from a checkpoint: empty everything, then restore each saved entry (count +0x2b20,
// entries of 0x450 bytes from +0) with 0xda370.  Caller 0xcf2c0 region (one caller).
void Unk_BodyManager::sub_00da730(const U8* pData)
{
    Clear();
    for (U32 i = 0; i < *(const U32*)(pData + 0x2b20); i++)
        sub_00da370(pData + (U64)i * 0x450);
}

// @func 0x000da790
// UNRESOLVED: empty function (one caller).
void sub_00da790()
{
}

#include "unk/msg.h"

Process* sub_0047bb0(void*,U32);
void sub_0048720();
U32 GetSkeletonId(U32,U32*);
Locator GetBodyLocator(void*,I32);

// @func 0x000d8a70
Process* Unk_BodyManager::sub_00d8a70(U32 id)
{
    U32 i = 0;
    while (i<kMaxStoredBodies && m_pSlots[i].field_444 != id)
        ++i;
    if (i == kMaxStoredBodies)
        return nullptr;
    auto& slot = m_pSlots[i];
    auto& h = slot.m_hProcess;
    if (slot.m_priority == kFreeSlot || slot.field_460 || Unk_ProcessFromHandleNoMark(h.m_pRec,h.m_id))
        return nullptr;
    auto level = sub_079f680(Unk_GetLevelMgr(),slot.m_levelId);
    auto alternate = sub_079f680(Unk_GetLevelMgr(),sub_00d8f00(slot.m_levelId));
    U32 levelId;
    if (level && sub_079bb70(level))
        levelId = slot.m_levelId;
    else if (alternate && sub_079bb70(alternate))
        levelId = sub_00d8f00(slot.m_levelId);
    else {
        slot.field_460 = 0;
        return nullptr;
    }
    if (!GetSkeletonId(slot.m_desc.field_424,nullptr)) {
        slot.field_460 = 0;
        return nullptr;
    }
    Unk_BodyStoreRequest request;
    __builtin_memset(request.pad_440,0,16);
    __builtin_memset(request.pad_454,0,8);
    request.pad_454[5] = 1;
    request.m_priority = -1;
    request.m_levelId = levelId;
    request.m_desc = slot.m_desc;
    auto p = sub_0047bb0(&request,slot.field_444);
    h.m_pRec = p ? p->m_pHandle : nullptr;
    h.m_id = p ? p->field_8c : 0;
    if (!Unk_ProcessFromHandleNoMark(h.m_pRec,h.m_id)) {
        RemoveAt(i);
        return nullptr;
    }
    return Unk_SlotProcess(slot);
}

template<class T,class... A> static T bodyCall(Process* p,int slot,A... args)
{
    using F = T(*)(Process*,A...);
    return (*(F**)p)[slot/8](p,args...);
}

// @func 0x000d9610 sym=_ZN15Unk_BodyManager14TryToStoreBodyEP7Process
bool Unk_BodyManager::TryToStoreBody(Process* p)
{
    if (sub_00d9be0(p))
        return true;
    if (g_15761d0[0xe5] || !m_enabled)
        return false;
    auto level = UNK_AT(void*,p,0xa0);
    U32 id = level ? UNK_AT(U32,level,0x74) : 0;
    sub_079f680(Unk_GetLevelMgr(),id);
    I32 i = GetAvailableSlot();
    if (i == -1)
        return false;
    if ((U32)i >= kMaxStoredBodies) {
        RECON_ASSERT_FAIL("availableSlot < kMaxStoredBodies", BODY_MANAGER_FILE, "TryToStoreBody", "", 0xd1);
        return false;
    }
    auto& s = m_pSlots[i];
    if (auto old = Unk_SlotProcess(s)) {
        UNK_AT(U8,old,0x609) = 1;
        sub_0a7f5c0(s.m_hProcess.m_pRec,s.m_hProcess.m_id);
    }
    RemoveAt(i);
    I32 priority = UNK_AT(I32,p,0x634);
    if ((U32)priority >= kFreeSlot)
        priority = m_priority;
    I32 overridePriority = UNK_AT(I32,g_15761d0,0xec);
    if (overridePriority >= 0)
        priority = overridePriority;
    auto& desc = s.m_desc;
    if (sub_08e4250()) {
        auto composite = UNK_AT(void*,p,0x210);
        auto list = UNK_AT(void**,composite,0x78);
        void* body = list && UNK_AT(U32,composite,0x2c) ? list[0] : nullptr;
        U32 count = sub_08d2850(body);
        if (count > 32)
            count = 32;
        for (U32 j=0; j<count; ++j)
            desc.m_joints[j] = GetBodyLocator(body,j);
        desc.field_420 = (desc.field_420&0x80) | count;
    }
    Unk_SpawnInfo_14ed1f0 info((U32)0);
    auto& frame = ((NdLocatableObject*)p)->m_boundFrame;
    desc.field_10 = _mm_blend_ps(frame.GetLocatorWs().m_pos.m,_mm_set1_ps(1),8);
    desc.field_00 = frame.GetLocatorWs().m_rot;
    desc.field_421 = bodyCall<U8>(p,0x280);
    desc.field_424 = bodyCall<U32>(p,0x260);
    desc.field_428 = bodyCall<U32>(p,0x928,&info);
    desc.field_42c = UNK_AT(U32,p,0x6f4);
    desc.field_430 = bodyCall<U32>(p,0x4e8);
    desc.field_434 = UNK_AT(bool,p,0x178);
    desc.field_435 = UNK_AT(U8,p,0x6f0);
    s.field_444 = UNK_AT(U32,p,0xa8);
    s.m_priority = priority;
    s.m_levelId = id;
    s.m_hProcess.m_pRec = p->m_pHandle;
    s.m_hProcess.m_id = p->field_8c;
    s.field_460 = 0;
    return true;
}

using BodyCompare = I32(*)(const Unk_StoredBody*,const Unk_StoredBody*);

// @func 0x000da7a0
// bigsort.h QuickSort, using insertion sort for runs shorter than eight.
void sub_00da7a0(Unk_StoredBody** v, I32 n, BodyCompare compare, I32* stack, U32 bufferSize)
{
    I32 lo = 0, hi = n-1, depth = 0;
    auto swap = [&](I32 i, I32 j) {
        auto tmp = v[i]; v[i] = v[j]; v[j] = tmp;
    };
    for (;;) {
        if (hi-lo < 7) {
            for (int i=lo+1; i<=hi; ++i) {
                auto p = v[i];
                int j = i;
                while (j>0 && compare(v[j-1],p)>0) {
                    v[j] = v[j-1];
                    --j;
                }
                v[j] = p;
            }
            if (!depth)
                return;
            hi = stack[depth--];
            lo = stack[depth--];
            continue;
        }
        swap((hi+lo)/2,lo+1);
        if (compare(v[lo],v[hi])>0) swap(lo,hi);
        if (compare(v[lo+1],v[hi])>0) swap(lo+1,hi);
        if (compare(v[lo],v[lo+1])>0) swap(lo,lo+1);
        auto pivot = v[lo+1];
        int i = lo+1, j = hi;
        for (;;) {
            do { ++i; } while (i<=j && compare(v[i],pivot)<0);
            do { --j; } while (j>=i && compare(v[j],pivot)>0);
            if (j<i)
                break;
            swap(i,j);
        }
        v[lo+1] = v[j];
        v[j] = pivot;
        depth += 2;
        RECON_ASSERT(depth <= (I32)bufferSize, "jstack <= (I32)bufferSize",
                     "../../shared/src\\corelib/util/bigsort.h", "QuickSort",0x4f);
        if (hi-i+1 >= j-1-lo) {
            stack[depth] = hi;
            stack[depth-1] = i;
            hi = j-1;
        } else {
            stack[depth] = j-1;
            stack[depth-1] = lo;
            lo = i;
        }
    }
}

// @func 0x000d9ff0
U32 Unk_BodyManager::sub_00d9ff0(U32* out, U32 limit)
{
    Unk_StoredBody* sorted[kMaxStoredBodies];
    U32 n = 0;
    for (U32 i=0; i<kMaxStoredBodies; ++i)
        if (m_pSlots[i].m_priority != kFreeSlot)
            sorted[n++] = m_pSlots+i;
    if (n > 1) {
        ScopedTempAllocator temp("",0,"");
        sub_00da7a0(sorted,n,sub_00da210,new I32[2*n],n*8);
    }
    U32 i = 0;
    while (i < n && i < limit) {
        out[i] = sorted[i]-m_pSlots;
        ++i;
    }
    return i;
}

static inline void copyStoredFields(void* pTo, const void* pFrom)
{
    // Field by field: padding and the process handle stay out of checkpoint storage [V 0xda2b5].
    auto* to = (Unk_StoredBody*)pTo;
    auto* from = (const Unk_StoredBody*)pFrom;
    to->m_desc.field_00 = from->m_desc.field_00;
    to->m_desc.field_10 = from->m_desc.field_10;
    for (U32 i = 0; i < 32; i++)
        to->m_desc.m_joints[i] = from->m_desc.m_joints[i];
    // The flag pairs (+0x420/+0x421, +0x434/+0x435) move as 16-bit values [V 0xda2f3, 0xda336].
    UNK_AT(U16, pTo, 0x420) = UNK_AT(const U16, pFrom, 0x420);
    UNK_AT(U32, pTo, 0x424) = UNK_AT(const U32, pFrom, 0x424);
    UNK_AT(U32, pTo, 0x428) = UNK_AT(const U32, pFrom, 0x428);
    UNK_AT(U32, pTo, 0x42c) = UNK_AT(const U32, pFrom, 0x42c);
    UNK_AT(U32, pTo, 0x430) = UNK_AT(const U32, pFrom, 0x430);
    UNK_AT(U16, pTo, 0x434) = UNK_AT(const U16, pFrom, 0x434);
    UNK_AT(U32, pTo, 0x440) = UNK_AT(const U32, pFrom, 0x440);   // m_levelId
    UNK_AT(U32, pTo, 0x444) = UNK_AT(const U32, pFrom, 0x444);   // field_444
}

// @func 0x000da2a0
void Unk_BodyManager::sub_00da2a0(U32 index, void* entry)
{
    const Unk_StoredBody& slot = m_pSlots[index > kMaxStoredBodies - 1 ? 0 : index];
    copyStoredFields(entry,&slot);
    UNK_AT(U8, entry, 0x448) = slot.m_priority;
}

// @func 0x000da370
void Unk_BodyManager::sub_00da370(const void* entry)
{
    for (U32 i=0; i<kMaxStoredBodies; ++i) {
        auto& slot = m_pSlots[i];
        U8& priority = slot.m_priority;
        if (priority != kFreeSlot)
            continue;
        copyStoredFields(&slot,entry);
        priority = UNK_AT(const U8, entry, 0x448);
        slot.m_hProcess.m_pRec = nullptr;
        slot.m_hProcess.m_id = 0;
        slot.field_460 = 0;
        return;
    }
}

// @func 0x000da590
void Unk_BodyManager::SaveCheckpoint(U8* data)
{
    RECON_ASSERT(data, "pBodyManagerState", BODY_MANAGER_FILE, "SaveCheckpoint",0x200);
    sub_0048720();
    U32 indices[kMaxStoredBodies];
    U32& count = UNK_AT(U32,data,0x2b20);
    count = sub_00d9ff0(indices,kMaxStoredBodies);
    for (U32 i=0; i<count; ++i)
        sub_00da2a0(indices[i],data+i*0x450);
}
