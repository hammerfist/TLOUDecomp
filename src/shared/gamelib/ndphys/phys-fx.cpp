// shared/src/gamelib/ndphys/phys-fx.cpp (TU 954, 0x9305b0..0x933f41, 23 functions).
// Reconstruction by o55-gphys-4.  Path from the assert file string.
//
// Physics effects of a rigid body (Unk_PhysFx, unk/ndphys.h; class name UNRESOLVED): the state
// that drives hit / slide / roll effects from contacts, with up to five spawned effect processes.
// Reconstructed here: the reset, Init, binding to a body (kills the effect processes when the
// body changes), moving the state to another body, SyncDc, flag setters, the two smoothed
// vectors, and the two "-phys-fx" / "-skel-phys-fx" data lookups.
//
// Names with image evidence: SyncDc (assert function name, DB), Init (assert function name of
// 0x930aa0); m_pFxProto / m_numHits / kMaxHits from the assert text.
//
// Water queries reconstructed from shape dispatch and the foreground/background arrays.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"   // Unk_ProcessFromHandle, sub_0a7f5b0
#include "unk/script.h"    // sub_0bc4d50, sub_0be8610
#include "unk/ndphys.h"

#define PHYSFX_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/phys-fx.cpp"

// RigidBodyHandle(pBody) assigned to dst: the handle constructor writes into uninitialised stack,
// then a 12-byte copy (id first).  INFERRED form (as in composite-body-penetration.cpp).
struct Unk_RawHandle
{
    RigidBody* m_pBody;
    U32        m_id;
};
static inline void AssignHandle(RigidBodyHandle& dst, const RigidBody* pBody)
{
    Unk_RawHandle h;
    sub_0a6dec0((RigidBodyHandle*)&h, pBody);
    dst.m_id = h.m_id;
    dst.m_pBody = h.m_pBody;
}

void sub_0930c00(Unk_PhysFx* pFx);
void sub_0930d10(Unk_PhysFx* pFx, const RigidBody* pBody);

// @func 0x00930aa0
// Init [N assert function name]: prototype, reset, bind to pBody.
void sub_0930aa0(Unk_PhysFx* pFx, const RigidBody* pBody, const Unk_PhysFxProto* pProto)
{
    pFx->m_pFxProto = pProto;
    RECON_ASSERT(pFx->m_pFxProto->m_numHits <= 8, "m_pFxProto->m_numHits <= kMaxHits", PHYSFX_FILE, "Init", 0xa8);
    sub_0930c00(pFx);
    sub_0930d10(pFx, pBody);
}

// @func 0x00930c00
// Reset (inlined into its callers in this TU).
void sub_0930c00(Unk_PhysFx* pFx)
{
    pFx->field_28 = -1.0f;
    pFx->field_2c = 0;
    for (I32 i = 0; i < 5; i++) {
        pFx->m_processes[i].m_pRec = NULL;
        pFx->m_processes[i].m_id = 0;
    }
    _mm_storeu_ps(pFx->field_f8, _mm_set1_ps(-1.0f));
    pFx->field_108 = -1.0f;
    pFx->field_30 = 0;
    pFx->field_38 = 0;
    AssignHandle(pFx->field_10, NULL);
    pFx->field_40 = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    pFx->field_3a_b4 = 0;
    pFx->field_a0 = 0;      // between the bit clears: the +0x3a word is read before this store
    pFx->field_3a_b6 = 0;   // and written after it [V 0x930bbd-0x930bcf]
    pFx->field_3a_b7 = 0;
    pFx->field_3a_b8 = 0;
    pFx->field_35 = 0;
    pFx->field_34 = 0;
    pFx->field_90 = _mm_setzero_ps();
}

// @func 0x00930d10
// Binds the state to pBody; when it was bound to another live body, the effect processes are
// killed (KillTree through 0xa7f5b0, also for empty slots) and the state is reset first.
void sub_0930d10(Unk_PhysFx* pFx, const RigidBody* pBody)
{
    RigidBody* pCur = pFx->m_hBody.ToBody();
    if (pCur && pCur != pBody) {
        for (I32 i = 0; i < 5; i++)
            sub_0a7f5b0(Unk_ProcessFromHandle(pFx->m_processes[i].m_pRec, pFx->m_processes[i].m_id));
        sub_0930c00(pFx);
    }
    AssignHandle(pFx->m_hBody, pBody);
}

// @func 0x00930f40
// Moves the state from pSrc to pDst bound to pBody; pSrc keeps its data but loses its body and
// its effect processes.
void sub_0930f40(Unk_PhysFx* pDst, const RigidBody* pBody, Unk_PhysFx* pSrc)
{
    memcpy(pDst, pSrc, sizeof(Unk_PhysFx));
    // Q14: AssignHandle written out: the original keeps two frame slots (0x28, 0x38) for the handles
    Unk_RawHandle hDst;
    sub_0a6dec0((RigidBodyHandle*)&hDst, pBody);
    pDst->m_hBody.m_id = hDst.m_id;
    pDst->m_hBody.m_pBody = hDst.m_pBody;
    Unk_RawHandle hSrc;
    sub_0a6dec0((RigidBodyHandle*)&hSrc, NULL);
    pSrc->m_hBody.m_id = hSrc.m_id;
    pSrc->m_hBody.m_pBody = hSrc.m_pBody;
    for (I32 i = 0; i < 5; i++) {
        pSrc->m_processes[i].m_pRec = NULL;
        pSrc->m_processes[i].m_id = 0;
    }
}

// @func 0x00931010
// Name: DB 'SyncDc' [string-evidence: assert function name].  New prototype, reset.
void SyncDc(Unk_PhysFx* pFx, const Unk_PhysFxProto* pProto)
{
    pFx->m_pFxProto = pProto;
    RECON_ASSERT(pFx->m_pFxProto->m_numHits <= 8, "m_pFxProto->m_numHits <= kMaxHits", PHYSFX_FILE, "SyncDc", 0xbb);
    sub_0930c00(pFx);
}

// @func 0x00931150
void sub_0931150(Unk_PhysFx* pFx, bool b)
{
    pFx->field_3a_b5 = b;
}

// @func 0x00931170
// Updates bit 1: false without a live body or physics body, or for a body of motion type 4 / 5
// without bit 5; otherwise field_40.y > 0 and not bit 6.  No callers in the image.
void sub_0931170(Unk_PhysFx* pFx)
{
    const Unk_RigidBodyData* pBody = (const Unk_RigidBodyData*)pFx->m_hBody.ToBody();
    if (pBody == NULL) {
        pFx->field_3a_b1 = 0;
        return;
    }
    const Unk_HkRigidBody* pHk = pBody->m_pHkBody;
    if (pHk == NULL) {
        pFx->field_3a_b1 = 0;
        return;
    }
    // Q14: U32 flag and a lane shuffle of the loaded vector, for the word-sized bit insert and vbroadcastss.
    U32 b;
    if ((*((const U8*)pHk + 0x15c) | 1) == 5 && !pFx->field_3a_b5)
        b = 0;
    else if (_mm_cvtss_f32(_mm_permute_ps(pFx->field_40, 0x55)) > 0.0f)
        b = !pFx->field_3a_b6;
    else
        b = 0;
    pFx->field_3a_b1 = b;
}

// @func 0x00931200
// Smooths *pA / *pB into field_50 / field_60 (factor g_1520994; first call copies) and returns
// the smoothed values through the arguments.  No callers in the image.
void sub_0931200(Unk_PhysFx* pFx, __m128* pA, __m128* pB)
{
    if (!pFx->field_3a_b4) {
        pFx->field_50 = *pA;
        pFx->field_60 = *pB;
        pFx->field_3a_b4 = 1;
        return;
    }
    const __m128 t = _mm_set1_ps(g_1520994);
    const __m128 s = _mm_sub_ps(g_1aa4940, t);
    pFx->field_50 = _mm_add_ps(_mm_mul_ps(t, *pA), _mm_mul_ps(s, pFx->field_50));
    *pA = pFx->field_50;
    pFx->field_60 = _mm_add_ps(_mm_mul_ps(t, *pB), _mm_mul_ps(s, pFx->field_60));
    *pB = pFx->field_60;
}

// @func 0x00931270
// Same smoothing for field_70.  No callers in the image.
void sub_0931270(Unk_PhysFx* pFx, __m128* pA)
{
    if (!pFx->field_3a_b7) {
        pFx->field_70 = *pA;
        pFx->field_3a_b7 = 1;
        return;
    }
    const __m128 t = _mm_set1_ps(g_1520994);
    const __m128 s = _mm_sub_ps(g_1aa4940, t);
    pFx->field_70 = _mm_add_ps(_mm_mul_ps(t, *pA), _mm_mul_ps(s, pFx->field_70));
    *pA = pFx->field_70;
}

// @func 0x009332f0
// Empty; no callers.  Signature UNRESOLVED.
void sub_09332f0()
{
}

// @func 0x00933eb0
// Phys-fx data "<name>-phys-fx" (module 0x88bcd76e), NULL when missing or empty.
const void* sub_0933eb0(StringId32 id)
{
    const void* const* p = (const void* const*)sub_0bc4d50(sub_0be8610(id, "-phys-fx", true), 0x88bcd76e, NULL);
    if (p == NULL)
        return NULL;
    return *p ? p : NULL;
}

// @func 0x00933f00
// Same for "<name>-skel-phys-fx".
const void* sub_0933f00(StringId32 id)
{
    const void* const* p = (const void* const*)sub_0bc4d50(sub_0be8610(id, "-skel-phys-fx", true), 0x88bcd76e, NULL);
    if (p == NULL)
        return NULL;
    return *p ? p : NULL;
}


// TU 954. Only the slots used by the game are described here.
namespace {
struct WaterKeys { uint32_t* data; int count, capacity; };
struct WaterShape {
    struct Slots {
        void* pad[5];
        void (*bounds)(const WaterShape*, const __m128*, float, __m128*);
        bool (*ray)(const WaterShape*, const void*, void*);
        void* pad38[8];
        const WaterShape* (*container)(const WaterShape*);
        void* pad80[2];
        void (*query)(const WaterShape*, const __m128*, WaterKeys*);
    };
    const Slots* vt;
};
struct WaterContainer {
    struct Slots {
        void* pad[6];
        const WaterShape* (*child)(const WaterContainer*, uint32_t, void*);
    };
    const Slots* vt;
};
struct WaterInput {
    __m128 from, to;
    uint32_t filter;
    void* extra[2];
};
struct WaterOutput {
    __m128 normal;
    float fraction;
    int extra;
    uint64_t pad;
    int keys[8];
    int depth;
};
}

// @func 0x009305b0
bool PhysFxIsUnderwaterBody(const __m128* point, const Unk_HkRigidBody* body)
{
    __m128 transform[4], bounds[2], local;
    __builtin_memcpy(transform, (const char*)body + 0x170, sizeof(transform));
    auto shape = (const WaterShape*)body->m_collidable.m_shape;
    shape->vt->bounds(shape, transform, 0.f, bounds);
    const float* p = (const float*)point;
    const float* b = (const float*)bounds;
    if (b[0] > p[0] || p[0] > b[4] || b[2] > p[2] || p[2] > b[6])
        return false;
    WaterKeys keys = {NULL, 0, (int)0x80000000u};
    sub_0e24a20(&local, transform, point);
    __m128 box[] = { _mm_add_ps(local, _mm_set1_ps(-.05f)),
                     _mm_add_ps(local, _mm_setr_ps(.05f,10.f,.05f,.05f)) };
    shape->vt->query(shape, box, &keys);
    auto container = (const WaterContainer*)shape->vt->container(shape);
    bool hit = false;
    if (keys.count > 0) {
        WaterInput input = {_mm_add_ps(local, _mm_setr_ps(0,10,0,0)), local, 0, {NULL,NULL}};
        WaterOutput output;
        output.fraction = 1.f;
        output.extra = output.keys[0] = -1;
        output.depth = 0;
        for (unsigned i = 0; i < (unsigned)keys.count; ++i) {
            struct alignas(16) { char buffer[512]; volatile unsigned m_canary; } canary;
            canary.m_canary = 0xdeafbeef;
            auto child = container->vt->child(container, keys.data[i], canary.buffer);
            RECON_ASSERT(canary.m_canary == 0xdeafbeef, "canary.m_canary == 0xdeafbeef",
                         PHYSFX_FILE, "PhysFxIsUnderwaterBody", 0x71);
            if (child->vt->ray(child, &input, &output)) { hit = true; break; }
        }
    }
    int capacity = keys.capacity;
    keys.count = keys.capacity = 0;
    if (capacity >= 0)
        g_1c06680.m_vptr->vf_28(&g_1c06680, keys.data, capacity * 4u);
    return hit;
}

static inline bool Underwater(const __m128* point)
{
    if (g_15209b4 != __FLT_MAX__)
        return g_15209b4 > ((const float*)point)[1];
    for (unsigned i = 0; i < g_16982c0.m_numBackgrounds; ++i) {
        const auto* bg = g_16982c0.m_backgrounds[i];
        if (bg && bg->m_waterBody && bg->field_04 == 1) {
            __m128 p = *point;
            if (PhysFxIsUnderwaterBody(&p, bg->m_waterBody)) return true;
        }
    }
    for (unsigned i = 0; i < g_16982c0.m_numFgWater; ++i) {
        __m128 p = *point;
        if (PhysFxIsUnderwaterBody(&p, g_16982c0.field_8a0[i])) return true;
    }
    return false;
}

// @func 0x00930850
bool sub_0930850(const __m128* point) { return Underwater(point); }

// @func 0x00930960
bool sub_0930960(const __m128* point)
{
    sub_08e4320();
    __m128 p = *point;
    bool result = Underwater(&p);
    sub_08e43c0();
    return result;
}


#include "unk/game-object.h"
#include "unk/level.h"
#include "unk/ndlib-util.h"

inline void* operator new(size_t, void* p) noexcept { return p; }

template<class T> static inline T FxRead(const void* ptr, unsigned offset)
{
    T result;
    __builtin_memcpy(&result, (const char*)ptr + offset, sizeof(T));
    return result;
}

// @func 0x00933300
bool sub_0933300(Unk_PhysFx* fx, const __m128* position, const __m128* normal,
                 float strength, U64 surface, RigidBody* other, bool special)
{
    float threshold = FxRead<float>(fx->m_pFxProto, 0x8c);
    if (threshold >= 0.f && strength >= threshold) {
        RigidBody* owner = fx->m_hBody.ToBody();
        Process* target = owner ? sub_0a6c2d0(owner) : NULL;
        if (other) {
            Process* source = Unk_ProcessFromHandle(FxRead<Unk_ProcessHandleRec*>(other, 0x88),
                                                   FxRead<U32>(other, 0x90));
            if (source && target) {
                Unk_AllocContext ctx = {11};
                void* payload = sub_0c81270(0x60, &ctx, 16);
                Unk_Vec4 rotation = sub_0c6e230(_mm_xor_ps(*normal, _mm_set1_ps(-0.f)),
                                                _mm_setr_ps(0,1,0,0), true);
                Locator loc(*position, rotation.m);
                ::new (payload) BoundFrame(loc, Unk_Binding(owner));
                Unk_ProcessHandle receiver = {target->m_pHandle, target->field_8c};
                Unk_BoxedValue ret, from, amount, data, end = {};
                sub_0becb20((BoxedValue*)&from, {source->m_pHandle, source->field_8c});
                amount.m_type = 6;
                __builtin_memcpy(&amount.m_value, &strength, 4);
                data.m_type = 13;
                sub_0becb40((void**)&data.m_value, payload);
                sub_0a71ca0(&ret, NULL, 0, 0x921be29e, receiver.m_pRec, receiver.m_id,
                            &from, &amount, &data, &end);
            }
        }
    }
    const auto* proto = fx->m_pFxProto;
    if (FxRead<U8>(proto, 0x91)) {
        __m128 v = _mm_mul_ps(*normal, _mm_setr_ps(0,1,0,1));
        if (_mm_cvtss_f32(_mm_add_ps(_mm_permute_ps(v,0x4e),
            _mm_add_ps(v,_mm_permute_ps(v,0x39)))) > .707f) return false;
    }
    __m128 pos = *position;
    return sub_09329b0(fx, &pos, strength, proto->m_numHits, FxRead<const void*>(proto, 16),
                       surface, 0, special, FxRead<U8>(proto, 0x92) != 0);
}

static inline float FxInverseMass(Unk_HkRigidBody* body)
{
    float v = FxRead<float>(body, 0x22c);
    if (v == 0.f && sub_0f6b390(body))
        v = FxRead<float>(sub_0f6b390(body), 0xdc);
    return v;
}

static inline float FxImpactStrength(float speed, float a, float b, bool special)
{
    if (special && b == 0.f) b = 1.f;
    return a + b > 0.f ? speed / (a + b) : speed;
}

// @func 0x009336b0
void sub_09336b0(Unk_PhysFx* fx, RigidBody*, Unk_HkRigidBody* self, Unk_HkRigidBody* other,
                 const Unk_ContactCallbackInfo& info)
{
    const auto* proto = fx->m_pFxProto;
    if ((!proto->m_numHits || ((FxRead<U8>(self,0x15c) | 1) == 5 && !fx->field_3a_b5))
        && FxRead<float>(proto,0x8c) < 0.f) return;
    if (!self || !other) return;
    unsigned layer = other->m_collidable.m_filterInfo & 63;
    bool special = ((1ull << layer) & 0xe0) != 0;
    if (special) {
        fx->field_38 = (fx->field_38 & ~0x2000000u) | ((layer == 5) << 25);
        if (!FxRead<U8>(proto,0x90)) return;
    } else if (!(fx->field_38 & 0x2000000u)) {
        RigidBody* body = sub_0a6c460(other);
        auto* peer = body ? FxRead<Unk_PhysFx*>(body,0x48) : NULL;
        if (peer) fx->field_38 |= peer->field_38 & 0x2000000u;
    }
    auto* event = (const Unk_HkContactPointEvent*)info.m_pEvent;
    float speed = __builtin_fabsf(FxRead<float>(event,0x38));
    float a = FxInverseMass(self), b = FxInverseMass(other);
    float strength = FxImpactStrength(speed, a, b, special);
    __m128 point = FxRead<__m128>(event->m_pContactPoint,0);
    __m128 normal = FxRead<__m128>(event->m_pContactPoint,16);
    if (info.m_isB) {
        point = _mm_add_ps(point,_mm_mul_ps(normal,_mm_permute_ps(normal,255)));
        normal = _mm_xor_ps(normal,_mm_setr_ps(-0.f,-0.f,-0.f,0.f));
    }
    RigidBody* body = sub_0904fa0(other);
    event = (const Unk_HkContactPointEvent*)info.m_pEvent;
    U64 surface = sub_0929070(other, event->m_bodies[!info.m_isB]->m_shapeKey);
    sub_0933300(fx, &point, &normal, strength, surface, body, special);
}

// @func 0x00933d40
void sub_0933d40(Unk_PhysFx* fx, RigidBody* body, Unk_HkRigidBody* self, Unk_HkRigidBody* other,
                 const Unk_PairRemovedInfo& info)
{
    if (fx->field_3a_b1 && sub_0904fa0(other) == fx->field_10.ToBody()) {
        struct Ids { U16* data; U32 count, capacity; };
        struct Manager {
            struct Slots { void* pad[13]; void (*getIds)(Manager*, Ids*); };
            const Slots* vt;
        };
        struct Entry { void* agent; const Unk_HkCollidable* collider; };
        Manager* manager = NULL;
        U32 count = FxRead<U32>(self,0x98);
        auto entries = FxRead<const Entry*>(self,0x90);
        for (U32 i=0; i<count; ++i) {
            if (entries[i].collider == &other->m_collidable) {
                manager = FxRead<Manager*>(entries[i].agent,8);
                break;
            }
        }
        Ids ids = {NULL,0,0x80000000u};
        if (manager) manager->vt->getIds(manager,&ids);
        if (!ids.count || (ids.count == 1 && ids.data[0] == FxRead<U16>(info.m_pEvent,0))) {
            AssignHandle(fx->field_10,NULL);
            fx->field_40 = _mm_setzero_ps();
            fx->field_3a_b1 = 0;
        }
        U32 cap = ids.capacity;
        ids.count = ids.capacity = 0;
        if (!(cap & 0x80000000u))
            g_1c06680.m_vptr->vf_28(&g_1c06680, ids.data, (cap*2) & 0x7ffffffe);
    }
    if (g_16d8f9e) {
        Process* p = sub_0a6c2d0(body);
        if (p) p->vf_30();
    }
}


static inline __m128 FxSumXYZ(__m128 v)
{
    return _mm_permute_ps(_mm_add_ps(_mm_permute_ps(v,0x4e),
                          _mm_add_ps(v,_mm_permute_ps(v,0x39))),0);
}

static inline __m128 FxVelocityAt(const Unk_HkRigidBody* body, __m128 point)
{
    __m128 r = _mm_sub_ps(point, body->field_1c0);
    __m128 w = FxRead<__m128>(body,0x240);
    __m128 cross = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(w,0xc9),_mm_permute_ps(r,0xd2)),
                             _mm_mul_ps(_mm_permute_ps(w,0xd2),_mm_permute_ps(r,0xc9)));
    return _mm_add_ps(cross,FxRead<__m128>(body,0x230));
}

// @func 0x00933920
void sub_0933920(Unk_PhysFx* fx, RigidBody*, Unk_HkRigidBody* self, Unk_HkRigidBody* other,
                 const Unk_ContactCallbackInfo& info)
{
    if ((FxRead<U8>(self,0x15c) | 1) == 5 && !fx->field_3a_b5) return;
    bool sliding = FxRead<U8>(fx->m_pFxProto,0x9c) != 0;
    if (sliding && !((1ull << (other->m_collidable.m_filterInfo & 63)) & 0xe0)) return;
    auto* list = ((const Unk_HkCollisionAddedEvent*)info.m_pEvent)->contacts;
    U32 count = (list->end - list->records) / 48;
    __m128 zero = _mm_setzero_ps(), one = _mm_set1_ps(1);
    __m128 sum = zero, num = zero;
    for (U32 i=0; i<count; ++i) {
        const U8* contact = list->records + 48*i;
        __m128 n = FxRead<__m128>(contact,16);
        __m128 d = _mm_permute_ps(n,255);
        if (_mm_cvtss_f32(d) > .01f) continue;
        __m128 p;
        if (sliding) p = FxRead<__m128>(contact,0);
        if (info.m_isB) {
            if (sliding) p = _mm_add_ps(p,_mm_mul_ps(n,d));
            n = _mm_xor_ps(n,_mm_setr_ps(-0.f,-0.f,-0.f,0));
        }
        if (sliding) {
            __m128 v = _mm_sub_ps(FxVelocityAt(other,p),FxVelocityAt(self,p));
            __m128 tangent = _mm_sub_ps(v,_mm_mul_ps(n,_mm_dp_ps(v,n,0x7f)));
            __m128 old = fx->field_90;
            if (_mm_cvtss_f32(_mm_dp_ps(tangent,tangent,0x7f)) >
                _mm_cvtss_f32(FxSumXYZ(_mm_mul_ps(old,old)))) fx->field_90 = tangent;
        } else {
            __m128 up = FxSumXYZ(_mm_mul_ps(n,_mm_setr_ps(0,1,0,0)));
            if (__builtin_fabsf(_mm_cvtss_f32(up)) > g_15209ac) {
                num = _mm_add_ps(num,one);
                sum = _mm_add_ps(sum,n);
            }
        }
    }
    if (sliding) return;
    __m128 inv = _mm_rcp_ps(num);
    inv = _mm_add_ps(inv,_mm_mul_ps(inv,_mm_sub_ps(one,_mm_mul_ps(num,inv))));
    __m128 avg = _mm_mul_ps(sum,_mm_and_ps(inv,_mm_cmpgt_ps(num,zero)));
    __m128 sq = FxSumXYZ(_mm_mul_ps(avg,avg));
    __m128 scale = _mm_rsqrt_ps(sq);
    scale = _mm_add_ps(scale,_mm_mul_ps(_mm_mul_ps(scale,_mm_set1_ps(.5f)),
                         _mm_sub_ps(one,_mm_mul_ps(_mm_mul_ps(scale,scale),sq))));
    __m128 normal = _mm_and_ps(_mm_cmpgt_ps(sq,_mm_set1_ps(1.e-30f)),_mm_mul_ps(avg,scale));
    RigidBody* support = sub_0904fa0(other);
    if (fx->field_10.ToBody() && fx->field_10.ToBody() != support &&
        !(_mm_cvtss_f32(_mm_permute_ps(normal,85)) > _mm_cvtss_f32(_mm_permute_ps(fx->field_40,85))))
        return;
    fx->field_40 = normal;
    AssignHandle(fx->field_10, support);
    fx->field_3a_b1 = 1;
}


#include "unk/sfx-process.h"

static inline Process* FxSpawn(U32 sound, Process* owner, U32 flags)
{
    alignas(16) U8 storage[sizeof(Unk_SfxSpawnInfo)];
    auto* spawn = (Unk_SfxSpawnInfo*)storage;
    Unk_ProcessHandle parent = {};
    if (owner) { parent.m_pRec = owner->m_pHandle; parent.m_id = owner->field_8c; }
    sub_0702e10(spawn,sound,parent,0,0,flags);
    return sub_0a80bb0((Unk_ProcessSpawnInfo*)spawn,NULL);
}
static inline void FxSend(Process* p, U32 msg, U32 type, const void* value, float amount)
{
    Unk_BoxedValue ret, first, a={}, b={}, c={};
    auto* record = p ? p->m_pHandle : NULL;
    U32 id = p ? p->field_8c : 0;
    first.m_type = type;
    if (type == 6) __builtin_memcpy(&first.m_value,&amount,4);
    else sub_0becb40((void**)&first.m_value,(void*)value);
    sub_0a71ca0(&ret,NULL,0,msg,record,id,&first,&a,&b,&c);
}
static inline float& FxTimer(Unk_PhysFx* fx,U32 slot)
{
    return slot == 4 ? fx->field_108 : fx->field_f8[slot];
}
static inline float FxClamp(float v)
{
    return v > 0.f ? (v < 1.f ? v : 1.f) : 0.f;
}

// @func 0x009312c0
void sub_09312c0(Unk_PhysFx* fx,U32 slot,float value,const Unk_Vec4* position)
{
    if (slot > 4) return;
    const auto* proto = fx->m_pFxProto;
    static const unsigned offsets[] = {0x2c,0x3c,0x4c,0x6c,0x58};
    unsigned off = offsets[slot];
    U32 sound = FxRead<U32>(proto,off);
    if (!sound) return;
    U32 noise = slot < 2 ? FxRead<U32>(proto,off+4) : 0;
    float low = slot >= 3 ? FxRead<float>(proto,off+4) : 0.f;
    float high = FxRead<float>(proto,off+(slot==2?4:8));
    float gain = FxRead<float>(proto,off+(slot==2?8:12));
    if (slot == 1) high = (high+high)*3.14159274f;
    RigidBody* body = fx->m_hBody.ToBody();
    Process* owner = body ? sub_0a6c2d0(body) : NULL;
    auto& h = fx->m_processes[slot];
    Process* p = Unk_ProcessFromHandle(h.m_pRec,h.m_id);
    Unk_Vec4 extra(_mm_set1_ps(__FLT_MAX__));
    if (!p) {
        p = FxSpawn(sound,owner,3);
        h.m_pRec = p ? p->m_pHandle : NULL;
        h.m_id = p ? p->field_8c : 0;
        if (!p) return;
    }
    FxSend(p,0xf4e74c83,10,position,0);
    if ((_mm_movemask_ps(_mm_cmpeq_ps(extra.m,_mm_set1_ps(__FLT_MAX__))) & 7) != 7)
        FxSend(p,0x09702065,11,&extra,0);
    float t = FxClamp((value-low)/(high-low));
    FxSend(p,0x019fe6d8,6,NULL,t*gain + (1.f-t)*0.f);
    FxTimer(fx,slot) = g_15209b0;
    if (noise && g_16d8fa8 && (fx->field_38 & 0x2000000u))
        g_16d8fa8(noise,position,owner,0);
}

// @func 0x00931800
void sub_0931800(Unk_PhysFx* fx,U32 slot)
{
    auto& h = fx->m_processes[slot];
    Process* p = Unk_ProcessFromHandle(h.m_pRec,h.m_id);
    if (!p) return;
    if (FxTimer(fx,slot) <= 0.f) {
        sub_0a7f5b0(p);
        h.m_pRec = NULL;
        h.m_id = 0;
    } else {
        FxSend(p,0x019fe6d8,6,NULL,0.f);
    }
}


#include "unk/game-ai.h"
#include "unk/startup.h"

static inline __m128 FxWorldPoint(__m128 v)
{
    const auto& t = g_16982c0.m_ws.m_qTrans;
    __m128 q = t.m_rotation;
    __m128 half = _mm_xor_ps(g_1c06690[16],_mm_set1_ps(-0.f));
    __m128 scale = _mm_add_ps(half,UnkV_Splat3(_mm_mul_ps(q,q)));
    __m128 along = _mm_mul_ps(q,_mm_dp_ps(q,v,0x7f));
    __m128 cross = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(v,0xd2),_mm_permute_ps(q,0xc9)),
                              _mm_mul_ps(_mm_permute_ps(v,0xc9),_mm_permute_ps(q,0xd2)));
    __m128 r = _mm_add_ps(_mm_mul_ps(UnkV_Splat3(q),cross),_mm_add_ps(along,_mm_mul_ps(v,scale)));
    return _mm_add_ps(_mm_add_ps(r,r),t.m_translation);
}

struct FxHit {
    U32 sound, prefix, noise;
    float low, high, minGain, maxGain;
    U8 includeAbove, pad[3];
    float delay;
    U8 once, pad25[3];
};
static_assert(sizeof(FxHit)==0x28,"hit stride");

// @func 0x009329b0
bool sub_09329b0(Unk_PhysFx* fx,__m128* position,float strength,U32 count,const void* records,
                 U64 surface,U32 offset,bool special,bool allowWater)
{
    if (!(fx->field_28 < 0.f) || fx->field_3a_b2 || fx->field_3a_b3) return false;
    Unk_Vec4 world(FxWorldPoint(*position));
    *position = world.m;
    fx->field_3a_b6 = Underwater(&world.m);
    auto hits = (const FxHit*)records;
    U8 material = (U8)surface;
    for (U32 i=0; i<count; ++i) {
        const FxHit& hit = hits[i];
        if (!special && !allowWater && fx->field_3a_b6) continue;
        if (!(strength >= hit.low) || (!(strength < hit.high) && !hit.includeAbove)) continue;
        U32 sound = hit.sound;
        if (hit.prefix && material) {
            U32 base = sub_0be8610(hit.prefix,"-",true);
            sound = sub_0be8610(base,material <= 0x48 ? g_1519620[material] : "invalid-data",true);
        }
        // The shift is a 32-bit x86 shift followed by a low-word test/store.
        U32 bit = 1u << (((U8)offset + i - 1) & 31);
        if (!sound || (hit.once && (fx->field_38_lo & bit))) continue;
        fx->field_38_lo |= (U16)bit;
        RigidBody* body = fx->m_hBody.ToBody();
        Process* owner = body ? sub_0a6c2d0(body) : NULL;
        auto* anchor = owner ? (NdLocatableObject*)((NdGameObject*)owner)->vf_438() : NULL;
        fx->field_28 = hit.delay;
        float limited = strength < hit.high ? strength : hit.high;
        float t = FxClamp((limited-hit.low)/(hit.high-hit.low));
        float lowGain = hit.minGain, gain = t*hit.maxGain + (1.f-t)*lowGain;
        if (fx->field_3a_b6 && !allowWater) return true;
        Process* p = FxSpawn(sound,anchor ? anchor : owner,3);
        if (anchor) {
            Locator loc = anchor->m_boundFrame.GetLocatorWs();
            Unk_Vec4 local(UnkQ_InvRotate(loc.m_rot.m,_mm_sub_ps(world.m,loc.m_pos.m)));
            FxSend(p,0xa75e1fee,10,&local,0);
        } else {
            FxSend(p,0xf4e74c83,10,&world,0);
        }
        gain = gain > lowGain ? gain : lowGain;
        FxSend(p,0x019fe6d8,6,NULL,gain);
        if (g_16d8fa8 && hit.noise && (fx->field_38 & 0x2000000u))
            g_16d8fa8(hit.noise,&world,owner,(U8)surface);
        if (g_16d8fb0 && g_1524a70.field_10[0x32])
            g_16d8fb0(owner,sound,gain,&world);
        return true;
    }
    return false;
}


static inline __m128 FxRecip(__m128 x)
{
    __m128 r = _mm_rcp_ps(x);
    return _mm_add_ps(r,_mm_mul_ps(r,_mm_sub_ps(_mm_set1_ps(1),_mm_mul_ps(x,r))));
}
static inline float FxLength(__m128 v, __m128* inverse = NULL)
{
    __m128 d = FxSumXYZ(_mm_mul_ps(v,v));
    __m128 r = _mm_rsqrt_ps(d);
    __m128 error = _mm_sub_ps(_mm_set1_ps(1),_mm_mul_ps(_mm_mul_ps(r,r),d));
    r = _mm_add_ps(r,_mm_mul_ps(_mm_mul_ps(r,_mm_set1_ps(.5f)),error));
    if (inverse) *inverse = r;
    return _mm_cvtss_f32(_mm_and_ps(_mm_cmpge_ps(d,_mm_set1_ps(__FLT_MIN__)),_mm_mul_ps(d,r)));
}
static inline float FxAbsDot(__m128 a, __m128 b)
{
    return __builtin_fabsf(_mm_cvtss_f32(FxSumXYZ(_mm_mul_ps(a,b))));
}
static inline bool FxActiveHistory(U8 bits,bool active)
{
    return (bits & 0xf0) == 0xf0 ||
           (active && (bits&0x18) && (bits&0x30) && (bits&0xc0) && (bits&0x60) && (bits&0x0c));
}

static inline void FxMovement(Unk_PhysFx* fx, Unk_RigidBodyData* body, const Unk_Vec4& pos)
{
    const auto* proto = fx->m_pFxProto;
    bool pair = proto && (FxRead<U32>(proto,0x2c) || FxRead<U32>(proto,0x3c));
    bool linear = proto && FxRead<U32>(proto,0x4c);
    if (proto && FxRead<U8>(proto,0x9c)) {
        RECON_ASSERT(!FxRead<U32>(proto,0x3c) && !linear,
                     "m_pFxProto->m_rollSound == INVALID_STRING_ID && !linearMovementEnabled",
                     PHYSFX_FILE,"Update",0x1f6);
        __m128 zero = _mm_setzero_ps();
        sub_0931200(fx,&fx->field_90,&zero);
        float speed = FxLength(fx->field_90);
        if (speed > g_1520998) sub_09312c0(fx,0,speed,&pos);
        else sub_0931800(fx,0);
        fx->field_90 = _mm_setzero_ps();
        return;
    }
    bool slide = fx->field_3a_b2, roll = fx->field_3a_b3;
    fx->field_3a_b2 = fx->field_3a_b3 = 0;
    pair = pair && fx->field_30 > g_1520990;
    if (!linear && !pair) {
        sub_0931800(fx,0);
        sub_0931800(fx,1);
        fx->field_3a_b4 = 0;
        fx->field_34 = fx->field_35 = 0;
        return;
    }
    __m128 velocity = FxRead<__m128>(body->m_pHkBody,0x230);
    __m128 omega = FxRead<__m128>(body->m_pHkBody,0x240);
    sub_0931200(fx,&velocity,&omega);
    __m128 inv;
    float speed = FxLength(velocity,&inv), spin = FxLength(omega);
    if (speed > g_1520998) {
        if (linear) sub_09312c0(fx,2,speed,&pos);
        if (pair && FxAbsDot(_mm_mul_ps(velocity,inv),fx->field_40) < g_15209a8) {
            bool rolling = false;
            if (!(spin <= g_152099c)) {
                __m128 axis = _mm_mul_ps(omega,FxRecip(_mm_set1_ps(spin)));
                __m128 dir = _mm_mul_ps(velocity,FxRecip(_mm_set1_ps(speed)));
                rolling = FxAbsDot(fx->field_40,axis) < g_15209a0 && FxAbsDot(dir,axis) < g_15209a4;
            }
            if (rolling) fx->field_3a_b3 = 1;
            else fx->field_3a_b2 = 1;
        }
    } else sub_0931800(fx,2);
    fx->field_34 = (fx->field_34 >> 1) | (fx->field_3a_b2 << 7);
    fx->field_35 = (fx->field_35 >> 1) | (fx->field_3a_b3 << 7);
    fx->field_3a_b3 = FxActiveHistory(fx->field_35,roll);
    fx->field_3a_b2 = FxActiveHistory(fx->field_34,slide);
    if (fx->field_3a_b2) sub_09312c0(fx,0,speed,&pos);
    else sub_0931800(fx,0);
    if (fx->field_3a_b3) sub_09312c0(fx,1,spin,&pos);
    else sub_0931800(fx,1);
}

// Constraint instance and data slots are views of the middleware ABI.
struct FxConstraintData {
    struct Slots {
        void* pad[12];
        unsigned (*kind)(FxConstraintData*);
        void* pad68;
        const void* (*runtime)(FxConstraintData*,void*);
    };
    const Slots* vt;
};
static inline const void* FxFindConstraint(Unk_HkRigidBody* hk,bool limit)
{
    for (U32 i=0; i<FxRead<U16>(hk,0x100); ++i) {
        const void* instance = FxRead<const void*>(FxRead<const void*>(hk,0xf8),i*64);
        auto* data = FxRead<FxConstraintData*>(instance,0x18);
        unsigned kind = data->vt->kind(data);
        if (!limit) {
            if (kind <= 7 && (0x87u & (1u << kind))) return instance;
        } else {
            if (kind == 2) return instance;
            if (kind == 7) {
                RECON_ASSERTF(false,"false",PHYSFX_FILE,"Update",0x2d9,
                              "Constraint limit hits on ragdoll constraint has not been implemented yet. Talk to programmer if you need it.\n");
                return instance;
            }
        }
    }
    return NULL;
}
static inline void FxConstraints(Unk_PhysFx* fx,Unk_RigidBodyData* body)
{
    if (FxRead<U32>(fx->m_pFxProto,0x6c)) {
        sub_08e4320();
        Unk_Vec4 pos(_mm_setzero_ps());
        float speed = 0;
        const void* instance = FxFindConstraint(body->m_pHkBody,false);
        if (instance) {
            __m128 w = FxRead<__m128>(body->m_pHkBody,0x240);
            auto* other = FxRead<const void*>(instance,0x30);
            if (other) w = _mm_sub_ps(w,FxRead<__m128>(other,0x240));
            sub_0931270(fx,&w);
            speed = FxLength(w)*_mm_cvtss_f32(FxRecip(_mm_set1_ps(6.28318548f)));
            __m128 a,b;
            sub_0f5ee50(instance,&a,&b);
            pos.m = FxWorldPoint(a);
        }
        if (speed > FxRead<float>(fx->m_pFxProto,0x70)) sub_09312c0(fx,3,speed,&pos);
        else sub_0931800(fx,3);
        sub_08e43c0();
    }
}
static inline void FxLimit(Unk_PhysFx* fx,Unk_RigidBodyData* body)
{
    if (!FxRead<U32>(fx->m_pFxProto,0x18)) return;
    sub_08e4320();
    const void* instance = FxFindConstraint(body->m_pHkBody,true);
    if (instance) {
        auto* data = FxRead<FxConstraintData*>(instance,0x18);
        auto* runtime = data->vt->runtime(data,FxRead<void*>(FxRead<void*>(instance,0x60),0x30));
        float strength = __builtin_fabsf(FxRead<float>(runtime,0x10));
        __m128 a,b;
        sub_0f5ee50(instance,&a,&b);
        auto* proto = fx->m_pFxProto;
        sub_09329b0(fx,&a,strength,FxRead<U32>(proto,0x18),FxRead<const void*>(proto,0x20),
                    0,8,false,false);
    }
    sub_08e43c0();
}


static inline void FxWaterCrossing(Unk_PhysFx* fx,RigidBody* body,const Unk_Vec4& pos)
{
    auto* proto = fx->m_pFxProto;
    if ((!FxRead<U32>(proto,0x7c) && !FxRead<U32>(proto,0x80)) || g_15209b4 == __FLT_MAX__)
        return;
    float depth = g_15209b4 - _mm_cvtss_f32(UnkV_Splat1(pos.m));
    fx->field_3a_b6 = depth >= 0.f;
    if (!fx->field_3a_b6) return;
    __m128 previous = FxRead<__m128>(body,0x20);
    if (!(g_15209b4 < _mm_cvtss_f32(UnkV_Splat1(previous)))) return;
    __m128 d = _mm_sub_ps(previous,pos.m);
    Unk_Vec4 point(_mm_add_ps(pos.m,_mm_mul_ps(_mm_mul_ps(_mm_set1_ps(depth),d),
                                                 FxRecip(UnkV_Splat1(d)))));
    if (FxRead<U32>(proto,0x7c)) {
        BoundFrame frame(point,Unk_Binding());
        sub_08cffe0(g_16970f0,&frame,FxRead<U32>(fx->m_pFxProto,0x7c),NULL,0,PHYSFX_FILE,0x2f9);
    }
    U32 sound = FxRead<U32>(fx->m_pFxProto,0x80);
    if (sound) {
        alignas(16) U8 info[sizeof(Unk_SfxSpawnInfo)];
        sub_0703250(info,sound,point,0);
        sub_0a80bb0((Unk_ProcessSpawnInfo*)info,NULL);
    }
    fx->field_3a_b6 = 1;
}

// @func 0x00931970
// Update [N assert strings]. Persistent sound slots in order of their use at 0x931970.
void sub_0931970(Unk_PhysFx* fx)
{
    RigidBody* owner = fx->m_hBody.ToBody();
    if (!owner) return;
    Process* process = sub_0a6c2d0(owner);
    const void* flags = process ? sub_07dea90(process) : NULL;
    if (g_1524c08[8] && (FxRead<U8>(flags,1) & 2)) return;
    auto* body = (Unk_RigidBodyData*)owner;
    if (sub_08e97a0(body) != 3 && !fx->field_3a_b5) {
        for (U32 i=0; i<5; ++i) {
            FxTimer(fx,i) = -1.f;
            sub_0931800(fx,i);
        }
        fx->field_3a_b0 = fx->field_3a_b1 = 0;
        fx->field_34 = fx->field_35 = 0;
        return;
    }
    float dt = GetProcessDeltaTime();
    fx->field_28 -= dt;
    fx->field_2c -= dt;
    for (U32 i=0; i<5; ++i) FxTimer(fx,i) -= dt;
    if (!fx->field_3a_b1) fx->field_30 = 0;
    else if (fx->field_3a_b0) fx->field_30 += dt;
    bool active = sub_0f69160(body->m_pHkBody);
    Unk_Vec4 pos(FxRead<__m128>(owner,0));
    if (active) {
        Unk_Vec4 copy(pos);
        const void* listener = sub_070dba0(&g_1622210,&copy);
        __m128 d = _mm_sub_ps(pos.m,FxRead<__m128>(listener,0x40));
        float range = FxRead<float>(fx->m_pFxProto,0x28);
        active = range*range > _mm_cvtss_f32(FxSumXYZ(_mm_mul_ps(d,d)));
    }
    if (!active || fx->field_3a_b5) {
        for (U32 i=0; i<5; ++i) sub_0931800(fx,i);
        fx->field_3a_b0 = fx->field_3a_b1;
        fx->field_34 = fx->field_35 = 0;
        if (!(fx->field_38 & 0x4000000)) fx->field_38 &= ~0x2000000u;
        fx->field_38 &= ~0x4000000u;
        return;
    }
    FxMovement(fx,body,pos);
    FxConstraints(fx,body);
    auto* proto = fx->m_pFxProto;
    if (FxRead<U32>(proto,0x58)) {
        float peak = fx->field_a0;
        float limit = FxRead<float>(proto,0x60);
        peak -= (peak > limit ? peak : limit) / FxRead<float>(proto,0x68) * dt;
        fx->field_a0 = peak < 0.f ? 0.f : peak;
        __m128 velocity = sub_0a6c600(owner).m;
        if (fx->field_3a_b8) {
            float accel = FxLength(_mm_sub_ps(velocity,fx->field_80)) *
                          _mm_cvtss_f32(FxRecip(_mm_set1_ps(dt)));
            if (accel > fx->field_a0) fx->field_a0 = accel;
        }
        fx->field_80 = velocity;
        fx->field_3a_b8 = 1;
        if (fx->field_a0 > FxRead<float>(fx->m_pFxProto,0x5c))
            sub_09312c0(fx,4,fx->field_a0,&pos);
        else sub_0931800(fx,4);
    }
    FxLimit(fx,body);
    FxWaterCrossing(fx,owner,pos);
    fx->field_3a_b0 = fx->field_3a_b1;
}
