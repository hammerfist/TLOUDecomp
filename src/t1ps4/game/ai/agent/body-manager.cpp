// t1ps4/src/game/ai/agent/body-manager.cpp (TU 110, 0xd8840..0xdab78, 23 functions; 16 here).
// Reconstruction by o55-gagt-1.  Path from the assert file string; TryToStoreBody, RemoveAt,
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
// Not reconstructed (claims released, see the report): 0xd8a70 (restore one body, 1165 bytes),
// 0xd9610 (TryToStoreBody from a character, 1488), 0xd9ff0 / 0xda2a0 / 0xda7a0 (checkpoint save
// with the inlined corelib/util/bigsort.h QuickSort), 0xda370 (restore one saved entry),
// 0xda590 SaveCheckpoint.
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
    void sub_00da370(const void* pEntry);   // not reconstructed (0xda370)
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
    return _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(d, d)));
}

// The process of a slot's handle, with the access hooks (inlined everywhere).
static inline Process* Unk_SlotProcess(const Unk_StoredBody& s)
{
    return Unk_ProcessFromHandle(s.m_hProcess.m_pRec, s.m_hProcess.m_id);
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
        Process* p = Unk_SlotProcess(m_pSlots[i]);
        if (p) {
            UNK_AT(U8, p, 0x609) = 1;
            sub_0a7f5c0(m_pSlots[i].m_hProcess.m_pRec, m_pSlots[i].m_hProcess.m_id);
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
