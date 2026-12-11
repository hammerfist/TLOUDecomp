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
// Not reconstructed (claims released): the render passes 0xa9db50 (3288 bytes), 0xa9e830,
// 0xa9ea60 and 0xa9ed50.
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

// ndjob::IsGameFrameJob() [N assert text]: bit 6 of the job-info byte +0x38 [V 0xa9d1a5].
static inline bool IsGameFrameJob()
{
    Unk_c6acc0_out info;
    return sub_0c6acc0(&info) && (info.field_38 & 0x40);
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
    const uint8_t* pFlag;
    if (IsRenderFrameJob())
        pFlag = sub_09b1f00() + 0x174 + screen;
    else
        pFlag = (const uint8_t*)&m_enabled[screen];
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
    m_pOwner->m_fade[m_screen] = m_fade;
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
