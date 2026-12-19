// t1ps4/src/game/tasks/tension.cpp (TU 628, 0x6498e0..0x64d6e9, 87 functions).
// Reconstruction by night-b.  Path from the assert strings (GetTensionCombatTime's
// 'c:/perforce/.../t1ps4/src/game/tasks/tension.cpp').
//
// The game's "tension" level: a single manager object (g_16006c0) drives a five-state machine
// (ndlib finite-state-machine, Unk_Fsm_14f2948) whose states are registered as "Slow",
// "Normal", "Unaware", "Combat" and "Search" (strings passed to the state registration
// sub_00e9700 by the static initialiser 0x64d590).  Each state reports its level (0..4 in that
// order: the GetLevel slot of each state returns the constant, and the level -> state switch of
// sub_064b220 maps 0..4 to those descriptors).  Every frame (sub_0649e70) the manager asks the
// current state to update with the level the world suggests (enemy NPCs that can see /
// search for the player), runs the off-screen indicators of NPCs, and fades a looping tension
// sound (sub_064b720).  Level changes notify the dialog manager, broadcast state-script event
// 0x7c2cb900 and evaluate the script lambda 0x99e66dcb.  In network games the level reads as
// combat (3) unless the net game manager says otherwise (sub_03eb200).
//
// Names: GetTensionCombatTime (assert function name, DB), LatchStartTime and pSelf (assert of
// the inlined finite-state-machine.h code), the five state names (registration strings).  The
// class names Unk_TensionMgr / Unk_TensionState* and the level enumerators are INFERRED from
// those strings; everything else is a placeholder.  The manager is touched by no other TU, so
// its layout stays file-local; the shared prototypes are in unk/game-tasks.h.
//
// Concurrency: the manager word +0x80 is the engine's reader/writer spin lock (reader count,
// top bit = writer); readers of the level take it shared, the per-frame update and level
// changes take it exclusive.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define UNK_HASHTABLE_H_FILE "../../shared/src\\corelib/containers/hashtable.h"
#include "unk/assert.h"
#include "unk/startup.h"        // g_1524a70, g_156a480, PushAllocator, PopAllocator
#include "unk/process.h"        // Process, Clock, Unk_BoxedValue, sub_0a71ca0, sub_0a72150, sub_0a7f5c0
#include "unk/ndlib-util.h"     // Unk_Fsm_14f2948, Unk_FsmStateDesc, StringToStringId
#include "unk/behavior.h"       // sub_00e9700
#include "unk/script.h"         // LookupPointer, sub_0bc4d50, Unk_ScriptEvalChecked
#include "unk/facts.h"          // GetDictionary, FactEntry, sub_0007480, g_1643645
#include "unk/state-script.h"   // sub_0777390, g_1642b90
#include "unk/game-ai.h"        // Unk_NpcManagerAccess(2), sub_00c9250, sub_00c6a30, sub_009cde0
#include "unk/game-net.h"       // Unk_NetIsNetGame, g_15dee08, g_15d5d40, sub_03eb200, sub_03ec900
#include "unk/game-object.h"    // g_1645f10 (faction table), sub_07dcbe0
#include "unk/bound-frame.h"    // BoundFrame, Locator
#include "unk/render.h"         // Unk_ListenMode, g_178c858, sub_0aa82a0, sub_0aac110, sub_0aaaa40
#include "unk/camera.h"         // sub_074a020
#include "unk/common-audio.h"   // sub_0023130, sub_0020db0, sub_00150e0, g_1629fa8
#include "unk/game-player.h"    // g_15f5110
#include "unk/gamelib-script.h"  // sub_0bebb00
#include "unk/sfx-process.h"    // g_1622210
#include "unk/nd-frame-state.h" // Unk_NdFrameState (g_156a480), its clock array
#include "unk/game-tasks.h"     // this TU's shared prototypes

#define TENSION_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/tasks/tension.cpp"
#define FSM_H_FILE "../../shared/src\\ndlib/util/finite-state-machine.h"

#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

void operator delete(void* p) noexcept;
void* operator new(size_t size);

// ---------------------------------------------------------------------------
// Helpers inlined everywhere in the original.
// ---------------------------------------------------------------------------

// Clock of the tension code: the net clock (7) in network games, else clock 0 [V 0x649941].
static inline Clock* Unk_TensionClock()
{
    Unk_NdFrameState* pState = (Unk_NdFrameState*)g_156a480;
    return &pState->m_clocks[Unk_NetIsNetGame() ? 7 : 0].m_clock;
}

// INFERRED helpers: the engine's reader/writer spin lock (same idiom as smoke-bomb-list.cpp).
static inline void Unk_ReadLock(volatile I64* p)
{
    for (;;) {
        const I64 v = *p & 0x7fffffffffffffffLL;
        // A compare-exchange that writes the observed value back (cmpxchg; cmove; cmp at
        // 0x649a2d) [V].
        I64 observed = v;
        __atomic_compare_exchange_n(p, &observed, v + 1, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
        if (observed == v)
            break;
    }
    __builtin_ia32_lfence();
}
static inline void Unk_ReadUnlock(volatile I64* p)
{
    __builtin_ia32_sfence();
    __sync_fetch_and_sub(p, 1);
}
static inline void Unk_WriteLock(volatile I64* p)
{
    while (__sync_val_compare_and_swap(p, 0, (I64)0x8000000000000000ULL) != 0) {
    }
    __builtin_ia32_lfence();
}
static inline void Unk_WriteUnlock(volatile I64* p)
{
    __builtin_ia32_sfence();
    __atomic_exchange_n(p, 0, __ATOMIC_SEQ_CST);
}

// Process of a handle {rec, id} without the access hooks (the walks below test only the
// record's process and its id) [V 0x649fdc].
static inline Process* Unk_TensionHandleProcess(Unk_ProcessHandleRec* pRec, U32 id)
{
    if (!pRec || !id)
        return NULL;
    Process* p = pRec->m_pProcess;
    if (!p || p->field_8c != id)
        return NULL;
    return p;
}

// The NPC snapshot of a process (type record sub_00c6a30), or NULL [V 0x649ff7].
static inline U8* Unk_TensionNpcSnapshot(Process* p)
{
    ProcessSnapshot* pSnap = (ProcessSnapshot*)p->field_80;
    if (pSnap && sub_0a73a90(pSnap)) {
        // The class record is fetched before the snapshot is reloaded [V 0x64ac09].
        const void* pClass = sub_00c6a30();
        if (Unk_TypeRecordIsA(((ProcessSnapshot*)p->field_80)->m_pTypeRecord, pClass))
            return (U8*)p->field_80;
    }
    return NULL;
}

// A boxed U32 (type 3) built in place; only the low dword of the value is written
// [V 0x649e4c].  INFERRED: file-local constructor view of Unk_BoxedValue.
struct Unk_TensionBoxU32 : Unk_BoxedValue
{
    explicit Unk_TensionBoxU32(U32 v)
    {
        m_type = 3;
        *(U32*)&m_value = v;
    }
};

// NPC snapshot bytes read by the walks (layout of NpcSnapshot is file-local to
// npc-snapshot.cpp): +0x020 process id, +0x060 BoundFrame, +0x0d0 bounding sphere (w = radius),
// +0x100 faction index, +0x129 bit 1, +0x6d8 bit 2, +0x780 I32[] per player, +0x7cc..+0x7d2 flags.
// Roles of the flags UNRESOLVED.

// ---------------------------------------------------------------------------
// Classes (file-local: no other TU touches the manager).
// ---------------------------------------------------------------------------

class Unk_TensionMgr;

// State base (vtable 0x14c8a40, 10 slots).  The finite-state-machine.h template state: slots
// +0x10 relocate (0xea2d0, TU 114), +0x18 (0x10d1b0, TU 129, empty) and +0x20 (0x10a7f0, TU 124,
// empty) are inline functions emitted elsewhere; +0x30 is pure (__cxa_pure_virtual import).
class Unk_TensionState
{
public:
    Unk_TensionState(const Unk_FsmStateDesc* pDesc) : m_pDesc(pDesc), m_startTime(0) {}
    // The state constructors store the descriptor after their vptr (0x64be7f).
    Unk_TensionState() : m_startTime(0) {}
    virtual ~Unk_TensionState();
    virtual void vf_10(intptr_t delta, uintptr_t lo, uintptr_t hi);   // 0xea2d0 relocate m_pSelf
    virtual void vf_18();                      // +0x18 enter (base 0x10d1b0)
    virtual void vf_20();                      // +0x20 exit (0x10a7f0)
    virtual void LatchStartTime();             // +0x28 0x64c3d0 [N]
    virtual Unk_TensionLevel vf_30() = 0;      // +0x30 the state's level
    virtual void vf_38(Unk_TensionLevel suggested);   // +0x38 0x649920 per-frame update
    virtual Clock* vf_40();                    // +0x40 0x64c450 clock
    virtual void vf_48();                      // +0x48 0x64c480 empty

    Unk_TensionMgr*         m_pSelf;      // +0x08 [V][N 'pSelf'] set by the machine
    const Unk_FsmStateDesc* m_pDesc;      // +0x10 [V]
    I32                     m_startTime;  // +0x18 [V] clock frame (LatchStartTime)
};

// "Combat" (vtable 0x14c8ac8), "Search" (0x14c8b28) and "Unaware" (0x14c8b88) keep the clock
// frame of their last timer restart at +0x1c.
class Unk_TensionStateCombat : public Unk_TensionState
{
public:
    Unk_TensionStateCombat(const Unk_FsmStateDesc* pDesc) : m_timer(0) { m_pDesc = pDesc; }
    virtual ~Unk_TensionStateCombat();
    virtual void vf_18();
    virtual void vf_20();
    virtual Unk_TensionLevel vf_30();
    virtual void vf_38(Unk_TensionLevel suggested);
    I32 m_timer;   // +0x1c [V]
};
class Unk_TensionStateSearch : public Unk_TensionState
{
public:
    Unk_TensionStateSearch(const Unk_FsmStateDesc* pDesc) : m_timer(0) { m_pDesc = pDesc; }
    virtual ~Unk_TensionStateSearch();
    virtual void vf_18();
    virtual Unk_TensionLevel vf_30();
    virtual void vf_38(Unk_TensionLevel suggested);
    I32 m_timer;   // +0x1c [V]
};
class Unk_TensionStateUnaware : public Unk_TensionState
{
public:
    Unk_TensionStateUnaware(const Unk_FsmStateDesc* pDesc) : m_timer(0) { m_pDesc = pDesc; }
    virtual ~Unk_TensionStateUnaware();
    virtual void vf_18();
    virtual Unk_TensionLevel vf_30();
    virtual void vf_38(Unk_TensionLevel suggested);
    I32 m_timer;   // +0x1c [V]
};
// "Normal" (vtable 0x14c8be8) and "Slow" (0x14c8c48): no members of their own.
class Unk_TensionStateNormal : public Unk_TensionState
{
public:
    Unk_TensionStateNormal(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }
    virtual ~Unk_TensionStateNormal();
    virtual void vf_18();
    virtual Unk_TensionLevel vf_30();
    virtual void vf_38(Unk_TensionLevel suggested);
};
class Unk_TensionStateSlow : public Unk_TensionState
{
public:
    Unk_TensionStateSlow(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }
    virtual ~Unk_TensionStateSlow();
    virtual void vf_18();
    virtual Unk_TensionLevel vf_30();
    virtual void vf_38(Unk_TensionLevel suggested);
};

// The manager's machine (vtable 0x14c8aa0: D1 0x64c4c0, D0 0x64c4d0, base relocate 0xc028a0).
class Unk_TensionFsm : public Unk_Fsm_14f2948
{
public:
    Unk_TensionFsm() {}
    virtual ~Unk_TensionFsm();
};

// Looping tension sound (sub-object at manager +0x08, 0x18 bytes): a sound process handle and a
// critically damped spring that fades its volume [I role: sound id 0x5cb6f31 spawned with
// sub_07033f0, event 0x19fe6d8 with a float].
struct Unk_TensionSfx
{
    Unk_TensionSfx();                       // 0x64be30
    void sub_064b720(float dt, bool on);    // 0x64b720

    Unk_ProcessHandleRec* m_pRec;   // +0x00 [V]
    U32                   m_id;     // +0x08 [V]
    U32                   pad_0c;
    float                 m_value;  // +0x10 [V] spring value (volume [I])
    float                 m_vel;    // +0x14 [V] spring velocity
};

// Spring velocity with a two-entry key history: the velocity is reset when the key differs from
// the older entry [V 0x64a57d].
struct Unk_TensionSpringVel
{
    float m_vel;      // +0x00 [V]
    I16   m_key[2];   // +0x04 [V]
};

// Manager (g_16006c0, vtable 0x14c8a20 with 2 slots; >= 0xc2 bytes).
class Unk_TensionMgr
{
public:
    Unk_TensionMgr();             // 0x64a8a0
    ~Unk_TensionMgr();            // 0x649900 (registered with __cxa_atexit)
    virtual void vf_00();         // +0x00 0x64c490 enter the initial state ("Normal")
    virtual U32  vf_08();         // +0x08 0x64c4b0 largest state size (0x78)

    Unk_TensionLevel GetLevel();                  // 0x64b380 (inlined into most callers)
    I32  sub_0649a00();                           // GetLevel under the read lock
    void sub_0649b30();
    void sub_0649c60();                           // initialise
    void sub_0649d50(Unk_TensionLevel level);
    void sub_0649e70();                           // per-frame update
    void sub_064a4b0();
    float sub_064a670();
    void sub_064a920(Unk_TensionLevel level, Unk_TensionLevel prev);   // this not read
    Unk_TensionLevel sub_064aa80(Unk_TensionLevel cur);                 // suggested level
    bool sub_064ab30();                           // this not read
    bool sub_064acf0();                           // this not read
    bool sub_064aeb0(StringId32 typeId);
    void sub_064b220(Unk_TensionLevel level);     // change level
    bool sub_064b3d0();
    Character* sub_064b620(U32 index);            // this not read
    U8   sub_064ba00();                           // this not read
    void sub_064ba60();
    void sub_064ba80();
    void sub_064baa0();
    void sub_064bac0();
    void sub_064bae0();
    U32  sub_064bb00();                           // this not read
    float sub_064bb20();                          // this not read
    void sub_064bf90();

    Unk_TensionSfx       m_sfx;           // +0x08 [V]
    Unk_TensionFsm       m_fsm;           // +0x20 [V] (0x60 bytes; m_pState at +0x30)
    volatile I64         m_lock;          // +0x80 [V] reader/writer spin lock
    U8                   pad_88[8];
    I32                  m_levelTime[5];  // +0x90 [V] clock frame each level was last active
    I32                  m_changeTime;    // +0xa4 [V] clock frame of the last level change
    float                m_combatBlend;   // +0xa8 [V] spring toward 1 in combat with sub_0023130() > 0
    float                m_blendB;        // +0xac [V] spring toward 1 unless "calm" (sub_064a670)
    Unk_TensionSpringVel m_combatVel;     // +0xb0 [V]
    Unk_TensionSpringVel m_blendBVel;     // +0xb8 [V]
    bool                 m_c0;            // +0xc0 [V] 1 after init; gates the "Normal"/"Slow" enter events
    bool                 m_c1;            // +0xc1 [V] set by sub_0649b30, cleared on level changes
};

// Settings block in front of the manager (0x160069c..0x16006ab): five dwords set by the static
// initialiser; +0x10 (g_16006ac) also stamped by "Combat"'s enter and cleared by the
// "Normal"/"Slow" enters.  Roles UNRESOLVED.
struct Unk_160069c
{
    Unk_160069c() : field_00(0), field_04(0x96), field_08(0x12c), field_0c(0x12c), field_10(0) {}
    I32 field_00;   // 0x160069c
    I32 field_04;   // 0x16006a0
    I32 field_08;   // 0x16006a4
    I32 field_0c;   // 0x16006a8
    I32 field_10;   // 0x16006ac
};

// ---------------------------------------------------------------------------
// Globals of this TU (definition order = static-initialiser order, 0x64d590).
// ---------------------------------------------------------------------------
Unk_160069c      g_160069c;
Unk_TensionMgr   g_16006c0;
bool             g_1600790;   // +0x0 [V] skip the next level suggestion (sub_0649d20)
Unk_FsmStateDesc g_1600798;   // "Combat"
Unk_FsmStateDesc g_16007b0;   // "Search"
Unk_FsmStateDesc g_16007c8;   // "Unaware"
Unk_FsmStateDesc g_16007e0;   // "Normal"
Unk_FsmStateDesc g_16007f8;   // "Slow"

// ---------------------------------------------------------------------------

// @func 0x006498e0
// Name of a level, "INVALID" outside 0..4. The switch is lowered to the relro
// name table 0x14c8cb0.
const char* sub_06498e0(I32 level)
{
    switch (level) {
    case 0: return "slow";
    case 1: return "normal";
    case 2: return "unaware";
    case 3: return "combat";
    case 4: return "search";
    default: return "INVALID";
    }
}

// @func 0x00649900 sym=_ZN14Unk_TensionMgrD2Ev
Unk_TensionMgr::~Unk_TensionMgr()
{
}

// @func 0x00649920
// Base update: stamp the current level's time.
void Unk_TensionState::vf_38(Unk_TensionLevel suggested)
{
    (void)suggested;
    // Q14: the slot address is formed before the clock is read, as in the original.
    I32& levelTime = m_pSelf->m_levelTime[vf_30()];
    levelTime = Unk_TensionClock()->m_frame;
}

// @func 0x00649970
// The current tension level (g_16006c0, read lock).
I32 sub_0649970()
{
    return g_16006c0.sub_0649a00();
}

// @func 0x00649a00
I32 Unk_TensionMgr::sub_0649a00()
{
    Unk_ReadLock(&m_lock);
    const Unk_TensionLevel level = GetLevel();
    Unk_ReadUnlock(&m_lock);
    return level;
}

// @func 0x00649a80
float GetTensionCombatTime()
{
    RECON_ASSERT_FAIL("!\"Unsupported, talk to a programmer.\\n\"", TENSION_FILE, "GetTensionCombatTime",
                      "", 0xb2);
    return 0.0f;
}

// @func 0x00649ac0
void sub_0649ac0()
{
    g_16006c0.sub_0649b30();
    sub_0020db0();
}

// @func 0x00649b30
// Current state's slot +0x48 under the read lock, then set m_c1.
void Unk_TensionMgr::sub_0649b30()
{
    Unk_ReadLock(&m_lock);
    ((Unk_TensionState*)m_fsm.m_pState)->vf_48();
    m_c1 = true;
    Unk_ReadUnlock(&m_lock);
}

// @func 0x00649b90
void sub_0649b90()
{
    g_16006c0.sub_0649c60();
}

// @func 0x00649c60
// Initialise: machine with room for the largest state (at least 0x20), the initial state, and
// cleared timers (0xc0000000 = never).
void Unk_TensionMgr::sub_0649c60()
{
    Unk_AllocContext ctx = {0x3d};
    PushAllocator(&ctx, "", 0, "");
    const U32 size = vf_08();
    m_fsm.InitRaw(this, size < 0x20 ? 0x20 : size, 0);
    vf_00();
    m_fsm.sub_0c02960();
    m_combatBlend = 0.0f;
    m_blendB = 0.0f;
    m_combatVel.m_vel = 0.0f;
    m_blendBVel.m_vel = 0.0f;
    m_c0 = true;
    m_changeTime = 0;
    m_levelTime[0] = 0xc0000000;
    m_levelTime[1] = 0xc0000000;
    m_levelTime[2] = 0xc0000000;
    m_levelTime[3] = 0xc0000000;
    m_levelTime[4] = 0xc0000000;
    PopAllocator();
}

// @func 0x00649d20
// Force a level and skip the next suggestion when `skip` (g_1600790).
void sub_0649d20(U32 level, bool skip)
{
    g_16006c0.sub_064b220((Unk_TensionLevel)level);
    g_1600790 = skip;
}

// @func 0x00649d50
void Unk_TensionMgr::sub_0649d50(Unk_TensionLevel level)
{
    sub_064b220(level);
}

// @func 0x00649d60
// Per-frame update, then the fact 0x18569b4d of dictionary 0x27e5a0d9 = SID of the level name.
void sub_0649d60()
{
    g_16006c0.sub_0649e70();
    FactDictionary* pDict = GetDictionary(g_1643645, 0x27e5a0d9);
    if (pDict) {
        const StringId32 id = StringToStringId(sub_06498e0(g_16006c0.sub_0649a00()), true);
        const FactEntry e(0x18569b4d, Unk_TensionBoxU32(id));
        sub_0007480(pDict, &e);
    }
}

// @func 0x00649e70
// Per-frame update under the write lock.
void Unk_TensionMgr::sub_0649e70()
{
    if (g_1600790) {
        g_1600790 = false;
    } else if (!Unk_NetIsNetGame() || sub_0418770(g_15dee08)) {
        const I32 forced = g_1520394;
        if (forced != -1) {
            m_c1 = false;
            sub_064b220((Unk_TensionLevel)forced);
        } else if (m_c1) {
            m_c1 = false;
            sub_064b220(kTensionNormal);
        } else {
            ((Unk_TensionState*)m_fsm.m_pState)->vf_38(sub_064aa80(GetLevel()));
        }
    }

    Unk_WriteLock(&m_lock);
    bool sfxOn = false;
    const Unk_TensionLevel level = GetLevel();
    if (level == kTensionSearch || level == kTensionUnaware)
        sfxOn = sub_064b3d0();

    const bool listen = ((const Unk_ListenMode*)g_178c858)->sub_0a9d5e0(0);
    if (g_15f5110[0x3b] && !listen) {
        Unk_NpcManagerAccess2 access;
        const U32 numNpc = access.m_pMgr->m_numNpc;
        for (U32 i = 0; i != numNpc; i++) {
            const Unk_ProcessHandle h = sub_00d1380(access.m_pMgr, i);
            Process* pNpc = Unk_TensionHandleProcess(h.m_pRec, h.m_id);
            if (!pNpc)
                continue;
            // Original bug kept: the snapshot is not checked for NULL.
            U8* pSnap = Unk_TensionNpcSnapshot(pNpc);
            if ((pSnap[0x129] & 2) || (pSnap[0x6d8] & 4) || pSnap[0x7ce] || !pSnap[0x7d2])
                continue;

            const Unk_RenderCamera* pCam = (const Unk_RenderCamera*)sub_0aa82a0(0);
            BoundFrame* pFrame = (BoundFrame*)(pSnap + 0x60);
            Unk_Vec4f pos;
            UnkR_Store(pos, pFrame->GetLocatorWs().m_pos.m);
            float x, y;
            sub_0aac110(pCam, &x, &y, &pos);
            Unk_Vec4f sphere;
            UnkR_Store(sphere, _mm_loadu_ps((const float*)(pSnap + 0xd0)));
            const float dist = sub_0aaaa40(pCam, &sphere);
            const __m128 invRadius = UnkV_RecipNR(_mm_set1_ps(UNK_AT(float, pSnap, 0xdc)));
            const __m128 fade = _mm_max_ps(
                _mm_min_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(dist * -0.5f), invRadius), _mm_set1_ps(0.5f)),
                           _mm_loadu_ps(g_10fe8b0.m)),
                _mm_setzero_ps());

            float range = 0.4f;
            if (pSnap[0x7d1])
                range = g_10fe9a0[GetLevel() == kTensionCombat];
            const float rangeFar = UNK_AT(float, g_178c858, 0xc) * range;
            const float rangeNear = rangeFar * 0.5f;

            const __m128 npcPos = pFrame->GetLocatorWs().m_pos.m;
            const Locator cam = sub_074a020(0);
            const __m128 d = _mm_sub_ps(npcPos, cam.m_pos.m);
            const float len = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
            float t = (len - rangeNear) / (rangeFar - rangeNear);
            t = _mm_cvtss_f32(_mm_min_ss(_mm_max_ss(_mm_set_ss(t), _mm_setzero_ps()), _mm_set_ss(1.0f)));
            const float alpha = (1.0f - t) + t * 0.0f;
            sub_0639ac0(g_1600368, UNK_AT(U32, pSnap, 0x20), x, y, alpha * _mm_cvtss_f32(fade));
        }
    }

    if (sub_064b620(0)) {
        bool keep = false;
        if (!sub_0a7f180(sub_064b620(0), 0x25d76468))
            keep = sfxOn;
        sfxOn = keep;
    }
    if (!sub_064b620(0) || Unk_NetVSlot<bool (*)(Character*)>(sub_064b620(0), 0x6c0)(sub_064b620(0)) ||
        !(sub_0bc8b20(0) > 0.0f))
        sfxOn = false;
    m_sfx.sub_064b720(GetProcessDeltaTime(), sfxOn);
    m_fsm.sub_0c02960();
    Unk_WriteUnlock(&m_lock);
}

// @func 0x0064a4a0
void sub_064a4a0()
{
    g_16006c0.sub_064a4b0();
}

// @func 0x0064a4b0
// Spring m_combatBlend toward 1 while in combat and sub_0023130() > 0, else toward 0; spring
// constants from g_1629fa8 +0x54 (active) / +0x58.
void Unk_TensionMgr::sub_064a4b0()
{
    // sub_0023130 is declared unsigned; the test here is signed (setg) [V 0x64a55e].
    const I32 count = (I32)sub_0023130();
    const float dt = GetProcessDeltaTime();
    const float kIdle = UNK_AT(float, g_1629fa8, 0x58);
    Unk_ReadLock(&m_lock);
    const bool combat = GetLevel() == kTensionCombat;
    Unk_ReadUnlock(&m_lock);
    const bool active = count > 0 && combat;
    float k = UNK_AT(float, g_1629fa8, 0x54);
    float target;
    if (active)
        target = 1.0f;
    else
        target = 0.0f;
    if (!active)
        k = kIdle;

    float vel;
    if (m_combatVel.m_key[0] == (I16)active) {
        vel = m_combatVel.m_vel;
    } else {
        vel = 0.0f;
        m_combatVel.m_vel = 0.0f;
    }
    m_combatVel.m_key[0] = m_combatVel.m_key[1];
    m_combatVel.m_key[1] = active;

    const float x = dt * k;
    const float decay = 1.f / (x + 1.f + x * (x * 0.48f) + x * (x * (x * 0.235f)));
    const float diff = m_combatBlend - target;
    const float step = dt * (vel + k * diff);
    m_combatVel.m_vel = decay * (vel - k * step);
    m_combatBlend = target + decay * (diff + step);
}

// @func 0x0064a660
float sub_064a660()
{
    return g_16006c0.sub_064a670();
}

// @func 0x0064a670
// Spring m_blendB toward 0 while g_1622210 +0x1c1d is clear and the level is below "Unaware",
// else toward 1; constants g_1629fa8 +0x60 / +0x5c.
float Unk_TensionMgr::sub_064a670()
{
    const float dt = GetProcessDeltaTime();
    const U8 flag = ((const U8*)&g_1622210)[0x1c1d];
    const float kCalm = UNK_AT(float, g_1629fa8, 0x60);
    Unk_ReadLock(&m_lock);
    const bool low = (U32)(GetLevel() - kTensionUnaware) > 2;
    Unk_ReadUnlock(&m_lock);
    const bool calm = !flag && low;
    float target = 0.0f;
    float k = kCalm;
    if (!calm) {
        k = UNK_AT(float, g_1629fa8, 0x5c);
        target = 1.0f;
    }
    const I32 key = !calm;

    float vel;
    if (m_blendBVel.m_key[0] == key) {
        vel = m_blendBVel.m_vel;
    } else {
        vel = 0.0f;
        m_blendBVel.m_vel = 0.0f;
    }
    m_blendBVel.m_key[0] = m_blendBVel.m_key[1];
    m_blendBVel.m_key[1] = key;

    const float x = dt * k;
    const float decay = 1.f / (x + 1.f + x * (x * 0.48f) + x * (x * (x * 0.235f)));
    const float diff = m_blendB - target;
    const float step = dt * (vel + k * diff);
    m_blendBVel.m_vel = decay * (vel - k * step);
    m_blendB = target + decay * (diff + step);
    return m_blendB;
}

// @func 0x0064a820
// *pOut = frames since `level` was last active (g_16006c0).
I32* sub_064a820(I32* pOut, U32 level)
{
    *pOut = Unk_TensionClock()->m_frame - g_16006c0.m_levelTime[level];
    return pOut;
}

// @func 0x0064a860
I32* sub_064a860(I32* pOut, const Unk_TensionMgr* pMgr, U32 level)
{
    *pOut = Unk_TensionClock()->m_frame - pMgr->m_levelTime[level];
    return pOut;
}

// @func 0x0064a8a0 sym=_ZN14Unk_TensionMgrC2Ev
Unk_TensionMgr::Unk_TensionMgr()
{
    __atomic_store_n(&m_lock, 0, __ATOMIC_SEQ_CST);
    m_levelTime[0] = 0;
    m_levelTime[1] = 0;
    m_levelTime[2] = 0;
    m_levelTime[3] = 0;
    m_levelTime[4] = 0;
    m_changeTime = 0;
    m_combatBlend = 0.0f;
    m_blendB = 0.0f;
    m_combatVel.m_vel = 0.0f;
    m_combatVel.m_key[0] = 0;
    m_combatVel.m_key[1] = 0;
    m_blendBVel.m_vel = 0.0f;
    m_blendBVel.m_key[0] = 0;
    m_blendBVel.m_key[1] = 0;
    m_c0 = false;
    m_c1 = false;
}

// @func 0x0064a910
// DC settings block 0x7076bb6a (state timers, in seconds).
const float* sub_064a910()
{
    return (const float*)LookupPointer(0x7076bb6a);
}

// @func 0x0064a920
// Level changed: tell the dialog manager, broadcast state-script event 0x7c2cb900 (new, old)
// and, outside network games, evaluate the script lambda 0x99e66dcb (new, old).
void Unk_TensionMgr::sub_064a920(Unk_TensionLevel level, Unk_TensionLevel prev)
{
    sub_00150e0(g_1565d90, level);
    Unk_BoxedValue p0, p1, p2, p3;
    p0.m_type = 3;
    p1.m_type = 3;
    p2.m_type = 0;
    p3.m_type = 0;
    *(U32*)&p0.m_value = level;
    *(U32*)&p1.m_value = prev;
    p2.m_value = 0;
    p3.m_value = 0;
    sub_0777390(&g_1642b90, 0x7c2cb900, &p0, &p1, &p2, &p3);
    if (Unk_NetIsNetGame())
        return;
    const U32* pLambda = (const U32*)sub_0bc4d50(0x99e66dcb, g_1567860, NULL);
    if (pLambda && pLambda[-1] == 0x9ed499e1) {
        Unk_ScriptValue argv[2];
        argv[0].m_u64 = (U32)level;
        argv[1].m_u64 = (U32)prev;
        // Inlined ScriptManager::Eval (script-manager.h line 0x22c; this TU's relative path).
        const U32 id = pLambda[6];
        if (id != 0 && id != 0x99e66dcb) {
            RECON_ASSERTF(false, "false", "../../shared/src\\ndlib/script/script-manager.h", "Eval", 0x22c,
                          "Script ID mismatch ( desired: '%s' / actual: '%s' )", "", "");
        } else {
            EvalEx((const Unk_ScriptLambda*)pLambda, 2, argv);
        }
    }
}

// @func 0x0064aa70
// Empty; no callers or table references (role UNRESOLVED).
void sub_064aa70()
{
}

// @func 0x0064aa80
// The level the world suggests: "Unaware" (2) when g_15f5110 +0x9e is set; otherwise
// "Combat" / "Search" when an enemy NPC is aware of the player (sub_064ab30, sub_064acf0),
// else "Unaware" when a level <= 1 meets a hostile NPC (sub_064aeb0), else 2 or `cur`.
// Network games never go below 2 and read 3 without the net manager.
Unk_TensionLevel Unk_TensionMgr::sub_064aa80(Unk_TensionLevel cur)
{
    Unk_TensionLevel level = kTensionUnaware;
    if (!g_15f5110[0x9e]) {
        if (sub_064ab30()) {
            level = sub_064acf0() ? kTensionCombat : kTensionSearch;
        } else if (cur <= kTensionNormal) {
            if (sub_064aeb0(0))
                cur = kTensionUnaware;
            level = cur;
        }
    }
    if (Unk_NetIsNetGame()) {
        const Unk_TensionLevel atLeast = level >= kTensionUnaware ? level : kTensionUnaware;
        return sub_03eb200(g_15d5d40) ? atLeast : kTensionCombat;
    }
    return level;
}

// @func 0x0064ab30
// True when an NPC hostile to the player's faction has snapshot byte +0x7cd set.
bool Unk_TensionMgr::sub_064ab30()
{
    Unk_NpcManagerAccess2 access;
    const U32 numNpc = access.m_pMgr->m_numNpc;
    const U8 faction = sub_064ba00();
    for (U32 i = 0; i < numNpc; i++) {
        const Unk_ProcessHandle h = sub_00d1380(access.m_pMgr, i);
        Process* pNpc = Unk_TensionHandleProcess(h.m_pRec, h.m_id);
        if (!pNpc)
            continue;
        // Original bug kept: the snapshot is not checked for NULL.
        U8* pSnap = Unk_TensionNpcSnapshot(pNpc);
        if ((pSnap[0x129] & 2) || (pSnap[0x6d8] & 4))
            continue;
        if (g_1645f10.sub_07ce550(pSnap[0x100], faction) && pSnap[0x7cd])
            return true;
    }
    return false;
}

// @func 0x0064acf0
// Same walk as sub_064ab30, testing snapshot byte +0x7cc.
bool Unk_TensionMgr::sub_064acf0()
{
    Unk_NpcManagerAccess2 access;
    const U32 numNpc = access.m_pMgr->m_numNpc;
    const U8 faction = sub_064ba00();
    for (U32 i = 0; i < numNpc; i++) {
        const Unk_ProcessHandle h = sub_00d1380(access.m_pMgr, i);
        Process* pNpc = Unk_TensionHandleProcess(h.m_pRec, h.m_id);
        if (!pNpc)
            continue;
        // Original bug kept: the snapshot is not checked for NULL.
        U8* pSnap = Unk_TensionNpcSnapshot(pNpc);
        if ((pSnap[0x129] & 2) || (pSnap[0x6d8] & 4))
            continue;
        if (g_1645f10.sub_07ce550(pSnap[0x100], faction) && pSnap[0x7cc])
            return true;
    }
    return false;
}

// @func 0x0064aeb0
// True when, for some player slot, a hostile NPC (optionally of type `typeId`; 0 = any) without
// snapshot byte +0x7ce has a per-player stamp (+0x780[slot]) less than 0x2328 frames old and
// newer than the last level change.
bool Unk_TensionMgr::sub_064aeb0(StringId32 typeId)
{
    Unk_NpcManagerAccess2 access;
    const U32 numNpc = access.m_pMgr->m_numNpc;
    const U32 maxPlayers = Unk_NetIsNetGame() ? 8 : 1;
    const U8 faction = sub_064ba00();
    for (U64 slot = 0; slot < maxPlayers; slot++) {
        if (!numNpc)
            continue;
        for (U32 i = 0; i < numNpc; i++) {
            const Unk_ProcessHandle h = sub_00d1380(access.m_pMgr, i);
            Process* pNpc = Unk_TensionHandleProcess(h.m_pRec, h.m_id);
            if (!pNpc)
                continue;
            // Original bug kept: the snapshot is not checked for NULL.
            U8* pSnap = Unk_TensionNpcSnapshot(pNpc);
            if ((pSnap[0x129] & 2) || (pSnap[0x6d8] & 4) || pSnap[0x7ce])
                continue;
            if (!g_1645f10.sub_07ce550(pSnap[0x100], faction))
                continue;
            if (typeId && !sub_0bebb00(UNK_AT(const void*, pSnap, 8), typeId))
                continue;
            const I32 stamp = UNK_AT(I32, pSnap, 0x780 + slot * 4);
            if (Unk_TensionClock()->m_frame - stamp > 0x2327)
                continue;
            if (stamp > m_changeTime)
                return true;
        }
    }
    return false;
}

// @func 0x0064b220
// Change the level: stamp the change, and when it differs, (net) send the net event, switch the
// machine to the level's state, then sub_064a920 outside the lock.
void Unk_TensionMgr::sub_064b220(Unk_TensionLevel level)
{
    Unk_WriteLock(&m_lock);
    m_changeTime = Unk_TensionClock()->m_frame;
    m_c1 = false;
    const Unk_TensionLevel prev = GetLevel();
    if (prev == level) {
        Unk_WriteUnlock(&m_lock);
        return;
    }
    if (Unk_NetIsNetGame() && sub_0418770(g_15dee08))
        sub_03db550(level);
    switch (level) {
    case kTensionSlow:    m_fsm.SetupNextState(&g_16007f8, NULL, 0); break;
    case kTensionNormal:  m_fsm.SetupNextState(&g_16007e0, NULL, 0); break;
    case kTensionUnaware: m_fsm.SetupNextState(&g_16007c8, NULL, 0); break;
    case kTensionCombat:  m_fsm.SetupNextState(&g_1600798, NULL, 0); break;
    case kTensionSearch:  m_fsm.SetupNextState(&g_16007b0, NULL, 0); break;
    }
    Unk_WriteUnlock(&m_lock);
    sub_064a920(level, prev);
}

// @func 0x0064b380
// The current state's level; "Combat" (3) in a network game the net manager does not allow.
Unk_TensionLevel Unk_TensionMgr::GetLevel()
{
    if (Unk_NetIsNetGame() && !sub_03eb200(g_15d5d40))
        return kTensionCombat;
    return ((Unk_TensionState*)m_fsm.m_pState)->vf_30();
}

// @func 0x0064b3d0
// True when an NPC (not of type g_15790d0, not flagged) has its +0xf18 block's byte +0x85c set;
// shows that NPC's off-screen indicator (g_1600280) when g_15f5110 +0x3c is set.
bool Unk_TensionMgr::sub_064b3d0()
{
    Unk_NpcManagerAccess access;
    const U32 numNpc = access.m_pMgr->m_numNpc;
    sub_064ba00();   // result unused [V 0x64b40b: the player walk remains, its +0x178 read is gone]
    for (U32 i = 0; i < numNpc; i++) {
        Character* pNpc = (Character*)sub_00c9250(access.m_pMgr, i);
        if (!pNpc)
            continue;
        if (Unk_NetVSlot<bool (*)(Character*)>(pNpc, 0x6c0)(pNpc))
            continue;
        if (sub_009cde0(pNpc))
            continue;
        if (UNK_AT(U8, pNpc, 0x494) & 2)
            continue;
        if (Unk_TypeRecordIsA(((Process*)pNpc)->field_38, &g_15790d0))
            continue;
        sub_021de90(UNK_AT(void*, pNpc, 0xf40));   // result unused [V 0x64b4a1]
        if (!UNK_AT(U8, UNK_AT(U8*, pNpc, 0xf18), 0x85c))
            continue;

        const Unk_RenderCamera* pCam = (const Unk_RenderCamera*)sub_0aa82a0(0);
        Unk_Vec4f pos;
        UnkR_Store(pos, ((BoundFrame*)((U8*)pNpc + 0xd0))->GetLocatorWs().m_pos.m);
        float x, y;
        sub_0aac110(pCam, &x, &y, &pos);
        Unk_Vec4f sphere;
        UnkR_Store(sphere, sub_07dcbe0((NdGameObject*)pNpc).m);
        const float dist = sub_0aaaa40(pCam, &sphere);
        const Unk_Vec4 sphere2 = sub_07dcbe0((NdGameObject*)pNpc);
        if (g_15f5110[0x3c]) {
            const __m128 invRadius = UnkV_RecipNR(UnkV_Splat3(sphere2.m));
            const __m128 fade = _mm_max_ps(
                _mm_min_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(dist * -0.5f), invRadius), _mm_set1_ps(0.5f)),
                           _mm_loadu_ps(g_10fe900.m)),
                _mm_setzero_ps());
            sub_0639ac0(g_1600280, UNK_AT(U32, pNpc, 0xa8), x, y, _mm_cvtss_f32(fade));
        }
        return true;
    }
    return false;
}

// @func 0x0064b620
// The player of slot `index`: in network games the process of the net player tracker's handle
// (with the access hooks), else GetPlayer(index).
Character* Unk_TensionMgr::sub_064b620(U32 index)
{
    if (!Unk_NetIsNetGame()) {
        if (!GetPlayer(index))
            return NULL;
        return GetPlayer(index);
    }
    Unk_NetPlayerTracker* pTracker = sub_03ec900(g_15d5d40, index);
    if (!pTracker || !pTracker->vf_20(false))
        return NULL;
    return (Character*)Unk_ProcessFromHandle(pTracker->field_08, pTracker->field_10);
}

// @func 0x0064b720
// Fade the tension sound toward 2 (on) or 0 (off) with the spring of DC block 0x1be21b37 +0x08;
// spawn the sound (0x5cb6f31) while the value is above 0.1 and send it the value (event
// 0x19fe6d8), kill it below.  Killed at once while g_1524a70 frame block +0x60 is 0 or
// g_16006b2 is set.
void Unk_TensionSfx::sub_064b720(float dt, bool on)
{
    if (UNK_AT(float, g_1524a70.field_18, 0x60) == 0.0f || g_16006b2) {
        sub_0a7f5c0(m_pRec, m_id);
        return;
    }
    const float* pSettings = (const float*)LookupPointer(0x1be21b37);
    const float target = on ? 2.0f : 0.0f;
    const float k = pSettings[2];
    const float x = k * dt;
    const float decay = 1.f / (x + 1.f + x * (x * 0.48f) + x * (x * (x * 0.235f)));
    const float diff = m_value - target;
    const float step = (m_vel + k * diff) * dt;
    m_vel = decay * (m_vel - k * step);
    m_value = target + decay * (diff + step);
    if (!(m_value > 0.1f)) {
        sub_0a7f5c0(m_pRec, m_id);
        return;
    }

    if (!Unk_TensionHandleProcess(m_pRec, m_id)) {
        Unk_SpawnInfo_14d83b8 info(0x5cb6f31, 0);
        Process* pSound = sub_0a80bb0(&info, NULL);
        if (!pSound) {
            m_pRec = NULL;
            m_id = 0;
            return;
        }
        m_pRec = pSound->m_pHandle;
        m_id = pSound->field_8c;
        Process* p = Unk_ProcessFromHandle(m_pRec, m_id);
        if (p)
            p->m_flags &= ~0x40000u;   // byte +0x42 bit 2 [V 0x64b8e6]
    }
    if (Unk_TensionHandleProcess(m_pRec, m_id)) {
        Unk_BoxedValue ret, p0, p1, p2, p3;
        p0.m_type = 6;
        p1.m_type = 0;
        p2.m_type = 0;
        p3.m_type = 0;
        *(float*)&p0.m_value = m_value;
        p1.m_value = 0;
        p2.m_value = 0;
        p3.m_value = 0;
        sub_0a71ca0(&ret, NULL, 0, 0x19fe6d8, m_pRec, m_id, &p0, &p1, &p2, &p3);
    }
}

// @func 0x0064ba00
// Faction index (+0x178) of the first player present, 0xff without one.
U8 Unk_TensionMgr::sub_064ba00()
{
    const U32 maxPlayers = Unk_NetIsNetGame() ? 8 : 1;
    for (U32 i = 0; i < maxPlayers; i++) {
        Character* pPlayer = sub_064b620(i);
        if (pPlayer)
            return UNK_AT(U8, pPlayer, 0x178);
    }
    return 0xff;
}

// @func 0x0064ba60
void Unk_TensionMgr::sub_064ba60() { m_fsm.SetupNextState(&g_1600798, NULL, 0); }

// @func 0x0064ba80
void Unk_TensionMgr::sub_064ba80() { m_fsm.SetupNextState(&g_16007b0, NULL, 0); }

// @func 0x0064baa0
void Unk_TensionMgr::sub_064baa0() { m_fsm.SetupNextState(&g_16007c8, NULL, 0); }

// @func 0x0064bac0
void Unk_TensionMgr::sub_064bac0() { m_fsm.SetupNextState(&g_16007e0, NULL, 0); }

// @func 0x0064bae0
void Unk_TensionMgr::sub_064bae0() { m_fsm.SetupNextState(&g_16007f8, NULL, 0); }

// @func 0x0064bb00
// Player slots: 8 in network games, else 1.
U32 Unk_TensionMgr::sub_064bb00()
{
    return Unk_NetIsNetGame() ? 8 : 1;
}

// @func 0x0064bb20
// Smallest distance between a player (snapshot type sub_04d6c80) and an NPC hostile to it;
// FLT_MAX without one.  No callers or table references.
float Unk_TensionMgr::sub_064bb20()
{
    Unk_NpcManagerAccess2 access;
    const U32 numNpc = access.m_pMgr->m_numNpc;
    const U32 maxPlayers = Unk_NetIsNetGame() ? 8 : 1;
    float best = 3.40282347e+38f;
    for (U32 slot = 0; slot < maxPlayers; slot++) {
        const Unk_ProcessHandle hp = sub_04aac00(slot);
        Process* pPlayer = Unk_TensionHandleProcess(hp.m_pRec, hp.m_id);
        if (!pPlayer)
            continue;
        U8* pPlayerSnap = NULL;
        ProcessSnapshot* pSnap = (ProcessSnapshot*)pPlayer->field_80;
        if (pSnap && sub_0a73a90(pSnap) &&
            Unk_TypeRecordIsA(((ProcessSnapshot*)pPlayer->field_80)->m_pTypeRecord, sub_04d6c80()))
            pPlayerSnap = (U8*)pPlayer->field_80;
        if (!numNpc)
            continue;
        for (U32 i = 0; i != numNpc; i++) {
            const Unk_ProcessHandle h = sub_00d1380(access.m_pMgr, i);
            Process* pNpc = Unk_TensionHandleProcess(h.m_pRec, h.m_id);
            if (!pNpc)
                continue;
            // Original bugs kept: neither snapshot is checked for NULL.
            U8* pNpcSnap = Unk_TensionNpcSnapshot(pNpc);
            if ((pNpcSnap[0x129] & 2) || (pNpcSnap[0x6d8] & 4))
                continue;
            if (!g_1645f10.sub_07ce550(pPlayerSnap[0x100], pNpcSnap[0x100]))
                continue;
            const __m128 npcPos = ((BoundFrame*)(pNpcSnap + 0x60))->GetLocatorWs().m_pos.m;
            const __m128 d = _mm_sub_ps(npcPos, ((BoundFrame*)(pPlayerSnap + 0x60))->GetLocatorWs().m_pos.m);
            best = _mm_cvtss_f32(_mm_min_ss(UnkV_SafeSqrt(UnkV_Dot3(d, d)), _mm_set_ss(best)));
        }
    }
    return best;
}

// @func 0x0064be30 sym=_ZN14Unk_TensionSfxC2Ev
Unk_TensionSfx::Unk_TensionSfx()
{
    m_pRec = NULL;
    m_id = 0;
    m_value = 0.0f;
    m_vel = 0.0f;
}

// @func 0x0064be50
// State factories (the machine pushes its buffer allocator around the call).
static Unk_TensionState* sub_064be50(const Unk_FsmStateDesc* pDesc, void*)
{
    return new Unk_TensionStateCombat(pDesc);
}

// @func 0x0064be90
static Unk_TensionState* sub_064be90(const Unk_FsmStateDesc* pDesc, void*)
{
    return new Unk_TensionStateSearch(pDesc);
}

// @func 0x0064bed0
static Unk_TensionState* sub_064bed0(const Unk_FsmStateDesc* pDesc, void*)
{
    return new Unk_TensionStateUnaware(pDesc);
}

// @func 0x0064bf10
static Unk_TensionState* sub_064bf10(const Unk_FsmStateDesc* pDesc, void*)
{
    return new Unk_TensionStateNormal(pDesc);
}

// @func 0x0064bf50
static Unk_TensionState* sub_064bf50(const Unk_FsmStateDesc* pDesc, void*)
{
    return new Unk_TensionStateSlow(pDesc);
}

// @func 0x0064bf90
// When the previous state was 0x85488a41, 0x2e13aa66 or 0x0adb6a29 (SIDs of three of the state
// names [I]): post event 0xa6ff853b to players 0 and 1 (bucket queue g_176fe00).
void Unk_TensionMgr::sub_064bf90()
{
    const Unk_FsmStateDesc* pPrev = m_fsm.m_pPrevState;
    if (!pPrev)
        return;
    const StringId32 id = *(const StringId32*)((const U8*)pPrev + 0x10);
    if (id != 0x85488a41 && id != 0x2e13aa66 && id != 0x0adb6a29)
        return;
    if (sub_064b620(0)) {
        const Unk_ProcessHandle h = Unk_NetHandleOf(sub_064b620(0));
        Unk_BoxedValue p0, p1, p2, p3;
        p0.m_type = 0; p1.m_type = 0; p2.m_type = 0; p3.m_type = 0;
        p0.m_value = 0; p1.m_value = 0; p2.m_value = 0; p3.m_value = 0;
        sub_0a72150(NULL, 0, &g_176fe00, 0xa6ff853b, h.m_pRec, h.m_id, &p0, &p1, &p2, &p3);
    }
    if (sub_064b620(1)) {
        const Unk_ProcessHandle h = Unk_NetHandleOf(sub_064b620(1));
        Unk_BoxedValue p0, p1, p2, p3;
        p0.m_type = 0; p1.m_type = 0; p2.m_type = 0; p3.m_type = 0;
        p0.m_value = 0; p1.m_value = 0; p2.m_value = 0; p3.m_value = 0;
        sub_0a72150(NULL, 0, &g_176fe00, 0xa6ff853b, h.m_pRec, h.m_id, &p0, &p1, &p2, &p3);
    }
}

// @func 0x0064c120
// True in "Combat" (read lock).
bool sub_064c120()
{
    Unk_ReadLock(&g_16006c0.m_lock);
    const bool r = g_16006c0.GetLevel() == kTensionCombat;
    Unk_ReadUnlock(&g_16006c0.m_lock);
    return r;
}

// @func 0x0064c1b0
// True in "Unaware" or "Search" (two read-locked level reads).
bool sub_064c1b0()
{
    if (g_16006c0.sub_0649a00() == kTensionUnaware)
        return true;
    return g_16006c0.sub_0649a00() == kTensionSearch;
}

// @func 0x0064c2b0
// True in "Normal" or "Slow".
bool sub_064c2b0()
{
    if (g_16006c0.sub_0649a00() == kTensionNormal)
        return true;
    return g_16006c0.sub_0649a00() == kTensionSlow;
}

// @func 0x0064c3b0 sym=_ZN16Unk_TensionStateD2Ev
// @func 0x0064c3c0 sym=_ZN16Unk_TensionStateD0Ev
Unk_TensionState::~Unk_TensionState()
{
}

// @func 0x0064c3d0
void Unk_TensionState::LatchStartTime()
{
    RECON_ASSERT(m_pSelf, "pSelf", FSM_H_FILE, "LatchStartTime", 0x61);
    m_startTime = Unk_TensionClock()->m_frame;
}

// @func 0x0064c450
Clock* Unk_TensionState::vf_40()
{
    return Unk_TensionClock();
}

// @func 0x0064c480
void Unk_TensionState::vf_48()
{
}

// @func 0x0064c490
void Unk_TensionMgr::vf_00()
{
    m_fsm.SetupNextState(&g_16007e0, NULL, 0);
}

// @func 0x0064c4b0
U32 Unk_TensionMgr::vf_08()
{
    return 0x78;
}

// @func 0x0064c4c0 sym=_ZN14Unk_TensionFsmD2Ev
// @func 0x0064c4d0 sym=_ZN14Unk_TensionFsmD0Ev
Unk_TensionFsm::~Unk_TensionFsm()
{
}

// @func 0x0064c4f0 sym=_ZN22Unk_TensionStateCombatD2Ev
// @func 0x0064c500 sym=_ZN22Unk_TensionStateCombatD0Ev
Unk_TensionStateCombat::~Unk_TensionStateCombat()
{
}

// @func 0x0064c510
// Enter "Combat": restart the timer, stamp g_16006ac, send event 0x9f893922 (0xdde1eee3) from
// the context process to player 0, start camera 0x31f1f326's g_158ad80 on screens 0 and 1, and
// copy the context process's clock frame to every NPC's +0xf98.
void Unk_TensionStateCombat::vf_18()
{
    m_timer = vf_40()->m_frame;
    g_160069c.field_10 = UNK_AT(I32, g_1524a70.field_18, 0x58);
    {
        const Unk_ProcessHandle from = Unk_NetHandleOf(GetContextProcess());
        const Unk_ProcessHandle to = Unk_NetHandleOf(GetPlayer(0));
        Unk_BoxedValue ret, p0, p1, p2, p3;
        p0.m_type = 3;
        p1.m_type = 0;
        p2.m_type = 0;
        p3.m_type = 0;
        *(U32*)&p0.m_value = 0xdde1eee3;
        p1.m_value = 0;
        p2.m_value = 0;
        p3.m_value = 0;
        sub_0a71ca0(&ret, from.m_pRec, from.m_id, 0x9f893922, to.m_pRec, to.m_id, &p0, &p1, &p2, &p3);
    }
    for (U32 screen = 0; screen < 2; screen++) {
        const Unk_CameraConfig* pConfig = (const Unk_CameraConfig*)g_158ad80;
        CameraControl* pCam = sub_028c7d0(screen, &pConfig);
        if (pCam && UNK_AT(U32, pCam, 0x30) == 0x31f1f326) {
            void* pCfg = g_158ad80;
            const uint64_t params = 0;
            sub_028c780(screen, &pCfg, 1, &params, NULL);
        }
    }
    Unk_NpcManagerAccess access;
    for (U32 i = 0; i < access.m_pMgr->m_numNpc; i++) {
        Process* pNpc = sub_00c9250(access.m_pMgr, i);
        if (pNpc)
            UNK_AT(I32, pNpc, 0xf98) = GetContextProcess()->field_b0->m_frame;
    }
}

// @func 0x0064c740
// Exit "Combat": clear byte +0xb8 of the first NPC's +0xec0 block.
void Unk_TensionStateCombat::vf_20()
{
    Unk_NpcManagerAccessC access;   // constructor 0xd5b90
    for (U32 i = 0; i < access.m_pMgr->m_numNpc; i++) {
        Process* pNpc = sub_00c9250(access.m_pMgr, i);
        if (pNpc && UNK_AT(U8*, pNpc, 0xec0)) {
            UNK_AT(U8, UNK_AT(U8*, pNpc, 0xec0), 0xb8) = 0;
            break;
        }
    }
}

// @func 0x0064c7e0
Unk_TensionLevel Unk_TensionStateCombat::vf_30()
{
    return kTensionCombat;
}

// @func 0x0064c7f0
// "Combat": follow a suggested lower level once the DC timer for it (settings +0x00 Slow /
// Normal, +0x08 Unaware, +0x04 Search, seconds) has run; a suggested "Combat" restarts it.
void Unk_TensionStateCombat::vf_38(Unk_TensionLevel suggested)
{
    Unk_TensionState::vf_38(suggested);
    Unk_TensionMgr* pMgr = m_pSelf;
    switch (suggested) {
    case kTensionSlow: {
        Clock* pClock = vf_40();
        const I32 limit = (I32)(sub_064a910()[0] * 300.0f);
        if (pClock->m_frame - m_timer < limit)
            return;
        pMgr->sub_064b220(kTensionSlow);
        return;
    }
    case kTensionNormal: {
        Clock* pClock = vf_40();
        const I32 limit = (I32)(sub_064a910()[0] * 300.0f);
        if (pClock->m_frame - m_timer < limit)
            return;
        pMgr->sub_064b220(kTensionNormal);
        return;
    }
    case kTensionUnaware: {
        Clock* pClock = vf_40();
        const I32 limit = (I32)(sub_064a910()[2] * 300.0f);
        if (pClock->m_frame - m_timer < limit)
            return;
        pMgr->sub_064b220(kTensionUnaware);
        return;
    }
    case kTensionCombat:
        m_timer = vf_40()->m_frame;
        return;
    case kTensionSearch: {
        Clock* pClock = vf_40();
        const I32 limit = (I32)(sub_064a910()[1] * 300.0f);
        if (pClock->m_frame - m_timer < limit)
            return;
        pMgr->sub_064b220(kTensionSearch);
        return;
    }
    }
}

// @func 0x0064c970 sym=_ZN22Unk_TensionStateSearchD2Ev
// @func 0x0064c980 sym=_ZN22Unk_TensionStateSearchD0Ev
Unk_TensionStateSearch::~Unk_TensionStateSearch()
{
}

// @func 0x0064c990
void Unk_TensionStateSearch::vf_18()
{
    m_timer = vf_40()->m_frame;
}

// @func 0x0064c9b0
Unk_TensionLevel Unk_TensionStateSearch::vf_30()
{
    return kTensionSearch;
}

// @func 0x0064c9c0
// "Search": a suggested lower level wins after settings +0x0c (Slow, Normal) / +0x10 (Unaware)
// seconds; a suggested "Combat" switches at once; "Search" restarts the timer.
void Unk_TensionStateSearch::vf_38(Unk_TensionLevel suggested)
{
    Unk_TensionState::vf_38(suggested);
    Unk_TensionMgr* pMgr = m_pSelf;
    switch (suggested) {
    case kTensionSlow: {
        Clock* pClock = vf_40();
        const I32 limit = (I32)(sub_064a910()[3] * 300.0f);
        if (pClock->m_frame - m_timer < limit)
            return;
        pMgr->sub_064b220(kTensionSlow);
        return;
    }
    case kTensionNormal: {
        Clock* pClock = vf_40();
        const I32 limit = (I32)(sub_064a910()[3] * 300.0f);
        if (pClock->m_frame - m_timer < limit)
            return;
        pMgr->sub_064b220(kTensionNormal);
        return;
    }
    case kTensionUnaware: {
        Clock* pClock = vf_40();
        const I32 limit = (I32)(sub_064a910()[4] * 300.0f);
        if (pClock->m_frame - m_timer < limit)
            return;
        pMgr->sub_064b220(kTensionUnaware);
        return;
    }
    case kTensionCombat:
        pMgr->sub_064b220(kTensionCombat);
        return;
    case kTensionSearch:
        m_timer = vf_40()->m_frame;
        return;
    }
}

// @func 0x0064cb10 sym=_ZN23Unk_TensionStateUnawareD2Ev
// @func 0x0064cb20 sym=_ZN23Unk_TensionStateUnawareD0Ev
Unk_TensionStateUnaware::~Unk_TensionStateUnaware()
{
}

// @func 0x0064cb30
void Unk_TensionStateUnaware::vf_18()
{
    m_timer = vf_40()->m_frame;
}

// @func 0x0064cb50
Unk_TensionLevel Unk_TensionStateUnaware::vf_30()
{
    return kTensionUnaware;
}

// @func 0x0064cb60
// "Unaware": a suggested "Slow" / "Normal" wins after settings +0x14 seconds; "Combat" and
// "Search" switch at once and broadcast state-script event 0xa0d1bba1; "Unaware" restarts the
// timer.
void Unk_TensionStateUnaware::vf_38(Unk_TensionLevel suggested)
{
    Unk_TensionState::vf_38(suggested);
    Unk_TensionMgr* pMgr = m_pSelf;
    switch (suggested) {
    case kTensionSlow: {
        Clock* pClock = vf_40();
        const I32 limit = (I32)(sub_064a910()[5] * 300.0f);
        if (pClock->m_frame - m_timer < limit)
            return;
        pMgr->sub_064b220(kTensionSlow);
        return;
    }
    case kTensionNormal: {
        Clock* pClock = vf_40();
        const I32 limit = (I32)(sub_064a910()[5] * 300.0f);
        if (pClock->m_frame - m_timer < limit)
            return;
        pMgr->sub_064b220(kTensionNormal);
        return;
    }
    case kTensionUnaware:
        m_timer = vf_40()->m_frame;
        return;
    case kTensionCombat: {
        pMgr->sub_064b220(kTensionCombat);
        Unk_BoxedValue p0, p1, p2, p3;
        p0.m_type = 0; p1.m_type = 0; p2.m_type = 0; p3.m_type = 0;
        p0.m_value = 0; p1.m_value = 0; p2.m_value = 0; p3.m_value = 0;
        sub_0777390(&g_1642b90, 0xa0d1bba1, &p0, &p1, &p2, &p3);
        return;
    }
    case kTensionSearch: {
        pMgr->sub_064b220(kTensionSearch);
        Unk_BoxedValue p0, p1, p2, p3;
        p0.m_type = 0; p1.m_type = 0; p2.m_type = 0; p3.m_type = 0;
        p0.m_value = 0; p1.m_value = 0; p2.m_value = 0; p3.m_value = 0;
        sub_0777390(&g_1642b90, 0xa0d1bba1, &p0, &p1, &p2, &p3);
        return;
    }
    }
}

// Enter of "Normal" and "Slow" (the two bodies are identical): when the manager is initialised,
// clear g_16006ac, sub_0020db0, send events 0xe57959af and 0x9f893922 (0x9e45ca69) from the
// context process to player 0 and start camera 0x31f1f326's g_158ad80 on screens 0 and 1.
static inline void Unk_TensionCalmEnter(Unk_TensionMgr* pMgr)
{
    pMgr->sub_064bf90();
    if (!pMgr->m_c0)
        return;
    g_160069c.field_10 = 0;
    sub_0020db0();
    {
        const Unk_ProcessHandle from = Unk_NetHandleOf(GetContextProcess());
        const Unk_ProcessHandle to = Unk_NetHandleOf(GetPlayer(0));
        Unk_BoxedValue ret, p0, p1, p2, p3;
        p0.m_type = 0; p1.m_type = 0; p2.m_type = 0; p3.m_type = 0;
        p0.m_value = 0; p1.m_value = 0; p2.m_value = 0; p3.m_value = 0;
        sub_0a71ca0(&ret, from.m_pRec, from.m_id, 0xe57959af, to.m_pRec, to.m_id, &p0, &p1, &p2, &p3);
    }
    {
        const Unk_ProcessHandle from = Unk_NetHandleOf(GetContextProcess());
        const Unk_ProcessHandle to = Unk_NetHandleOf(GetPlayer(0));
        Unk_BoxedValue ret, p0, p1, p2, p3;
        p0.m_type = 3;
        p1.m_type = 0;
        p2.m_type = 0;
        p3.m_type = 0;
        *(U32*)&p0.m_value = 0x9e45ca69;
        p1.m_value = 0;
        p2.m_value = 0;
        p3.m_value = 0;
        sub_0a71ca0(&ret, from.m_pRec, from.m_id, 0x9f893922, to.m_pRec, to.m_id, &p0, &p1, &p2, &p3);
    }
    for (U32 screen = 0; screen < 2; screen++) {
        const Unk_CameraConfig* pConfig = (const Unk_CameraConfig*)g_158ad80;
        CameraControl* pCam = sub_028c7d0(screen, &pConfig);
        if (pCam && UNK_AT(U32, pCam, 0x30) == 0x31f1f326) {
            void* pCfg = g_158ad80;
            const uint64_t params = 0;
            sub_028c780(screen, &pCfg, 1, &params, NULL);
        }
    }
}

// @func 0x0064cd60 sym=_ZN22Unk_TensionStateNormalD2Ev
// @func 0x0064cd70 sym=_ZN22Unk_TensionStateNormalD0Ev
Unk_TensionStateNormal::~Unk_TensionStateNormal()
{
}

// @func 0x0064cd80
void Unk_TensionStateNormal::vf_18()
{
    Unk_TensionCalmEnter(m_pSelf);
}

// @func 0x0064d000
Unk_TensionLevel Unk_TensionStateNormal::vf_30()
{
    return kTensionNormal;
}

// @func 0x0064d010
// "Normal": "Slow" and "Unaware" switch at once; "Combat" and "Search" switch and broadcast
// state-script event 0xa0d1bba1.
void Unk_TensionStateNormal::vf_38(Unk_TensionLevel suggested)
{
    Unk_TensionState::vf_38(suggested);
    Unk_TensionMgr* pMgr = m_pSelf;
    switch (suggested) {
    case kTensionSlow:
        pMgr->sub_064b220(kTensionSlow);
        return;
    case kTensionUnaware:
        pMgr->sub_064b220(kTensionUnaware);
        return;
    case kTensionCombat: {
        pMgr->sub_064b220(kTensionCombat);
        Unk_BoxedValue p0, p1, p2, p3;
        p0.m_type = 0; p1.m_type = 0; p2.m_type = 0; p3.m_type = 0;
        p0.m_value = 0; p1.m_value = 0; p2.m_value = 0; p3.m_value = 0;
        sub_0777390(&g_1642b90, 0xa0d1bba1, &p0, &p1, &p2, &p3);
        return;
    }
    case kTensionSearch: {
        pMgr->sub_064b220(kTensionSearch);
        Unk_BoxedValue p0, p1, p2, p3;
        p0.m_type = 0; p1.m_type = 0; p2.m_type = 0; p3.m_type = 0;
        p0.m_value = 0; p1.m_value = 0; p2.m_value = 0; p3.m_value = 0;
        sub_0777390(&g_1642b90, 0xa0d1bba1, &p0, &p1, &p2, &p3);
        return;
    }
    default:
        return;
    }
}

// @func 0x0064d170 sym=_ZN20Unk_TensionStateSlowD2Ev
// @func 0x0064d180 sym=_ZN20Unk_TensionStateSlowD0Ev
Unk_TensionStateSlow::~Unk_TensionStateSlow()
{
}

// @func 0x0064d190
void Unk_TensionStateSlow::vf_18()
{
    Unk_TensionCalmEnter(m_pSelf);
}

// @func 0x0064d410
Unk_TensionLevel Unk_TensionStateSlow::vf_30()
{
    return kTensionSlow;
}

// @func 0x0064d420
// "Slow": "Normal" and "Unaware" switch at once; "Combat" and "Search" switch and broadcast
// state-script event 0xa0d1bba1.
void Unk_TensionStateSlow::vf_38(Unk_TensionLevel suggested)
{
    Unk_TensionState::vf_38(suggested);
    Unk_TensionMgr* pMgr = m_pSelf;
    switch (suggested) {
    case kTensionNormal:
        pMgr->sub_064b220(kTensionNormal);
        return;
    case kTensionUnaware:
        pMgr->sub_064b220(kTensionUnaware);
        return;
    case kTensionCombat: {
        pMgr->sub_064b220(kTensionCombat);
        Unk_BoxedValue p0, p1, p2, p3;
        p0.m_type = 0; p1.m_type = 0; p2.m_type = 0; p3.m_type = 0;
        p0.m_value = 0; p1.m_value = 0; p2.m_value = 0; p3.m_value = 0;
        sub_0777390(&g_1642b90, 0xa0d1bba1, &p0, &p1, &p2, &p3);
        return;
    }
    case kTensionSearch: {
        pMgr->sub_064b220(kTensionSearch);
        Unk_BoxedValue p0, p1, p2, p3;
        p0.m_type = 0; p1.m_type = 0; p2.m_type = 0; p3.m_type = 0;
        p0.m_value = 0; p1.m_value = 0; p2.m_value = 0; p3.m_value = 0;
        sub_0777390(&g_1642b90, 0xa0d1bba1, &p0, &p1, &p2, &p3);
        return;
    }
    default:
        return;
    }
}

// @func 0x0064d590 sym=_GLOBAL__sub_I_tension.cpp
// Static initialiser: the settings block, the manager (destructor registered with
// __cxa_atexit) and the five state records.
static struct Unk_TensionInit
{
    Unk_TensionInit()
    {
        sub_00e9700(&g_1600798, (Unk_BehaviorStateFactoryFn)sub_064be50, "Combat", 3);
        sub_00e9700(&g_16007b0, (Unk_BehaviorStateFactoryFn)sub_064be90, "Search", 3);
        sub_00e9700(&g_16007c8, (Unk_BehaviorStateFactoryFn)sub_064bed0, "Unaware", 3);
        sub_00e9700(&g_16007e0, (Unk_BehaviorStateFactoryFn)sub_064bf10, "Normal", 3);
        sub_00e9700(&g_16007f8, (Unk_BehaviorStateFactoryFn)sub_064bf50, "Slow", 3);
    }
} s_tensionInit;
