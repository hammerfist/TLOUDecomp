// Reconstruction of TU 352 (0x2bb900..0x2bc292, 19 functions) by play-6.
// No source-path string; sits between TU 351 (physics library glue) and TU 353 (BreakableWindow).
// Module: game (tu_modules.csv, neighbour interpolation, low).
//
// DebrisObject (type record g_158b498, declarations in unk/game-interactable.h): a simple object
// whose dynamic bodies are pushed by the wind each update.  The wind comes from a library wind field
// (g_158b570, derived from unk/ndphys.h's Unk_HkWind) that keeps the last query position and reads
// its result from +0x18; the source pointer is the render view context block + 0x550 [V 0x2bbf60].
//
// Names with image evidence: DebrisObject, DebrisObject::Active (type / state records).
// 0x2bc1a0 (empty; Unk_HkReferencedObject slot +0x10, library code emitted here).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/script.h"
#include "unk/game-object.h"
#include "unk/game-interactable.h"
#include "unk/gamelib-script.h"     // sub_07dea90
#include "unk/joint-modifiers.h"    // sub_0a74fc0
#include "unk/ndphys.h"
#include "unk/render.h"             // g_177f750

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

Unk_TypeRecord  g_158b498;   // type record "DebrisObject"
Unk_DebrisWind  g_158b530;
Unk_StateRecord g_158b550;   // DebrisObject "Active", priority 6

// v turned by the quaternion q, the library's formula: 2 ((w^2 - 1/2) v + (q.v) q + w (q x v)).
static inline __m128 HkRotateDir(__m128 q, __m128 v)
{
    const __m128 half = _mm_xor_ps(g_1c06690[0x10], _mm_castsi128_ps(_mm_set1_epi32((int)0x80000000)));
    const __m128 w2m = _mm_add_ps(half, UnkV_Splat3(_mm_mul_ps(q, q)));
    __m128 r = _mm_add_ps(_mm_mul_ps(q, _mm_dp_ps(q, v, 0x7f)), _mm_mul_ps(v, w2m));
    const __m128 c = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(v, 0xd2), _mm_permute_ps(q, 0xc9)),
                                _mm_mul_ps(_mm_permute_ps(v, 0xc9), _mm_permute_ps(q, 0xd2)));
    r = _mm_add_ps(_mm_mul_ps(UnkV_Splat3(q), c), r);
    return _mm_add_ps(r, r);
}

// Vector turned in place by the physics world space's rotation / its inverse (0xe24c70, 0xe24cf0).
// They read and write one vector; unk/ndphys.h declares them as Unk_HkQTransform members.
static inline void HkRotateByWorldSpace(__m128* pV)
{
    Unk_HkQTransform* p = (Unk_HkQTransform*)pV;
    p->sub_0e24c70(g_16982c0.m_ws.m_qTrans, *p);
}
static inline void HkRotateByWorldSpaceInverse(__m128* pV)
{
    Unk_HkQTransform* p = (Unk_HkQTransform*)pV;
    p->sub_0e24cf0(g_16982c0.m_ws.m_qTrans, *p);
}

// Wind field of the debris objects (vtable 0x14a0150, 0x40 bytes, one static object).  Name
// UNRESOLVED.  File-local: no other TU refers to it.
class Unk_DebrisWindField : public Unk_HkWind
{
public:
    Unk_DebrisWindField()
    {
        m_refCount = 1;
        m_queryPos = _mm_setr_ps(1e32f, 1e32f, 1e32f, 0.0f);
    }
    virtual ~Unk_DebrisWindField();                                        // +0x00 0x2bbf50, +0x08 0x2bc160
    virtual void vf_20(const __m128& pos, __m128& windOut) const;          // +0x20 0x2bbfb0

    const void*    m_pSource;     // +0x10 [V] only compared and tested for NULL in this TU
    Unk_Float3     m_wind;        // +0x18 [V] result of the query [I]; never written in this TU
    U32            pad_24[3];
    mutable __m128 m_queryPos;    // +0x30 [V] position of the last query, (1e32, 1e32, 1e32) none
};
static Unk_DebrisWindField g_158b570;

static inline bool Unk_IsMessage(const Unk_Event* pEvent, StringId32 id)
{
    return pEvent->m_message == id;
}

// Typed calls of spawn-info getter slots +0x08 / +0x18.
static inline bool Unk_InfoGetBool(Unk_ProcessSpawnInfo* p, StringId32 key, const bool* pDef)
{
    typedef bool (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const bool*);
    return ((Fn)(*(void***)p)[1])(p, key, pDef);
}
static inline float Unk_InfoGetF32(Unk_ProcessSpawnInfo* p, StringId32 key, const float* pDef)
{
    typedef float (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const float*);
    return ((Fn)(*(void***)p)[3])(p, key, pDef);
}

// @func 0x002bb900 sym=_ZL20DebrisObject_FactoryPvS_
// Name: DB 'DebrisObject::$TypeFactory' [string-evidence: type record].
static void* DebrisObject_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(DebrisObject));
    return new (b) DebrisObject;
}

// @func 0x002bb960
I32 DebrisObject::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    const float defScale = 0.0f;
    WindScale() = Unk_InfoGetF32(pInfo, 0xdbc908c1, &defScale);
    const I32 result = NdSimpleObject::vf_60(pInfo);
    if (result != 0)
        return result;
    *(U8*)&field_400 = sub_02bc0f0();

    void* pDrawControl = sub_07e0050(this);
    if (pDrawControl) {
        const bool def = false;
        if (Unk_InfoGetBool(pInfo, 0xd8b7cb3b, &def))
            sub_0ad09c0(pDrawControl, 0x8000);
        else
            sub_0ad0930(pDrawControl, 0x8000);
    }

    if (field_210) {
        const U32 i = sub_091e340((const Unk_CompositeBodyData*)field_210, 0x234548a1);
        if (i != 0xffffffff) {
            U8* pBody = (U8*)&((Unk_CompositeBodyData*)field_210)->m_pBodies[i];
            *(U16*)(pBody + 0x104) |= 8;   // rigid-body flag word at +0x104, bit role UNRESOLVED
        }
    }

    U8* pAnimData = (U8*)sub_07dea90(this);   // field_158
    if (pAnimData)
        *(I32*)(pAnimData + 0x80) -= 1000;    // role UNRESOLVED
    return 0;
}

// @func 0x002bba70
void DebrisObject::vf_78(Unk_Event* pEvent)
{
    if (Unk_IsMessage(pEvent, 0x5c9f5d46) && pEvent->m_numParams > 0) {
        const float scale = *(const float*)&pEvent->m_params[0].m_value;
        WindScale() = scale;
        if (scale > 0.0f) {
            *(U8*)&field_400 = 0;
            vf_248();
        } else {
            *(U8*)&field_400 = 1;
        }
    }
    NdDrawableObject::vf_78(pEvent);
}

// @func 0x002bbae0
void DebrisObject::sub_02bbae0()
{
    if (1.1920929e-07f > sub_08e41b0())
        return;
    Unk_CompositeBodyData* pComposite = (Unk_CompositeBodyData*)field_210;
    if (!pComposite)
        return;
    if (!(WindScale() > 0.0f))
        return;
    for (U32 i = 0; i < pComposite->m_numBodies; i++) {
        Unk_RigidBodyData* pBody = &pComposite->m_pBodies[i];
        if (sub_08e97a0(pBody) == 3)
            g_158b530.sub_02bbd80(pBody, WindScale());
    }
}

// @func 0x002bbd80
// Wind at the fixed point g_1c06690[1] of the library's constant table, turned into game space; the
// impulse is wind * (body factor +0x210)^2 * scale * step time.
void Unk_DebrisWind::sub_02bbd80(Unk_RigidBodyData* pBody, float scale)
{
    const U8* pHkBody = (const U8*)pBody->m_pHkBody;
    __m128 wind;
    g_158b570.Unk_DebrisWindField::vf_20(g_1c06690[1], wind);
    HkRotateByWorldSpace(&wind);
    m_wind.m = wind;
    const float f = *(const float*)(pHkBody + 0x210);   // physics body +0x210, role UNRESOLVED
    const float k = f * f * scale * g_16982c0.field_5a0;
    Unk_Vec4 impulse(_mm_mul_ps(wind, _mm_set1_ps(k)));
    Unk_Vec4 point(_mm_setzero_ps());
    sub_090bda0(pBody->AsBody(), impulse, point);
}

// @func 0x002bbf10
Unk_ProcessStateObj* DebrisObject::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x002bbf40
void DebrisObject::vf_58()
{
    sub_0a802a0(this, &g_158b550);
}

// @func 0x002bbf60
// The source is the render manager's first view context block (+0x10) + 0x550.
void Unk_DebrisWind::sub_02bbf60()
{
    const __m128 none = _mm_setr_ps(1e32f, 1e32f, 1e32f, 0.0f);
    const U8* pSource = *(U8* const*)(g_177f750.m_18 + 0x10) + 0x550;
    if (g_158b570.m_pSource != pSource) {
        g_158b570.m_pSource = pSource;
        g_158b570.m_queryPos = none;
    }
    g_158b570.m_queryPos = none;
}

// @func 0x002bc160 sym=_ZN19Unk_DebrisWindFieldD0Ev

// @func 0x002bbf50 sym=_ZN19Unk_DebrisWindFieldD1Ev
Unk_DebrisWindField::~Unk_DebrisWindField()
{
}

// @func 0x002bbfb0
// Records the query point in game space and returns the current wind (times 1000) in the physics
// world's space.  The clock fetched by sub_0a74fc0 is not used [V].
void Unk_DebrisWindField::vf_20(const __m128& pos, __m128& windOut) const
{
    if (!m_pSource) {
        windOut = _mm_setzero_ps();
        return;
    }
    const __m128 p = _mm_add_ps(HkRotateDir(g_16982c0.m_ws.m_qTrans.m_rotation, pos),
                                g_16982c0.m_ws.m_qTrans.m_translation);
    sub_0a74fc0();
    m_queryPos = p;
    windOut = _mm_mul_ps(_mm_setr_ps(m_wind.x, m_wind.y, m_wind.z, 0.0f), _mm_set1_ps(1000.0f));
    HkRotateByWorldSpaceInverse(&windOut);
}

// @func 0x002bc0d0 sym=_ZN12DebrisObjectD0Ev

// @func 0x002bc0c0 sym=_ZN12DebrisObjectD1Ev
DebrisObject::~DebrisObject()
{
}

// @func 0x002bc0f0
bool DebrisObject::sub_02bc0f0() const
{
    return *(const U8*)&field_400 ? 0.0f >= WindScale() : false;
}

// @func 0x002bc120 sym=_ZN12DebrisObject6ActiveD0Ev

// @func 0x002bc110 sym=_ZN12DebrisObject6ActiveD1Ev
DebrisObject::Active::~Active()
{
}

// @func 0x002bc140
void DebrisObject::Active::Update()
{
    DebrisObject* pSelf = (DebrisObject*)m_pOwner;
    NdDrawableObject::Active::Update();
    pSelf->sub_02bbae0();
}

// @func 0x002bc1b0 sym=_GLOBAL__sub_I_tu_0352.cpp
// Static initialiser: type "DebrisObject" (parent NdSimpleObject, 0x10000), g_158b530, state
// "Active" (6), the wind field g_158b570.
static void RegisterTypes()
{
    static const char kName[] = "DebrisObject";
    StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_158b498, (void*)kName, id, DebrisObject_Factory, 0x10000,
                StringToStringId("NdSimpleObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_158b498, g_1520448);
    sub_001b9a0(&g_158b550, kName, "Active", DebrisObject::Active::StateFactory,
                StringToStringId("Active", true), 6);
}
static struct Unk_Init352 { Unk_Init352() { RegisterTypes(); } } s_init352;

// @func 0x002bc1a0
void sub_02bc1a0(void*) {}
