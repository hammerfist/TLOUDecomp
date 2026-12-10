// t1ps4/src/game/gamephys/character-ragdoll.cpp (TU 349, 0x2b8c50..0x2b95d7, 15 functions).
// Reconstruction by o55-gphy-1.  Path from the assert file string passed to the particle spawner
// (0x2b9144, 0x2b94da).
//
// The character ragdoll: a subclass (vtable vt_149e4e8, 0x2a0 bytes, created by the factory in
// tu_0347.cpp) of the gamelib ragdoll (ragdoll.cpp, TU 962, vtable vt_14e87b8).  It adds one
// pointer per body (+0x290) to an entry of the DC list 0xbc4d130c (per-joint impact effects),
// filled by joint id when the ragdoll is set up (vf_b0); each frame (vf_48) a body whose state
// +0x170 is positive plays its entry once: a particle effect and a sound process at the body
// position, chosen by the body's downward speed, with the effect rotated to a random yaw.  The
// first contact of a body whose joint is in a fixed set of five ids plays effect 0x6940dc1e once
// (vf_70).  Class names UNRESOLVED (no type registration); roles INFERRED.
//
// Four of the TU's functions (0x2b95a0, 0x2b95b0, 0x2b95c0, 0x2b95d0) are slots of the BASE
// vtable too (vt_14e87b8 +0x28/+0x30/+0xc8/+0xd0): inline virtuals of the ragdoll class emitted
// here.  They are written as Unk_14e87b8 members.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <x86intrin.h>

#include "unk/process.h"       // Process, Unk_BoxedValue, sub_0a80bb0, sub_0a71ca0
#include "unk/bound-frame.h"   // BoundFrame, Unk_Binding, Locator, UnkQ_Mul
#include "unk/simd-vec.h"
#include "unk/script.h"        // LookupPointer
#include "unk/memory.h"        // sub_0c6f700
#include "unk/ndlib-util.h"    // sub_0becb40
#include "unk/sfx-process.h"   // sub_07033f0
#include "unk/game-object.h"   // g_16970f0, sub_08cffe0
#include "unk/ndphys.h"        // Unk_14e87b8, Unk_149e4e8, Unk_RagdollJointFx

#define CHARACTER_RAGDOLL_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/gamephys/character-ragdoll.cpp"

// Shortest-arc rotation from `from` to `to` as inlined from the vector library (same sequence as
// ArmIk_ShortestArc in armik.cpp): identity when the directions (nearly) agree, (0, 1, 0, 0)
// when the cross product vanishes and they point apart.
static inline __m128 CharRagdoll_ShortestArc(__m128 from, __m128 to)
{
    __m128 q = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    float dot = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(from, to)));
    if (0.999999f > dot) {
        __m128 c = _mm_sub_ps(_mm_mul_ps(from, _mm_permute_ps(to, 9)), _mm_mul_ps(_mm_permute_ps(from, 9), to));
        __m128 cSq = UnkV_Splat0(UnkV_HSum3(_mm_permute_ps(_mm_mul_ps(c, c), 9)));
        float len = _mm_cvtss_f32(UnkV_SafeSqrt(cSq));
        if (len > 1e-5f) {
            float h = dot * 0.5f;
            float cw2 = h + 0.5f;
            float cw = cw2 <= 0.0f ? 0.0f : _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(cw2)));   // vsqrtss (no errno path) [V]
            float sw2 = 0.5f - h;
            float sw = sw2 <= 0.0f ? 0.0f : _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(sw2)));
            __m128 v = _mm_mul_ps(_mm_permute_ps(c, 9), _mm_set1_ps(sw / len));
            __m128 p = _mm_castpd_ps(_mm_blend_pd(_mm_castps_pd(v),
                                                  _mm_castps_pd(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f)), 2));
            __m128 v4 = _mm_shuffle_ps(p, _mm_shuffle_ps(v, p, 0xf6), 0x84);
            __m128 cwv = _mm_permute_ps(_mm_set_ss(cw), 0x24);
            q = _mm_shuffle_ps(v4, _mm_shuffle_ps(cwv, v4, 0xe7), 0x24);
        } else if (0.0f > dot) {
            q = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
        }
    }
    return q;
}

// @func 0x002b8c50
Unk_149e4e8::Unk_149e4e8()
{
}

// @func 0x002b8c80
// Set-up: the base set-up with its last two arguments forced to (1, 0), then a cleared table of
// one effect pointer per body.  a12 / a13 are not read [V].
void Unk_149e4e8::vf_10(Process* pOwner, const Unk_JointedBodySkel* pSkel, void* a3, void* a4, uint32_t a5,
                        float f0, float f1, bool a6, uint32_t a7, void* a8, bool a9, bool a10, void* a11,
                        int32_t a12, int32_t a13)
{
    Unk_14e87b8::vf_10(pOwner, pSkel, a3, a4, a5, f0, f1, a6, a7, a8, a9, a10, a11, 1, 0);
    field_298 = false;
    uint32_t n = sub_08d2850(this);
    field_290 = new const Unk_RagdollJointFx*[n]();
}

// @func 0x002b8d30
// Binds pFx to the first body whose joint id matches it (no caller in the image; inlined in
// 0x2b8d90 and 0x2b9380).
void Unk_149e4e8::sub_02b8d30(const Unk_RagdollJointFx* pFx)
{
    for (int64_t i = 0; i < m_pSkel->field_40->m_count; i++) {
        int64_t body = m_pSkel->field_30[i];
        if (body >= 0 && pFx->m_jointId == field_c8[i].m_jointId) {
            field_290[body] = pFx;
            return;
        }
    }
}

// @func 0x002b8d90
// Binds every entry of the DC list listId (no caller in the image).
void Unk_149e4e8::sub_02b8d90(uint32_t listId)
{
    const Unk_RagdollJointFxList* pList = (const Unk_RagdollJointFxList*)LookupPointer(listId);
    for (uint32_t i = 0; i < pList->m_count; i++)
        sub_02b8d30(&pList->m_pItems[i]);
}

// @func 0x002b8e30
// Plays the pending impact effect *ppFx at pos once: particle effect field_08 / sound field_10
// when the downward speed (-vel.y, at least 0) exceeds field_14, else field_04 / field_0c.  The
// particle is oriented from +Y to `up`, then turned by a random yaw.  The sound process gets
// event 0xf4e74c83 with the position.
void sub_02b8e30(const Unk_RagdollJointFx** ppFx, Unk_Vec4 pos, Unk_Vec4 up, Unk_Vec4 vel)
{
    if (*ppFx == NULL)
        return;

    __m128 arc = CharRagdoll_ShortestArc(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f), up.m);

    // Random yaw: angle = random * 2 * pi, quaternion (0, sin(angle/2), 0, cos(angle/2)), normalised.
    float half = sub_0c6f700() * 2.0f * 3.14159274f * 0.5f;
    __m128 s = _mm_mul_ps(_mm_set1_ps(_FSin(half, 0)), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
    __m128 yaw = _mm_blend_ps(_mm_permute_ps(_mm_set_ss(_FSin(half, 1)), 0x24), s, 7);
    yaw = _mm_mul_ps(yaw, UnkV_RsqrtNR(UnkV_Dot4(yaw, yaw)));

    BoundFrame frame(Locator(pos.m, UnkQ_Mul(arc, yaw)), Unk_Binding());

    __m128 fall = _mm_max_ps(_mm_setzero_ps(), _mm_sub_ps(_mm_setzero_ps(), _mm_set1_ps(((const float*)&vel)[1])));
    float fallSpeed = _mm_cvtss_f32(fall);

    StringId32 effect = fallSpeed > (*ppFx)->field_14 ? (*ppFx)->field_08 : (*ppFx)->field_04;
    if (effect != 0)
        sub_08cffe0(g_16970f0, &frame, effect, NULL, 0, CHARACTER_RAGDOLL_FILE, 0x5b);

    StringId32 sound = fallSpeed > (*ppFx)->field_14 ? (*ppFx)->field_10 : (*ppFx)->field_0c;
    if (sound != 0) {
        alignas(16) uint8_t info[0x220];   // sound-process spawn info (sfx-process.cpp) [I size]
        sub_07033f0(info, sound, 0);
        Process* pProcess = sub_0a80bb0((Unk_ProcessSpawnInfo*)info, NULL);
        Unk_ProcessHandleRec* pRec = NULL;
        U32 id = 0;
        if (pProcess != NULL) {
            pRec = pProcess->m_pHandle;
            id = pProcess->field_8c;
        }
        Unk_BoxedValue p0, p1, p2, p3, ret;
        p0.m_type = 10;
        sub_0becb40((void**)&p0.m_value, &pos);
        p1.m_value = 0; p1.m_type = 0;
        p2.m_value = 0; p2.m_type = 0;
        p3.m_value = 0; p3.m_type = 0;
        sub_0a71ca0(&ret, NULL, 0, 0xf4e74c83, pRec, id, &p0, &p1, &p2, &p3);
    }
    *ppFx = NULL;
}

// @func 0x002b9290
// Per-frame update: after the base update, every body whose state +0x170 is positive plays its
// pending impact effect at its position (+0x160), with +Y as up and the physics body's +0x230 as
// velocity.
void Unk_149e4e8::vf_48()
{
    Unk_14e87b8::vf_48();
    if (field_f8 == NULL || field_50 == NULL || sub_08d2850(this) == 0)
        return;
    uint32_t i = 0;
    do {
        if (field_f8[i].field_170 > 0.0f) {
            const Unk_RagdollJointFx** ppFx = &field_290[i];
            Unk_Vec4 pos = field_f8[i].field_160;
            Unk_Vec4 up = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
            Unk_Vec4 vel = *(const Unk_Vec4*)((const uint8_t*)sub_08d4bb0(this, i) + 0x230);   // [V] +0x230 [I velocity]
            sub_02b8e30(ppFx, pos, up, vel);
        }
        i++;
    } while (i < sub_08d2850(this));
}

// @func 0x002b9380
// Set-up hook: the base one, then bind the DC list 0xbc4d130c.
void Unk_149e4e8::vf_b0()
{
    Unk_14e87b8::vf_b0();
    sub_02b8d90(0xbc4d130c);
}

// @func 0x002b9430
// Contact of a physics body: when the ragdoll is armed (field_275) and nothing played yet, a
// body whose joint id is one of five ids plays effect 0x6940dc1e once at the contact position.
// Then the contact body is recorded (0x940a60, NULL) and field_278 cleared.
void Unk_149e4e8::vf_70(Unk_HkRigidBody* pHkBody, const Unk_Vec4& posWs)
{
    if (!field_275 || field_298)
        return;
    uint32_t index = GetBodyIndex(this, pHkBody);
    switch (field_c8[index].m_jointId) {
    case 0x3cbd26ae:
    case 0x6618e562:
    case 0x3ce8ca72:
    case 0x1190ddfa:
    case 0x27c0c70a: {
        field_298 = true;
        BoundFrame frame(posWs, Unk_Binding());
        sub_08cffe0(g_16970f0, &frame, 0x6940dc1e, NULL, 0, CHARACTER_RAGDOLL_FILE, 0x92);
        break;
    }
    }
    sub_0940a60(this, NULL);
    field_278 = false;
}

// @func 0x002b9520
// Relocation: the base one, then the effect table pointer.
void Unk_149e4e8::vf_88(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    Unk_14e87b8::vf_88(delta, lo, hi);
    char* q = (char*)field_290;
    if (q < (char*)hi && q >= (char*)lo && q)
        field_290 = (const Unk_RagdollJointFx**)(q + delta);
}

// @func 0x002b9570 sym=_ZN11Unk_149e4e8D1Ev
// @func 0x002b9580 sym=_ZN11Unk_149e4e8D0Ev
Unk_149e4e8::~Unk_149e4e8()
{
}

// @func 0x002b95a0
Unk_14e87b8* Unk_14e87b8::vf_28()
{
    return this;
}

// @func 0x002b95b0
Unk_14e87b8* Unk_14e87b8::vf_30()
{
    return this;
}

// @func 0x002b95c0
bool Unk_14e87b8::vf_c8()
{
    return true;
}

// @func 0x002b95d0
bool Unk_14e87b8::vf_d0()
{
    return field_26d;
}
