// t1ps4/src/game/player/flashlight.cpp (TU 518, 0x4f9fb0..0x4fc2a0, 22 functions; 21 here).
// Reconstruction by o55-gply-3.  Path from the assert __FILE__ string in FlashlightFaceForward.
//
// Flashlight: a Process (type record g_15f3bb8 "Flashlight", parent "Process", 0x1c0 bytes,
// vtable vt_14bbde0) with one state "Active" (record g_15f3c48, vtable vt_14bbf70).  A
// flashlight belongs to an owner object (handle at +0x150) and holds one of the 13 slots
// g_15f3600 (unk/game-player.h).  Spawn data (Unk_FlashlightSpawnData, below) is passed in the
// spawn info's +0x28; the spawn locator in its +0x20.
//
// Names with evidence: Flashlight, Active (registration strings), FlashlightFaceForward
// (__FUNCTION__ of its assert).  The SIDs 0x32c0d5f1 = "Flashlight" and 0x5969341b =
// "NdAttachableObject" were checked with the image's string-id hash; 0x4c4901df = "on"
// (animation id sent when switching on).  0x41c84248 (switching off), the sound ids
// 0x7e47877d / 0xa7d6089a and the message 0x9a3f435 are UNRESOLVED.
//
// The Flashlight layout is file-local: no other TU touches its members (FlashlightFaceForward
// is the entry point other TUs use).
//
// Not reconstructed: 0x4faf40 (4367 bytes, the per-frame update called by Active::Update).
#include <stddef.h>
#include <stdint.h>
#include <xmmintrin.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/process.h"        // Process, Unk_ProcessFromHandle, Unk_SpawnInfo_14ed1f0, sub_0a80bb0
#include "unk/bound-frame.h"    // Locator
#include "unk/ndlib-util.h"     // StringToStringId, sub_0becb40
#include "unk/ndlib-io.h"       // sub_0a75080
#include "unk/game-object.h"    // NdGameObject, Unk_ParticleRef, Unk_ProcessStateObj, sub_07e0050, sub_08ce0a0
#include "unk/sfx-process.h"    // Unk_SfxSpawnInfo, sub_0702e10
#include "unk/state-script.h"   // Unk_SsAnimateParams
#include "unk/camera.h"         // g_172db10
#include "unk/game-player.h"    // Unk_FlashlightSlot, g_15f3600

void* operator new(size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }

#define FLASHLIGHT_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/flashlight.cpp"

// Spawn data of a Flashlight (spawn info +0x28), 0x48 bytes on the callers' stacks.  Read by
// vf_60 (0x4fac70).  File-local.  Roles [I].
struct Unk_FlashlightSpawnData
{
    Unk_Vec4          m_color;      // +0x00 [V] -> Flashlight +0x100 ({1.2, 1.123, 0.887, 1} for the torch)
    Unk_ProcessHandle m_hOwner;     // +0x10 [V] owner object (must have a draw control)
    U32               m_slot;       // +0x20 [V] index into g_15f3600
    U32               field_24;     // +0x24 [V] read by vf_60, never written by the spawners of this TU
    float             field_28;     // +0x28 [V]
    U32               pad_2c;
    const char*       m_pEffect;    // +0x30 [V] effect name ("flashlight-flare", ...)
    U8                field_38;     // +0x38 [V]
    U8                field_39;     // +0x39 [V] selects "flashlight-flare" over "flashlight-flare-beam"
    U8                pad_3a[6];
    U8                field_40;     // +0x40 [V] -> Flashlight +0x198 (face forward)
    U8                pad_41[7];

    Unk_FlashlightSpawnData() { m_hOwner.m_pRec = NULL; m_hOwner.m_id = 0; }
};

class Flashlight : public Process
{
public:
    Flashlight()
    {
        field_110 = _mm_setzero_ps();
        field_120 = 0.0f;
        field_124 = 1.0f;
        field_12c = 0.0f;
        field_130 = 1.0f;
        m_hOwner.m_pRec = NULL;
        m_hOwner.m_id = 0;
        field_19c = 0;
    }
    virtual ~Flashlight();
    virtual void vf_58();                             // +0x058 request "Active"
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);  // +0x060 Init
    virtual void vf_70();                             // +0x070
    class Active;

    U8                pad_c8[8];
    Unk_Vec4          field_d0;     // +0xd0 [V] spawn locator position
    Unk_Vec4          field_e0;     // +0xe0 [V] {0, 0, 1, 0}
    Unk_Vec4          field_f0;     // +0xf0 [V] {0, 0, 1, 0}
    Unk_Vec4          m_color;      // +0x100 [V] spawn data +0x00 [I role]
    Unk_Vec4          field_110;    // +0x110 [V] 0
    float             field_120;    // +0x120 [V]
    float             field_124;    // +0x124 [V]
    float             field_128;    // +0x128 [V] (vf_60 only)
    float             field_12c;    // +0x12c [V]
    float             field_130;    // +0x130 [V]
    U8                pad_134[0x1c];
    Unk_ProcessHandle m_hOwner;     // +0x150 [V]
    U8                field_160;    // +0x160 [V] spawn data +0x39
    U8                pad_161[3];
    U32               m_slot;       // +0x164 [V] index into g_15f3600
    Unk_ParticleRef   field_168;    // +0x168 [V] particle effect (killed by the destructor)
    U8                field_178;    // +0x178 [V] this flashlight took the slot
    U8                pad_179[3];
    U32               field_17c;    // +0x17c [V] spawn data +0x24
    float             field_180;    // +0x180 [V] spawn data +0x28
    U32               pad_184;
    const char*       m_pEffect;    // +0x188 [V] spawn data +0x30
    U8                field_190;    // +0x190 [V] spawn data +0x38
    U8                pad_191[3];
    float             field_194;    // +0x194 [V] light fov (sub_04fa340, script set-light-fov) [I]
    U8                field_198;    // +0x198 [V] face forward (FlashlightFaceForward)
    U8                pad_199[3];
    I32               field_19c;    // +0x19c [V] clock stamp: Init time + 2 s (sub_0a75080)
    U8                pad_1a0[0x20];  // sizeof 0x1c0 [V factory]
};

class Flashlight::Active : public Unk_ProcessStateObj
{
public:
    virtual ~Active();
    virtual void OnEvent(Unk_Event* pEvent);    // +0x10 empty
    virtual void Update();                      // +0x28
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);
};

// 0x4faf40 (4367 bytes): the per-frame update of a Flashlight.  UNRESOLVED: not reconstructed.
void sub_04faf40(Flashlight* pFlashlight);

Unk_TypeRecord     g_15f3bb8;
Unk_StateRecord    g_15f3c48;
Unk_FlashlightSlot g_15f3600[13];
// Sound ids used when switching on / off.  Stored by the static initialiser 0x4fc050 and read
// with rip-relative loads.  INFERRED: external linkage here only so that the compiler keeps
// them as 32-bit variables (as internal globals clang narrows them to flags).
StringId32 g_15f3bb0;
StringId32 g_15f3bb4;

// @func 0x004f9fb0 sym=_ZL18Flashlight_FactoryPvS_
static void* Flashlight_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(Flashlight));
    return new (b) Flashlight();
}

// @func 0x004fa060
Unk_ProcessStateObj* Flashlight::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x004fa090
void Flashlight::vf_58()
{
    sub_0a802a0(this, &g_15f3c48);
}

// @func 0x004fa0a0
// Per-frame update of slot 0 from the final camera (caller PostRenderCameraFinalized): while the
// slot is used and on (and +0x54 clear), +0x00 moves by twice the change of the camera vector
// (g_172db10[0] +0x260), which is kept in +0x10.  Role [I].
void sub_04fa0a0()
{
    Unk_FlashlightSlot& s = g_15f3600[0];
    if (s.field_52 && s.field_51 && !s.field_54) {
        __m128 old = s.field_10.m;
        __m128 v = _mm_add_ps(_mm_add_ps(old, old), s.field_00.m);
        __m128 cam = *(const __m128*)((const U8*)&g_172db10[0] + 0x260);   // INFERRED: member of Unk_CameraFinalView
        s.field_10.m = cam;
        s.field_00.m = _mm_sub_ps(v, _mm_add_ps(cam, cam));
    }
}

// Spawns a Flashlight (under the "EffectTree" g_1769bb0.field_110) for pOwner at pos.  The
// owner's draw control (if any) gets flags 0x8200 first.  The body of sub_04fa0f0, which the
// image also inlines into sub_04fa9b0.  INFERRED helper.
static inline void Unk_SpawnFlashlight(Process* pOwner, const Unk_Vec4& pos, U32 slot, bool b38, bool b39,
                                       bool b40, float f, const char* pEffect, const Unk_Vec4& color)
{
    if (void* pDc = sub_07e0050(pOwner))
        sub_0ad0930(pDc, 0x8200);
    Unk_FlashlightSpawnData data;
    data.field_39 = b39;
    data.field_38 = b38;
    Unk_ProcessHandleRec* ownerRec = NULL;
    U32 ownerId = 0;
    if (pOwner) {
        ownerRec = pOwner->m_pHandle;
        ownerId = pOwner->field_8c;
    }
    data.m_hOwner.m_pRec = ownerRec;
    data.m_hOwner.m_id = ownerId;
    data.m_slot = slot;
    data.field_28 = f;
    data.m_pEffect = pEffect ? pEffect : (b39 ? "flashlight-flare" : "flashlight-flare-beam");
    data.m_color = color;
    data.field_40 = b40;
    Unk_SpawnInfo_14ed1f0 info(0x32c0d5f1, g_1769bb0.field_110);   // "Flashlight"
    Locator loc(pos.m, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    info.field_28 = &data;
    info.field_20 = &loc;
    sub_0a80bb0(&info, NULL);
}

// @func 0x004fa0f0
// Callers: sub_04fa250, the script function attach-flashlight.
void sub_04fa0f0(Process* pOwner, Unk_Vec4 pos, U32 slot, bool b38, bool b39, bool b40,
                 float f, const char* pEffect, Unk_Vec4 color)
{
    Unk_SpawnFlashlight(pOwner, pos, slot, b38, b39, b40, f, pEffect, color);
}

// @func 0x004fa250
// Spawns an NdAttachableObject (under "SubAttachTree", spawn info +0x28 = pAttachData) and a
// flashlight on it: no effect name, color {1.2, 1.123, 0.887, 1}, +0x28 = 1.0.  Callers
// 0xbae90, 0x13ae80.
Process* sub_04fa250(void* pAttachData, Unk_Vec4 pos, U32 slot, bool b38, bool b40)
{
    Unk_SpawnInfo_14ed1f0 info(0x5969341b, g_1769bb0.field_108);   // "NdAttachableObject"
    info.field_28 = pAttachData;
    Process* p = sub_0a80bb0(&info, NULL);
    if (p)
        sub_04fa0f0(p, pos, slot, b38, false, b40, 1.0f, NULL,
                    Unk_Vec4(_mm_setr_ps(1.2f, 1.123f, 0.887f, 1.0f)));
    return p;
}

// Finds the Flashlight of a slot whose owner is pOwner (inlined in three functions).  An
// unresolvable owner compares as NULL.  INFERRED helper.
static inline Flashlight* Unk_FindFlashlight(Process* pOwner)
{
    for (U64 i = 0; i < 13; i++) {
        Process* p = Unk_ProcessFromHandle(g_15f3600[i].m_hFlashlight.m_pRec, g_15f3600[i].m_hFlashlight.m_id);
        if (p == NULL)
            continue;
        Flashlight* pLight = (Flashlight*)p;
        Process* pFound = Unk_ProcessFromHandle(pLight->m_hOwner.m_pRec, pLight->m_hOwner.m_id);
        if (pFound == pOwner)
            return pLight;
    }
    return NULL;
}

// @func 0x004fa340
// Light fov of pOwner's flashlight (script set-light-fov).
void sub_04fa340(Process* pOwner, float fov)
{
    Flashlight* pLight = Unk_FindFlashlight(pOwner);
    if (pLight)
        pLight->field_194 = fov;
}

// @func 0x004fa4a0
// Switches pOwner's flashlight on or off: records the state in the slot, plays the on / off
// sound (0x7e47877d on, only when pSoundObj has been in its state for at least 60 ticks;
// 0xa7d6089a off) when the state changes, and sends message 0x9a3f435 with animation
// parameters ("on" / 0x41c84248) to pOwner.  No callers found (table / script reference [I]).
void sub_04fa4a0(Process* pOwner, bool on, NdGameObject* pSoundObj)
{
    bool wasOn = false;
    for (U64 i = 0; i < 13; i++) {
        Process* p = Unk_ProcessFromHandle(g_15f3600[i].m_hFlashlight.m_pRec, g_15f3600[i].m_hFlashlight.m_id);
        if (p == NULL)
            continue;
        Flashlight* pLight = (Flashlight*)p;
        if (Unk_ProcessFromHandle(pLight->m_hOwner.m_pRec, pLight->m_hOwner.m_id) == pOwner) {
            wasOn = g_15f3600[(U32)i].field_52 != 0;
            g_15f3600[(U32)i].field_52 = on;
            break;
        }
    }

    Unk_SsAnimateParams params;
    if (on) {
        params.m_animId = 0x4c4901df;   // "on"
        if (!wasOn) {
            Unk_ProcessHandle h;
            if (pSoundObj) {
                if ((I32)(pSoundObj->field_b0->m_frame - pSoundObj->field_300) < 0x3c)
                    goto send;
                h.m_pRec = pSoundObj->m_pHandle;
                h.m_id = pSoundObj->field_8c;
            } else {
                h.m_pRec = NULL;
                h.m_id = 0;
            }
            alignas(16) U8 info[sizeof(Unk_SfxSpawnInfo)];
            sub_0702e10((Unk_SfxSpawnInfo*)info, g_15f3bb0, h, 0, 0x1ec37151, 2);
            sub_0a80bb0((Unk_SfxSpawnInfo*)info, NULL);
        }
    } else {
        params.m_animId = 0x41c84248;
        if (wasOn) {
            Unk_ProcessHandle h;
            if (pSoundObj) {
                h.m_pRec = pSoundObj->m_pHandle;
                h.m_id = pSoundObj->field_8c;
            } else {
                h.m_pRec = NULL;
                h.m_id = 0;
            }
            alignas(16) U8 info[sizeof(Unk_SfxSpawnInfo)];
            sub_0702e10((Unk_SfxSpawnInfo*)info, g_15f3bb4, h, 0, 0x1ec37151, 2);
            sub_0a80bb0((Unk_SfxSpawnInfo*)info, NULL);
        }
    }

send:
    Process* pSender = GetContextProcess();
    Unk_ProcessHandleRec* senderRec = NULL;
    U32 senderId = 0;
    if (pSender) {
        senderRec = pSender->m_pHandle;
        senderId = pSender->field_8c;
    }
    Unk_ProcessHandleRec* targetRec = NULL;
    U32 targetId = 0;
    if (pOwner) {
        targetRec = pOwner->m_pHandle;
        targetId = pOwner->field_8c;
    }
    Unk_BoxedValue p0, p1, p2, p3, ret;
    p0.m_type = 0xf;
    sub_0becb40((void**)&p0.m_value, &params);
    p1.m_type = 0;
    p2.m_type = 0;
    p3.m_type = 0;
    p1.m_value = 0;
    p2.m_value = 0;
    p3.m_value = 0;
    sub_0a71ca0(&ret, senderRec, senderId, 0x9a3f435, targetRec, targetId, &p0, &p1, &p2, &p3);
}

// @func 0x004fa7e0
// Kills pOwner's flashlight (script kill-flashlight).
void sub_04fa7e0(Process* pOwner)
{
    Flashlight* pLight = Unk_FindFlashlight(pOwner);
    if (pLight)
        sub_0a7f5b0(pLight);
}

// @func 0x004fa950
void FlashlightFaceForward(Process* pProc, bool faceForward)
{
    if (pProc == NULL)
        return;
    RECON_ASSERT(pProc->field_30 == 0x32c0d5f1, "pProc->IsType(StringId(0x32c0d5f1U))",
                 FLASHLIGHT_FILE, "FlashlightFaceForward", 0x26a);
    ((Flashlight*)pProc)->field_198 = faceForward;
}

// @func 0x004fa9b0
// The hand-held torch light: slot 2, effect "fire-torch-handheld", +0x40 set.  Caller
// sub_04faad0.  The image inlines sub_04fa0f0 here.
void sub_04fa9b0(Process* pOwner, Unk_Vec4 pos)
{
    Unk_SpawnFlashlight(pOwner, pos, 2, false, false, true, 0.0f, "fire-torch-handheld",
                Unk_Vec4(_mm_setr_ps(1.2f, 1.123f, 0.887f, 1.0f)));
}

// @func 0x004faad0
// Spawns an NdAttachableObject (under "AttachTree") with the torch light; marks slot 2 (+0x53).
// Caller 0x575250.
Process* sub_04faad0(void* pAttachData, Unk_Vec4 pos)
{
    Unk_SpawnInfo_14ed1f0 info(0x5969341b, g_1769bb0.field_f8);   // "NdAttachableObject"
    info.field_28 = pAttachData;
    Process* p = sub_0a80bb0(&info, NULL);
    if (p) {
        sub_04fa9b0(p, pos);
        g_15f3600[2].field_53 = 1;
    }
    return p;
}

// @func 0x004fabf0 sym=_ZN10FlashlightD0Ev

// @func 0x004fab80 sym=_ZN10FlashlightD2Ev
// The slot is released whether or not this flashlight took it (field_178 is not tested).
Flashlight::~Flashlight()
{
    sub_08ce0a0(g_16970f0, &field_168, false);
    field_168.m_p = NULL;
    field_168.m_gen = 0;
    g_15f3600[m_slot].field_51 = 0;
    g_15f3600[m_slot].field_52 = 0;
}

// @func 0x004fac70
// Init: fails with 0xcf60000 unless the owner is alive and has a draw control; kills a
// previous holder of the slot that is still alive, takes the slot when it is free.
I32 Flashlight::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    m_slot = 0;
    const Unk_FlashlightSpawnData* pData = (const Unk_FlashlightSpawnData*)pInfo->field_28;
    Process* pOwner = Unk_ProcessFromHandle(pData->m_hOwner.m_pRec, pData->m_hOwner.m_id);
    if (pOwner == NULL || sub_07e0050(pOwner) == NULL)
        return 0xcf60000;

    m_hOwner.m_id = pData->m_hOwner.m_id;
    m_hOwner.m_pRec = pData->m_hOwner.m_pRec;
    m_slot = pData->m_slot;
    field_17c = pData->field_24;
    field_180 = pData->field_28;
    m_pEffect = pData->m_pEffect;
    m_color = pData->m_color;
    field_178 = 0;
    field_160 = pData->field_39;
    field_190 = pData->field_38;
    field_198 = pData->field_40;
    sub_0a802f0(this, 0x32c0d5f1);   // "Flashlight"

    Unk_ProcessHandle& hPrev = g_15f3600[m_slot].m_hFlashlight;
    if (hPrev.m_pRec && hPrev.m_id && hPrev.m_pRec->m_pProcess && hPrev.m_pRec->m_pProcess->field_8c == hPrev.m_id)
        sub_0a7f5c0(hPrev.m_pRec, hPrev.m_id);
    if (!g_15f3600[m_slot].field_51) {
        g_15f3600[m_slot].field_51 = 1;
        g_15f3600[m_slot].m_hFlashlight.m_pRec = m_pHandle;
        g_15f3600[m_slot].m_hFlashlight.m_id = field_8c;
        field_178 = 1;
    } else {
        field_178 = 0;
    }
    g_15f3600[m_slot].field_52 = 0;
    g_15f3600[m_slot].field_53 = 0;
    g_15f3600[m_slot].field_50 = 0;

    field_d0 = *(const Unk_Vec4*)pInfo->field_20;   // spawn locator position
    field_168.m_p = NULL;
    field_168.m_gen = 0;
    field_e0 = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    field_f0 = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    field_110 = _mm_setzero_ps();
    field_120 = 0.0f;
    field_124 = 1.0f;
    field_128 = 0.0f;
    field_12c = 0.0f;
    field_130 = 1.0f;
    field_194 = 0.0f;
    sub_0a75080(&field_19c, 2.0f);
    return Process::vf_60(pInfo);
}

// @func 0x004faee0
void Flashlight::vf_70()
{
    vf_58();
}

// @func 0x004faf00 sym=_ZN10Flashlight6ActiveD0Ev

// @func 0x004faef0 sym=_ZN10Flashlight6ActiveD2Ev
Flashlight::Active::~Active()
{
}

// @func 0x004faf20
void Flashlight::Active::OnEvent(Unk_Event* pEvent)
{
    (void)pEvent;
}

// @func 0x004faf30
void Flashlight::Active::Update()
{
    sub_04faf40((Flashlight*)m_pOwner);
}

// @func 0x004fc050 sym=_GLOBAL__sub_I_flashlight.cpp
static void RegisterTypes()
{
    static const char kName[] = "Flashlight";
    g_15f3bb0 = 0x7e47877d;
    g_15f3bb4 = 0xa7d6089a;
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_15f3bb8, (void*)kName, id, Flashlight_Factory, 0x10000,
                StringToStringId("Process", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_15f3bb8, g_1520448);
    sub_001b9a0(&g_15f3c48, kName, "Active", Flashlight::Active::StateFactory,
                StringToStringId("Active", true), 6);
}
static struct Unk_Init518 { Unk_Init518() { RegisterTypes(); } } s_init518;
