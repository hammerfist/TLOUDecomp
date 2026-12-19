// t1ps4/src/game/player/flashlight.cpp (TU 518, 0x4f9fb0..0x4fc2a0, 22 functions).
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
// Active::Update delegates to 0x4faf40.
#include <stddef.h>
#include <stdint.h>
#include <xmmintrin.h>

#include "unk/static-init.h"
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
        // Q14: the particle reference is reset again here so that its stores follow the handle,
        // in member order as in the original (the member constructor's stores become dead).
        field_168 = Unk_ParticleRef();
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
    float             field_128;    // +0x128 [V] horizontal offset
    float             field_12c;    // +0x12c [V]
    float             field_130;    // +0x130 [V]
    U8                pad_134[0xc];
    Unk_Vec4          field_140;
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
    Unk_Vec4          field_1a0;
    U8                pad_1b0[0x10];  // sizeof 0x1c0 [V factory]
};

class Flashlight::Active : public Unk_ProcessStateObj
{
public:
    virtual ~Active();
    virtual void OnEvent(Unk_Event* pEvent);    // +0x10 empty
    virtual void Update();                      // +0x28
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);
};

#include "unk/player-flashlight-update.h"
void sub_04faf40(Flashlight* pFlashlight);

Unk_TypeRecord     g_15f3bb8;
Unk_StateRecord    g_15f3c48;
Unk_FlashlightSlot g_15f3600[13];
// Sound ids used when switching on / off.  Stored by the static initialiser 0x4fc050 and read
// with rip-relative loads.  INFERRED: external linkage here only so that the compiler keeps
// them as 32-bit variables (as internal globals clang narrows them to flags).
static Unk_StaticWord g_15f3bb0(0x7e47877d);
static Unk_StaticWord g_15f3bb4(0xa7d6089a);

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
void sub_04fa340(Process* pOwner, float fov, float /*unused*/)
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
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_15f3bb8, (void*)kName, id, Flashlight_Factory, 0x10000,
                StringToStringId("Process", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_15f3bb8, g_1520448);
    sub_001b9a0(&g_15f3c48, kName, "Active", Flashlight::Active::StateFactory,
                StringToStringId("Active", true), 6);
}
static struct Unk_Init518 { Unk_Init518() { RegisterTypes(); } } s_init518;

namespace {
struct LightAxes {
    __m128 right, up, forward;
    explicit LightAxes(__m128 q)
    {
        float x=q[0], y=q[1], z=q[2], w=q[3];
        auto a = _mm_setr_ps(-(y*y+z*z),x*y+w*z,x*z-w*y,x*y+w*z);
        auto b = _mm_setr_ps(x*y-w*z,-(x*x+z*z),y*z+w*x,-(x*x+z*z));
        auto c = _mm_setr_ps(x*z+w*y,y*z-w*x,-(x*x+y*y),y*z-w*x);
        right = a+a+_mm_setr_ps(1,0,0,0);
        up = b+b+_mm_setr_ps(0,1,0,0);
        forward = c+c+_mm_setr_ps(0,0,1,0);
    }
};
static __m128 lightDir(__m128 pos, __m128 axis)
{
    auto d = (pos + axis*_mm_set1_ps(10.f))-pos;
    return UnkV_NormalizeOr(d, UnkV_Dot3(d,d), _mm_setr_ps(0,0,1,0));
}
static __m128 lightCameraDir()
{
    return _mm_loadu_ps((float*)((U8*)g_172db10+0x260));
}
static __m128 lightRotate(__m128 q, __m128 v)
{
    auto shift = [](__m128 a) { return _mm_permute_ps(a, 9); };
    auto raw = shift(v)*q - v*shift(q);
    auto cross = shift(raw);
    auto delta = UnkV_Splat3(q)*cross + shift(q*shift(cross) - shift(q*raw));
    return v + (delta + delta);
}
static __m128 lightProduct(__m128 q, __m128 b)
{
    auto neg = _mm_setzero_ps()-q;
    auto x = _mm_shuffle_ps(q, neg, 0x1b);
    auto y = _mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(_mm_blend_ps(neg,q,9)),1));
    auto z = _mm_permute_ps(_mm_blend_ps(neg,q,10),0xb1);
    return ((UnkV_Splat3(b)*q + UnkV_Splat0(b)*x) + UnkV_Splat1(b)*y) + UnkV_Splat2(b)*z;
}
}

// @func 0x004faf40
void sub_04faf40(Flashlight* f)
{
    auto owner = [f]() {return (NdGameObject*)Unk_ProcessFromHandle(f->m_hOwner.m_pRec,f->m_hOwner.m_id);};
    if (!owner()) return f->vf_50();
    auto& slot = g_15f3600[f->m_slot];
    if (!slot.field_52) {
        sub_08ce0a0(g_16970f0, &f->field_168, false);
        f->field_168 = Unk_ParticleRef();
        return;
    }
    if (!f->field_178) {
        if (slot.field_51) return;
        slot.field_51 = 1;
        slot.m_hFlashlight.m_pRec = f->m_pHandle;
        slot.m_hFlashlight.m_id = f->field_8c;
        f->field_178 = 1;
    }
    slot.field_54 = f->field_198;
    float dt = GetProcessDeltaTime(), t = dt*15.f;
    auto decay = _mm_set1_ps(1.f/(1.f+t+t*(t*.48f)+t*(t*(t*.235f))));
    auto change = f->field_e0.m-f->field_f0.m;
    auto step = _mm_set1_ps(dt)*(f->field_110.m+change*_mm_set1_ps(15.f));
    f->field_110.m = (f->field_110.m-step*_mm_set1_ps(15.f))*decay;
    f->field_e0.m = f->field_f0.m+(change+step)*decay;
    const auto z = _mm_setr_ps(0,0,1,0);
    f->field_f0.m = z;

    Locator joint = GetLocator(sub_07e05f0(owner()), U8(f->field_17c));
    if (f->field_160) {
        auto* joints = (Unk_AnimDataSub28*)sub_09f88d0(sub_07dcc00(owner()));
        auto* root = sub_09f6a80(joints, 0u);
        joint.m_pos = root[0];
        joint.m_rot = root[1];
    }
    Locator loc;
    loc.m_pos.m = joint.m_pos.m + lightRotate(joint.m_rot.m, f->field_d0.m);
    auto local = sub_0c6e230(_mm_setr_ps(0,-1,0,0), z, true);
    loc.m_rot.m = lightProduct(joint.m_rot.m, local.m);
    if (f->m_slot == 2 && sub_0a750e0(&f->field_19c)) {
        auto d = loc.m_pos.m - f->field_1a0.m;
        float length = UnkV_SafeSqrt(UnkV_Dot3(d,d))[0];
        if (length/GetProcessDeltaTime() > 4.5f) {
            alignas(16) U8 info[sizeof(Unk_SfxSpawnInfo)];
            sub_0702e10((Unk_SfxSpawnInfo*)info, 0xf3ade411, f->m_hOwner, 0, 0, 1);
            sub_0a80bb0((Unk_SfxSpawnInfo*)info, nullptr);
            sub_0a75080(&f->field_19c, 2.f);
        }
    }
    f->field_1a0 = loc.m_pos;
    auto& particle = f->field_168;
    if (particle.m_p && particle.m_gen) {
        auto* record = *(U32**)particle.m_p;
        if (record && *record == particle.m_gen)
            sub_08cf040(g_16970f0, &particle, loc.m_pos, loc.m_rot);
        else particle = Unk_ParticleRef();
    } else if (*f->m_pEffect) {
        BoundFrame frame(loc, Unk_Binding());
        particle = sub_08cffe0(g_16970f0, &frame, StringToStringId(f->m_pEffect, true),
                               nullptr, 0, FLASHLIGHT_FILE, 237);
    }
    auto& light = (Unk_FlashlightSlotLight&)g_15f3600[f->m_slot];
    float oldFov = light.m_34;
    auto* config = (const Unk_LightDefaults*)LookupPointer(0xaaa75656);
    __builtin_memcpy(light.m_20, config->rgb, 12);
    light.m_20[3] = 0;
    slot.field_51 = slot.field_52;
    light.m_30 = 0;
    light.m_34 = f->field_194 > 0 ? f->field_194 : config->fov;
    light.m_38 = light.m_34*config->ratio;
    light.m_3c = config->radius;
    light.m_58 = config->field_30;
    light.m_5c = config->field_34;
    light.m_60 = config->field_38;
    auto pos = loc.m_pos.m;
    LightAxes axes(joint.m_rot.m);
    if (I32(f->m_slot) > 0) {
        auto v = f->field_e0.m;
        auto d = axes.right*UnkV_Splat0(v) + axes.up*UnkV_Splat1(v) + axes.forward*UnkV_Splat2(v);
        d *= UnkV_RsqrtNR(UnkV_Dot3(d,d));
        slot.field_10.m = d;
        slot.field_00.m = pos + _mm_set1_ps(f->field_180)*(d*_mm_setzero_ps());
        return;
    }
    if (!sub_04ab0c0(0)) {
        slot.field_10.m = z;
        slot.field_00.m = _mm_setzero_ps();
        return;
    }
    auto dir = lightDir(pos, f->field_198 ? axes.forward : lightCameraDir());
    const Unk_LightOffset* offset = nullptr;
    if (!f->field_190) {
        f->field_140.m = LightAxes(sub_04ab0c0(0)->m_boundFrame.GetLocatorWs().m_rot.m).forward;
        dir = UnkV_NormalizeOr(dir, UnkV_Dot3(dir,dir), z);
        auto* base = (const Unk_LightOffset*)LookupPointerOrDefault(0x626c47d3, nullptr);
        if (base) {
            light.m_34 = base->fov;
            light.m_38 = base->fov * config->ratio;
        }
    } else if (!f->field_160) {
        offset = (const Unk_LightOffset*)LookupPointerOrDefault(0x626c47d3, nullptr);
        auto* context = (const Unk_CameraConfig*)g_158a9b0;
        if (sub_028c7d0(0, &context) && g_158a9a4[0])
            offset = (const Unk_LightOffset*)LookupPointerOrDefault(0x9868674f, nullptr);
    }
    if (offset) {
        if (offset->xy) {
            f->field_130 = 8;
            f->field_128 = sub_0bf7870((Unk_SpringTracker*)&f->field_12c, f->field_128,
                                       offset->xy[0], GetProcessDeltaTime());
            LightAxes camera(g_172db10[0].m_loc.m_rot.m);
            auto shift = camera.right*_mm_set1_ps(f->field_128) + camera.up*_mm_set1_ps(offset->xy[1]);
            if (auto* p = GetPlayer(0)) {
                U8 index = 0xff;
                if (sub_0a053b0(sub_07e05f0(p), &index, 0x1ec37151)) {
                    auto point = GetLocator(sub_07e05f0(p), index);
                    pos = _mm_blend_ps(pos, point.m_pos.m, 13);
                }
            }
            pos += shift;
            dir = lightDir(pos, lightCameraDir());
        }
        f->field_124 = 8;
        auto* spring = (Unk_SpringTracker*)&f->field_120;
        light.m_34 = sub_0bf7870(spring, oldFov, offset->fov, GetProcessDeltaTime());
        light.m_38 = sub_0bf7870(spring, oldFov, offset->fov, GetProcessDeltaTime()) * config->ratio;
    } else {
        f->field_120 = f->field_128 = f->field_12c = 0;
        f->field_124 = f->field_130 = 1;
    }
    if (f->field_160) {
        light.m_30 = 0;
        dir = axes.forward;
    }
    slot.field_10.m = dir;
    slot.field_00.m = pos-(dir+dir);
}
