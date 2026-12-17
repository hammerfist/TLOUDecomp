// Reconstruction of TU 353 (0x2bc2a0..0x2bc975, 6 functions) by play-6.
// No source-path string; sits between TU 352 (DebrisObject) and interactable/openable.cpp (TU 354).
// Module: game (tu_modules.csv, neighbour interpolation, low).
//
// BreakableWindow (type record g_158b5b0, declarations in unk/game-interactable.h): a window that
// disables the traversal action pack of its spawner until it breaks (event 0x0539335e enables it),
// raises the pack's cost (event 0xba75f277) and turns a segment crossing its plane (event
// 0xa65f2c5f) into a point impulse on every body.
//
// Names with image evidence: BreakableWindow (type record).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/script.h"
#include "unk/game-object.h"
#include "unk/game-interactable.h"
#include "unk/gamelib-script.h"     // sub_0898520, sub_0898540
#include "unk/level.h"              // EntitySpawner, sub_07a0730
#include "unk/nav.h"                // TraversalActionPack
#include "unk/ndphys.h"             // Unk_ImpulseRequest, sub_09477b0

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

Unk_TypeRecord g_158b5b0;   // type record "BreakableWindow"

// Typed calls of spawn-info getter slots +0x18 / +0x20.
static inline float Unk_InfoGetF32(Unk_ProcessSpawnInfo* p, StringId32 key, const float* pDef)
{
    typedef float (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const float*);
    return ((Fn)(*(void***)p)[3])(p, key, pDef);
}
static inline U32 Unk_InfoGetU32(Unk_ProcessSpawnInfo* p, StringId32 key, const U32* pDef)
{
    typedef U32 (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const U32*);
    return ((Fn)(*(void***)p)[4])(p, key, pDef);
}

// z axis of a rotation quaternion: 2 (xz + wy, yz - wx, -(xx + yy)) + (0, 0, 1).  Lane 3 is
// 2 (yz - wx), as in the original; the dot products below ignore it.
static inline __m128 Unk_QuatAxisZ(__m128 q)
{
    const __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    const __m128 qq = _mm_mul_ps(q, q);
    const __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    const __m128 b = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    const __m128 c = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(qq), UnkV_Splat1(qq)));
    const __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, c), b);
    return _mm_add_ps(_mm_add_ps(v, v), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}

// @func 0x002bc2a0 sym=_ZL23BreakableWindow_FactoryPvS_
// Name: DB 'BreakableWindow::$TypeFactory' [string-evidence: type record].
static void* BreakableWindow_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(BreakableWindow));
    return new (b) BreakableWindow;
}

// @func 0x002bc310
I32 BreakableWindow::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    const I32 result = NdSimpleObject::vf_60(pInfo);
    if (result > 0)
        return result;
    // Q14: the default sits in an object, which takes the 8-aligned slot the original uses.
    struct { U32 m_value; } defId = { 0 };
    field_40c = Unk_InfoGetU32(pInfo, 0x3dd6db05, &defId.m_value);
    const float defBase = 0.0f;
    field_440 = Unk_InfoGetF32(pInfo, 0x04a015e0, &defBase);
    const float defExtra = 0.0f;
    field_444 = Unk_InfoGetF32(pInfo, 0xd3f7c5b5, &defExtra);
    field_448 = 0;

    EntitySpawner* pSpawner = sub_07a0730(g_1524a70.field_48, field_40c);
    if (pSpawner && pSpawner->m_pLoginData) {
        TraversalActionPack* pAp = (TraversalActionPack*)pSpawner->m_pLoginData;
        pAp->vf_c8(false);
        pAp->sub_0893fe0(field_440 + field_444);
        pAp->m_hUser.m_pRec = m_pHandle;
        pAp->m_hUser.m_id = field_8c;
        TraversalActionPack* pOther = (TraversalActionPack*)pAp->vf_40();
        if (pOther) {
            pOther->m_hUser.m_pRec = m_pHandle;
            pOther->m_hUser.m_id = field_8c;
        }
        struct { U32 m_value; } hAp;   // Q14: as defId
        sub_0898520(&hAp.m_value, pAp);
        m_hAp = hAp.m_value;
    }
    field_420 = m_boundFrame.GetLocatorWs();
    return result;
}

// @func 0x002bc490
void BreakableWindow::vf_78(Unk_Event* pEvent)
{
    switch (pEvent->m_message) {
    case 0xa65f2c5f: {
        // (from, to, radius, divisor): the crossing point of from -> to with the window plane, not
        // an exact one: the parameter is |dot(to - from, plane normal)| clamped to [0, 1].
        if ((U16)pEvent->m_numParams != 4)
            return;
        const __m128 from = ((const Unk_Vec4*)pEvent->m_params[0].m_value)->m;
        const __m128 to = ((const Unk_Vec4*)pEvent->m_params[1].m_value)->m;
        const float radius = *(const float*)&pEvent->m_params[2].m_value;
        const __m128 zero = _mm_setzero_ps();
        const __m128 n = Unk_QuatAxisZ(field_420.m_rot.m);
        const __m128 d = _mm_sub_ps(to, from);
        const __m128 t = _mm_min_ps(_mm_max_ps(UnkV_Abs(UnkV_Dot3(d, n)), zero), _mm_set1_ps(1.0f));
        const __m128 p = _mm_add_ps(from, _mm_mul_ps(d, t));
        const __m128 onPlane = _mm_sub_ps(p, _mm_mul_ps(n, UnkV_Dot3(_mm_sub_ps(p, field_420.m_pos.m), n)));
        const __m128 off = _mm_sub_ps(p, onPlane);
        const float dist = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(off, off)));
        if (!(radius >= dist))
            return;

        const float divisor = *(const float*)&pEvent->m_params[3].m_value;
        const __m128 dir = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), zero);
        float scale = 0.0f;
        if (divisor > 0.0f) {
            const float len = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(dir, dir)));
            float r = _mm_cvtss_f32(_mm_rcp_ps(_mm_set1_ps(divisor)));
            r = r + r * (0.0f - (divisor * r + -1.0f));
            scale = r * len;
        }

        Unk_ImpulseRequest req;
        req.m_point = to;
        req.field_10 = dir;
        req.field_20 = _mm_set1_ps(10.0f);
        req.field_30 = _mm_set1_ps(10.0f);
        req.field_40 = _mm_set1_ps(radius);
        req.field_50 = zero;
        req.field_60 = _mm_set1_ps(scale);
        req.field_70 = 0;
        req.field_78 = NULL;
        Unk_CompositeBodyData* pComposite = (Unk_CompositeBodyData*)field_210;
        if (pComposite) {
            for (U32 i = 0; i < pComposite->m_numBodies; i++)
                sub_09477b0(&pComposite->m_pBodies[i], &req);
        }
        return;
    }
    case 0x0539335e: {
        TraversalActionPack* pAp = (TraversalActionPack*)sub_0898540(&m_hAp);
        if (pAp && pAp->m_disabled)
            pAp->vf_c8(true);
        break;
    }
    case 0xba75f277: {
        const Unk_BoxedValue* pParam = pEvent->m_numParams > 0 ? &pEvent->m_params[0] : &g_17697c0;
        const I32 count = sub_0becf70(Unk_AsBoxed(pParam), 0);
        float f = 0.0f;
        if (field_448) {
            f = (float)count / (float)field_448;
            f = !(f <= 1.0f) ? 1.0f : (0.0f <= f ? f : 0.0f);
        }
        const float base = field_440;
        const float extra = field_444;
        TraversalActionPack* pAp = (TraversalActionPack*)sub_0898540(&m_hAp);
        if (pAp)
            pAp->sub_0893fe0(extra * f + base);
        break;
    }
    default:
        break;
    }
    NdDrawableObject::vf_78(pEvent);
}

// @func 0x002bc8e0 sym=_ZN15BreakableWindowD0Ev

// @func 0x002bc8d0 sym=_ZN15BreakableWindowD1Ev
BreakableWindow::~BreakableWindow()
{
}

// @func 0x002bc900 sym=_GLOBAL__sub_I_tu_0353.cpp
// Static initialiser: type "BreakableWindow" (parent NdSimpleObject, 0x10000).
static void RegisterTypes()
{
    static const char kName[] = "BreakableWindow";
    StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_158b5b0, (void*)kName, id, BreakableWindow_Factory, 0x10000,
                StringToStringId("NdSimpleObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_158b5b0, g_1520448);
}
static struct Unk_Init353 { Unk_Init353() { RegisterTypes(); } } s_init353;
