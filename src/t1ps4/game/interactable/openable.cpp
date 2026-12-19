// t1ps4/src/game/interactable/openable.cpp (TU 354, 0x2bc980..0x2c0757, 77 functions).
// Reconstruction by play-6.  Path from the assert strings ('pSelf' in the interact-control
// functions).
//
// OpenableObject (type record g_158b648, vtable 0x14a0930, 0x420 bytes, parent NdSimpleObject;
// declarations in unk/game-interactable.h): an object a character opens or closes with an
// animation taken from the cinematic action pack of its spawner (property 0x7dbc3381, login
// data).  Two flags (+0x418: 0x1 locked [I], 0x2 open) are kept per spawner in the serial save
// data.  States: Active (toggles once), Closed, Opening (until the animation ends), Open.  Its
// interact control answers only while the object is in state Closed (0x5c79b406) and otherwise
// falls back to NdInteractControl.
//
// Names with image evidence: OpenableObject, Active, Closed, Opening, Open (type / state
// records); Update, DetermineAvailability, GetBaseCost, GetEntryLocation, GetApReference,
// GetLookAtTargetWs, GetAnimationId, DrawInteractHudIcon, RequestInteract, OnInteract,
// EndInteraction (assert function names).
#include <stddef.h>
#include <stdint.h>
#include <math.h>                   // _FSin

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/level.h"              // EntitySpawner, sub_079ea80, Unk_GameIface
#include "unk/startup.h"            // g_1524a70
#include "unk/game-object.h"
#include "unk/nd-interactable.h"
#include "unk/game-interactable.h"  // OpenableObject
#include "unk/game-ai.h"            // sub_04aac00, sub_008ff30, g_15dee08
#include "unk/game-net.h"           // sub_041d1a0, Unk_ScopedProcessWriteLock
#include "unk/anim-layer.h"         // sub_09f9960, sub_09f99e0, sub_09dc710
#include "unk/nav.h"                // Unk_ActionPack
#include "unk/state-script.h"       // Unk_SsAnimateParams
#include "unk/common-audio.h"       // sub_001b080
#include "unk/save.h"               // g_16107e8, sub_06d0ec0, sub_06d1020

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

#define OPENABLE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/interactable/openable.cpp"

Unk_TypeRecord  g_158b648;   // type record "OpenableObject"
Unk_StateRecord g_158b6d8;   // OpenableObject "Active", priority 6
Unk_StateRecord g_158b6f8;   // OpenableObject "Closed", priority 6
Unk_StateRecord g_158b718;   // OpenableObject "Opening", priority 6
Unk_StateRecord g_158b738;   // OpenableObject "Open", priority 6

static const StringId32 kStateClosed = 0x5c79b406;   // id of state "Closed"

static inline bool Unk_IsOpenable(const Process* p)
{
    return Unk_TypeRecordIsA(p->field_38, &g_158b648);
}
static inline OpenableObject* Unk_ToOpenable(const void* p)
{
    return p && Unk_IsOpenable((const Process*)p) ? (OpenableObject*)p : NULL;
}

// The frame member has no const accessors; processes handed in here are game objects [I].
static inline Locator Unk_LocatorWs(const Process* p)
{
    return ((NdLocatableObject*)p)->m_boundFrame.GetLocatorWs();
}

// z axis of a rotation: (2(xz+wy), 2(yz-wx), 1 - 2(xx+yy)); lane 3 repeats lane 1 [V].
static inline __m128 Unk_AxisZ(__m128 q)
{
    const __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    const __m128 sq = _mm_mul_ps(q, q);
    const __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    const __m128 b = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    const __m128 c = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
    const __m128 r = _mm_unpackhi_ps(_mm_unpackhi_ps(a, c), b);
    return _mm_add_ps(_mm_add_ps(r, r), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}
// x axis: (1 - 2(yy+zz), 2(xy+wz), 2(xz-wy)).
static inline __m128 Unk_AxisX(__m128 q)
{
    const __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    const __m128 sq = _mm_mul_ps(q, q);
    const __m128 a = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat1(sq), UnkV_Splat2(sq)));
    const __m128 b = _mm_add_ps(_mm_mul_ps(x, y), _mm_mul_ps(w, z));
    const __m128 c = _mm_sub_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    const __m128 r = _mm_unpackhi_ps(_mm_unpackhi_ps(a, c), b);
    return _mm_add_ps(_mm_add_ps(r, r), _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f));
}
// y axis: (2(xy-wz), 1 - 2(xx+zz), 2(yz+wx)).
static inline __m128 Unk_AxisY(__m128 q)
{
    const __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    const __m128 sq = _mm_mul_ps(q, q);
    const __m128 a = _mm_sub_ps(_mm_mul_ps(x, y), _mm_mul_ps(w, z));
    const __m128 b = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq)));
    const __m128 c = _mm_add_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    const __m128 r = _mm_unpackhi_ps(_mm_unpackhi_ps(a, c), b);
    return _mm_add_ps(_mm_add_ps(r, r), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
}

static inline float Unk_Dot3f(__m128 a, __m128 b)
{
    // Q14: Dot3P reproduces the original's add operand order.
    return _mm_cvtss_f32(UnkV_Dot3P(a, b));
}

// Sends `msg` from pSender to pTarget with one boxed pointer; the response is dropped.
static inline void Unk_SendPointerEvent(const Process* pSender, StringId32 msg, const Process* pTarget,
                                        U32 type, void* pParam)
{
    Unk_ProcessHandleRec* pSenderRec = NULL;
    U32 senderId = 0;
    if (pSender) {
        pSenderRec = pSender->m_pHandle;
        senderId = pSender->field_8c;
    }
    Unk_ProcessHandleRec* pTargetRec = NULL;
    U32 targetId = 0;
    if (pTarget) {
        pTargetRec = pTarget->m_pHandle;
        targetId = pTarget->field_8c;
    }
    Unk_BoxedValue p0, p1, p2, p3;
    p0.m_type = type;
    sub_0becb40((void**)&p0.m_value, pParam);
    p1.m_type = 0; p1.m_value = 0;
    p2.m_type = 0; p2.m_value = 0;
    p3.m_type = 0; p3.m_value = 0;
    Unk_BoxedValue ret;
    sub_0a71ca0(&ret, pSenderRec, senderId, msg, pTargetRec, targetId, &p0, &p1, &p2, &p3);
}

// Typed call of spawn-info getter slot +0x08.
static inline bool Unk_InfoGetBool(Unk_ProcessSpawnInfo* p, StringId32 key, const bool* pDef)
{
    typedef bool (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const bool*);
    return ((Fn)(*(void***)p)[1])(p, key, pDef);
}

// A boxed bool: only the low byte of the value and the type are set; the other bytes are copied
// unset [V 0x2be7d3].
struct Unk_BoxedBool : Unk_BoxedValue
{
    explicit Unk_BoxedBool(bool b)
    {
        *(bool*)&m_value = b;
        m_type = 1;
    }
};

// The same with the sender's world locator as the parameter.
static inline void Unk_SendLocatorEvent(NdGameObject* pSender, StringId32 msg, const Process* pTarget)
{
    Locator loc = pSender->m_boundFrame.GetLocatorWs();
    Unk_ProcessHandleRec* pSenderRec = pSender ? pSender->m_pHandle : NULL;
    const U32 senderId = pSender ? pSender->field_8c : 0;
    Unk_ProcessHandleRec* pTargetRec = pTarget ? pTarget->m_pHandle : NULL;
    const U32 targetId = pTarget ? pTarget->field_8c : 0;
    Unk_BoxedValue p0, p1, p2, p3, ret;
    p0.m_type = 0xc;
    sub_0becb40((void**)&p0.m_value, &loc);
    p1.m_type = 0; p1.m_value = 0;
    p2.m_type = 0; p2.m_value = 0;
    p3.m_type = 0; p3.m_value = 0;
    sub_0a71ca0(&ret, pSenderRec, senderId, msg, pTargetRec, targetId, &p0, &p1, &p2, &p3);
}

static inline const Unk_CapOpenDef* Unk_GetOpenDef(const Unk_ActionPack* pAp, Process* pWho)
{
    return (const Unk_CapOpenDef*)sub_008ff30(pAp, (Character*)pWho);
}

// ---------------------------------------------------------------------------
// Interaction region
// ---------------------------------------------------------------------------

// @func 0x002bc980
void Unk_OpenableRegion::sub_02bc980(OpenableObject* pObj)
{
    NdInteractControl* pCtrl = (NdInteractControl*)pObj->vf_1e8();
    const Unk_InteractDef* pDef = pCtrl->sub_07ac430();
    Unk_Vec4 pos;
    if (pDef->field_38)
        pos = pObj->m_boundFrame.GetLocatorWs().m_pos;
    else
        pos = pCtrl->vf_78(pObj, NULL, 0, 0);

    const __m128 rot = pObj->m_boundFrame.GetLocatorWs().m_rot.m;
    const __m128 axisX = Unk_AxisX(rot);
    const __m128 axisY = Unk_AxisY(rot);
    const __m128 axisZ = Unk_AxisZ(rot);
    const __m128 p1 = _mm_add_ps(_mm_mul_ps(axisY, _mm_set1_ps(pDef->field_30)),
                                 _mm_add_ps(_mm_mul_ps(_mm_set1_ps(pDef->field_2c), axisX), pos.m));
    field_10.m = p1;
    const __m128 p2 = _mm_add_ps(_mm_mul_ps(axisZ, _mm_set1_ps(pDef->field_34)), p1);
    field_20 = pObj->m_boundFrame.GetLocatorWs().m_pos;
    m_pos.m = _mm_blend_ps(_mm_set1_ps(pDef->field_20), p2, 7);
    m_dir.m = axisZ;
    m_cosAngle.m = _mm_set1_ps(_FSin(pDef->field_24 * 0.0174532924f, 1));   // cosine
    field_50 = *(const float*)pDef->pad_28;   // def +0x28
    field_54 = pDef->m_type == 6;
}

// @func 0x002bcb80
void Unk_OpenableRegion::sub_02bcb80()
{
    const __m128 pos = m_pos.m;
    const __m128 center = field_10.m;
    const __m128 dir = _mm_xor_ps(m_dir.m, _mm_set1_ps(-0.0f));
    __m128 d = _mm_sub_ps(pos, center);
    d = _mm_add_ps(d, d);
    m_pos.m = _mm_blend_ps(_mm_sub_ps(center, d), pos, 8);   // w (the radius) kept
    m_dir.m = dir;
}

// @func 0x002bcbc0
// No callers (inlined in the functions below).
bool Unk_OpenableRegion::sub_02bcbc0(Process* pWho, float cosAngle) const
{
    if (!pWho)
        return false;
    const __m128 whoPos = Unk_LocatorWs(pWho).m_pos.m;
    const __m128 d = _mm_sub_ps(whoPos, m_pos.m);
    const __m128 r2 = UnkV_Splat3(_mm_mul_ps(m_pos.m, m_pos.m));
    // Q14: Dot3P reproduces the original's add operand order.
    if (!UnkV_AllTrue(_mm_cmplt_ps(UnkV_Dot3P(d, d), r2)))
        return false;
    if (field_50 > 0.0f) {
        const float dy = field_20.m[1] - whoPos[1];
        if (__builtin_fabsf(dy) > field_50)
            return false;
    }
    const __m128 zero = _mm_setzero_ps();
    const __m128 flat = _mm_blend_ps(d, zero, 2);
    // Q14: Dot3P reproduces the original's add operand order.
    const __m128 dir = UnkV_NormalizeOr(flat, UnkV_Dot3P(flat, flat), zero);
    return !(cosAngle > Unk_Dot3f(dir, m_dir.m));
}

// @func 0x002bcd00
bool Unk_OpenableRegion::sub_02bcd00(Process* pWho) const
{
    if (!pWho)
        return false;
    if (sub_02bcbc0(pWho, m_cosAngle.m[0]))
        return true;
    if (!field_54)
        return false;
    Unk_OpenableRegion other = *this;
    other.sub_02bcb80();
    return other.sub_02bcbc0(pWho, other.m_cosAngle.m[0]);
}

// @func 0x002bcfd0
bool Unk_OpenableRegion::sub_02bcfd0(Process* pWho, float cosAngle) const
{
    if (!pWho)
        return false;
    if (sub_02bcbc0(pWho, cosAngle))
        return true;
    if (!field_54)
        return false;
    Unk_OpenableRegion other = *this;
    other.sub_02bcb80();
    return other.sub_02bcbc0(pWho, cosAngle);
}

// @func 0x002bd290
// UNRESOLVED role: no callers.  Computes the locator of pWho and the sine and cosine of half the
// definition's angle and uses none of them (debug drawing compiled out [I]).  rdi is not read.
void sub_02bd290(void* a, Process* pWho, const Unk_InteractDef* pDef)
{
    (void)a;
    if (pWho)
        Unk_LocatorWs(pWho);
    const float half = pDef->field_24 * 0.0174532924f * 0.5f;
    _FSin(half, 0);
    _FSin(half, 1);
}

// @func 0x002bd2f0
// UNRESOLVED: empty, no callers or table references.
void sub_02bd2f0()
{
}

// ---------------------------------------------------------------------------
// OpenableObject
// ---------------------------------------------------------------------------

// @func 0x002bd300
OpenableObject* sub_02bd300(Process* p)
{
    if (p && Unk_IsOpenable(p))
        return (OpenableObject*)p;
    return NULL;
}

// @func 0x002bd340
const OpenableObject* sub_02bd340(const Process* p)
{
    if (p && Unk_IsOpenable(p))
        return (const OpenableObject*)p;
    return NULL;
}

// @func 0x002bd380 sym=_ZL22OpenableObject_FactoryPvS_
// Name: DB 'OpenableObject::$TypeFactory' [string-evidence: type record].
static void* OpenableObject_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(OpenableObject));
    return new (b) OpenableObject;
}

// @func 0x002bd3e0
// Spawn keys 0xe1e4a4a7 and then 0x6cf59869 (with the first one's value as default) give flag 0x1.
I32 OpenableObject::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    field_418 = 0;
    *(U8*)&field_400 = 1;
    m_flags |= 0x2000000;

    const bool def0 = false;
    const bool b0 = Unk_InfoGetBool(pInfo, 0xe1e4a4a7, &def0);
    field_418 = (field_418 & ~1) | b0;
    const bool def1 = b0;
    const bool b1 = Unk_InfoGetBool(pInfo, 0x6cf59869, &def1);
    field_418 = (field_418 & ~1) | b1;

    const I32 result = NdSimpleObject::vf_60(pInfo);
    if (result > 0)
        return result;
    m_pInteractCtrl = vf_6d0();
    m_pInteractCtrl->vf_b0(this, pInfo, 0, false, false);
    return m_pInteractCtrl->sub_07ac430() ? 0 : 0xcf10002;
}

// @func 0x002bd4c0
void OpenableObject::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    if (m_pInteractCtrl) {
        m_pInteractCtrl->vf_18(delta, lo, hi);
        char* p = (char*)m_pInteractCtrl;
        if (p < (char*)hi && p >= (char*)lo && p)
            m_pInteractCtrl = (NdInteractControl*)(p + delta);
    }
    NdSimpleObject::vf_10(delta, lo, hi);
}

// @func 0x002bd530
void OpenableObject::vf_158()
{
    NdSimpleObject::vf_158();
}

// @func 0x002bd540
// INFERRED: or the flags saved for the spawner into field_418.
void OpenableObject::vf_1f8()
{
    EntitySpawner* pSpawner = (EntitySpawner*)vf_138();
    if (!pSpawner)
        return;
    uint32_t size = 0;
    const uint8_t* pData = sub_06d0ec0(&g_16107e8, pSpawner, &size);
    if (pData && size == 1)
        field_418 |= *pData;
}

// @func 0x002bd590
void OpenableObject::vf_200()
{
    if (!field_418)
        return;
    EntitySpawner* pSpawner = (EntitySpawner*)vf_138();
    if (!pSpawner)
        return;
    sub_06d1020(&g_16107e8, pSpawner, &field_418, 1);
}

// @func 0x002bd5e0
Unk_ActionPack* OpenableObject::sub_02bd5e0(I32 side)
{
    EntitySpawner* pSpawner = (EntitySpawner*)vf_138();
    if (!pSpawner)
        return NULL;
    if (!sub_079ea80(pSpawner->m_pProps, 0x7dbc3381))
        return NULL;
    Unk_ActionPack* pAp = (Unk_ActionPack*)pSpawner->m_pLoginData;
    if (!pAp || pAp->m_type != Unk_ActionPack::kCinematicActionPack)
        return NULL;
    return side == 1 ? (Unk_ActionPack*)pAp->vf_40() : pAp;
}

// @func 0x002bd640
// The sub_001b080 result is unused: its debug output is compiled out [I].
bool OpenableObject::sub_02bd640(const Unk_Vec4& posWs)
{
    const Unk_InteractDef* pDef = m_pInteractCtrl->sub_07ac430();
    if (!pDef || pDef->m_type != 6)
        return false;
    const __m128 axisZ = Unk_AxisZ(m_boundFrame.GetLocatorWs().m_rot.m);
    const __m128 d = _mm_sub_ps(posWs.m, m_boundFrame.GetLocatorWs().m_pos.m);
    const __m128 dir = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), axisZ);
    const bool front = UnkV_AllTrue(_mm_cmplt_ps(_mm_setzero_ps(), UnkV_Dot3(axisZ, dir)));
    if (((const U8*)&g_1644ad0)[4])
        sub_001b080(sub_0a73e90(), m_pHandle, field_8c);
    return !front;
}

// @func 0x002bd7d0
// Play the player's "already open" animation at its end (speed 1, phase 1) or start (speed -1,
// phase 0) and go to Open / Closed.
bool OpenableObject::vf_698(bool b)
{
    Unk_SsAnimateParams params;
    params.m_startMode = 0;
    params.m_fadeOut = 0.0f;
    params.m_fadeIn = 0.0f;
    if (vf_6b0() && b) {
        params.m_animId = sub_02bda40();
        if (!params.m_animId)
            return false;
        params.m_startPhase = 1.0f;
        params.m_speed = 1.0f;
        Unk_SendPointerEvent(this, 0x9a3f435, this, 0xf, &params);
        vf_690();
        return true;
    }
    if (!vf_6b0() && !b) {
        params.m_animId = sub_02bda40();
        if (!params.m_animId)
            return false;
        params.m_startPhase = 0.0f;
        params.m_speed = -1.0f;
        Unk_SendPointerEvent(this, 0x9a3f435, this, 0xf, &params);
        vf_680();
        return true;
    }
    return false;
}

// @func 0x002bda40
U32 OpenableObject::sub_02bda40()
{
    U32 animId = 0;
    const Unk_ProcessHandle hPlayer = sub_04aac00(0);
    if (hPlayer.m_pRec && hPlayer.m_id && hPlayer.m_pRec->m_pProcess &&
        hPlayer.m_pRec->m_pProcess->field_8c == hPlayer.m_id && m_pInteractCtrl->sub_07ac430()) {
        const Unk_ActionPack* pAp = sub_02bd5e0(0);
        if (pAp) {
            Unk_ScopedProcessWriteLock lock("", 0, "");
            Process* pPlayer = Unk_ProcessFromHandleNoMark(hPlayer.m_pRec, hPlayer.m_id);
            const Unk_CapOpenDef* pOpen = Unk_GetOpenDef(pAp, pPlayer);
            if (pOpen)
                animId = sub_09f9960(sub_07dcc00((NdGameObject*)pPlayer), pOpen->field_20).m_animId;
        }
    }
    return animId;
}

// @func 0x002bdbb0
void OpenableObject::vf_6a0(bool b)
{
    field_418 = (field_418 & ~1) | b;
    vf_200();
}

// @func 0x002bdbd0
bool OpenableObject::vf_6b0()
{
    return !(field_418 & 2);
}

// @func 0x002bdbe0
bool OpenableObject::vf_6b8(Process* pWho, float radius, float cosAngle)
{
    Unk_OpenableRegion region;
    region.sub_02bc980(this);
    region.m_pos.m = _mm_blend_ps(_mm_set1_ps(radius), region.m_pos.m, 7);
    return region.sub_02bcfd0(pWho, cosAngle);
}

// @func 0x002bdf00
void OpenableObject::sub_02bdf00(bool b)
{
    m_pInteractCtrl->sub_07af250(b, false);
    if (b) {
        if (Unk_ActionPack* pAp = sub_02bd5e0(0))
            pAp->vf_c8(true);
        if (Unk_ActionPack* pAp = sub_02bd5e0(1))
            pAp->vf_c8(true);
    }
}

// @func 0x002bdfe0
U32 OpenableObject::vf_6c0(I32 side, Process* pWho, bool b)
{
    if (!m_pInteractCtrl->sub_07ac430())
        return 0;
    const Unk_ActionPack* pAp = sub_02bd5e0(side);
    if (!pAp)
        return 0;
    const Unk_CapOpenDef* pOpen = Unk_GetOpenDef(pAp, pWho);
    if (!pOpen)
        return 0;
    void* pAnimControl = sub_07dcc00((NdGameObject*)pWho);
    return sub_09f9960(pAnimControl, b ? pOpen->field_1c : pOpen->field_18).m_animId;
}

// @func 0x002be0a0
BoundFrame OpenableObject::sub_02be0a0(I32 side)
{
    BoundFrame frame(m_boundFrame);
    if (side == 1)
        frame.m_loc.m_rot.m = UnkQ_Mul(frame.m_loc.m_rot.m, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
    return frame;
}

// @func 0x002be120
void OpenableObject::sub_02be120()
{
    if (!m_pInteractCtrl->sub_07ac430())
        return;
    for (I32 i = 0; i != 2; i++) {
        Process* pPlayer = g_1524a70.field_00->vf_60(i);
        bool inside = false;
        if (pPlayer) {
            Unk_OpenableRegion region;
            region.sub_02bc980(this);
            inside = region.sub_02bcd00(pPlayer);
        }
        if (inside)
            sub_07ace70(this, i);
        else
            sub_07ad060(this, i);
    }
}

// @func 0x002be470
void OpenableObject::sub_02be470(Process* pWho, U32 animId, float phase)
{
    const Unk_Vec4 whoPos = Unk_LocatorWs(pWho).m_pos;
    const I32 side = sub_02bd640(whoPos);
    if (!animId)
        animId = vf_6c0(side, pWho, true);
    const Unk_9f99e0_Entry* pAnim = sub_09f99e0(sub_07dcc00((NdGameObject*)this), animId);
    if (!pAnim)
        return;
    Unk_SsAnimateParams params;
    params.m_animId = pAnim->field_18;
    params.m_startPhase = phase * pAnim->field_28->field_24;
    Unk_SendPointerEvent(this, 0x9a3f435, this, 0xf, &params);
}

// @func 0x002be780
// Events: 0x6cf59869 / 0xe353b9c3 set / clear flag 0x1; 0x19d965c3 -> response bool "open".
void OpenableObject::vf_78(Unk_Event* pEvent)
{
    switch (pEvent->m_message) {
    case 0x6cf59869:
        vf_6a0(true);
        return;
    case 0xe353b9c3:
        vf_6a0(false);
        return;
    case 0x19d965c3:
        pEvent->m_response = Unk_BoxedBool(!vf_6b0());
        return;
    default:
        NdSimpleObject::vf_78(pEvent);
        return;
    }
}

// @func 0x002be810
// UNRESOLVED: empty, no callers or table references.
void sub_02be810()
{
}

// @func 0x002be820
void OpenableObject::vf_6c8()
{
    if (vf_6a8())
        vf_680();
    else
        vf_690();
}

// ---------------------------------------------------------------------------
// States
// ---------------------------------------------------------------------------

// @func 0x002be850
void OpenableObject::Active::Enter()
{
    sub_07e9990(this);
    *(U8*)&((OpenableObject*)m_pOwner)->field_400 = 0;
}

// @func 0x002be870
// Toggle the open flag and jump to the matching pose; Closed when there is no animation for it.
// Without an action pack the object stays here.
void OpenableObject::Active::Update()
{
    NdDrawableObject::Active::Update();
    OpenableObject* pSelf = (OpenableObject*)m_pOwner;
    if (!pSelf->sub_02bd5e0(0))
        return;
    pSelf->field_418 ^= 2;
    if (!pSelf->vf_698(!(pSelf->field_418 & 2)))
        pSelf->vf_680();
}

// @func 0x002be900
void OpenableObject::Active::Exit()
{
    *(U8*)&((OpenableObject*)m_pOwner)->field_400 = 1;
}

// @func 0x002be910
// Name: DB 'OpenableObject::Active::$StateFactory' [string-evidence: state record].
Unk_ProcessStateObj* OpenableObject::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x002be940
void OpenableObject::vf_58()
{
    sub_0a802a0(this, &g_158b6d8);
}

// @func 0x002be950
void OpenableObject::Closed::Enter()
{
    sub_07e9990(this);
    OpenableObject* pSelf = (OpenableObject*)m_pOwner;
    pSelf->field_418 &= ~2;
    pSelf->vf_200();
}

// @func 0x002be980
void OpenableObject::Closed::Update()
{
    NdDrawableObject::Active::Update();
}

// @func 0x002be990
// Events: 0xe8d51517 / 0x9e920916 jump to the open / closed pose, 0xb5bdc1 go to Open,
// 0x6cf59869 / 0xe353b9c3 set / clear flag 0x1, 0x5dae7c94 -> response bool flag 0x1.  The sender
// is resolved first and not used.
void OpenableObject::Closed::OnEvent(Unk_Event* pEvent)
{
    OpenableObject* pSelf = (OpenableObject*)m_pOwner;
    ::sub_07dbfd0(Unk_ProcessFromHandle(pEvent->m_senderRec, pEvent->m_senderPid));
    switch (pEvent->m_message) {
    case 0x9e920916:
        pSelf->vf_698(false);
        return;
    case 0xe8d51517:
        pSelf->vf_698(true);
        return;
    case 0xe353b9c3:
        pSelf->vf_6a0(false);
        return;
    case 0x6cf59869:
        pSelf->vf_6a0(true);
        return;
    case 0x00b5bdc1:
        pSelf->vf_690();
        return;
    case 0x5dae7c94:
        pEvent->m_response = Unk_BoxedBool(pSelf->vf_6a8());
        return;
    default:
        Unk_ProcessStateObj::OnEvent(pEvent);
        return;
    }
}

// @func 0x002beb20
// Name: DB 'OpenableObject::Closed::$StateFactory' [string-evidence: state record].
Unk_ProcessStateObj* OpenableObject::Closed::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Closed* s = new Closed;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x002beb50
void OpenableObject::vf_680()
{
    sub_0a802a0(this, &g_158b6f8);
}

// @func 0x002beb60
void OpenableObject::Opening::Enter()
{
    sub_07e9990(this);
    OpenableObject* pSelf = (OpenableObject*)m_pOwner;
    *(U8*)&pSelf->field_400 = 0;
    pSelf->field_418 |= 2;
    pSelf->vf_200();
}

// @func 0x002beb90
void OpenableObject::Opening::Update()
{
    NdDrawableObject::Active::Update();
    OpenableObject* pSelf = (OpenableObject*)m_pOwner;
    ((NdInteractControl*)pSelf->vf_1e8())->vf_20(pSelf);
    if (!pSelf->sub_07ba9a0())
        pSelf->vf_6c8();
}

// @func 0x002bebe0
void OpenableObject::Opening::Exit()
{
    *(U8*)&((OpenableObject*)m_pOwner)->field_400 = 1;
}

// @func 0x002bebf0
// Name: DB 'OpenableObject::Opening::$StateFactory' [string-evidence: state record].
Unk_ProcessStateObj* OpenableObject::Opening::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Opening* s = new Opening;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x002bec20
void OpenableObject::vf_688()
{
    sub_0a802a0(this, &g_158b718);
}

// @func 0x002bec30
void OpenableObject::Open::Enter()
{
    sub_07e9990(this);
    OpenableObject* pSelf = (OpenableObject*)m_pOwner;
    pSelf->field_418 |= 2;
    pSelf->vf_200();
}

// @func 0x002bec60
void OpenableObject::Open::Update()
{
    NdDrawableObject::Active::Update();
    OpenableObject* pSelf = (OpenableObject*)m_pOwner;
    pSelf->m_pInteractCtrl->vf_20(pSelf);
}

// @func 0x002bec90
// Name: DB 'OpenableObject::Open::$StateFactory' [string-evidence: state record].
Unk_ProcessStateObj* OpenableObject::Open::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Open* s = new Open;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x002becc0
void OpenableObject::vf_690()
{
    sub_0a802a0(this, &g_158b738);
}

// ---------------------------------------------------------------------------
// Interact control (vtable 0x14a0818)
// ---------------------------------------------------------------------------

// @func 0x002becd0
// No callers (inlined, inverted, in the functions below [I]).  `this` (rdi) is not read.
bool Unk_OpenableInteractControl::sub_02becd0(const Process* pObj)
{
    return !sub_0a7f180(pObj, kStateClosed);
}

// @func 0x002becf0
void Unk_OpenableInteractControl::vf_20(Process* pObj)
{
    OpenableObject* pSelf = Unk_ToOpenable(pObj);
    RECON_ASSERT(pSelf, "pSelf", OPENABLE_FILE, "Update", 0x318);
    vf_00(pObj);
    pSelf->sub_02be120();
}

// @func 0x002bed80
// Closed objects: 1 when pWho may interact, 0 while locked, -1 otherwise.
I32 Unk_OpenableInteractControl::vf_08(const void* a, Unk_ProcessHandleRec* pRec, U32 id)
{
    OpenableObject* pSelf = Unk_ToOpenable(a);
    RECON_ASSERT(pSelf, "pSelf", OPENABLE_FILE, "DetermineAvailability", 0x323);
    if (!sub_0a7f180((const Process*)a, kStateClosed))
        return Unk_GameInteractControl::vf_08(a, pRec, id);
    Process* pWho = Unk_ProcessFromHandle(pRec, id);
    if (!pWho)
        return -1;
    if ((U8)((NdGameObject*)pWho)->vf_3d8())
        return -1;
    if (!sub_07ae640())
        return -1;
    Unk_OpenableRegion region;
    region.sub_02bc980(pSelf);
    if (!region.sub_02bcd00(pWho))
        return -1;
    return !pSelf->vf_6a8();
}

// @func 0x002bf1c0
__m128 Unk_OpenableInteractControl::vf_58(const void* a, const void* b)
{
    OpenableObject* pSelf = Unk_ToOpenable(a);
    RECON_ASSERT(pSelf, "pSelf", OPENABLE_FILE, "GetBaseCost", 0x352);
    if (sub_0a7f180((const Process*)a, kStateClosed))
        return vf_c8(a, b, true);
    return Unk_GameInteractControl::vf_58(a, b);
}

// Row matrix of a locator: rows 0-2 the rotation, row 3 (pos, 1).
static inline void Unk_LocatorToMat44(Unk_Mat44* m, const Locator& loc)
{
    const __m128 zero = _mm_setzero_ps();
    const __m128 q = loc.m_rot.m;
    const __m128 q2 = _mm_add_ps(q, q);
    const __m128 yzx = _mm_permute_ps(q, 9), zxy = _mm_permute_ps(q, 0x12);
    const __m128 sq = _mm_mul_ps(q, q2);
    const __m128 w2 = UnkV_Splat3(q2);
    __m128 diag = _mm_sub_ps(_mm_sub_ps(_mm_set1_ps(1.0f), _mm_permute_ps(sq, 9)), _mm_permute_ps(sq, 0x12));
    __m128 a = _mm_sub_ps(_mm_mul_ps(yzx, q2), _mm_mul_ps(zxy, w2));
    __m128 b = _mm_add_ps(_mm_mul_ps(zxy, q2), _mm_mul_ps(yzx, w2));
    diag = _mm_blend_ps(diag, zero, 8);
    a = _mm_blend_ps(a, zero, 8);
    b = _mm_blend_ps(b, zero, 8);
    m->row[0].m = _mm_blend_ps(_mm_blend_ps(b, diag, 1), a, 4);
    m->row[1].m = _mm_blend_ps(_mm_blend_ps(diag, a, 1), b, 4);
    m->row[2].m = _mm_blend_ps(_mm_blend_ps(a, b, 1), diag, 4);
    m->row[3].m = _mm_blend_ps(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), loc.m_pos.m, 7);
}

static inline __m128 Unk_MulRow(__m128 v, const Unk_Mat44& m)
{
    return _mm_add_ps(_mm_mul_ps(UnkV_Splat2(v), m.row[2].m),
                      _mm_add_ps(_mm_mul_ps(UnkV_Splat0(v), m.row[0].m),
                                 _mm_mul_ps(UnkV_Splat1(v), m.row[1].m)));
}

// @func 0x002bf280
// Entry location: the object's frame (turned for the side pWho stands on) with the inverse of the
// animation's apReference locator (channel 0xeb87513f, phase 0) applied.  *pOut: animation id.
// Returns true (al only) even without an animation; the frame is then the object's own.
U32 Unk_OpenableInteractControl::vf_68(const void* a, const void* b, const void* c, U32* pOut)
{
    OpenableObject* pSelf = Unk_ToOpenable(a);
    RECON_ASSERT(pSelf, "pSelf", OPENABLE_FILE, "GetEntryLocation", 0x35d);
    if (!sub_0a7f180((const Process*)a, kStateClosed))
        return Unk_GameInteractControl::vf_68(a, b, c, pOut);
    Process* pWho = (Process*)b;
    BoundFrame* pFrame = (BoundFrame*)c;
    *pFrame = pSelf->m_boundFrame;
    const Unk_Vec4 whoPos = Unk_LocatorWs(pWho).m_pos;
    const I32 side = pSelf->sub_02bd640(whoPos);
    const U32 animId = pSelf->vf_6c0(side, pWho, false);
    Locator apRef;
    bool found = false;
    if (animId)
        found = sub_09dc710(sub_07dcc00((NdGameObject*)pWho), animId, 0xeb87513f, &apRef, 0, 0, 0, 0.0f);
    if (pOut)
        *pOut = animId;
    if (found) {
        BoundFrame frame = pSelf->sub_02be0a0(side);
        const __m128 q = apRef.m_rot.m;
        Locator inv;
        inv.m_pos.m = UnkQ_InvRotate(q, _mm_sub_ps(_mm_setzero_ps(), apRef.m_pos.m));
        inv.m_rot.m = UnkQ_Conj(q);
        Unk_Mat44 m0, m1, m;
        Unk_LocatorToMat44(&m0, inv);
        Unk_LocatorToMat44(&m1, frame.GetLocatorWs());
        const __m128 zero = _mm_setzero_ps();
        m.row[0].m = _mm_blend_ps(Unk_MulRow(m0.row[0].m, m1), zero, 8);
        m.row[1].m = _mm_blend_ps(Unk_MulRow(m0.row[1].m, m1), zero, 8);
        m.row[2].m = _mm_blend_ps(Unk_MulRow(m0.row[2].m, m1), zero, 8);
        m.row[3].m = _mm_blend_ps(_mm_add_ps(m1.row[3].m, Unk_MulRow(inv.m_pos.m, m1)),
                                  _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
        Locator entry;
        sub_0cd1060(&entry.m_rot, m);
        entry.m_pos = m.row[3];
        *pFrame = BoundFrame(entry, pSelf->m_boundFrame);
    }
    return true;
}

// @func 0x002bf8e0
// Name: GetApReference [string-evidence: assert function name].
U32 Unk_OpenableInteractControl::GetApReference(Process* pObj, Process* pWho, BoundFrame* pOut)
{
    OpenableObject* pSelf = Unk_ToOpenable(pObj);
    RECON_ASSERT(pSelf, "pSelf", OPENABLE_FILE, "GetApReference", 0x384);
    if (!sub_0a7f180(pObj, kStateClosed))
        return NdInteractControl::vf_70();   // receives (pObj, pWho, pOut) too, unread by the base
    const Unk_Vec4 whoPos = Unk_LocatorWs(pWho).m_pos;
    const I32 side = pSelf->sub_02bd640(whoPos);
    const BoundFrame frame = pSelf->sub_02be0a0(side);
    sub_07ab9f0(pOut, &frame, pObj, pWho);
    return true;
}

// @func 0x002bfbd0
// Name: GetLookAtTargetWs [string-evidence: assert function name].
Unk_Vec4 Unk_OpenableInteractControl::vf_80(const void* a, const Unk_Vec4* p)
{
    OpenableObject* pSelf = Unk_ToOpenable(a);
    RECON_ASSERT(pSelf, "pSelf", OPENABLE_FILE, "GetLookAtTargetWs", 0x392);
    if (sub_0a7f180((const Process*)a, kStateClosed))
        return vf_78(pSelf, NULL, 0, 0);
    return *p;
}

// @func 0x002bfca0
// Name: GetAnimationId [string-evidence: assert function name].
U32 Unk_OpenableInteractControl::GetAnimationId(Process* pObj, Process* pWho)
{
    OpenableObject* pSelf = Unk_ToOpenable(pObj);
    RECON_ASSERT(pSelf, "pSelf", OPENABLE_FILE, "GetAnimationId", 0x39d);
    if (!sub_0a7f180(pObj, kStateClosed))
        return NdInteractControl::vf_88();   // receives (pObj, pWho) too, unread by the base
    const Unk_Vec4 whoPos = Unk_LocatorWs(pWho).m_pos;
    const I32 side = pSelf->sub_02bd640(whoPos);
    return pSelf->vf_6c0(side, pWho, false);
}

// @func 0x002bff00
void Unk_OpenableInteractControl::vf_60(const void* a, const void* b, bool c, bool d)
{
    OpenableObject* pSelf = Unk_ToOpenable(a);
    RECON_ASSERT(pSelf, "pSelf", OPENABLE_FILE, "DrawInteractHudIcon", 0x3a9);
    if (!sub_0a7f180((const Process*)a, kStateClosed)) {
        Unk_GameInteractControl::vf_60(a, b, c, d);
        return;
    }
    const Process* pWho = (const Process*)b;
    Unk_ProcessHandleRec* pRec = NULL;
    U32 id = 0;
    if (pWho) {
        pRec = pWho->m_pHandle;
        id = pWho->field_8c;
    }
    const I32 avail = vf_08(pSelf, pRec, id);
    vf_b8(pSelf, b, d, avail, false);
}

// @func 0x002c0010
// Network games ask the server; otherwise pWho gets event 0x4825a9f1 with the object's locator.
void Unk_OpenableInteractControl::vf_28(Process* pObj, Process* pWho, bool a, bool b)
{
    OpenableObject* pSelf = Unk_ToOpenable(pObj);
    RECON_ASSERT(pSelf, "pSelf", OPENABLE_FILE, "RequestInteract", 0x3b8);
    if (!sub_0a7f180(pObj, kStateClosed)) {
        Unk_GameInteractControl::vf_28(pObj, pWho, a, b);
        return;
    }
    if (g_15dee08[0x32]) {
        sub_041d1a0(pWho, pSelf->field_a8);
        return;
    }
    Unk_SendLocatorEvent(pSelf, 0x4825a9f1, pWho);
}

// @func 0x002c01f0
// Name: OnInteract [string-evidence: assert function name].
void Unk_OpenableInteractControl::vf_10(Process* pObj, Process* pWho, const Unk_InteractAnimArgs* pArgs)
{
    OpenableObject* pSelf = Unk_ToOpenable(pObj);
    RECON_ASSERT(pSelf, "pSelf", OPENABLE_FILE, "OnInteract", 0x3cf);
    float phase = 0.0f;
    U32 animId = 0;
    if (pArgs) {
        phase = pArgs->m_phase;
        animId = pArgs->m_animId;
    }
    if (sub_0a7f180(pObj, kStateClosed)) {
        pSelf->sub_02be470(pWho, animId, phase);
        pSelf->m_pInteractCtrl->sub_07af250(false, false);
        pSelf->vf_688();
    } else if (sub_0a7f180(pSelf, 0x23c53e6)) {
        if (animId)
            pSelf->sub_02be470(pWho, animId, phase);
    } else {
        NdInteractControl::vf_10(pObj, pWho, pArgs);   // empty
    }
}

// @func 0x002c0350
// Name: EndInteraction [string-evidence: assert function name].
void Unk_OpenableInteractControl::EndInteraction(Process* pObj)
{
    OpenableObject* pSelf = Unk_ToOpenable(pObj);
    RECON_ASSERT(pSelf, "pSelf", OPENABLE_FILE, "EndInteraction", 0x3f5);
    if (Unk_ActionPack* pAp = pSelf->sub_02bd5e0(0))
        pAp->vf_c8(false);
    if (Unk_ActionPack* pAp = pSelf->sub_02bd5e0(1))
        pAp->vf_c8(false);
}

// @func 0x002c0470 sym=_ZN27Unk_OpenableInteractControlD0Ev

// @func 0x002c0460 sym=_ZN27Unk_OpenableInteractControlD1Ev
// Unk_OpenableInteractControl::~Unk_OpenableInteractControl is inline in unk/game-interactable.h (empty; the original's derived
// destructors call the base destructor directly); emitted here with the vtable.

// @func 0x002c04b0 sym=_ZN14OpenableObjectD0Ev

// @func 0x002c0490 sym=_ZN14OpenableObjectD1Ev
// The original tail-calls NdDrawableObject's destructor: NdSimpleObject's is inline and empty [V].
OpenableObject::~OpenableObject()
{
}

// Defined in the class (unk/game-interactable.h); emitted with the vtable in this TU.
// @func 0x002c04e0 sym=_ZN14OpenableObject6vf_1e8Ev
// @func 0x002c04f0 sym=_ZN14OpenableObject6vf_6a8Ev

// @func 0x002c0500
NdInteractControl* OpenableObject::vf_6d0()
{
    return new Unk_OpenableInteractControl;
}

// @func 0x002c0550 sym=_ZN14OpenableObject6ActiveD0Ev

// @func 0x002c0540 sym=_ZN14OpenableObject6ActiveD1Ev
OpenableObject::Active::~Active()
{
}

// @func 0x002c0580 sym=_ZN14OpenableObject6ClosedD0Ev

// @func 0x002c0570 sym=_ZN14OpenableObject6ClosedD1Ev
// OpenableObject::Closed::~Closed is inline in unk/game-interactable.h (empty; the original's derived destructors call the base
// destructor directly); emitted here with the vtable.

// @func 0x002c05b0 sym=_ZN14OpenableObject7OpeningD0Ev

// @func 0x002c05a0 sym=_ZN14OpenableObject7OpeningD1Ev
// OpenableObject::Opening::~Opening is inline in unk/game-interactable.h (empty; the original's derived destructors call the base
// destructor directly); emitted here with the vtable.

// @func 0x002c05e0 sym=_ZN14OpenableObject4OpenD0Ev

// @func 0x002c05d0 sym=_ZN14OpenableObject4OpenD1Ev
// OpenableObject::Open::~Open is inline in unk/game-interactable.h (empty; the original's derived destructors call the base
// destructor directly); emitted here with the vtable.

// @func 0x002c0600 sym=_GLOBAL__sub_I_openable.cpp
// Static initialiser: type "OpenableObject" (parent NdSimpleObject, 0x10000), states Active,
// Closed, Opening, Open (priority 6).
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Unk_158b640 { U32 m_value; Unk_158b640() : m_value(0) {} } s_158b640;   // UNRESOLVED
}  // namespace
static void RegisterTypes()
{
    static const char kName[] = "OpenableObject";
    StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_158b648, (void*)kName, id, OpenableObject_Factory, 0x10000,
                StringToStringId("NdSimpleObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_158b648, g_1520448);
    sub_001b9a0(&g_158b6d8, kName, "Active", OpenableObject::Active::StateFactory,
                StringToStringId("Active", true), 6);
    sub_001b9a0(&g_158b6f8, kName, "Closed", OpenableObject::Closed::StateFactory,
                StringToStringId("Closed", true), 6);
    sub_001b9a0(&g_158b718, kName, "Opening", OpenableObject::Opening::StateFactory,
                StringToStringId("Opening", true), 6);
    sub_001b9a0(&g_158b738, kName, "Open", OpenableObject::Open::StateFactory,
                StringToStringId("Open", true), 6);
}
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Unk_Init354 { Unk_Init354() { RegisterTypes(); } } s_init354;
}  // namespace
