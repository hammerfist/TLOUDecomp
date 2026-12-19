// shared/src/gamelib/cutscene/nd-cutscene.cpp (TU 975)
// Address range 0x9566c0..0x959d21, 55 functions (all reconstructed here).
// Path evidence: the assert file string 'c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/
// cutscene/nd-cutscene.cpp' in SetupAttachSystem (unique-cpp-path-string).
// Reconstructed by o55-glib-3.
//
// NdCutscene (type record g_16e29e8, parent Process, vtable 0x14e89a8, 0x160 bytes [N: the
// registration strings in the static initialiser 0x959c40]) plays one cutscene of a sequence for
// its parent NdCutsceneController ['No NdCutsceneController parent process!'].  It is spawned with an
// NdCutsceneSpawnInfo ['No NdCutsceneSpawnInfo user data pointer!'] naming the cutscene, looks the
// cutscene up (sub_075cfb0), allocates per-actor / per-track / attach arrays, a playback clock
// (Unk_CutsceneClock) and a camera block, and has two states [N: state records]:
//   Active (g_16e2b80, vtable 0x14e8b40, priority 5): Update advances the clock (sub_09577a0) and,
//          when it reports the end, stops and notifies the controller (event 0xcaa880ee);
//          OnEvent handles stop / pause / loop / speed / frame / restart events.
//   Idle   (g_16e2ba0, vtable 0x14e8b88, priority 6): no behaviour.
// Event ids and the meaning of the NdCutscene fields are [I] unless noted; the message hashes are
// kept as numbers.
//
// Playback and camera reconstruction by pending8.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"         // Process, Unk_ProcessSpawnInfo, Unk_Event, sub_0a71ca0, sub_0beb8e0
#include "unk/ndlib-util.h"      // BoxedValue accessors sub_0becf70 / sub_0bed080, sub_0be8750
#include "unk/game-object.h"     // Unk_ProcessStateObj, Unk_StateRecord, Unk_ParticleRef, g_16970f0
#include "unk/anim-layer.h"      // Unk_AttachSystem, Unk_AttachPointSpec
#include "unk/gamelib-script.h"  // sub_07e05f0
#include "unk/startup.h"         // g_1524a70, PushAllocator, PopAllocator
#include "unk/level.h"           // Unk_GameIface
#include "unk/sfx-process.h"     // g_1622210, sub_0718fb0
#include "unk/render.h"          // sub_0a60830, sub_0a60c20
#include "unk/ndlib-fx.h"        // g_179fe00 (the light manager; the GOT word 0x1512e98 points at it)
#include "unk/profiling.h"       // g_1773ad0
#include "unk/cutscene.h"
#include "../../corelib/memory/allocator-heap.h"   // AllocatorHeap

#define ND_CUTSCENE_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/cutscene/nd-cutscene.cpp"

void* operator new(size_t size);
void* operator new[](size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }

#include "unk/gl-nd-cutscene.h"

class NdCutscene::Active : public Unk_ProcessStateObj
{
public:
    virtual ~Active();
    virtual void OnEvent(Unk_Event* pEvent);
    virtual void Enter();
    virtual void Exit();
    virtual void Update();
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);
};

class NdCutscene::Idle : public Unk_ProcessStateObj
{
public:
    virtual ~Idle();
    virtual void Enter();
    virtual void Exit();
    virtual void Update();
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);
};

Unk_TypeRecord  g_16e29e8;   // type record "NdCutscene"
Unk_StateRecord g_16e2b80;   // "Active"
Unk_StateRecord g_16e2ba0;   // "Idle"
U8              g_16e2a80[0x100];   // heap memory of the light setup allocator [V 0x9575c2]

// NdCutsceneController members read here (nd-cutscene-controller.cpp, TU 749, not reconstructed).
// INFERRED file-local accessors; offsets [V].
static inline U32 Unk_CtrlSequenceCount(const Process* p)   // +0x3d0 [V 0x958250]
{
    return *(const U32*)((const U8*)p + 0x3d0);
}
static inline float Unk_CtrlStopTime(const Process* p)      // +0x3f4 [V 0x956b80]
{
    return *(const float*)((const U8*)p + 0x3f4);
}

// Record->process dereference without the validity checks, with the access hooks and fences
// (inlined at 0x9581e7 and 0x9593e7).  Same body as Unk_ProcessFromHandleNoCheck in
// unk/ai-coordinator.h, which this TU does not include.  [I helper]
static inline Process* Unk_CsLiveProcess(Unk_ProcessHandleRec* pRec)
{
    Process* p = pRec->m_pProcess;
    if (g_177157b | g_177157c)
        CheckProcessAccessConflict(p);
    if (g_177157d)
        RecordProcessAccess(p, "", 0, "");
    __builtin_ia32_lfence();
    p->field_46 = 1;
    __builtin_ia32_sfence();
    return p;
}

static_assert(offsetof(Unk_Cutscene, m_pLights) == 0x88, "Unk_Cutscene layout");
static_assert(offsetof(Unk_CutsceneClock, m_lastClipScale) == 0x8c, "Unk_CutsceneClock layout");
static_assert(sizeof(NdCutscene) == 0x160, "NdCutscene size");

static inline NdCutscene* Unk_Cs(Unk_ProcessStateObj* s)
{
    return (NdCutscene*)s->m_pOwner;
}

// @func 0x009566c0 sym=_ZL18NdCutscene_FactoryPvS_
static void* NdCutscene_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(NdCutscene));
    return new (b) NdCutscene();
}

// @func 0x00956770 sym=_ZN10NdCutsceneC2Ev
NdCutscene::NdCutscene()
    : m_c8(false), m_ctrlRec(NULL), m_ctrlId(0), m_e0(0), m_pCutscene(NULL), m_f0(NULL),
      m_pSpawner(NULL), m_100(0), m_104(0.0f), m_actors(NULL), m_actorDone(NULL), m_118(NULL),
      m_120(NULL), m_pClock(NULL), m_130(false), m_134(1.0f), m_138(0), m_13c(false),
      m_13d(false), m_140(NULL), m_148(NULL), m_particles(NULL), m_numParticles(0)
{
}

// @func 0x00956810
// Init: copies the spawn info, looks the cutscene up and allocates the per-cutscene arrays, the
// clock, the camera block, the TU 1126 array (0x100) and 0x100 particle references.
I32 NdCutscene::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    I32 err = Process::vf_60(pInfo);
    if (err > 0)
        return err;

    const NdCutsceneSpawnInfo* pSpawn = (const NdCutsceneSpawnInfo*)pInfo->field_28;
    if (pSpawn == NULL) {
        sub_0a7f2f0(this, "No NdCutsceneSpawnInfo user data pointer!");
        return 0xcf10002;
    }
    Process* pController = pSpawn->m_pController;
    if (pController == NULL) {
        sub_0a7f2f0(this, "No NdCutsceneController parent process!");
        return 0xcf10002;
    }
    m_c8 = pSpawn->m_0c;
    m_13d = pSpawn->m_0d;
    // Handle of the controller: both words are read before either is stored [V 0x95685d].
    Unk_ProcessHandleRec* pCtrlRec = pController->m_pHandle;
    U32 ctrlId = pController->field_8c;
    m_ctrlRec = pCtrlRec;
    m_ctrlId = ctrlId;
    m_e0 = pSpawn->m_10;
    m_f0 = pSpawn->m_20;
    m_pSpawner = pSpawn->m_pSpawner;

    Unk_Cutscene* pCutscene = sub_075cfb0(pSpawn->m_cutsceneId);
    m_pCutscene = pCutscene;
    if (pCutscene == NULL) {
        // The name argument is the empty string in this build [V 0x956a6c] (the id-to-string
        // lookup is compiled out).
        sub_0a7f2f0(this, "LookupCutscene failed for %s!", "");
        return 0xcf10005;
    }

    m_actors = new Unk_CsProcessRef[pCutscene->m_numActors];
    m_actorDone = new bool[pCutscene->m_numActors];
    m_118 = new U32[pCutscene->m_numTracks];
    m_120 = new Unk_CsAttachSlot[pCutscene->m_numAttach];
    m_140 = new Unk_CsCamera;
    m_pClock = new Unk_CutsceneClock;
    sub_0754f40(m_pClock, (const uint8_t*)pCutscene);

    Unk_Tu1126Array* pArr = (Unk_Tu1126Array*)operator new(sizeof(Unk_Tu1126Array));
    sub_0a0cbe0(pArr);
    m_148 = pArr;
    sub_0a0cbf0(pArr, 0x100);

    m_particles = new Unk_ParticleRef[0x100];

    U32 flags = m_flags;
    if (m_c8) {
        flags |= 0x40000;
        m_flags = flags;
    }
    m_flags = (flags & 0xfdfdffff) | 0x2000000;
    return 0;
}

// @func 0x00956a90
// OnKillProcess: stops the cutscene when it is still Active.
void NdCutscene::vf_158()
{
    if (sub_0956ac0())
        sub_0956ad0();
    Process::vf_158();
}

// @func 0x00956ac0
// Current state is SID 0xc82fa912 (the Active state [I]).
bool NdCutscene::sub_0956ac0() const
{
    return sub_0a7f180(this, 0xc82fa912);
}

// @func 0x00956ad0
// Stop [I]: removes the cutscene lights, hands the controller's time (+0x3f4) to sub_0957e50
// (0 when +0xc8 is set or the controller is gone) and notifies the replay manager.
void NdCutscene::sub_0956ad0()
{
    sub_0957e20();
    float t;
    if (m_c8) {
        t = 0.0f;
    } else {
        Process* pController = Unk_ProcessFromHandle(*(const Unk_ProcessHandle*)&m_ctrlRec);
        t = pController ? Unk_CtrlStopTime(pController) : 0.0f;
    }
    sub_0957e50(t);
    g_1773ad0.sub_0a84e70(0);
}

// @func 0x00956bb0
void NdCutscene::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    Process::vf_10(delta, lo, hi);
    char* q = (char*)m_actors;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_actors = (Unk_CsProcessRef*)(q + delta);
    q = (char*)m_actorDone;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_actorDone = (bool*)(q + delta);
    q = (char*)m_118;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_118 = (U32*)(q + delta);
    q = (char*)m_120;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_120 = (Unk_CsAttachSlot*)(q + delta);
    q = (char*)m_140;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_140 = (Unk_CsCamera*)(q + delta);
    q = (char*)m_pClock;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_pClock = (Unk_CutsceneClock*)(q + delta);
    if (m_148) {
        sub_0a0cc40(m_148, delta, lo, hi);
        q = (char*)m_148;
        if (q < (char*)hi && q >= (char*)lo && q)
            m_148 = (Unk_Tu1126Array*)(q + delta);
    }
    q = (char*)m_particles;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_particles = (Unk_ParticleRef*)(q + delta);
}

// @func 0x00956cf0
void NdCutscene::vf_70()
{
    vf_180();
}

// @func 0x00956d00
U32 sub_0956d00(const Process* p)
{
    return ((const NdCutscene*)p)->m_pCutscene->m_id;
}

// @func 0x00956d10
const char* sub_0956d10(const Process* p)
{
    return ((const NdCutscene*)p)->m_pCutscene->m_name;
}

// @func 0x00957120
void NdCutscene::sub_0957120()
{
    g_1524a70.field_00->vf_118();
}

static inline void Unk_AddAttachPoint(Unk_AttachSystem* pAttachSystem, const Unk_AttachPointSpec& spec)
{
    sub_0a05200(pAttachSystem, &spec);
}

// @func 0x00957140
// SetupAttachSystem [N assert function name]: fills the controller's attach system with the
// cutscene's attach points, then with m_numGenAttach points named sub_0be8750(0xf9918b05, i).
void NdCutscene::SetupAttachSystem()
{
    Process* pController = Unk_ProcessFromHandle(*(const Unk_ProcessHandle*)&m_ctrlRec);
    Unk_AttachSystem* pAttachSystem = (Unk_AttachSystem*)sub_07e05f0(pController);
    U32 numPointsRequired = m_pCutscene->m_numAttach + m_pCutscene->m_numGenAttach;
    RECON_ASSERTF(pAttachSystem->m_allocCount >= numPointsRequired,
                  "pAttachSystem->GetAllocCount() >= numPointsRequired", ND_CUTSCENE_FILE,
                  "SetupAttachSystem", 0x2e7,
                  "AttachSystem has too few points! Need %d, have %d!", numPointsRequired,
                  pAttachSystem->m_allocCount);
    sub_0a051d0(pAttachSystem);
    for (U32 i = 0; i < (U32)m_pCutscene->m_numAttach; i++) {
        const Unk_CsAttachEntry& e = m_pCutscene->m_attach[i];
        Unk_AddAttachPoint(pAttachSystem, Unk_AttachPointSpec(e.m_id, *e.m_pLoc));
    }
    for (U32 i = 0; i < (U32)m_pCutscene->m_numGenAttach; i++) {
        Unk_AddAttachPoint(pAttachSystem, Unk_AttachPointSpec(sub_0be8750(0xf9918b05, i, true)));
    }
}

// @func 0x009575a0
// Adds the cutscene lights (sub_0a60830 kind 1) under a heap allocator bound to g_16e2a80.
void NdCutscene::sub_09575a0()
{
    uint32_t out;
    AllocatorHeap heap;
    heap.sub_0c7ec20(g_16e2a80, 0x100);
    PushAllocator((Unk_Allocator*)&heap, "", 0, "");
    if (m_pCutscene->m_pLights) {
        out = 0;
        sub_0a60830(g_179fe00 + 0x650, NULL, m_pCutscene->m_pLights, 1, NULL, &out);
    }
    PopAllocator();
}

// @func 0x00957df0
void NdCutscene::sub_0957df0()
{
    m_100 = 0;
    m_104 = -1.0f;
    m_pClock->Seek((float)m_pClock->m_numFrames + -0.1f);
}

// @func 0x00957e20
// Removes the cutscene lights.
void NdCutscene::sub_0957e20()
{
    if (m_pCutscene->m_pLights)
        sub_0a60c20(g_179fe00 + 0x650, m_pCutscene->m_pLights);
}

// @func 0x00957f90
// Sends 0xd9cb0c6d (0, t) to an actor (no sender) and clears bit 2 of its draw control's +0x28.
void NdCutscene::sub_0957f90(Process* pActor, float t)
{
    Unk_ProcessHandleRec* targetRec = NULL;
    U32 targetPid = 0;
    if (pActor) {
        targetRec = pActor->m_pHandle;
        targetPid = pActor->field_8c;
    }
    Unk_BoxedValue p0, p1, p2, p3, r;
    p0.m_type = 2;
    *(I32*)&p0.m_value = 0;
    p1.m_type = 6;
    *(float*)&p1.m_value = t;
    p2.m_type = 0;
    p2.m_value = 0;
    p3.m_type = 0;
    p3.m_value = 0;
    sub_0a71ca0(&r, NULL, 0, 0xd9cb0c6d, targetRec, targetPid, &p0, &p1, &p2, &p3);
    ((U8*)sub_07e0050(pActor))[0x28] &= ~4;
}

// @func 0x00958040
// On a clip change the actor gets its clip animation (sub_09572f0); otherwise event 0x8c87ce3f
// with the clip fraction.
void NdCutscene::sub_0958040(Process* pActor, const Unk_CsActorEntry* pEntry)
{
    if (m_pClock->m_clipChanged) {
        Process* pController = Unk_ProcessFromHandle(*(const Unk_ProcessHandle*)&m_ctrlRec);
        const Unk_CsActorAnimInfo* pInfo = sub_0756f10(pController, pEntry->m_id);
        sub_09572f0(pActor, pEntry->m_clipAnims[m_pClock->m_clip], pInfo, false, m_pClock->m_clipFrac);
        return;
    }
    // Q14: declaration and store order below follow the original's register and store order.
    U32 targetPid = 0;
    Unk_ProcessHandleRec* targetRec = NULL;
    if (pActor) {
        targetRec = pActor->m_pHandle;
        targetPid = pActor->field_8c;
    }
    Unk_BoxedValue p0, p1, p2, p3, r;
    float frac = m_pClock->m_clipFrac;
    p0.m_type = 6;
    p1.m_type = 2;
    p2.m_type = 0;
    p3.m_type = 0;
    *(float*)&p0.m_value = frac;
    *(I32*)&p1.m_value = 0;
    p2.m_value = 0;
    p3.m_value = 0;
    sub_0a71ca0(&r, NULL, 0, 0x8c87ce3f, targetRec, targetPid, &p0, &p1, &p2, &p3);
}

// @func 0x009581d0
// Per frame: updates every live actor not yet released (sub_0958040).  In the last cutscene of
// the controller's sequence (+0xe0 >= controller +0x3d0 - 1) an actor whose start offset has
// been reached at the end frame (m_20) is released once (m_actorDone, sub_0957f90).  The other
// loop still calls sub_0756f10 and ignores the result [V 0x9582c2].
void NdCutscene::sub_09581d0()
{
    Process* pController = Unk_CsLiveProcess(m_ctrlRec);
    if (m_pCutscene->m_numActors == 0)
        return;
    if (m_e0 < Unk_CtrlSequenceCount(pController) - 1) {
        for (U32 i = 0; i < (U32)m_pCutscene->m_numActors; i++) {
            const Unk_CsActorEntry* pEntry = &m_pCutscene->m_actors[i];
            Process* pActor = sub_0756e40(pController, pEntry->m_id);
            if (pActor == NULL || m_actorDone[i])
                continue;
            sub_0958040(pActor, pEntry);
            if (!m_c8)
                sub_0756f10(pController, pEntry->m_id);
        }
        return;
    }
    float rate = m_pClock->m_frameRate;
    float frame = rate * m_pClock->m_delta + m_pClock->m_frame;
    for (U32 i = 0; i < (U32)m_pCutscene->m_numActors; i++) {
        const Unk_CsActorEntry* pEntry = &m_pCutscene->m_actors[i];
        Process* pActor = sub_0756e40(pController, pEntry->m_id);
        if (pActor == NULL || m_actorDone[i])
            continue;
        sub_0958040(pActor, pEntry);
        if (m_c8)
            continue;
        const Unk_CsActorAnimInfo* pInfo = sub_0756f10(pController, pEntry->m_id);
        float t = pInfo ? pInfo->m_18 : 0.0f;
        if (t * rate + frame >= (float)m_pCutscene->m_20) {
            m_actorDone[i] = true;
            sub_0957f90(pActor, t);
        }
    }
}

// @func 0x00958d30
// Attach system of the controller (sub_07e05f0).
void* NdCutscene::sub_0958d30()
{
    return sub_07e05f0(Unk_ProcessFromHandle(*(const Unk_ProcessHandle*)&m_ctrlRec));
}

// @func 0x009592e0
Unk_CsAttachSlot* NdCutscene::sub_09592e0(U32 id)
{
    for (U32 i = 0; i < (U32)m_pCutscene->m_numAttach; i++) {
        if (m_pCutscene->m_attach[i].m_id == id)
            return &m_120[i];
    }
    return NULL;
}

// @func 0x00959330
U32* NdCutscene::sub_0959330(U32 key)
{
    for (U32 i = 0; i < (U32)m_pCutscene->m_numTracks; i++) {
        if (m_pCutscene->m_tracks[i].m_00 == key)
            return &m_118[i];
    }
    return NULL;
}

// @func 0x00959380
U32* NdCutscene::sub_0959380(U32 key)
{
    for (U32 i = 0; i < (U32)m_pCutscene->m_numTracks; i++) {
        if (m_pCutscene->m_tracks[i].m_04 == key)
            return &m_118[i];
    }
    return NULL;
}

// @func 0x00959630
// Kills the spawned particles.
void NdCutscene::sub_0959630()
{
    for (U32 i = 0; i < m_numParticles; i++)
        sub_08ce0a0(g_16970f0, &m_particles[i], false);
    m_numParticles = 0;
    sub_08cd610(g_16970f0, false);
}

// @func 0x009596a0
// Empty.  UNRESOLVED: arguments (no callers found).
void NdCutscene::sub_09596a0()
{
}

// @func 0x009596b0
// Restart [I]: kills the particles and re-initialises the clock.
void NdCutscene::sub_09596b0()
{
    sub_0959630();
    sub_0754f40(m_pClock, (const uint8_t*)m_pCutscene);
}

// @func 0x00959730
// Pauses / resumes the sound (sub_0718fb0 mode 3 / 2) when the state changes.
// Only the low byte of the argument is used, stored as it is [V 0x959744, 0x95976f]; OnEvent
// toggles with `^ 1` [V 0x959907].
void NdCutscene::sub_0959730(I32 paused)
{
    const U8 state = (U8)paused;
    if (m_130 == state)
        return;
    sub_0718fb0(&g_1622210, m_100, !state | 2, 0, 0);
    m_130 = state;
}

// @func 0x00959780
Unk_ProcessStateObj* NdCutscene::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x009597b0
void NdCutscene::vf_58()
{
    sub_0a802a0(this, &g_16e2b80);
}

// @func 0x009597c0
Unk_ProcessStateObj* NdCutscene::Idle::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Idle* s = new Idle;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x009597f0
void NdCutscene::vf_180()
{
    sub_0a802a0(this, &g_16e2ba0);
}

// @func 0x00959810 sym=_ZN10NdCutsceneD0Ev

// @func 0x00959800 sym=_ZN10NdCutsceneD2Ev
NdCutscene::~NdCutscene()
{
}

// @func 0x00959840 sym=_ZN10NdCutscene6ActiveD0Ev

// @func 0x00959830 sym=_ZN10NdCutscene6ActiveD2Ev
NdCutscene::Active::~Active()
{
}

// @func 0x00959860
// Event handler of the Active state.
void NdCutscene::Active::OnEvent(Unk_Event* pEvent)
{
    NdCutscene* pCs = Unk_Cs(this);
    switch (pEvent->m_message) {
    case 0xc799f880:   // stop
        pCs->sub_0956ad0();
        pCs->vf_180();
        return;
    case 0xa2414c64:   // toggle sound pause
        pCs->sub_0959730(pCs->m_130 ^ 1);
        break;
    case 0xc60a4049:   // toggle looping (g_1520560 +2: 'LOOPING' in the debug print)
        g_1520560[2] ^= 1;
        break;
    case 0x73534589: {   // speed = param 0 (default 1.0)
        const Unk_BoxedValue* p = pEvent->m_numParams > 0 ? &pEvent->m_params[0] : &g_17697c0;
        pCs->m_134 = sub_0bed080(Unk_AsBoxed(p), 1.0f);
        break;
    }
    case 0xc4d202: {     // +0x138 = param 0 (default 0), sound paused
        const Unk_BoxedValue* p = pEvent->m_numParams > 0 ? &pEvent->m_params[0] : &g_17697c0;
        pCs->m_138 = sub_0becf70(Unk_AsBoxed(p), 0);
        pCs->sub_0959730(true);
        break;
    }
    case 0x685eb459:   // restart
        pCs->sub_09596b0();
        break;
    }
}

// @func 0x00959a30
void NdCutscene::Active::Enter()
{
}

// @func 0x00959a40
void NdCutscene::Active::Exit()
{
}

// @func 0x00959a50
// Advances the cutscene; at the end stops it, goes Idle and sends 0xcaa880ee (+0xe0, clock
// overflow, speed) to the controller.
void NdCutscene::Active::Update()
{
    NdCutscene* pCs = Unk_Cs(this);
    if (pCs->sub_09577a0())
        return;
    pCs->sub_0956ad0();
    float overflow = pCs->m_pClock->m_overflow;
    pCs->vf_180();
    // Q14: declaration and store order below follow the original's register and store order.
    U32 senderPid = 0;
    Unk_ProcessHandleRec* senderRec = NULL;
    if (pCs) {
        senderRec = pCs->m_pHandle;
        senderPid = pCs->field_8c;
    }
    Unk_ProcessHandleRec* targetRec = NULL;
    U32 targetPid = 0;
    if (Process* pController = Unk_ProcessFromHandle(*(const Unk_ProcessHandle*)&pCs->m_ctrlRec)) {
        targetRec = pController->m_pHandle;
        targetPid = pController->field_8c;
    }
    Unk_BoxedValue p0, p1, p2, p3, r;
    U32 e0 = pCs->m_e0;
    p0.m_type = 3;
    p1.m_type = 6;
    *(float*)&p1.m_value = overflow;
    *(U32*)&p0.m_value = e0;
    float f134 = pCs->m_134;
    p2.m_type = 6;
    p3.m_type = 0;
    p3.m_value = 0;
    *(float*)&p2.m_value = f134;
    sub_0a71ca0(&r, senderRec, senderPid, 0xcaa880ee, targetRec, targetPid, &p0, &p1, &p2, &p3);
}

// @func 0x00959bf0 sym=_ZN10NdCutscene4IdleD0Ev

// @func 0x00959be0 sym=_ZN10NdCutscene4IdleD2Ev
NdCutscene::Idle::~Idle()
{
}

// @func 0x00959c10
void NdCutscene::Idle::Enter()
{
}

// @func 0x00959c20
void NdCutscene::Idle::Exit()
{
}

// @func 0x00959c30
void NdCutscene::Idle::Update()
{
}

// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
// @func 0x00959c40 sym=_GLOBAL__sub_I_nd_cutscene.cpp
struct Unk_Init975
{
    Unk_Init975()
    {
        sub_0beb8e0(&g_16e29e8, (void*)"NdCutscene", StringToStringId("NdCutscene", true),
                    NdCutscene_Factory, 0x10000, StringToStringId("Process", true));
        __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_16e29e8, g_1520448);
        sub_001b9a0(&g_16e2b80, "NdCutscene", "Active", NdCutscene::Active::StateFactory,
                    StringToStringId("Active", true), 5);
        sub_001b9a0(&g_16e2ba0, "NdCutscene", "Idle", NdCutscene::Idle::StateFactory,
                    StringToStringId("Idle", true), 6);
    }
};
Unk_Init975 s_init975;
}  // namespace

#include "unk/gl-975.h"
template<typename T> static T& at(const void* p, int offset)
{
    return *(T*)((U8*)p + offset);
}
static NdCutsceneController* controller(NdCutscene* c)
{
    return (NdCutsceneController*)Unk_ProcessFromHandle(c->m_ctrlRec, c->m_ctrlId);
}

// @func 0x00956d20
BoundFrame sub_0956d20(NdCutscene* c)
{
    if (c->m_pSpawner) return sub_0796fb0(c->m_pSpawner);
    BoundFrame frame;
    sub_0a7b8e0(&frame);
    return frame;
}
static void notifyActor(Process* sender, Process* actor, U32 msg, Unk_BoxedValue p0 = {}, Unk_BoxedValue p1 = {})
{
    Unk_BoxedValue ret, p2 = {}, p3 = {};
    sub_0a71ca0(&ret, sender ? sender->m_pHandle : nullptr, sender ? sender->field_8c : 0,
                msg, actor ? actor->m_pHandle : nullptr, actor ? actor->field_8c : 0, &p0, &p1, &p2, &p3);
}

// @func 0x009572f0
void NdCutscene::sub_09572f0(Process* actor, U32 id, const Unk_CsActorAnimInfo* info, bool first, float frame)
{
    Unk_SsAnimateParams params;
    params.m_animId = id;
    params.m_layer = 0;
    params.m_speed = 0;
    params.m_fadeIn = info && first ? info->m_0c : 0;
    params.m_fadeOut = 0;
    params.m_startPhase = frame;
    params.field_50 = 4;
    params.m_flags = (params.m_flags & 0xfbfff5) | 0x40008;
    OverrideApOrigin(&params, sub_0956d20(this));
    params.field_34 = info ? info->m_34 : 1;
    Unk_BoxedValue request = {0, 0, 9}, time = {0, 0, 6};
    sub_0becb40((void**)&request.m_value, &params);
    notifyActor(this, actor, 0x09a3f435, request);
    at<float>(&time, 0) = frame;
    notifyActor(nullptr, actor, 0x8c87ce3f, time, {0, 0, 2});
}
static Locator interpolate(const Locator& a, const Locator& b, float t)
{
    Unk_Vec4 fraction(_mm_set1_ps(t));
    Locator out;
    out.m_pos = a.m_pos.m + fraction.m * (b.m_pos.m - a.m_pos.m);
    out.m_rot = sub_0cd19b0(a.m_rot, b.m_rot, fraction);
    return out;
}
static Locator toWorld(const Locator& base, const Locator& loc)
{
    return Locator(UnkQ_Rotate(base.m_rot.m, loc.m_pos.m) + base.m_pos.m, UnkQ_Mul(base.m_rot.m, loc.m_rot.m));
}

// @func 0x00958470
void sub_0958470(NdCutscene* c)
{
    if (!c->m_pCutscene->m_numCameras) return;
    auto* frames = *at<Unk_CsCamera**>(c->m_pCutscene, 0x68);
    auto* clock = c->m_pClock;
    auto* a = &frames[clock->m_frameIndex];
    auto* b = &frames[clock->m_nextFrameIndex];
    float t = clock->m_frameFrac;
    auto* out = c->m_140;
    auto& loc = at<Locator>(out, 0);
    loc = interpolate(at<Locator>(a, 0), at<Locator>(b, 0), t);
    for (int i = 0x20; i <= 0x48; i += 4) {
        if (i == 0x24 || i == 0x3c)
            at<float>(out, i) = at<float>(t < 0.5f ? a : b, i);
        else
            at<float>(out, i) = (1 - t)*at<float>(a, i) + t*at<float>(b, i);
    }
    loc = toWorld(sub_0956d20(c).GetLocatorWs(), loc);
}
static Unk_CameraBlend cameraBlend(float seconds)
{
    Unk_CameraBlend blend;
    blend.m_time.m_value = (I32)(seconds * 300);
    blend.m_curve = 2;
    return blend;
}

// @func 0x00957650
void sub_0957650(NdCutscene* c, float seconds)
{
    if (!c->m_pCutscene->m_numCameras) {
        sub_0a7f2f0(c, "Cutscene has no cameras!");
        return;
    }
    sub_0958470(c);
    if (auto* manager = GetPtr(0)) {
        auto blend = cameraBlend(seconds);
        CsCameraStart info;
        info.owner = {c->m_pHandle, c->field_8c};
        if (c->m_13d) sub_074dab0(manager);
        sub_074e7d0(manager, &g_16e4540, c->m_pCutscene->m_id, &blend, &info);
    }
}

// @func 0x00957e50
void NdCutscene::sub_0957e50(float seconds)
{
    auto* manager = GetPtr(0);
    if (!manager) return;
    U32 id = m_pCutscene->m_id;
    auto blend = cameraBlend(seconds);
    sub_074ebf0(manager, id);
    sub_074ec40(manager, id, blend);
    auto* control = sub_074e010(manager, &g_16e4540);
    if (!control) return;
    auto& h = at<Unk_ProcessHandle>(control, 0x1d0);
    if (Unk_ProcessFromHandle(h.m_pRec, h.m_id) == this) {
        control->vf_1c8(blend.m_time, 2);
    }
}

// @func 0x00956d60
void NdCutscene::sub_0956d60(float start, float speed)
{
    auto* parent = controller(this);
    memset(m_actorDone, 0, m_pCutscene->m_numActors);
    sub_0754f40(m_pClock, (U8*)m_pCutscene);
    m_134 = speed;
    m_13c = speed < 0;
    m_pClock->Seek(start >= 0 ? start : m_pClock->m_numFrames + start);
    if (m_13d || at<U32>(&g_1773ad0, 0x100)) {
        auto* game = g_1524a70.field_00;
        ((void(*)(Unk_GameIface*))(*(void***)game)[0x118/8])(game);
        if (g_1520560[5]) sub_08e42f0(4);
        if (at<U32>(&g_1773ad0, 0x100)) {
            g_1773ad0.sub_0a84e70(1);
            g_1773ad0.SwapInMainPath();
        }
    }
    SetupAttachSystem();
    m_numParticles = 0;
    for (I32 i = 0; i < m_pCutscene->m_numActors; ++i) {
        auto& e = m_pCutscene->m_actors[i];
        Process* actor = sub_0756e40(parent, e.m_id);
        m_actors[i].m_pRec = actor ? actor->m_pHandle : nullptr;
        m_actors[i].m_id = actor ? actor->field_8c : 0;
        if (!actor) continue;
        auto* dc = (IDrawControl*)sub_07e0050(actor);
        sub_0ad0d10(dc);
        sub_0ad0d90(dc, e.m_18);
        at<U8>(dc, 0x28) |= 4;
        auto* anim = sub_0756f10(parent, e.m_id);
        sub_09572f0(actor, e.m_clipAnims[m_pClock->m_clip], anim, true, m_pClock->m_clipFrac);
        notifyActor(nullptr, actor, 0x271af020);
    }
    sub_09575a0();
    if (m_c8 || parent->m_3f8 < 0 || parent->m_3f8 > m_pCutscene->m_30)
        sub_0957650(this, m_c8 ? 0 : parent->m_3f0);
    vf_58();
    if (!m_13d) sub_09577a0();
}


// @func 0x00958f80
void sub_0958f80(NdCutscene* c)
{
    auto* clock = c->m_pClock;
    U32 a = clock->m_frameIndex, b = clock->m_nextFrameIndex;
    float t = clock->m_frameFrac;
    for (I32 i = 0; i < c->m_pCutscene->m_numTracks; ++i) {
        float* keys = at<float*>(&c->m_pCutscene->m_tracks[i], 8);
        ((float*)c->m_118)[i] = (1 - t)*keys[a] + t*keys[b];
    }
    auto base = sub_0956d20(c).GetLocatorWs();
    for (I32 i = 0; i < c->m_pCutscene->m_numAttach; ++i) {
        auto* keys = c->m_pCutscene->m_attach[i].m_pLoc;
        at<Locator>(&c->m_120[i], 0) = toWorld(base, interpolate(keys[a], keys[b], t));
    }
    auto* sys = (Unk_AttachSystem*)sub_07e05f0(controller(c));
    for (I32 i = 0; i < c->m_pCutscene->m_numAttach; ++i)
        sub_0a05bc0(sys, c->m_pCutscene->m_attach[i].m_id, at<Locator>(&c->m_120[i], 0));
}

static U8* lightRecord(Unk_Cutscene* scene, const CsLightTrack& track)
{
    switch (track.kind) {
    case 0: return at<U8*>(scene->m_pLights, 0x30) + track.index * 60;
    case 1: return at<U8*>(scene->m_pLights, 0x48) + track.index * 60;
    case 2: return at<U8*>(scene->m_pLights, 0x40) + track.index * 72;
    default: return nullptr;
    }
}

// @func 0x00958dc0
void sub_0958dc0(NdCutscene* c, const char* update)
{
    auto* scene = c->m_pCutscene;
    auto* tracks = at<CsLightTrack*>(scene, 0x90);
    for (I32 i = 0; i < scene->m_numGenAttach; ++i) {
        auto& track = tracks[i];
        if (!strstr(track.name, update)) continue;
        if (U8* light = lightRecord(scene, track)) {
            if (track.kind == 2) memcpy(light + 60, update + 0xac, 12);
            light[0x31] |= 2;
            if (at<float>(update, 0xa8) != 0) at<float>(light, 0x34) = at<float>(update, 0xa8);
        }
        for (I32 j = 0; j < scene->m_20; ++j) {
            float* sample = track.samples[j];
            for (int k = 0; k < 3; ++k) {
                sample[k+6] = at<float>(update, 0x80+4*k) * at<float>(update, 0x8c);
                sample[k] = at<float>(update, 0x90+4*k);
                sample[k+3] = at<float>(update, 0x9c+4*k);
            }
        }
        return;
    }
}

// @func 0x00958770
void sub_0958770(NdCutscene* c)
{
    auto* clock = c->m_pClock;
    U32 a = clock->m_frameIndex, b = clock->m_nextFrameIndex;
    float t = clock->m_frameFrac;
    Locator base = sub_0956d20(c).GetLocatorWs();
    auto* sys = (Unk_AttachSystem*)sub_07e05f0(controller(c));
    U32 shadow = 0;
    for (I32 i = 0; i < c->m_pCutscene->m_numGenAttach; ++i) {
        auto& track = at<CsLightTrack*>(c->m_pCutscene, 0x90)[i];
        U8* light = lightRecord(c->m_pCutscene, track);
        if (!light) continue;
        float values[9];
        for (int k = 0; k < 9; ++k) {
            float x = track.samples[a][k];
            values[k] = x + t * (track.samples[b][k] - x);
        }
        Locator local;
        local.m_pos = _mm_setr_ps(values[0], values[1], values[2], values[1]);
        Unk_Vec4 direction(_mm_setr_ps(values[3], values[4], values[5], values[4]));
        Unk_Vec4 up(values[4] > 0.9f ? _mm_setr_ps(0,0,1,0) : _mm_setr_ps(0,1,0,0));
        local.m_rot = sub_0c6e230(direction, up, true);
        Locator world = toWorld(base, local);
        float length = sqrtf(values[6]*values[6] + values[7]*values[7] + values[8]*values[8]);
        auto& flags = at<U32>(light, 0x30);
        flags |= 0x200;
        if (flags & 8) flags = (flags & ~0x400u) | (shadow++ << 11);
        const float epsilon = 1.1920929e-7f;
        bool dark = length <= epsilon || at<float>(light, 0x34) <= epsilon;
        at<float>(light, 0x38) = dark ? 0 : length;
        auto forward = UnkQ_Rotate(world.m_rot.m, _mm_setr_ps(0,0,1,0));
        for (int k = 0; k < 3; ++k) {
            at<float>(light, 4*k) = dark ? 0 : (1 / length) * values[k+6];
            at<float>(light, 12+4*k) = world.m_pos.m[k];
            at<float>(light, 24+4*k) = forward[k];
        }
        sub_0a05bc0(sys, sub_0be8750(0xf9918b05, i, true), local);
    }
}

// @func 0x009593d0
void sub_09593d0(NdCutscene* c)
{
    Process* owner = Unk_CsLiveProcess(c->m_ctrlRec);
    void* effects = at<void*>(owner, 0x160);
    if (effects && c->m_pCutscene->m_80) {
        auto* clock = c->m_pClock;
        c->m_148->m_count = 0;
        sub_0a0cac0(c->m_pCutscene->m_80, true, true, false, true, c->m_148,
                    clock->m_prevFrame, clock->m_frame, (float)clock->m_numFrames);
        U32 count = c->m_148->m_count;
        using Prepare = void(*)(void*, Unk_EffInfo*, void*, Process*, U64, U64, U64, U64, U64, U64, U64, U64);
        using Play = Unk_ProcessHandle(*)(void*, Unk_EffInfo*);
        using Particle = Unk_ParticleRef(*)(void*);
        for (U32 i = 0; i < count; ++i) {
            void* key = sub_0a0ccd0(c->m_148, i);
            Unk_EffInfo info;
            ((Prepare)(*(void***)effects)[7])(effects, &info, key, owner, 0, 0, 0, 0, 0, 0, 1, 0);
            auto h = ((Play)(*(void***)effects)[8])(effects, &info);
            if (!h.m_pRec || !h.m_id || !h.m_pRec->m_pProcess || h.m_pRec->m_pProcess->field_8c != h.m_id)
                continue;
            auto particle = ((Particle)(*(void***)effects)[12])(effects);
            if (c->m_numParticles < 256) c->m_particles[c->m_numParticles++] = particle;
        }
    }
    for (U32 i = 0; i < c->m_numParticles;) {
        auto& ref = c->m_particles[i];
        if (ref.m_p && ref.m_gen && *(U32**)ref.m_p && **(U32**)ref.m_p == ref.m_gen)
            ++i;
        else
            ref = c->m_particles[--c->m_numParticles];
    }
}
static void restartAudio(NdCutscene* scene, NdCutsceneController* parent, float frame, float rate)
{
    scene->m_100 = parent->sub_0756570(scene->m_104 + frame/rate);
    sub_0718fb0(&g_1622210, scene->m_100, 3, 0, 0);
}

// @func 0x009577a0
bool NdCutscene::sub_09577a0()
{
    bool paused = at<U8>(g_1524a70.field_20, 0x17) || g_163ab88.sub_075c010();
    auto* parent = controller(this);
    paused |= m_130;
    bool hold = !m_13d && paused;
    float step = g_1520560[5] ? 0.5f : 1;
    bool playing = true, forward = true;
    if (m_13d) {
        bool retired = g_163a6e0.sub_075a920();
        bool busy = g_163a6e0.sub_075a950();
        hold = !retired;
        if (retired) {
            paused = false;
            playing = m_pClock->SetFrame(m_pClock->m_frame + step, false);
        }
        if ((retired || !busy) && playing) {
            float frame = m_pClock->m_frame;
            float offset = frame + at<float>(m_pClock, 12);
            I32 first = at<I32>(g_1520560, 40), last = at<I32>(g_1520560, 44);
            if ((first >= 0 && !(offset >= first)) || (last >= 0 && !(offset <= last)))
                g_163a6e0.sub_075a900();
            else
                g_163a6e0.sub_075a3a0(frame, offset);
        }
    } else if (!paused || m_138) {
        float next, rate = m_pClock->m_frameRate;
        if (m_138) {
            next = floorf(m_pClock->m_frame + (I32)m_138);
            m_138 = 0;
            paused = false;
        } else {
            float speed = m_134;
            g_15204f8 = speed > 0 ? speed : 1;
            float soundTime = sub_07229d0(&g_1622210, m_100);
            if (soundTime >= 0 && soundTime >= m_104 && speed > 0 && !m_13c)
                next = (soundTime - m_104)*rate;
            else
                next = m_pClock->m_frame + GetProcessDeltaTime()*m_134*rate*step;
            if (speed > 0 && m_13c) {
                restartAudio(this, parent, next, rate);
                m_13c = false;
            } else if (!(speed > 0) && !m_13c) {
                sub_0718fb0(&g_1622210, m_100, 2, 0, 0);
                m_13c = true;
            }
        }
        playing = m_pClock->SetFrame(next, g_1520560[2]);
        forward = m_pClock->m_delta >= 0;
        if (m_pClock->m_wrapped) restartAudio(this, parent, m_pClock->m_frame, rate);
    }
    sub_07552d0(m_pClock, hold);
    sub_0c84610(2);
    sub_0c84640("Cutscene %s: frame: %.2f of %.2f @ %5.2f %s %s %s\n", m_pCutscene->m_name,
                m_pClock->m_frame, (float)m_pClock->m_numFrames - 1, m_134,
                paused ? "PAUSED" : "", g_1520560[2] ? "LOOPING" : "", m_13d ? "CAPTURING" : "");
    char line[128];
    I32 ticks = m_pClock->m_30;
    sub_0a74ea0(line, sizeof(line), &ticks);
    sub_0c84610(2);
    sub_0c84640("    Cutscene Clock: %s\n", line);
    if (paused) {
        sub_0958770(this);
    } else if (at<float>(m_pClock, 0x38) != 0) {
        if (!forward) {
            for (U32 i = 0; i < m_numParticles; ++i)
                sub_08ce0a0(g_16970f0, &m_particles[i], false);
            m_numParticles = 0;
            sub_08cd610(g_16970f0, false);
        }
        sub_0958470(this);
        sub_0958770(this);
        sub_09593d0(this);
        sub_09581d0();
    }
    return playing;
}
