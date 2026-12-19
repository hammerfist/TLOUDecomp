// shared/src/gamelib/cutscene/nd-cutscene-controller.cpp (TU 749, 0x755670..0x759231, 56 functions;
// all reconstructed here).  Path from the assert file string (CacheCutsceneFrameCounts, inlined in
// Active::Enter 0x758ee0).
//
// NdCutsceneController: an NdGameObject that plays the DC cutscene sequence named by spawn key
// 0x5b39bb10 (sub_0755370).  Init allocates per entry a process handle, an entry pointer and a
// frame count, plus 64 actor records of 0x120 bytes.  State "Idle" waits for the loader's event
// 0xc02fc362 (entry index, flag) or event 0xa2414c64 and goes "Active"; "Active" checks that every
// entry's cutscene data is logged in, caches the frame counts, spawns one cutscene process per
// entry (sub_0756060) and plays them in turn (BeginPlayingActiveCutscene, sub_0757b20).  m_mode
// 3 fades a value (sub_0bc8260 key 0x309, 1.5 s) out over the clock's 1/300 s ticks.
//
// Names with image evidence: NdCutsceneController, Idle, Active, parent NdGameObject (static
// initialiser 0x759150); CacheCutsceneFrameCounts, BeginPlayingActiveCutscene (assert function
// names / DB).  Everything else is sub_/vf_/m_XX/INFERRED.  Class declaration: unk/cutscene.h.
//
// Controller playback completed by pending8. Initial reconstruction by o55-glib-6.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"     // StringToStringId, BoxedValue getters
#include "unk/ndlib-io.h"       // sub_0bc8260
#include "unk/startup.h"        // sub_0c84a70, g_1524a70
#include "unk/render.h"         // MsgSetThreadChannel
#include "unk/sfx-process.h"    // g_1622210, sound start / stop, NdMusicManager
#include "unk/anim-layer.h"     // Unk_AttachSystem, sub_0a04e10, sub_0a04e30
#include "unk/gamelib-script.h" // sub_07e05f0
#include "unk/state-script.h"   // Unk_SsAnimateParams
#include "unk/game-object.h"
#include "unk/cutscene.h"

void* operator new(size_t size);
void* operator new[](size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

#define ND_CUTSCENE_CONTROLLER_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/cutscene/nd-cutscene-controller.cpp"

Unk_TypeRecord  g_163a3f8;   // "NdCutsceneController"
Unk_StateRecord g_163a488;   // NdCutsceneController "Idle", priority 6
Unk_StateRecord g_163a4a8;   // NdCutsceneController "Active", priority 6

// Process handle as the controller's arrays construct it: the record pointer and the id are
// cleared, the pad word is not [V 0x755900, 0x755964].  INFERRED helper type.
struct Unk_CsHandle : Unk_ProcessHandle
{
    Unk_CsHandle() { m_pRec = NULL; m_id = 0; }
};

// Actor record (64 per controller, at +0x418).  File-local: other TUs reach it only through
// sub_0756e40 / sub_0756f10 (record +0x20 is the Unk_CsActorAnimInfo view of unk/cutscene.h).
struct Unk_CsActorRecord
{
    Unk_CsHandle        m_handle;    // +0x00 [V] actor process
    U32                 m_id;        // +0x10 [V] actor id (compared by sub_0756e40 / sub_0756f10)
    U8                  pad_14[0xc];
    Unk_SsAnimateParams m_params;    // +0x20 [V] constructed by 0x75d010
    U8                  pad_110[0x10];
};
static_assert(sizeof(Unk_CsActorRecord) == 0x120, "Unk_CsActorRecord size");
static_assert(offsetof(NdCutsceneController, m_fadeIn) == 0x428, "NdCutsceneController layout");
static_assert(sizeof(NdCutsceneController) == 0x440, "NdCutsceneController size");

// Typed call of spawn-info getter +0x20 (U32 with a default), declared without parameters in
// unk/process.h.
static inline U32 Unk_InfoGetU32(Unk_ProcessSpawnInfo* p, StringId32 key, const U32* pDef)
{
    typedef U32 (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const U32*);
    return ((Fn)(*(void***)p)[4])(p, key, pDef);
}

// Record->process dereference without the validity checks, with the access hooks and fences
// (inlined at 0x755e75 and 0x755f75).  Same body as nd-cutscene.cpp's Unk_CsLiveProcess.  [I helper]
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

// Playback clock of a cutscene process (NdCutscene +0x128, file-local class of nd-cutscene.cpp). [V]
static inline const Unk_CutsceneClock* Unk_CsClock(const Process* p)
{
    return *(Unk_CutsceneClock* const*)((const U8*)p + 0x128);
}

// The music manager at g_1524a70 +0x90 [V 0x75912c] (same accessor as movie-player.cpp).
static inline NdMusicManager* Unk_CsMusicMgr()
{
    return *(NdMusicManager**)((char*)&g_1524a70 + 0x90);
}

// Current cutscene process: the handle of entry m_current when that index is valid.  INFERRED
// inline helper (the original inlines 0x755d30's body at its uses in this TU).
static inline Process* Unk_CsCurrent(NdCutsceneController* o)
{
    const I32 i = o->m_current;
    if (i < 0 || (U32)i >= o->m_count)
        return NULL;
    return Unk_ProcessFromHandle(o->m_handles[i]);
}

static inline const Unk_BoxedValue* Unk_CsEventParam(const Unk_Event* pEvent, I32 i)
{
    return pEvent->m_numParams > i ? &pEvent->m_params[i] : &g_17697c0;
}

// @func 0x00755670 sym=_ZL28NdCutsceneController_FactoryPvS_
// Name: DB 'NdCutsceneController::$TypeFactory' [string-evidence: type record].
static void* NdCutsceneController_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(NdCutsceneController));
    return new (b) NdCutsceneController();
}

// @func 0x00755730
Process* sub_0755730(Process* p)
{
    Process* r = NULL;
    if (p && Unk_TypeRecordIsA(p->field_38, &g_163a3f8))
        r = p;
    return r;
}

// @func 0x00755770
const Process* sub_0755770(const Process* p)
{
    const Process* r = NULL;
    if (p && Unk_TypeRecordIsA(p->field_38, &g_163a3f8))
        r = p;
    return r;
}

// @func 0x007557b0
NdCutsceneController::NdCutsceneController()
{
    m_mode = 0;
    m_sequenceId = 0;
    m_pSequence = NULL;
    m_index = -1;
    m_current = -1;
    m_count = 0;
    m_handles = NULL;
    m_entries = NULL;
    m_hSound = 0;
    m_3ec = 0.0f;
    m_3f0 = 0.0f;
    m_3f4 = 0.0f;
    m_3f8 = -1.0f;
    m_frameCounts = NULL;
    m_totalFrames = -1;
    m_40c = false;
    m_40d = false;
    m_40e = false;
    m_numActors = 0;
    m_actors = NULL;
    m_fadeStart = 0;
    m_fadeFrames = 0;
    m_fadeIn = false;
}

// @func 0x00755860
// Init: the sequence (spawn key 0x5b39bb10) and its DC entry, the per-entry arrays, 64 actor
// records, an attach system when vf_638 asks for one; reparented under g_1769bb0.field_b0
// ("MainDriverTree"); flags: clear 0x2020000, set 0x2000000.
I32 NdCutsceneController::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    I32 rc = NdGameObject::vf_60(pInfo);
    if (rc > 0)
        return rc;
    U32 def = 0;
    m_sequenceId = Unk_InfoGetU32(pInfo, 0x5b39bb10, &def);
    m_index = -1;
    if (m_sequenceId == 0) {
        sub_0a7f2f0(this, "No Cutscene Sequence specified!");
        return 0xcf10000;
    }
    m_pSequence = (const Unk_CutsceneSeqInfo*)sub_0755370(m_sequenceId);
    if (m_pSequence == NULL) {
        // The name argument is the empty string in this build.
        sub_0a7f2f0(this, "Could not find DC definition for cutscene sequence '%s'!", "");
        return 0xcf10005;
    }
    const U32 n = m_pSequence->m_numEntries;
    m_count = n;
    m_handles = new Unk_CsHandle[n];
    m_entries = new const Unk_CutsceneSeqEntry*[n];
    m_frameCounts = new I32[n];
    m_actors = new Unk_CsActorRecord[64];
    for (U32 i = 0; i < m_count; ++i) {
        m_entries[i] = &m_pSequence->m_entries[i];
        m_frameCounts[i] = -1;
    }
    // INFERRED: vf_638 is declared U32 in unk/game-object.h; only al is tested [V 0x7559f1].
    if (field_168 == NULL && (U8)vf_638()) {
        Unk_AttachSystem* pSys = (Unk_AttachSystem*)operator new(sizeof(Unk_AttachSystem));
        sub_0a04e10(pSys);
        field_168 = pSys;
        vf_378((U64)pInfo);
    }
    ChangeParentProcess(g_1769bb0.field_b0);
    m_flags = (m_flags & 0xfdfdffff) | 0x2000000;
    return 0;
}

// @func 0x00755aa0
I32 NdCutsceneController::sub_0755aa0() const
{
    return m_index >= 0 ? m_index : 0;
}

// @func 0x00755ab0
I32 NdCutsceneController::sub_0755ab0() const
{
    return m_index >= 0 ? m_index : (I32)(m_count - 1);
}

// @func 0x00755ad0
void NdCutsceneController::vf_378(U64 a1)
{
    (void)a1;
    sub_0a04e30((Unk_AttachSystem*)sub_07e05f0(this), 0x80);
}

// @func 0x00755af0
// Name: CacheCutsceneFrameCounts [string-evidence: assert function name].
void NdCutsceneController::CacheCutsceneFrameCounts()
{
    m_totalFrames = 0;
    for (U32 i = sub_0755aa0(); i <= (U32)sub_0755ab0(); ++i) {
        const Unk_Cutscene* pCutsceneData = sub_075cfb0(m_entries[i]->m_id);
        RECON_ASSERT(pCutsceneData, "pCutsceneData", ND_CUTSCENE_CONTROLLER_FILE,
                     "CacheCutsceneFrameCounts", 0x96);
        const I32 frames = pCutsceneData->m_20;   // read once [V 0x755b30]
        m_frameCounts[i] = frames;
        m_totalFrames += frames;
    }
}

// @func 0x00755bc0
void NdCutsceneController::vf_70()
{
    vf_648();
}

// @func 0x00755bd0
void NdCutsceneController::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    NdGameObject::vf_10(delta, lo, hi);
    char* q = (char*)m_handles;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_handles = (Unk_ProcessHandle*)(q + delta);
    q = (char*)m_entries;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_entries = (const Unk_CutsceneSeqEntry**)(q + delta);
    q = (char*)m_frameCounts;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_frameCounts = (I32*)(q + delta);
    q = (char*)m_actors;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_actors = (Unk_CsActorRecord*)(q + delta);
}

// @func 0x00755c80
void NdCutsceneController::vf_158()
{
    sub_0755cc0();
    NdGameObject::vf_158();
}

// @func 0x00755cc0
void NdCutsceneController::sub_0755cc0()
{
    sub_0718fb0(&g_1622210, m_hSound, 0, 0, 0);
    m_hSound = 0;
}

// @func 0x00755d00
void NdCutsceneController::sub_0755d00()
{
    vf_58();
}

// @func 0x00755d10
const char* NdCutsceneController::sub_0755d10() const
{
    return m_pSequence ? m_pSequence->m_name : "<unknown>";
}

// @func 0x00755d30
// Every use inside this TU is inlined [V 0x758b96, 0x7585dd]: Unk_CsCurrent is that inline body.
Process* NdCutsceneController::sub_0755d30()
{
    return Unk_CsCurrent(this);
}

// @func 0x00755de0
// While playing: the frame counts of the entries after the current one plus what is left of the
// current cutscene's clock (frames / rate).  Units mixed as compiled.
float NdCutsceneController::sub_0755de0()
{
    if (m_mode != 2)
        return -1.0f;
    float sum = 0.0f;
    for (U32 i = m_current + 1; i <= (U32)sub_0755ab0(); ++i)
        sum += (float)m_frameCounts[i];
    const Process* p = Unk_CsLiveProcess(m_handles[m_current].m_pRec);
    const Unk_CutsceneClock* c = Unk_CsClock(p);
    return (float)c->m_numFrames / c->m_frameRate - c->m_frame / c->m_frameRate + sum;
}

// @func 0x00755f10
// While playing: the frame counts of the entries before the current one plus the current
// cutscene's clock value.
float NdCutsceneController::sub_0755f10()
{
    if (m_mode != 2)
        return -1.0f;
    float sum = 0.0f;
    for (U32 i = sub_0755aa0(); i < (U32)m_current; ++i)
        sum += (float)m_frameCounts[i];
    const Process* p = Unk_CsLiveProcess(m_handles[m_current].m_pRec);
    return sum + Unk_CsClock(p)->m_frame;
}

// @func 0x00756000
float NdCutsceneController::sub_0756000()
{
    if (m_mode != 2)
        return -1.0f;
    return sub_0755f10() / (float)m_totalFrames;
}

// @func 0x00756040
void NdCutsceneController::sub_0756040(float a, float b, float c)
{
    m_3f0 = a;
    m_3f4 = b;
    m_3f8 = c;
}

// @func 0x00756360
// Stops the current sound; with a non-zero soundId starts the sfx-info entry 0x4d7d6a6d under the
// name '%X' of the sequence's +0x20 (not soundId), fading in over `fade` seconds when > 0.
void NdCutsceneController::sub_0756360(U32 soundId, float fade)
{
    sub_0755cc0();
    if (soundId == 0)
        return;
    Unk_SoundParams params;
    if (!sub_0706c10(&params, 0x4d7d6a6d))
        return;
    params.m_80 = 0;
    sprintf(params.m_name, "%X", m_pSequence->m_20);
    Unk_SoundPlayArgs args;
    args.m_00 = 1;
    args.m_02 = 2;
    args.m_03 = 0;
    args.m_04 = 0;
    Unk_ProcessHandle h1;
    Unk_ProcessHandle h2;
    h2.m_pRec = NULL;
    h1.m_pRec = NULL;
    h2.m_id = 0;
    h1.m_id = 0;
    m_hSound = sub_0719040(&g_1622210, &params, 0, &args, true, h1, h2);
    if (fade > 0.0f && m_hSound != 0)
        m_hSound = sub_0721dd0(&g_1622210, m_hSound, 10, fade, 0.0f);
}

// @func 0x007564c0
void NdCutsceneController::sub_07564c0()
{
    sub_0755cc0();
    for (U32 i = sub_0755aa0(); i <= (U32)sub_0755ab0(); ++i) {
        sub_0a7f5c0(m_handles[i].m_pRec, m_handles[i].m_id);
        m_handles[i].m_pRec = NULL;
        m_handles[i].m_id = 0;
    }
}

// @func 0x00756570
U32 NdCutsceneController::sub_0756570(float fade)
{
    sub_0756360(m_pSequence->m_20, fade);
    return m_hSound;
}

// @func 0x00756e40
// Actor process of the record with id actorId, NULL when there is none or it is gone.
Process* sub_0756e40(Process* pController, U32 actorId)
{
    NdCutsceneController* o = (NdCutsceneController*)pController;
    const U32 n = o->m_numActors;
    if (n == 0)
        return NULL;
    Unk_CsActorRecord* recs = o->m_actors;
    for (U64 i = 0; (U32)i < n; ++i) {
        if (recs[i].m_id == actorId)
            return Unk_ProcessFromHandle(recs[i].m_handle);
    }
    return NULL;
}

// @func 0x00756f10
// Animation parameters (record +0x20) of the record with id actorId, or NULL.
Unk_CsActorAnimInfo* sub_0756f10(Process* pController, U32 actorId)
{
    NdCutsceneController* o = (NdCutsceneController*)pController;
    const U32 n = o->m_numActors;
    if (n == 0)
        return NULL;
    Unk_CsActorRecord* recs = o->m_actors;
    for (U64 i = 0; (U32)i < n; ++i) {
        if (recs[i].m_id == actorId)
            return (Unk_CsActorAnimInfo*)&recs[i].m_params;
    }
    return NULL;
}

// @func 0x007585b0
// Once, when at least 10 (time units of sub_0755de0) are left: start fading (mode 3, 450 ticks,
// rising).  The current cutscene process is looked up and not used.
void NdCutsceneController::sub_07585b0()
{
    if (m_40e)
        return;
    if (!(sub_0755de0() >= 10.0f))
        return;
    Unk_CsCurrent(this);
    m_mode = 3;
    m_fadeStart = field_b0->m_frame;
    m_fadeFrames = 0x1c2;
    m_fadeIn = true;
    m_40e = true;
}

// @func 0x007586a0
// Fade step: fraction of m_fadeFrames elapsed since m_fadeStart (1 past the end; reversed when
// m_fadeIn is clear) sent as value 0x309 for this process.  True when the fade is over.
bool NdCutsceneController::sub_07586a0()
{
    const I32 frame = field_b0->m_frame;
    const I32 frames = m_fadeFrames;   // read before the start frame [V 0x7586c1]
    const I32 elapsed = frame - m_fadeStart;
    float f = 1.0f;
    if (elapsed <= frames)
        f = ((float)elapsed / 300.0f) / ((float)frames / 300.0f);
    if (!m_fadeIn)
        f = 1.0f - f;
    Unk_ProcessHandle h;
    h.m_pRec = m_pHandle;
    h.m_id = field_8c;
    sub_0bc8260(0x309, h, 1, f, 3.40282347e+38f);
    return elapsed >= m_fadeFrames;
}

// @func 0x007587f0
Unk_ProcessStateObj* NdCutsceneController::Idle::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Idle* s = new Idle;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x00758820
void NdCutsceneController::vf_648()
{
    sub_0a802a0(this, &g_163a488);
}

// @func 0x00758830
Unk_ProcessStateObj* NdCutsceneController::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x00758860
void NdCutsceneController::vf_58()
{
    sub_0a802a0(this, &g_163a4a8);
}

// @func 0x00758870
U32 NdCutsceneController::vf_80()
{
    return 0x18;
}

// @func 0x00758880 sym=_ZN20NdCutsceneControllerD2Ev
// @func 0x00758890 sym=_ZN20NdCutsceneControllerD0Ev
NdCutsceneController::~NdCutsceneController()
{
}

// @func 0x007588b0
U32 NdCutsceneController::vf_468()
{
    return 0;
}

// @func 0x007588c0 sym=_ZN20NdCutsceneController4IdleD2Ev
// @func 0x007588d0 sym=_ZN20NdCutsceneController4IdleD0Ev
NdCutsceneController::Idle::~Idle()
{
}

// @func 0x007588f0
// 0xc02fc362 from the NdCutsceneLoader of this sequence: entry index (param 0, default -1) and
// flag (param 1), then go "Active"; 0xa2414c64 goes "Active".  Other events are dropped.
void NdCutsceneController::Idle::OnEvent(Unk_Event* pEvent)
{
    NdCutsceneController* o = (NdCutsceneController*)m_pOwner;
    // Q14: tests in the reverse of the image's compare order.
    if (pEvent->m_message == 0xa2414c64) {
        o->vf_58();
    } else if (pEvent->m_message == 0xc02fc362) {
        Process* pLoader = sub_0959d90(Unk_ProcessFromHandle(*(const Unk_ProcessHandle*)&pEvent->m_senderRec));   // handle form [V]
        if (pLoader == NULL || sub_095a2f0(pLoader) != o->m_sequenceId)
            return;
        const I32 index = sub_0becf70(Unk_AsBoxed(Unk_CsEventParam(pEvent, 0)), -1);
        const bool flag = sub_0becf20(Unk_AsBoxed(Unk_CsEventParam(pEvent, 1)), false);
        o->m_index = index;
        o->m_40c = true;
        o->m_40d = flag;
        o->vf_58();
    }
}

// @func 0x00758a30
void NdCutsceneController::Idle::Enter()
{
    NdCutsceneController* o = (NdCutsceneController*)m_pOwner;
    if (o->m_40e) {
        o->m_mode = 3;
        o->m_fadeStart = o->field_b0->m_frame;
        o->m_fadeIn = false;
    } else {
        o->m_mode = 1;
    }
}

// @func 0x00758a70
void NdCutsceneController::Idle::Exit()
{
    NdCutsceneController* o = (NdCutsceneController*)m_pOwner;
    o->m_mode = 0;
}

// @func 0x00758a80
void NdCutsceneController::Idle::Update()
{
    NdCutsceneController* o = (NdCutsceneController*)m_pOwner;
    if (o->m_mode == 3 && o->sub_07586a0())
        o->m_mode = 1;
}

// @func 0x00758b30 sym=_ZN20NdCutsceneController6ActiveD2Ev
// @func 0x00758b40 sym=_ZN20NdCutsceneController6ActiveD0Ev
NdCutsceneController::Active::~Active()
{
}


// @func 0x00758b60
// 0xa2414c64 is forwarded to the current cutscene process; 0xcaa880ee (params: U32 read and
// unused, two floats) calls sub_0757710(param 1 >= 0) and continues with
// BeginPlayingActiveCutscene when the current entry is still valid, else stops (mode 0, current
// -1) and goes "Idle"; 0xc799f880 goes "Idle".  Other events are dropped.
void NdCutsceneController::Active::OnEvent(Unk_Event* pEvent)
{
    NdCutsceneController* o = (NdCutsceneController*)m_pOwner;
    switch (pEvent->m_message) {
    case 0xa2414c64:
        sub_0a72050(pEvent, Unk_CsCurrent(o), false);
        return;
    case 0xcaa880ee: {
        sub_0becfa0(Unk_AsBoxed(Unk_CsEventParam(pEvent, 0)), 0);
        const float a = sub_0bed080(Unk_AsBoxed(Unk_CsEventParam(pEvent, 1)), 0.0f);
        const float b = sub_0bed080(Unk_AsBoxed(Unk_CsEventParam(pEvent, 2)), 0.0f);
        o->sub_0757710(a >= 0.0f);
        const I32 index = o->m_index;
        const I32 current = o->m_current;
        const bool moved = index >= 0 && current != index;
        if (moved || current < 0 || (U32)current >= o->m_count) {
            o->m_mode = 0;
            o->m_current = -1;
            o->vf_648();
            return;
        }
        o->BeginPlayingActiveCutscene(a, b);
        return;
    }
    case 0xc799f880:
        o->vf_648();
        return;
    default:
        return;
    }
}

// @func 0x00758d50
// Lists the entries whose cutscene data is not logged in ('Missing data for %d cutscenes!');
// otherwise caches the frame counts, spawns the cutscene processes and starts the first entry.
void NdCutsceneController::Active::Enter()
{
    NdCutsceneController* o = (NdCutsceneController*)m_pOwner;
    // 16-byte aligned stack block of m_count pointers: alloca(count * 8 + 16) rounded up
    // [V 0x758d62..0x758d9c].  INFERRED form of the original's aligned stack allocation.
    const char** missing =
        (const char**)(((uintptr_t)__builtin_alloca((U64)o->m_count * 8 + 16) + 15) & ~(uintptr_t)15);
    U32 numMissing = 0;
    for (U32 i = o->sub_0755aa0(); i <= (U32)o->sub_0755ab0(); ++i) {
        if (sub_075cfb0(o->m_entries[i]->m_id) == NULL)
            missing[numMissing++] = o->m_entries[i]->m_name;
    }
    if (numMissing != 0) {
        MsgSetThreadChannel(6);
        sub_0c84a70("%d cutscenes are missing their data:\n", numMissing);
        for (U32 i = 0; i < numMissing; ++i) {
            MsgSetThreadChannel(6);
            sub_0c84a70("    %s\n", missing[i]);
        }
        sub_0a7f2f0(o, "Missing data for %d cutscenes! See TTY!", numMissing);
        return;
    }
    o->CacheCutsceneFrameCounts();
    if (!o->sub_0756060()) {
        sub_0a7f2f0(o, "Could not spawn cutscene processes!");
        return;
    }
    o->m_mode = 2;
    o->m_current = o->sub_0755aa0();
    o->BeginPlayingActiveCutscene(0.0f, 1.0f);
}

// @func 0x00758f80
void NdCutsceneController::Active::Exit()
{
    NdCutsceneController* o = (NdCutsceneController*)m_pOwner;
    o->sub_07564c0();
    o->m_mode = 0;
}

// @func 0x00759040
// Mode 2: playback update; 3: fade, then mode 4 and stop the sound; 4: sub_0758740.  Then the
// music manager's sub_0727c90(2).
void NdCutsceneController::Active::Update()
{
    NdCutsceneController* o = (NdCutsceneController*)m_pOwner;
    switch (o->m_mode) {
    case 2:
        o->sub_0757b20();
        break;
    case 3:
        if (o->sub_07586a0()) {
            o->m_mode = 4;
            o->sub_0755cc0();
        }
        break;
    case 4:
        o->sub_0758740();
        break;
    }
    Unk_CsMusicMgr()->sub_0727c90(2);
}

// @func 0x00759150 sym=_GLOBAL__sub_I_nd_cutscene_controller.cpp
// Static initialiser: type "NdCutsceneController" (parent NdGameObject, 0x10000), states "Idle"
// and "Active" (priority 6).
static void RegisterTypes()
{
    static const char kName[] = "NdCutsceneController";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_163a3f8, (void*)kName, id, NdCutsceneController_Factory, 0x10000,
                StringToStringId("NdGameObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_163a3f8, g_1520448);
    sub_001b9a0(&g_163a488, kName, "Idle", NdCutsceneController::Idle::StateFactory,
                StringToStringId("Idle", true), 6);
    sub_001b9a0(&g_163a4a8, kName, "Active", NdCutsceneController::Active::StateFactory,
                StringToStringId("Active", true), 6);
}
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Unk_Init749 { Unk_Init749() { RegisterTypes(); } } s_init749;
}  // namespace

#include "unk/gl-749.h"
template<typename T> static T& at(const void* p, int off)
{
    return *(T*)((U8*)p + off);
}
static Unk_ProcessHandle handle(Process* p)
{
    return {p ? p->m_pHandle : nullptr, p ? p->field_8c : 0};
}
static EntitySpawner* spawner(Process* p)
{
    return ((EntitySpawner*(*)(Process*))(*(void***)p)[0x138 / 8])(p);
}

// @func 0x00756060
bool NdCutsceneController::sub_0756060()
{
    EntitySpawner* fallback = spawner(this);
    if (!fallback && m_40c) {
        if (Process* p = sub_07553b0(m_sequenceId))
            fallback = spawner(p);
    }
    for (U32 i = sub_0755aa0(); i <= (U32)sub_0755ab0(); ++i) {
        auto* entry = m_entries[i];
        U32 id = at<U32>(entry, 0x10);
        auto* s = id ? sub_07a0730(g_1524a70.field_48, id) : nullptr;
        if (!s) s = fallback;
        if (!s) {
            sub_0a7f2f0(this, "Couldn't find spawner for cutscene controller!");
            return false;
        }
        NdCutsceneSpawnInfo data = {this, entry->m_id, m_40c, m_40d, {}, i, 0, s, (void*)m_pSequence};
        Locator loc = sub_0796fb0(s).GetLocatorWs();
        Unk_SpawnInfo_14ed1f0 info(0x353c03f1, this, &loc, &data);
        info.field_30 = (void*)entry->m_name;
        I32 error;
        Process* p = sub_0a80bb0(&info, &error);
        if (!p) {
            sub_0a7f2f0(this, "[%s:%d]: Could not spawn cutscene process for %s! %s\n",
                        m_pSequence ? m_pSequence->m_name : "<unknown>", m_index,
                        entry->m_name, sub_0c86840(&error));
            return false;
        }
        m_handles[i] = handle(p);
    }
    if (!m_40d && m_pSequence->m_20) {
        m_3ec = 0;
        for (I32 i = 0; i < m_index; ++i) {
            auto* scene = sub_075cfb0(m_entries[i]->m_id);
            if (!scene) return true;
            m_3ec += scene->m_20 / at<float>(scene, 0x2c);
        }
        sub_0756360(m_pSequence->m_20, m_3ec);
    }
    return true;
}

// @func 0x007565a0
bool sub_07565a0(NdCutsceneController* c, Process* actor, U32 id)
{
    U32 type = ((U32(*)(Process*, U32))(*(void***)actor)[0x2c0 / 8])(actor, 0);
    U32 model = at<U32>(at<void*>(sub_07dea90(actor), 0x20), 4);
    bool found = false, loaded = true;
    for (U32 i = c->sub_0755aa0(); i <= (U32)c->sub_0755ab0(); ++i) {
        auto* scene = sub_075cfb0(c->m_entries[i]->m_id);
        if (!scene) {
            loaded = false;
            continue;
        }
        for (I32 j = 0; j < scene->m_numActors; ++j) {
            const auto& entry = scene->m_actors[j];
            if (entry.m_id != id) continue;
            found = true;
            for (U32 k = 0; k < at<U32>(scene, 0x24); ++k) {
                void* anim = sub_0a5c8c0(scene->m_pArtGroup, entry.m_clipAnims[k]);
                if (at<U32>(anim, 0x1c) != 0x6d1fbc6e) continue;
                if (at<U32>(anim, 0x40) != type || at<U32>(at<void*>(anim, 0x28), 4) != model) {
                    ((void(*)(Process*))(*(void***)actor)[0x260 / 8])(actor);
                    return false;
                }
            }
            break;
        }
    }
    return loaded && found;
}
static U32 actorIndex(NdCutsceneController* c, Process* actor)
{
    for (U32 i = 0; i < c->m_numActors; ++i) {
        auto& h = c->m_actors[i].m_handle;
        if (Unk_ProcessFromHandle(h) == actor) return i;
    }
    return c->m_numActors;
}

// Both binding and swap-removal leave m_flagsHi and pad_78 on the
// destination. The first 0x70 bytes are copied as a block, including pad_21.
// Removing the last actor can assign the record to itself.
static void copyActorParams(Unk_SsAnimateParams& dst, const Unk_SsAnimateParams& src)
{
    __builtin_memmove(&dst, &src, 0x70);
    dst.m_flags = src.m_flags;
    dst.field_74 = src.field_74;
    dst.m_apReference = src.m_apReference;
    dst.field_e0 = src.field_e0;
    dst.field_e8 = src.field_e8;
}

// @func 0x00756740
void BindActor(NdCutsceneController* c, Process* actor, U32 id, const Unk_SsAnimateParams* params, bool owned)
{
    sub_07565a0(c, actor, id);
    U32 i = actorIndex(c, actor);
    bool add = i == c->m_numActors;
    if (add)
        RECON_ASSERT(i < 64, "m_numBindings < kMaxBoundActors", ND_CUTSCENE_CONTROLLER_FILE, "BindActor", 544);
    auto& rec = c->m_actors[i];
    if (add) {
        rec.m_handle.m_pRec = actor ? actor->m_pHandle : nullptr;
        rec.m_handle.m_id = actor ? actor->field_8c : 0;
    }
    rec.m_id = id;
    rec.pad_110[0] = owned;
    copyActorParams(rec.m_params, params ? *params : Unk_SsAnimateParams());
    if (add) ++c->m_numActors;
}
static void removeBinding(NdCutsceneController* c, U32 i)
{
    auto& dst = c->m_actors[i];
    const auto& last = c->m_actors[--c->m_numActors];
    dst.m_handle.m_id = last.m_handle.m_id;
    dst.m_handle.m_pRec = last.m_handle.m_pRec;
    dst.m_id = last.m_id;
    copyActorParams(dst.m_params, last.m_params);
    dst.pad_110[0] = last.pad_110[0];
}

// @func 0x00756c10
void sub_0756c10(NdCutsceneController* c, Process* actor)
{
    U32 i = actorIndex(c, actor);
    if (i < c->m_numActors) removeBinding(c, i);
}
static void message(Process* sender, Unk_ProcessHandle target, U32 id, Unk_BoxedValue value = {})
{
    Unk_BoxedValue reply, empty[3] = {};
    auto h = handle(sender);
    sub_0a71ca0(&reply, h.m_pRec, h.m_id, id, target.m_pRec, target.m_id, &value,
                &empty[0], &empty[1], &empty[2]);
}
static U32 actorProperty(const Unk_CutsceneSeqInfo* seq, int offset, int stride, U32 id)
{
    U8* table = at<U8*>(seq, offset + 8);
    for (I32 i = 0; i < at<I32>(seq, offset); ++i, table += stride)
        if (at<U32>(table, 0) == id)
            return at<U32>(table, stride == 24 ? 16 : 4);
    return 0;
}
static bool spawnActor(NdCutsceneController* c, Process* scene, const Unk_CsActorEntry* entry, bool full)
{
    struct {
        U32 primary, secondary;
        const Unk_CsActorEntry* actor;
    } data = {actorProperty(c->m_pSequence, 0x38, 24, entry->m_id),
              full ? actorProperty(c->m_pSequence, 0x48, 8, entry->m_id) : 0, entry};
    Unk_SpawnInfo_14ed1f0 info(0x242cf3da, scene, nullptr, &data);
    I32 error;
    Process* actor = sub_0a80bb0(&info, &error);
    if (!actor) return false;
    BindActor(c, actor, entry->m_id, nullptr, true);
    return true;
}

// @func 0x00756f60
void NdCutsceneController::BeginPlayingActiveCutscene(float start, float speed)
{
    RECON_ASSERT(m_current >= 0 && (U32)m_current < m_count,
                 "m_activeSequenceIndex >= 0 && m_activeSequenceIndex < m_numCutscenes",
                 ND_CUTSCENE_CONTROLLER_FILE, "BeginPlayingActiveCutscene", 621);
    auto h = m_handles[m_current];
    auto* p = (NdCutscene*)Unk_ProcessFromHandle(h);
    auto* scene = p->m_pCutscene;
    if (m_40c) {
        for (I32 i = 0; i < scene->m_numActors; ++i)
            spawnActor(this, p, &scene->m_actors[i], true);
    } else {
        for (I32 i = 0; i < at<I32>(m_pSequence, 0x58); ++i) {
            U32 id = at<U32*>(m_pSequence, 0x60)[i];
            if (sub_0756e40(this, id)) continue;
            for (I32 k = 0; k < scene->m_numActors; ++k)
                if (scene->m_actors[k].m_id == id && spawnActor(this, p, &scene->m_actors[k], false))
                    break;
        }
        for (U32 i = 0; i < m_numActors; ++i)
            message(nullptr, m_actors[i].m_handle, 0xf57ba7ff);
    }
    if (m_mode == 2) {
        if (start >= 0) {
            float t;
            if (m_current == sub_0755aa0()) {
                m_hSound = sub_0718fb0(&g_1622210, m_hSound, 3, 0, 0);
                t = m_3ec;
            } else t = sub_07229d0(&g_1622210, m_hSound);
            if (t >= 0) {
                p->m_100 = m_hSound;
                p->m_104 = t;
            }
        } else {
            float t = 0;
            for (I32 i = sub_0755aa0(); i < m_current; ++i) {
                auto* clock = Unk_CsClock(Unk_CsLiveProcess(m_handles[i].m_pRec));
                t += clock->m_numFrames / clock->m_frameRate;
            }
            p->m_100 = m_hSound;
            p->m_104 = t;
        }
    }
    if (m_40d) BeginCapturing(&g_163a6e0, handle(p));
    p->sub_0956d60(start, speed);
    if (!m_40d) g_1520560[0] = g_1520560[1] = m_40c;
    g_163abf0->SetProcess(this);
}

// @func 0x00757710
void NdCutsceneController::sub_0757710(bool forward)
{
    if (m_40d) CaptureComplete(&g_163a6e0, handle(Unk_CsCurrent(this)));
    if (!m_40c)
        for (U32 i = 0; i < m_numActors; ++i)
            message(nullptr, m_actors[i].m_handle, 0x271af020);
    for (U32 i = 0; i < m_numActors;) {
        auto& rec = m_actors[i];
        if (rec.pad_110[0]) {
            sub_0a7f5b0(Unk_ProcessFromHandle(rec.m_handle));
            removeBinding(this, i);
        } else ++i;
    }
    m_current += forward ? 1 : -1;
}

// @func 0x00757b20
void NdCutsceneController::sub_0757b20()
{
    U8* input = (U8*)g_1524a70.field_18;
    Process* p = Unk_CsCurrent(this);
    if (!p || m_40d || at<U64>(g_1524a70.field_20, 0x20)) return;
    auto pressed = [input](U32 cmd) {
        return sub_0a44b40((Unk_Joypad*)(input + 0x830), cmd, false);
    };
    if (!m_40c && pressed(0xeed694c2)) sub_07585b0();
    if (!g_1520560[1]) return;
    if (!at<U32>(g_16970f0, 0xf7c) || pressed(0xba27e53b)) {
        if (pressed(0xe3575593)) message(this, handle(p), 0xa2414c64);
        if (pressed(0xe7092f97)) message(this, handle(p), 0x685eb459);
        if (pressed(0x0dd2dd58)) message(this, handle(p), 0xc60a4049);
        if (pressed(0xf31b84cf)) message(this, handle(p), 0xc4d202, {1, 0, 2});
        if (pressed(0x4b4d7940)) message(this, handle(p), 0xc4d202, {10, 0, 2});
        if (pressed(0x8feec8ca)) message(this, handle(p), 0xc4d202, {U32(-1), 0, 2});
        if (pressed(0x6bb9fac3)) message(this, handle(p), 0xc4d202, {U32(-10), 0, 2});
        if (pressed(0xc6cf50e2)) {
            message(this, handle(p), 0xc799f880);
            sub_0757710(false);
            if (m_current < sub_0755aa0()) m_current = sub_0755aa0();
            BeginPlayingActiveCutscene(0, 1);
        } else if (pressed(0x9bea54e0)) {
            message(this, handle(p), 0xc799f880);
            sub_0757710(true);
            if (m_current > sub_0755ab0()) m_current = sub_0755ab0();
            BeginPlayingActiveCutscene(0, 1);
        }
    }
    if (at<U8>(g_1524a70.field_20, 0x17)) return;
    float l = at<float>(input, 0x8e8), r = at<float>(input, 0x8ec);
    if (!(l > 0.02f)) l = 0;
    if (!(r > 0.02f)) r = 0;
    Unk_BoxedValue speed = {0, 0, 6};
    at<float>(&speed, 0) = (r > 0 || l > 0) ? (r - l) * 7 : 1;
    message(this, handle(p), 0x73534589, speed);
}

// @func 0x00758740
void NdCutsceneController::sub_0758740()
{
    ((NdCutscene*)Unk_CsCurrent(this))->sub_0957df0();
}
