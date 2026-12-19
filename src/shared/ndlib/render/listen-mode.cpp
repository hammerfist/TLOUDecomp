// shared/src/ndlib/render/listen-mode.cpp (TU 1235, 0xa9cdd0..0xa9fef8, 37 functions).
// Reconstruction by render-10.  Path from the assert file string at 0x116ae6d
// (unique-cpp-path-string).
//
// Listen mode: the object g_178c858 (Unk_ListenMode, unk/render.h) keeps a per-screen enable
// flag and fade, the two 0x68-byte settings blocks loaded from the settings lookup 0x24655172,
// the instance lists collected for the listen-mode render passes, and the handles of one
// ListenModeSettingsController process per screen.  Enable spawns (or reuses) the controller and
// sets its fade rate to +1 per second; Disable sets -3 per second.  Each frame the controller's
// Active state integrates the fade, pushes the screen's settings as process settings weighted by
// the fade (settings.cpp 'AddProcessSetting'), writes the fade back to the listen mode and kills
// itself when it has faded out; its OnKillProcess clears the enable flag (DisableInternal).
//
// Render passes 0xa9db50, 0xa9e830, 0xa9ea60, 0xa9ed50 reconstructed by render-31 (all MISMATCH
// with clang 3.8.1; the cb-block arrays passed to sub_0b63030 carry one UNRESOLVED unwritten word).
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"          // Unk_c6acc0_out, sub_0c6acc0, g_1524a70, sub_0c84610, sub_0c84a70
#include "unk/process.h"          // Process, Unk_ProcessFromHandle, Unk_SpawnInfo_14ed1f0, g_1769bb0
#include "unk/game-object.h"      // Unk_ProcessStateObj, sub_001b9a0, sub_0a802a0, Unk_ParticleRef, NdGameObject
#include "unk/ndlib-util.h"       // sub_09b1f00, StringToStringId, Unk_TypeRecord
#include "unk/script.h"           // LookupPointerOrDefault
#include "unk/foreground.h"       // Unk_FgInstance
#include "unk/sfx-process.h"      // g_1622210
#include "unk/render.h"
#include "unk/ndlib-fx.h"         // ClearRenderSurface, sub_0b309c0, sub_0abeb80, sub_0b90ea0 (render-31)
#include "unk/ndlib-gui.h"        // sub_0b63030 (render-31)
#include "unk/level.h"            // g_181a770 (render-31)

// Placement new (no <new> on the include path; same form as vox-process.cpp).
inline void* operator new(size_t, void* p) noexcept { return p; }

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/listen-mode.cpp";

static const uint32_t kNumScreens = 2;   // [N 'screenIndex < kNumScreens'], value [V cmp 2]

// @func 0x00a9cdd0 sym=_ZL11sub_0a9cdd0PcmPKcz
// @func 0x00a9ce90 sym=_ZL11sub_0a9ce90PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a9cdd0, sub_0a9ce90)

// ---------------------------------------------------------------------------------------------
// Inline helpers
// ---------------------------------------------------------------------------------------------

// ndjob::IsGameFrameJob() [N assert text]: bit 6 of the job-info word +0x38 [V 0xa9d1a5].
static inline bool IsGameFrameJob()
{
    Unk_c6acc0_out info;
    return sub_0c6acc0(&info) && (info.m_flags & 0x40);
}

// ndjob::IsRenderFrameJob(): sign bit of the same byte [V 0xa9d608].
static inline bool IsRenderFrameJob()
{
    Unk_c6acc0_out info;
    return sub_0c6acc0(&info) && info.field_38 < 0;
}

// vminss / vmaxss operand order of the original (first operand returned unless the test holds).
static inline float MinF(float a, float b) { return a < b ? a : b; }
static inline float MaxF(float a, float b) { return a > b ? a : b; }

// ---------------------------------------------------------------------------------------------
// ListenModeSettingsController (type record g_179c978, parent "Process", vtable vt_14ef140,
// sizeof 0x100).  File-local: no other TU touches the class.  Member names [I] unless noted.
// ---------------------------------------------------------------------------------------------

// Spawn parameters, passed through the spawn info +0x28 [V 0xa9d2f4..0xa9d356, 0xa9f386].
struct Unk_ListenModeSpawnParams
{
    uint32_t                      m_screen;     // +0x00
    uint32_t                      m_priority;   // +0x04 [V] 0xa0
    Unk_ListenMode*               m_pOwner;     // +0x08
    const Unk_ListenModeSettings* m_pSettings;  // +0x10
};

class ListenModeSettingsController : public Process
{
public:
    ListenModeSettingsController() : m_lastFrame(0) {}
    virtual ~ListenModeSettingsController();               // 0xa9f310 / D0 0xa9f320 [N]
    virtual void vf_58();                                  // 0xa9d030 request state "Active"
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);       // 0xa9f340 Init
    virtual void vf_158();                                 // 0xa9f440 OnKillProcess

    void UpdateFade();
    void sub_0a9f600(float fade);

    float                         m_fade;       // +0xc8 [V] 0..1
    float                         m_fadeRate;   // +0xcc [V] per second: 1.0 (Set), -3.0 (Unset)
    uint32_t                      m_screen;     // +0xd0 [V]
    uint32_t                      m_priority;   // +0xd4 [V] 'inPriority' of AddProcessSetting [N callee assert]
    I32                           m_lastFrame;  // +0xd8 [V] clock ticks (1/300 s) of the last update
    uint32_t                      pad_dc;
    Unk_ListenMode*               m_pOwner;     // +0xe0 [V]
    const Unk_ListenModeSettings* m_pSettings;  // +0xe8 [V]
    uint8_t                       pad_f0[0x10];

    class Active;
};
static_assert(sizeof(ListenModeSettingsController) == 0x100, "ListenModeSettingsController size");

// State "Active" (record g_179ca08, priority 6, vtable vt_14ef2d0).
class ListenModeSettingsController::Active : public Unk_ProcessStateObj
{
public:
    virtual ~Active();          // 0xa9f520 / D0 0xa9f530 [N]
    virtual void Update();      // 0xa9f550 (slot +0x28)
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0xa9d000 [N]
};

Unk_TypeRecord  g_179c978;   // "ListenModeSettingsController"
Unk_StateRecord g_179ca08;   // ListenModeSettingsController "Active"

// The listen-mode object (declared uint8_t[] in unk/render.h); constructed by the static
// initialiser below.  INFERRED: storage form.
__attribute__((aligned(16))) uint8_t g_178c858[sizeof(Unk_ListenMode)];

// Settings targets of one screen: g_1a85e50 + screen * 0x1110 [V 0xa9f65f].
static inline float* SettingF(uint32_t screen, uint32_t offset)
{
    return (float*)(g_1a85e50 + screen * 0x1110 + offset);
}
static inline int32_t* SettingI(uint32_t screen, uint32_t offset)
{
    return (int32_t*)(g_1a85e50 + screen * 0x1110 + offset);
}

// @func 0x00a9cfb0 sym=_ZL40ListenModeSettingsController_TypeFactoryPvS_
// Name: DB 'ListenModeSettingsController::$TypeFactory' [string-evidence].
__attribute__((used)) static void* ListenModeSettingsController_TypeFactory(void* a, void* pMem)
{
    (void)a;
    if (pMem == NULL)
        pMem = operator new(0x100);
    return new (pMem) ListenModeSettingsController;
}

// @func 0x00a9d000
// Name: DB 'ListenModeSettingsController::Active::$StateFactory' [string-evidence].
Unk_ProcessStateObj* ListenModeSettingsController::Active::StateFactory(const Unk_StateRecord* pRecord,
                                                                         void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x00a9d030
void ListenModeSettingsController::vf_58()
{
    sub_0a802a0(this, &g_179ca08);
}

// ---------------------------------------------------------------------------------------------
// Unk_ListenMode
// ---------------------------------------------------------------------------------------------

// @func 0x00a9d040 sym=_ZN14Unk_ListenModeC2Ev
Unk_ListenMode::Unk_ListenMode()
{
    for (uint32_t i = 0; i < kNumScreens; ++i) {
        m_controllers[i].m_pRec = NULL;
        m_controllers[i].m_id = 0;
    }
    for (uint32_t i = 0; i < kNumScreens; ++i) {
        m_enabled[i] = false;
        m_fade[i] = 1.0f;
        memset(&m_settings[i], 0, sizeof(m_settings[i]));
    }
}

// @func 0x00a9d0c0
// Loads the settings block 0x24655172 into both screens (called by GameInitInternal).
void Unk_ListenMode::sub_0a9d0c0()
{
    const Unk_ListenModeSettings* pSettings =
        (const Unk_ListenModeSettings*)LookupPointerOrDefault(0x24655172, NULL);
    if (pSettings) {
        for (uint32_t i = 0; i < kNumScreens; ++i) {
            m_enabled[i] = false;
            m_fade[i] = 1.0f;
            m_settings[i] = *pSettings;
        }
    } else {
        sub_0c84610(6);
        // The '%s' argument is "" (0x116aec2) in this build.  INFERRED: a debug-only string id
        // lookup compiled out.
        sub_0c84a70("Couldn't find listen mode settings '%s'\n", "");
        for (uint32_t i = 0; i < kNumScreens; ++i) {
            m_enabled[i] = false;
            m_fade[i] = 1.0f;
        }
    }
}

// @func 0x00a9d180
// Name: 'Enable' [string-evidence: __FUNCTION__ of its assert].
void Unk_ListenMode::Enable(uint32_t screen)
{
    RECON_ASSERT(IsGameFrameJob(), "ndjob::IsGameFrameJob()", s_file, "Enable", 0x151);
    if (!m_enabled[screen])
        m_enabled[screen] = true;
    SetListenModeRenderSettings(screen);
}

// @func 0x00a9d210
// Finds or spawns the screen's controller and fades it in.
void Unk_ListenMode::SetListenModeRenderSettings(uint32_t screenIndex)
{
    RECON_ASSERT(screenIndex < kNumScreens, "screenIndex < kNumScreens", s_file,
                 "SetListenModeRenderSettings", 0x179);
    Unk_ProcessHandle& h = m_controllers[screenIndex];
    ListenModeSettingsController* controller =
        (ListenModeSettingsController*)Unk_ProcessFromHandle(h.m_pRec, h.m_id);
    if (controller == NULL) {
        Unk_ListenModeSpawnParams params;
        params.m_screen = screenIndex;
        params.m_priority = 0xa0;
        params.m_pOwner = this;
        params.m_pSettings = &m_settings[screenIndex];

        Unk_SpawnInfo_14ed1f0 info(0xe4edef29u);
        info.field_10 = g_1769bb0.field_f0;   // parent: "ScriptTree"
        info.field_28 = &params;
        Process* pProcess = sub_0a80bb0(&info, NULL);   // SpawnProcess
        if (pProcess) {
            h.m_pRec = pProcess->m_pHandle;
            h.m_id = pProcess->field_8c;
            controller = (ListenModeSettingsController*)Unk_ProcessFromHandle(h.m_pRec, h.m_id);
        } else {
            h.m_pRec = NULL;
            h.m_id = 0;
        }
    }
    // Original bug: controller is NULL when the spawn failed; the store goes to address 0xcc
    // [V 0xa9d406, r14 = 0 on that path].
    controller->m_fadeRate = 1.0f;
}

// @func 0x00a9d430
void Unk_ListenMode::Disable(uint32_t screen)
{
    RECON_ASSERT(IsGameFrameJob(), "ndjob::IsGameFrameJob()", s_file, "Disable", 0x160);
    if (m_enabled[screen])
        UnsetListenModeRenderSettings(screen);
}

// @func 0x00a9d4b0
// Fades the screen's controller out (it kills itself at 0).
void Unk_ListenMode::UnsetListenModeRenderSettings(uint32_t screenIndex)
{
    RECON_ASSERT(screenIndex < kNumScreens, "screenIndex < kNumScreens", s_file,
                 "UnsetListenModeRenderSettings", 0x193);
    Unk_ProcessHandle& h = m_controllers[screenIndex];
    ListenModeSettingsController* controller =
        (ListenModeSettingsController*)Unk_ProcessFromHandle(h.m_pRec, h.m_id);
    RECON_ASSERTF(controller, "controller", s_file, "UnsetListenModeRenderSettings", 0x198,
                  "Trying to unset listen mode settings but they haven't been set!");
    // On the failed path this is a store through NULL; the compiler emitted ud2 [V 0xa9d5d0].
    controller->m_fadeRate = -3.0f;
}

// @func 0x00a9d5e0
// Enable flag of a screen: the render-frame copy (sub_09b1f00() +0x174) inside a render-frame
// job, the game copy otherwise.
bool Unk_ListenMode::sub_0a9d5e0(uint32_t screen) const
{
    const bool isRender = IsRenderFrameJob();
    const size_t index = screen;
    const bool* pFlag;
    if (isRender)
        pFlag = (const bool*)(sub_09b1f00() + 0x174) + index;
    else
        pFlag = (const bool*)&m_enabled[index];
    return *pFlag;
}

// @func 0x00a9d630
// Name: 'DisableInternal' [string-evidence: __FUNCTION__ of its assert; also inlined in 0xa9f440].
void Unk_ListenMode::DisableInternal(uint32_t screen)
{
    RECON_ASSERT(IsGameFrameJob(), "ndjob::IsGameFrameJob()", s_file, "DisableInternal", 0x173);
    m_enabled[screen] = false;
}

// @func 0x00a9d6a0
// Spawns the effect *pEffect at (pos, rot) when listen mode is enabled on either screen, and
// sets its parameter 0x67379a61 to 1.0.  Roles [I].
Unk_ParticleRef Unk_ListenMode::sub_0a9d6a0(const Unk_Vec4& pos, const Unk_Vec4& rot,
                                            const uint32_t* pEffect)
{
    if (!sub_0a9d5e0(0) && !sub_0a9d5e0(1))
        return Unk_ParticleRef();
    Unk_Binding binding;
    BoundFrame frame(pos, rot, binding);
    Unk_ParticleRef ref = sub_08cffe0(g_16970f0, &frame, *pEffect, NULL, 0, s_file, 0x1a4);
    sub_08ce1a0(g_16970f0, &ref, 0x67379a61, 1.0f);
    return ref;
}

// Effect control of a process (NdGameObject::field_160, unk/game-object.h).
static inline void* EffectControlOf(Process* p)
{
    return ((NdGameObject*)p)->field_160;
}

// @func 0x00a9d7d0
// Spawns an effect on the process's effect control (NdGameObject::field_160): a 0x1b0-byte
// request built by sub_07b8050 (TU 794) is filled, passed to slot +0x40, and the result of slot
// +0x60 is returned.  The request layout is private to TU 794: only the words stored here are
// written, by offset.  UNRESOLVED: the request type and the meaning of its constants.
Unk_ParticleRef sub_0a9d7d0(void* pListenMode, Process* p, const uint32_t* pA, const uint32_t* pB)
{
    (void)pListenMode;
    if (EffectControlOf(p) == NULL)
        return Unk_ParticleRef();

    __attribute__((aligned(16))) uint8_t request[0x1b0];
    sub_07b8050(request);
    *(uint32_t*)(request + 0x04) = 0x68a84033;
    *(uint32_t*)(request + 0x08) = *pB;
    *(Unk_ProcessHandleRec**)(request + 0x20) = p->m_pHandle;
    *(uint32_t*)(request + 0x28) = p->field_8c;
    *(uint16_t*)(request + 0x58) = 0x101;
    *(uint32_t*)(request + 0x68) = *pA;
    *(uint32_t*)(request + 0x70) = 0x19d64d2a;
    *(uint32_t*)(request + 0x90) = 2;
    *(uint32_t*)(request + 0x94) = 2;
    _mm_storeu_ps((float*)(request + 0xa0), _mm_setzero_ps());
    _mm_storeu_ps((float*)(request + 0xb0), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    *(uint32_t*)(request + 0xd4) = 1;
    *(Process**)(request + 0x170) = p;

    typedef void (*Fn40)(void*, void*);
    typedef Unk_ParticleRef (*Fn60)(void*);
    void* pCtrl = EffectControlOf(p);
    ((Fn40)(*(void***)pCtrl)[0x40 / 8])(pCtrl, request);
    pCtrl = EffectControlOf(p);
    return ((Fn60)(*(void***)pCtrl)[0x60 / 8])(pCtrl);
}

// @func 0x00a9d8c0
void Unk_ListenMode::sub_0a9d8c0(const Unk_ListenModeSettings* pSettings, uint32_t screen)
{
    m_settings[screen] = *pSettings;
}

// Instance filter of the listen-mode lists (vtable vt_14ef318, one slot).  Built on the stack
// by 0xa9d8f0 / 0xa9d9d0 only; file-local.  Names [I].
class Unk_ListenModeFilter : public Unk_FgInstanceFilter
{
public:
    Unk_ListenModeFilter(float maxDist, bool second, const Unk_FgInstanceList* pCandidates)
        : m_maxDist(maxDist), m_second(second), m_pCandidates(pCandidates) {}
    virtual void Filter(Unk_FgInstanceList* pOut, uint32_t a, uint32_t b, const Unk_Vec4f* pPos);

    float                     m_maxDist;      // +0x08 [V]
    bool                      m_second;       // +0x0c [V]
    const Unk_FgInstanceList* m_pCandidates;  // +0x10 [V]
};

// Instance bytes read through sub_0afb770 (game or per-frame copy).  [V] offsets; roles [I]:
// +0x04 max-distance multiplier in percent (SetInstanceMaxDistanceMultiplier), +0xdc flag,
// +0xdd listen-mode visibility (SetInstanceVisibility).
static inline const uint8_t* InstData(Unk_FgInstance* pInst)
{
    return (const uint8_t*)sub_0afb770(pInst);
}

// @func 0x00a9fc00
// Appends the candidates that are listen-mode visible, within m_maxDist * multiplier / 100 of
// pPos (bounding sphere at sub_0afb7f0() +0xb0) unless the multiplier is 100, and pass a test on
// sub_0afc2e0() (y for the second list, x or the +0xdc flag for the first).
void Unk_ListenModeFilter::Filter(Unk_FgInstanceList* pOut, uint32_t a, uint32_t b, const Unk_Vec4f* pPos)
{
    (void)a;
    (void)b;
    for (uint32_t i = 0; i < m_pCandidates->m_count; ++i) {
        Unk_FgInstance* pInst = m_pCandidates->m_items[i];
        if (!InstData(pInst)[0xdd])
            continue;
        if (InstData(pInst)[0xdc] && m_second)
            continue;
        if (*(const uint32_t*)(InstData(pInst) + 4) != 100) {
            __m128 sphere = _mm_loadu_ps((const float*)(sub_0afb7f0(pInst) + 0xb0));
            float mult = (float)*(const uint32_t*)(InstData(pInst) + 4);
            __m128 r = _mm_mul_ps(_mm_mul_ps(_mm_set1_ps(mult), _mm_set1_ps(m_maxDist)),
                                  UnkV_RecipNR(_mm_set1_ps(100.0f)));
            r = _mm_add_ps(UnkV_Splat3(sphere), r);
            __m128 d = _mm_sub_ps(UnkR_Load(*pPos), sphere);
            if (_mm_movemask_ps(_mm_cmplt_ps(_mm_mul_ps(r, r), UnkV_Dot3(d, d))) == 0xf)
                continue;
        }
        Unk_Vec4 v = sub_0afc2e0(pInst);
        if (m_second) {
            if (0.01f >= _mm_cvtss_f32(_mm_movehdup_ps(v.m)))
                continue;
        } else {
            if (!(0.01f < _mm_cvtss_f32(v.m)) && !InstData(pInst)[0xdc])
                continue;
        }
        pOut->m_items[pOut->m_count] = pInst;
        pOut->m_count++;
    }
}

// @func 0x00a9d8f0
// Fills m_lists[screen] and m_lists2[screen] from the candidates seen from the view's camera.
void Unk_ListenMode::sub_0a9d8f0(const Unk_FgInstanceList* pCandidates, const Unk_RenderViewCtx* pView,
                                 uint32_t screen)
{
    const Unk_RenderCamera* pCam = sub_0abb180(pView);
    float maxDist = MaxF(m_settings[screen].m_08, m_settings[screen].m_00);
    Unk_ListenModeFilter filter(maxDist, false, pCandidates);
    Unk_ListenModeFilter filter2(maxDist, true, pCandidates);
    sub_0acd190(&m_lists[screen], &filter, screen, *(const uint32_t*)(sub_0abb190(pView) + 0x50),
                &pCam->m_230);
    sub_0acd190(&m_lists2[screen], &filter2, screen, *(const uint32_t*)(sub_0abb190(pView) + 0x50),
                &pCam->m_230);
}

// @func 0x00a9d9d0
void Unk_ListenMode::sub_0a9d9d0(const Unk_FgInstanceList* pCandidates, const Unk_RenderViewCtx* pView,
                                 uint32_t screen)
{
    const uint8_t* pFrame = sub_09b1f00();
    if (pFrame && pFrame[0x174 + screen])
        sub_0a9d8f0(pCandidates, pView, screen);
}

// @func 0x00a9dac0
// Runs the listen-mode render passes of a screen when its render-frame flag is set.  Argument
// roles [I]; the only caller (0xa94568) passes the context twice and the const-buffer pools
// g_1a74310 / g_1a74350 / g_1a75650.
void Unk_ListenMode::sub_0a9dac0(Unk_GfxContext* pCtx, void* a2, void* a3, const uint8_t* pFrame, void* a5,
                                 void* s0, void* s1, void* s2, void* s3, void* s4, void* s5, void* s6,
                                 uint32_t screen)
{
    (void)s6;   // [V] stack argument +0x40 is not read
    if (pFrame && pFrame[0x174 + screen]) {
        sub_0a9db50(this, pCtx, a2, a3, pFrame, a5, s0, s1, s2, s3, s4, s5, screen);
        // UNRESOLVED: rdi and rcx are not set up for this call (the callee does not read them,
        // 0xa9db2e); `this` and a3 are placeholders.
        sub_0a9e830(this, pCtx, a5, a3, s1, s5);
    }
}

// ---------------------------------------------------------------------------------------------
// Render passes (render-31).  File-local overlays, used only by the passes below:
// ---------------------------------------------------------------------------------------------
// Constant-buffer view of the eight-view list built by sub_0b63b20 (0x18 bytes; the layout
// scene-rendering.cpp's Unk_CbViewSrc also uses) [V 0xa9e925..0xa9e979].
struct Unk_LmCbView
{
    uint32_t m_00;
    uint8_t  pad_04[4];
    uint64_t m_08;
    uint32_t m_10;
    uint8_t  pad_14[4];
};
// Job buffers of the caller (render-mgr.cpp's file-local Rm_JobBuffers: +0x08 stack word 9,
// +0x28 camera, +0x30, +0x48 of sub_0ab33a0) [V 0xa9ec8d..0xa9ec9d].
struct Unk_LmJobBuffers
{
    uint8_t                 pad_00[8];
    void*                   m_08;
    uint8_t                 pad_10[0x18];
    const Unk_RenderCamera* m_28;
    void*                   m_30;
    uint8_t                 pad_38[0x10];
    void*                   m_48;
};
// Draw list constructed by sub_0abbea0 (TU 1252) and passed to sub_0ab33a0; fields written by
// the constructor end at +0x148c [V 0xabbee6..0xabbef1].  Size from the stack frame [I].
struct __attribute__((aligned(32))) Unk_LmDrawList
{
    uint8_t m_bytes[0x1490];
};

// Resolves the colour targets of a render-target set (sub_0b309c0 for each non-NULL target).
static inline void LmResolveSet(Unk_GfxContext* pCtx, const Unk_RtSet& set)
{
    for (uint32_t i = 0; i < set.m_count; i++) {
        if (set.m_targets[i])
            sub_0b309c0(pCtx, set.m_targets[i]->m_surfaces, i, 0);
    }
}

// Binds target set `setId`, puts the view of colour target `srcColor` in texture slot 0 and draws
// a full-screen quad with shader `shader` [V 0xa9e043..0xa9e0ac].
static inline void LmQuadPass(Unk_GfxContext* pCtx, uint32_t setId, uint32_t srcColor, uint32_t shader,
                              void** ppTex)
{
    Unk_RenderTargetMgr* pMgr = (Unk_RenderTargetMgr*)g_17a1290;
    sub_0abd6e0(g_17a1290, pCtx, setId, 0, 0, false);
    *ppTex = pMgr->m_colors[srcColor].m_view;
    SetPsTextures(pCtx, 0, 1, ppTex);
    sub_0b90ea0(g_1a79368, pCtx, shader, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
}

// Vertex constant buffer 1: (1 / width, 1 / height) of a colour target (1 when the size is 0)
// [V 0xa9df45..0xa9e03e].
static inline void LmSetTexelSize(Unk_GfxContext* pCtx, const Unk_RtColorTarget& t, void** ppGpu, void** ppCb)
{
    void* alloc = *(void**)(g_1a75f30 + 0x540);
    float* p = (float*)sub_0b436b0(&alloc, 0x10, ppGpu);
    p[0] = t.m_width ? 1.0f / (float)t.m_width : 1.0f;
    p[1] = t.m_height ? 1.0f / (float)t.m_height : 1.0f;
    void* alloc2 = *(void**)(g_1a75f30 + 0x538);
    sub_0b437d0(&alloc2, pCtx, p, 0x10);
    *ppCb = *ppGpu;
    SetVsConstantBuffers(pCtx, 1, 1, ppCb);
}

// @func 0x00a9db50
// First listen-mode pass of a screen (caller sub_0a9dac0): binds set 0x7f, clears its colour
// targets (black) and its depth (sub_0b30fa0, 1.0), refreshes the constant buffers like
// sub_0a9ed50 (parameters of screen 0 with the first range), draws m_lists[screen] with
// sub_0ab33a0 (pass 0x11, mode 3) and resolves set 0x7f.  Then a chain of full-screen passes:
// sets 0x80, 0x81, 0x8a from colour targets 128..130 (shaders 0xab, 0xac, 0xad) with the
// texel size of target 129, and sets 0x82..0x89 from targets 128 and 131..137 (shaders 0xaa,
// 0xaa, then 0xae / 0xaf alternating) with the texel size of target 132; every set but 0x8a and
// 0x89 is resolved after its pass.  Argument roles [I].
void sub_0a9db50(Unk_ListenMode* pThis, Unk_GfxContext* pCtx, void* a2, void* a3, const uint8_t* pFrame,
                 void* a5, void* s0, void* s1, void* s2, void* s3, void* s4, void* s5, uint32_t screen)
{
    Unk_GfxContext* pCtx2 = (Unk_GfxContext*)a2;
    void* b = a5;
    Unk_RenderTargetMgr* pMgr = (Unk_RenderTargetMgr*)g_17a1290;
    sub_0abd6e0(g_17a1290, pCtx, 0x7f, 0, 0, false);
    Unk_Vec4f black;
    UnkR_Store(black, _mm_setzero_ps());
    for (uint32_t i = 0; i < pMgr->m_sets[0x7f].m_count; i++)
        ClearRenderSurface(pCtx, pMgr->m_sets[0x7f].m_targets[i]->m_surfaces, &black, g_181a770[0x74c], i);
    sub_0b30fa0(pCtx, pMgr->m_sets[0x7f].m_depth->m_surfaces, 3, 0, 1, 1.0f);

    const Unk_LmJobBuffers* pBuf = (const Unk_LmJobBuffers*)a3;
    {
        uint8_t unwritten[0x20];   // UNRESOLVED: block 4 points at a local the image never writes
        const void* blocks[6] = { pBuf->m_30, s2, s3, s4, unwritten, NULL };
        sub_0b63030((uint8_t*)s0, pCtx, blocks, NULL, true);
    }
    sub_0b63aa0((Unk_CBufferPool*)b, 0x67503478);
    const Unk_ListenMode* pLm = (const Unk_ListenMode*)g_178c858;
    Unk_Vec4 params[2] = { pLm->sub_0a9f0f0(), pLm->sub_0a9f130(0, false) };
    {
        const void* blocks[6] = { NULL, NULL, NULL, NULL, params, NULL };
        sub_0b63030((uint8_t*)b, pCtx, blocks, NULL, true);
    }
    Unk_LmDrawList drawList;
    sub_0abbea0(&drawList);
    sub_0ab33a0(g_179faf8, pCtx, pCtx2, 0x11, 3, pBuf->m_28, pBuf->m_30, pBuf->m_48, &pThis->m_lists[screen],
                &drawList, (void*)pFrame, b, s0, s1, s5, pBuf->m_08, 0, NULL, NULL, NULL, 0);
    sub_0abeb80(g_17a1290, pCtx, 0x7f, 0, 0, 1);
    LmResolveSet(pCtx, pMgr->m_sets[0x7f]);

    sub_0a869f0(pCtx);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[0]);
    void* pTex = NULL;
    void* pCb = NULL;
    void* pGpu = NULL;
    LmSetTexelSize(pCtx, pMgr->m_colors[129], &pGpu, &pCb);
    LmQuadPass(pCtx, 0x80, 128, 0xab, &pTex);
    LmResolveSet(pCtx, pMgr->m_sets[0x80]);
    LmQuadPass(pCtx, 0x81, 129, 0xac, &pTex);
    LmResolveSet(pCtx, pMgr->m_sets[0x81]);
    LmQuadPass(pCtx, 0x8a, 130, 0xad, &pTex);

    LmSetTexelSize(pCtx, pMgr->m_colors[132], &pGpu, &pCb);
    LmQuadPass(pCtx, 0x82, 128, 0xaa, &pTex);
    LmResolveSet(pCtx, pMgr->m_sets[0x82]);
    LmQuadPass(pCtx, 0x83, 131, 0xaa, &pTex);
    LmResolveSet(pCtx, pMgr->m_sets[0x83]);
    LmQuadPass(pCtx, 0x84, 132, 0xae, &pTex);
    LmResolveSet(pCtx, pMgr->m_sets[0x84]);
    LmQuadPass(pCtx, 0x85, 133, 0xaf, &pTex);
    LmResolveSet(pCtx, pMgr->m_sets[0x85]);
    LmQuadPass(pCtx, 0x86, 134, 0xae, &pTex);
    LmResolveSet(pCtx, pMgr->m_sets[0x86]);
    LmQuadPass(pCtx, 0x87, 135, 0xaf, &pTex);
    LmResolveSet(pCtx, pMgr->m_sets[0x87]);
    LmQuadPass(pCtx, 0x88, 136, 0xae, &pTex);
    LmResolveSet(pCtx, pMgr->m_sets[0x88]);
    LmQuadPass(pCtx, 0x89, 137, 0xaf, &pTex);
}

// @func 0x00a9e830
// Particle pass into render-target set 0x7f (g_renderTargetMgr, Unk_RenderTargetMgr::m_sets):
// binds the set, clears its depth target and its colour targets (black), lets the particle
// manager draw pass 0xa with constant-buffer views 0 and 6 taken from pView0 / pView6 and the
// depth view of depth target 15 swapped into pParams +0x140 for the draw, resolves the colour
// targets (sub_0abeb80 / sub_0b309c0), binds set 0x8b and draws a full-screen quad (shader 0xa9)
// with the view of colour target 128 in texture slot 0.  Argument roles [I]; rdi and rcx are
// never read [V abi], which is why the caller does not set them up.
void sub_0a9e830(Unk_ListenMode* pUnused, Unk_GfxContext* pCtx, void* pView0, void* pUnused3, void* pView6,
                 void* pParams)
{
    (void)pUnused;
    (void)pUnused3;
    Unk_RenderTargetMgr* pMgr = (Unk_RenderTargetMgr*)g_17a1290;
    sub_0abd6e0(g_17a1290, pCtx, 0x7f, 0, 0, false);
    sub_0abcb20(pMgr->m_sets[0x7f].m_depth, pCtx, 0, 0);
    sub_0b30580(pCtx);
    Unk_Vec4f black;
    UnkR_Store(black, _mm_setzero_ps());
    for (uint32_t i = 0; i < pMgr->m_sets[0x7f].m_count; i++)
        ClearRenderSurface(pCtx, pMgr->m_sets[0x7f].m_targets[i]->m_surfaces, &black, g_181a770[0x74c], i);

    uint8_t* pP = (uint8_t*)pParams;
    void* saved = *(void**)(pP + 0x140);
    *(void**)(pP + 0x140) = pMgr->m_depths[15].m_views[0];
    Unk_LmCbView views[8];
    sub_0b63b20((Unk_CBufferBindList*)views);
    const Unk_LmCbView* pSrc0 = (const Unk_LmCbView*)pView0;
    uint32_t c = 0;
    if (pSrc0) {
        views[0].m_10 = pSrc0->m_10;
        views[0].m_08 = pSrc0->m_08;
        c = pSrc0->m_00;
    }
    views[0].m_00 = c;
    const Unk_LmCbView* pSrc6 = (const Unk_LmCbView*)pView6;
    c = 0;
    if (pSrc6) {
        views[6].m_10 = pSrc6->m_10;
        views[6].m_08 = pSrc6->m_08;
        c = pSrc6->m_00;
    }
    views[6].m_00 = c;
    sub_08cd470(g_16970f0, pCtx, 0, views, pParams, 0xa, 0);

    sub_0abeb80(g_17a1290, pCtx, 0x7f, 0, 0, 1);
    for (uint32_t i = 0; i < pMgr->m_sets[0x7f].m_count; i++) {
        if (pMgr->m_sets[0x7f].m_targets[i])
            sub_0b309c0(pCtx, pMgr->m_sets[0x7f].m_targets[i]->m_surfaces, i, 0);
    }
    *(void**)(pP + 0x140) = saved;
    sub_0abd6e0(g_17a1290, pCtx, 0x8b, 0, 0, false);
    void* pTex = pMgr->m_colors[128].m_view;
    SetPsTextures(pCtx, 0, 1, &pTex);
    sub_0b90ea0(g_1a79368, pCtx, 0xa9, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
}

// @func 0x00a9ea60
// No callers in the image.  Same scene pass as sub_0a9ed50 without the target set handling:
// refreshes the constant buffers of pool c (blocks: the job buffers' +0x30, e, f, g and an
// unwritten local) and of pool b (block 4: the two listen-mode parameter vectors of screen 0,
// sub_0a9f0f0 and sub_0a9f130(0, second), read from g_178c858 rather than `this`), then draws
// the instance list m_lists[screen] (m_lists2 when `second`) with sub_0ab33a0 (pass 0x11, mode 3).
// Argument roles [I]; the order follows sub_0a9ed50 and its caller.
void sub_0a9ea60(Unk_ListenMode* pThis, Unk_GfxContext* pCtx, Unk_GfxContext* pCtx2, void* pBuffers,
                 const void* pFrame, void* b, void* c, void* d, void* e, void* f, void* g, void* h,
                 uint32_t screen, bool second)
{
    const Unk_LmJobBuffers* pBuf = (const Unk_LmJobBuffers*)pBuffers;
    {
        uint8_t unwritten[0x20];   // UNRESOLVED: block 4 points at a local the image never writes
        const void* blocks[6] = { pBuf->m_30, e, f, g, unwritten, NULL };
        sub_0b63030((uint8_t*)c, pCtx, blocks, NULL, true);
    }
    sub_0b63aa0((Unk_CBufferPool*)b, 0x67503478);
    const Unk_ListenMode* pLm = (const Unk_ListenMode*)g_178c858;
    Unk_Vec4 params[2] = { pLm->sub_0a9f0f0(), pLm->sub_0a9f130(0, second) };
    Unk_FgInstanceList* pList = second ? pThis->m_lists2 : pThis->m_lists;
    {
        const void* blocks[6] = { NULL, NULL, NULL, NULL, params, NULL };
        sub_0b63030((uint8_t*)b, pCtx, blocks, NULL, true);
    }
    Unk_LmDrawList drawList;
    sub_0abbea0(&drawList);
    sub_0ab33a0(g_179faf8, pCtx, pCtx2, 0x11, 3, pBuf->m_28, pBuf->m_30, pBuf->m_48, &pList[screen], &drawList,
                (void*)pFrame, b, c, d, h, pBuf->m_08, 0, NULL, NULL, NULL, 0);
}

// @func 0x00a9ed50
// Caller: RenderDofMaskPass (0xa8da80).  Binds render-target set 0x8c, clears its colour targets
// (black), refreshes the constant buffers like sub_0a9ea60 (listen-mode parameters of screen 0
// with the second range), draws m_lists2[screen] with sub_0ab33a0 (pass 0x11, mode 3) and
// resolves the targets of set 0x8c.  Argument roles [I].
void sub_0a9ed50(uint8_t* pListenMode, Unk_GfxContext* pCtx, Unk_GfxContext* pCtx2, void* pBuffers,
                 const void* pFrame, void* b, void* c, void* d, void* e, void* f, void* g, void* h,
                 uint32_t screen)
{
    Unk_ListenMode* pThis = (Unk_ListenMode*)pListenMode;
    Unk_RenderTargetMgr* pMgr = (Unk_RenderTargetMgr*)g_17a1290;
    sub_0abd6e0(g_17a1290, pCtx, 0x8c, 0, 0, false);
    sub_0b30580(pCtx);
    Unk_Vec4f black;
    UnkR_Store(black, _mm_setzero_ps());
    for (uint32_t i = 0; i < pMgr->m_sets[0x8c].m_count; i++)
        ClearRenderSurface(pCtx, pMgr->m_sets[0x8c].m_targets[i]->m_surfaces, &black, g_181a770[0x74c], i);

    const Unk_LmJobBuffers* pBuf = (const Unk_LmJobBuffers*)pBuffers;
    {
        uint8_t unwritten[0x20];   // UNRESOLVED: block 4 points at a local the image never writes
        const void* blocks[6] = { pBuf->m_30, e, f, g, unwritten, NULL };
        sub_0b63030((uint8_t*)c, pCtx, blocks, NULL, true);
    }
    sub_0b63aa0((Unk_CBufferPool*)b, 0x67503478);
    const Unk_ListenMode* pLm = (const Unk_ListenMode*)g_178c858;
    Unk_Vec4 params[2] = { pLm->sub_0a9f0f0(), pLm->sub_0a9f130(0, true) };
    {
        const void* blocks[6] = { NULL, NULL, NULL, NULL, params, NULL };
        sub_0b63030((uint8_t*)b, pCtx, blocks, NULL, true);
    }
    Unk_LmDrawList drawList;
    sub_0abbea0(&drawList);
    sub_0ab33a0(g_179faf8, pCtx, pCtx2, 0x11, 3, pBuf->m_28, pBuf->m_30, pBuf->m_48, &pThis->m_lists2[screen],
                &drawList, (void*)pFrame, b, c, d, h, pBuf->m_08, 0, NULL, NULL, NULL, 0);

    sub_0abeb80(g_17a1290, pCtx, 0x8c, 0, 0, 1);
    for (uint32_t i = 0; i < pMgr->m_sets[0x8c].m_count; i++) {
        if (pMgr->m_sets[0x8c].m_targets[i])
            sub_0b309c0(pCtx, pMgr->m_sets[0x8c].m_targets[i]->m_surfaces, i, 0);
    }
}

// @func 0x00a9f0f0
// (range A start, range A end, max((fade[0] - 0.5) * 2, 0), 0) of screen 0.  Roles [I].
Unk_Vec4 Unk_ListenMode::sub_0a9f0f0() const
{
    float f = (float)(((double)m_fade[0] - 0.5) * 2.0);
    f = MaxF(f, 0.0f);
    return Unk_Vec4(_mm_setr_ps(m_settings[0].m_04, m_settings[0].m_00, f, 0.0f));
}

// @func 0x00a9f130
// (start, 1 / (end - start + 0.001), fade term, second ? 1 : 0) of the selected range.  Roles [I].
Unk_Vec4 Unk_ListenMode::sub_0a9f130(uint32_t screen, bool second) const
{
    const Unk_ListenModeSettings& s = m_settings[screen];
    float fade = m_fade[screen];
    float start = second ? s.m_0c : s.m_04;
    float end = second ? s.m_08 : s.m_00;
    float term;
    if (second)
        term = MinF(fade + fade, 1.0f);
    else
        term = MaxF((fade - 0.5f) * 2.0f, 0.0f);
    __m128 range = _mm_add_ps(_mm_sub_ps(_mm_set1_ps(end), _mm_set1_ps(start)), _mm_set1_ps(0.001f));
    __m128 inv = UnkV_RecipNR(range);
    return Unk_Vec4(_mm_setr_ps(start, _mm_cvtss_f32(inv), term, second ? 1.0f : 0.0f));
}

// @func 0x00a9f1f0
// Stores clamp((int)(mult * 100), 0, 100) at instance +0x04.
void SetInstanceMaxDistanceMultiplier(void* pListenMode, Unk_FgInstance* pInst, float mult)
{
    (void)pListenMode;
    RECON_ASSERT(IsGameFrameJob(), "ndjob::IsGameFrameJob()", s_file, "SetInstanceMaxDistanceMultiplier",
                 0x30a);
    if (pInst) {
        int32_t v = (int32_t)(mult * 100.0f);
        v = v < 0 ? 0 : v;
        v = v < 0x65 ? v : 100;
        *(int32_t*)(pInst->m_bytes + 4) = v;
    }
}

// @func 0x00a9f290
void SetInstanceVisibility(void* pListenMode, Unk_FgInstance* pInst, bool visible)
{
    (void)pListenMode;
    RECON_ASSERT(IsGameFrameJob(), "ndjob::IsGameFrameJob()", s_file, "SetInstanceVisibility", 0x311);
    if (pInst)
        pInst->m_bytes[0xdd] = visible;
}

// ---------------------------------------------------------------------------------------------
// ListenModeSettingsController
// ---------------------------------------------------------------------------------------------

// @func 0x00a9f310
// Name: DB 'ListenModeSettingsController::~ListenModeSettingsController' [string-evidence].
// @func 0x00a9f320 sym=_ZN28ListenModeSettingsControllerD0Ev
ListenModeSettingsController::~ListenModeSettingsController()
{
}

// Integrates the fade (ticks of 1/300 s), applies the settings, publishes the fade and kills
// the process once it has faded out.  Inlined in 0xa9f340 and 0xa9f550.  INFERRED helper.
inline void ListenModeSettingsController::UpdateFade()
{
    I32 now = field_b0->m_frame;
    float f = m_fade + ((float)(now - m_lastFrame) / 300.0f) * m_fadeRate;
    m_fade = MinF(1.0f, MaxF(0.0f, f));
    sub_0a9f600(m_fade);
    Unk_ListenMode* pOwner = m_pOwner;
    pOwner->m_fade[m_screen] = m_fade;
    if (m_fadeRate < 0.0f && m_fade <= 0.0f)
        sub_0a7f5b0(this);
    m_lastFrame = now;
}

// @func 0x00a9f340
// Init: clock of cameras (g_1524a70.field_18 +0x1b0), update even when time is stopped, copy
// the spawn parameters, start at fade 0 with rate 0.
I32 ListenModeSettingsController::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    I32 result = Process::vf_60(pInfo);
    if (result > 0)
        return result;
    field_b0 = &g_1524a70.field_18->field_1b0;
    m_flags &= ~0x20000u;
    const Unk_ListenModeSpawnParams* pParams = (const Unk_ListenModeSpawnParams*)pInfo->field_28;
    m_screen = pParams->m_screen;
    m_priority = pParams->m_priority;
    m_fadeRate = 0.0f;
    m_pOwner = pParams->m_pOwner;
    m_pSettings = pParams->m_pSettings;
    m_fade = 0.0f;
    m_lastFrame = field_b0->m_frame;
    UpdateFade();
    return 0;
}

// @func 0x00a9f440
// OnKillProcess: clears the enable flag (DisableInternal inlined), resets both audio channels
// of g_1622210 to their fade-0 values (same as 0xa9f600 with fade 0), then the base class.
void ListenModeSettingsController::vf_158()
{
    m_pOwner->DisableInternal(m_screen);
    sub_070dad0(&g_1622210, 0, 180.0f, 180.0f, 1.0f, 1.0f, 1.0f);
    sub_070dad0(&g_1622210, 1, 180.0f, 180.0f, 1.0f, 1.0f, 1.0f);
    Process::vf_158();
}

// @func 0x00a9f520
// Name: DB 'ListenModeSettingsController::Active::~Active' [string-evidence].
// @func 0x00a9f530 sym=_ZN28ListenModeSettingsController6ActiveD0Ev
ListenModeSettingsController::Active::~Active()
{
}

// @func 0x00a9f550
void ListenModeSettingsController::Active::Update()
{
    ((ListenModeSettingsController*)m_pOwner)->UpdateFade();
}

// @func 0x00a9f600
// Pushes the screen's settings as process settings (priority m_priority, owner this) into the
// render settings of the screen, each blended by a curve of the fade:
//   early = min(2 * fade, 1), late = max(2 * (fade - 0.5), 0),
//   c1 = clamp((early - 0.25) * 20), c2 = clamp((early - 0.3) / 0.7);
// then sets both audio channels of g_1622210 to lerp((180, 180, 1, 1, 1), g_1629fa8 +0x94.., fade).
// Target roles UNRESOLVED (offsets of g_1a85e50 only).
void ListenModeSettingsController::sub_0a9f600(float fade)
{
    float early = MinF(fade + fade, 1.0f);
    float late = MaxF((fade - 0.5f) * 2.0f, 0.0f);

    int32_t one = 1;
    sub_0bca0d0(SettingI(m_screen, 0xdd0), &one, m_priority, this, late);
    sub_0bca190(SettingF(m_screen, 0xdd4), &late, m_priority, this, 1.0f);
    sub_0bca190(SettingF(m_screen, 0xdd8), &m_pSettings->m_18, m_priority, this, late);
    sub_0bca190(SettingF(m_screen, 0xddc), &m_pSettings->m_1c, m_priority, this, late);
    sub_0bca190(SettingF(m_screen, 0xde0), &m_pSettings->m_20, m_priority, this, late);
    sub_0bca190(SettingF(m_screen, 0xde4), &m_pSettings->m_24, m_priority, this, late);
    sub_0bca190(SettingF(m_screen, 0xde8), &m_pSettings->m_28, m_priority, this, late);
    sub_0bca190(SettingF(m_screen, 0xc88), &m_pSettings->m_10, m_priority, this, early);

    float c1 = MaxF(0.0f, MinF(1.0f, (early - 0.25f) * 20.0f));
    float c2 = MaxF(0.0f, MinF(1.0f, (early - 0.3f) / 0.7f));
    if (c2 > 0.0f) {
        float v = c2 * m_pSettings->m_30;
        sub_0bca190(SettingF(m_screen, 0xccc), &v, m_priority, this, 1.0f);
    } else if (c1 > 0.0f) {
        float v = 0.0f;
        sub_0bca190(SettingF(m_screen, 0xccc), &v, m_priority, this, 1.0f);
    } else {
        float v = 0.0f;
        sub_0bca190(SettingF(m_screen, 0xccc), &v, m_priority, this, MinF(1.0f, early * 4.0f));
    }
    sub_0bca190(SettingF(m_screen, 0xcc8), &m_pSettings->m_2c, m_priority, this, c1);
    sub_0bca190(SettingF(m_screen, 0xce0), &m_pSettings->m_34, m_priority, this, c1);
    sub_0bca190(SettingF(m_screen, 0xce4), &m_pSettings->m_38, m_priority, this, c1);
    sub_0bca190(SettingF(m_screen, 0xce8), &m_pSettings->m_3c, m_priority, this, c1);
    sub_0bca190(SettingF(m_screen, 0xcec), &m_pSettings->m_40, m_priority, this, c1);
    sub_0bca190(SettingF(m_screen, 0xcf0), &m_pSettings->m_44, m_priority, this, c1);
    sub_0bca190(SettingF(m_screen, 0xcf4), &m_pSettings->m_48, m_priority, this, c1);
    sub_0bca190(SettingF(m_screen, 0xcf8), &m_pSettings->m_4c, m_priority, this, c1);
    sub_0bca190(SettingF(m_screen, 0xcfc), &m_pSettings->m_50, m_priority, this, c1);
    sub_0bca190(SettingF(m_screen, 0x108), &m_pSettings->m_54, m_priority, this, late);

    float zero = 0.0f;
    sub_0bca190(SettingF(m_screen, 0xdcc), &zero, m_priority, this, early);
    if (early > 0.99f) {
        int32_t off = 0;
        sub_0bca0d0(SettingI(m_screen, 0xdc4), &off, m_priority, this, early);
    }

    const float* g = (const float*)(g_1629fa8 + 0x94);
    float inv = 1.0f - fade;
    float base = inv * 180.0f;
    float v0 = base + fade * g[0];
    float v1 = base + fade * g[1];
    float v2 = inv + fade * g[2];
    float v3 = inv + fade * g[3];
    float v4 = inv + fade * g[4];
    sub_070dad0(&g_1622210, 0, v0, v1, v2, v3, v4);
    sub_070dad0(&g_1622210, 1, v0, v1, v2, v3, v4);
}

// ---------------------------------------------------------------------------------------------
// Static initialiser
// ---------------------------------------------------------------------------------------------

static const char kListenModeSettingsControllerName[] = "ListenModeSettingsController";

// @func 0x00a9fdd0 sym=_GLOBAL__sub_I_listen_mode.cpp
static void InitListenMode()
{
    new (g_178c858) Unk_ListenMode;

    StringId32 id = StringToStringId(kListenModeSettingsControllerName, true);
    sub_0beb8e0(&g_179c978, (void*)kListenModeSettingsControllerName, id,
                ListenModeSettingsController_TypeFactory, 0x10000, StringToStringId("Process", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_179c978, g_1520448);

    sub_001b9a0(&g_179ca08, kListenModeSettingsControllerName, "Active",
                ListenModeSettingsController::Active::StateFactory, StringToStringId("Active", true), 6);
}
static struct Unk_InitListenMode { Unk_InitListenMode() { InitListenMode(); } } s_initListenMode;
