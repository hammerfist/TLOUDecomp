// shared/src/gamelib/state-script/ss-animate.cpp (TU 755, 0x75d010..0x761530).
// Reconstruction by recon-ss.  Path from the assert strings.
//
// SsAnimate (name from its "SsAnimate: " log prefix) plays a state-script
// (animate ...) request on one animation layer of its owner process.  It is an
// abstract base class (vtable 0x14db110); the game subclasses live in other TUs
// and provide the playback state (slot +0x38) and slots +0x40 / +0x80.
//
// The second half of the file holds the event handlers that a script controller
// (Unk_SsAnimateController, unk/state-script.h) forwards to its animates:
// HandleEventAnimate, IsEventAnimateValid, stop / speed / phase setters and
// getters, mapping a DC layer (0 full body, 1, 2) to a controller index range
// with DcLayerToScriptControllerIndices (sub_0760440).
//
// Notes
// * Every '%s' that prints an animation / state id receives "" in this build:
//   the original passed a debug-only string-id lookup that the final build
//   compiled to "" (Unk_IdName below).  [V: the literal "" is passed]
// * The owner handle is resolved with the inlined handle code everywhere
//   (Unk_ProcessFromHandle).
// * Event responses: the handlers store a bool (type 1) or a float (type 6)
//   into Unk_Event::m_response; the original copied a whole temporary whose
//   other bytes were uninitialised.
#include <float.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/bound-frame.h"
#include "unk/msg.h"
#include "unk/process.h"
#include "unk/script.h"
#include "unk/state-script.h"
#include "unk/anim-layer.h"     // GetLocator (attach-system.cpp)
#include "unk/simd-vec.h"       // sub_0c6e5d0
#include "unk/anim-gesture-layers.h"   // sub_09e2e60

#define SS_ANIMATE_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/state-script/ss-animate.cpp"

// ---------------------------------------------------------------------------
// External functions (other TUs; signatures from the call sites here).  The
// anim-control / layer / instance types are opaque (void*).
// ---------------------------------------------------------------------------
void*  sub_07dcc00(Process* pObj);                               // anim control of a game object
void*  sub_07e05f0(Process* pObj);                               // joint data of a game object
bool   sub_0a053b0(void* p, void* pOut, StringId32 id);          // joint index by name
bool   sub_09dc710(void* p, StringId32 id, U32 arg, void* pOut, U64 a5, U64 a6, U64 a7, float f); // apReference of an animation
void*  sub_09fbd50(void* pLayer);                                // current instance of a layer
void*  sub_09fa7c0(void* pAnimControl);
void*  sub_09b4c20(void* p, StringId32 id);                      // lambda-name record
U64    sub_09fa790(void* pAnimControl);
void*  sub_09f9540(void* pAnimControl, StringId32 layer, I32 blendMode, U32 priority); // create layer
I32    sub_09c6e20(void* pLayer);                                // blend mode
void   sub_09ce110(void* pLayer, U32 a);
U32    sub_09cd0d0(void* pLayer, StringId32 stateId, void* pFadeParams); // fade to state, 0xffffff = failed
void*  sub_09cdfa0(void* pLayer, U32 fadeHandle);
float  sub_09dc500(void* pAnim);                                 // duration
float  sub_09e2e50(void* pInstance);                             // phase
void   sub_09e2e60(void* pInstance, float value);
float  sub_09b6bb0(void* pInstance);
float  sub_09e7ec0(void* pAnim, void* pQuery, void* output);
float  sub_09d88f0(float phase, void* pAnim, U32 a);
void*  sub_0a06150(void* p, U32 a);
bool   sub_07e1bc0(Process* pObj, I32 filter, StringId32 layer);
void   sub_07414f0(void* pAnimControl, BoundFrame* pFrame, U32 a, U32 b, U32 c);
void   sub_073d790(U64 a, const void* pUpdate);
void*  sub_07553b0(StringId32 id);                               // cutscene controller
void   BindActor(void* pController, Process* pActor, U32 id, const Unk_SsAnimateParams* pParams, U32 a);
void   sub_0755d00(void* pController);
void   sub_0776940(Unk_SsManager* pMgr, Process* pObj, StringId32 animId, float duration);
void   sub_0778f80(const Unk_ProcessHandle* pWaiter, U32 a);
void*  sub_0becb50(const Unk_BoxedValue* v);                     // BoxedValue::GetPointer
void   sub_0bedd70(const char* fmt, ...);                        // error print
// sub_0a73e90: unk/process.h (StringIdSelection*).
bool   sub_001b080(void* p, Unk_ProcessHandleRec* pRec, U32 pid);
void*  sub_0866f70(Process* p);
Unk_BoxedValue* sub_0a71ca0(Unk_BoxedValue* ret, Unk_ProcessHandleRec* senderRec, U32 senderPid,
                            StringId32 msg, Unk_ProcessHandleRec* targetRec, U32 targetPid,
                            const Unk_BoxedValue* p0, const Unk_BoxedValue* p1,
                            const Unk_BoxedValue* p2, const Unk_BoxedValue* p3);   // send event now
extern U8 g_158a680;

// ---------------------------------------------------------------------------
// Local helpers (INFERRED; the original inlined the equivalent code).
// ---------------------------------------------------------------------------
static inline const char* Unk_IdName(StringId32) { return ""; }

static inline BoundFrame* Unk_OwnerFrame(Process* p) { return (BoundFrame*)((char*)p + 0xd0); }

template <class R>
static inline R Unk_OwnerSlot(Process* p, unsigned off)
{
    typedef R (*Fn)(Process*);
    return (*(Fn const*)(*(char* const*)p + off))(p);
}

static inline U8& Unk_ActionFlags(Unk_SsAction& a) { return ((U8*)&a)[0x24]; }

static inline const Unk_BoxedValue* Unk_EventParam(const Unk_Event* ev, int i)
{
    return ev->m_numParams > i ? &ev->m_params[i] : &g_17697c0;
}

static inline void Unk_RespondBool(Unk_Event* ev, bool b)
{
    *(U8*)&ev->m_response.m_value = b;
    ev->m_response.m_type = 1;
}

static inline void Unk_RespondFloat(Unk_Event* ev, float f)
{
    *(float*)&ev->m_response.m_value = f;
    ev->m_response.m_type = 6;
}

static inline void Unk_SendEvent(Process* pTarget, StringId32 msg, Process* pSender)
{
    Unk_BoxedValue r, p0, p1, p2, p3;
    p0.m_value = 0; p0.m_type = 0;
    p1.m_value = 0; p1.m_type = 0;
    p2.m_value = 0; p2.m_type = 0;
    p3.m_value = 0; p3.m_type = 0;
    sub_0a71ca0(&r, pSender ? pSender->m_pHandle : NULL, pSender ? pSender->field_8c : 0, msg,
                pTarget->m_pHandle, pTarget->field_8c, &p0, &p1, &p2, &p3);
}

// Animation layers of an anim control: +0x20 count, +0x28 entries. [V]
struct Unk_AnimLayerEntry
{
    StringId32 m_id;       // +0x00
    U32        pad_04;
    void*      m_pLayer;   // +0x08 (type at +0x08 of the layer)
    U32        field_10;
    U8         m_active;   // +0x14
    U8         pad_15[0xb];
};

static inline Unk_AnimLayerEntry* Unk_FindLayerEntry(void* pAc, StringId32 id)
{
    U32 n = *(U32*)((char*)pAc + 0x20);
    if (id == 0 || n == 0)
        return NULL;
    Unk_AnimLayerEntry* e = *(Unk_AnimLayerEntry**)((char*)pAc + 0x28);
    for (U32 i = 0; i < n; ++i)
        if (e[i].m_active && e[i].m_id == id)
            return &e[i];
    return NULL;
}

// ===========================================================================
// Parameters / request
// ===========================================================================

// @func 0x0075d010
// Parameter defaults.  [V]
Unk_SsAnimateParams::Unk_SsAnimateParams()
{
    m_animId = 0;
    m_layer = 0;
    m_speed = 1.0f;
    m_fadeIn = 0.0f;
    m_fadeInOverride = FLT_MAX;
    m_fadeOutOverride = FLT_MAX;
    m_fadeOut = 0.0f;
    field_1c = -1.0f;
    field_20 = 2;
    m_startMode = 0;
    m_startPhase = 0.0f;
    m_endPhase = -1.0f;
    field_30 = 0xdeadbeef;
    field_34 = 0;
    field_38 = 0;
    field_3c = 0;
    field_40 = -1;
    field_44 = 0.2f;
    field_48 = 0;
    field_50 = 0;
    field_54 = 0;
    field_58 = 0;
    field_5c = 11.0f;
    field_60 = 1.0f;
    field_64 = -1.0f;
    m_cutsceneId = 0;
    m_apRefChannel = 0;
    m_flags = 0;
    field_74 = 0;
    field_e0 = 0;
    field_e8 = 0;
}

// @func 0x0075d0d0
// Use `apOrigin` as the apReference of the animation (flag bit 20).  A rotation
// that is not a valid quaternion is replaced by identity, with a warning.
void OverrideApOrigin(Unk_SsAnimateParams* p, const BoundFrame& apOrigin)
{
    Locator l = const_cast<BoundFrame&>(apOrigin).GetLocatorWs();
    const __m128 expMask = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    __m128 posExp = _mm_and_ps(_mm_permute_ps(l.m_pos.m, 0xa4), expMask);
    __m128 rotExp = _mm_and_ps(l.m_rot.m, expMask);
    if (_mm_movemask_ps(_mm_cmpeq_ps(posExp, expMask)) != 0
        || _mm_movemask_ps(_mm_cmpeq_ps(rotExp, expMask)) != 0)
        RECON_ASSERT_FAIL("IsFinite(apOrigin)", SS_ANIMATE_FILE, "OverrideApOrigin", "", 0x6e);

    p->m_flags |= 0x100000;
    p->m_apReference = apOrigin;
    Locator l2 = const_cast<BoundFrame&>(apOrigin).GetLocatorWs();
    if (!sub_0c6e5d0(l2.m_rot)) {
        sub_0bedd70("WARNING: Attempt to play animation with a bad apReference rotation! Assuming ZERO.\n"
                    "******** Did you use (get-spawner-position) instead of (get-spawner-locator)?\n");
        Unk_Vec4 identity(_mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f));
        p->m_apReference.sub_0a7c0a0(identity);
    }
}

// @func 0x0075d1d0
// Choose the frame the animation plays at: the user apReference (flag bit 20),
// the animation's own apReference channel relative to the owner, or the owner's
// frame.  Returns flag bit 20.
bool sub_075d1d0(const Unk_SsAnimateParams* p, BoundFrame* pOut, Process* pOwner, const char** ppReason)
{
    if (ppReason)
        *ppReason = NULL;
    if (p->m_flags & 0x100000) {
        if (ppReason)
            *ppReason = "Playing at user-specified apReference";
        *pOut = p->m_apReference;
        return (p->m_flags & 0x100000) >> 20;
    }
    if (sub_07dcc00(pOwner)) {
        StringId32 channel = 0xeb87513f;
        if (p->m_apRefChannel)
            channel = p->m_apRefChannel;
        Locator ap;
        if (sub_09dc710(sub_07dcc00(pOwner), p->m_animId, channel, &ap, 0, 0, 0, 0.0f)) {
            Locator owner = Unk_OwnerFrame(pOwner)->GetLocatorWs();
            Locator ws(_mm_add_ps(UnkQ_Rotate(owner.m_rot.m, ap.m_pos.m), owner.m_pos.m),
                       UnkQ_Mul(owner.m_rot.m, ap.m_rot.m));
            if (ppReason)
                *ppReason = "Playing at animation's apReference";
            Unk_Binding binding;
            BoundFrame frame(ws, binding);
            *pOut = frame;
            return (p->m_flags & 0x100000) >> 20;
        }
    }
    if (ppReason)
        *ppReason = "Playing at object's origin (align)";
    *pOut = *Unk_OwnerFrame(pOwner);
    return (p->m_flags & 0x100000) >> 20;
}

// @func 0x0075d3e0
float sub_075d3e0(const Unk_SsAnimateParams* p)
{
    float f = p->m_fadeInOverride;
    if (f == FLT_MAX)
        f = p->m_fadeIn;
    return f;
}

// @func 0x0075d400
float sub_075d400(const Unk_SsAnimateParams* p)
{
    float f = p->m_fadeOutOverride;
    if (f == FLT_MAX)
        f = p->m_fadeOut;
    return f;
}

// @func 0x0075d420
// Request defaults (no callers in the image; the SsAnimate constructor inlines it).
Unk_SsAnimateRequest::Unk_SsAnimateRequest()
{
    m_pWaitRec = NULL;
    m_waitPid = 0;
    m_stateId = 0;
    field_104 = 0;
    m_duration = -1.0f;
    m_pending = false;
    m_additive = false;
    m_looping = false;
}

// ===========================================================================
// SsAnimate
// ===========================================================================

// @func 0x0075d510
SsAnimate::SsAnimate(Process* pOwner, StringId32 layer)
{
    m_pOwnerRec = pOwner->m_pHandle;
    m_ownerPid = pOwner->field_8c;
    m_layer = layer;
    sub_076e9c0(&m_action);
    field_48 = 0x14;
    m_fadeHandle = 0xffffff;
    m_flags = 0;
}

// @func 0x0075d680 sym=_ZN9SsAnimateD0Ev
// @func 0x0075d670
SsAnimate::~SsAnimate()
{
}

// @func 0x0075d690
Process* SsAnimate::GetOwner()
{
    Process* p = Unk_ProcessFromHandle(m_pOwnerRec, m_ownerPid);
    if (p == NULL) {
        RECON_ASSERT_FAIL("pOwner", SS_ANIMATE_FILE, "GetOwner", "", 0xe3);
        return NULL;
    }
    return p;
}

// @func 0x0075d740
const char* SsAnimate::sub_075d740()
{
    Process* p = Unk_ProcessFromHandle(m_pOwnerRec, m_ownerPid);
    if (p == NULL)
        return "<null owner>";
    return p->vf_30();
}

// @func 0x0075d7d0
StringId32 SsAnimate::sub_075d7d0()
{
    return m_layer;
}

// @func 0x0075d7e0
const char* SsAnimate::sub_075d7e0()
{
    switch (m_layer) {
    // Q14: Order the independent layer cases to preserve the original comparison sequence.
    case 0xdca0c18:  return "s_script-gesture-1";
    case 0x90b11af:  return "s_script-gesture-0";
    case 0x892ac1:   return "s_script-gesture-2";
    case 0x4483776:  return "s_script-gesture-3";
    case 0x7339d08c: return "base";
    }
    return "???";
}

// @func 0x0075d840
// The anim-control layer entry for this layer, if it is of type 2.
void* SsAnimate::sub_075d840()
{
    void* pAc = sub_07dcc00(GetOwner());
    if (pAc == NULL)
        return NULL;
    Unk_AnimLayerEntry* e = Unk_FindLayerEntry(pAc, m_layer);
    if (e == NULL || e->m_pLayer == NULL)
        return NULL;
    if (*(I32*)((char*)e->m_pLayer + 8) != 2)
        return NULL;
    return e->m_pLayer;
}

// @func 0x0075d880
float SsAnimate::sub_075d880()
{
    return vf_38()->m_speed;
}

// @func 0x0075d8a0
float SsAnimate::sub_075d8a0()
{
    void* pAc = sub_07dcc00(GetOwner());
    if (pAc) {
        void* pLayer = sub_09fa100(pAc, m_layer);
        if (pLayer) {
            void* pInst = sub_09fbd50(pLayer);
            if (pInst)
                return *(float*)((char*)pInst + 0x158);
        }
    }
    return 1.0f;
}

// @func 0x0075d900
U32 SsAnimate::sub_075d900()
{
    void* pAc = sub_07dcc00(GetOwner());
    U32 r = 0;
    if (pAc) {
        void* pLayer = sub_09fa100(pAc, m_layer);
        if (pLayer) {
            char* pInst = (char*)sub_09fbd50(pLayer);
            if (pInst) {
                void** pObj = (void**)sub_0a06150(pInst + 0x90, *(U32*)(pInst + 0x128));
                if (pObj) {
                    typedef void* (*Fn)(void*, void*, StringId32);
                    void* q = (*(Fn*)((char*)*pObj + 0xe8))(pObj, pInst + 0x90, 0x44c2799a);
                    if (q)
                        r = *(U32*)((char*)q + 0x2c);
                }
            }
        }
    }
    return r;
}

// @func 0x0075d990
// Current frame of the animation (phase * frame count at 30 fps) [I].
float SsAnimate::sub_075d990()
{
    void* pAc = sub_07dcc00(GetOwner());
    if (pAc) {
        void* pLayer = sub_09fa100(pAc, m_layer);
        if (pLayer) {
            char* pInst = (char*)sub_09fbd50(pLayer);
            if (pInst) {
                char* pClip = (char*)sub_09d7100(*(U32*)(pInst + 0x10c), *(U32*)(pInst + 0x110),
                                                 *(U32*)(pInst + 0x108), 1);
                if (pClip == NULL)
                    return 0.0f;
                char* pInfo = *(char**)(pClip + 0x28);
                float phase = sub_09e2e50(pInst);
                float r = -1.0f;
                if (pInfo && 0.0f <= phase)
                    r = *(float*)(pInfo + 0x2c) * 30.0f * *(float*)(pInfo + 0x28) * phase;
                return r;
            }
        }
    }
    return 1.0f;
}

// @func 0x0075d9f0
I32 SsAnimate::sub_075d9f0()
{
    void* pAc = sub_07dcc00(GetOwner());
    if (pAc) {
        void* pLayer = sub_09fa100(pAc, m_layer);
        if (pLayer)
            return *(I32*)((char*)pLayer + 0x24);
    }
    return -1;
}

// @func 0x0075da40
// Slot +0x10: the layer exists, or a request is pending.
bool SsAnimate::vf_10()
{
    void* pAc = sub_07dcc00(GetOwner());
    if (pAc == NULL || sub_09fa100(pAc, m_layer) == NULL)
        return m_request.m_pending;
    return true;
}

// @func 0x0075da90
bool SsAnimate::sub_075da90()
{
    return (m_flags & 8) == 0;
}

// @func 0x0075daa0
// Still playing: a state is set and (looping, or the phase has not passed the
// end phase in the playing direction) and no stop was requested.
bool SsAnimate::sub_075daa0()
{
    Unk_SsAnimatePlayback* pb = vf_38();
    if (m_request.m_stateId == 0)
        return false;
    if (!m_request.m_looping) {
        float phase = 1.0f;
        void* pAc = sub_07dcc00(GetOwner());
        if (pAc) {
            void* pLayer = sub_09fa100(pAc, m_layer);
            if (pLayer) {
                void* pInst = sub_09fbd50(pLayer);
                if (pInst)
                    phase = sub_09e2e50(pInst);
            }
        }
        bool before = phase < pb->m_endPhase;
        if (pb->m_speed < 0.0f)
            before = 1.0f - pb->m_endPhase < phase;
        if (!before)
            return false;
    }
    return (m_flags & 1) == 0;
}

// @func 0x0075db80
bool SsAnimate::sub_075db80()
{
    return m_request.m_stateId != 0;
}

// @func 0x0075db90
// As sub_075daa0 with the margin pb->field_10 before the end phase.
bool SsAnimate::sub_075db90()
{
    Unk_SsAnimatePlayback* pb = vf_38();
    if (m_request.m_stateId == 0)
        return false;
    if (!m_request.m_looping) {
        float phase = 1.0f;
        void* pAc = sub_07dcc00(GetOwner());
        if (pAc) {
            void* pLayer = sub_09fa100(pAc, m_layer);
            if (pLayer) {
                void* pInst = sub_09fbd50(pLayer);
                if (pInst)
                    phase = sub_09e2e50(pInst);
            }
        }
        if (pb->m_speed <= 0.0f) {
            if (pb->m_speed < 0.0f && phase <= (1.0f - pb->m_endPhase) + pb->field_10)
                return false;
        } else if (pb->m_endPhase - pb->field_10 <= phase) {
            return false;
        }
    }
    return (m_flags & 1) == 0;
}

// @func 0x0075dc70
// Slot +0x48: the pluggable state that plays a layer's animation (looping or
// one-shot variant).  Unknown layers assert and use the base-layer states.
StringId32 SsAnimate::HookGetPluggableStateId(const Unk_SsAnimateRequest&, bool looping)
{
    StringId32 once, loop;
    switch (m_layer) {
    case 0x892ac1:  loop = 0x4b65ef5a; once = 0x892ac1;  break;
    case 0x4483776: loop = 0x504de222; once = 0x4483776; break;
    case 0x90b11af: loop = 0x7d35f5aa; once = 0x90b11af; break;
    case 0xdca0c18: loop = 0x661df8d2; once = 0xdca0c18; break;
    default:
        RECON_ASSERT_FAIL("false", SS_ANIMATE_FILE, "HookGetPluggableStateId", "", 0x1b4);
        // fall through (base layer states)
    case 0x7339d08c:
        loop = 0xefbd0734; once = 0x75354064;
        break;
    }
    return looping ? loop : once;
}

// @func 0x0075dd30
void SsAnimate::sub_075dd30(bool b)
{
    m_flags = (b << 2) | (m_flags & ~4);
}

// @func 0x0075dd50
void SsAnimate::sub_075dd50(float speed)
{
    vf_38()->m_speed = speed;
}

// @func 0x0075dd80
void SsAnimate::sub_075dd80(float f)
{
    void* pLayer = sub_09fa100(sub_07dcc00(GetOwner()), m_layer);
    if (pLayer) {
        void* pInst = sub_09fbd50(pLayer);
        if (pInst)
            sub_09e2e60((Unk_AnimStateInstance*)pInst, f);
    }
}

// @func 0x0075dde0
void SsAnimate::sub_075dde0(float f)
{
    vf_38()->field_10 = f;
}

// @func 0x0075de10
void SsAnimate::vf_28()
{
    sub_076ed10(&m_action, 0x6f86970a);
}

// @func 0x0075de20
void SsAnimate::vf_30()
{
    sub_076ed10(&m_action, 0x6f86970a);
}

// @func 0x0075de30
// Slot +0x18.  Returns 0 started, 6 owner refuses (owner slot +0x368), 2 layer
// blend mode mismatch, 5 StartAnimation failed, else the code of sub_075e4c0
// (1 not found, 8 apReference channel missing); on those the waiter is told
// through sub_0778f80.
I32 SsAnimate::RequestStartAnimation(const Unk_SsAnimateParams& params,
                                     Unk_ProcessHandleRec* pWaitRec, U32 waitPid)
{
    Unk_ProcessHandle waiter;
    waiter.m_pRec = pWaitRec;
    waiter.m_id = waitPid;
    Process* pOwner = GetOwner();
    if (!Unk_OwnerSlot<bool>(pOwner, 0x368))
        return 6;

    Unk_SsAnimateRequest newRequest;
    static_cast<Unk_SsAnimateParams&>(newRequest) = params;
    newRequest.m_pWaitRec = waiter.m_pRec;
    newRequest.m_waitPid = waiter.m_id;
    newRequest.field_104 = params.field_54;
    I32 err = sub_075e4c0(&newRequest);
    if (err != 0) {
        sub_0778f80(&waiter, params.field_30);
        return err;
    }
    RECON_ASSERT(newRequest.m_stateId != 0, "newRequest.m_stateId != INVALID_STRING_ID",
                 SS_ANIMATE_FILE, "RequestStartAnimation", 0x206);

    bool additive = newRequest.m_additive;
    void* pAc = sub_07dcc00(GetOwner());
    if (pAc) {
        void* pLayer = sub_09fa100(pAc, m_layer);
        if (pLayer) {
            I32 mode = sub_09c6e20(pLayer);
            if (mode >= 0 && mode != (additive ? 2 : 1))
                return 2;
        }
    }

    m_request = newRequest;
    m_request.m_pending = true;
    sub_075e760(1, "SsAnimate: [%s/%s] Stopping previous animation action. Request = '%s', IsStarted = %s\n",
                sub_075d740(), sub_075d7e0(), Unk_IdName(m_request.m_animId),
                (Unk_ActionFlags(m_action) & 2) ? "true" : "false");
    sub_076ed10(&m_action, 0x6f86970a);
    m_action.m_pProcessRec = pOwner->m_pHandle;
    m_action.m_processId = pOwner->field_8c;
    sub_076ea40(&m_action, waiter.m_pRec, waiter.m_id, params.field_30);
    sub_076ea00(&m_action, (params.m_flags & 0x18) != 0);
    sub_075e760(1, "SsAnimate: [%s/%s] Requested '%s'\n", pOwner->vf_30(), sub_075d7e0(),
                Unk_IdName(m_request.m_animId));
    if (!StartAnimation(m_request)) {
        sub_076ed10(&m_action, 0x6f86970a);
        return 5;
    }
    return 0;
}

// @func 0x0075e4c0
// Resolve the request: the animation id (evaluating a script lambda when flag
// bit 22 says the id names one), clip duration and flags, and the pluggable
// state to fade to.  Returns 0 found, 1 not found / not a clip, 8 the
// apReference channel is missing from the clip.
U8 SsAnimate::sub_075e4c0(Unk_SsAnimateRequest* pReq)
{
    Process* pOwner = GetOwner();
    pReq->m_stateId = 0;
    pReq->m_duration = -1.0f;
    pReq->m_additive = false;
    pReq->m_looping = false;
    void* pAc = sub_07dcc00(pOwner);
    U8 result = 1;
    if (pAc) {
        StringId32 animId;
        if ((pReq->m_flags & 0x400000) == 0) {
            animId = pReq->m_animId;
        } else {
            char* pRec = (char*)sub_09b4c20(sub_09fa7c0(pAc), pReq->m_animId);
            if (pRec == NULL)
                goto resolved;
            const Unk_ScriptLambda* pLambda = *(const Unk_ScriptLambda**)(pRec + 0x60);
            if (pLambda == NULL) {
                animId = *(U32*)(pRec + 0x20);
            } else {
                // ScriptManager::Eval (.\ndlib/script/script-manager.h), inlined.
                Unk_ScriptValue args[2];
                args[0].m_ptr = pRec;
                args[1].m_u64 = sub_09fa790(pAc);
                U32 scriptId = ((const U32*)pLambda)[6];
                if (scriptId == 0 || scriptId == 0x54fbf9ea) {
                    animId = EvalEx(pLambda, 2, args).m_u32;
                } else {
                    RECON_ASSERTF(false, "false", ".\\ndlib/script/script-manager.h", "Eval", 0x22c,
                                  "Script ID mismatch ( desired: '%s' / actual: '%s' )", "", "");
                    animId = 0;
                }
            }
        }
        {
            char* pAnim = (char*)sub_09f99e0(pAc, animId);
            if (pAnim) {
                result = *(void**)(pAnim + 0x28) == NULL;
                if (!result)
                    sub_075e760(2, "SsAnimate: '%s' is a CLIP\n", Unk_IdName(animId));
                if (*(void**)(pAnim + 0x28)) {
                    float dur = sub_09dc500(pAnim) / pReq->m_speed;
                    pReq->m_duration = dur;
                    U32 clipFlags = *(U32*)(pAnim + 0x24);
                    pReq->m_additive = (clipFlags >> 1) & 1;
                    pReq->m_looping = clipFlags & 1;
                    if ((pReq->m_flags & 0x80) && !pReq->m_additive) {
                        sub_0776940(&g_1642b90, pOwner, pReq->m_animId, (clipFlags & 1) ? FLT_MAX : dur);
                        dur = pReq->m_duration;
                    }
                    sub_075e760(3, "SsAnimate: '%s': %s (%g sec)\n", Unk_IdName(animId),
                                pReq->m_additive ? "additive" : "normal", (double)dur);
                    if (pReq->m_apRefChannel != 0 && !sub_09df9b0((const Unk_9f99e0_Entry*)pAnim, pReq->m_apRefChannel))
                        result = 8;
                }
            }
        }
    }
resolved:
    bool looping;
    if (pReq->m_flags & 2) {
        pReq->m_looping = true;
        looping = true;
    } else if (pReq->m_flags & 4) {
        looping = false;
        pReq->m_looping = false;
    } else {
        looping = pReq->m_looping;
    }
    pReq->m_stateId = HookGetPluggableStateId(*pReq, looping);
    return result;
}

// @func 0x0075e760
void sub_075e760(int level, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    sub_0761480(level, fmt, args);
    va_end(args);
}

// Query for sub_09e7ec0 (find the phase that aligns two joints with the
// owner).  0x400 bytes on the stack; only the words written here are known.
// Layout UNRESOLVED beyond the offsets used.
struct Unk_AnimAlignJoint     // 0x30
{
    U8         m_valid;       // +0x00
    U8         pad_01[3];
    StringId32 m_joint;       // +0x04
    U64        pad_08;
    Unk_Vec4   m_pos;         // +0x10 joint position in owner space
    Unk_Vec4   m_extra;       // +0x20
};
struct Unk_AnimAlignQuery
{
    U32               m_words[0x24];  // +0x00 .. +0x8f
    Unk_AnimAlignJoint m_joints[16];  // +0x90
    U8                pad_390[0x70];
};

// @func 0x0075e7f0
// Start the pending request: pick the start phase (mode 1/2: from the current
// phase, 3: align the owner's two joints 0x63470530 / 0x56b68bd7, 4: sync),
// fill the playback state, fade the layer to the state (slot +0x68) and enter
// the script state (slot +0x58) unless slot +0x80 says otherwise.
bool SsAnimate::StartAnimation(Unk_SsAnimateRequest req)
{
    RECON_ASSERT(m_request.m_pending, "m_request.m_pending", SS_ANIMATE_FILE, "StartAnimation", 0x238);
    Process* pOwner = GetOwner();
    void* pAc = sub_07dcc00(pOwner);
    if (pAc == NULL) {
        RECON_ASSERTF(false, "pAnimControl", SS_ANIMATE_FILE, "StartAnimation", 0x23c,
                      "Tried to invoke scripted animation on object '%s' with no anim control",
                      pOwner->vf_30());
        return false;
    }
    Unk_ProcessFromHandle(req.m_pWaitRec, req.m_waitPid);   // resolved, result unused [V]
    sub_075e760(1, "SsAnimate: [%s/%s] Starting '%s'\n", pOwner->vf_30(), sub_075d7e0(),
                Unk_IdName(req.m_animId));

    float phase = req.m_startPhase;
    float current = 0.0f;
    void* pLayer = sub_09fa100(pAc, m_layer);
    if (pLayer && sub_09fbd50(pLayer))
        current = sub_09e2e50(sub_09fbd50(pLayer));

    switch (req.m_startMode) {
    case 1:
        phase = current;
        break;
    case 2:
        phase = 1.0f - current;
        break;
    case 3: {
        void* pAnim = sub_09f99e0(pAc, req.m_animId);
        if (pAnim == NULL)
            break;
        Locator owner = Unk_OwnerFrame(pOwner)->GetLocatorWs();
        void* pJoints = sub_07e05f0(pOwner);
        if (pJoints == NULL)
            break;
        U32 ia = 0xff, ib = 0xff;
        if (!sub_0a053b0(pJoints, &ia, 0x63470530) || !sub_0a053b0(pJoints, &ib, 0x56b68bd7))
            break;
        Locator la = GetLocator(pJoints, ia & 0xff);
        Locator lb = GetLocator(pJoints, ib & 0xff);
        __m128 localB = UnkQ_InvRotate(owner.m_rot.m, _mm_sub_ps(lb.m_pos.m, owner.m_pos.m));
        __m128 localA = UnkQ_InvRotate(owner.m_rot.m, _mm_sub_ps(la.m_pos.m, owner.m_pos.m));

        Unk_AnimAlignQuery q;
        const U32 one = 0x3f800000;
        q.m_words[0] = 0;
        q.m_words[1] = (0.0f < req.m_startPhase) ? *(const U32*)&req.m_startPhase : one;
        *((U8*)q.m_words + 0xc) = 1;
        *((U8*)q.m_words + 0xd) = 0;
        *((U8*)q.m_words + 0xe) = 0;
        *((U8*)q.m_words + 0xf) = 0;
        ((U16*)q.m_words)[8] = 1;
        ((U16*)q.m_words)[9] = 300;
        q.m_words[8] = 0;    q.m_words[9] = one;     // +0x20
        q.m_words[10] = 0;   q.m_words[11] = 0;
        q.m_words[12] = 0;   q.m_words[13] = 0;   q.m_words[14] = 0;   q.m_words[15] = 0;
        q.m_words[16] = 0;   q.m_words[17] = 0;
        q.m_words[18] = 0;   q.m_words[19] = one;    // +0x48
        q.m_words[20] = one; q.m_words[21] = 0;   q.m_words[22] = 0;   q.m_words[23] = 0;
        q.m_words[24] = 0;   q.m_words[25] = one;    // +0x60
        q.m_words[26] = 0;   q.m_words[27] = 0;
        q.m_words[28] = 0;   q.m_words[29] = 0;
        q.m_words[30] = one; q.m_words[31] = 0;      // +0x78
        q.m_words[32] = 0;   q.m_words[33] = 0;
        q.m_words[34] = 0;   q.m_words[35] = one;    // +0x88
        q.m_joints[0].m_valid = 1;
        q.m_joints[0].pad_01[0] = 0; q.m_joints[0].pad_01[1] = 0; q.m_joints[0].pad_01[2] = 0;
        q.m_joints[0].m_joint = 0x14643f16;
        q.m_joints[0].m_pos = Unk_Vec4(localB);
        q.m_joints[0].m_extra = Unk_Vec4(_mm_setzero_ps());
        q.m_joints[1].m_valid = 1;
        q.m_joints[1].m_joint = 0x2195b1f1;
        q.m_joints[1].m_pos = Unk_Vec4(localA);
        q.m_joints[1].m_extra = Unk_Vec4(_mm_setzero_ps());
        for (int i = 2; i < 16; ++i) {
            *(U32*)&q.m_joints[i].m_valid = 0;
            q.m_joints[i].m_joint = 0;
            q.m_joints[i].m_pos = Unk_Vec4(_mm_setzero_ps());
            q.m_joints[i].m_extra = Unk_Vec4(_mm_setzero_ps());
        }
        float r = sub_09e7ec0(pAnim, &q, nullptr);
        float v = (r <= 1.0f) ? r : phase;
        phase = (0.0f <= r) ? v : phase;
        break;
    }
    case 4: {
        void* pAnim = sub_09f99e0(pAc, req.m_animId);
        if (pAnim)
            phase = sub_09d88f0(phase, pAnim, *(U32*)((char*)pAnim + 0x18));
        break;
    }
    }

    m_flags &= ~1;
    Unk_SsAnimatePlayback* pb = vf_38();
    pb->m_animId = req.m_animId;
    pb->m_speed = req.m_speed;
    pb->m_phase = phase;
    pb->m_loop = req.m_flags & 1;
    pb->m_endPhase = 1.0f;
    pb->m_step = 0.0f;
    float dur = req.m_duration;
    if (1.0f / 120.0f < dur) {
        float endPhase = (0.0f <= req.m_endPhase) ? req.m_endPhase : 1.0f;
        float fadeEnd = 1.0f - req.m_fadeOut / dur;
        pb->m_endPhase = (fadeEnd < endPhase) ? fadeEnd : endPhase;
        pb->m_step = (1.0f / 60.0f) / dur;
    }

    BoundFrame apRef;
    const BoundFrame* pApRef = NULL;
    if (m_layer == 0x7339d08c) {
        m_flags = (m_flags & ~8) | ((m_request.m_flags >> 5) & 8);
        if (sub_075d1d0(&req, &apRef, pOwner, NULL) && sub_09fa100(pAc, m_layer)) {
            sub_075e760(2, "SsAnimate: [%s/%s] Queuing apReference for '%s'\n", pOwner->vf_30(),
                        sub_075d7e0(), Unk_IdName(req.m_animId));
            pApRef = &apRef;
        }
    }
    m_fadeHandle = 0xffffff;
    bool ok = HookFadeToState(req, req.m_stateId, req.m_additive, pApRef, &m_fadeHandle);
    if (!ok)
        return false;
    if (vf_80())
        return ok;
    sub_075e760(2, "SsAnimate: [%s/%s] Entering script state for '%s'\n", pOwner->vf_30(),
                sub_075d7e0(), Unk_IdName(req.m_animId));
    vf_58();
    return ok;
}

// @func 0x0075f160
// Request a stop, optionally with a new fade-out time.
U64 SsAnimate::sub_075f160(float fadeOut)
{
    m_flags |= 1;
    if (0.0f < fadeOut)
        m_request.m_fadeOut = fadeOut;
    GetOwner();
    return 0;
}

// @func 0x0075f1a0
// Ask the owner for its script info (event 0xd0553c74), clear part of it, run
// slot +0x20 and stop the action (waking the waiting script).
void SsAnimate::NotifyAnimationDone()
{
    m_request.m_flags &= ~0x30000;
    Process* pOwner = GetOwner();
    Unk_BoxedValue r, p0, p1, p2, p3;
    p0.m_value = 0; p0.m_type = 0;
    p1.m_value = 0; p1.m_type = 0;
    p2.m_value = 0; p2.m_type = 0;
    p3.m_value = 0; p3.m_type = 0;
    sub_0a71ca0(&r, NULL, 0, 0xd0553c74, pOwner->m_pHandle, pOwner->field_8c, &p0, &p1, &p2, &p3);
    if (r.m_type != 0) {
        char* pScriptInfo = (char*)sub_0becb50(&r);
        RECON_ASSERT(pScriptInfo, "pScriptInfo", SS_ANIMATE_FILE, "NotifyAnimationDone", 0x2ee);
        memset(pScriptInfo + 0x1c, 0, 0x18);
    }
    vf_20();
    vf_38()->m_endPhase = 0.0f;
    sub_075e760(1, "SsAnimate: [%s/%s] Stopping animation action.\n", sub_075d740(), sub_075d7e0());
    sub_076ed10(&m_action, 0x6f86970a);
}

// Fade parameters for sub_09cd0d0 (0xd0 bytes on the stack).  [V offsets]
struct Unk_FadeToStateParams
{
    BoundFrame m_apRef;        // +0x00
    U32        m_words[16];    // +0x60 identity-like constants, UNRESOLVED
    float      m_startPhase;   // +0xa0
    float      m_fadeIn;       // +0xa4
    float      m_blendTime;    // +0xa8
    StringId32 m_apChannel;    // +0xac
    U32        field_b0[4];
    U64        field_c0;
    U8         field_c8;       // 1
    U8         m_flagsLo;      // +0xc9 bit2: params bit12, bit7: apReference set
    U8         m_flagsHi;      // +0xca bit1 cleared
    U8         pad_cb[5];
};

// @func 0x0075f3c0
// Slot +0x68: find or create the layer (blend mode 1 normal / 2 additive), fade
// it in and fade to the state.  *pFadeHandle receives the fade handle.
bool SsAnimate::HookFadeToState(const Unk_SsAnimateRequest& req, StringId32 stateId, bool additive,
                                const BoundFrame* pApRef, U32* pFadeHandle)
{
    void* pAc = sub_07dcc00(GetOwner());
    if (pAc == NULL)
        return false;
    I32 blendMode = (I32)additive + 1;
    void* pLayer = sub_09fa100(pAc, m_layer);
    if (pLayer == NULL) {
        RECON_ASSERT(req.m_layer != 0, "params.m_layer != DC::kAnimateLayerFullBody && \"No base layer?!?\"",
                     SS_ANIMATE_FILE, "HookFadeToState", 0x36d);
        pLayer = sub_09f9540(pAc, m_layer, blendMode, field_48);
        if (pLayer == NULL)
            return false;
    } else {
        RECON_ASSERT(sub_09c6e20(pLayer) == blendMode, "pLayer->GetBlendMode() == blendMode",
                     SS_ANIMATE_FILE, "HookFadeToState", 0x375);
    }
    sub_09ce110(pLayer, 0xff);
    sub_09f5120((AnimLayer*)pLayer, req.field_60, req.m_fadeIn, true);

    Unk_FadeToStateParams fp;
    const U32 one = 0x3f800000;
    fp.m_words[0] = one; fp.m_words[1] = 0;  fp.m_words[2] = 0;  fp.m_words[3] = 0;
    fp.m_words[4] = 0;   fp.m_words[5] = one;
    fp.m_words[6] = 0;   fp.m_words[7] = 0;
    fp.m_words[8] = 0;   fp.m_words[9] = 0;
    fp.m_words[10] = one;
    fp.m_words[12] = 0;  fp.m_words[13] = 0;
    fp.m_words[14] = 0;  fp.m_words[15] = one;
    fp.m_startPhase = req.m_startPhase;
    fp.m_fadeIn = req.m_fadeIn;
    fp.m_blendTime = (req.m_fadeInOverride != FLT_MAX) ? req.m_fadeInOverride : req.m_fadeIn;
    fp.field_b0[0] = 0; fp.field_b0[1] = 0; fp.field_b0[2] = 0; fp.field_b0[3] = 0;
    fp.field_c0 = 0;
    fp.field_c8 = 1;
    fp.m_flagsLo = (req.m_flags >> 10) & 4;
    if (pApRef) {
        fp.m_apRef = *pApRef;
        fp.m_flagsLo |= 0x80;
    }
    fp.m_flagsHi &= ~2;
    fp.m_apChannel = req.m_apRefChannel;
    U32 handle = sub_09cd0d0(pLayer, stateId, &fp);
    *pFadeHandle = handle;
    return handle != 0xffffff;
}

// @func 0x0075f650
// Slot +0x70 tail-calls AnimControl with the request's fade-out time (+0x68).
bool SsAnimate::vf_70()
{
    void* pAc = sub_07dcc00(GetOwner());
    return pAc && sub_09fb640(pAc, m_layer, 1, m_request.m_fadeOut);
}

// @func 0x0075f690
// Post-animation update.  a != 0: the script state is being left (pending
// request cancelled, slots +0x70 / +0x60).  a == 0: decide whether the
// animation keeps playing next frame; when it ends, wake the scripts.
void SsAnimate::sub_075f690(I32 a)
{
    Process* pOwner = GetOwner();
    if (*(float*)(*(char**)((char*)pOwner + 0xb0) + 0x18) == 0.0f)
        return;

    if (a != 0) {
        U8 f = m_flags;
        if (m_request.m_pending) {
            f &= ~2;
            m_flags = f;
            m_request.m_pending = false;
        }
        if (f & 2) {
            sub_075e760(1, "SsAnimate: [%s/%s] Exiting script state for '%s'\n", sub_075d740(),
                        sub_075d7e0(), Unk_IdName(m_request.m_animId));
            vf_70();
            vf_60();
            f = m_flags;
        }
        if ((f & 2) == 0 && (m_request.m_flags & 0x20000)) {
            g_158a680 = 1;
            f = m_flags;
        }
        m_flags = f & ~2;
        return;
    }

    if (!vf_80() && m_layer == 0x7339d08c)
        return;
    if (m_request.m_stateId == 0)
        return;
    bool playing = sub_075db90();
    m_flags = ((m_flags & ~2) | (playing << 1)) ^ 2;
    sub_075e760(3, "SsAnimate: [%s/%s] EXEC '%s' PostAnimUpdate (%s be animating next frame)\n",
                sub_075d740(), sub_075d7e0(), Unk_IdName(m_request.m_animId),
                (m_flags & 2) ? "WON'T" : "will");
    if (m_flags & 2) {
        sub_075e760(1, "SsAnimate: [%s/%s] WAKING SCRIPTS ON ANIMATION END. Request = '%s', IsStarted = %s\n",
                    sub_075d740(), sub_075d7e0(), Unk_IdName(m_request.m_animId),
                    (Unk_ActionFlags(m_action) & 2) ? "true" : "false");
        NotifyAnimationDone();
    }
    SendCameraUpdate();
    vf_50(m_request.m_flags & 1);
}

// Camera / animation update record passed to sub_073d790. [V offsets]
struct Unk_CameraAnimUpdate
{
    Unk_ProcessHandleRec* m_pRec;   // +0x00
    U32  m_pid;                     // +0x08
    U32  pad_0c;
    U32  m_layerIndex;              // +0x10 layer +0x20
    U32  field_14;
    U32  field_18;
    U32  field_1c;
    U8   field_20;
    U8   pad_21[7];
    U32  field_28;
    U32  field_2c;
};

// @func 0x0075fb20
void SsAnimate::SendCameraUpdate()
{
    if (m_flags & 4)
        return;
    void* pAc = sub_07dcc00(GetOwner());
    RECON_ASSERT(pAc, "pAnimControl", SS_ANIMATE_FILE, "SendCameraUpdate", 0x3fb);
    U32 cam = vf_78();
    sub_07414f0(pAc, Unk_OwnerFrame(GetOwner()), cam, m_request.field_104, 0);
    char* pLayer = (char*)sub_09fa100(pAc, m_layer);
    RECON_ASSERT(pLayer, "pLayer", SS_ANIMATE_FILE, "SendCameraUpdate", 0x401);
    char* pFade = (char*)sub_09cdfa0(pLayer, m_fadeHandle);
    if (pFade) {
        Process* pOwner = GetOwner();
        Unk_CameraAnimUpdate u;
        u.m_pRec = pOwner->m_pHandle;
        u.m_pid = pOwner->field_8c;
        u.m_layerIndex = pLayer ? *(U32*)(pLayer + 0x20) : 0;
        u.field_14 = *(U32*)(pFade + 0x164);
        u.field_20 = (m_request.m_flags >> 14) & 1;
        u.field_18 = 0;
        u.field_1c = 1;
        u.field_28 = cam;
        u.field_2c = m_request.field_104;
        sub_073d790(0, &u);
    }
}

// @func 0x0075fcc0
// Slot +0x58 (a tail call).
void SsAnimate::vf_58()
{
    sub_075fcd0();
}

// @func 0x0075fcd0
// Enter the script state: send 0xc132c051 to the owner.
void SsAnimate::sub_075fcd0()
{
    sub_075e760(1, "SsAnimate: [%s/%s] On enter script state for '%s'\n", sub_075d740(), sub_075d7e0(),
                Unk_IdName(m_request.m_animId));
    Process* pCtx = GetContextProcess();
    Unk_SendEvent(GetOwner(), 0xc132c051, pCtx);
}

// @func 0x0075fe90
// Slot +0x60 (a tail call).
void SsAnimate::vf_60()
{
    sub_075fea0();
}

// @func 0x0075fea0
// Leave the script state: send 0x89bc72b5 to the owner, then either stop the
// action (animation finished) or force the stop (still playing); finally reset
// the request to its defaults.
void SsAnimate::sub_075fea0()
{
    Process* p = m_pOwnerRec ? m_pOwnerRec->m_pProcess : NULL;
    if (m_pOwnerRec && m_ownerPid && p && p->field_8c == m_ownerPid) {
        Process* pCtx = GetContextProcess();
        Unk_SendEvent(GetOwner(), 0x89bc72b5, pCtx);
        sub_075e760(1, "SsAnimate: [%s/%s] On exit script state for '%s'\n", sub_075d740(),
                    sub_075d7e0(), Unk_IdName(m_request.m_animId));
        bool playing = sub_075daa0();
        const char* owner = sub_075d740();
        const char* layer = sub_075d7e0();
        const char* started = (Unk_ActionFlags(m_action) & 2) ? "true" : "false";
        if (!playing) {
            sub_075e760(1, "SsAnimate: [%s/%s] Stopping Animation action. Request = '%s', IsStarted = %s\n",
                        owner, layer, Unk_IdName(m_request.m_animId), started);
            sub_076ed10(&m_action, 0x6f86970a);
        } else {
            sub_075e760(1, "SsAnimate: [%s/%s] FORCED TO STOP ANIMATION. Request = '%s', IsStarted = %s\n",
                        owner, layer, Unk_IdName(m_request.m_animId), started);
            NotifyAnimationDone();
            vf_70();
        }
    }
    m_request = Unk_SsAnimateRequest();
    m_flags &= ~8;
}

// ===========================================================================
// Event handlers (controller side)
// ===========================================================================

// @func 0x00760410
const char* sub_0760410(Unk_SsAnimateController* p)
{
    Process* pOwner = p->GetOwner();
    if (pOwner == NULL)
        return "<null owner>";
    return pOwner->vf_30();
}

// @func 0x00760440
// DcLayerToScriptControllerIndices (assert function name): DC layer -> [first, last).
// Q14: the layer tests (distinct constants) are written 0, 1, 2; clang emits them reversed (2, 1, 0) [V].
void sub_0760440(I32 layer, const Unk_SsAnimateIndices* pIdx, I32* pFirst, I32* pLast)
{
    if (layer == 0) {
        I32 i = pIdx->m_fullBody;
        *pFirst = i;
        *pLast = i + 1;
        return;
    }
    if (layer == 1) {
        *pFirst = pIdx->m_layer1First;
        *pLast = pIdx->m_layer1Last;
        return;
    }
    if (layer == 2) {
        *pFirst = pIdx->m_layer2First;
        *pLast = pIdx->m_layer2Last;
        return;
    }
    RECON_ASSERTF(false, "false", SS_ANIMATE_FILE, "DcLayerToScriptControllerIndices", 0x46a,
                  "Invalid animate layer. See Ryan B. or Jason G.");
}

// @func 0x007604e0
// Would the animate event start?  Picks the animate as HandleEventAnimate does
// (non-full-body layers: the first free animate in the layer-1 range that
// accepts the request) and resolves a copy of the request.
bool IsEventAnimateValid(const Unk_Event* pEvent, Unk_SsAnimateController* pCtrl)
{
    RECON_ASSERT(pEvent->m_numParams == 1, "event.GetNumParams() == 1", SS_ANIMATE_FILE,
                 "IsEventAnimateValid", 0x472);
    const Unk_SsAnimateParams* p = (const Unk_SsAnimateParams*)sub_0becb50(Unk_EventParam(pEvent, 0));
    if (p == NULL) {
        RECON_ASSERT_FAIL("pParams", SS_ANIMATE_FILE, "IsEventAnimateValid", "", 0x475);
        return true;
    }
    Unk_SsAnimateIndices idx;
    pCtrl->GetIndices(&idx);
    SsAnimate* a;
    if (p->m_layer == 0) {
        a = pCtrl->GetAnimate(idx.m_fullBody);
    } else {
        if (idx.m_layer1Last <= idx.m_layer1First)
            return false;
        I32 i = idx.m_layer1First;
        for (;;) {
            a = pCtrl->GetAnimate(i);
            if (a && !a->vf_10()
                && a->RequestStartAnimation(*p, pEvent->m_senderRec, pEvent->m_senderPid) == 0)
                break;
            ++i;
            a = NULL;
            if (i >= idx.m_layer1Last)
                break;
        }
    }
    if (a == NULL)
        return false;
    Unk_SsAnimateRequest req;
    static_cast<Unk_SsAnimateParams&>(req) = *p;
    return a->sub_075e4c0(&req) == 0;
}

// @func 0x00760820
// HandleEventAnimate (assert function name): start the (animate ...) request
// of the event on the full-body animate, the first free layer-1 animate, or
// bind the owner to a cutscene controller.  Response: bool started.
void HandleEventAnimate(Unk_Event* pEvent, Unk_SsAnimateController* pCtrl)
{
    Unk_RespondBool(pEvent, false);
    Unk_SsAnimateIndices idx;
    pCtrl->GetIndices(&idx);
    RECON_ASSERT(pEvent->m_numParams == 1, "event.GetNumParams() == 1", SS_ANIMATE_FILE,
                 "HandleEventAnimate", 0x4a6);
    const Unk_SsAnimateParams* p = (const Unk_SsAnimateParams*)sub_0becb50(Unk_EventParam(pEvent, 0));
    if (p == NULL) {
        RECON_ASSERT_FAIL("pParams", SS_ANIMATE_FILE, "HandleEventAnimate", "", 0x4a9);
        Unk_RespondBool(pEvent, true);
        return;
    }
    const char* msg;
    if (p->m_cutsceneId == 0) {
        I32 r;
        if (p->m_layer == 0) {
            SsAnimate* a = pCtrl->GetAnimate(idx.m_fullBody);
            if (a == NULL) {
                Unk_RespondBool(pEvent, true);
                return;
            }
            r = a->RequestStartAnimation(*p, pEvent->m_senderRec, pEvent->m_senderPid);
        } else {
            for (I32 i = idx.m_layer1First;; ++i) {
                if (idx.m_layer1Last <= i)
                    return;
                SsAnimate* a = pCtrl->GetAnimate(i);
                if (a && !a->vf_10()
                    && (r = a->RequestStartAnimation(*p, pEvent->m_senderRec, pEvent->m_senderPid)) != 2)
                    break;
            }
        }
        switch (r) {
        case 0:
            Unk_RespondBool(pEvent, true);
            return;
        case 1:
            msg = "Animation or state '%s' NOT FOUND.\n";
            break;
        case 7:
            msg = "Controller for cutscene '%s' NOT FOUND.\n";
            break;
        case 8:
            msg = "Custom apReference channel '%s' NOT FOUND.\n";
            break;
        default:
            return;
        }
    } else {
        void* pController = sub_07553b0(p->m_animId);
        if (pController) {
            BindActor(pController, pCtrl->GetOwner(), p->m_cutsceneId, p, 0);
            sub_0755d00(pController);
            Unk_RespondBool(pEvent, true);
            return;
        }
        msg = "Controller for cutscene '%s' NOT FOUND.\n";
    }
    sub_0bedd70(msg, Unk_IdName(p->m_animId));
}

// Q14: choose the filtered traversal once per layer, keeping the per-animation
// owner lookup out of the unfiltered loop. The exclusive end is checked after
// each visit once the range is known to be nonempty.
template<class Apply>
static void VisitAnimations(Unk_SsAnimateController* ctrl, I32 first, I32 last, I32 filter, Apply apply)
{
    if (first >= last)
        return;
    if (filter != 0) {
        I32 i = first;
        do {
            SsAnimate* a = ctrl->GetAnimate(i);
            if (a && sub_07e1bc0(a->GetOwner(), filter, a->m_layer))
                apply(a);
        } while (++i != last);
    } else {
        I32 i = first;
        do {
            SsAnimate* a = ctrl->GetAnimate(i);
            if (a)
                apply(a);
        } while (++i != last);
    }
}

// @func 0x00760a30
// Stop animation (params: layer, optional fade-out time, optional filter).
void sub_0760a30(Unk_Event* pEvent, Unk_SsAnimateController* pCtrl)
{
    I16 n = pEvent->m_numParams;
    I32 layer = *(const I32*)&Unk_EventParam(pEvent, 0)->m_value;
    float fade = 0.0f;
    I32 filter = 0;
    if (n > 1) {
        fade = *(const float*)&pEvent->m_params[1].m_value;
        if (n > 2)
            filter = *(const I32*)&pEvent->m_params[2].m_value;
    }
    Unk_SsAnimateIndices idx;
    pCtrl->GetIndices(&idx);
    I32 first, last;
    sub_0760440(layer, &idx, &first, &last);
    // Q14: select the owner filter and fade mode outside the traversal.
    if (first >= last)
        return;
    auto fadeOut = [fade](SsAnimate* a) {
        a->m_flags |= 1;
        a->m_request.m_fadeOut = fade;
        sub_0776940(&g_1642b90, a->GetOwner(), 0, 0.0f);
    };
    auto stop = [](SsAnimate* a) {
        a->m_flags |= 1;
        sub_0776940(&g_1642b90, a->GetOwner(), 0, 0.0f);
    };
    if (filter != 0) {
        if (fade > 0.0f)
            VisitAnimations(pCtrl, first, last, filter, fadeOut);
        else
            VisitAnimations(pCtrl, first, last, filter, stop);
    } else {
        if (fade > 0.0f)
            VisitAnimations(pCtrl, first, last, 0, fadeOut);
        else
            VisitAnimations(pCtrl, first, last, 0, stop);
    }
}

// @func 0x00760cc0
// Set the playback speed (params: speed, layer, optional filter).
void sub_0760cc0(Unk_Event* pEvent, Unk_SsAnimateController* pCtrl)
{
    I16 n = pEvent->m_numParams;
    float speed = *(const float*)&Unk_EventParam(pEvent, 0)->m_value;
    I32 layer = *(const I32*)&Unk_EventParam(pEvent, 1)->m_value;
    I32 filter = 0;
    if (n > 2)
        filter = *(const I32*)&pEvent->m_params[2].m_value;
    Unk_SsAnimateIndices idx;
    pCtrl->GetIndices(&idx);
    I32 first, last;
    sub_0760440(layer, &idx, &first, &last);
    VisitAnimations(pCtrl, first, last, filter, [&](SsAnimate* a) {
        a->vf_38()->m_speed = speed;
    });
}

// @func 0x00760e40
// Set the current phase (params: phase, layer, optional filter).  The anim
// control is not null-checked (as compiled).
void sub_0760e40(Unk_Event* pEvent, Unk_SsAnimateController* pCtrl)
{
    I16 n = pEvent->m_numParams;
    float value = *(const float*)&Unk_EventParam(pEvent, 0)->m_value;
    I32 layer = *(const I32*)&Unk_EventParam(pEvent, 1)->m_value;
    I32 filter = 0;
    if (n > 2)
        filter = *(const I32*)&pEvent->m_params[2].m_value;
    Unk_SsAnimateIndices idx;
    pCtrl->GetIndices(&idx);
    I32 first, last;
    sub_0760440(layer, &idx, &first, &last);
    VisitAnimations(pCtrl, first, last, filter, [&](SsAnimate* a) {
        void* pLayer = sub_09fa100(sub_07dcc00(a->GetOwner()), a->m_layer);
        if (pLayer) {
            void* pInst = sub_09fbd50(pLayer);
            if (pInst)
                sub_09e2e60(pInst, value);
        }
    });
}

// @func 0x00761030
// Fade a layer (params: target, time, layer, optional filter).
void sub_0761030(Unk_Event* pEvent, Unk_SsAnimateController* pCtrl)
{
    I16 n = pEvent->m_numParams;
    float target = *(const float*)&Unk_EventParam(pEvent, 0)->m_value;
    float time = *(const float*)&Unk_EventParam(pEvent, 1)->m_value;
    I32 layer = *(const I32*)&Unk_EventParam(pEvent, 2)->m_value;
    I32 filter = 0;
    if (n > 3)
        filter = *(const I32*)&pEvent->m_params[3].m_value;
    Unk_SsAnimateIndices idx;
    pCtrl->GetIndices(&idx);
    I32 first, last;
    sub_0760440(layer, &idx, &first, &last);
    VisitAnimations(pCtrl, first, last, filter, [&](SsAnimate* a) {
        void* pAc = sub_07dcc00(a->GetOwner());
        if (pAc) {
            void* pLayer = sub_09fa100(pAc, a->m_layer);
            if (pLayer)
                sub_09f5120((AnimLayer*)pLayer, target, time, true);
        }
    });
}

// @func 0x00761230
// Set playback field_10 on every layer-2 animate.
void sub_0761230(Unk_Event* pEvent, Unk_SsAnimateController* pCtrl)
{
    float value = *(const float*)&Unk_EventParam(pEvent, 0)->m_value;
    Unk_SsAnimateIndices idx;
    pCtrl->GetIndices(&idx);
    // Q14: keep the layer end across playback calls and test the next index after each update.
    const I32 last = idx.m_layer2Last;
    I32 i = idx.m_layer2First;
    if (i >= last)
        return;
    do {
        SsAnimate* a = pCtrl->GetAnimate(i);
        if (a)
            a->vf_38()->field_10 = value;
    } while (++i < last);
}

// @func 0x007612c0
// Response: playback speed of the full-body animate (0 without one).
void sub_07612c0(Unk_Event* pEvent, Unk_SsAnimateController* pCtrl)
{
    Unk_SsAnimateIndices idx;
    pCtrl->GetIndices(&idx);
    SsAnimate* a = pCtrl->GetAnimate(idx.m_fullBody);
    float r = 0.0f;
    if (a)
        r = a->vf_38()->m_speed;
    Unk_RespondFloat(pEvent, r);
}

// @func 0x00761320
// Response: phase of the full-body animate (1.0 without a layer instance).
void sub_0761320(Unk_Event* pEvent, Unk_SsAnimateController* pCtrl)
{
    Unk_SsAnimateIndices idx;
    pCtrl->GetIndices(&idx);
    SsAnimate* a = pCtrl->GetAnimate(idx.m_fullBody);
    float r = 0.0f;
    if (a) {
        void* pAc = sub_07dcc00(a->GetOwner());
        r = 1.0f;
        if (pAc) {
            void* pLayer = sub_09fa100(pAc, a->m_layer);
            if (pLayer) {
                void* pInst = sub_09fbd50(pLayer);
                if (pInst)
                    r = sub_09e2e50(pInst);
            }
        }
    }
    Unk_RespondFloat(pEvent, r);
}

// @func 0x007613d0
// As sub_0761320 with sub_09b6bb0.
void sub_07613d0(Unk_Event* pEvent, Unk_SsAnimateController* pCtrl)
{
    Unk_SsAnimateIndices idx;
    pCtrl->GetIndices(&idx);
    SsAnimate* a = pCtrl->GetAnimate(idx.m_fullBody);
    float r = 0.0f;
    if (a) {
        void* pAc = sub_07dcc00(a->GetOwner());
        r = 1.0f;
        if (pAc) {
            void* pLayer = sub_09fa100(pAc, a->m_layer);
            if (pLayer) {
                void* pInst = sub_09fbd50(pLayer);
                if (pInst)
                    r = sub_09b6bb0(pInst);
            }
        }
    }
    Unk_RespondFloat(pEvent, r);
}

// @func 0x00761480
// Log backend: level threshold g_1642b90+0x14 (or +0x10 when negative); with a
// context process only when it is selected (sub_001b080).  Prints to channel
// 0x11, then formats again into a local buffer that is not used (the second
// use of `args` is an original bug: the list was already consumed).
void sub_0761480(int level, const char* fmt, va_list args)
{
    const I32* pLevels = (const I32*)((const char*)&g_1642b90 + 0x10);
    I32 maxLevel = pLevels[1];
    if (maxLevel < 0)
        maxLevel = pLevels[0];
    Process* pCtx = GetContextProcess();
    if (pCtx == NULL) {
        if (maxLevel < level)
            return;
    } else {
        bool selected = sub_001b080(sub_0a73e90(), pCtx->m_pHandle, pCtx->field_8c);
        if (maxLevel < level || !selected)
            return;
    }
    Unk_MsgOutput* pOut = sub_0c845c0(0x11);
    pOut->vtbl->slot_30(pOut, fmt, args, NULL);
    if (sub_0866f70(pCtx)) {
        char buf[0xc00];
        vsnprintf(buf, sizeof(buf), fmt, args);
    }
}
