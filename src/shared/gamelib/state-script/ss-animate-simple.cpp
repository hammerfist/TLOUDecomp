// shared/src/gamelib/state-script/ss-animate-simple.cpp (TU 763, 0x7709f0..0x772db0).
// Reconstruction by recon-ss.  Path from the assert strings.
//
// The "simple" animate (Unk_SsAnimateSimple, vtable 0x14db3a0, name UNRESOLVED)
// plays a request directly on a simple anim-control layer (sub_09f9d20 finds,
// sub_09f9c90 creates one) instead of fading a pluggable state like SsAnimate
// (ss-animate.cpp).  TryHandleEvent dispatches the script events a controller
// forwards: animate, stop, speed / phase / fade setters and the get-animation-*
// queries, which only apply to the base layer ("animate-layer partial" is
// refused).
//
// As in ss-animate.cpp, '%s' arguments that print an animation id receive "".
#include <float.h>
#include <stdarg.h>

#include "unk/assert.h"
#include "unk/bound-frame.h"
#include "unk/process.h"
#include "unk/state-script.h"

// 0x9f5120 (tu_1111), as declared in unk/anim-layer.h.
class AnimLayer;
void sub_09f5120(AnimLayer* pLayer, float target, float time, uint8_t mode);

#define SS_ANIMATE_SIMPLE_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/state-script/ss-animate-simple.cpp"
#define SS_BASE_LAYER 0x7339d08c   // "base"

// ---------------------------------------------------------------------------
// External functions (signatures from the call sites here).
// ---------------------------------------------------------------------------
void*  sub_07dcc00(Process* pObj);                               // anim control of a game object
void*  sub_09f9d20(void* pAnimControl, StringId32 layer);        // simple layer by id
void*  sub_09f9c90(void* pAnimControl, StringId32 layer);        // create a simple layer
void*  sub_09fa9e0(void* pAnimControl, StringId32 layer);
void   sub_09f9460(void* pAnimControl, StringId32 layer, U32 a, U32 b);
void*  sub_09fab70(void* pAnimControl, StringId32 layer);        // const variant of sub_09f9d20 [I]
void*  sub_09b5ef0(void* pLayer);                                // current instance of a simple layer
void*  sub_09b5ee0(void* pLayer);                                // const variant [I]
void*  sub_09f99e0(void* pAnimControl, StringId32 animId);       // animation by id
float  sub_09dc500(void* pAnim);                                 // duration
void   sub_09f5190(float a, void* pLayer);
bool   sub_09e1050(void* pLayer, StringId32 animId, const void* pPlayParams);
void*  sub_09e1350(void* pLayer, U32 a);
void   sub_09e0380(void* p, U32 a);
float  sub_09d0690(void* pInst);                                 // frame
float  sub_09e0140(void* pInst);                                 // phase
void   sub_09d0710(float speed, void* pInst);                    // set speed
void   sub_09d0790(void* pInst, const BoundFrame* pFrame);       // set apReference
bool   sub_09d0780(void* pInst);
void   sub_09e01f0(float phase, void* pInst, U32 a);             // set phase
bool   sub_09e03a0(void* pInst);
bool   sub_09e68f0(void* pLayer, const Locator* pAp, Locator* pOut);
void   sub_09e6a60(void* pInst, const Locator* pAp, Locator* pOut);
void   sub_09fb5e0(float a, float fade, void* pAnimControl, StringId32 layer, bool b);
void   sub_07cdd90(Process* pObj, const Locator* pLoc);
bool   sub_07e1bc0(Process* pObj, I32 filter, StringId32 layer);
void   sub_07414f0(void* pAnimControl, BoundFrame* pFrame, U32 a, U32 b, U32 c);
void   sub_073d790(U64 a, const void* pUpdate);
void*  sub_07553b0(StringId32 id);                               // cutscene controller
void   BindActor(void* pController, Process* pActor, U32 id, const Unk_SsAnimateParams* pParams, U32 a);
void   sub_0755d00(void* pController);
void   sub_0776940(Unk_SsManager* pMgr, Process* pObj, StringId32 animId, float duration);
void   sub_0777390(Unk_SsManager* pMgr, StringId32 msg, const Unk_BoxedValue* p0,
                   const Unk_BoxedValue* p1, const Unk_BoxedValue* p2, const Unk_BoxedValue* p3); // broadcast
void*  sub_0becb50(const Unk_BoxedValue* v);                     // BoxedValue::GetPointer
void   sub_0becb40(void** p, void* v);                           // boxedvalue.cpp: store pointer
void   sub_0bedd70(const char* fmt, ...);                        // error print
Unk_BoxedValue* sub_0a71ca0(Unk_BoxedValue* ret, Unk_ProcessHandleRec* senderRec, U32 senderPid,
                            StringId32 msg, Unk_ProcessHandleRec* targetRec, U32 targetPid,
                            const Unk_BoxedValue* p0, const Unk_BoxedValue* p1,
                            const Unk_BoxedValue* p2, const Unk_BoxedValue* p3);
extern U8 g_1645261;

// ---------------------------------------------------------------------------
// Local helpers (INFERRED; inlined code in the original).
// ---------------------------------------------------------------------------
static inline const char* Unk_IdName(StringId32) { return ""; }

static inline BoundFrame* Unk_OwnerFrame(Process* p) { return (BoundFrame*)((char*)p + 0xd0); }

template <class R, class A>
static inline R Unk_OwnerSlot(Process* p, unsigned off, A a)
{
    typedef R (*Fn)(Process*, A);
    return (*(Fn const*)(*(char* const*)p + off))(p, a);
}
static inline void Unk_OwnerSlot0(Process* p, unsigned off)
{
    typedef void (*Fn)(Process*);
    (*(Fn const*)(*(char* const*)p + off))(p);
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

// Event 0x89bc72b5 (animation stopped) / 0xc132c051 (started) to the owner from
// the context process, parameter: "is the base layer" (bool).
static inline void Unk_SendLayerEvent(Process* pTarget, StringId32 msg, StringId32 layer)
{
    Process* pCtx = GetContextProcess();
    Unk_BoxedValue r, p0, p1, p2, p3;
    *(U8*)&p0.m_value = layer == SS_BASE_LAYER;
    p0.m_type = 1;
    p1.m_value = 0; p1.m_type = 0;
    p2.m_value = 0; p2.m_type = 0;
    p3.m_value = 0; p3.m_type = 0;
    sub_0a71ca0(&r, pCtx ? pCtx->m_pHandle : NULL, pCtx ? pCtx->field_8c : 0, msg,
                pTarget ? pTarget->m_pHandle : NULL, pTarget ? pTarget->field_8c : 0,
                &p0, &p1, &p2, &p3);
}

// Play parameters for sub_09e1050 (0x90 bytes on the stack).  [V offsets]
struct Unk_SimplePlayParams
{
    U8         field_00;      // +0x00 2
    U8         pad_01[3];
    float      m_startPhase;  // +0x04
    float      m_fadeIn;      // +0x08
    float      m_speed;       // +0x0c
    float      field_10;      // +0x10 params +0x60
    U8         m_loopForced;  // +0x14 params bit1
    U8         field_15;      // +0x15 params bit12
    U8         field_16;
    U8         m_loop;        // +0x17 params bit0
    U8         m_userApRef;   // +0x18 sub_075d1d0 result
    U8         field_19;      // +0x19 params bit9
    U8         field_1a;      // +0x1a params bit10
    U8         pad_1b[5];
    BoundFrame m_apRef;       // +0x20
    I32        m_startMode;   // +0x80
    float      field_84;      // +0x84 0.3
    U8         field_88;      // +0x88 2
    U8         field_89;
    U8         pad_8a[6];
};

// Camera / animation update record passed to sub_073d790 (as in ss-animate.cpp).
struct Unk_CameraAnimUpdate
{
    Unk_ProcessHandleRec* m_pRec;   // +0x00
    U32  m_pid;                     // +0x08
    U32  pad_0c;
    U32  m_layerIndex;              // +0x10 layer +0x20
    U32  field_14;
    U32  field_18;                  // instance +0x9b (byte)
    U32  field_1c;                  // 2
    U8   field_20;                  // flags bit6
    U8   pad_21[7];
    U32  field_28;
    U32  field_2c;                  // field_48
};

// ===========================================================================
// Unk_SsAnimateSimple
// ===========================================================================

// @func 0x007709f0
Unk_SsAnimateSimple::Unk_SsAnimateSimple()
{
    m_layer = 0;
    m_additive = false;
    sub_076e9c0(&m_action);
    m_phase = 0.0f;
    field_44 = 2;
    m_flags = 0;
}

// @func 0x00770a50 sym=_ZN19Unk_SsAnimateSimpleD0Ev
// @func 0x00770a40
Unk_SsAnimateSimple::~Unk_SsAnimateSimple()
{
}

// @func 0x00770a60
// Bind to the owner and layer; the apReference starts at the owner's frame.
U64 Unk_SsAnimateSimple::sub_0770a60(Process* pOwner, StringId32 layer, bool additive)
{
    if (pOwner && sub_07dcc00(pOwner)) {
        m_layer = layer;
        m_additive = additive;
        field_48 = 0;
        // Owner handle: both words are read before either is stored [V 0x770a98].
        Unk_ProcessHandleRec* pRec = pOwner->m_pHandle;
        U32 id = pOwner->field_8c;
        m_action.m_pProcessRec = pRec;
        m_action.m_processId = id;
        m_phase = 0.0f;
        m_endFraction = 0.0f;
        m_flags = 0;
        m_apReference = *Unk_OwnerFrame(pOwner);
    }
    return 0;
}

// @func 0x00770ae0
void Unk_SsAnimateSimple::sub_0770ae0()
{
}

// @func 0x00770af0
// Build an "animate" event (0x9a3f435) carrying pParams and handle it.
void Unk_SsAnimateSimple::sub_0770af0(Process* pOwner, const Unk_SsAnimateParams* pParams)
{
    Process* pCtx = GetContextProcess();
    Unk_Event ev;
    sub_00134e0(&ev, 0x9a3f435, pCtx ? pCtx->m_pHandle : NULL, pCtx ? pCtx->field_8c : 0);
    Unk_BoxedValue v;
    v.m_type = 0xf;
    sub_0becb40((void**)&v, (void*)pParams);
    // Event::PushParam (.\ndlib/process/event.h), inlined.
    RECON_ASSERT(ev.m_numParams < 0x40, "m_numParams < kMaxFixedParams", ".\\ndlib/process/event.h",
                 "PushParam", 0xb8);
    ev.m_params[ev.m_numParams] = v;
    ev.m_numParams++;
    HandleEventAnimate(pOwner, &ev);
    sub_0a72680(&ev);
}

// @func 0x00770be0 sym=_ZN19Unk_SsAnimateSimple18HandleEventAnimateEP7ProcessPK9Unk_Event
// HandleEventAnimate (assert function name): play the event's request on this
// layer.  Creates the base layer when missing; refuses a layer whose blend mode
// does not match m_additive.  Returns true when the animation started.
bool Unk_SsAnimateSimple::HandleEventAnimate(Process* pOwner, const Unk_Event* pEvent)
{
    const char* fmt;
    const char* arg;
    if (pOwner == NULL) {
        arg = "<null>";
        fmt = "(animate): object '%s' has no AnimControl\n";
        goto fail;
    }
    {
        void* pAc = sub_07dcc00(pOwner);
        if (pAc == NULL) {
            arg = pOwner->vf_30();
            fmt = "(animate): object '%s' has no AnimControl\n";
            goto fail;
        }
        if (sub_09fa9e0(pAc, SS_BASE_LAYER) == NULL)
            sub_09f9460(pAc, SS_BASE_LAYER, 1, 0);
        RECON_ASSERT(pEvent->m_numParams == 1, "event.GetNumParams() == 1", SS_ANIMATE_SIMPLE_FILE,
                     "HandleEventAnimate", 0x103);
        const Unk_SsAnimateParams* p = (const Unk_SsAnimateParams*)sub_0becb50(Unk_EventParam(pEvent, 0));
        RECON_ASSERT(p, "pParams", SS_ANIMATE_SIMPLE_FILE, "HandleEventAnimate", 0x105);
        StringId32 animId = p->m_animId;
        if (animId == 0) {
            sub_0bedd70("(animate): animation name is null (object %s)\n", pOwner->vf_30());
            return false;
        }
        char* pAnim = (char*)sub_09f99e0(pAc, animId);
        if (pAnim == NULL) {
            fmt = "(animate): cannot find animation '%s'\n";
            arg = Unk_IdName(animId);
            goto fail;
        }

        U32 flags = p->m_flags;
        float speed = p->m_speed;
        float fadeIn = p->m_fadeIn;
        BoundFrame apRef;
        bool userAp = sub_075d1d0(p, &apRef, pOwner, NULL);
        I32 startMode = p->m_startMode;
        float startPhase = p->m_startPhase;
        float dur = sub_09dc500(pAnim);
        float fadeOut = p->m_fadeOut;
        m_fadeOut = fadeOut;
        field_44 = p->field_20;
        float frac = 1.0f;
        if (0.0f < dur && 0.0f < fadeOut) {
            float rest = dur - fadeOut;
            frac = (rest > 0.0f ? rest : 0.0f) / dur;
        }
        m_endFraction = frac;
        if (Unk_ActionFlags(m_action) & 2)
            Unk_SendLayerEvent(pOwner, 0x89bc72b5, m_layer);
        sub_076ed10(&m_action, 0x6f86970a);
        U8 f = m_flags;
        m_flags = f & 0x68;
        m_phase = startPhase;
        field_48 = p->field_54;
        m_flags = (f & 0x28) | ((p->m_flags >> 8) & 0x40);
        if (((*(U32*)(pAnim + 0x24) >> 1) & 1) != (U32)m_additive)
            return false;

        char* pLayer = (char*)sub_09f9d20(pAc, m_layer);
        if (pLayer == NULL) {
            pLayer = (char*)sub_09f9c90(pAc, m_layer);
            if (pLayer == NULL) {
                fmt = "(animate): Error finding/creating Simple Layer for animation '%s'\n";
                arg = Unk_IdName(animId);
                goto fail;
            }
            sub_09f5190(0.0f, pLayer);
        }
        *(U64*)(pLayer + 0x98) = p->field_e0;
        *(U64*)(pLayer + 0xa0) = p->field_e8;

        Unk_SimplePlayParams pp;
        pp.field_00 = 2;
        pp.m_startPhase = startPhase;
        pp.m_fadeIn = fadeIn;
        pp.m_speed = speed;
        pp.field_10 = p->field_60;
        pp.m_loopForced = (flags >> 1) & 1;
        pp.field_15 = (p->m_flags >> 12) & 1;
        pp.field_16 = 0;
        pp.m_loop = flags & 1;
        pp.m_userApRef = userAp;
        pp.field_19 = (flags >> 9) & 1;
        pp.field_1a = (p->m_flags >> 10) & 1;
        pp.m_apRef = apRef;
        pp.m_startMode = startMode;
        pp.field_84 = 0.3f;
        pp.field_88 = 2;
        pp.field_89 = 0;
        if (!sub_09e1050(pLayer, animId, &pp)) {
            sub_0bedd70("(animate): Object %s FAILED to play animation '%s'\n", pOwner->vf_30(),
                        Unk_IdName(animId));
            return false;
        }
        m_apReference = *Unk_OwnerFrame(pOwner);
        if ((*(U8*)(pAnim + 0x24) & 1) && (p->m_flags & 4)) {
            void* q = sub_09e1350(pLayer, 0);
            if (q)
                sub_09e0380(q, 0);
        }
        if (g_1645261 == 0)
            Unk_OwnerSlot<void, RigidBody*>(pOwner, 0x1a8, apRef.m_handle.ToBody());
        Unk_SendLayerEvent(pOwner, 0xc132c051, m_layer);
        sub_076ea40(&m_action, pEvent->m_senderRec, pEvent->m_senderPid, p->field_30);
        sub_076ea00(&m_action, (p->m_flags & 0x18) != 0);
        U8 g = m_flags & ~1;
        U8 b0 = (p->m_flags >> 3) & 1;
        U8 b1 = (p->m_flags >> 3) & 2;
        U8 b4 = (p->m_flags >> 11) & 0x10;
        U8 b5 = (p->m_flags >> 13) & 0x20;
        m_flags = g | b0;
        m_flags = (g & 0xfd) | b0 | b1;
        m_flags = (g & 0xed) | b0 | b1 | b4;
        m_flags = (g & 0xcd) | b0 | b1 | b4 | b5;
        m_flags = (g & 0x4d) | b0 | b1 | b4 | b5 | ((p->m_flags >> 16) & 0x80);
        if (p->m_flags & 0x80)
            sub_0776940(&g_1642b90, pOwner, animId, dur);
        return true;
    }
fail:
    sub_0bedd70(fmt, arg);
    return false;
}

// ===========================================================================
// Event handlers
// ===========================================================================

// @func 0x007717b0 sym=_ZL11sub_07717b0P9Unk_EventP23Unk_SsAnimateController
// Its asserts name it HandleEventAnimate (__FUNCTION__), like the member at
// 0x770be0 and TU 755's 0x760820; kept as sub_ here to keep curated names unique.
// Controller side: bind to a
// cutscene, or play on the first simple animate of the layer range that accepts
// it (layer 1 only on layers that are not playing).  Response: bool.
// Internal linkage: TU 755 defines a global HandleEventAnimate with the same
// signature (0x760820).  noinline: the original kept it out of line (INFERRED attribute).
static __attribute__((noinline)) bool sub_07717b0(Unk_Event* pEvent, Unk_SsAnimateController* pCtrl)
{
    Unk_RespondBool(pEvent, false);
    Unk_SsAnimateIndices idx;
    pCtrl->GetIndices(&idx);
    RECON_ASSERT(pEvent->m_numParams == 1, "event.GetNumParams() == 1", SS_ANIMATE_SIMPLE_FILE,
                 "HandleEventAnimate", 0xbd);
    const Unk_SsAnimateParams* p = (const Unk_SsAnimateParams*)sub_0becb50(Unk_EventParam(pEvent, 0));
    RECON_ASSERT(p, "pParams", SS_ANIMATE_SIMPLE_FILE, "HandleEventAnimate", 0xbf);
    Process* pOwner = pCtrl->GetOwner();
    Unk_OwnerSlot0(pOwner, 0x248);
    if (p->m_cutsceneId != 0) {
        void* pController = sub_07553b0(p->m_animId);
        if (pController == NULL)
            return false;
        BindActor(pController, pOwner, p->m_cutsceneId, p, 0);
        sub_0755d00(pController);
        Unk_RespondBool(pEvent, true);
        return true;
    }
    I32 first, last;
    sub_0760440(p->m_layer, &idx, &first, &last);
    for (I32 i = first; i < last; ++i) {
        Unk_SsAnimateSimple* s = pCtrl->GetSimple(i);
        if (s == NULL)
            continue;
        if (p->m_layer == 1 && (pOwner == NULL || !s->sub_07725f0(pOwner)))
            continue;
        if (s->HandleEventAnimate(pOwner, pEvent)) {
            Unk_RespondBool(pEvent, true);
            return true;
        }
    }
    return false;
}

// @func 0x00771a20
// Stop (params: layer, optional fade time, optional filter).  Returns whether
// any simple animate was stopped.
bool sub_0771a20(Unk_Event* pEvent, Unk_SsAnimateController* pCtrl)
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
    Process* pOwner = pCtrl->GetOwner();
    void* pAc = pOwner ? sub_07dcc00(pOwner) : NULL;
    bool any = false;
    for (I32 i = first; i < last; ++i) {
        Unk_SsAnimateSimple* s = pCtrl->GetSimple(i);
        if (s == NULL)
            continue;
        if (filter != 0 && !sub_07e1bc0(pOwner, filter, s->m_layer))
            continue;
        if (Unk_ActionFlags(s->m_action) & 2)
            Unk_SendLayerEvent(pOwner, 0x89bc72b5, s->m_layer);
        sub_09fb5e0(0.0f, fade, pAc, s->m_layer, true);
        s->m_flags |= 4;
        any = true;
        if (pAc) {
            void* pLayer = sub_09f9d20(pAc, s->m_layer);
            if (pLayer) {
                void* pInst = sub_09b5ef0(pLayer);
                if (pInst)
                    sub_09d0710(0.0f, pInst);
            }
        }
    }
    return any;
}

// @func 0x00771e10
// Set speed (params: speed, layer, optional filter).  Response: bool.
bool sub_0771e10(Unk_Event* pEvent, Unk_SsAnimateController* pCtrl)
{
    Process* pOwner = pCtrl->GetOwner();
    void* pAc = pOwner ? sub_07dcc00(pOwner) : NULL;
    float speed = *(const float*)&Unk_EventParam(pEvent, 0)->m_value;
    I32 layer = *(const I32*)&Unk_EventParam(pEvent, 1)->m_value;
    if (speed != 0.0f)
        Unk_OwnerSlot0(pOwner, 0x248);
    I32 filter = 0;
    if (pEvent->m_numParams > 2)
        filter = *(const I32*)&pEvent->m_params[2].m_value;
    Unk_SsAnimateIndices idx;
    pCtrl->GetIndices(&idx);
    I32 first, last;
    sub_0760440(layer, &idx, &first, &last);
    bool any = false;
    for (I32 i = first; i < last; ++i) {
        Unk_SsAnimateSimple* s = pCtrl->GetSimple(i);
        if (s == NULL)
            continue;
        if (filter != 0 && !sub_07e1bc0(pOwner, filter, s->m_layer))
            continue;
        void* pLayer = sub_09f9d20(pAc, s->m_layer);
        any = true;
        if (pLayer) {
            void* pInst = sub_09b5ef0(pLayer);
            if (pInst)
                sub_09d0710(speed, pInst);
        }
    }
    Unk_RespondBool(pEvent, any);
    return any;
}

// @func 0x00771ff0
// Set phase (params: phase, layer, optional filter).  Response: bool.
bool sub_0771ff0(Unk_Event* pEvent, Unk_SsAnimateController* pCtrl)
{
    Process* pOwner = pCtrl->GetOwner();
    void* pAc = pOwner ? sub_07dcc00(pOwner) : NULL;
    float phase = *(const float*)&Unk_EventParam(pEvent, 0)->m_value;
    I32 layer = *(const I32*)&Unk_EventParam(pEvent, 1)->m_value;
    I32 filter = 0;
    if (pEvent->m_numParams > 2)
        filter = *(const I32*)&pEvent->m_params[2].m_value;
    Unk_SsAnimateIndices idx;
    pCtrl->GetIndices(&idx);
    I32 first, last;
    sub_0760440(layer, &idx, &first, &last);
    bool any = false;
    for (I32 i = first; i < last; ++i) {
        Unk_SsAnimateSimple* s = pCtrl->GetSimple(i);
        if (s == NULL)
            continue;
        if (filter != 0 && !sub_07e1bc0(pOwner, filter, s->m_layer))
            continue;
        void* pLayer = sub_09f9d20(pAc, s->m_layer);
        any = true;
        if (pLayer) {
            void* pInst = sub_09b5ef0(pLayer);
            if (pInst)
                sub_09e01f0(phase, pInst, 0);
        }
    }
    Unk_RespondBool(pEvent, any);
    return any;
}

// @func 0x007721b0
// Fade a layer (params: target, time, layer, optional filter).  Response: bool.
bool sub_07721b0(Unk_Event* pEvent, Unk_SsAnimateController* pCtrl)
{
    Process* pOwner = pCtrl->GetOwner();
    void* pAc = pOwner ? sub_07dcc00(pOwner) : NULL;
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
    bool any = false;
    for (I32 i = first; i < last; ++i) {
        Unk_SsAnimateSimple* s = pCtrl->GetSimple(i);
        if (s == NULL)
            continue;
        if (filter != 0 && !sub_07e1bc0(pOwner, filter, s->m_layer))
            continue;
        void* pLayer = sub_09f9d20(pAc, s->m_layer);
        any = true;
        if (pLayer)
            sub_09f5120((AnimLayer*)pLayer, target, time, true);
    }
    Unk_RespondBool(pEvent, any);
    return any;
}

// @func 0x00772390
// get-animation-speed (base layer only).
bool sub_0772390(Unk_Event* pEvent, Unk_SsAnimateController* pCtrl)
{
    Process* pOwner = pCtrl->GetOwner();
    void* pAc = pOwner ? sub_07dcc00(pOwner) : NULL;
    if (*(const I32*)&Unk_EventParam(pEvent, 0)->m_value == 1) {
        sub_0bedd70("(get-animation-speed): (animate-layer partial) not valid with call to get-animation-phase\n");
        return false;
    }
    void* pLayer = sub_09f9d20(pAc, SS_BASE_LAYER);
    if (pLayer) {
        char* pInst = (char*)sub_09b5ef0(pLayer);
        if (pInst)
            Unk_RespondFloat(pEvent, *(float*)(pInst + 0x88));
    }
    return true;
}

// @func 0x00772420
// get-animation-phase (base layer only).
bool sub_0772420(Unk_Event* pEvent, Unk_SsAnimateController* pCtrl)
{
    Process* pOwner = pCtrl->GetOwner();
    void* pAc = pOwner ? sub_07dcc00(pOwner) : NULL;
    if (*(const I32*)&Unk_EventParam(pEvent, 0)->m_value == 1) {
        sub_0bedd70("(get-animation-phase): (animate-layer partial) not valid with call to get-animation-phase\n");
        return false;
    }
    void* pLayer = sub_09f9d20(pAc, SS_BASE_LAYER);
    if (pLayer) {
        void* pInst = sub_09b5ef0(pLayer);
        if (pInst)
            Unk_RespondFloat(pEvent, sub_09e0140(pInst));
    }
    return true;
}

// @func 0x007724c0
// get-animation-frame (base layer only).
bool sub_07724c0(Unk_Event* pEvent, Unk_SsAnimateController* pCtrl)
{
    Process* pOwner = pCtrl->GetOwner();
    void* pAc = pOwner ? sub_07dcc00(pOwner) : NULL;
    if (*(const I32*)&Unk_EventParam(pEvent, 0)->m_value == 1) {
        sub_0bedd70("(get-animation-frame): (animate-layer partial) not valid with call to get-animation-frame\n");
        return false;
    }
    void* pLayer = sub_09f9d20(pAc, SS_BASE_LAYER);
    if (pLayer) {
        void* pInst = sub_09b5ef0(pLayer);
        if (pInst)
            Unk_RespondFloat(pEvent, sub_09d0690(pInst));
    }
    return true;
}

// @func 0x00771350
// Dispatch a script event to the simple animates of a controller.  Returns
// whether the event was handled.
bool TryHandleEvent(Unk_Event* pEvent, Unk_SsAnimateController* pCtrl)
{
    switch (pEvent->m_message) {
    case 0x8c87ce3f:
        return sub_0771ff0(pEvent, pCtrl);
    case 0xaf4a581f:
        return sub_0771e10(pEvent, pCtrl);
    case 0xd9cb0c6d:
        return sub_0771a20(pEvent, pCtrl);
    case 0xf946d2c9:
        return sub_07724c0(pEvent, pCtrl);
    case 0x5516acb:
        return sub_0772420(pEvent, pCtrl);
    case 0x269cfceb:
        return sub_0772390(pEvent, pCtrl);
    case 0x9a3f435:
        return sub_07717b0(pEvent, pCtrl);
    case 0x48582245:
        return sub_07721b0(pEvent, pCtrl);
    case 0xac9cdf4: {
        RECON_ASSERT_FAIL("!\"The ss-on-unbind event is never used (right?!)\"", SS_ANIMATE_SIMPLE_FILE,
                          "TryHandleEvent", "", 0x8a);
        Process* pOwner = pCtrl->GetOwner();
        if (pOwner == NULL)
            return false;
        void* pAc = sub_07dcc00(pOwner);
        if (pAc == NULL)
            return false;
        Unk_SsAnimateIndices idx;
        pCtrl->GetIndices(&idx);
        I32 first, last;
        sub_0760440(2, &idx, &first, &last);
        for (I32 i = first; i < last; ++i) {
            Unk_SsAnimateSimple* s = pCtrl->GetSimple(i);
            if (s == NULL)
                continue;
            s->m_flags |= 4;
            void* pLayer = sub_09f9d20(pAc, s->m_layer);
            if (pLayer) {
                void* pInst = sub_09b5ef0(pLayer);
                if (pInst)
                    sub_09d0710(0.0f, pInst);
            }
        }
        return false;
    }
    case 0x44cd74f9: {
        bool b = true;
        if (pEvent->m_numParams > 0)
            b = *(const U8*)&pEvent->m_params[0].m_value != 0;
        Unk_SsAnimateIndices idx;
        pCtrl->GetIndices(&idx);
        Unk_SsAnimateSimple* s = pCtrl->GetSimple(idx.m_fullBody);
        s->m_flags = (s->m_flags & 0xf7) | (b << 3);
        return true;
    }
    case 0x6d7dd92d: {
        Process* pOwner = pCtrl->GetOwner();
        void* pAc = pOwner ? sub_07dcc00(pOwner) : NULL;
        const BoundFrame* pFrame = (const BoundFrame*)sub_0becb50(Unk_EventParam(pEvent, 0));
        void* pInst = sub_09b5ef0(sub_09f9d20(pAc, SS_BASE_LAYER));
        if (pInst)
            sub_09d0790(pInst, pFrame);
        return true;
    }
    }
    return false;
}

// @func 0x00772560
// Set the apReference of the base layer's instance.
bool sub_0772560(void* pAnimControl, const BoundFrame* pFrame)
{
    void* pInst = sub_09b5ef0(sub_09f9d20(pAnimControl, SS_BASE_LAYER));
    if (pInst)
        sub_09d0790(pInst, pFrame);
    return true;
}

// @func 0x007725a0
void Unk_SsAnimateSimple::sub_07725a0(bool b)
{
    m_flags = (b << 3) | (m_flags & 0xf7);
}

// @func 0x007725b0
// Request a stop and set the layer's speed to 0.
void Unk_SsAnimateSimple::sub_07725b0(void* pAnimControl)
{
    m_flags |= 4;
    if (pAnimControl) {
        void* pLayer = sub_09f9d20(pAnimControl, m_layer);
        if (pLayer) {
            char* pInst = (char*)sub_09b5ef0(pLayer);
            if (pInst)
                sub_09d0710(0.0f, pInst);
        }
    }
}

// @func 0x007725f0
// The layer is free: no layer yet, or its field +0x84 is 0.
bool Unk_SsAnimateSimple::sub_07725f0(Process* pOwner)
{
    if (pOwner == NULL)
        return false;
    void* pAc = sub_07dcc00(pOwner);
    if (pAc == NULL)
        return false;
    char* pLayer = (char*)sub_09f9d20(pAc, m_layer);
    if (pLayer == NULL)
        return true;
    return *(I32*)(pLayer + 0x84) == 0;
}

// @func 0x00772640
// Per-frame update while the action is started: apply the apReference, send
// the camera update, track the phase and finish the action at the end (or the
// start, when playing backwards): broadcast 0x8506334e (object id, animation
// id), fade non-base layers out and stop or finish the action.
void Unk_SsAnimateSimple::sub_0772640(Process* pOwner)
{
    if (pOwner == NULL)
        return;
    void* pAc = sub_07dcc00(pOwner);
    if (pAc == NULL)
        return;
    if ((Unk_ActionFlags(m_action) & 2) == 0)
        return;
    pOwner->vf_30();   // result unused [V]
    bool stop = (m_flags & 4) != 0;
    if (stop)
        sub_0776940(&g_1642b90, pOwner, 0, 0.0f);
    char* pLayer = (char*)sub_09f9d20(pAc, m_layer);
    char* pInst = pLayer ? (char*)sub_09b5ef0(pLayer) : NULL;
    if (pInst == NULL) {
        sub_076ed10(&m_action, 0x6f86970a);
        return;
    }

    Locator ap = m_apReference.GetLocatorWs();
    Locator out;
    if (!sub_09d0780(pInst) || !sub_09e68f0(pLayer, &ap, &out)) {
        if ((m_flags & 0x20) == 0)
            goto camera;
        sub_09d0790(pInst, Unk_OwnerFrame(pOwner));
        sub_09e6a60(pInst, &ap, &out);
    }
    sub_07cdd90(pOwner, &out);
camera:
    if ((m_flags & 8) == 0) {
        sub_07414f0(pAc, Unk_OwnerFrame(pOwner), 0, field_48, 0);
        Unk_CameraAnimUpdate u;
        u.m_pRec = pOwner->m_pHandle;
        u.m_pid = pOwner->field_8c;
        u.m_layerIndex = *(U32*)(pLayer + 0x20);
        u.field_14 = 0;
        u.field_18 = *(U8*)(pInst + 0x9b);
        u.field_1c = 2;
        u.field_20 = (m_flags >> 6) & 1;
        u.field_28 = 0;
        u.field_2c = field_48;
        sub_073d790(0, &u);
    }

    float phase = sub_09e0140(pInst);
    m_phase = phase;
    float speed = *(float*)(pInst + 0x88);
    float dur = 0.0f;
    if (*(void**)(pInst + 0x60) != NULL) {
        dur = sub_09dc500(*(void**)(pInst + 0x60));   // [I] argument
        phase = m_phase;
    }
    float endFrac = m_endFraction;
    if (!stop && 0.0f < speed)
        stop = dur * endFrac - (1.0f / 30.0f) <= dur * phase;
    if (stop) {
        if (!sub_09e03a0(pInst)) {
            if (Unk_ActionFlags(m_action) & 2)
                Unk_SendLayerEvent(pOwner, 0x89bc72b5, m_layer);
            Unk_BoxedValue a0, a1, a2, a3;
            *(U32*)&a0.m_value = pOwner->vf_d0();
            a0.m_type = 3;
            *(U32*)&a1.m_value = *(U32*)(pInst + 0x68);
            a1.m_type = 3;
            a2.m_value = 0; a2.m_type = 0;
            a3.m_value = 0; a3.m_type = 0;
            sub_0777390(&g_1642b90, 0x8506334e, &a0, &a1, &a2, &a3);
            if (m_layer != SS_BASE_LAYER && (m_flags & 0x10) == 0)
                sub_09f5120((AnimLayer*)pLayer, 0.0f, m_fadeOut, field_44);
            if ((m_flags & 1) == 0) {
                sub_076e9f0(&m_action);
            } else {
                m_flags &= ~1;
                sub_076ed10(&m_action, 0x6f86970a);
            }
        } else if (m_flags & 1) {
            Notify(&m_action, 0x6f86970a);
        }
    }
    if (dur * phase <= dur * (1.0f - endFrac) + (1.0f / 30.0f) && speed < 0.0f) {
        if (!sub_09e03a0(pInst)) {
            if (Unk_ActionFlags(m_action) & 2)
                Unk_SendLayerEvent(pOwner, 0x89bc72b5, m_layer);
            Unk_BoxedValue a0, a1, a2, a3;
            *(U32*)&a0.m_value = pOwner->vf_d0();
            a0.m_type = 3;
            *(U32*)&a1.m_value = *(U32*)(pInst + 0x68);
            a1.m_type = 3;
            a2.m_value = 0; a2.m_type = 0;
            a3.m_value = 0; a3.m_type = 0;
            sub_0777390(&g_1642b90, 0x8506334e, &a0, &a1, &a2, &a3);
            if ((m_flags & 2) == 0) {
                sub_076e9f0(&m_action);
            } else {
                m_flags &= ~2;
                sub_076ed10(&m_action, 0x6f86970a);
            }
        } else if (m_flags & 2) {
            Notify(&m_action, 0x6f86970a);
        }
    }
    if (m_flags & 4) {
        sub_076ed10(&m_action, 0x6f86970a);
        m_flags &= ~4;
    }
}

// @func 0x00772cc0
void Unk_SsAnimateSimple::sub_0772cc0(float speed, void* pAnimControl)
{
    if (pAnimControl) {
        void* pLayer = sub_09f9d20(pAnimControl, m_layer);
        if (pLayer) {
            char* pInst = (char*)sub_09b5ef0(pLayer);
            if (pInst)
                sub_09d0710(speed, pInst);
        }
    }
}

// @func 0x00772d10
// Phase of the layer's current instance (tail call to sub_09e0140), 0.0f without one.
float Unk_SsAnimateSimple::sub_0772d10(void* pAnimControl)
{
    if (pAnimControl) {
        void* pLayer = sub_09fab70(pAnimControl, m_layer);
        if (pLayer) {
            char* pInst = (char*)sub_09b5ee0(pLayer);
            if (pInst && *(void**)(pInst + 0x60) != NULL)
                return sub_09e0140(pInst);
        }
    }
    return 0.0f;
}

// @func 0x00772d50
void Unk_SsAnimateSimple::sub_0772d50()
{
    m_flags &= 0x7c;
    sub_076e9f0(&m_action);
}

// @func 0x00772d60
// The layer exists and its field +0x84 is above 1.
bool Unk_SsAnimateSimple::sub_0772d60(Process* pOwner)
{
    if (pOwner == NULL)
        return false;
    void* pAc = sub_07dcc00(pOwner);
    if (pAc == NULL)
        return false;
    char* pLayer = (char*)sub_09f9d20(pAc, m_layer);
    if (pLayer == NULL)
        return false;
    return 1 < *(U32*)(pLayer + 0x84);
}
