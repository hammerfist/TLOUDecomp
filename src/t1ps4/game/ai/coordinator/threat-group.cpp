// t1ps4/src/game/ai/coordinator/threat-group.cpp (TU 239, 0x1ffa00..0x2014a3, 26 functions).
// Reconstruction by o55-gaico-1.  Path from the assert strings (unique-cpp-path-string).
//
// AiThreatGroup: up to kThreatCapacity (8) entities of an NPC's knowledge (Unk_AiEntity,
// knowledge/entity.cpp) with a count at +0x40 (unk/ai-coordinator.h).  Besides add / remove /
// relocate / get, every function is a query over the threats, mostly "any" / "all" tests on
// entity state; entities of kind (+0x48) 7 are skipped throughout.  Several queries resolve
// the entity's process handle (+0x38) and test it against the type record g_156feb0 (the NPC
// test of unk/game-ai.h); after a checked resolve the original re-reads the handle record
// without the checks (Unk_ProcessFromHandleNoCheck), and in two functions (0x1fffe0, 0x200760)
// resolves it a third time without using the result: both kept as they are.
//
// Names with image evidence ([N], assert texts): AiThreatGroup, kThreatCapacity, m_numThreats,
// AddThreat, GetThreat.  Everything else is a placeholder.
//
// FLOAT CAVEAT: vrsqrtps (unk/simd-vec.h).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/process-handle.h"
#include "unk/game-object.h"      // Character, sub_07be670, sub_07dcbe0, sub_07c2770
#include "unk/gamelib-script.h"   // sub_0bebb00
#include "unk/game-ai.h"
#include "unk/simd-vec.h"
#include "unk/ai-coordinator.h"

#define THREAT_GROUP_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/coordinator/threat-group.cpp"

static inline Process* Unk_ThreatProcess(const Unk_AiEntity* e)
{
    return Unk_ProcessFromHandle(e->field_38.m_pRec, e->field_38.m_id);
}

// @func 0x001ffa00
// UNRESOLVED: 0x1ffa00 and 0x1ffa10 have the same body; one of them may be the constructor.
void AiThreatGroup::sub_01ffa00()
{
    m_numThreats = 0;
}

// @func 0x001ffa10
void AiThreatGroup::sub_01ffa10()
{
    m_numThreats = 0;
}

// @func 0x001ffa20
// Both asserts continue: a NULL entity is still stored, and a full group writes past the
// array (original behaviour).
void AiThreatGroup::AddThreat(Unk_AiEntity* pEntity)
{
    RECON_ASSERTF(pEntity != NULL, "pEntity != NULL", THREAT_GROUP_FILE, "AddThreat", 0x23,
                  "AiThreatGroup::AddThreat(): Attempt to add an invalid threat");
    RECON_ASSERTF(m_numThreats < kThreatCapacity, "m_numThreats < kThreatCapacity",
                  THREAT_GROUP_FILE, "AddThreat", 0x24,
                  "AiThreatGroup::AddThreat(): threat index out of range");
    m_threats[m_numThreats] = pEntity;
    m_numThreats++;
}

// @func 0x001ffb10
// Threat with the largest +0x24 among those whose +0x84 is set and flag 0x100 is on; NULL if
// none (the values must exceed 0xc0000000).  Slots are not tested for NULL.
Unk_AiEntity* AiThreatGroup::sub_01ffb10() const
{
    Unk_AiEntity* pBest = NULL;
    I32 best = (I32)0xc0000000;
    for (I64 i = 0; i < m_numThreats; i++) {
        Unk_AiEntity* e = m_threats[i];
        if (Unk_AiEntityField84(e) != (I32)0xc0000000 && (Unk_AiEntityFlags(e) & 0x100)) {
            I32 v = Unk_AiEntityField24(e);
            if (v > best) {
                best  = v;
                pBest = e;
            }
        }
    }
    return pBest;
}

// @func 0x001ffb60
// Removes the first occurrence; the last threat takes its slot.
void AiThreatGroup::sub_01ffb60(Unk_AiEntity* pEntity)
{
    I64 n = m_numThreats;
    for (I64 i = 0; i < n; i++) {
        if (m_threats[i] == pEntity) {
            m_threats[i] = m_threats[n - 1];
            m_numThreats--;
            return;
        }
    }
}

// @func 0x001ffb90
// Moves the pointers that lie in [lo, hi) by delta (memory relocation).
void AiThreatGroup::sub_01ffb90(I64 delta, char* lo, char* hi)
{
    for (I64 i = 0; i < m_numThreats; i++) {
        char* q = (char*)m_threats[i];
        if (q < hi && q >= lo && q)
            m_threats[i] = (Unk_AiEntity*)(q + delta);
    }
}

// @func 0x001ffbd0
I32 AiThreatGroup::sub_01ffbd0() const
{
    return m_numThreats;
}

// @func 0x001ffbe0
// The index is compared unsigned; an index >= kThreatCapacity asserts and is still read.
Unk_AiEntity* AiThreatGroup::GetThreat(U32 iThreat) const
{
    RECON_ASSERTF(iThreat < (U32)kThreatCapacity, "iThreat < kThreatCapacity", THREAT_GROUP_FILE,
                  "GetThreat", 0x65, "AiThreatGroup::GetThreat(): threat index out of range");
    return m_threats[iThreat];
}

// @func 0x001ffc60
// Any threat with +0x50 == 3, kind != 7 and flag 0x200000.
bool AiThreatGroup::sub_01ffc60() const
{
    for (I64 i = 0; i < m_numThreats; i++) {
        Unk_AiEntity* e = m_threats[i];
        if (e && Unk_AiEntityField50(e) == 3 && e->field_48 != 7
            && (Unk_AiEntityFlags(e) & 0x200000))
            return true;
    }
    return false;
}

// @func 0x001ffca0
// Every threat of kind != 7 has flag 0x4000.
bool AiThreatGroup::sub_01ffca0() const
{
    for (I64 i = 0; i < m_numThreats; i++) {
        Unk_AiEntity* e = m_threats[i];
        if (e && !(Unk_AiEntityFlags(e) & 0x4000) && e->field_48 != 7)
            return false;
    }
    return true;
}

// @func 0x001ffce0
// Every threat of kind != 7 passes sub_020c110.
bool AiThreatGroup::sub_01ffce0() const
{
    for (I64 i = 0; i < m_numThreats; i++) {
        Unk_AiEntity* e = m_threats[i];
        if (e && !sub_020c110(e) && e->field_48 != 7)
            return false;
    }
    return true;
}

// @func 0x001ffd40
// Smallest sub_020c9f0 age of the stamp sub_020b3c0(-1) over the threats passing sub_020d550
// (kind != 7); 0x70000000 when there is none.  Slots are not tested for NULL.
Unk_AiFrame AiThreatGroup::sub_01ffd40() const
{
    Unk_AiFrame result;
    result.m_value = 0x70000000;
    for (I64 i = 0; i < m_numThreats; i++) {
        Unk_AiEntity* e = m_threats[i];
        if (sub_020d550(e) && e->field_48 != 7) {
            Unk_AiFrame age = sub_020c9f0(e, sub_020b3c0(e, -1));
            result = (result.m_value < age.m_value) ? result : age;
        }
    }
    return result;
}

// @func 0x001ffe00
// For every threat of kind != 7: when its process is an NPC (g_156feb0), the NPC's knowledge
// must pass sub_021efd0; otherwise the entity must pass sub_020d150.
bool AiThreatGroup::sub_01ffe00() const
{
    for (I64 i = 0; i < m_numThreats; i++) {
        Unk_AiEntity* e = m_threats[i];
        if (e == NULL || e->field_48 == 7)
            continue;
        if (Unk_ThreatProcess(e)) {
            Process* p = Unk_ProcessFromHandleNoCheck(e->field_38.m_pRec);
            if (Unk_TypeRecordIsA(p->field_38, g_156feb0)) {
                Process* pNpc = Unk_ProcessFromHandleNoCheck(e->field_38.m_pRec);
                if (sub_021efd0(Unk_NpcKnowledge(static_cast<Character*>(pNpc))))
                    continue;
                return false;
            }
        }
        if (e->field_48 != 7 && !sub_020d150(e))
            return false;
    }
    return true;
}

// @func 0x001fffe0
// Every threat of kind != 7 has flag 0x4000; *pOut (cleared first) is set when one of them
// also has flag 0x10000.  The NPC resolve in the loop has no effect on the result.
bool AiThreatGroup::sub_01fffe0(bool* pOut) const
{
    if (pOut)
        *pOut = false;
    for (I64 i = 0; i < m_numThreats; i++) {
        Unk_AiEntity* e = m_threats[i];
        if (e == NULL || e->field_48 == 7)
            continue;
        if (Unk_ThreatProcess(e)) {
            Process* p = Unk_ProcessFromHandleNoCheck(e->field_38.m_pRec);
            if (Unk_TypeRecordIsA(p->field_38, g_156feb0))
                (void)Unk_ThreatProcess(e);   // result unused in the image
        }
        if (e->field_48 == 7)
            continue;
        U32 flags = Unk_AiEntityFlags(e);
        if (!(flags & 0x4000))
            return false;
        if (pOut && (flags & 0x10000))
            *pOut = true;
    }
    return true;
}

// @func 0x002001f0
// Any threat passing sub_020d100 whose process is of type 0xa5a63e9b (sub_0bebb00).
bool AiThreatGroup::sub_02001f0() const
{
    for (I64 i = 0; i < m_numThreats; i++) {
        Unk_AiEntity* e = m_threats[i];
        if (e == NULL || !sub_020d100(e))
            continue;
        if (Unk_ThreatProcess(e)) {
            Process* p = Unk_ProcessFromHandleNoCheck(e->field_38.m_pRec);
            if (sub_0bebb00(p->field_38, 0xa5a63e9b))
                return true;
        }
    }
    return false;
}

// @func 0x00200350
// No threat of kind != 7 has flag 0x200000.
bool AiThreatGroup::sub_0200350() const
{
    for (I64 i = 0; i < m_numThreats; i++) {
        Unk_AiEntity* e = m_threats[i];
        if (e && e->field_48 != 7 && (Unk_AiEntityFlags(e) & 0x200000))
            return false;
    }
    return true;
}

// @func 0x00200390
void AiThreatGroup::sub_0200390()
{
    for (I64 i = 0; i < m_numThreats; i++) {
        if (m_threats[i])
            sub_020d050(m_threats[i]);
    }
}

// @func 0x002003e0
// Any threat (kind != 7) whose process is a Character accepting pObj's bounding sphere
// (sub_07c2770; the sphere is recomputed for every threat).
bool AiThreatGroup::sub_02003e0(NdGameObject* pObj) const
{
    for (I64 i = 0; i < m_numThreats; i++) {
        Unk_AiEntity* e = m_threats[i];
        if (e == NULL || e->field_48 == 7)
            continue;
        Character* pChar = (Character*)sub_07be670(Unk_ThreatProcess(e));
        if (pChar == NULL)
            continue;
        Unk_Vec4 sphere = sub_07dcbe0(pObj);
        if ((U8)sub_07c2770(pChar, (U64)(uintptr_t)&sphere))
            return true;
    }
    return false;
}

// @func 0x00200510
// Any threat that is an NPC whose current target (sub_021ce40 of its knowledge) is pTarget,
// with that target's +0x28 stamp younger than 0x258 (kind of the threat != 7).
bool AiThreatGroup::sub_0200510(Process* pTarget) const
{
    for (I64 i = 0; i < m_numThreats; i++) {
        Unk_AiEntity* e = m_threats[i];
        if (e == NULL)
            continue;
        Character* pNpc = sub_0095ba0(Unk_ThreatProcess(e));
        if (pNpc == NULL)
            continue;
        Unk_AiEntity* pTargetEntity = sub_021ce40(Unk_NpcKnowledge(pNpc));
        if (pTargetEntity == NULL || e->field_48 == 7)
            continue;
        if (Unk_ThreatProcess(pTargetEntity) != pTarget)
            continue;
        if (sub_020c9f0(pTargetEntity, Unk_AiEntityField28(pTargetEntity)).m_value < 0x258)
            return true;
    }
    return false;
}

// @func 0x002006e0
// Any threat (kind != 7) whose +0x28 stamp is younger than 0x96.
bool AiThreatGroup::sub_02006e0() const
{
    for (I64 i = 0; i < m_numThreats; i++) {
        Unk_AiEntity* e = m_threats[i];
        if (e && e->field_48 != 7 && sub_020c9f0(e, Unk_AiEntityField28(e)).m_value < 0x96)
            return true;
    }
    return false;
}

// @func 0x00200760
// Largest sub_020d080(threat, 300) over all slots, -1 when empty.  sub_020d080 is called for
// every slot, also NULL ones and kind 7; the NPC resolve before it has no effect on the
// result (kept from the image).
I32 AiThreatGroup::sub_0200760() const
{
    I32 best = -1;
    for (I64 i = 0; i < m_numThreats; i++) {
        Unk_AiEntity* e = m_threats[i];
        if (e && e->field_48 != 7 && Unk_ThreatProcess(e)) {
            Process* p = Unk_ProcessFromHandleNoCheck(e->field_38.m_pRec);
            if (Unk_TypeRecordIsA(p->field_38, g_156feb0))
                (void)Unk_ThreatProcess(e);   // result unused in the image
        }
        Unk_AiFrame limit;
        limit.m_value = 300;
        I32 r = sub_020d080(e, limit);
        best = (best >= r) ? best : r;
    }
    return best;
}

// @func 0x00200940
// Any threat of kind other than 4 and 7 whose +0x80 stamp is younger than 0x96.
bool AiThreatGroup::sub_0200940() const
{
    for (I64 i = 0; i < m_numThreats; i++) {
        Unk_AiEntity* e = m_threats[i];
        if (e && e->field_48 != 4 && e->field_48 != 7
            && sub_020c9f0(e, Unk_AiEntityField80(e)).m_value < 0x96)
            return true;
    }
    return false;
}

// @func 0x00200bc0
// Any threat that is an NPC process (name id 0x4dc31f45, type g_156feb0) and either
//   - changed its +0x5b8 stamp less than 300 ticks ago, or
//   - knows the player (entity not rejected by sub_020ec50) seen within 900 (sub_020d0c0), or,
//     when flag is clear, has pTarget as current target seen within 900.
// The original computes a small status (1 true, 4 next threat, 2 false at the end) of an
// inlined helper; the returns below are that status decoded.
bool AiThreatGroup::sub_0200bc0(Process* pTarget, bool flag) const
{
    Character* pPlayer = GetPlayer(0);
    for (I64 i = 0; i < m_numThreats; i++) {
        Unk_AiEntity* e = m_threats[i];
        if (e == NULL)
            continue;
        Process* p = Unk_ThreatProcess(e);
        if (p == NULL || p->field_30 != 0x4dc31f45)
            continue;
        if (!Unk_TypeRecordIsA(p->field_38, g_156feb0))
            continue;
        Character* pNpc = static_cast<Character*>(p);
        if (pNpc->field_b0->m_frame - pNpc->field_5b8 < 300)
            return true;

        void* pKnowledge = Unk_NpcKnowledge(pNpc);
        if (pKnowledge == NULL)
            continue;
        Unk_ProcessHandle hPlayer;
        hPlayer.m_pRec = NULL;
        hPlayer.m_id   = 0;
        if (pPlayer) {
            hPlayer.m_pRec = pPlayer->m_pHandle;
            hPlayer.m_id   = pPlayer->field_8c;
        }
        Unk_AiEntity* pPlayerEntity = GetEntityAssociatedWithGameObject(pKnowledge, hPlayer);
        if (pPlayerEntity == NULL || sub_020ec50(pPlayerEntity))
            continue;
        Unk_AiFrame limit;
        limit.m_value = 900;
        if (sub_020d0c0(pPlayerEntity, -1, limit))
            return true;
        if (flag)
            continue;

        Unk_AiEntity* pTargetEntity = sub_009c740(pNpc);
        if (pTargetEntity == NULL || sub_020ec50(pTargetEntity))
            continue;
        if (Unk_ThreatProcess(pTargetEntity) != pTarget)
            continue;
        Unk_AiFrame limit2;
        limit2.m_value = 900;
        if (sub_020d0c0(pTargetEntity, -1, limit2))
            return true;
    }
    return false;
}

// @func 0x00201360
// Distance (splatted) from pos to the nearest threat (kind != 7), measured to sub_020b6c0 of
// the threat's position; FLT_MAX when none.  *ppNearest (if given) receives that threat.
Unk_Vec4 AiThreatGroup::sub_0201360(const Unk_Vec4& pos, Unk_AiEntity** ppNearest) const
{
    Unk_Vec4 result(_mm_set1_ps(3.40282347e+38f));
    __m128 best = _mm_set1_ps(3.40282347e+38f);
    Unk_AiEntity* pNearest = NULL;
    for (I64 i = 0; i < m_numThreats; i++) {
        Unk_AiEntity* e = m_threats[i];
        if (e == NULL || e->field_48 == 7)
            continue;
        Unk_Vec4 p = sub_020cc60(e);
        Unk_Vec4 q = sub_020b6c0(e, p);
        __m128 d = _mm_sub_ps(q.m, pos.m);
        __m128 dist = UnkV_SafeSqrt(UnkV_Dot3(d, d));
        if (UnkV_AllTrue(_mm_cmplt_ps(dist, best))) {
            best     = dist;
            pNearest = e;
            result.m = dist;
        }
    }
    if (ppNearest)
        *ppNearest = pNearest;
    return result;
}

#include "unk/game-net.h"
#include "unk/bound-frame.h"

Character* sub_05d51c0(void*);
Unk_AiEntity* sub_021cab0(void*,Unk_ProcessHandle);


// @func 0x002009d0
bool sub_02009d0(AiThreatGroup* group, Unk_ProcessHandle target)
{
    if (!group->m_numThreats)
        return false;
    for (I32 i = 0; i < group->m_numThreats; ++i) {
        auto entity = group->m_threats[i];
        if (!entity)
            continue;
        Unk_ScopedProcessWriteLock lock("", 0, "");
        auto h = entity->field_38;
        I32 member;
        {
            Unk_NpcManagerAccess2 access;
            auto p = h.m_pRec ? h.m_pRec->m_pProcess : nullptr;
            U32 id = p && p->field_8c == h.m_id ? h.m_id : 0;
            member = sub_00d3680(access.m_pMgr, id);
        }
        if (member == -1)
            continue;
        if (auto n = sub_0095be0(Unk_ProcessFromHandle(h.m_pRec, h.m_id)))
            if (auto seen = sub_00bab90(n, target))
                if (!sub_020ec50(seen))
                    return false;
    }
    return true;
}


// @func 0x00200e90 sym=_Z11sub_0200e90P13AiThreatGroupb
bool sub_0200e90(AiThreatGroup* group, bool ignoreDistance)
{
    auto player = GetPlayer(0);
    for (I32 i = 0; i < group->m_numThreats; ++i) {
        auto entity = group->m_threats[i];
        if (!entity)
            continue;
        auto n = (Character*)Unk_ThreatProcess(entity);
        if (!n || *(U32*)((U8*)n+0x30) != 0x72294e11 || !Unk_TypeRecordIsA(n->field_38, g_156feb0))
            continue;
        auto current = sub_009c740(n);
        if (n->field_b0->m_frame - *(I32*)((U8*)n+0x5b8) < 300)
            return true;
        auto knowledge = *(void**)((U8*)n+0xf40);
        if (!current || !knowledge)
            continue;
        Unk_ProcessHandle handle{};
        if (player) {
            handle.m_pRec = player->m_pHandle;
            handle.m_id = player->field_8c;
        }
        auto seen = sub_021cab0(knowledge, handle);
        if (!seen || sub_020ec50(seen) || (((U8*)seen)[0x1fd] & 0x40))
            continue;

        auto distance = [&]() {
            auto here = ((BoundFrame*)((U8*)n+0xd0))->GetLocatorWs().m_pos;
            auto there = ((BoundFrame*)((U8*)player+0xd0))->GetLocatorWs().m_pos;
            auto d = there.m - here.m;
            return __builtin_sqrtf(UnkV_Dot3(d,d)[0]);
        };
        auto table = *(void***)n;
        if (((bool (*)(Character*))table[0xce0/8])(n)) {
            bool special = *(U32*)((U8*)n+0x1038) == 0x507aebad;
            float range = distance();
            if ((!ignoreDistance && range > 7.5f && !special) || current->field_48 != 3 || sub_020ec50(current))
                continue;
            if (special && (ignoreDistance || range < 15.0f))
                return true;
            Unk_BoxedValue answer{}, args[4]{};
            sub_0a71ca0(&answer, nullptr, 0, 0x4a884ea9, n->m_pHandle, n->field_8c,
                        args, args+1, args+2, args+3);
            if (answer.m_type && (U8)answer.m_value)
                return true;
            auto melee = ((void* (*)(Character*))(*(void***)n)[0x7f8/8])(n);
            if (melee && sub_05d51c0(melee) == n)
                return true;
        } else if (ignoreDistance || distance() <= 12.0f) {
            Unk_AiFrame limit;
            limit.m_value = 900;
            if (sub_020d0c0(current, -1, limit))
                return true;
        }
    }
    return false;
}
