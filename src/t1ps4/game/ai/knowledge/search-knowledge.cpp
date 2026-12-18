// t1ps4/src/game/ai/knowledge/search-knowledge.cpp (TU 256, 0x229310..0x22b0b6, 42 functions;
// 42 here).  Reconstruction by o55-gai-9.  Path from the asserts of GetPendingCommandHistory,
// GetIndividualUsedTap and UpdateSearchWalkSpeedScale
// ('c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/knowledge/search-knowledge.cpp').
//
// An NPC's search knowledge (knowledge +0x118, Unk_SearchKnowledge in unk/game-ai.h): what the
// NPC remembers while searching.  The members used here (offsets [V]):
//   +0x1a0  target visibility record (search-knowledge.h, Unk_SkVisibility)
//   +0x290  pending command, +0x300 current command (Unk_SkCommand, 0x70 bytes)
//   +0x370  pending command history, 4 entries, newest first; count +0x530
//           ('m_numPendingCommandHistory' [N])
//   +0x540  {position, direction} history, 24 entries (Unk_SkPosHistory)
//   +0xa30  value history, 16 entries (Unk_SkValueHistory)
//   +0xb00  individual used taps, 8 x 0x40 ('kMaxNumIndividualUsedTap' [N])
//   +0xd00  target approach time ('targetApproachTime:%0.1f' [N]), +0xd10 a direction,
//   +0xd20  a frame, +0xd28 the search look-aim object (search-look-aim.cpp, TU 222)
//   +0x1140 an id with a position (+0x1150)
//   +0x1180 walk speed scale and +0x1184 its rate (UpdateSearchWalkSpeedScale [N])
// The histories' Push / Find are out-of-line members that the knowledge functions also inline.
//
// Names with image evidence: GetPendingCommandHistory, GetIndividualUsedTap,
// UpdateSearchWalkSpeedScale (assert function names).  Everything else keeps placeholders.
//
// UNRESOLVED: the meaning of the command members and kinds (the name tables g_1496510 /
// g_1496540), the callers of the empty functions 0x22ac60 and 0x22af70..0x22afa0 (none found),
// and the use of the text that 0x22afb0 formats (it is discarded).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"      // BoundFrame, Locator
#include "unk/process.h"          // Process, Clock, GetContextProcess, GetProcessDeltaTime, Unk_ProcessFromHandle
#include "unk/game-object.h"      // Character, NdGameObject
#include "unk/particle-ngen.h"    // sub_0007af0
#include "unk/game-ai.h"          // Unk_SearchKnowledge and the members above

#define SEARCH_KNOWLEDGE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/knowledge/search-knowledge.cpp"
#define SEARCH_KNOWLEDGE_H_FILE ".\\game/ai/knowledge/search-knowledge.h"

// Members of the search knowledge by offset (see the file header).
#define SK_AT(T, pSk, off) (*(T*)((U8*)(pSk) + (off)))
#define SK_CAT(T, pSk, off) (*(const T*)((const U8*)(pSk) + (off)))

static inline Unk_SkCommand& Sk_Pending(Unk_SearchKnowledge* pSk) { return SK_AT(Unk_SkCommand, pSk, 0x290); }
static inline Unk_SkCommand& Sk_Current(Unk_SearchKnowledge* pSk) { return SK_AT(Unk_SkCommand, pSk, 0x300); }
static inline Unk_SkCommand* Sk_History(Unk_SearchKnowledge* pSk) { return &SK_AT(Unk_SkCommand, pSk, 0x370); }
static inline I32& Sk_NumHistory(Unk_SearchKnowledge* pSk) { return SK_AT(I32, pSk, 0x530); }
static inline Unk_SkPosHistory& Sk_PosHistory(Unk_SearchKnowledge* pSk) { return SK_AT(Unk_SkPosHistory, pSk, 0x540); }
static inline Unk_SkValueHistory& Sk_ValueHistory(Unk_SearchKnowledge* pSk) { return SK_AT(Unk_SkValueHistory, pSk, 0xa30); }
static inline void*& Sk_LookAim(Unk_SearchKnowledge* pSk) { return SK_AT(void*, pSk, 0xd28); }

// Current clock frame of the context process (1/300 s ticks).
static inline I32 Unk_CurrentFrame()
{
    return GetContextProcess()->field_b0->m_frame;
}
static inline Unk_AiFrame Unk_MakeFrame(I32 value)
{
    Unk_AiFrame f;
    f.m_value = value;
    return f;
}

// @func 0x00229a10
// Relocation of the look-aim pointer +0xd28 when it lies in [lo, hi).
void sub_0229a10(Unk_SearchKnowledge* pSk, I64 delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)Sk_LookAim(pSk);
    if (q < (char*)hi && q >= (char*)lo && q)
        Sk_LookAim(pSk) = q + delta;
}

// @func 0x00229a40
void sub_0229a40(Unk_SearchKnowledge* pSk, Character* pNpc)
{
    void* pLookAim = Sk_LookAim(pSk);
    if (pLookAim != NULL)
        sub_01c1b00(pLookAim, pNpc);
}

// @func 0x00229a60
// Records {position, direction} and the position with the current frame.
void sub_0229a60(Unk_SearchKnowledge* pSk, const Unk_Vec4* pPosDir, const Unk_Vec4* pPos)
{
    Sk_PosHistory(pSk).Push(Unk_MakeFrame(Unk_CurrentFrame()), pPosDir, pPos);
}

// @func 0x00229ba0
// Shifts the entries one place (dropping the oldest when full) and stores the new one first.
void Unk_SkPosHistory::Push(Unk_AiFrame frame, const Unk_Vec4* pPosDir, const Unk_Vec4* pPos)
{
    I32 n = m_count + 1;
    if (n > kMaxCount)
        n = kMaxCount;
    m_count = n;
    for (I32 i = n - 2; i >= 0; i--) {
        m_posDir[i + 1][0] = m_posDir[i][0];
        m_posDir[i + 1][1] = m_posDir[i][1];
        m_frames[i + 1] = m_frames[i];
        m_pos[i + 1] = m_pos[i];
    }
    m_posDir[0][0] = pPosDir[0];
    m_posDir[0][1] = pPosDir[1];
    m_frames[0] = frame;
    m_pos[0] = *pPos;
}

// @func 0x00229cb0
bool sub_0229cb0(Unk_SearchKnowledge* pSk, const Unk_Vec4* pPos, float seconds, float radius, float height)
{
    return Sk_PosHistory(pSk).Find(pPos, seconds, radius, height);
}

// @func 0x00229d90
// True when an entry younger than `seconds` has its position within `height` of pPos vertically
// and within `radius` in XZ.  The entries are newest first, so the walk stops at the first older
// one.
bool Unk_SkPosHistory::Find(const Unk_Vec4* pPos, float seconds, float radius, float height) const
{
    Process* pContext = GetContextProcess();
    if (m_count <= 0)
        return false;
    I32 limit = pContext->field_b0->m_frame - (I32)(seconds * 300.0f);
    __m128 p = pPos->m;
    float py = _mm_cvtss_f32(_mm_movehdup_ps(p));
    for (I32 i = 0; i < m_count; i++) {
        if (m_frames[i].m_value <= limit)
            return false;
        __m128 e = m_posDir[i][0].m;
        float dy = py - _mm_cvtss_f32(_mm_movehdup_ps(e));
        if (height > _mm_cvtss_f32(UnkV_Abs(_mm_set_ss(dy)))) {
            __m128 d = _mm_sub_ps(p, e);
            d = _mm_mul_ps(d, d);
            float distSq = _mm_cvtss_f32(_mm_add_ps(UnkV_Splat0(d), UnkV_Splat2(d)));
            if (radius * radius > distSq)
                return true;
        }
    }
    return false;
}

// Q14: Both entry points read the frame after shifting the history. Pass it by
// reference to preserve that order without a second copy in the search wrapper.
static inline void Sk_PushValue(Unk_SkValueHistory& history, const Unk_AiFrame& frame, I32 value)
{
    I32 n = history.m_count + 1;
    // Q14: Use a strict comparison so a count equal to the limit selects the limit.
    n = n < Unk_SkValueHistory::kMaxCount ? n : Unk_SkValueHistory::kMaxCount;
    history.m_count = n;
    for (I32 i = n - 2; i >= 0; i--) {
        history.m_values[i + 1] = history.m_values[i];
        history.m_frames[i + 1] = history.m_frames[i];
    }
    history.m_values[0] = value;
    history.m_frames[0] = frame;
}

// @func 0x00229e70
void sub_0229e70(Unk_SearchKnowledge* pSk, I32 a1, Unk_AiFrame frame)
{
    Sk_PushValue(Sk_ValueHistory(pSk), frame, a1);
}

// @func 0x00229f10
void Unk_SkValueHistory::Push(Unk_AiFrame frame, I32 value)
{
    Sk_PushValue(*this, frame, value);
}

// @func 0x00229fa0
// New pending command: the previous one (if any) goes to the history; the new one is stamped
// with the current frame and also becomes the current command unless one is current and
// flagged.
void sub_0229fa0(Unk_SearchKnowledge* pSk, const Unk_SkCommand* pCmd)
{
    if (Sk_Pending(pSk).field_04 != 0)
        sub_022a120(pSk, &Sk_Pending(pSk));
    Sk_Pending(pSk) = *pCmd;
    Sk_Pending(pSk).field_08.m_value = Unk_CurrentFrame();
    if (Sk_Current(pSk).field_04 != 0 && !Sk_Current(pSk).field_00) {
        Sk_Current(pSk) = Sk_Pending(pSk);
        Sk_Current(pSk).field_00 = 0;
    }
}

static inline void Sk_CopyCommand(Unk_SkCommand& dst, const Unk_SkCommand* pCmd)
{
    // The first eight bytes are copied together. Later gaps are untouched.
    dst.field_00 = pCmd->field_00;
    __builtin_memmove(dst.pad_01, pCmd->pad_01, sizeof(dst.pad_01));
    dst.field_04 = pCmd->field_04;
    dst.field_08 = pCmd->field_08;
    dst.field_0c = pCmd->field_0c;
    dst.field_10 = pCmd->field_10;
    dst.field_18 = pCmd->field_18;
    dst.field_28 = pCmd->field_28;
    dst.field_20 = pCmd->field_20;
    dst.field_30 = pCmd->field_30;
    dst.field_34 = pCmd->field_34;
    dst.field_40 = pCmd->field_40;
    dst.field_50 = pCmd->field_50;
    dst.field_60 = pCmd->field_60;
}

// @func 0x0022a120
// Adds a command to the front of the 4-entry history.
void sub_022a120(Unk_SearchKnowledge* pSk, const Unk_SkCommand* pCmd)
{
    Unk_SkCommand* pHistory = Sk_History(pSk);
    I32 n = Sk_NumHistory(pSk) + 1;
    if (n > 4)
        n = 4;
    Sk_NumHistory(pSk) = n;
    for (I32 i = n - 2; i >= 0; i--)
        Sk_CopyCommand(pHistory[i + 1], &pHistory[i]);
    Sk_CopyCommand(pHistory[0], pCmd);
}

// @func 0x0022a2d0
void sub_022a2d0(Unk_SearchKnowledge* pSk, const Unk_SkCommand* pCmd)
{
    Sk_CopyCommand(Sk_Current(pSk), pCmd);
    Sk_Current(pSk).field_00 = 0;
}

// @func 0x0022a360
const Unk_SkCommand* GetPendingCommandHistory(const Unk_SearchKnowledge* pSk, I32 index)
{
    RECON_ASSERT(index >= 0 && index < SK_CAT(I32, pSk, 0x530), "index >= 0 && index < m_numPendingCommandHistory",
                 SEARCH_KNOWLEDGE_FILE, "GetPendingCommandHistory", 0x183);
    return &SK_CAT(Unk_SkCommand, pSk, 0x370) + index;
}

// @func 0x0022a3c0
// Moves the pending command (if any) to the history and clears it.
void sub_022a3c0(Unk_SearchKnowledge* pSk)
{
    if (Sk_Pending(pSk).field_04 != 0) {
        sub_022a120(pSk, &Sk_Pending(pSk));
        Sk_Pending(pSk).field_04 = 0;
        Sk_Pending(pSk).field_00 = 0;
    }
}

// @func 0x0022a400
const char* sub_022a400(I32 kind)
{
    // The switch is lowered to the relro name table g_1496510.
    switch (kind) {
    case 0: return "none";
    case 1: return "normal-search";
    case 2: return "assign-graph";
    case 3: return "search-regroup";
    case 4: return "check-dead-body";
    case 5: return "talk-to-no-response-npc";
    default: return "???";
    }
}

// @func 0x0022a620
const char* sub_022a620(I32 kind)
{
    // The switch is lowered to the relro name table g_1496540.
    switch (kind) {
    case 0: return "None";
    case 1: return "BigTurn";
    case 2: return "SolveTrafficJamIdle";
    case 3: return "AutonomousIdle";
    case 4: return "ClearGraphIdle";
    case 5: return "DetectDynamicPathChanged";
    case 6: return "RegroupIdle";
    default: return "???";
    }
}

// @func 0x0022a640
// Flags the current command (if any) with the current frame.
void sub_022a640(Unk_SearchKnowledge* pSk)
{
    if (Sk_Current(pSk).field_04 != 0) {
        Sk_Current(pSk).field_0c = Unk_CurrentFrame();
        Sk_Current(pSk).field_00 = 1;
    }
}

// @func 0x0022a680
void sub_022a680(Unk_SearchKnowledge* pSk)
{
    if (Sk_Current(pSk).field_04 != 0) {
        Sk_Current(pSk).field_04 = 0;
        Sk_Current(pSk).field_00 = 0;
    }
}

// @func 0x0022a960
// Number of individual used taps whose frame is later than now - window.
I32 sub_022a960(const Unk_SearchKnowledge* pSk, Unk_AiFrame now, Unk_AiFrame window)
{
    I32 limit = now.m_value - window.m_value;
    const Unk_SkUsedTap* pTaps = &SK_CAT(Unk_SkUsedTap, pSk, 0xb00);
    I32 count = 0;
    for (I32 i = 0; i < 8; i++)
        count += pTaps[i].m_frame.m_value > limit;
    return count;
}

// @func 0x0022a9e0
Unk_SkUsedTap* GetIndividualUsedTap(Unk_SearchKnowledge* pSk, I32 iIndex)
{
    RECON_ASSERT(iIndex >= 0 && iIndex < 8, "iIndex >= 0 && iIndex < kMaxNumIndividualUsedTap",
                 SEARCH_KNOWLEDGE_FILE, "GetIndividualUsedTap", 0x20e);
    return &SK_AT(Unk_SkUsedTap, pSk, 0xb00) + iIndex;
}

// @func 0x0022ac60
// Empty.  No callers or references; parameters UNRESOLVED.
void sub_022ac60()
{
}

// search-knowledge.h GetNumTargets (inlined).
static inline U32 GetNumTargets(const Unk_SkVisibility* p)
{
    RECON_ASSERT(p->m_iNumTargets >= 0 && p->m_iNumTargets <= Unk_SkVisibility::kMaxNumVisibility,
                 "m_iNumTargets >= 0 && m_iNumTargets <= kMaxNumVisibility", SEARCH_KNOWLEDGE_H_FILE,
                 "GetNumTargets", 0xb5);
    return p->m_iNumTargets;
}

// @func 0x0022ac70
bool sub_022ac70(const Unk_SkVisibility* p, I32 id)
{
    for (U32 i = 0; i < GetNumTargets(p); i++)
        if (p->field_d0[i] == id)
            return p->field_04[i] != 0;
    return true;
}

// @func 0x0022ad00
bool sub_022ad00(const Unk_SkVisibility* p, I32 id)
{
    for (U32 i = 0; i < GetNumTargets(p); i++)
        if (p->field_d0[i] == id && p->field_0c[i] != 0)
            return true;
    return false;
}

// @func 0x0022ada0
void sub_022ada0(Unk_SearchKnowledge* pSk)
{
    SK_AT(float, pSk, 0xd00) = 0.0f;
    SK_AT(Unk_Vec4, pSk, 0xd10) = _mm_setzero_ps();
}

// @func 0x0022adc0
bool sub_022adc0(const Unk_SearchKnowledge* pSk, float f)
{
    return SK_CAT(float, pSk, 0xd00) > f;
}

// @func 0x0022add0
void sub_022add0(Unk_SearchKnowledge* pSk, const Unk_Vec4* pDir, float f)
{
    SK_AT(float, pSk, 0xd00) = f + SK_AT(float, pSk, 0xd00);
    SK_AT(Unk_Vec4, pSk, 0xd10) = *pDir;
}

// @func 0x0022adf0
void sub_022adf0(Unk_SearchKnowledge* pSk, Unk_AiFrame frame)
{
    SK_AT(Unk_AiFrame, pSk, 0xd20).m_value = frame.m_value;
}

// @func 0x0022ae00
Unk_AiFrame sub_022ae00(const Unk_SearchKnowledge* pSk)
{
    return SK_CAT(Unk_AiFrame, pSk, 0xd20);
}

// @func 0x0022ae10
void sub_022ae10(Unk_SearchKnowledge* pSk, U32 id, const Unk_Vec4* pPos)
{
    SK_AT(U32, pSk, 0x1140) = id;
    SK_AT(Unk_Vec4, pSk, 0x1150) = *pPos;
}

// @func 0x0022ae30
void sub_022ae30(Unk_SearchKnowledge* pSk)
{
    SK_AT(U32, pSk, 0x1140) = 0;
    SK_AT(Unk_Vec4, pSk, 0x1150) = _mm_setzero_ps();
}

// @func 0x0022ae50
bool sub_022ae50(const Unk_SearchKnowledge* pSk, U32* pId, Unk_Vec4* pPos)
{
    U32 id = SK_CAT(U32, pSk, 0x1140);
    if (id == 0)
        return false;
    *pId = id;
    *pPos = SK_CAT(Unk_Vec4, pSk, 0x1150);
    return true;
}

// @func 0x0022ae70
// Moves the walk speed scale (+0x1180, rate +0x1184) towards the desired value with a critically
// damped spring of stiffness 5 (exp(-x) approximated by 1 / (1 + x + 0.48 x^2 + 0.235 x^3)).
void UpdateSearchWalkSpeedScale(Unk_SearchKnowledge* pSk, float desiredSpeedScale)
{
    RECON_ASSERT(desiredSpeedScale >= 0.5f && desiredSpeedScale <= 1.5f,
                 "desiredSpeedScale >= 0.5f && desiredSpeedScale <= 1.5f", SEARCH_KNOWLEDGE_FILE,
                 "UpdateSearchWalkSpeedScale", 0x330);
    float dt = GetProcessDeltaTime();
    float x = dt * 5.0f;
    float decay = 1.0f / (x + 1.0f + x * (x * 0.48f) + x * (x * (x * 0.235f)));
    float& value = SK_AT(float, pSk, 0x1180);
    float& rate = SK_AT(float, pSk, 0x1184);
    float change = value - desiredSpeedScale;
    float temp = dt * (rate + change * 5.0f);
    rate = decay * (rate - temp * 5.0f);
    value = decay * (change + temp) + desiredSpeedScale;
}

// @func 0x0022af70
// Empty.  No callers or references; parameters UNRESOLVED.
void sub_022af70()
{
}

// @func 0x0022af80
// Empty.  No callers or references; parameters UNRESOLVED.
void sub_022af80()
{
}

// @func 0x0022af90
// Empty.  No callers or references; parameters UNRESOLVED.
void sub_022af90()
{
}

// @func 0x0022afa0
// Empty.  No callers or references; parameters UNRESOLVED.
void sub_022afa0()
{
}

// @func 0x0022afb0
// Debug remnant: with a positive approach time and a player target, takes both locators and
// formats 'targetApproachTime:%0.1f' into a local buffer; nothing is drawn or kept.
void sub_022afb0(Unk_SearchKnowledge* pSk, Character* pNpc)
{
    if (!(SK_AT(float, pSk, 0xd00) > 0.0f))
        return;
    Unk_AiEntity* pEntity = sub_009c740(pNpc);
    if (pEntity == NULL)
        return;
    Process* pTarget = Unk_ProcessFromHandle(pEntity->field_38.m_pRec, pEntity->field_38.m_id);
    Process* pPlayer = sub_049c950(pTarget);
    if (pPlayer == NULL)
        return;
    Locator locTarget = ((NdGameObject*)pPlayer)->m_boundFrame.GetLocatorWs();
    Locator locNpc = pNpc->m_boundFrame.GetLocatorWs();
    (void)locTarget;
    (void)locNpc;
    char text[64];
    sub_0007af0(text, "targetApproachTime:%0.1f", (double)SK_AT(float, pSk, 0xd00));
}

#include <string.h>
struct Unk_LevelHandle;
struct Level;
void sub_0808290(Unk_LevelHandle*,Level*);
void sub_0898520(void*,const void*);
void sub_01c10f0(void*);
void sub_01c13c0(void*,Character*);


// @func 0x00229310
void sub_0229310(Unk_SearchKnowledge* sk)
{
    auto bytes=(U8*)sk;
    SK_AT(U64,sk,8)=0;
    sk->field_20=sk->field_40=SK_AT(I32,sk,0x50)=0;
    for(int i=0;i<8;++i) memset(bytes+0x120+i*16,0,12);
    SK_AT(U32,sk,0x1a0)=0;
    for(int i=0;i<6;++i) {
        auto& cmd=SK_AT(Unk_SkCommand,sk,0x290+0x70*i);
        cmd.field_00=0;
        cmd.field_04=0;
        cmd.field_08.m_value=cmd.field_0c=0xc0000000;
        cmd.field_10=0;
        cmd.field_18=0;
        sub_0808290((Unk_LevelHandle*)&cmd.field_20,nullptr);
        cmd.field_30=cmd.field_50=0;
        cmd.field_34=g_151a1c8;
        cmd.field_40.m=cmd.field_60.m=_mm_setzero_ps();
    }
    memset(bytes+0x540,0,0x300);
    memset(bytes+0x9c0,0,0x64);
    memset(bytes+0xa70,0,0x58);
    for(int i=0;i<8;++i) {
        int base=0xb00+i*0x40;
        SK_AT(I32,sk,base)=0xc0000000;
        SK_AT(I32,sk,base+4)=-1;
        memset(bytes+base+8,0,12);
    }
    SK_AT(I32,sk,0xd20)=SK_AT(I32,sk,0xd30)=SK_AT(I32,sk,0x1184)=0;
}


// @func 0x00229810
void sub_0229810(Unk_SearchKnowledge* sk,Character* npc)
{
    auto word=[&](I32 off)->I32& {return SK_AT(I32,sk,off);};
    auto clear=[&](I32 off){SK_AT(Unk_Vec4,sk,off).m=_mm_setzero_ps();};
    word(0xac0)=word(0xac4)=word(8)=word(12)=0xc0000000;
    word(4)=(word(4)&0xfffd8000)|0x20000;
    word(0x1140)=0;
    clear(0x1150);
    clear(0xad0);
    SK_AT(Unk_Vec4,sk,0xae0).m=_mm_setr_ps(0,0,0,1);
    word(0xaf0)=-1;
    word(0x50)=word(0x1a0)=word(0xa20)=word(0xab0)=0;
    word(0xab4)=word(0xab8)=word(0xabc)=0xc0000000;
    for(int i=0;i<8;++i) word(0xb00+i*0x40)=0xc0000000;
    auto state=::operator new(0x3d0);
    sub_01c10f0(state);
    SK_AT(void*,sk,0xd28)=state;
    sub_01c13c0(state,npc);
    Sk_NumHistory(sk)=word(0xd30)=word(0xd00)=0;
    clear(0xd10);
    clear(0x30);
    clear(0x10);
    word(0xd20)=word(0x40)=word(0x20)=0xc0000000;
    word(4)&=~0x18000;
    SK_AT(float,sk,0x1160)=SK_AT(float,sk,0x1164)=-1.f;
    word(0x1168)=-1;
    clear(0x1170);
    SK_AT(float,sk,0x1180)=1.f;
    word(0x1184)=0;
    word(0x1188)=word(0)=0x12345678;
}


// @func 0x0022a420
void sub_022a420(Unk_SearchKnowledge* sk)
{
    auto& pending=Sk_Pending(sk);
    if(!pending.field_04) return;
    pending.field_0c=Unk_CurrentFrame();
    pending.field_00=1;
    sub_022a120(sk,&pending);
}


// @func 0x0022a6a0
void sub_022a6a0(Unk_SearchKnowledge* sk,Character* npc,Unk_ActionPack* pack)
{
    int frame=Unk_CurrentFrame();
    U32 id;
    sub_0898520(&id,pack);
    Unk_ProcessHandle owner={};
    if(npc) {
        owner.m_pRec=SK_AT(Unk_ProcessHandleRec*,npc,0x78);
        owner.m_id=SK_AT(U32,npc,0x8c);
    }
    auto loc=SK_AT(BoundFrame,pack,0x20).GetLocatorWs();
    auto taps=&SK_AT(Unk_SkUsedTap,sk,0xb00);
    for(int i=7;i>0;--i) taps[i]=taps[i-1];
    taps[0].m_frame.m_value=frame;
    SK_AT(U32,taps,4)=id;
    SK_AT(Unk_ProcessHandle,taps,8)=owner;
    SK_AT(Locator,taps,0x20)=loc;
}


// @func 0x0022aa40
bool sub_022aa40(Unk_SearchKnowledge* sk,Character*,Unk_ActionPack* pack,float seconds)
{
    U32 id;
    sub_0898520(&id,pack);
    auto pos=SK_AT(BoundFrame,pack,0x20).GetLocatorWs().m_pos;
    I32 cutoff=Unk_CurrentFrame()-I32(seconds*300);
    auto taps=&SK_AT(Unk_SkUsedTap,sk,0xb00);
    int recent=0;
    for(int i=0;i<8;++i) recent+=taps[i].m_frame.m_value>cutoff;
    for(int i=0;i<recent;++i) {
        if(SK_AT(U32,taps+i,4)==id) return false;
        auto delta=pos.m-SK_AT(Unk_Vec4,taps+i,0x20).m;
        if(UnkV_Dot3(delta,delta)[0]<25) return false;
    }
    return true;
}


// @func 0x0022ab60
bool sub_022ab60(void* record,Character* npc)
{
    for(U32 i=0;i<SK_AT(U32,record,0);++i) {
        if(Unk_ProcessFromHandle(SK_AT(Unk_ProcessHandle,record,0xd0+16*i))==npc) return !SK_AT(U8,record,4+i);
    }
    return false;
}
