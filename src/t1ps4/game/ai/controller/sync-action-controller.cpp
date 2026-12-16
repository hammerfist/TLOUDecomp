// t1ps4/src/game/ai/controller/sync-action-controller.cpp (TU 197, 0x190cd0..0x192a34, 80 functions).
// Path from the assert file string of Init (0x190e01).  Reconstruction by night-a.
//
// The NPC sync-action controller: class Unk_SyncActionController (name INFERRED from the file
// name; file-local, see below), vtable vt_1493fe0, 0x2f0 bytes [V new 0x190cd6].  Bases:
// Unk_AnimActionController (primary, +0x00) and Unk_SyncActionIf (unk/ai-controller.h, vptr only,
// at +0x18; vtable group 0x14941f0).  Every interface slot is overridden, so the primary vtable
// carries an entry for each overrider (vt+0x130..+0x1e8) and the interface vtable holds the 26
// non-virtual thunks 0x192420..0x192820 (most with the overrider inlined).
//
// Members [V offsets, roles I]:
//   +0x20 handle of the sync process (a melee action or a ProcessCharacterSyncNew: 0x1928b0 ends
//         it with sub_05d5200 or sub_04b9c70), +0x30 a second handle (event 0x226084b1 target),
//   +0x40 / +0x44 / +0x48 / +0x50 counters, +0x4c a random 1..3 (1..5 once +0x48 != 0),
//   +0x54 an 8-byte record copied from the archetype info (+0xb0), +0x5c a flag, +0x60 a value,
//   +0x68 a third handle and +0x78 the result of the character's slot +0xd70 for it,
//   +0x80 the melee-magnet record Unk_05afd30 (unk/melee-magnet.h, TU 576).
// The string arguments of the process-access hooks are the empty string (0x10aafd2).
//
// The class is a file-local overlay: other TUs only call the factory (unk/ai-controller.h).
// Function 0x192830 is an out-of-line copy of the handle dereference (inline elsewhere).
#include <stddef.h>
#include <stdint.h>

#include "unk/ai-controller.h"      // Unk_AnimActionController, Unk_SyncActionIf, sub_0190cd0
#include "unk/anim-layer.h"         // sub_09fad80, sub_09fbd50, sub_09fade0, sub_09fbd30
#include "unk/assert.h"
#include "unk/game-ai.h"            // g_156feb0, g_15dee08, sub_009c740, sub_0869fc0, sub_00bf0c0, RequestVox
#include "unk/game-net.h"           // Unk_ScopedProcessWriteLock
#include "unk/game-object.h"        // Character, sub_07dcc00
#include "unk/game-player.h"        // sub_05d51a0, sub_05d51c0, sub_05d51e0, sub_05e2ec0, sub_05d4110
#include "unk/melee-magnet.h"       // Unk_05afd30 and its TU 576 functions
#include "unk/memory.h"             // sub_0c6f800
#include "unk/player-melee-action.h"   // sub_05d41a0, sub_05d5200, sub_04b9c70
#include "unk/player-tu0584.h"      // sub_05d4840
#include "unk/process.h"            // Process, Unk_ProcessFromHandle, sub_0a71ca0

void* operator new(size_t size);
void  operator delete(void* p) noexcept;

#define SYNC_ACTION_CONTROLLER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/controller/sync-action-controller.cpp"
#define ARCHETYPE_H ".\\game/ai/skill/archetype.h"

template <typename T>
static inline T& Unk_At(void* p, size_t offset)
{
    return *(T*)((U8*)p + offset);
}
template <typename T>
static inline const T& Unk_At(const void* p, size_t offset)
{
    return *(const T*)((const U8*)p + offset);
}
template <typename Fn>
static inline Fn Unk_Slot(const void* p, size_t offset)
{
    return (*(Fn* const*)p)[offset / sizeof(void*)];
}

// {own handle record, unique id} of a process, {NULL, 0} for NULL.  Inlined. [V 0x1920b0]
static inline void Unk_SetHandle(Unk_ProcessHandle& h, Process* p)
{
    Unk_ProcessHandleRec* pRec = NULL;
    U32 id = 0;
    if (p) {
        pRec = p->m_pHandle;
        id = p->field_8c;
    }
    h.m_pRec = pRec;
    h.m_id = id;
}

// Same as Unk_ProcessFromHandle (unk/process.h) with the record tested before the id is
// loaded, the order of the inlined copies here [V 0x1920d6].
static inline Process* Unk_HandleProcess(const Unk_ProcessHandle& h)
{
    Unk_ProcessHandleRec* pRec = h.m_pRec;
    if (!pRec)
        return NULL;
    U32 id = h.m_id;
    if (!id)
        return NULL;
    Process* p = pRec->m_pProcess;
    if (!p || p->field_8c != id)
        return NULL;
    if (g_177157b | g_177157c)
        CheckProcessAccessConflict(p);
    if (g_177157d)
        RecordProcessAccess(p, "", 0, "");
    __builtin_ia32_lfence();
    p->field_46 = 1;
    __builtin_ia32_sfence();
    return p;
}

// The handle still names its process; no access hooks. [V 0x1921e0, 0x19116e]
static inline bool Unk_HandleLive(const Unk_ProcessHandle& h)
{
    if (!h.m_pRec)
        return false;
    if (!h.m_id)
        return false;
    Process* p = h.m_pRec->m_pProcess;
    if (!p)
        return false;
    return p->field_8c == h.m_id;
}

// Send `msg` from no sender to {pRec, id} with four empty parameters; response ignored.
// [V 0x19106b, 0x192006] (each parameter clears +0x00 and +0x0c only)
// Q14: type word written before the value: the original stores all four type words first.
static inline void Unk_SendEvent(StringId32 msg, Unk_ProcessHandleRec* pRec, U32 id)
{
    Unk_BoxedValue p0, p1, p2, p3, ret;
    p0.m_type = 0;
    p0.m_value = 0;
    p1.m_type = 0;
    p1.m_value = 0;
    p2.m_type = 0;
    p2.m_value = 0;
    p3.m_type = 0;
    p3.m_value = 0;
    sub_0a71ca0(&ret, NULL, 0, msg, pRec, id, &p0, &p1, &p2, &p3);
}

// The 8-byte record at +0x54 (unaligned: two 32-bit words [I]).  Copied from the archetype
// info's +0xb0 record in Init [V 0x190e69].
struct Unk_SyncActionRecord
{
    U32 m_00;
    U32 m_04;
};

__attribute__((noinline)) Process* sub_0192830(const Unk_ProcessHandle* pHandle);

// @func 0x00192830
// Out-of-line copy of the handle dereference with the access hooks (Unk_ProcessFromHandle),
// called by 0x191d10 on the +0x20 handle.  Kept out of line as in the image. [V]
Process* sub_0192830(const Unk_ProcessHandle* pHandle)
{
    return Unk_HandleProcess(*pHandle);
}

class Unk_SyncActionController : public Unk_AnimActionController, public Unk_SyncActionIf
{
public:
    Unk_SyncActionController()
    {
        // The handles clear {record, id} as two stores (not a 16-byte clear) [V 0x190d0c].
        m_hA.m_pRec = NULL;
        m_hA.m_id = 0;
        m_hB.m_pRec = NULL;
        m_hB.m_id = 0;
        m_40 = 0;
        m_44 = 0;
        m_48 = 0;
        m_50 = 0;
        m_5c = false;
        m_hC.m_pRec = NULL;
        m_hC.m_id = 0;
        sub_05af170(&m_80);
    }
    virtual ~Unk_SyncActionController();
    virtual void Init(Unk_NavCharacter* pNavChar, Unk_NavControl* pNavControl);
    virtual void CtrlVf18();
    virtual void Relocate(I64 delta, uintptr_t lo, uintptr_t hi);
    virtual void CtrlVf38();
    virtual void UpdateStatus();
    virtual void CtrlVf50();
    virtual bool CtrlVf60() const;

    // New slots (vptr +0x90..+0x108).
    virtual U32  vf_90();                                   // 0x1912b0 INFERRED: width
    virtual U32  vf_98() const;                             // 0x1912c0
    virtual void vf_a0();                                   // 0x1912d0
    virtual U32  vf_a8() const;                             // 0x1912e0
    virtual void vf_b0();                                   // 0x1912f0
    virtual bool vf_b8(Process* pOther, bool b);            // 0x191300
    virtual bool vf_c0(Process* pOther, bool b);            // 0x191820
    virtual const Unk_SyncActionRecord* vf_c8() const;      // 0x1919b0
    virtual void vf_d0(const Unk_SyncActionRecord& rec);    // 0x1919c0
    virtual void vf_d8();                                   // 0x1919d0
    virtual Unk_SyncActionIf* vf_e0();                      // 0x1919e0
    virtual const Unk_SyncActionIf* vf_e8() const;          // 0x1919f0
    virtual void vf_f0();                                   // 0x191a00
    virtual float vf_f8() const;                            // 0x191a10
    virtual void vf_100();                                  // 0x191a20
    virtual void vf_108();                                  // 0x191a50

    // Unk_SyncActionIf overriders, in the order of their primary-vtable entries (vptr +0x110..).
    virtual U32  SyncVf50() const;
    virtual void SyncVf58(U32 value);
    virtual void SyncVf08();
    virtual void SyncVf10();
    virtual void SyncVf18();
    virtual bool SyncVf40();
    virtual bool SyncVf48();
    virtual void SyncVf00(Process* pAction);
    virtual void SyncVfa8(Process* p);
    virtual Process* SyncVf20();
    virtual Process* SyncVf28();
    virtual Unk_ProcessHandle SyncVf30() const;
    virtual bool SyncVf38() const;
    virtual void SyncVfc0();
    virtual U32  SyncVf60() const;
    virtual U32  SyncVf68() const;
    virtual void SyncVf70();
    virtual void SyncVf78();
    virtual void SyncVf80();
    virtual U32  SyncVf88() const;
    virtual U32  SyncVf90() const;
    virtual bool SyncVf98() const;
    virtual void SyncVfa0();
    virtual bool SyncVfb0(Process* p);
    virtual U32  SyncVfb8() const;
    virtual Unk_05afd30* SyncVfc8();

    void sub_01928b0(bool viaMelee);   // 0x1928b0 end the sync with the +0x20 process

    Process* GetA() const { return Unk_HandleProcess(m_hA); }
    Process* GetB() const { return Unk_HandleProcess(m_hB); }
    Process* GetC() const { return Unk_HandleProcess(m_hC); }
    Character* GetChar() const { return (Character*)(void*)GetCharacter(); }

    Unk_ProcessHandle    m_hA;     // +0x20 [V]
    Unk_ProcessHandle    m_hB;     // +0x30 [V]
    U32                  m_40;     // +0x40 [V]
    U32                  m_44;     // +0x44 [V]
    U32                  m_48;     // +0x48 [V]
    U32                  m_4c;     // +0x4c [V] random 1..3 / 1..5
    U32                  m_50;     // +0x50 [V]
    Unk_SyncActionRecord m_54;     // +0x54 [V]
    bool                 m_5c;     // +0x5c [V]
    U8                   pad_5d[3];
    U32                  m_60;     // +0x60 [V]
    U32                  pad_64;
    Unk_ProcessHandle    m_hC;     // +0x68 [V]
    U32                  m_78;     // +0x78 [V] result of the character's slot +0xd70
    U32                  pad_7c;
    Unk_05afd30          m_80;     // +0x80 [V]
    U8                   pad_2e8[8];   // size 0x2f0 [V]; +0x2e8 not touched by this TU
};
static_assert(offsetof(Unk_SyncActionController, m_hA) == 0x20, "m_hA");
static_assert(offsetof(Unk_SyncActionController, m_54) == 0x54, "m_54");
static_assert(offsetof(Unk_SyncActionController, m_hC) == 0x68, "m_hC");
static_assert(offsetof(Unk_SyncActionController, m_80) == 0x80, "m_80");
static_assert(sizeof(Unk_SyncActionController) == 0x2f0, "size");

// @func 0x00190cd0
// Factory.
Unk_AnimActionController* sub_0190cd0()
{
    return new Unk_SyncActionController;
}

// @func 0x00190da0 sym=_ZN24Unk_SyncActionControllerD0Ev
// @func 0x00190d70 sym=_ZN24Unk_SyncActionControllerD1Ev
// INFERRED: the two count clears (+0x298, then +0x180) are the inlined destructors of the
// member's fixed arrays (requests, then semaphores), written out here because Unk_05afd30
// (TU 576's layout) declares no destructor.  The deleting destructor is a bare operator delete.
Unk_SyncActionController::~Unk_SyncActionController()
{
    m_80.count = 0;
    m_80.semaphores.count = 0;
}

// @func 0x00190db0
void Unk_SyncActionController::Init(Unk_NavCharacter* pNavChar, Unk_NavControl* pNavControl)
{
    Unk_AnimActionController::Init(pNavChar, pNavControl);
    RECON_ASSERT(pNavChar && Unk_TypeRecordIsA(Unk_NavCharProcess(pNavChar)->field_38, g_156feb0),
                 "pNavChar && pNavChar->IsKindOf(g_type_Npc)", SYNC_ACTION_CONTROLLER_FILE, "Init", 0x44);
    // archetype.h GetInfo, inlined: the NPC's archetype info at +0x1040. [V 0x190e23]
    RECON_ASSERT(Unk_At<void*>(pNavChar, 0x1040), "m_pInfo", ARCHETYPE_H, "GetInfo", 0x24);
    void* pInfo = Unk_At<void*>(pNavChar, 0x1040);
    m_54 = *Unk_At<const Unk_SyncActionRecord*>(pInfo, 0xb0);
    U32 range = m_48 != 0 ? 5 : 3;
    m_4c = sub_0c6f800() % range + 1;
    m_60 = 0;
    sub_05af3d0(&m_80, Unk_NavCharProcess(pNavChar));
}

// @func 0x00190ec0
void Unk_SyncActionController::CtrlVf18()
{
    Unk_AnimActionController::CtrlVf18();
}

// @func 0x00190ed0
void Unk_SyncActionController::Relocate(I64 delta, uintptr_t lo, uintptr_t hi)
{
    sub_05afd50(&m_80, delta, lo, hi);
    Unk_AnimActionController::Relocate(delta, lo, hi);
}

// @func 0x00190f10
void Unk_SyncActionController::CtrlVf38()
{
    Unk_AnimActionController::CtrlVf38();
    sub_05b0310(&m_80, Unk_NavCharProcess(GetCharacter()));
    sub_05afe30(&m_80, Unk_NavCharProcess(GetCharacter()));
}

// Npc +0xcd0..+0xcd9: a block of bitfields stored as 8 + 2 bytes (npc-follow.cpp reads bits of
// +0xcd8).  Only bit 13 is used here; the other widths are placeholders.  File-local overlay [I].
struct Unk_NpcFlagBlockCD0
{
    U64 m_bits00 : 13;
    U64 m_bit13  : 1;
    U64 m_bits14 : 50;
    U16 m_bitsCD8 : 16;
    U8  pad_cda[6];      // not part of the block
};

// @func 0x00190f50
void Unk_SyncActionController::UpdateStatus()
{
    Unk_NavCharacter* pChar = GetCharacter();
    sub_009c740((Character*)(void*)pChar);   // UNRESOLVED: result unused [V 0x190f6b]
    if (!CtrlVf60() || GetB())
    {
        m_hC.m_pRec = NULL;
        m_hC.m_id = 0;
    }
    if (GetB())
        Unk_SendEvent(0x226084b1, m_hB.m_pRec, m_hB.m_id);
    const Unk_AnimStateInstance* pInst = sub_09fbd50(sub_09fad80(sub_07dcc00((NdGameObject*)(void*)pChar)));
    // Bit 13 of the NPC's flag block +0xcd0 follows bit 30 of the instance's 64-bit word +0xf8
    // (in its snapshot).  The block is one bitfield storage unit of 8 + 2 bytes: the original
    // rewrites the 16-bit word +0xcd8 unchanged [V 0x191123].
    Unk_At<Unk_NpcFlagBlockCD0>(pChar, 0xcd0).m_bit13 = (Unk_At<U64>(pInst, 0xf8) >> 30) & 1;
}

// @func 0x00191150
void Unk_SyncActionController::CtrlVf50()
{
    GetCharacter();   // result unused [V tail call]
}

// @func 0x00191160
bool Unk_SyncActionController::CtrlVf60() const
{
    bool active;
    if (Unk_HandleLive(m_hB)) {
        active = true;
    } else {
        Unk_ScopedProcessWriteLock lock("", 0, "");
        active = false;
        if (Process* pA = GetA())
            active = sub_05d4840(pA, GetChar());
    }
    const Unk_AnimStateInstance* pInst =
        sub_09fbd30((const Unk_AnimStateLayer*)sub_09fade0(sub_07dcc00((NdGameObject*)(void*)GetCharacter())));
    if (pInst && !(Unk_At<U8>(pInst, 0xfc) & 0x20)) {
        if (pInst->sub_09e2b40() == 0x1f824c34 || pInst->sub_09e2b40() == 0xcc4fba57)
            active = true;
    }
    return active;
}

// @func 0x001912b0
U32 Unk_SyncActionController::vf_90()
{
    return 0;
}

// @func 0x001912c0
U32 Unk_SyncActionController::vf_98() const
{
    return m_40;
}

// @func 0x001912d0
void Unk_SyncActionController::vf_a0()
{
    ++m_40;
}

// @func 0x001912e0
U32 Unk_SyncActionController::vf_a8() const
{
    return m_50;
}

// @func 0x001912f0
void Unk_SyncActionController::vf_b0()
{
    ++m_50;
}

// @func 0x00191300
bool Unk_SyncActionController::vf_b8(Process* pOther, bool b)
{
    if (!CtrlVf60())
        return true;
    if (g_15dee08[0x32]) {
        if (b)
            return true;
        Process* pA = GetA();
        if (!pA)
            return false;
        if ((void*)sub_05d51c0(pA) != (void*)GetCharacter())
            return false;
        return Unk_HandleProcess(Unk_At<Unk_ProcessHandle>(pA, 0x248)) == pOther;
    }
    if (GetA() && sub_05e2ec0(GetA(), Unk_NavCharProcess(GetCharacter())))
        return false;
    if (GetA() && (void*)sub_05d51c0(GetA()) == (void*)GetCharacter())
        return true;
    if (GetA() && !sub_05d41a0(GetA()))
        return true;
    return GetB() != NULL;
}

// @func 0x00191820
bool Unk_SyncActionController::vf_c0(Process* pOther, bool b)
{
    if (g_15dee08[0x32]) {
        if (!CtrlVf60() || b)
            return true;
        Process* pA = GetA();
        if (!pA)
            return false;
        if ((void*)sub_05d51c0(pA) != (void*)GetCharacter())
            return false;
        return Unk_HandleProcess(Unk_At<Unk_ProcessHandle>(pA, 0x248)) == pOther;
    }
    return true;
}

// @func 0x001919b0
const Unk_SyncActionRecord* Unk_SyncActionController::vf_c8() const
{
    return &m_54;
}

// @func 0x001919c0
void Unk_SyncActionController::vf_d0(const Unk_SyncActionRecord& rec)
{
    m_54 = rec;
}

// @func 0x001919d0
void Unk_SyncActionController::vf_d8()
{
}

// @func 0x001919e0
Unk_SyncActionIf* Unk_SyncActionController::vf_e0()
{
    return this;
}

// @func 0x001919f0
const Unk_SyncActionIf* Unk_SyncActionController::vf_e8() const
{
    return this;
}

// @func 0x00191a00
void Unk_SyncActionController::vf_f0()
{
    SyncVf08();
}

// @func 0x00191a10
float Unk_SyncActionController::vf_f8() const
{
    return 0.0f;
}

// @func 0x00191a20
// UNRESOLVED: the result of CtrlVf60 is discarded [V 0x191a2c].
void Unk_SyncActionController::vf_100()
{
    CtrlVf60();
    SyncVf08();
}

// @func 0x00191a50
// UNRESOLVED: same body as vf_100.
void Unk_SyncActionController::vf_108()
{
    CtrlVf60();
    SyncVf08();
}

// @func 0x00191a80
// @func 0x001926f0 sym=_ZThn24_NK24Unk_SyncActionController8SyncVf50Ev
U32 Unk_SyncActionController::SyncVf50() const
{
    return m_60;
}

// @func 0x00191a90
// @func 0x00192700 sym=_ZThn24_N24Unk_SyncActionController8SyncVf58Ej
void Unk_SyncActionController::SyncVf58(U32 value)
{
    m_60 = value;
}

// @func 0x00191aa0
// @func 0x00192430 sym=_ZThn24_N24Unk_SyncActionController8SyncVf08Ev
void Unk_SyncActionController::SyncVf08()
{
    sub_01928b0(false);
}

// @func 0x00191ab0
// @func 0x00192440 sym=_ZThn24_N24Unk_SyncActionController8SyncVf10Ev
void Unk_SyncActionController::SyncVf10()
{
    SyncVf08();
}

// @func 0x00191ac0
// @func 0x00192450 sym=_ZThn24_N24Unk_SyncActionController8SyncVf18Ev
void Unk_SyncActionController::SyncVf18()
{
    sub_01928b0(true);
}

// @func 0x00191ad0
// @func 0x001925a0 sym=_ZThn24_N24Unk_SyncActionController8SyncVf40Ev
bool Unk_SyncActionController::SyncVf40()
{
    if (!CtrlVf60())
        return false;
    if (!GetA())
        return false;
    if ((void*)sub_05d51a0(GetA()) == (void*)GetCharacter())
        return true;
    if (!GetA())
        return false;
    return (void*)sub_05d51c0(GetA()) == (void*)GetCharacter();
}

// @func 0x00191d10
// @func 0x001925b0 sym=_ZThn24_N24Unk_SyncActionController8SyncVf48Ev
bool Unk_SyncActionController::SyncVf48()
{
    if (!CtrlVf60())
        return false;
    if (!sub_0192830(&m_hA))
        return false;
    return (sub_05d4110(sub_0192830(&m_hA))[0x18] & 2) != 0;
}

// @func 0x00191d60
// @func 0x00192420 sym=_ZThn24_N24Unk_SyncActionController8SyncVf00EP7Process
void Unk_SyncActionController::SyncVf00(Process* pAction)
{
    Unk_NavCharacter* pChar = GetCharacter();
    if (!GetA() && (void*)sub_05d51e0(pAction) == (void*)pChar) {
        Character* pOther = sub_05d51c0(pAction);
        if (GetC() != (Process*)pOther) {
            Unk_SetHandle(m_hC, (Process*)pOther);
            m_78 = Unk_Slot<U32 (*)(void*, Character*)>(pChar, 0xd70)(pChar, pOther);
        }
    }
    if (!GetA() && (void*)sub_05d51c0(pAction) == (void*)pChar) {
        if (Unk_At<U32>(sub_05d4110(pAction), 0x9c))
            RequestVox((Character*)(void*)pChar, Unk_At<U32>(sub_05d4110(pAction), 0x9c), NULL);
    }
    sub_01928b0(false);
    Unk_SetHandle(m_hA, pAction);
    if (!sub_05d41a0(pAction)) {
        if (Unk_AiEntity* pEntity = sub_009c740((Character*)(void*)pChar)) {
            Process* pTarget = Unk_HandleProcess(pEntity->field_38);   // UNRESOLVED: result unused [V 0x191f9f]
            (void)pTarget;
        }
    }
    Process* pCharProc = Unk_NavCharProcess(pChar);
    Unk_SendEvent(0xc6d756dc, pCharProc ? pCharProc->m_pHandle : NULL, pCharProc ? pCharProc->field_8c : 0);
}

// @func 0x001920b0
// @func 0x001927d0 sym=_ZThn24_N24Unk_SyncActionController8SyncVfa8EP7Process
void Unk_SyncActionController::SyncVfa8(Process* p)
{
    Unk_SetHandle(m_hB, p);
}

// @func 0x001920d0
// @func 0x00192460 sym=_ZThn24_N24Unk_SyncActionController8SyncVf20Ev
Process* Unk_SyncActionController::SyncVf20()
{
    return GetA();
}

// @func 0x00192150
// @func 0x001924e0 sym=_ZThn24_N24Unk_SyncActionController8SyncVf28Ev
Process* Unk_SyncActionController::SyncVf28()
{
    return GetA();
}

// @func 0x001921d0
// @func 0x00192560 sym=_ZThn24_NK24Unk_SyncActionController8SyncVf30Ev
Unk_ProcessHandle Unk_SyncActionController::SyncVf30() const
{
    Unk_ProcessHandle h;   // copied field by field: only the low 32 bits of +0x28 [V 0x1921d4]
    h.m_pRec = m_hA.m_pRec;
    h.m_id = m_hA.m_id;
    return h;
}

// @func 0x001921e0
// @func 0x00192570 sym=_ZThn24_NK24Unk_SyncActionController8SyncVf38Ev
bool Unk_SyncActionController::SyncVf38() const
{
    return Unk_HandleLive(m_hA);
}

// @func 0x00192210
// @func 0x00192810 sym=_ZThn24_N24Unk_SyncActionController8SyncVfc0Ev
void Unk_SyncActionController::SyncVfc0()
{
    m_hC.m_pRec = NULL;
    m_hC.m_id = 0;
}

// @func 0x00192220
// @func 0x00192710 sym=_ZThn24_NK24Unk_SyncActionController8SyncVf60Ev
U32 Unk_SyncActionController::SyncVf60() const
{
    return m_44;
}

// @func 0x00192230
// @func 0x00192720 sym=_ZThn24_NK24Unk_SyncActionController8SyncVf68Ev
U32 Unk_SyncActionController::SyncVf68() const
{
    return 3;
}

// @func 0x00192240
// @func 0x00192730 sym=_ZThn24_N24Unk_SyncActionController8SyncVf70Ev
void Unk_SyncActionController::SyncVf70()
{
    ++m_44;
    ++m_40;
}

// @func 0x00192250
// @func 0x00192740 sym=_ZThn24_N24Unk_SyncActionController8SyncVf78Ev
void Unk_SyncActionController::SyncVf78()
{
    m_44 = 0;
}

// @func 0x00192260
// @func 0x00192750 sym=_ZThn24_N24Unk_SyncActionController8SyncVf80Ev
void Unk_SyncActionController::SyncVf80()
{
    ++m_48;
    m_40 = 0;
    U32 range = 3 + 2 * (U32)(m_48 != 0);
    m_4c = sub_0c6f800() % range + 1;
}

// @func 0x001922a0
// @func 0x00192790 sym=_ZThn24_NK24Unk_SyncActionController8SyncVf88Ev
U32 Unk_SyncActionController::SyncVf88() const
{
    return m_48;
}

// @func 0x001922b0
// @func 0x001927a0 sym=_ZThn24_NK24Unk_SyncActionController8SyncVf90Ev
U32 Unk_SyncActionController::SyncVf90() const
{
    return m_4c;
}

// @func 0x001922c0
// @func 0x001927b0 sym=_ZThn24_NK24Unk_SyncActionController8SyncVf98Ev
bool Unk_SyncActionController::SyncVf98() const
{
    return m_5c;
}

// @func 0x001922d0
// @func 0x001927c0 sym=_ZThn24_N24Unk_SyncActionController8SyncVfa0Ev
void Unk_SyncActionController::SyncVfa0()
{
    m_5c = true;
}

// @func 0x001922e0
// @func 0x001927f0 sym=_ZThn24_N24Unk_SyncActionController8SyncVfb0EP7Process
bool Unk_SyncActionController::SyncVfb0(Process* p)
{
    if (!p)
        return false;
    if (GetC() != p)
        return false;
    return GetA() != NULL;
}

// @func 0x00192400
// @func 0x00192800 sym=_ZThn24_NK24Unk_SyncActionController8SyncVfb8Ev
U32 Unk_SyncActionController::SyncVfb8() const
{
    return m_78;
}

// @func 0x00192410
// @func 0x00192820 sym=_ZThn24_N24Unk_SyncActionController8SyncVfc8Ev
Unk_05afd30* Unk_SyncActionController::SyncVfc8()
{
    return &m_80;
}

// @func 0x001928b0
// End the sync: hand the +0x20 process back (melee action: sub_05d5200; otherwise
// ProcessCharacterSyncNew: sub_04b9c70), clear the handle, then reset the character
// (sub_0869fc0 with -1.0 [V 0x10aaf40], sub_00bf0c0).  Roles [I].
void Unk_SyncActionController::sub_01928b0(bool viaMelee)
{
    if (!GetA())
        return;
    Process* pA = GetA();
    if (viaMelee)
        sub_05d5200(pA, Unk_NavCharProcess(GetCharacter()));
    else
        sub_04b9c70((ProcessCharacterSyncNew*)pA, Unk_NavCharProcess(GetCharacter()));
    m_hA.m_pRec = NULL;
    m_hA.m_id = 0;
    if (Character* pChar = GetChar()) {
        sub_0869fc0(pChar, -1.0f);
        sub_00bf0c0(pChar);
    }
}
