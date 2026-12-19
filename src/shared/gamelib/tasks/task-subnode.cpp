// shared/src/gamelib/tasks/task-subnode.cpp (TU 849, 0x835e00..0x837fa5, 70 functions).
// Path from the assert file string (PreResetter Init, 0x837c80).  Reconstructed by o55-gtask-1.
//
// The subnodes of a task graph (Unk_TaskNode, unk/gamelib-tasks.h): state changes (m_state +0x60:
// 0 initial, 1, 2 started, 3 completed, 4), the continue target (the entry of the continue table
// +0xa0 matching the continue id +0x7c, else the default +0x98), the level / spawner checks used
// before a subnode starts, the processes a subnode owns (+0x30 completion process, +0x40 state
// script, +0x50 start / PreResetter process), and the walkers over neighbouring subnodes through
// the TU 847 visitors.  The manager (task-graph-mgr.cpp, TU 848) is reached through
// m_pDef->m_pGraph->m_pMgr; its listener (+0xa8) is told about every change.
//
// PreResetter is a Process (type record g_164a918, parent "Process", 0x10000; data size 0x100)
// with one state "Active" (record g_164a9a8, priority 6).  0x8368f0 spawns it when a subnode is
// played with a delay: the Active state fades (setting 0x98) over the delay and then plays the
// subnode again with no delay, and kills itself.
//
// Names with image evidence: PreResetter, Active (registration strings and DB names), Init
// (assert function name), info.m_pUserData (assert text), SwitchToSPLevel (DB name of the
// callee).  Everything else is a placeholder or INFERRED.
#include <stddef.h>
#include <stdint.h>
#include <immintrin.h>

#include "unk/assert.h"
#include "unk/process.h"        // Process, Unk_SpawnInfo_14ed1f0, sub_0a80bb0, sub_0a7f5c0, g_1769bb0
#include "unk/process-handle.h"
#include "unk/simd-vec.h"       // Unk_Vec4, Unk_Mat44
#include "unk/bound-frame.h"    // Locator
#include "unk/level.h"          // Level, WantLoadInfo, Unk_WantLoadList, level-manager lookups
#include "unk/game-object.h"    // Unk_StateRecord, Unk_ProcessStateObj, sub_001b9a0, sub_0a802a0
#include "unk/gamelib-tasks.h"
#include "unk/save.h"           // g_saveMgr, sub_0810aa0, sub_0810ac0, g_1647ac0 / g_1647ac4
#include "unk/script.h"         // EvalEx, Unk_ScriptValue, sub_0bbf0b0 / sub_0bbf160 / sub_0bbf1b0
#include "unk/state-script.h"   // g_1642b90, sub_07762f0, sub_0777390, SsProcess
#include "unk/sfx-process.h"    // g_1622210, sub_070bad0, sub_0736d50
#include "unk/ndlib-io.h"       // sub_0a4d280, sub_0bc8410, sub_0bc8aa0, sub_0bc8260
#include "unk/ndlib-util.h"     // StringToStringId

void* operator new(size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }

#define TASK_SUBNODE_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/tasks/task-subnode.cpp"

// ---------------------------------------------------------------------------
// File-local views of game globals (slots not declared in the shared headers).
// ---------------------------------------------------------------------------

// Game interface (g_1524a70.field_00) slots +0xc0 / +0xd0 (bool, no arguments) and the I32 at
// +0x2f30. [V]  Raw slot calls as in tu_0815.cpp; roles UNRESOLVED.
static inline bool Unk_GameIfaceBool(U32 slotOffset)
{
    Unk_GameIface* gi = Unk_GetGameIface();
    typedef bool (*Fn)(Unk_GameIface*);
    return ((Fn)(*(void***)gi)[slotOffset / 8])(gi);
}
static inline I32 Unk_GameIface2f30()
{
    return *(const I32*)((const U8*)Unk_GetGameIface() + 0x2f30);
}

// Object at g_1524a70+0x10 (inside the struct's padding): byte +0x32 and slot +0x08. [V]
class Unk_1524a70_10
{
public:
    virtual void       vf_00();
    virtual StringId32 vf_08();     // [V 0x83683e] U32 result
    U8 pad_08[0x32 - 0x08];
    U8 field_32;                    // +0x32 [V]
};
static inline Unk_1524a70_10* Unk_Get1524a70_10()
{
    return *(Unk_1524a70_10* const*)((const U8*)&g_1524a70 + 0x10);
}
// U32 at g_1524a70.field_18 + 0x58 (inside Unk_1524a70_18's padding). [V 0x83736c]
static inline U32 Unk_Get1524a70_18_58()
{
    return *(const U32*)((const U8*)g_1524a70.field_18 + 0x58);
}

static inline void Unk_SetHandle(Unk_ProcessHandle* h, Process* p)
{
    Unk_ProcessHandleRec* rec = NULL;
    U32 id = 0;
    if (p) {
        rec = p->m_pHandle;
        id = p->field_8c;
    }
    h->m_pRec = rec;
    h->m_id = id;
}

// ---------------------------------------------------------------------------
// PreResetter (type record g_164a918, state record g_164a9a8).
// ---------------------------------------------------------------------------

// User data of the PreResetter spawn info (0x18 bytes, built on the stack by 0x8368f0). [V]
struct Unk_PreResetParams      // first 16 bytes, copied as one block by Init [V 0x837cdc]
{
    Unk_TaskNode* m_pNode;     // +0x00
    float         m_delay;     // +0x08 seconds (frames / 300)
    I32           m_mode;      // +0x0c
};
struct Unk_PreResetData
{
    Unk_PreResetParams m_params;   // +0x00
    U8                 m_flag;     // +0x10
    U8                 pad_11[3];
    StringId32         m_continueId;   // +0x14
};

class PreResetter : public Process   // vtable 0x14e3dc8, 0x100 bytes
{
public:
    PreResetter() {}
    virtual ~PreResetter();
    virtual void vf_58();                                // 0x8368e0 go to "Active"
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);     // 0x837c80 Init [N]

    class Active;

    Unk_PreResetParams m_params;     // +0xc8 [V]
    U8                 m_flag;       // +0xd8 [V] flush the load registry once before the end
    U8                 pad_d9[3];
    StringId32         m_continueId; // +0xdc [V]
    U8                 m_flushed;    // +0xe0 [V]
    U8                 pad_e1[0x1f];
};

class PreResetter::Active : public Unk_ProcessStateObj   // vtable 0x14e3f58
{
public:
    virtual ~Active();
    virtual void Update();                               // 0x837d70
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);
};

// Dynamic initialiser stores 0 (first statement of the static initialiser 0x837ef0), so the
// object has a non-trivial constructor.  Type and name INFERRED.
struct Unk_TaskFrameStamp
{
    I32 m_value;
    Unk_TaskFrameStamp() : m_value(0) {}
};
static Unk_TaskFrameStamp s_164a914;   // frame (field_18->field_90.m_frame) of the last saving completion

Unk_TypeRecord  g_164a918;   // type record "PreResetter"
Unk_StateRecord g_164a9a8;   // state record PreResetter "Active"
void*           g_164a9f8;   // subnode being replayed in mode 5 (cleared by task command 2, TU 848)

static bool s_1520718 = true;   // .data 0x1520718, set by 0x837b80

// ---------------------------------------------------------------------------

// @func 0x00835e00
// INFERRED: transform of the first spawner (ids +0x1c, +0x18, +0x00 of the link) found in a
// loaded level: rotation rows from the locator's quaternion, translation row (pos, 1).
bool sub_0835e00(Unk_Mat44* pOut, const Unk_TaskNodeLink* pLink, Level* pLevel)
{
    if (!pLevel)
        return false;
    if (!sub_079bb70(pLevel))
        return false;
    Locator loc;
    if (EntitySpawner* p = sub_079d520(pLevel, pLink->field_1c))
        loc = sub_0795d20(p);
    else if (EntitySpawner* p = sub_079d520(pLevel, pLink->field_18))
        loc = sub_0795d20(p);
    else if (EntitySpawner* p = sub_079d520(pLevel, pLink->field_00))
        loc = sub_0795d20(p);
    else
        return false;

    // Lane shuffles 9 = (y,z,x,x), 0x12 = (z,x,y,x); same sequence as anim-data.cpp SetLocator.
    const __m128 q = loc.m_rot.m;
    const __m128 zero = _mm_setzero_ps();
    __m128 q2 = _mm_add_ps(q, q);
    __m128 qyzx = _mm_permute_ps(q, 0x09);
    __m128 qzxy = _mm_permute_ps(q, 0x12);
    __m128 sq = _mm_mul_ps(q, q2);
    __m128 w2 = UnkV_Splat3(q2);
    __m128 sum = _mm_add_ps(_mm_mul_ps(qzxy, q2), _mm_mul_ps(qyzx, w2));
    __m128 dif = _mm_sub_ps(_mm_mul_ps(qyzx, q2), _mm_mul_ps(qzxy, w2));
    __m128 diag = _mm_sub_ps(_mm_sub_ps(_mm_set1_ps(1.0f), _mm_permute_ps(sq, 0x09)),
                             _mm_permute_ps(sq, 0x12));
    sum = _mm_blend_ps(sum, zero, 8);
    dif = _mm_blend_ps(dif, zero, 8);
    diag = _mm_blend_ps(diag, zero, 8);

    Unk_Mat44 m;
    m.row[0].m = _mm_blend_ps(_mm_blend_ps(sum, diag, 1), dif, 4);
    m.row[1].m = _mm_blend_ps(_mm_blend_ps(diag, dif, 1), sum, 4);
    m.row[2].m = _mm_blend_ps(_mm_blend_ps(dif, sum, 1), diag, 4);
    m.row[3].m = _mm_blend_ps(loc.m_pos.m, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    *pOut = m;
    return true;
}

// @func 0x00835f70
// INFERRED: both levels of the subnode's task (its +0x18 id and the id of the pair from
// 0x833d90) are known to the level manager (sub_07a0450), or unset.
bool sub_0835f70(Unk_TaskNode* pNode)
{
    Unk_TaskNodeDef* pDef = pNode->m_pDef;
    StringId32 id = pDef->field_18;
    Unk_TaskLevelRef ref = sub_0833d90(pDef);
    return (id == 0 || sub_07a0450(Unk_GetLevelMgr(), id)) &&
           (ref.m_id == 0 || sub_07a0450(Unk_GetLevelMgr(), ref.m_id));
}

// @func 0x00835fd0
// INFERRED: world position of the continue target's spawner in the subnode's level.
bool sub_0835fd0(Unk_TaskNode* pNode, Unk_Vec4* pPosOut)
{
    if (sub_08360e0(pNode) && pNode->field_20) {
        const Unk_TaskNodeLink* pLink = sub_08360e0(pNode);
        Level* pLevel = sub_079f680(Unk_GetLevelMgr(), pNode->field_20);
        Unk_Mat44 m;
        if (sub_0835e00(&m, pLink, pLevel)) {
            *pPosOut = m.row[3];
            return true;
        }
    }
    return false;
}

// @func 0x008360e0
// Continue target: the table entry for the active continue id, else the default.
Unk_TaskNodeLink* sub_08360e0(Unk_TaskNode* pNode)
{
    Unk_TaskNodeLink* p = pNode->m_continueId ? sub_0836460(pNode, pNode->m_continueId) : NULL;
    return p ? p : pNode->m_pDefault;
}

// @func 0x008361a0 sym=_ZL11sub_08361a0PvjS_
// Visitor: count the subnodes with flag 0x10.
static bool sub_08361a0(void* a, U32 b, void* pUser)
{
    Unk_TaskNode* p = sub_0833650(a, b);
    if (p->m_flags88 & 0x10)
        ++*(I32*)pUser;
    return true;
}

// @func 0x00836140
// INFERRED: number of flag-0x10 subnodes reached from this one (walk 0x832fb0), minus one,
// at least 0.
I32 sub_0836140(Unk_TaskNode* pNode)
{
    I32 count = 0;
    Unk_TaskNodeDef* pDef = pNode->m_pDef;
    sub_0832fb0(pDef->m_pGraph, pDef->m_id, pNode->m_kind, sub_08361a0, &count, true);
    I32 n = count - 1;
    return n < 0 ? 0 : n;
}

// @func 0x00836190
StringId32 sub_0836190(Unk_TaskNode* pNode)
{
    return pNode->m_kind;
}

// @func 0x00836220 sym=_ZL11sub_0836220PvjS_
// Visitor: remember the first subnode with flag 0x10 and stop.
static bool sub_0836220(void* a, U32 b, void* pUser)
{
    Unk_TaskNode* p = sub_0833650(a, b);
    Unk_TaskNode** ppOut = (Unk_TaskNode**)pUser;
    if ((p->m_flags88 & 0x10) && *ppOut == NULL) {
        *ppOut = p;
        return false;
    }
    return true;
}

// @func 0x008361d0
// INFERRED: first flag-0x10 subnode reached from this one.
Unk_TaskNode* sub_08361d0(Unk_TaskNode* pNode, bool b)
{
    Unk_TaskNode* pFound = NULL;
    Unk_TaskNodeDef* pDef = pNode->m_pDef;
    sub_0832fb0(pDef->m_pGraph, pDef->m_id, pNode->m_kind, sub_0836220, &pFound, b);
    return pFound;
}

// @func 0x00836250
void sub_0836250(Unk_TaskNode* pNode, Unk_TaskNodeVisitFn fn, void* pUser, bool b)
{
    sub_0833780(pNode->m_pDef, pNode->m_kind, fn, pUser, b);
}

// @func 0x00836270
// INFERRED: request the subnode's script module (allocation context 0x12) once.
void sub_0836270(Unk_TaskNode* pNode)
{
    if (pNode->m_scriptId && !(pNode->field_64 & 2)) {
        Unk_AllocContext ctx;
        ctx.field_00 = 0x12;
        sub_0bbf0b0(pNode->m_scriptId, &ctx);
        pNode->field_64 |= 2;
    }
}

// @func 0x008362b0
// INFERRED: release the script module requested by 0x836270.
void sub_08362b0(Unk_TaskNode* pNode)
{
    if (pNode->m_scriptId && (pNode->field_64 & 2)) {
        sub_0bbf160(pNode->m_scriptId);
        pNode->field_64 &= ~2;
    }
}

// @func 0x008362e0
// INFERRED: false when the reset (0x836340) applies: modes 1 / 5 on a non-initial subnode with
// flag 0x80, or a mode other than 2 on a state-1 subnode.
bool sub_08362e0(Unk_TaskNode* pNode, U32 mode)
{
    U32 state = pNode->m_state;
    if ((mode == 1 || mode == 5) && state != 0 && (pNode->m_flags88 & 0x80))
        return false;
    return state != 1 || mode == 2;
}

// @func 0x00836310
// The caller is task-graph.cpp 0x833070.  Note: this runs the reset when 0x8362e0 returns true,
// the opposite of 0x8368f0's inlined use of the same test (kept as compiled).
void sub_0836310(Unk_TaskNode* pNode, U32 mode)
{
    if (sub_08362e0(pNode, mode))
        sub_0836340(pNode, mode);
}

// @func 0x00836340
// INFERRED: reset: remove from the manager's list, back to state 0, kill the three processes,
// release the script module; mode 2 also clears the continue id and +0x64..+0x69.
void sub_0836340(Unk_TaskNode* pNode, U32 mode)
{
    sub_0835510(pNode->m_pDef->m_pGraph->m_pMgr, pNode);
    sub_08363f0(pNode, 0);
    sub_0a7f5c0(pNode->m_hProcess50.m_pRec, pNode->m_hProcess50.m_id);
    sub_0a7f5c0(pNode->m_hProcess30.m_pRec, pNode->m_hProcess30.m_id);
    sub_0a7f5c0(pNode->m_hProcess40.m_pRec, pNode->m_hProcess40.m_id);
    sub_0736d50();
    sub_08362b0(pNode);
    if (mode == 2) {
        pNode->m_continueId = 0;
        pNode->field_68 = 0;
        pNode->field_64 = 0;
        pNode->field_66 = 0;
    }
}

// @func 0x008363f0
// Set the state; a change marks the graph (+0x70).
void sub_08363f0(Unk_TaskNode* pNode, U32 state)
{
    if (pNode->m_state != state) {
        pNode->m_state = state;
        pNode->m_pDef->m_pGraph->field_70 = 1;
    }
}

// @func 0x00836410
// Set the active continue id; unless `quiet`, tell the manager's listener (slot +0x30).
void sub_0836410(Unk_TaskNode* pNode, StringId32 continueId, bool quiet, bool a, bool b)
{
    pNode->m_continueId = continueId;
    if (!quiet)
        pNode->m_pDef->m_pGraph->m_pMgr->m_pListener->vf_30(pNode, continueId, a, b);
}

// @func 0x00836450
StringId32 sub_0836450(Unk_TaskNode* pNode)
{
    return pNode->m_continueId;
}

// @func 0x00836460
// Target of the continue-table entry with this id (NULL when absent).
Unk_TaskNodeLink* sub_0836460(Unk_TaskNode* pNode, StringId32 continueId)
{
    const Unk_TaskContinueTable* pTable = pNode->m_pContinues;
    if (pTable) {
        for (I64 i = 0; i < pTable->m_count; ++i) {
            if (pTable->m_pEntries[i].m_id == continueId)
                return pTable->m_pEntries[i].m_pTarget;
        }
    }
    return NULL;
}

// @func 0x008364b0
I32 sub_08364b0(Unk_TaskNode* pNode)
{
    const Unk_TaskContinueTable* pTable = pNode->m_pContinues;
    return pTable ? pTable->m_count : 0;
}

// @func 0x008364d0
Unk_TaskContinueEntry* sub_08364d0(Unk_TaskNode* pNode, I32 i)
{
    return &pNode->m_pContinues->m_pEntries[i];
}

// Body of 0x836630, inlined at every use in this TU (the out-of-line copy is not called here).
// INFERRED: written as an inline helper to reproduce that.
static inline bool Unk_TargetHasFlag6(Unk_TaskNode* pNode)
{
    if (!sub_08360e0(pNode))
        return false;
    return (sub_08360e0(pNode)->field_3c & 6) != 0;
}

struct Unk_TaskFindCtx   // 0x8364f0 / 0x836750 [V]
{
    bool          m_b;        // +0x00
    Unk_TaskNode* m_pFound;   // +0x08
};
static bool sub_0836750(Unk_TaskNode* pNode, void* pUser);

// @func 0x008364f0
// INFERRED: this subnode when its continue target has flag 1|2, the mask of 0x8366f0 is clear
// and (with b) the default target has no flag 3; otherwise the first such subnode reached by
// the walk 0x833780.
Unk_TaskNode* sub_08364f0(Unk_TaskNode* pNode, bool b)
{
    if (Unk_TargetHasFlag6(pNode) && !sub_08366f0(pNode) && !(b && sub_0836730(pNode)))
        return pNode;
    Unk_TaskFindCtx ctx;
    ctx.m_b = b;
    ctx.m_pFound = NULL;
    sub_0833780(pNode->m_pDef, pNode->m_kind, sub_0836750, &ctx, true);
    return ctx.m_pFound;
}

// @func 0x00836630
// Continue target present with flag bits 1|2.
bool sub_0836630(Unk_TaskNode* pNode)
{
    return Unk_TargetHasFlag6(pNode);
}

// @func 0x008366f0
// Flags mask 0x800001 when game interface slot +0xd0 says so, else 1.
bool sub_08366f0(Unk_TaskNode* pNode)
{
    U64 mask = Unk_GameIfaceBool(0xd0) ? 0x800001 : 1;
    return (pNode->m_flags88 & mask) != 0;
}

// @func 0x00836730
// Default target present with flag bit 3.
bool sub_0836730(Unk_TaskNode* pNode)
{
    const Unk_TaskNodeLink* p = pNode->m_pDefault;
    return p ? (p->field_3c & 8) != 0 : false;
}

// @func 0x00836750 sym=_ZL11sub_0836750P12Unk_TaskNodePv
static bool sub_0836750(Unk_TaskNode* pNode, void* pUser)
{
    Unk_TaskFindCtx* pCtx = (Unk_TaskFindCtx*)pUser;
    if (!Unk_TargetHasFlag6(pNode))
        return true;
    Unk_TaskNode* p = sub_08364f0(pNode, pCtx->m_b);
    if (p) {
        pCtx->m_pFound = p;
        return false;
    }
    return true;
}

// @func 0x00836820
// INFERRED: level id: the value of the object at g_1524a70+0x10 (slot +8) when its byte +0x32 is
// set and the value is non-zero, else the task's +0x18.
StringId32 sub_0836820(Unk_TaskNode* pNode)
{
    if (Unk_Get1524a70_10()->field_32 && Unk_Get1524a70_10()->vf_08())
        return Unk_Get1524a70_10()->vf_08();
    return pNode->m_pDef->field_18;
}

// @func 0x00836870 sym=_ZL19PreResetter_FactoryPvS_
// Name: DB 'PreResetter::$TypeFactory' [string-evidence: type record].
static void* PreResetter_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(PreResetter));
    return new (b) PreResetter();
}

// @func 0x008368b0
// Name: DB 'PreResetter::Active::$StateFactory' [string-evidence: state record].
Unk_ProcessStateObj* PreResetter::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x008368e0
void PreResetter::vf_58()
{
    sub_0a802a0(this, &g_164a9a8);
}

static bool sub_0836b90(Unk_TaskNode* pNode, void* pUser);

// @func 0x008368f0
// INFERRED: play the subnode in a mode (game interface slot +0xc0 forces mode 1).  Unless the
// subnode is 0x96414b8e or g_1524a70+0x10's byte +0x32 is set, select the current story by the
// subnode's graph.  With a delay (*pFrames > 0) spawn a PreResetter (type 0xb6be6365) that plays
// it later; otherwise fade (setting 0x96, 20 frames), tell the manager, reset when 0x8362e0 says
// so, set flag 4 and the continue id, run 0x837680 over the neighbours (walk 0x833780), tell
// the listener (slot +0x10) and evaluate the lambda +0xb8.
void sub_08368f0(Unk_TaskNode* pNode, U32 continueId, U32 mode, const I32* pFrames, U32 flag)
{
    if (pNode->m_id != 0x96414b8e && !Unk_Get1524a70_10()->field_32) {
        Unk_TaskGraph* pGraph = pNode->m_pDef->m_pGraph;
        if (pGraph == sub_0834ea0(&g_164a780_obj, 0xd45f3154))
            sub_0810aa0(g_1647ac4);
        else
            sub_0810aa0(g_1647ac0);
    }
    U32 forced = 0;
    if (Unk_GameIfaceBool(0xc0)) {
        mode = 1;
        forced = 1;
    }
    if (pNode->m_flags88 & 0x2000000)
        sub_0a4d280(0, false);
    sub_070bad0(&g_1622210, mode, (float)*pFrames / 300.0f);
    if (*pFrames > 0) {
        Unk_PreResetData data;
        data.m_params.m_delay = (float)*pFrames / 300.0f;
        data.m_params.m_mode = mode;
        data.m_flag = (U8)flag;
        data.m_params.m_pNode = pNode;
        data.m_continueId = continueId;
        Unk_SpawnInfo_14ed1f0 info(0xb6be6365);
        info.field_10 = g_1769bb0.field_a8;
        info.field_28 = &data;
        Unk_SetHandle(&pNode->m_hProcess50, sub_0a80bb0(&info, NULL));
        return;
    }
    Unk_TaskGraph* pGraph = pNode->m_pDef->m_pGraph;
    I32 fadeFrames = 20;
    sub_0bc8aa0(0x96, &fadeFrames, true, 1.0f);
    sub_0834390(pGraph->m_pMgr, mode);
    if (!sub_08362e0(pNode, mode))
        sub_0836340(pNode, mode);
    pNode->field_64 |= 4;
    pNode->m_continueId = continueId;
    sub_0833780(pNode->m_pDef, pNode->m_kind, sub_0836b90, &forced, true);
    pGraph->m_pMgr->m_pListener->vf_10(pNode, mode);
    Unk_ScriptValue arg;
    arg.m_ptr = pNode;
    if (const Unk_ScriptLambda* pLambda = pNode->field_b8)
        EvalEx(pLambda, 1, &arg);
}

// @func 0x00836b90 sym=_ZL11sub_0836b90P12Unk_TaskNodePv
static bool sub_0836b90(Unk_TaskNode* pNode, void* pUser)
{
    sub_0837680(pNode, *(U32*)pUser, true);
    return true;
}

// @func 0x00836bb0
void sub_0836bb0(Unk_TaskNode* pNode, U32 continueId, const I32* pFrames)
{
    // UNRESOLVED: the type of the second word; the frame count sits in an 8-byte slot [V 0x836bba].
    struct { I32 value; U32 unk; } frames;
    frames.value = *pFrames;
    sub_08368f0(pNode, continueId, 2, &frames.value, 1);
}

// @func 0x00836be0
void sub_0836be0(Unk_TaskNode* pNode, U32 continueId)
{
    // UNRESOLVED: the type of the second word; the frame count sits in an 8-byte slot [V 0x836be0].
    struct { I32 value; U32 unk; } frames;
    frames.value = 0;
    sub_08368f0(pNode, continueId, 2, &frames.value, 1);
}

// @func 0x00836c10
void sub_0836c10(Unk_TaskNode* pNode)
{
    // UNRESOLVED: the type of the second word; the frame count sits in an 8-byte slot [V 0x836c10].
    struct { I32 value; U32 unk; } frames;
    frames.value = 0;
    sub_08368f0(pNode, 0, 2, &frames.value, 1);
}

// @func 0x00836c40
void sub_0836c40(Unk_TaskNode* pNode)
{
    // UNRESOLVED: the type of the second word; the frame count sits in an 8-byte slot [V 0x836c40].
    struct { I32 value; U32 unk; } frames;
    // Q14: the continue id is read before the frame count is stored [V 0x836c48].
    U32 continueId = pNode->m_continueId;
    frames.value = 0;
    sub_08368f0(pNode, continueId, 1, &frames.value, 1);
}

// @func 0x00836c70
// INFERRED: true while something needed at the continue target is not loaded: the subnode's
// level, the target's spawner, or a level the load registry wants around the target position.
bool sub_0836c70(Unk_TaskNode* pNode)
{
    if (pNode->field_20 && !sub_07a0370(Unk_GetLevelMgr(), pNode->field_20))
        return true;
    if (!sub_08360e0(pNode))
        return false;
    Level* pLevel = sub_079f680(Unk_GetLevelMgr(), pNode->field_20);
    if (!pLevel)
        return true;
    Unk_Mat44 m;
    if (!sub_0835e00(&m, sub_08360e0(pNode), pLevel))
        return true;
    Unk_WantLoadList list;
    Unk_Vec4 pos = m.row[3];
    list.m_count = 0;
    Unk_WantLoadRec_7a6650 query;
    sub_07a6650(&query, (U64)(uintptr_t)&pos, (U64)(uintptr_t)pNode);
    sub_0793b20(g_1524a70.field_40, (const Unk_LoadRegionQuery*)&query, &list, 0, NULL);
    for (WantLoadInfo* e = list.m_entries; e != list.m_entries + list.m_count; ++e) {
        if ((e->m_flags & 1) && !sub_07a0370(Unk_GetLevelMgr(), e->m_id))
            return true;
    }
    return false;
}

// @func 0x00836e50
// INFERRED: true while the subnode must wait before it starts: task level not loaded, flag 4 of
// +0x64, subnode level not loaded, flag 4 of +0x88, script module not loaded, or (continue
// target with flag 1|2, the player (slot +0x60) answering event 0x689fa3a5 true, or no player)
// and 0x836c70.
bool sub_0836e50(Unk_TaskNode* pNode)
{
    Unk_TaskNodeDef* pDef = pNode->m_pDef;
    U16 flags64 = pNode->field_64;
    bool taskLevelMissing = pDef->field_18 ? !sub_07a0370(Unk_GetLevelMgr(), pDef->field_18) : false;
    sub_0833d90(pDef);   // result unused (call kept as compiled)
    bool levelMissing = pNode->field_20 ? !sub_07a0370(Unk_GetLevelMgr(), pNode->field_20) : false;
    U64 flag4 = pNode->m_flags88 & 4;
    bool scriptMissing = pNode->m_scriptId ? !sub_0bbf1b0(pNode->m_scriptId) : false;
    bool hasTarget = Unk_TargetHasFlag6(pNode);
    bool notReady;
    if (Unk_GetGameIface()->vf_60(0)) {
        Process* pPlayer = Unk_GetGameIface()->vf_60(0);
        Unk_ProcessHandle h;
        Unk_SetHandle(&h, pPlayer);
        Unk_BoxedValue p0, p1, p2, p3;
        p0.m_type = 0;  p1.m_type = 0;  p2.m_type = 0;  p3.m_type = 0;
        p0.m_value = 0; p1.m_value = 0; p2.m_value = 0; p3.m_value = 0;
        Unk_BoxedValue r;
        sub_0a71ca0(&r, NULL, 0, 0x689fa3a5, h.m_pRec, h.m_id, &p0, &p1, &p2, &p3);
        const bool answer = *(const bool*)&r.m_value;
        const bool waiting = sub_0836c70(pNode);
        notReady = answer && waiting;
    } else {
        notReady = sub_0836c70(pNode);
    }
    return (flags64 & 4) || levelMissing || flag4 || scriptMissing || taskLevelMissing ||
           (hasTarget && notReady);
}

// @func 0x00837100
// INFERRED: start the subnode: state 2; when the level of the task's mode ("mp" for task id
// 0x9f2aeafb, else "sp") is available and the task's level is missing / not wanted, tell the
// manager now; flush the load registry for flag 0x40; request the script module; tell the
// listener (slot +0x18).  If it has to wait (or 0x836e50 says so), spawn the waiting process
// (type 0x399725ca, user data the subnode); otherwise tell the manager, switch level for an info
// of kind 0x195341cf, and complete it (0x837300).
void sub_0837100(Unk_TaskNode* pNode)
{
    Unk_TaskNodeDef* pDef = pNode->m_pDef;
    Unk_TaskGraph* pGraph = pDef->m_pGraph;
    sub_08363f0(pNode, 2);
    const char* pLevelName = pDef->field_10;
    bool wait = true;
    if (sub_078dcf0(pDef->m_id == 0x9f2aeafb ? "mp" : "sp")) {
        if (!pLevelName || !sub_07917a0(pLevelName) || sub_078dba0(pLevelName)) {
            sub_08353a0(pGraph->m_pMgr, pNode);
            wait = false;
        }
    }
    if (pNode->m_flags88 & 0x40)
        sub_0794cd0(g_1524a70.field_40);
    sub_0836270(pNode);
    if (wait) {
        pGraph->m_pMgr->m_pListener->vf_18(pNode);
    } else {
        bool notReady = sub_0836e50(pNode);
        pGraph->m_pMgr->m_pListener->vf_18(pNode);
        if (!notReady) {
            sub_08353a0(pGraph->m_pMgr, pNode);
            if (pNode->m_pInfo->m_kind == 0x195341cf) {
                U32 second = pNode->m_pInfo->field_10;
                Unk_TaskLevelRef ref = sub_0833d90(pNode->m_pDef);
                if (second != 0) {
                    Unk_TaskLevelRef ref2 = sub_0833ec0(pNode->m_pDef);
                    if (ref.m_string)
                        SwitchToSPLevel(ref.m_string, ref2.m_string);
                } else if (pNode->m_pDef->field_10) {
                    SwitchToSPLevel(pNode->m_pDef->field_10, ref.m_string);
                }
            }
            sub_0837300(pNode, false);
            return;
        }
    }
    Unk_SpawnInfo_14ed1f0 info(0x399725ca, g_1769bb0.field_a8);
    info.field_28 = pNode;
    Unk_SetHandle(&pNode->m_hProcess50, sub_0a80bb0(&info, NULL));
}

static bool sub_0837610(Unk_TaskNode* pNode, void* pUser);

// @func 0x00837300
// INFERRED: complete a started subnode: state 3, tell the manager and the listener (slot +0x20),
// clear flag 4, store the frame value; for a saving subnode (0x836630 and not 0x8366f0) request
// an auto-save (0x8375f0) and stamp the frame; spawn the completion process (type = info kind;
// kind 0xf114b39d only counts +0x66) and the state script +0xb0; evaluate the lambda +0xc0; load
// the script module of every neighbour (walk 0x833780 with 0x837610).
void sub_0837300(Unk_TaskNode* pNode, bool b)
{
    if (pNode->m_state != 2)
        return;
    pNode->m_state = 3;
    Unk_TaskGraph* pGraph = pNode->m_pDef->m_pGraph;
    pGraph->field_70 = 1;
    sub_08350c0(pGraph->m_pMgr, pNode);
    pGraph->m_pMgr->m_pListener->vf_20(pNode, b);
    pNode->field_64 &= ~4;
    pNode->field_6c = Unk_Get1524a70_18_58();
    if (Unk_TargetHasFlag6(pNode) && !sub_08366f0(pNode)) {
        if (s_1520718 && g_saveMgr.m_autoSaveDataId >= 0)
            g_saveMgr.Request(1, sub_0810ac0(), g_saveMgr.m_autoSaveDataId, 0, 0, -1, false);
        s_164a914.m_value = g_1524a70.field_18->field_90.m_frame;
    }
    if (pNode->m_pInfo->m_kind == 0xf114b39d) {
        ++pNode->field_66;
    } else {
        sub_0a7f5c0(pNode->m_hProcess30.m_pRec, pNode->m_hProcess30.m_id);
        sub_0a7f5c0(pNode->m_hProcess40.m_pRec, pNode->m_hProcess40.m_id);
        Unk_SpawnInfo_14ed1f0 info(pNode->m_pInfo->m_kind, g_1769bb0.field_a8);
        info.field_28 = pNode;
        Unk_SetHandle(&pNode->m_hProcess30, sub_0a80bb0(&info, NULL));
    }
    if (pNode->m_scriptId)
        Unk_SetHandle(&pNode->m_hProcess40,
                      sub_07762f0(&g_1642b90, pNode->m_scriptId, NULL, NULL, false, 0, NULL));
    if (const Unk_ScriptLambda* pLambda = pNode->field_c0) {
        Unk_ScriptValue arg;
        arg.m_ptr = pNode;
        EvalEx(pLambda, 1, &arg);
    }
    sub_0833780(pNode->m_pDef, pNode->m_kind, sub_0837610, NULL, false);
}

// @func 0x008375f0
// INFERRED: auto-save allowed: s_1520718 set and an auto-save data id selected.
bool sub_08375f0()
{
    return g_saveMgr.m_autoSaveDataId >= 0 && s_1520718;
}

// @func 0x00837610 sym=_ZL11sub_0837610P12Unk_TaskNodePv
static bool sub_0837610(Unk_TaskNode* pNode, void* pUser)
{
    (void)pUser;
    sub_0836270(pNode);
    return true;
}

// @func 0x00837650
// Mode 1: raise +0x6a to the game interface's +0x2f30.
void sub_0837650(Unk_TaskNode* pNode, U32 mode)
{
    if (mode == 1) {
        I32 cur = pNode->field_6a;
        I32 v = Unk_GameIface2f30();
        pNode->field_6a = (I16)(cur > v ? cur : v);
    }
}

static bool sub_0837840(void* a, U32 b, void* pUser);
static bool sub_0837870(Unk_TaskNodeDef* pDef, void* pUser);

// @func 0x00837680
// INFERRED: end the subnode (state 4; a state-4 subnode only again with flag 0x80; never from
// state 1).  With `walk`, also every subnode reached by 0x833a30 and every subnode of the tasks
// reached by 0x833660.  Kill the completion and script processes, release the module, tell the
// manager and the listener (slot +0x28), evaluate the lambda +0xc8 (subnode, mode) with the
// setting g_164a910 forced on, and for a non-zero mode broadcast 0x15469f61 with the subnode id.
bool sub_0837680(Unk_TaskNode* pNode, U32 mode, bool walk)
{
    if (pNode->m_state == 1)
        return false;
    if (pNode->m_state == 4 && !(pNode->m_flags88 & 0x80))
        return false;
    sub_08363f0(pNode, 4);
    sub_0837650(pNode, mode);
    if (walk) {
        sub_0833a30(pNode->m_pDef, pNode->m_kind, sub_0837840, &mode, true);
        sub_0833660(pNode->m_pDef, pNode->m_pDef->m_id, sub_0837870, &mode, true);
    }
    sub_0a7f5c0(pNode->m_hProcess30.m_pRec, pNode->m_hProcess30.m_id);
    sub_0a7f5c0(pNode->m_hProcess40.m_pRec, pNode->m_hProcess40.m_id);
    sub_08362b0(pNode);
    Unk_TaskGraph* pGraph = pNode->m_pDef->m_pGraph;
    sub_0835510(pGraph->m_pMgr, pNode);
    pGraph->m_pMgr->m_pListener->vf_28(pNode, mode);
    if (const Unk_ScriptLambda* pLambda = pNode->field_c8) {
        Unk_ScriptValue args[2];
        args[0].m_ptr = pNode;
        U8 saved = g_164a910;
        g_164a910 = 1;
        args[1].m_u64 = mode;
        EvalEx(pLambda, 2, args);
        g_164a910 = saved;
    }
    if (mode != 0) {
        Unk_BoxedValue p0, p1, p2, p3;
        p0.m_type = 3;
        p1.m_type = 0;  p2.m_type = 0;  p3.m_type = 0;
        p1.m_value = 0; p2.m_value = 0; p3.m_value = 0;
        *(U32*)&p0.m_value = pNode->m_kind;
        sub_0777390(&g_1642b90, 0x15469f61, &p0, &p1, &p2, &p3);
    }
    return true;
}

// @func 0x00837840 sym=_ZL11sub_0837840PvjS_
static bool sub_0837840(void* a, U32 b, void* pUser)
{
    Unk_TaskNode* p = sub_0833650(a, b);
    if (p)
        sub_0837680(p, *(U32*)pUser, false);
    return true;
}

// @func 0x00837870 sym=_ZL11sub_0837870P15Unk_TaskNodeDefPv
// Visitor over tasks: end every subnode of the task, then recurse into the tasks reached from it.
static bool sub_0837870(Unk_TaskNodeDef* pDef, void* pUser)
{
    U32 mode = *(U32*)pUser;
    for (I64 i = 0; i < pDef->field_20->m_count; ++i)
        sub_0837680(pDef->field_20->m_ppNodes[i], mode, false);
    sub_0833660(pDef, pDef->m_id, sub_0837870, pUser, true);
    return false;
}

// @func 0x008378e0
// End the subnode with its neighbours; when it ended, update the graph (0x833130).
void sub_08378e0(Unk_TaskNode* pNode, int a)
{
    if (sub_0837680(pNode, a, true))
        sub_0833130(pNode->m_pDef->m_pGraph);
}

static bool sub_0837960(Unk_TaskNode* pNode, void* pUser);

// @func 0x00837920
// INFERRED: from state 0, state 1 for this subnode and every neighbour (walk 0x833780).
void sub_0837920(Unk_TaskNode* pNode)
{
    if (pNode->m_state == 0) {
        pNode->m_state = 1;
        pNode->m_pDef->m_pGraph->field_70 = 1;
        sub_0833780(pNode->m_pDef, pNode->m_kind, sub_0837960, NULL, true);
    }
}

// @func 0x00837960 sym=_ZL11sub_0837960P12Unk_TaskNodePv
static bool sub_0837960(Unk_TaskNode* pNode, void* pUser)
{
    (void)pUser;
    if (pNode->m_state == 0) {
        pNode->m_state = 1;
        pNode->m_pDef->m_pGraph->field_70 = 1;
        sub_0833780(pNode->m_pDef, pNode->m_kind, sub_0837960, NULL, true);
    }
    return true;
}

static bool sub_08379e0(Unk_TaskNode* pNode, void* pUser);

// @func 0x008379a0
// INFERRED: every neighbour (walk 0x833780) is in state 1 or 4.
bool sub_08379a0(Unk_TaskNode* pNode)
{
    U32 all = 1;
    sub_0833780(pNode->m_pDef, pNode->m_kind, sub_08379e0, &all, true);
    return all != 0;
}

// @func 0x008379e0 sym=_ZL11sub_08379e0P12Unk_TaskNodePv
static bool sub_08379e0(Unk_TaskNode* pNode, void* pUser)
{
    if (pNode->m_state == 1 || pNode->m_state == 4)
        return true;
    *(U32*)pUser = 0;
    return false;
}

// @func 0x00837a00
bool sub_0837a00(Unk_TaskNode* pNode)
{
    if (pNode->m_state != 0)
        return false;
    return sub_08379a0(pNode);
}

// @func 0x00837a50
bool sub_0837a50(Unk_TaskNode* pNode)
{
    return pNode->m_state == 3;
}

// @func 0x00837a60
// INFERRED: false in states 1 / 4, true in state 3, otherwise 0x8379a0.
bool sub_0837a60(Unk_TaskNode* pNode)
{
    U32 state = pNode->m_state;
    // Q14: result variable, so state 3 is tested after state 4 as in the original.
    bool result = false;
    if (state != 1 && state != 4) {
        result = true;
        if (state != 3)
            result = sub_08379a0(pNode);
    }
    return result;
}

// @func 0x00837ac0
bool sub_0837ac0(Unk_TaskNode* pNode)
{
    return pNode->m_state == 1;
}

// @func 0x00837ad0
bool sub_0837ad0(Unk_TaskNode* pNode)
{
    return pNode->m_state == 4;
}

// @func 0x00837ae0
bool sub_0837ae0(Unk_TaskNode* pNode)
{
    return (pNode->m_flags88 & 0x10) != 0;
}

// @func 0x00837af0
// Default target present with flag bit 4.
bool sub_0837af0(Unk_TaskNode* pNode)
{
    const Unk_TaskNodeLink* p = pNode->m_pDefault;
    return p ? (p->field_3c & 0x10) != 0 : false;
}

// @func 0x00837b10
// Flags mask 0x1000002 when game interface slot +0xd0 says so, else 2.
bool sub_0837b10(Unk_TaskNode* pNode)
{
    U64 mask = Unk_GameIfaceBool(0xd0) ? 0x1000002 : 2;
    return (pNode->m_flags88 & mask) != 0;
}

// @func 0x00837b50
// Seconds (1/300 ticks) since the stamp taken by 0x837300.
float sub_0837b50()
{
    return (float)(g_1524a70.field_18->field_90.m_frame - s_164a914.m_value) / 300.0f;
}

// @func 0x00837b80
void sub_0837b80(bool b)
{
    s_1520718 = b;
}

static bool sub_0837be0(Unk_TaskNode* pNode, void* pUser);

// @func 0x00837b90
// INFERRED: +0x100, else the first non-zero +0x100 among the neighbours (walk 0x833780).
U32 sub_0837b90(Unk_TaskNode* pNode)
{
    if (pNode->field_100 != 0)
        return pNode->field_100;
    // UNRESOLVED: the type of the second word; the result sits in an 8-byte slot [V 0x837ba2].
    struct { U32 value; U32 unk; } found;
    found.value = 0;
    sub_0833780(pNode->m_pDef, pNode->m_kind, sub_0837be0, &found.value, true);
    return found.value;
}

// @func 0x00837be0 sym=_ZL11sub_0837be0P12Unk_TaskNodePv
// UNRESOLVED: the original tests pNode for NULL first and, on that path, reads address 0x100
// (the inlined +0x100 load of a NULL node); no source form reproducing it is known.
static bool sub_0837be0(Unk_TaskNode* pNode, void* pUser)
{
    U32 v = sub_0837b90(pNode);
    if (v != 0) {
        *(U32*)pUser = v;
        return false;
    }
    return true;
}

// @func 0x00837c50 sym=_ZN11PreResetterD2Ev
// @func 0x00837c60 sym=_ZN11PreResetterD0Ev
PreResetter::~PreResetter()
{
}

// @func 0x00837c80
// Init: copy the spawn user data, Process::Init, then (unless it failed) flag 0x40000, the clock
// g_1524a70.field_18->field_120 and register with the task manager (0x835a80).
I32 PreResetter::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    RECON_ASSERT(pInfo->field_28, "info.m_pUserData", TASK_SUBNODE_FILE, "Init", 0x1c0);
    const Unk_PreResetData* pData = (const Unk_PreResetData*)pInfo->field_28;
    m_flag = pData->m_flag;
    m_params = pData->m_params;
    m_continueId = pData->m_continueId;
    m_flushed = 0;
    I32 rc = Process::vf_60(pInfo);
    if (rc > 0)
        return rc;
    m_flags |= 0x40000;
    field_b0 = &g_1524a70.field_18->field_120;
    sub_0835a80(&g_164a780_obj, true, this);
    return 0;
}

// @func 0x00837d40 sym=_ZN11PreResetter6ActiveD2Ev
// @func 0x00837d50 sym=_ZN11PreResetter6ActiveD0Ev
PreResetter::Active::~Active()
{
}

// @func 0x00837d70
// Active Update: fade (setting 0x98, owner handle) from 0 to 1 over the delay minus 0.1 s (1 at
// once when game interface slot +0x30 says so); 0.1 s before the end flush the load registry
// once (m_flag); at the end fade back (30 frames), play the subnode with no delay (mode 5
// publishes it in g_164a9f8 meanwhile) and kill the process.
void PreResetter::Active::Update()
{
    PreResetter* pOwner = (PreResetter*)m_pOwner;
    Unk_ProcessFrames frames = pOwner->vf_b0();
    float t = (float)frames.m_value / 300.0f;
    float delay = pOwner->m_params.m_delay;
    float fade;
    const bool instant = Unk_GetGameIface()->vf_30();
    float start = delay + -0.1f;
    if (instant) {
        fade = 1.0f;
    } else {
        float x = t / start;
        x = x > 0.0f ? x : 0.0f;
        x = x < 1.0f ? x : 1.0f;
        fade = x + (1.0f - x) * 0.0f;
    }
    Unk_ProcessHandle h;
    h.m_pRec = pOwner->m_pHandle;
    h.m_id = pOwner->field_8c;
    sub_0bc8260(0x98, h, 1, fade, 3.4028234663852886e+38f);
    if (t > start) {
        if (pOwner->m_flag && !pOwner->m_flushed) {
            sub_0794cd0(g_1524a70.field_40);
            pOwner->m_flushed = 1;
        }
        if (t > delay) {
            I32 fadeFrames = 30;
            sub_0bc8410(0, 0x98, &fadeFrames, 1, 1.0f);
            if (pOwner->m_params.m_mode == 5)
                g_164a9f8 = pOwner->m_params.m_pNode;
            I32 zero = 0;
            sub_08368f0(pOwner->m_params.m_pNode, pOwner->m_continueId, pOwner->m_params.m_mode, &zero, 1);
            g_164a9f8 = NULL;
            sub_0a7f5a0(pOwner);
        }
    }
}

// @func 0x00837ef0 sym=_GLOBAL__sub_I_task_subnode.cpp
// Static initialiser: s_164a914 = 0, type "PreResetter" (parent Process, 0x10000), state
// "Active" (priority 6).
static void RegisterTypes()
{
    static const char kName[] = "PreResetter";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_164a918, (void*)kName, id, PreResetter_Factory, 0x10000,
                StringToStringId("Process", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_164a918, g_1520448);
    sub_001b9a0(&g_164a9a8, kName, "Active", PreResetter::Active::StateFactory,
                StringToStringId("Active", true), 6);
}
static struct Unk_Init849 { Unk_Init849() { RegisterTypes(); } } s_init849;
