// process-light.cpp
//
// TU 1189, 32 functions, 0x00a5ca90 .. 0x00a60596.
// Original path (assert file string of the TU):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/lights/process-light.cpp
//
// What it is: ProcessDynLight, an NdGameObject driving one dynamic light of the level's static
// light table, with states "On" (fade in, optional sounds and a particle) and "Off" (fade out,
// optional sound); mode 0xe8b3d8ff alternates the two on timers.  The destructor writes the
// light's current values back into the static table record.  Also a deferred kill list of up
// to 8 process handles (sub_0a5cc70 / sub_0a5ccc0).
// Not reconstructed (see the note at the end): Init (vf_60, 0xa5cd50), sub_0a5e2b0,
// sub_0a5e9a0.
//
// Names with image evidence: ProcessDynLight, NdGameObject, states On / Off (type and state
// registrations in the static initialiser 0xa60430); Init (assert function name in 0xa5cd50).
// Everything else is sub_/vf_/field_/INFERRED.  Class declaration: src/include/unk/ndlib-fx.h.
//
// Reconstructed by o55-ndfx-2.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"     // StringToStringId, BoxedValue, sub_0bed100
#include "unk/script.h"         // LookupPointer
#include "unk/sfx-process.h"    // sub_0703250
#include "unk/simd-vec.h"
#include "unk/game-object.h"
#include "unk/ndlib-fx.h"

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

static const char kFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/lights/process-light.cpp";

Unk_TypeRecord    g_1757c00;     // "ProcessDynLight"
Unk_StateRecord   g_1757c90;     // ProcessDynLight "On", priority 6
Unk_StateRecord   g_1757cb0;     // ProcessDynLight "Off", priority 6
Unk_ProcessHandle g_1757b70[8];
I32               g_1757bf0;

// @func 0x00a5ca90 sym=_ZL11sub_0a5ca90PcmPKcz
// @func 0x00a5cb50 sym=_ZL11sub_0a5cb50PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a5ca90, sub_0a5cb50)

// @func 0x00a5cc70
// Queue p for a deferred kill (the first 8 requests are kept).  No direct callers [V].
void sub_0a5cc70(Process* p)
{
    const I32 i = __atomic_fetch_add(&g_1757bf0, 1, __ATOMIC_SEQ_CST);
    if (i <= 7) {
        g_1757b70[i].m_pRec = p ? p->m_pHandle : NULL;
        g_1757b70[i].m_id = p ? p->field_8c : 0;
    }
}

// @func 0x00a5ccc0
// Kill the queued processes and empty the queue.  Caller: ExecuteProcesses.
void sub_0a5ccc0()
{
    I32 n = __atomic_load_n(&g_1757bf0, __ATOMIC_RELAXED);
    n = n <= 8 ? n : 8;
    for (I64 i = 0; i < n; ++i)
        sub_0a7f5c0(g_1757b70[i].m_pRec, g_1757b70[i].m_id);
    __atomic_exchange_n(&g_1757bf0, 0, __ATOMIC_SEQ_CST);
}

// @func 0x00a5cd30
// Initial state: "Off" when field_445 is set, else "On".
void ProcessDynLight::vf_70()
{
    if (field_445)
        vf_650();
    else
        vf_648();
}

// @func 0x00a5e630
ProcessDynLight::ProcessDynLight()
{
    field_3c8 = NULL;
    field_3d0 = 0;
    field_44c = 0;
    field_4d0 = NULL;
    field_4d8 = 0;
    field_510 = 0;
    field_518 = -1;
    field_51c = 0;
    field_520 = 0;
}

// @func 0x00a5e6d0
// @func 0x00a5e870 sym=_ZN15ProcessDynLightD0Ev
// Writes the light's values back into its static table record (when the level's table exists
// and the index is in range).
ProcessDynLight::~ProcessDynLight()
{
    const StringId32 type = field_44c;
    if (type == 0)
        return;
    const Unk_StaticLightTable* pTable =
        *(Unk_StaticLightTable* const*)(g_179fe00 + (U64)field_454 * 0x38 + 0x670);
    if (pTable == NULL)
        return;
    const I64 index = field_450;
    if (index == -1)
        return;
    Unk_StaticLightRec* pRec;
    switch (type) {
    case 0x74068ba2:
        if ((U32)index >= (pTable->m_count1c & 0xffffff))
            return;
        pRec = (Unk_StaticLightRec*)(pTable->m_recs48 + index * 0x3c);
        break;
    case 0xe7070802:
        if ((U32)index >= (pTable->m_count10 & 0xffffff))
            return;
        pRec = (Unk_StaticLightRec*)(pTable->m_recs30 + index * 0x3c);
        break;
    case 0xea2e0d72:
        if ((U32)index >= (pTable->m_count14 & 0xffffff))
            return;
        pRec = (Unk_StaticLightRec*)(pTable->m_recs38 + index * 0x44);
        break;
    case 0x77ae3d26:
        if ((U32)index >= (pTable->m_count20 & 0xffffff))
            return;
        pRec = (Unk_StaticLightRec*)(pTable->m_recs50 + index * 0xa8);
        break;
    case 0xd3ff3c40:
        if ((U32)index >= (pTable->m_count18 & 0xffffff))
            return;
        pRec = (Unk_StaticLightRec*)(pTable->m_recs40 + index * 0x48);
        break;
    default:
        return;
    }
    if (pRec == NULL)
        return;
    pRec->m_00 = field_460;
    pRec->m_38 = field_46c;
    pRec->m_34 = field_470;
    pRec->m_0c = field_474;
    pRec->m_24 = field_474;
    pRec->m_18 = field_480;
    pRec->m_30 = field_490;
    if (field_44c == 0xd3ff3c40)
        pRec->m_3c = field_48c;
}

// @func 0x00a5e890
// After the base: remember the process owning a1 (a rigid body [I]) and whether the handle
// is valid.
void ProcessDynLight::vf_1a8(U64 a1)
{
    NdGameObject::vf_1a8(a1);
    if (a1 == 0) {
        field_4d0 = NULL;
        field_4d8 = 0;
        field_4e0 = false;
        return;
    }
    Process* p = sub_0a6c2d0((const RigidBody*)a1);
    if (p == NULL) {
        field_4d0 = NULL;
        field_4d8 = 0;
        field_4e0 = false;
        return;
    }
    Unk_ProcessHandleRec* pRec = p->m_pHandle;
    const U32 id = p->field_8c;
    field_4d0 = pRec;
    field_4d8 = id;
    bool valid = false;
    if (pRec != NULL && id != 0)
        valid = pRec->m_pProcess != NULL && pRec->m_pProcess->field_8c == id;
    field_4e0 = valid;
}

// @func 0x00a5e950
void ProcessDynLight::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)field_588;
    if (q < (char*)hi && q >= (char*)lo && q)
        field_588 = q + delta;
    q = (char*)field_558;
    if (q < (char*)hi && q >= (char*)lo && q)
        field_558 = q + delta;
    NdGameObject::vf_10(delta, lo, hi);
}

// @func 0x00a5fd10
void ProcessDynLight::vf_78(Unk_Event* pEvent)
{
    switch (pEvent->m_message) {
    case 0xa198cb5c:
        field_410 = 0;
        return;
    case 0xc6daffde:
        field_410 = 1;
        return;
    case 0x6242c309:
        field_494 = 1;
        return;
    case 0x5cc41a10: {
        // Move to the locator passed as the first parameter (a pointer).
        BoundFrame frame(m_boundFrame);
        const Unk_BoxedValue* pArg = pEvent->m_numParams > 0 ? &pEvent->m_params[0] : &g_17697c0;
        frame.SetLocatorWs(*(const Locator*)Unk_AsBoxed(pArg)->GetPointer());
        sub_07cddc0(frame);
        return;
    }
    case 0x88d2d474: {
        // Script named by the first parameter.
        const Unk_BoxedValue* pArg = pEvent->m_numParams > 0 ? &pEvent->m_params[0] : &g_17697c0;
        const void* pScript = LookupPointer(sub_0bed100(Unk_AsBoxed(pArg), 0));
        if (pScript != NULL)
            sub_0a5e2b0(pScript);
        return;
    }
    case 0x9bf51f1b:
        sub_07cdd90(field_3e0);
        sub_0a5e9a0();
        vf_58();
        return;
    default:
        NdGameObject::vf_78(pEvent);
        return;
    }
}

// @func 0x00a5fe50
void ProcessDynLight::vf_128()
{
}

// @func 0x00a5fe60
// Starts the sounds field_49c (fire and forget) and field_4a0 (kept in field_3c8 / field_3d0)
// at the light's position; in timed mode the timer gets the on time.
void ProcessDynLight::On::Enter()
{
    ProcessDynLight* o = (ProcessDynLight*)m_pOwner;
    if (o->field_440 == 0xe8b3d8ff)
        o->field_43c = o->field_498;
    m_particleStarted = false;
    const Locator loc = o->m_boundFrame.GetLocatorWs();
    if (o->field_49c) {
        alignas(16) U8 info[0x220];   // sound-process spawn info (sfx-process.cpp) [I size]
        sub_0703250(info, o->field_49c, loc.m_pos, 0);
        sub_0a80bb0((Unk_ProcessSpawnInfo*)info, NULL);
    }
    if (o->field_4a0) {
        alignas(16) U8 info[0x220];
        sub_0703250(info, o->field_4a0, loc.m_pos, 0);
        Process* p = sub_0a80bb0((Unk_ProcessSpawnInfo*)info, NULL);
        Unk_ProcessHandleRec* pRec = NULL;
        U32 id = 0;
        if (p != NULL) {
            pRec = p->m_pHandle;
            id = p->field_8c;
        }
        o->field_3c8 = pRec;
        o->field_3d0 = id;
    }
}

// @func 0x00a5ff50
// Kills the kept sound process (when its handle is still valid) and the particle.
void ProcessDynLight::On::Exit()
{
    ProcessDynLight* o = (ProcessDynLight*)m_pOwner;
    Unk_ProcessHandleRec* pRec = o->field_3c8;
    if (pRec != NULL && o->field_3d0 != 0 && pRec->m_pProcess != NULL &&
        pRec->m_pProcess->field_8c == o->field_3d0)
        sub_0a7f5c0(pRec, o->field_3d0);
    sub_08ce0a0(g_16970f0, &o->field_3b8, false);
}

// @func 0x00a5ffb0
// Fade in at field_430 per second (at once when the rate is <= 0); in timed mode switch "Off"
// when the timer runs out; update the light; on the first update spawn the particle
// field_4a4 at the frame with parent-space locator field_4b0.
void ProcessDynLight::On::Update()
{
    ProcessDynLight* o = (ProcessDynLight*)m_pOwner;
    const float dt = GetProcessDeltaTime();
    if (o->field_400 < 1.0f) {
        if (o->field_430 <= 0.0f) {
            o->field_400 = 1.0f;
        } else {
            const float f = o->field_400 + dt * o->field_430;
            o->field_400 = f < 1.0f ? f : 1.0f;
        }
    }
    if (o->field_440 == 0xe8b3d8ff) {
        o->field_43c = o->field_43c - dt;
        if (o->field_43c <= 0.0f)
            o->vf_650();
    }
    o->sub_0a5e9a0();
    if (!m_particleStarted) {
        if (o->field_4a4) {
            BoundFrame frame(o->m_boundFrame);
            frame.m_loc = o->field_4b0;
            o->field_3b8 = sub_08cffe0(g_16970f0, &frame, o->field_4a4, NULL, 0, kFile, 0x3e5);
        } else {
            o->field_3b8 = Unk_ParticleRef();
        }
        m_particleStarted = true;
    }
}

// @func 0x00a600f0
// 0x3e26a766 (fade reset to 0) and 0xe31ee130 switch "Off".
void ProcessDynLight::On::OnEvent(Unk_Event* pEvent)
{
    ProcessDynLight* o = (ProcessDynLight*)m_pOwner;
    switch (pEvent->m_message) {
    case 0x3e26a766:
        o->field_400 = 0.0f;
        // fall through
    case 0xe31ee130:
        o->vf_650();
        return;
    default:
        Unk_ProcessStateObj::OnEvent(pEvent);
        return;
    }
}

// @func 0x00a60130 sym=_ZL23ProcessDynLight_FactoryPvS_
// Name: DB 'ProcessDynLight::$TypeFactory' [string-evidence: type record].
static void* ProcessDynLight_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(ProcessDynLight));
    return new (b) ProcessDynLight();
}

// @func 0x00a601e0
Unk_ProcessStateObj* ProcessDynLight::On::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    On* s = new On;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x00a60210
void ProcessDynLight::vf_648()
{
    sub_0a802a0(this, &g_1757c90);
}

// @func 0x00a60220
Unk_ProcessStateObj* ProcessDynLight::Off::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Off* s = new Off;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x00a60250
void ProcessDynLight::vf_650()
{
    sub_0a802a0(this, &g_1757cb0);
}

// @func 0x00a60260
// @func 0x00a60270 sym=_ZN15ProcessDynLight2OnD0Ev
ProcessDynLight::On::~On()
{
}

// @func 0x00a60290
// @func 0x00a602a0 sym=_ZN15ProcessDynLight3OffD0Ev
ProcessDynLight::Off::~Off()
{
}

// @func 0x00a602c0
// 0x816d3343 (fade set to 1) and 0x93f72b34 switch "On".
void ProcessDynLight::Off::OnEvent(Unk_Event* pEvent)
{
    ProcessDynLight* o = (ProcessDynLight*)m_pOwner;
    switch (pEvent->m_message) {
    case 0x816d3343:
        o->field_400 = 1.0f;
        // fall through
    case 0x93f72b34:
        o->vf_648();
        return;
    default:
        Unk_ProcessStateObj::OnEvent(pEvent);
        return;
    }
}

// @func 0x00a60300
// Starts the sound field_4a8 at the light's position; in timed mode the timer gets the off time.
void ProcessDynLight::Off::Enter()
{
    ProcessDynLight* o = (ProcessDynLight*)m_pOwner;
    const StringId32 sound = o->field_4a8;
    if (sound) {
        const Locator loc = o->m_boundFrame.GetLocatorWs();
        alignas(16) U8 info[0x220];
        sub_0703250(info, sound, loc.m_pos, 0);
        sub_0a80bb0((Unk_ProcessSpawnInfo*)info, NULL);
    }
    if (o->field_440 == 0xe8b3d8ff)
        o->field_43c = o->field_4ac;
}

// @func 0x00a60390
// Fade out at field_430 per second (at once when the rate is <= 0); in timed mode switch "On"
// when the timer runs out; update the light.
void ProcessDynLight::Off::Update()
{
    ProcessDynLight* o = (ProcessDynLight*)m_pOwner;
    const float dt = GetProcessDeltaTime();
    if (o->field_400 > 0.0f) {
        if (o->field_430 <= 0.0f) {
            o->field_400 = 0.0f;
        } else {
            const float f = o->field_400 - dt * o->field_430;
            o->field_400 = f > 0.0f ? f : 0.0f;
        }
    }
    if (o->field_440 == 0xe8b3d8ff) {
        o->field_43c = o->field_43c - dt;
        if (o->field_43c <= 0.0f)
            o->vf_648();
    }
    o->sub_0a5e9a0();
}

// @func 0x00a60430 sym=_GLOBAL__sub_I_process_light.cpp
// Static initialiser: the deferred kill list, type "ProcessDynLight" (parent NdGameObject,
// 0x10000), states "On" and "Off" (priority 6).
static void RegisterTypes()
{
    for (I32 i = 0; i < 8; ++i) {
        g_1757b70[i].m_pRec = NULL;
        g_1757b70[i].m_id = 0;
    }
    __atomic_exchange_n(&g_1757bf0, 0, __ATOMIC_SEQ_CST);
    static const char kName[] = "ProcessDynLight";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_1757c00, (void*)kName, id, ProcessDynLight_Factory, 0x10000,
                StringToStringId("NdGameObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1757c00, g_1520448);
    sub_001b9a0(&g_1757c90, kName, "On", ProcessDynLight::On::StateFactory, StringToStringId("On", true), 6);
    sub_001b9a0(&g_1757cb0, kName, "Off", ProcessDynLight::Off::StateFactory, StringToStringId("Off", true), 6);
}
static struct Unk_Init1189 { Unk_Init1189() { RegisterTypes(); } } s_init1189;

// UNRESOLVED (not reconstructed, too large to reconstruct faithfully here):
//   0xa5cd50 vf_60 'Init' (5469 bytes): reads the spawner properties, finds the light in the
//     level's static light table ('m_lightTableIndex != -1', 'Could not find background level
//     in static light table database!', 'Dynamic %s light index %d out of range ...');
//   0xa5e2b0 (892 bytes): evaluates a script ('ERROR: COULD NOT FIND SCRIPT %s FOR EVALUATOR!');
//   0xa5e9a0 (4963 bytes): per-frame light update ('THIS LIGHT PROCESS HAS BAD LIGHT DATA').
