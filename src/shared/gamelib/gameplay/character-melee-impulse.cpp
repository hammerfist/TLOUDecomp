// TU 981. Joint motion probes for Character +0x470.
#include "unk/character-joint-probe.h"
#include "unk/assert.h"

// [I] Map the previous frame into the current frame of the supporting body.
static inline Locator SupportDelta(NdGameObject* owner)
{
    const Locator* poses = (const Locator*)sub_07e49a0(owner);
    if (!poses)
        return Locator(_mm_setzero_ps(), _mm_setr_ps(0, 0, 0, 1));
    __m128 inv = UnkQ_Conj(poses[1].m_rot.m);
    __m128 local = UnkQ_Rotate(inv, _mm_sub_ps(_mm_setzero_ps(), poses[1].m_pos.m));
    return Locator(_mm_add_ps(UnkQ_Rotate(poses[0].m_rot.m, local), poses[0].m_pos.m),
                   UnkQ_Mul(poses[0].m_rot.m, inv));
}

// @func 0x0095e9a0
void sub_095e9a0(void* p)
{
    auto* self = (Unk_JointProbeSet*)p;
    self->count = 0;
    sub_0936f00(self->Job());
}

// @func 0x0095e9c0
void sub_095e9c0(void* p)
{
    auto* job = ((Unk_JointProbeSet*)p)->Job();
    sub_0937230(job);
    sub_0927c10(job);
}

// @func 0x0095e9f0
void sub_095e9f0(Unk_JointProbeSet* self, I32 index, float radius, float strength)
{
    RECON_ASSERT(self->count < 12, "m_numJoints < kMaxNumJoints",
                 "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/character-melee-impulse.cpp",
                 "AddJoint", 0x19);
    auto& joint = self->joints[self->count++];
    joint.index = index;
    joint.radius = radius;
    joint.strength = strength;
    joint.previous.m = _mm_set1_ps(__builtin_nanf(""));
}

// @func 0x0095ea90
void sub_095ea90(Unk_JointProbeSet* self, I32 index)
{
    for (U32 i = 0; i < self->count; ++i) {
        if (self->joints[i].index == index) {
            // Q14: the count is stored after the copy, as in the image.
            self->joints[i] = self->joints[self->count - 1];
            --self->count;
            break;
        }
    }
}

// @func 0x0095eae0
void sub_095eae0(Unk_JointProbeSet* self)
{
    self->count = 0;
}

// @func 0x0095eaf0
void sub_095eaf0(void* p, Process* owner)
{
    auto* self = (Unk_JointProbeSet*)p;
    auto* obj = (NdGameObject*)owner;
    auto* job = self->Job();
    sub_0927f80(job);
    if (sub_0937210(job)) {
        Locator delta = SupportDelta(obj);
        U32 count = *(U32*)(self->storage + 0x50);
        U64 seen[60];  // [V] 12 probes, up to 5 hits each
        U32 used = 0;
        for (U32 i = 0; i < count; ++i) {
            U32 hits = sub_09377f0(job, i);
            for (U32 j = 0; j < hits; ++j) {
                Unk_ProbeHitObject hit = sub_0937b40(job, i, j);
                if (!hit.m_hBody.m_pBody)
                    continue;
                // [V] The cast returns a full-width identity at +0x18.
                U64 id;
                __builtin_memcpy(&id, &hit.m_hBody.m_id, sizeof(id));
                U32 k = 0;
                while (k < used && seen[k] != id)
                    ++k;
                if (k < used)
                    continue;
                seen[used++] = id;
                Unk_Vec4 point = sub_0937a60(job, i, j);
                Unk_Vec4 offset = sub_0937c30(job, i, j);
                Unk_Vec4 dir = sub_0937730(job, i);
                Unk_ImpulseRequest req;
                req.m_point.m = _mm_add_ps(UnkQ_Rotate(delta.m_rot.m, _mm_add_ps(point.m, offset.m)), delta.m_pos.m);
                req.field_10.m = UnkQ_Rotate(delta.m_rot.m, dir.m);
                req.field_20.m = req.field_30.m = _mm_set1_ps(self->strength[i]);
                req.field_40.m = UnkV_Splat0(sub_0937710(job, i));
                req.field_50.m = _mm_set1_ps(0.3f);
                req.field_70 = 0;
                req.field_78 = nullptr;
                Unk_Vec4 a = sub_09376d0(job, i);
                Unk_Vec4 b = sub_09376f0(job, i);
                __m128 v = _mm_sub_ps(b.m, a.m);
                req.field_60.m = _mm_mul_ps(UnkV_SafeSqrt(UnkV_Dot3(v, v)), _mm_set1_ps(30));
                sub_09477b0((Unk_RigidBodyData*)hit.m_hBody.m_pBody, &req);
            }
        }
        sub_0937230(job);
    }
    if (!self->count)
        return;

    Locator delta = SupportDelta(obj);
    auto* cache = (Unk_AnimDataSub28*)((U8*)sub_07dcab0(obj) + 0x28);
    sub_0936fc0(job, self->count, 5, 0x80, 0, nullptr, 0);
    U32 n = 0;
    for (U32 i = 0; i < self->count; ++i) {
        auto& joint = self->joints[i];
        Unk_Vec4 current = *sub_09f6a80(cache, joint.index);
        __m128 old = joint.previous.m;
        __m128 mask = _mm_set1_ps(__builtin_inff());
        __m128 xyz = _mm_permute_ps(old, 0xa4);
        if (!_mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(xyz, mask), mask))) {
            Unk_Vec4 start(_mm_add_ps(UnkQ_Rotate(delta.m_rot.m, old), delta.m_pos.m));
            sub_0937240(job, n, &start, &current);
            sub_09372b0(job, n, joint.radius);
            Unk_ProcessHandle ignore = {};
            sub_09373f0(job, n, 0x178a18, 0, &ignore);
            self->strength[n++] = joint.strength;
        }
        joint.previous = current;
    }
    if (n)
        sub_09370e0(job, "", 0, "", n);
    else
        sub_0937230(job);
}
