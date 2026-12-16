// shared/src/gamelib/gameplay/character-manager.cpp (TU 807, 0x7c92d0..0x7ca467, 21 functions).
// Reconstruction by recon-obj-c (Phase 3d).  Path from the assert strings.
//
// The character manager: a singleton (s_pSingleton = g_1645d10) holding a handle per
// registered Character (m_maxCharacterCount slots, m_characterCount used) and an
// intrusive list of listeners told about every Register / UnRegister.  It also finds
// characters by user id (with three special ids), filters them by a team/mask test and
// sorts a list by distance, and drives the per-frame leg raycasters (players first).
//
// Names with image evidence (assert strings): Init, GetCharacter, Register, UnRegister
// (DB), GetCharacterHandle; the members m_maxCharacterCount, m_characterCount and
// s_pSingleton.  The class name is UNRESOLVED (Unk_CharacterManager).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/game-object.h"
#include "unk/msg.h"          // ScopedTempAllocator
#include "unk/startup.h"      // g_1524a70, PushAllocator, PopAllocator

void* operator new(size_t size);
void* operator new[](size_t size);

#define CHARACTER_MANAGER_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/character-manager.cpp"

// ---------------------------------------------------------------------------
// External functions (signatures from the call sites; roles [I]).
// ---------------------------------------------------------------------------
struct SsContext;
SsContext* sub_0761c10();                                  // context of the active script job
void*      GetGroupInstance(SsContext* pCtx, I32 index);   // 0x762560 [DB name]
Process*   sub_0774bd0(void* pGroupInstance);              // owner process of a group instance [I]
// sub_07ce520 (relation test) and g_1645f10 (Unk_FactionTable): unk/game-object.h, TU 811 section
void       sub_07bb980(void* pLegRaycaster);               // character-leg-raycaster.cpp: per-frame update
void       sub_07bbc50(void* pLegRaycaster);               // character-leg-raycaster.cpp
extern Unk_TypeRecord g_1645530;                           // "Character"
extern Unk_Vec4 g_1645d20;                                 // sort origin of sub_07c9b70

// Virtual call through a slot whose frozen header signature has another type. [I]
#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))

static inline Process* Unk_HandleProcess(const Unk_ProcessHandle& h)
{
    return Unk_ProcessFromHandle(h.m_pRec, h.m_id);
}

// ===========================================================================

// @func 0x007c92d0
// Name: 'Init' [string-evidence: assert function name, expression 's_pSingleton == NULL'].
void Unk_CharacterManager::Init(U32 maxCount)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0x39;
    PushAllocator(&ctx, "", 0, "");
    RECON_ASSERT(g_1645d10 == NULL, "s_pSingleton == NULL", CHARACTER_MANAGER_FILE, "Init", 0x1c);
    g_1645d10 = new Unk_CharacterManager(maxCount);
    PopAllocator();
}

// @func 0x007c93f0
Unk_CharacterManager::Unk_CharacterManager(U32 maxCount)
{
    m_maxCharacterCount = maxCount;
    m_characterCount = 0;
    m_listenerCount = 0;
    m_listeners.m_pNext = &m_listeners;
    m_listeners.m_pPrev = &m_listeners;
    Unk_ProcessHandle* p = new Unk_ProcessHandle[maxCount];
    m_pHandles = p;
    m_characterCount = 0;
    m_listeners.m_pNext = &m_listeners;
    m_listeners.m_pPrev = &m_listeners;
}

// @func 0x007c94a0
// INFERRED: kill every registered character and forget them (listeners stay linked).
void sub_07c94a0(Unk_CharacterManager* self)
{
    for (int i = 0; i < self->m_characterCount; i++) {
        if (Process* p = self->GetCharacter(i))
            sub_0a7f5b0(p);
    }
    self->m_characterCount = 0;
    self->m_listeners.m_pNext = &self->m_listeners;
    self->m_listeners.m_pPrev = &self->m_listeners;
}

// @func 0x007c9500
// Name: 'GetCharacter' [string-evidence: assert function name].
Process* Unk_CharacterManager::GetCharacter(U32 index)
{
    RECON_ASSERT(index < m_maxCharacterCount, "index < m_maxCharacterCount", CHARACTER_MANAGER_FILE,
                 "GetCharacter", 0xd3);
    return Unk_HandleProcess(m_pHandles[index]);
}

// @func 0x007c95d0
// INFERRED: drop the handles whose process is gone (swap with the last entry).
void sub_07c95d0(Unk_CharacterManager* self)
{
    for (U32 i = 0; i < (U32)self->m_characterCount; i++) {
        Unk_ProcessHandle& h = self->m_pHandles[i];
        if (h.m_pRec && h.m_id && h.m_pRec->m_pProcess && h.m_pRec->m_pProcess->field_8c == h.m_id)
            continue;
        I32 last = self->m_characterCount--;
        h.m_id = self->m_pHandles[last - 1].m_id;
        h.m_pRec = self->m_pHandles[last - 1].m_pRec;
    }
}

// @func 0x007c9650
// INFERRED: empty member.
void sub_07c9650(Unk_CharacterManager* self)
{
    (void)self;
}

// @func 0x007c9660
// Name: 'Register' [string-evidence: assert function name].
void Unk_CharacterManager::Register(Process* pChar)
{
    RECON_ASSERT((U32)m_characterCount < m_maxCharacterCount, "m_characterCount < m_maxCharacterCount",
                 CHARACTER_MANAGER_FILE, "Register", 0x5d);
    for (U32 i = 0; i < (U32)m_characterCount; i++) {
        if (GetCharacter(i) == pChar) {
            RECON_ASSERT(false, "false", CHARACTER_MANAGER_FILE, "Register", 0x67);
            return;   // already registered: the assert path ends at the epilogue (0x7c97ad)
        }
    }
    I32 n = m_characterCount;
    if ((U32)n < m_maxCharacterCount) {
        m_characterCount = n + 1;
        m_pHandles[n].m_pRec = pChar ? pChar->m_pHandle : NULL;
        m_pHandles[n].m_id = pChar ? pChar->field_8c : 0;
    }
    for (Unk_CharacterListener* l = m_listeners.m_pNext; l != &m_listeners; l = l->m_pNext)
        l->OnRegister(pChar);
    RECON_ASSERT((U32)m_characterCount <= m_maxCharacterCount, "m_characterCount <= m_maxCharacterCount",
                 CHARACTER_MANAGER_FILE, "Register", 0x76);
}

// @func 0x007c97c0
// Name: DB 'UnRegister' [string-evidence: assert function name].  Removes every handle
// of pChar (searching from the end); listeners are told when one was removed.
bool Unk_CharacterManager::UnRegister(Process* pChar)
{
    bool removed = false;
    for (I32 i = m_characterCount; i > 0;) {
        i--;
        if (Unk_HandleProcess(m_pHandles[i]) != pChar)
            continue;
        RECON_ASSERT(m_characterCount > 0, "m_characterCount > 0", CHARACTER_MANAGER_FILE, "UnRegister", 0x85);
        I32 last = m_characterCount--;
        m_pHandles[i].m_id = m_pHandles[last - 1].m_id;
        m_pHandles[i].m_pRec = m_pHandles[last - 1].m_pRec;
        removed = true;
        i = m_characterCount;
    }
    if (removed) {
        for (Unk_CharacterListener* l = m_listeners.m_pNext; l != &m_listeners; l = l->m_pNext)
            l->OnUnRegister(pChar);
    }
    RECON_ASSERT(m_characterCount >= 0, "m_characterCount >= 0", CHARACTER_MANAGER_FILE, "UnRegister", 0x96);
    return removed;
}

// @func 0x007c99c0
// INFERRED: find a character by user id.  Special ids: 0xffb75566 = the owner of the
// running script's group instance, 0x236341ed / 0x27a25c5a = the game interface's
// objects 1 / 0 (slot +0x60).
void* sub_07c99c0(void* pMgr, StringId32 id)
{
    Unk_CharacterManager* self = (Unk_CharacterManager*)pMgr;
    switch (id) {
    case 0xffb75566: {
        void* inst = GetGroupInstance(sub_0761c10(), -1);
        if (inst == NULL)
            return NULL;
        Process* p = sub_0774bd0(inst);
        if (p == NULL || !Unk_TypeRecordIsA(p->field_38, &g_1645530))
            return NULL;
        return p;
    }
    case 0x236341ed:
        return sub_07be670(UNK_VCALL(Process*, g_1524a70.field_00, 0x60, U32)(g_1524a70.field_00, 1));
    case 0x27a25c5a:
        return sub_07be670(UNK_VCALL(Process*, g_1524a70.field_00, 0x60, U32)(g_1524a70.field_00, 0));
    }
    for (U32 i = 0; i < (U32)self->m_characterCount; i++) {
        Process* p = self->GetCharacter(i);
        if (p && p->field_a8 == id)
            return p;
    }
    return NULL;
}

// @func 0x007c9ac0
// INFERRED: find a character by its type id (+0x30).
Process* sub_07c9ac0(Unk_CharacterManager* self, StringId32 typeId)
{
    for (int i = 0; i < self->m_characterCount; i++) {
        Process* p = self->GetCharacter(i);
        if (p && p->field_30 == typeId)
            return p;
    }
    return NULL;
}

// @func 0x007c9b10
// Name: 'GetCharacterHandle' [string-evidence: assert function name].
Unk_ProcessHandle Unk_CharacterManager::GetCharacterHandle(U32 index)
{
    RECON_ASSERT(index < m_maxCharacterCount, "index < m_maxCharacterCount", CHARACTER_MANAGER_FILE,
                 "GetCharacterHandle", 0xda);
    return m_pHandles[index];
}

// @func 0x007c9c00 sym=_ZL11sub_07c9c00P7ProcessS0_
// INFERRED: sort comparator: -1 when a is nearer to g_1645d20 than b, else 1.
__attribute__((used)) static int sub_07c9c00(Process* a, Process* b)
{
    Locator la = ((NdLocatableObject*)a)->m_boundFrame.GetLocatorWs();
    __m128 da = _mm_sub_ps(g_1645d20.m, la.m_pos.m);
    da = _mm_mul_ps(da, da);
    __m128 sa = UnkV_Splat0(_mm_add_ps(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(da), 1)),
                                       _mm_add_ps(da, _mm_permute_ps(da, 0x39))));
    Locator lb = ((NdLocatableObject*)b)->m_boundFrame.GetLocatorWs();
    __m128 db = _mm_sub_ps(g_1645d20.m, lb.m_pos.m);
    db = _mm_mul_ps(db, db);
    __m128 sb = UnkV_Splat0(_mm_add_ps(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(db), 1)),
                                       _mm_add_ps(db, _mm_permute_ps(db, 0x39))));
    return _mm_movemask_ps(_mm_cmplt_ps(sa, sb)) == 0xf ? -1 : 1;
}

typedef int (*Unk_CompareFn)(Process* a, Process* b);
void sub_07ca090(Process** pList, U32 count, Unk_CompareFn cmp, I32* pStack, U32 stackBytes);

// @func 0x007c9b70
// INFERRED: sort pList[0..count) by distance to *pPos.
void sub_07c9b70(void* pMgr, const Unk_Vec4* pPos, Process** pList, U32 count)
{
    (void)pMgr;
    if (count == 0)
        return;
    g_1645d20 = *pPos;
    if (count >= 2) {
        ScopedTempAllocator alloc("", 0, "");
        I32* stack = (I32*)operator new[]((U64)count * 8);
        sub_07ca090(pList, count, sub_07c9c00, stack, count * 8);
    }
    g_1645d20 = Unk_Vec4(_mm_setzero_ps());
}

// @func 0x007c9cb0
// INFERRED: collect up to max characters that are not vf_6c0 (dead [I]) and pass the
// relation test against `team` (field_178), into pOut; returns the count.
I32 sub_07c9cb0(void* pMgr, U8 team, Process** pOut, U32 max)
{
    Unk_CharacterManager* self = (Unk_CharacterManager*)pMgr;
    U32 n = 0;
    U32 count = (U32)self->m_characterCount;
    for (U32 i = 0; i != count; i++) {
        Process* p = self->GetCharacter(i);
        if (p == NULL || UNK_VCALL(bool, p, 0x6c0)(p))
            continue;
        bool ok = g_1645f10.sub_07ce520(((NdGameObject*)p)->field_178, team);
        if (n < max && ok)
            pOut[n++] = p;
    }
    return (I32)n;
}

// @func 0x007c9d70
// INFERRED: per-frame leg raycaster update (sub_07bb980), the two player objects of the
// game interface (slot +0x68 with 0 / 1) first, then everybody else.
void sub_07c9d70(Unk_CharacterManager* self)
{
    Unk_ProcessHandle p0 = UNK_VCALL(Unk_ProcessHandle, g_1524a70.field_00, 0x68, U32)(g_1524a70.field_00, 0);
    Unk_ProcessHandle p1 = UNK_VCALL(Unk_ProcessHandle, g_1524a70.field_00, 0x68, U32)(g_1524a70.field_00, 1);
    for (U32 i = 0; i < (U32)self->m_characterCount; i++) {
        Unk_ProcessHandle h = self->GetCharacterHandle(i);
        if (h.m_pRec == NULL || h.m_id == 0)
            continue;
        Process* p = h.m_pRec->m_pProcess;
        if (p == NULL || p->field_8c != h.m_id)
            continue;
        if (g_177157c | g_177157b)
            CheckProcessAccessConflict(p);
        if (g_177157d)
            RecordProcessAccess(p, "", 0, "");
        if ((h.m_pRec == p0.m_pRec && h.m_id == p0.m_id) || (h.m_pRec == p1.m_pRec && h.m_id == p1.m_id)) {
            if (void* r = UNK_VCALL(void*, p, 0x680)(p))
                sub_07bb980(r);
        }
    }
    for (U32 i = 0; i < (U32)self->m_characterCount; i++) {
        Unk_ProcessHandle h = self->GetCharacterHandle(i);
        if (h.m_pRec == NULL || h.m_id == 0)
            continue;
        Process* p = h.m_pRec->m_pProcess;
        if (p == NULL || p->field_8c != h.m_id)
            continue;
        if ((h.m_pRec == p0.m_pRec && h.m_id == p0.m_id) || (h.m_pRec == p1.m_pRec && h.m_id == p1.m_id))
            continue;
        if (g_177157c | g_177157b)
            CheckProcessAccessConflict(p);
        if (g_177157d)
            RecordProcessAccess(p, "", 0, "");
        if (void* r = UNK_VCALL(void*, p, 0x680)(p))
            sub_07bb980(r);
    }
}

// @func 0x007c9fd0
// INFERRED: sub_07bbc50 on every character's leg raycaster (vf_680).
void sub_07c9fd0(Unk_CharacterManager* self)
{
    for (U32 i = 0; i < (U32)self->m_characterCount; i++) {
        Process* p = self->GetCharacter(i);
        if (p == NULL)
            continue;
        if (void* r = UNK_VCALL(void*, p, 0x680)(p))
            sub_07bbc50(r);
    }
}

// @func 0x007ca030
// INFERRED: link a listener at the head of the list.
void sub_07ca030(Unk_CharacterManager* self, Unk_CharacterListener* l)
{
    l->m_pNext = l;
    Unk_CharacterListener* first = self->m_listeners.m_pNext;
    l->m_pNext = first;
    l->m_pPrev = &self->m_listeners;
    first->m_pPrev = l;
    l->m_pPrev->m_pNext = l;
}

// @func 0x007ca060
// INFERRED: empty function.
void sub_07ca060()
{
}

// @func 0x007ca070
void Unk_CharacterListener::OnRegister(Process* pChar)
{
    (void)pChar;
}

// @func 0x007ca080
void Unk_CharacterListener::OnUnRegister(Process* pChar)
{
    (void)pChar;
}

// @func 0x007ca090
void sub_07ca090(Process** list, U32 count, Unk_CompareFn cmp, I32* stack, U32 stackBytes)
{
    // QuickSort [N]. The image uses a one-based stack of pending ranges.
    auto swap = [&](I32 a, I32 b) {
        Process* temp = list[a];
        list[a] = list[b];
        list[b] = temp;
    };
    I32 low = 0, high = I32(count) - 1, top = 0;
    for (;;) {
        if (high - low < 7) {
            for (I32 i = low + 1; i <= high; ++i) {
                Process* key = list[i];
                I32 j = i;
                while (j > 0 && cmp(list[j - 1], key) > 0) {
                    list[j] = list[j - 1];
                    --j;
                }
                list[j] = key;
            }
            if (!top)
                return;
            high = stack[top--];
            low = stack[top--];
            continue;
        }

        // Sort the two sentinels and the pivot, then partition from both ends.
        swap((low + high) >> 1, low + 1);
        if (cmp(list[low], list[high]) > 0)
            swap(low, high);
        if (cmp(list[low + 1], list[high]) > 0)
            swap(low + 1, high);
        if (cmp(list[low], list[low + 1]) > 0)
            swap(low, low + 1);
        Process* pivot = list[low + 1];
        I32 i = low + 1, j = high;
        for (;;) {
            while (i < j && cmp(list[i + 1], pivot) < 0)
                ++i;
            ++i;
            while (j > i && cmp(list[j - 1], pivot) > 0)
                --j;
            --j;
            if (j < i)
                break;
            swap(i, j);
        }
        list[low + 1] = list[j];
        list[j] = pivot;

        top += 2;
        RECON_ASSERT(top <= I32(stackBytes), "jstack <= (I32)bufferSize",
                     ".\\corelib/util/bigsort.h", "QuickSort", 0x4f);
        if (high - i + 1 >= j - low) {
            stack[top] = high;
            stack[top - 1] = i;
            high = j - 1;
        } else {
            stack[top] = j - 1;
            stack[top - 1] = low;
            low = i;
        }
    }
}
