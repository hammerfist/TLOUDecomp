// speaker-selectors.cpp -- TU 15, 0x1d450..0x1e986, 8 functions.
// Original path (assert file string at 0x108bbab):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/speaker-selectors.cpp
// Reconstructed by o55-caudio-1.
//
// Two dialogue speaker selectors, each a small object holding up to four speaker ids
// (Process +0xa8 user ids):
//   * ClosestToTargetWithVis (vtable vt_1474718): NPCs around a character, sorted by how
//     close each one is to its own current target entity; optionally pruned to those that
//     "know" (have seen within 150 frames) the first one.
//   * NpcAndNearestAlly (vtable vt_1474738): one NPC plus the first nearby character that
//     passes a radius / height test and flag-selected checks.
// Class names: the strings returned by vtable slot 0 (0x1e950 / 0x1e970) and the constructor
// assert's __FUNCTION__ 'ClosestToTargetWithVis'.  Everything else is INFERRED.
// Declarations: unk/common-audio.h (this TU), unk/game-ai.h (NPC / knowledge callees).
#include <string.h>

#include "unk/assert.h"
#include "unk/common-audio.h"
#include "unk/game-ai.h"
#include "unk/game-object.h"
#include "unk/gamelib-script.h"   // sub_0bebb00 (type-record is-a by id)
#include "unk/simd-vec.h"
#include "unk/startup.h"          // g_156a488

#define SPEAKER_SELECTORS_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/speaker-selectors.cpp"

// Virtual call through a slot whose frozen header signature has another type. [I]
#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))

// Scoped write lock on the process critical section (process-critical-section.cpp,
// TU 1215; same declaration as level.cpp, ss-manager.cpp and others: it is defined there
// as a class local to that file, so it cannot live in unk/process.h yet).
struct Unk_ScopedProcessWriteLock
{
    bool m_locked;
    Unk_ScopedProcessWriteLock(const char* file, int line, const char* func);   // 0xa76a80
    ~Unk_ScopedProcessWriteLock();                                              // 0xa76c10
};

// Second dereference of a process handle that the caller has already validated: only the
// access hooks run, the record / id checks do not (0x1d6a1..0x1d6e1).  INFERRED helper.
static inline Process* Unk_HandleProcessNoCheck(const Unk_ProcessHandle& h)
{
    Process* p = h.m_pRec->m_pProcess;
    if (g_177157b | g_177157c)
        CheckProcessAccessConflict(p);
    if (g_177157d)
        RecordProcessAccess(p, "", 0, "");
    __builtin_ia32_lfence();
    p->field_46 = 1;
    __builtin_ia32_sfence();
    return p;
}

// Defined below (0x1e360); called by both NpcAndNearestAlly constructors.
void sub_001e360(bool* pResult, Process* pSpeaker, Process* pCandidate);

static inline void Unk_AddSpeaker(Unk_SpeakerSelector* self, const Process* p)
{
    self->m_speakers[self->m_numSpeakers++] = p->field_a8;
}

static inline bool Unk_IsNpc(const Process* p)
{
    return Unk_TypeRecordIsA(p->field_38, g_156feb0);
}

// @func 0x0001d450 sym=_ZN22ClosestToTargetWithVisC2EP9Characterjj
ClosestToTargetWithVis::ClosestToTargetWithVis(Character* pChar, U32 maxSpeakers, U32 flags)
{
    m_numSpeakers = 0;
    field_1c = maxSpeakers;
    if (pChar == NULL)
        return;

    Unk_ScopedProcessWriteLock lock("", 0, "");

    Process* chars[16];
    Process* sorted[4];
    I32 n = (I32)sub_07c1f30(pChar, 16, chars);
    if ((U32)n < 15)
        chars[n++] = pChar;

    // Insert each NPC that has a target into 'sorted', ordered by the squared distance
    // between the NPC and its target (+1e6 unless the target was seen recently).
    for (U32 i = 0; i != (U32)n; i++) {
        Character* pNpc = sub_0095ba0(chars[i]);
        if (pNpc == NULL || !UNK_VCALL(bool, pNpc, 0x6d0)(pNpc))
            continue;
        Unk_AiEntity* pTarget = sub_009c740(pNpc);
        if (pTarget == NULL || m_numSpeakers > 3)
            continue;

        __m128 bias = sub_020d100(pTarget) ? _mm_setzero_ps() : _mm_set1_ps(1000000.0f);
        Unk_Vec4 npcPos = pNpc->m_boundFrame.GetLocatorWs().m_pos;
        Unk_Vec4 targetPos = sub_020b6c0(pTarget, sub_020cc60(pTarget));

        U32 at = 0;
        if (m_numSpeakers != 0) {
            __m128 d = _mm_sub_ps(targetPos.m, npcPos.m);
            __m128 key = _mm_add_ps(UnkV_Dot3(d, d), bias);
            for (at = 0; at < m_numSpeakers; at++) {
                Character* pOther = sub_0095ba0(sorted[at]);
                Unk_AiEntity* pOtherTarget = sub_009c740(pOther);
                if (Unk_ProcessFromHandle(pOtherTarget->field_38.m_pRec, pOtherTarget->field_38.m_id) == NULL)
                    break;
                Process* pObj = Unk_HandleProcessNoCheck(pOtherTarget->field_38);
                if (!sub_0bebb00(pObj->field_38, 0xa5a63e9b))
                    break;
                Unk_Vec4 otherPos = pOther->m_boundFrame.GetLocatorWs().m_pos;
                Unk_Vec4 otherTargetPos = sub_020b6c0(pOtherTarget, sub_020cc60(pOtherTarget));
                __m128 od = _mm_sub_ps(otherTargetPos.m, otherPos.m);
                if (UnkV_AllTrue(_mm_cmplt_ps(key, UnkV_Dot3(od, od))))
                    break;
            }
        }
        U32 count = m_numSpeakers;
        I32 numMove = (I32)count - (I32)at;
        if (numMove > 0)
            memmove(&sorted[(I32)at + 1], &sorted[(I32)at], (size_t)numMove * sizeof(Process*));
        sorted[(I32)at] = pNpc;
        m_numSpeakers = count + 1;
    }

    if (flags == 0 && m_numSpeakers != 0) {
        if (Character* pFirst = sub_0095ba0(sorted[0])) {
            Unk_AiEntity* pTarget = sub_009c740(pFirst);
            if (pTarget == NULL || !sub_020d100(pTarget))
                m_numSpeakers = 0;
        }
    }

    // Drop (from the back) every speaker whose knowledge has not seen the first one within
    // 150 frames.  The removal copies only the next entry down (original behaviour).
    if (maxSpeakers >= 2 && (flags & 1) && m_numSpeakers != 0) {
        Process* pFirst = sorted[0];
        for (U32 i = m_numSpeakers - 1; i != 0; i--) {
            Character* pNpc = sub_0095ba0(sorted[i]);
            Unk_ProcessHandle h;
            h.m_pRec = pFirst ? pFirst->m_pHandle : NULL;
            h.m_id = pFirst ? pFirst->field_8c : 0;
            Unk_AiEntity* pEntity = GetEntityAssociatedWithGameObject(Unk_NpcKnowledge(pNpc), h);
            if (pEntity && sub_020c9f0(pEntity, pEntity->field_78).m_value < 150)
                continue;
            RECON_ASSERT(m_numSpeakers > 1, "m_numSpeakers > 1", SPEAKER_SELECTORS_FILE,
                         "ClosestToTargetWithVis", 0x9a);
            if (m_numSpeakers > i + 1)
                sorted[i] = sorted[i + 1];
            m_numSpeakers--;
        }
    }

    if (m_numSpeakers > maxSpeakers)
        m_numSpeakers = maxSpeakers;
    for (U32 i = 0; i < m_numSpeakers; i++)
        m_speakers[i] = sorted[i] ? sorted[i]->field_a8 : 0;
}

// @func 0x0001da70 sym=_ZN17NpcAndNearestAllyC2EjP9Characterbff
// INFERRED: the NPC closest to the player (usePlayerDistance) or to its own target, then
// the nearest ally of that NPC (same candidate test as the other constructor).
NpcAndNearestAlly::NpcAndNearestAlly(U32 flags, Character* pPreferred, bool usePlayerDistance,
                                     float radius, float height)
{
    m_numSpeakers = 0;
    Unk_ScopedProcessWriteLock lock("", 0, "");

    Character* pBest = pPreferred;
    {
        Unk_NpcManagerAccess access;
        float bestDist = 3.40282347e+38f;
        for (U32 i = 0; i < access.m_pMgr->m_numNpc; i++) {
            Character* pNpc = (Character*)sub_00c9250(access.m_pMgr, i);
            if (UNK_VCALL(bool, pNpc, 0x6c0)(pNpc) && !(flags & 0x10))
                continue;
            if (sub_009cde0(pNpc))
                continue;
            if (pNpc->field_494 & 2)
                continue;
            if (pPreferred && pPreferred->field_178 != pNpc->field_178 &&
                UNK_VCALL(bool, g_156a488, 0x50)(g_156a488))
                continue;

            Unk_AiEntity* pTarget = sub_009c740(pNpc);
            if (!((pTarget && pTarget->field_48 == 3) || usePlayerDistance))
                continue;

            float dist;
            if (usePlayerDistance && GetPlayer(0)) {
                Unk_Vec4 playerPos = GetPlayer(0)->m_boundFrame.GetLocatorWs().m_pos;
                Unk_Vec4 npcPos = pNpc->m_boundFrame.GetLocatorWs().m_pos;
                __m128 d = _mm_sub_ps(playerPos.m, npcPos.m);
                dist = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
            } else {
                dist = 3.40282347e+38f;
                if (pTarget) {
                    Unk_Vec4 targetPos = sub_020cc60(pTarget);
                    Process* pObj = Unk_ProcessFromHandle(pTarget->field_10.m_pRec, pTarget->field_10.m_id);
                    Unk_Vec4 objPos = ((NdLocatableObject*)pObj)->m_boundFrame.GetLocatorWs().m_pos;
                    __m128 d = _mm_sub_ps(targetPos.m, objPos.m);
                    __m128 sq = _mm_mul_ps(d, d);
                    dist = _mm_cvtss_f32(UnkV_SafeSqrt(_mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq))));
                    if (!sub_020d100(pTarget))
                        dist *= 100.0f;
                }
            }
            if (bestDist > dist)
                pBest = pNpc;
            bestDist = dist < bestDist ? dist : bestDist;
        }
    }

    if (pBest == NULL)
        return;

    __m128 r = radius <= 0.0f ? _mm_set1_ps(50.0f) : _mm_set1_ps(radius);
    __m128 h = height <= 0.0f ? _mm_set1_ps(20.0f) : _mm_set1_ps(height);
    if (!(flags & 2))
        Unk_AddSpeaker(this, pBest);

    Process* list[16];
    I32 n = (I32)sub_07c1f30(pBest, 16, list);
    __m128 r2 = _mm_mul_ps(r, r);
    __m128 h2 = _mm_mul_ps(h, h);
    for (I64 i = 0; i < n; i++) {
        Process* c = list[i];
        if (c == NULL)
            continue;
        if (!(UNK_VCALL(bool, c, 0x6d0)(c) || (UNK_VCALL(bool, c, 0x6c0)(c) && (flags & 0x10))))
            continue;
        bool ok = true;
        Unk_Vec4 cPos = ((Character*)c)->m_boundFrame.GetLocatorWs().m_pos;
        Unk_Vec4 bPos = pBest->m_boundFrame.GetLocatorWs().m_pos;
        __m128 d = _mm_sub_ps(cPos.m, bPos.m);
        __m128 sq = _mm_mul_ps(d, d);
        // NOTE: the height test compares |dy| (not squared) with height squared (original).
        if (UnkV_AllTrue(_mm_cmplt_ps(r2, _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq)))) ||
            UnkV_AllTrue(_mm_cmplt_ps(h2, UnkV_Abs(UnkV_Splat1(d)))))
            ok = false;
        if (ok && (flags & 4) && Unk_IsNpc(c)) {
            I32 s = sub_00a07a0((Character*)c);
            if (s == 18 || s == 19 || s == 22)
                ok = false;
        }
        if (ok && (flags & 8) && Unk_IsNpc(c) && !sub_00c0c80((Character*)c))
            ok = false;
        if (ok && (flags & 1))
            sub_001e360(&ok, pBest, c);
        if (ok) {
            Unk_AddSpeaker(this, c);
            break;
        }
    }
    if ((flags & 2) && m_numSpeakers != 0)
        Unk_AddSpeaker(this, pBest);
}

// @func 0x0001e360
// INFERRED: *pResult = the NPC among (pSpeaker, pCandidate) knows the other one, i.e. its
// knowledge has an entity for it stamped less than 150 frames ago.  The candidate's own
// knowledge is asked first; when the candidate is not an NPC but is of the g_15dfea8 type
// and the speaker is an NPC, the speaker's knowledge is asked about the candidate.
// *pResult is left unchanged when nobody can be asked.
void sub_001e360(bool* pResult, Process* pSpeaker, Process* pCandidate)
{
    Character* pNpc = sub_0095be0(pCandidate);
    Character* pSpeakerNpc = sub_0095be0(pSpeaker);
    Process* pOther = pSpeaker;
    if (pNpc == NULL) {
        bool swap = Unk_TypeRecordIsA(pCandidate->field_38, g_15dfea8) && pSpeakerNpc != NULL;
        pNpc = swap ? pSpeakerNpc : NULL;
        pOther = swap ? pCandidate : NULL;
    }
    if (pNpc != NULL) {
        if (pOther != NULL && Unk_NpcKnowledge(pNpc) != NULL) {
            Unk_ProcessHandle h;
            h.m_pRec = pOther->m_pHandle;
            h.m_id = pOther->field_8c;
            Unk_AiEntity* pEntity = GetEntityAssociatedWithGameObject(Unk_NpcKnowledge(pNpc), h);
            *pResult = pEntity && sub_020c9f0(pEntity, pEntity->field_78).m_value < 150;
        }
    }
}

// @func 0x0001e430 sym=_ZN17NpcAndNearestAllyC2EP9Characterjff
// INFERRED: pNpc plus the first nearby character within radius (XZ) / height that passes
// the flag-selected checks (4: not an NPC in mode 18/19/22, 8: sub_00c0c80, 1: one of the
// two knows the other).  Flag 2 puts pNpc last (only when an ally was found); flag 0x10
// also accepts pNpc when vf_6c0 holds.
NpcAndNearestAlly::NpcAndNearestAlly(Character* pNpc, U32 flags, float radius, float height)
{
    m_numSpeakers = 0;
    if (pNpc == NULL)
        return;

    __m128 r = radius <= 0.0f ? _mm_set1_ps(50.0f) : _mm_set1_ps(radius);
    __m128 h = height <= 0.0f ? _mm_set1_ps(20.0f) : _mm_set1_ps(height);
    if (!(flags & 2) &&
        (UNK_VCALL(bool, pNpc, 0x6d0)(pNpc) || (UNK_VCALL(bool, pNpc, 0x6c0)(pNpc) && (flags & 0x10))))
        Unk_AddSpeaker(this, pNpc);

    Unk_ScopedProcessWriteLock lock("", 0, "");
    Process* list[16];
    I32 n = (I32)sub_07c1f30(pNpc, 16, list);
    __m128 r2 = _mm_mul_ps(r, r);
    __m128 h2 = _mm_mul_ps(h, h);
    for (I64 i = 0; i < n; i++) {
        Process* c = list[i];
        if (c == NULL || !UNK_VCALL(bool, c, 0x6d0)(c))
            continue;
        bool ok = true;
        Unk_Vec4 cPos = ((Character*)c)->m_boundFrame.GetLocatorWs().m_pos;
        Unk_Vec4 nPos = pNpc->m_boundFrame.GetLocatorWs().m_pos;
        __m128 d = _mm_sub_ps(cPos.m, nPos.m);
        __m128 sq = _mm_mul_ps(d, d);
        // NOTE: the height test compares |dy| (not squared) with height squared (original).
        if (UnkV_AllTrue(_mm_cmplt_ps(r2, _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq)))) ||
            UnkV_AllTrue(_mm_cmplt_ps(h2, UnkV_Abs(UnkV_Splat1(d)))))
            ok = false;
        if (ok && (flags & 4) && Unk_IsNpc(c)) {
            I32 s = sub_00a07a0((Character*)c);
            if (s == 18 || s == 19 || s == 22)
                ok = false;
        }
        if (ok && (flags & 8) && Unk_IsNpc(c) && !sub_00c0c80((Character*)c))
            ok = false;
        if (ok && (flags & 1))
            sub_001e360(&ok, pNpc, c);
        if (ok) {
            Unk_AddSpeaker(this, c);
            break;
        }
    }
    if ((flags & 2) && m_numSpeakers != 0 &&
        (UNK_VCALL(bool, pNpc, 0x6d0)(pNpc) || (UNK_VCALL(bool, pNpc, 0x6c0)(pNpc) && (flags & 0x10))))
        Unk_AddSpeaker(this, pNpc);
}

// @func 0x0001e950
const char* ClosestToTargetWithVis::vf_00() const
{
    return "ClosestToTargetWithVis";
}

// @func 0x0001e960
U32 ClosestToTargetWithVis::vf_08() const
{
    return field_1c;
}

// @func 0x0001e970
const char* NpcAndNearestAlly::vf_00() const
{
    return "NpcAndNearestAlly";
}

// @func 0x0001e980
U32 NpcAndNearestAlly::vf_08() const
{
    return 2;
}
