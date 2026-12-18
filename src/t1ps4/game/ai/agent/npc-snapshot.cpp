// t1ps4/src/game/ai/agent/npc-snapshot.cpp (TU 107, 0xc5de0..0xc6dfd, 11 functions).
// Reconstruction by o55-gagt-1.  Path from the assert file string (RefreshSnapshot 0xc5e89);
// NpcSnapshot / GameCharacterSnapshot from the type registration in the static initialiser
// 0xc6d60 ("NpcSnapshot", parent "GameCharacterSnapshot", 0xee0 bytes); RefreshSnapshot and
// 'pSnapshot' from the assert text.
//
// NpcSnapshot: the per-frame copy of an NPC's state that other processes read without touching
// the NPC (Process +0x80).  The chain is ProcessSnapshot -> NdLocatableSnapshot ->
// NdGameObjectSnapshot -> CharacterSnapshot -> AiCharacterSnapshot -> GameCharacterSnapshot ->
// NpcSnapshot; the three middle classes are not declared in a shared header (their
// constructors are inlined here), so their members are flattened into the file-local
// Unk_NpcSnapshotBase below.  Vtable 0x1480518 (3 slots): +0x00 NdGameObjectSnapshot::vf_00
// (0x7dca10), +0x08 AiCharacterSnapshot's relocation (0x6d21e0, ai-character-snapshot.cpp),
// +0x10 0xc6d50.  UNRESOLVED: slot +0x08 is not reproduced (AiCharacterSnapshot is file-local in
// its TU), so the rebuilt vtable holds ProcessSnapshot::vf_08 there.
//
// The NPC itself (class Npc, vtable 0x147f568, TU 105) has no shared declaration: its members
// are read by offset (UNK_AT) and its virtual slots called by offset (UNK_VCALL).  Field roles
// are INFERRED unless noted.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"           // Process, ProcessSnapshot, Unk_TypeRecordIsA, sub_0beb8e0, ...
#include "unk/ndlib-util.h"        // Unk_TypeRecord
#include "unk/bound-frame.h"       // BoundFrame, Locator
#include "unk/game-object.h"       // NdGameObjectSnapshot, Character, sub_0870f40
#include "unk/game-ai.h"           // Unk_AiEntity, Unk_AiFrame, sub_009c740, ...
#include "unk/ai-controller.h"     // Unk_NavCharacter, sub_08693c0, sub_086b860, ...
#include "unk/nav.h"               // Unk_089faf0, sub_089faf0, NavPolyHandle
#include "unk/joint-modifiers.h"   // Unk_JointModifiers
#include "unk/ndphys.h"            // sub_0909750
#include "unk/gamelib-script.h"    // sub_0898520

void* operator new(size_t size);
void* operator new[](size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }

#define NPC_SNAPSHOT_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/agent/npc-snapshot.cpp"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

// Type record "NpcSnapshot" (0x90 bytes, built by the static initialiser).
Unk_TypeRecord g_156ffc0;

// ---------------------------------------------------------------------------
// Layout.  Offsets [V] from the constructor 0xc6a80 and RefreshSnapshot 0xc5e20.
// ---------------------------------------------------------------------------

// CharacterSnapshot / AiCharacterSnapshot / GameCharacterSnapshot members that the inlined
// constructors write (file-local: no other TU declares them).  INFERRED grouping.
class Unk_NpcSnapshotBase : public NdGameObjectSnapshot
{
public:
    Unk_NpcSnapshotBase(Process* pOwner, StringId32 typeId)
        : NdGameObjectSnapshot(pOwner, typeId)
    {
        // CharacterSnapshot (inline).  +0x12c lies in NdGameObjectSnapshot's declared padding.
        UNK_AT(U32, this, 0x12c) = 0;
        for (int i = 0; i < 10; i++)
            field_154[i] = 0;
        field_1b2 = 0xff;
        // AiCharacterSnapshot (inline).
        field_680 = _mm_setzero_ps();
        field_690 = -1;
        for (int i = 0; i < 8; i++)
            field_694[i] = 0;
        field_6b4 = 0;
        field_6b8 = 0xffff;
        field_6ba = 0xffff;
        field_6bc = 0;
        field_6d4 = 0;
        field_1b0 = 8;
        field_2d8 = new U8[0x80];
        field_2e0 = new U8[0x80];
        field_2e8 = new U8[0x80];
        field_2f0 = new U8[0x80];
    }

    U8       pad_130[0x24];
    U32      field_154[10];   // +0x154 [V] zeroed
    U8       pad_17c[0x34];
    U8       field_1b0;       // +0x1b0 [V] 8
    U8       pad_1b1;
    U8       field_1b2;       // +0x1b2 [V] 0xff
    U8       pad_1b3[0x125];
    U8*      field_2d8;       // +0x2d8 [V] new[0x80]; the four are relocated by 0x6d21e0
    U8*      field_2e0;       // +0x2e0 [V] new[0x80]
    U8*      field_2e8;       // +0x2e8 [V] new[0x80]
    U8*      field_2f0;       // +0x2f0 [V] new[0x80]
    U8       pad_2f8[0x388];
    Unk_Vec4 field_680;       // +0x680 [V] zero
    I32      field_690;       // +0x690 [V] -1
    U32      field_694[8];    // +0x694 [V] zeroed
    U32      field_6b4;       // +0x6b4 [V] 0
    U16      field_6b8;       // +0x6b8 [V] 0xffff
    U16      field_6ba;       // +0x6ba [V] 0xffff
    U32      field_6bc;       // +0x6bc [V] 0
    U8       pad_6c0[0x14];
    U32      field_6d4;       // +0x6d4 [V] 0
};

// 16 bytes copied as one block at +0x6f8 (the constructor clears only the first word). [V]
struct Unk_NpcSnap16
{
    U64 m_a;
    U64 m_b;
};

class NpcSnapshot : public Unk_NpcSnapshotBase
{
public:
    NpcSnapshot(Process* pOwner, StringId32 typeId);   // 0xc6a80
    virtual Unk_ProcessHandle vf_10() const;            // +0x10 0xc6d50

    // GameCharacterSnapshot (tail padding of the base: data size 0x6d8).
    U8                pad_6d8;
    U8                field_6d9;     // +0x6d9 [V] flag bits (game-character.cpp 0x93180)
    U8                pad_6da[2];
    // NpcSnapshot.
    U32               field_6dc;     // +0x6dc [V] sub_08682a0 (nav character +0x940)
    U32               field_6e0;     // +0x6e0 [V] npc +0x1038
    U32               field_6e4;     // +0x6e4 [V] *(npc +0x1000) or 0
    U64               field_6e8;     // +0x6e8 [V] npc +0x1030
    U32               field_6f0;     // +0x6f0 [V] npc +0x1038
    U32               pad_6f4;
    Unk_NpcSnap16     field_6f8;     // +0x6f8 [V] npc +0x1040 (copied as one 16-byte block)
    U32               field_708[6];  // +0x708 [V] npc +0x1050..+0x1064
    U8                field_720_0 : 1;   // +0x720 bit 0 [V] npc +0x1068 bit 0
    U8                pad_720_1 : 7;
    U8                pad_721[7];
    U32               field_728;     // +0x728 [V] sub_0106270(weapon)
    U32               field_72c;     // +0x72c [V] weapon id (sub_00bf460)
    U32               field_730;     // +0x730 [V] sub_06c0f30(weapon)
    U32               field_734;     // +0x734 [V] sub_06c11b0(weapon)
    I32               field_738;     // +0x738 [V] target entity +0x48
    U32               pad_73c;
    Unk_05d2090       field_740;     // +0x740 [V] npc +0x44a8
    U64               pad_748;
    Unk_Vec4          field_750;     // +0x750 [V] target entity +0x200
    Unk_Vec4          field_760;     // +0x760 [V] sub_01a5a10(npc, false)
    I32               field_770;     // +0x770 [V] frame values (0x70000000 / 0xc0000000 defaults)
    I32               field_774;     // +0x774 [V]
    I32               field_778;     // +0x778 [V]
    I32               field_77c;     // +0x77c [V]
    I32               field_780[8];  // +0x780 [V] npc +0x4288..+0x42a4
    Unk_ProcessHandle field_7a0;     // +0x7a0 [V] npc slot +0xb98
    Unk_ProcessHandle field_7b0;     // +0x7b0 [V] npc slot +0x800 (returned by vf_10)
    bool              field_7c0;     // +0x7c0 [V] npc +0xec0 object +0xb8
    bool              field_7c1;     // +0x7c1 [V] npc +0xec0 object slot +0xb8
    bool              field_7c2;     // +0x7c2 [V] target entity flag 0x10000000
    bool              field_7c3;     // +0x7c3 [V] npc slot +0x800 handle is live
    bool              field_7c4;     // +0x7c4 [V]
    bool              field_7c5;     // +0x7c5 [V]
    bool              field_7c6;     // +0x7c6 [V] target entity flag 0x4000
    bool              field_7c7;     // +0x7c7 [V] sub_020d100(target entity)
    bool              field_7c8;     // +0x7c8 [V] joint modifier 1 slot +0x80
    bool              field_7c9;     // +0x7c9 [V] npc +0x5f0 bit 9
    bool              field_7ca;     // +0x7ca [V] IsMoving (sub_0867170)
    bool              field_7cb;     // +0x7cb [V] sub_0869260
    bool              field_7cc;     // +0x7cc [V] npc slot +0xc58
    bool              field_7cd;     // +0x7cd [V] npc slot +0xc50
    bool              field_7ce;     // +0x7ce [V] npc +0x494 bit 1
    bool              field_7cf;     // +0x7cf [V] npc is-a g_15790d0
    bool              field_7d0;     // +0x7d0 [V] npc +0xcd8 bit 9 clear
    bool              field_7d1;     // +0x7d1 [V] (npc +0xf18) +0x85c
    bool              field_7d2;     // +0x7d2 [V] npc slot +0x420
    bool              field_7d3;     // +0x7d3 [V] controller (+0x610 -> +8 -> +0xa8) slot +0x98
    I32               field_7d4;     // +0x7d4 [V] sub_00a07a0
    U32               field_7d8;     // +0x7d8 [V] that controller's slot +0xd8
    U32               pad_7dc;
    Unk_Vec4          field_7e0;     // +0x7e0 [V] that controller's slot +0xe0
    void*             field_7f0;     // +0x7f0 [V] sub_0909750 of the composite body's +0x48
    U32               field_7f8;     // +0x7f8 [V] 4-byte handle built by sub_0898520 (-1 initially)
    float             field_7fc;     // +0x7fc [V] sub_0870f40(npc, false)
    float             field_800;     // +0x800 [V] sub_0870f40(npc, true)
    U8                pad_804[0xc];
    U32               field_810;     // +0x810 [V] count of the block below (nav character +0x600 +0x440)
    U8                pad_814[0xc];
    Unk_Vec4          field_820[64]; // +0x820 [V] copied from that block's +0x10
    bool              field_c20;     // +0xc20 [V] the block was copied
    Unk_089faf0       field_c30;     // +0xc30 [V] nav state (sub_089faf0)
};

// The checked downcast of the two functions 0xc67a0 / 0xc6a40, inlined in RefreshSnapshot.
static inline NpcSnapshot* Unk_AsNpcSnapshot(ProcessSnapshot* p)
{
    if (p == NULL)
        return NULL;
    return Unk_TypeRecordIsA(p->m_pTypeRecord, &g_156ffc0) ? (NpcSnapshot*)p : NULL;
}

// ===========================================================================

// @func 0x000c5de0
// Npc slot +0x170: creates the snapshot through the NpcSnapshot type record.  The slot appears
// in 16 NPC vtables (0x147f6e8, ...).
ProcessSnapshot* sub_00c5de0(Character* self)
{
    return (ProcessSnapshot*)sub_0bebbc0(&g_156ffc0, self, NULL);
}

// @func 0x000c5e00
// INFERRED: the same body as a free function (no references in the image).
ProcessSnapshot* sub_00c5e00(Character* self)
{
    return (ProcessSnapshot*)sub_0bebbc0(&g_156ffc0, self, NULL);
}

// @func 0x000c5e20
// Npc::RefreshSnapshot (slot +0x178 of the NPC vtables; name from the assert text).  The base
// classes' refresh runs first, then the NPC members are copied.
void sub_00c5e20(Character* self, ProcessSnapshot* pSnapshot)
{
    Unk_NavCharacter* pNav = (Unk_NavCharacter*)(void*)self;

    RECON_ASSERT(pSnapshot, "pSnapshot", NPC_SNAPSHOT_FILE, "RefreshSnapshot", 0x28);
    sub_0093180(self, pSnapshot);
    sub_0011170(self, pSnapshot);
    NpcSnapshot* pNpcSnapshot = Unk_AsNpcSnapshot(pSnapshot);

    pNpcSnapshot->field_7c7 = false;
    pNpcSnapshot->field_738 = 0;
    pNpcSnapshot->field_7c6 = false;

    void* pAnim = UNK_AT(void*, self, 0x610);
    void* pA = UNK_VCALL(void*, pAnim, 0x68)(pAnim);
    pNpcSnapshot->field_7c4 = UNK_VCALL(bool, pA, 0x60)(pA);
    void* pB = UNK_AT(void*, UNK_AT(void*, UNK_AT(void*, self, 0x610), 0x8), 0x18);
    pNpcSnapshot->field_7c5 = UNK_VCALL(bool, pB, 0x60)(pB);

    Unk_ProcessHandle h = UNK_VCALL(Unk_ProcessHandle, self, 0x800)(self);
    bool live = false;
    if (h.m_pRec && h.m_id) {
        Process* p = h.m_pRec->m_pProcess;
        live = p && p->field_8c == h.m_id;
    }
    pNpcSnapshot->field_7c3 = live;

    pNpcSnapshot->field_750 = _mm_setzero_ps();
    pNpcSnapshot->field_7c0 = false;
    pNpcSnapshot->field_7c1 = false;
    pNpcSnapshot->field_770 = 0x70000000;
    pNpcSnapshot->field_774 = 0x70000000;
    void* pObj = UNK_AT(void*, self, 0xec0);
    if (pObj) {
        pNpcSnapshot->field_774 = sub_01dec30(pObj).m_value;
        pNpcSnapshot->field_770 = sub_01ded80(pObj, sub_04aac00(0)).m_value;
        pNpcSnapshot->field_7c0 = UNK_AT(bool, pObj, 0xb8);
        pNpcSnapshot->field_7c1 = UNK_VCALL(bool, pObj, 0xb8)(pObj);
    }

    pNpcSnapshot->field_778 = (I32)0xc0000000;
    pNpcSnapshot->field_77c = (I32)0xc0000000;
    pNpcSnapshot->field_7c2 = false;
    Unk_AiEntity* pEntity = sub_009c740(self);
    if (pEntity) {
        if (sub_020d100(pEntity))
            pNpcSnapshot->field_7c7 = true;
        pNpcSnapshot->field_778 = sub_020c9f0(pEntity, UNK_AT(Unk_AiFrame, pEntity, 0x54)).m_value;
        pNpcSnapshot->field_77c = sub_020c9f0(pEntity, sub_020b3c0(pEntity, -1)).m_value;
        pNpcSnapshot->field_7c2 = (Unk_AiEntityFlags(pEntity) >> 28) & 1;
        pNpcSnapshot->field_738 = pEntity->field_48;
        pNpcSnapshot->field_7c6 = (Unk_AiEntityFlags(pEntity) >> 14) & 1;
        pNpcSnapshot->field_750 = UNK_AT(Unk_Vec4, pEntity, 0x200);
    }

    pNpcSnapshot->field_6e8 = UNK_AT(U64, self, 0x1030);
    pNpcSnapshot->field_6f0 = UNK_AT(U32, self, 0x1038);
    pNpcSnapshot->field_6f8 = UNK_AT(Unk_NpcSnap16, self, 0x1040);
    pNpcSnapshot->field_708[0] = UNK_AT(U32, self, 0x1050);
    pNpcSnapshot->field_708[1] = UNK_AT(U32, self, 0x1054);
    pNpcSnapshot->field_708[2] = UNK_AT(U32, self, 0x1058);
    pNpcSnapshot->field_708[3] = UNK_AT(U32, self, 0x105c);
    pNpcSnapshot->field_708[4] = UNK_AT(U32, self, 0x1060);
    pNpcSnapshot->field_708[5] = UNK_AT(U32, self, 0x1064);
    pNpcSnapshot->field_720_0 = UNK_AT(U8, self, 0x1068) & 1;
    pNpcSnapshot->field_6e0 = UNK_AT(U32, self, 0x1038);
    pNpcSnapshot->field_6dc = sub_08682a0(pNav);

    // The handles are copied as pointer + 32-bit id (edx), not as 16 bytes. [V]
    Unk_ProcessHandle h7a0 = UNK_VCALL(Unk_ProcessHandle, self, 0xb98)(self);
    pNpcSnapshot->field_7a0.m_pRec = h7a0.m_pRec;
    pNpcSnapshot->field_7a0.m_id = h7a0.m_id;
    Unk_ProcessHandle h7b0 = UNK_VCALL(Unk_ProcessHandle, self, 0x800)(self);
    pNpcSnapshot->field_7b0.m_pRec = h7b0.m_pRec;
    pNpcSnapshot->field_7b0.m_id = h7b0.m_id;
    pNpcSnapshot->field_7d2 = UNK_VCALL(bool, self, 0x420)(self);
    pNpcSnapshot->field_7d1 = UNK_AT(bool, UNK_AT(void*, self, 0xf18), 0x85c);
    pNpcSnapshot->field_7c9 = (UNK_AT(U16, self, 0x5f0) >> 9) & 1;
    pNpcSnapshot->field_7ce = (UNK_AT(U8, self, 0x494) >> 1) & 1;
    pNpcSnapshot->field_7d0 = !((UNK_AT(U32, self, 0xcd8) >> 9) & 1);
    pNpcSnapshot->field_7cc = UNK_VCALL(bool, self, 0xc58)(self);
    const U32* pCount = UNK_AT(const U32*, self, 0x1000);
    pNpcSnapshot->field_6e4 = pCount ? *pCount : 0;
    for (int i = 0; i < 8; i++)
        pNpcSnapshot->field_780[i] = UNK_AT(I32, self, 0x4288 + 4 * i);

    pNpcSnapshot->field_7c8 = false;
    const Unk_JointModifiers* pMods = UNK_VCALL(const Unk_JointModifiers*, self, 0x310)(self);
    const Unk_JointModifier* pMod = pMods->GetModifier(1);
    if (pMod && UNK_VCALL(bool, pMod, 0x80)((void*)pMod))
        pNpcSnapshot->field_7c8 = true;

    void* pWeapon = UNK_VCALL(void*, self, 0x718)(self);
    pNpcSnapshot->field_728 = sub_0106270(pWeapon);
    pNpcSnapshot->field_72c = sub_00bf460(self);
    if (pWeapon) {
        pNpcSnapshot->field_730 = sub_06c0f30(pWeapon);
        pNpcSnapshot->field_734 = sub_06c11b0(pWeapon);
    } else {
        pNpcSnapshot->field_730 = 0;
        pNpcSnapshot->field_734 = 0;
    }

    pNpcSnapshot->field_7cf = Unk_TypeRecordIsA(self->field_38, &g_15790d0);
    pNpcSnapshot->field_7d4 = sub_00a07a0(self);
    pNpcSnapshot->field_740.m_value = UNK_AT(U64, self, 0x44a8);

    pNpcSnapshot->field_7d3 = false;
    void* pAnim2 = UNK_AT(void*, self, 0x610);
    if (pAnim2) {
        void* pCtl = UNK_AT(void*, UNK_AT(void*, pAnim2, 0x8), 0xa8);
        if (pCtl && UNK_VCALL(bool, pCtl, 0x98)(pCtl)) {
            pNpcSnapshot->field_7d3 = true;
            pNpcSnapshot->field_7d8 = UNK_VCALL(U32, pCtl, 0xd8)(pCtl);
            pNpcSnapshot->field_7e0 = UNK_VCALL(Unk_Vec4, pCtl, 0xe0)(pCtl);
        }
    }

    pNpcSnapshot->field_7cd = UNK_VCALL(bool, self, 0xc50)(self);
    void* pBody = UNK_AT(void*, self, 0x210);
    if (pBody && UNK_AT(U32, pBody, 0x10) != 0) {
        void* pRb = UNK_AT(void*, pBody, 0x48);
        pNpcSnapshot->field_7f0 = pRb ? sub_0909750(pRb) : NULL;
    }

    pNpcSnapshot->field_7ca = sub_0867170(pNav);
    pNpcSnapshot->field_7cb = sub_0869260(pNav);
    U32 hAp;
    sub_0898520(&hAp, sub_0868880(pNav));
    pNpcSnapshot->field_7f8 = hAp;
    pNpcSnapshot->field_7fc = sub_0870f40(self, false);
    pNpcSnapshot->field_800 = sub_0870f40(self, true);

    pNpcSnapshot->field_c20 = false;
    const U8* pBlock = (const U8*)sub_086b860(pNav);
    if (pBlock) {
        pNpcSnapshot->field_810 = *(const U32*)pBlock;
        for (int i = 0; i < 64; i++)
            pNpcSnapshot->field_820[i] = ((const Unk_Vec4*)(pBlock + 0x10))[i];
        pNpcSnapshot->field_c20 = true;
    }

    pNpcSnapshot->field_760 = sub_01a5a10(self, false);
    pNpcSnapshot->field_c30 = sub_089faf0(sub_08693c0(pNav), *self->m_boundFrame.GetParentSpace(), self,
                                          Unk_NavCharPos110(pNav), Unk_NavCharPos110(pNav),
                                          NavPolyHandle(NULL), NavPolyHandle(NULL));
}

// @func 0x000c67a0
// INFERRED: checked downcast ProcessSnapshot* -> NpcSnapshot* (no references in the image).
NpcSnapshot* sub_00c67a0(ProcessSnapshot* p)
{
    NpcSnapshot* pResult = NULL;
    if (p != NULL && Unk_TypeRecordIsA(p->m_pTypeRecord, &g_156ffc0))
        pResult = (NpcSnapshot*)p;
    return pResult;
}

// @func 0x000c67e0
// The snapshot's nav state with the parent space, the two positions and the two poly handles
// replaced.  Caller melee-magnet.cpp 0x5afe30.  [V abi: sret, rsi snapshot, rdx Locator*,
// rcx / r8 vectors, r9 and the stack the handles]
Unk_089faf0 sub_00c67e0(const NpcSnapshot* pSnapshot, const Locator& parentSpace, const Unk_Vec4& pos,
                        const Unk_Vec4& pos2, NavPolyHandle hPoly, NavPolyHandle hPoly2)
{
    Unk_089faf0 state = pSnapshot->field_c30;
    state.m_parentSpace = parentSpace;
    state.m_pos = pos;
    state.field_290 = pos2;
    state.m_hPoly = hPoly.m_id;
    state.field_2a0 = hPoly2.m_id;
    return state;
}

// @func 0x000c69e0 sym=_ZL23NpcSnapshot_TypeFactoryPvS_
// Name: DB 'NpcSnapshot::$TypeFactory' [string-evidence: type record].
__attribute__((used)) static void* NpcSnapshot_TypeFactory(void* a, void* b)
{
    if (b == NULL)
        b = operator new(sizeof(NpcSnapshot));
    return new (b) NpcSnapshot((Process*)a, StringToStringId("NpcSnapshot", true));
}

// @func 0x000c6a30
// The NpcSnapshot type record (46 callers).
const void* sub_00c6a30()
{
    return &g_156ffc0;
}

// @func 0x000c6a40
// INFERRED: const twin of sub_00c67a0 (4 callers in npc-follow.cpp and npc.cpp).
const NpcSnapshot* sub_00c6a40(const ProcessSnapshot* p)
{
    const NpcSnapshot* pResult = NULL;
    if (p != NULL && Unk_TypeRecordIsA(p->m_pTypeRecord, &g_156ffc0))
        pResult = (const NpcSnapshot*)p;
    return pResult;
}

// @func 0x000c6a80 sym=_ZN11NpcSnapshotC2EP7Processj
// NpcSnapshot::NpcSnapshot [DB name].  The base constructors are inlined (see
// Unk_NpcSnapshotBase); +0x740 is constructed out of line (0x5d2090).
NpcSnapshot::NpcSnapshot(Process* pOwner, StringId32 typeId)
    : Unk_NpcSnapshotBase(pOwner, typeId),
      field_6dc(0),
      field_6e8(0),
      field_6f0(0),
      field_728(0),
      field_72c(0),
      field_730(0),
      field_734(0)
{
    field_6f8.m_a = 0;
    field_7b0.m_pRec = NULL;
    field_7b0.m_id = 0;
    field_7c7 = false;
    field_7c9 = false;
    field_7d3 = false;
    field_7d4 = 0;
    field_7f0 = NULL;
    field_770 = 0;
    field_774 = 0;
    field_778 = 0;
    field_77c = 0;
    // The frame values are stored as 0 and then as 0xc0000000 (both stores are in the image).
    for (int i = 0; i < 8; i++)
        field_780[i] = 0;
    field_7a0.m_pRec = NULL;
    field_7a0.m_id = 0;
    field_7d0 = false;
    field_7cc = false;
    field_7cd = false;
    field_7ce = false;
    field_7cf = false;
    field_7f8 = 0xffffffff;
    field_7fc = 0.0f;
    field_810 = 0;
    field_c20 = false;
    for (int i = 0; i < 8; i++)
        field_780[i] = (I32)0xc0000000;
}

// @func 0x000c6d50 sym=_ZNK11NpcSnapshot5vf_10Ev
// Slot +0x10: the handle copied from npc slot +0x800.
Unk_ProcessHandle NpcSnapshot::vf_10() const
{
    // Only the pointer and the 32-bit id are copied (edx), not the whole 16 bytes. [V]
    Unk_ProcessHandle h;
    h.m_pRec = field_7b0.m_pRec;
    h.m_id = field_7b0.m_id;
    return h;
}

// @func 0x000c6d60 sym=_GLOBAL__sub_I_npc_snapshot.cpp
// Static initialiser: four words (0, 150, 300, 300) that nothing in the image reads, then the
// type "NpcSnapshot" (parent "GameCharacterSnapshot", 0xee0 bytes).
// Four words (0x156ffb0..0x156ffbc) stored one by one; meaning UNRESOLVED.
struct Unk_156ffb0
{
    U32 m_value;
    Unk_156ffb0(U32 value) : m_value(value) {}
};
static Unk_156ffb0 s_156ffb0(0);
static Unk_156ffb0 s_156ffb4(0x96);
static Unk_156ffb0 s_156ffb8(0x12c);
static Unk_156ffb0 s_156ffbc(0x12c);
static void RegisterTypes()
{
    static const char kName[] = "NpcSnapshot";
    StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_156ffc0, (void*)kName, id, NpcSnapshot_TypeFactory, 0xee0,
                StringToStringId("GameCharacterSnapshot", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_156ffc0, g_1520448);
}
static struct Unk_Init107 { Unk_Init107() { RegisterTypes(); } } s_init107;

static_assert(offsetof(NpcSnapshot, field_154) == 0x154, "layout");
static_assert(offsetof(NpcSnapshot, field_2d8) == 0x2d8, "layout");
static_assert(offsetof(NpcSnapshot, field_680) == 0x680, "layout");
static_assert(offsetof(NpcSnapshot, field_6d4) == 0x6d4, "layout");
static_assert(offsetof(NpcSnapshot, field_6d9) == 0x6d9, "layout");
static_assert(offsetof(NpcSnapshot, field_740) == 0x740, "layout");
static_assert(offsetof(NpcSnapshot, field_7c0) == 0x7c0, "layout");
static_assert(offsetof(NpcSnapshot, field_820) == 0x820, "layout");
static_assert(offsetof(NpcSnapshot, field_c30) == 0xc30, "layout");
static_assert(offsetof(Unk_089faf0, field_1b0) == 0x1b0, "layout");
static_assert(offsetof(Unk_089faf0, field_200) == 0x200, "layout");
static_assert(offsetof(Unk_089faf0, field_270) == 0x270, "layout");
static_assert(offsetof(Unk_089faf0, field_2a8) == 0x2a8, "layout");
static_assert(sizeof(Unk_089faf0) == 0x2b0, "layout");
static_assert(sizeof(NpcSnapshot) == 0xee0, "layout");
