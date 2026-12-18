// shared/src/gamelib/gameplay/human-center-of-mass.cpp (TU 980, 0x95d030..0x95e991, 19 functions).
// Reconstruction by o55-gik-1.  Path: the TU's unique .cpp path string (database `tus`).
//
// Centre of mass of a humanoid from two 15-entry segment tables (joint string id, segment centre
// offset in the joint frame, mass in percent; the masses sum to 100).  The tables are built by the
// TU's static initialiser; s_16e2cd0 names joints of an attach system (sub_0a053b0 / GetLocator),
// s_16e2fa0 joints of a skeleton (sub_09d13b0 / sub_09de540).  The offset vectors carry w == y
// as stored in the image.
//
#include "unk/human-com-pose.h"
#include "unk/assert.h"
#include "unk/msg.h"
#include <stddef.h>
#include <stdint.h>

#include "unk/anim-layer.h"     // sub_09d13b0, sub_09de540, GetLocator, Unk_AnimSkelInfo
#include "unk/bound-frame.h"    // Locator, UnkQ_Rotate
#include "unk/gamelib-script.h" // sub_0a053b0
#include "unk/process.h"        // U8, U32, I32, StringId32
#include "unk/simd-vec.h"

// One body segment (0x30 bytes).  [V 0x95d070..0x95d0fd, 0x95e5d0]
struct Unk_HcomSegment
{
    StringId32 m_joint;     // +0x00 joint / attach point id
    Unk_Vec4   m_offset;    // +0x10 segment centre in the joint frame
    float      m_mass;      // +0x20 percent of the body mass
};

// @func 0x0095e5d0 sym=_GLOBAL__sub_I_human_center_of_mass.cpp
// Static initialiser: fills the two segment tables (bss 0x16e2cd0 and 0x16e2fa0, 15 x 0x30
// bytes each).  The string ids are kept as numbers (their strings are not known).
static Unk_HcomSegment s_16e2cd0[15] = {
    { 0x3411880a, Unk_Vec4(_mm_setr_ps(0.0048f, 0.0085f, -0.1413f, 0.0085f)), 2.4f },
    { 0xc7ccd918, Unk_Vec4(_mm_setr_ps(0.0034f, 0.0024f, -0.1009f, 0.0024f)), 1.7f },
    { 0xc6c787fb, Unk_Vec4(_mm_setr_ps(0.0051f, 0.0133f, -0.0925f, 0.0133f)), 0.6f },
    { 0x879756d8, Unk_Vec4(_mm_setr_ps(-0.0048f, -0.0085f, 0.1413f, -0.0085f)), 2.4f },
    { 0xf23d57ff, Unk_Vec4(_mm_setr_ps(-0.0034f, -0.0024f, 0.1009f, -0.0024f)), 1.7f },
    { 0xf336091c, Unk_Vec4(_mm_setr_ps(-0.0051f, -0.0133f, 0.0925f, -0.0133f)), 0.6f },
    { 0x7141cb0e, Unk_Vec4(_mm_setr_ps(0.0167f, -0.0207f, -0.217f, -0.0207f)), 12.3f },
    { 0xbed82340, Unk_Vec4(_mm_setr_ps(0.0028f, -0.0189f, -0.1616f, -0.0189f)), 4.8f },
    { 0x63470530, Unk_Vec4(_mm_setr_ps(0.0043f, 0.0616f, -0.0215f, 0.0616f)), 1.2f },
    { 0xc2c715dc, Unk_Vec4(_mm_setr_ps(-0.0167f, 0.0207f, 0.217f, 0.0207f)), 12.3f },
    { 0xce0d66d3, Unk_Vec4(_mm_setr_ps(-0.0028f, 0.0189f, 0.1616f, 0.0189f)), 4.8f },
    { 0x56b68bd7, Unk_Vec4(_mm_setr_ps(-0.0043f, -0.0616f, 0.0215f, -0.0616f)), 1.2f },
    { 0x1ec37151, Unk_Vec4(_mm_setr_ps(0.0f, -0.002f, -0.0075f, -0.002f)), 14.2f },
    { 0x4f62cd9d, Unk_Vec4(_mm_setr_ps(0.0f, -0.0489f, -0.0694f, -0.0489f)), 33.3f },
    { 0x62a65be3, Unk_Vec4(_mm_setr_ps(0.0f, 0.0153f, 0.0377f, 0.0153f)), 6.7f },
};
static Unk_HcomSegment s_16e2fa0[15] = {
    { 0x43cd3726, Unk_Vec4(_mm_setr_ps(0.0048f, 0.0085f, -0.1413f, 0.0085f)), 2.4f },
    { 0x64819adf, Unk_Vec4(_mm_setr_ps(0.0034f, 0.0024f, -0.1009f, 0.0024f)), 1.7f },
    { 0x658ac43c, Unk_Vec4(_mm_setr_ps(0.0051f, 0.0133f, -0.0925f, 0.0133f)), 0.6f },
    { 0x756e4e81, Unk_Vec4(_mm_setr_ps(-0.0048f, -0.0085f, 0.1413f, -0.0085f)), 2.4f },
    { 0x56f87b24, Unk_Vec4(_mm_setr_ps(-0.0034f, -0.0024f, 0.1009f, -0.0024f)), 1.7f },
    { 0x57f325c7, Unk_Vec4(_mm_setr_ps(-0.0051f, -0.0133f, 0.0925f, -0.0133f)), 0.6f },
    { 0x0d9c305d, Unk_Vec4(_mm_setr_ps(0.0167f, -0.0207f, -0.217f, -0.0207f)), 12.3f },
    { 0xaf33bec5, Unk_Vec4(_mm_setr_ps(0.0028f, -0.0189f, -0.1616f, -0.0189f)), 4.8f },
    { 0xc00a46f7, Unk_Vec4(_mm_setr_ps(0.0043f, 0.0616f, -0.0215f, 0.0616f)), 1.2f },
    { 0x6051b77f, Unk_Vec4(_mm_setr_ps(-0.0167f, 0.0207f, 0.217f, 0.0207f)), 12.3f },
    { 0x9ac23022, Unk_Vec4(_mm_setr_ps(-0.0028f, 0.0189f, 0.1616f, 0.0189f)), 4.8f },
    { 0xf273a70c, Unk_Vec4(_mm_setr_ps(-0.0043f, -0.0616f, 0.0215f, -0.0616f)), 1.2f },
    { 0x5c11c590, Unk_Vec4(_mm_setr_ps(0.0f, -0.002f, -0.0075f, -0.002f)), 14.2f },
    { 0xb5afab6e, Unk_Vec4(_mm_setr_ps(0.0f, -0.0489f, -0.0694f, -0.0489f)), 33.3f },
    { 0x12249e7c, Unk_Vec4(_mm_setr_ps(0.0f, 0.0153f, 0.0377f, 0.0153f)), 6.7f },
};

// A compiler-only fence keeps the startup stores from folding into static data.
static struct Unk_Init95e5d0
{
    Unk_Init95e5d0() { __atomic_signal_fence(__ATOMIC_RELEASE); }
} s_retainStartup;

// Mass-weighted sum divided by the total mass (reciprocal with one Newton step).
static inline __m128 WeightedMean(__m128 sum, float total)
{
    return _mm_mul_ps(UnkV_RecipNR(_mm_set1_ps(total)), sum);
}

// @func 0x0095d030
// Centre of mass from the attach points of `pAttachSystem` (segments whose point is missing are
// skipped).
Unk_Vec4 sub_095d030(void* pAttachSystem)
{
    __m128 sum = _mm_setzero_ps();
    float total = 0.0f;
    for (const Unk_HcomSegment* s = s_16e2cd0; s != s_16e2cd0 + 15; ++s) {
        Unk_AttachIndex index(0xff);
        if (sub_0a053b0(pAttachSystem, &index, s->m_joint)) {
            Locator loc = GetLocator(pAttachSystem, index);
            __m128 p = _mm_add_ps(UnkQ_Rotate(loc.m_rot.m, s->m_offset.m), loc.m_pos.m);
            const float mass = s->m_mass;
            sum = _mm_add_ps(sum, _mm_mul_ps(_mm_set1_ps(mass), p));
            total += mass;
        }
    }
    return WeightedMean(sum, total);
}

// @func 0x0095d6e0
// Centre of mass from the joint locators `pJoints` of skeleton `skelId` (joints the skeleton
// lacks are skipped).  The skeleton pointer is not checked for NULL.
Unk_Vec4 sub_095d6e0(U32 skelId, const Locator* pJoints)
{
    const Unk_AnimSkelInfo* pSkel = sub_09d13b0(skelId);
    __m128 sum = _mm_setzero_ps();
    float total = 0.0f;
    for (const Unk_HcomSegment* s = s_16e2fa0; s != s_16e2fa0 + 15; ++s) {
        const int16_t index = sub_09de540(pSkel->m_38, pSkel->m_numJoints, s->m_joint);
        // As compiled: the test is `index != 0` (`test ax, ax`), so joint 0 is skipped and a
        // missing joint (-1) reads pJoints[-1].  Kept.
        if (index != 0) {
            const Locator& loc = pJoints[index];
            __m128 p = _mm_add_ps(UnkQ_Rotate(loc.m_rot.m, s->m_offset.m), loc.m_pos.m);
            const float mass = s->m_mass;
            sum = _mm_add_ps(sum, _mm_mul_ps(_mm_set1_ps(mass), p));
            total += mass;
        }
    }
    return WeightedMean(sum, total);
}

// ---- functions without callers (file-local overlays, layouts INFERRED from these alone) -------

// 16-byte-element buffer: count, capacity 15, data (new[] of 0xf0 bytes).
struct Unk_HcomBuffer
{
    Unk_HcomPoints points;
    U32       m_10;     // +0x10 (0x95e530 only)
};

// Two 0x60-byte records selected by +0xc0; each starts with a buffer (pointer +0x08 / +0x68).
struct Unk_HcomRecord
{
    Unk_HcomBuffer m_buf;   // +0x00
    U8       pad_18[8];
    Unk_Vec4 m_20;          // +0x20 [V 0x95e31f]
    Unk_Vec4 m_30;          // +0x30 [V 0x95e33f]
    Unk_Vec4 velocity;      // +0x40 [V] centre delta divided by elapsed time
    bool     valid;         // +0x50 [V]
    U8       pad_51[15];
};
struct Unk_HcomHistory
{
    Unk_HcomRecord m_rec[2];    // +0x00, +0x60
    I32            m_cur;       // +0xc0 [V 0x95e310]
};

// @func 0x0095e310
Unk_Vec4 sub_095e310(const Unk_HcomHistory* p)
{
    return p->m_rec[p->m_cur].m_20;
}

// @func 0x0095e330
Unk_Vec4 sub_095e330(const Unk_HcomHistory* p)
{
    return p->m_rec[p->m_cur].m_30;
}

// @func 0x0095e350
// Empty; no callers or table references.  INFERRED: signature unknown.
void sub_095e350()
{
}

// @func 0x0095e360
void sub_095e360(Unk_HcomHistory* p, ptrdiff_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)p->m_rec[0].m_buf.points.data;
    if (q < (char*)hi && q >= (char*)lo && q)
        p->m_rec[0].m_buf.points.data = (Unk_Vec4*)(q + delta);
    q = (char*)p->m_rec[1].m_buf.points.data;
    if (q < (char*)hi && q >= (char*)lo && q)
        p->m_rec[1].m_buf.points.data = (Unk_Vec4*)(q + delta);
}

// @func 0x0095e530
void sub_095e530(Unk_HcomBuffer* p)
{
    p->points.count = 0;
    p->points.capacity = 15;
    p->points.data = new Unk_Vec4[15];
    p->m_10 = 0;
}

// @func 0x0095e570
void sub_095e570(Unk_HcomBuffer* p)
{
    p->points.capacity = 15;
    p->points.data = new Unk_Vec4[15];
    p->points.count = 15;
}

// @func 0x0095e5a0
void sub_095e5a0(Unk_HcomBuffer* p, ptrdiff_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)p->points.data;
    if (q < (char*)hi && q >= (char*)lo && q)
        p->points.data = (Unk_Vec4*)(q + delta);
}

// @func 0x0095e5c0
// Empty; no callers or table references.  INFERRED: signature unknown.
void sub_095e5c0()
{
}

static inline Unk_HcomPose* AllocatePose()
{
    auto* pose = new Unk_HcomPose;
    pose->points.capacity = 15;
    pose->points.data = new Unk_Vec4[15];
    pose->points.count = 15;
    return pose;
}

static inline Unk_Mat44* SampleHcomPose(U32 id, const Unk_9f99e0_Entry* anim, bool flag, float phase)
{
    const auto* skel = sub_09d13b0(id);
    auto* joints = new Unk_Mat44[*(const U16*)((const U8*)skel->m_28 + 12)];
    Unk_Mat44 identity;
    identity.row[0].m = _mm_setr_ps(1, 0, 0, 0);
    identity.row[1].m = _mm_setr_ps(0, 1, 0, 0);
    identity.row[2].m = _mm_setr_ps(0, 0, 1, 0);
    identity.row[3].m = _mm_setr_ps(0, 0, 0, 1);
    sub_09dd7e0(&identity, skel, anim, joints, nullptr, nullptr, nullptr, flag,
                anim->field_28->field_22 * phase);
    return joints;
}

// @func 0x0095d180
Unk_Vec4 sub_095d180(void* attach, Unk_HcomPoints* points)
{
    __m128 sum = _mm_setzero_ps();
    float total = 0;
    for (U32 i = 0; i < 15; ++i) {
        const auto& segment = s_16e2cd0[i];
        U8 index = 0xff;
        if (!sub_0a053b0(attach, &index, segment.m_joint))
            continue;
        Locator loc = GetLocator(attach, index);
        __m128 pos = _mm_add_ps(UnkQ_Rotate(loc.m_rot.m, segment.m_offset.m), loc.m_pos.m);
        if (points)
            points->data[i].m = pos;
        sum = _mm_add_ps(sum, _mm_mul_ps(_mm_set1_ps(segment.m_mass), pos));
        total += segment.m_mass;
    }
    return WeightedMean(sum, total);
}

// @func 0x0095d3d0
Unk_Vec4 sub_095d3d0(U32 id, const Unk_Mat44* joints, Unk_HcomPoints* points)
{
    const auto* skel = sub_09d13b0(id);
    __m128 sum = _mm_setzero_ps();
    float total = 0;
    for (U32 i = 0; i < 15; ++i) {
        const auto& segment = s_16e2fa0[i];
        I16 index = sub_09de540(skel->m_38, skel->m_numJoints, segment.m_joint);
        if (!index) // [V] same zero check as sub_095d6e0
            continue;
        Unk_Mat44 matrix = joints[index];
        for (U32 j = 0; j < 3; ++j)
            matrix.row[j].m = _mm_blend_ps(matrix.row[j].m, _mm_setzero_ps(), 8);
        matrix.row[3].m = _mm_blend_ps(matrix.row[3].m, _mm_set1_ps(1), 8);
        Unk_Vec4 q;
        sub_0cd1060(&q, matrix);
        __m128 pos = _mm_add_ps(UnkQ_Rotate(q.m, segment.m_offset.m), matrix.row[3].m);
        if (points)
            points->data[i].m = pos;
        sum = _mm_add_ps(sum, _mm_mul_ps(_mm_set1_ps(segment.m_mass), pos));
        total += segment.m_mass;
    }
    return WeightedMean(sum, total);
}

// @func 0x0095d830
Unk_Vec4 sub_095d830(U32 id, const Unk_9f99e0_Entry* anim, bool flag, Unk_HcomPoints* points, float phase)
{
    ScopedTempAllocator scope("", 0, "");
    return sub_095d3d0(id, SampleHcomPose(id, anim, flag, phase), points);
}

// @func 0x0095d940
Unk_HcomPose* sub_095d940(U32 id, const Unk_9f99e0_Entry* anim, bool flag, float phase)
{
    auto* pose = AllocatePose();
    ScopedTempAllocator scope("", 0, "");
    pose->center = sub_095d3d0(id, SampleHcomPose(id, anim, flag, phase), &pose->points);
    for (U32 i = 0; i < pose->points.count; ++i) {
        auto& p = pose->points.data[i];
        p.m = _mm_sub_ps(p.m, pose->center.m);
    }
    return pose;
}

// @func 0x0095dab0
Unk_HcomPose* sub_095dab0(void* attach, const Locator* frame)
{
    auto* pose = AllocatePose();
    Unk_Vec4 center = sub_095d180(attach, &pose->points);
    pose->center.m = UnkQ_InvRotate(frame->m_rot.m, _mm_sub_ps(center.m, frame->m_pos.m));
    for (U32 i = 0; i < pose->points.count; ++i) {
        auto& p = pose->points.data[i];
        p.m = UnkQ_InvRotate(frame->m_rot.m, _mm_sub_ps(p.m, center.m));
    }
    return pose;
}

// @func 0x0095dd00
void sub_095dd00(Unk_HcomHistory* self)
{
    for (auto& sample : self->m_rec)
        sub_095e530(&sample.m_buf);
    self->m_cur = 0;
    self->m_rec[1].valid = self->m_rec[0].valid = false;
    for (auto& sample : self->m_rec) {
        auto& points = sample.m_buf.points;
        for (U32 i = 0; i < points.capacity; ++i) {
            RECON_ASSERTF(points.count < points.capacity, "m_size < m_allocSize",
                          ".\\corelib\\containers\\list-array.h", "PushBack", 0xc4,
                          "ListArray: m_size(%u) met or exceeded m_allocSize(%u)", points.count, points.capacity);
            points.data[points.count++].m = _mm_setzero_ps();
        }
    }
}

// @func 0x0095dee0
void sub_095dee0(Unk_HcomHistory* self, void* attach)
{
    I32 index = (self->m_cur + 1) % 2;
    auto& current = self->m_rec[index];
    current.m_20 = sub_095d180(attach, &current.m_buf.points);
    current.m_buf.m_10 = sub_0a74fc0()->m_frame;
    current.valid = true;

    const auto& prev = self->m_rec[self->m_cur];
    __m128 momentum = _mm_setzero_ps();
    __m128 velocity = _mm_setzero_ps();
    if (prev.valid) {
        float dt = (I32)(current.m_buf.m_10 - prev.m_buf.m_10) / 300.0f;
        __m128 inv = UnkV_RecipNR(_mm_set1_ps(dt));
        for (U32 i = 0; i < prev.m_buf.points.count; ++i) {
            __m128 pos = current.m_buf.points.data[i].m;
            __m128 speed = _mm_mul_ps(_mm_sub_ps(pos, prev.m_buf.points.data[i].m), inv);
            __m128 arm = _mm_mul_ps(_mm_sub_ps(pos, current.m_20.m), _mm_set1_ps(s_16e2cd0[i].m_mass));
            __m128 cross = _mm_sub_ps(_mm_mul_ps(arm, _mm_permute_ps(speed, 9)),
                                      _mm_mul_ps(speed, _mm_permute_ps(arm, 9)));
            momentum = _mm_add_ps(momentum, _mm_permute_ps(cross, 9));
        }
        velocity = _mm_mul_ps(_mm_sub_ps(current.m_20.m, prev.m_20.m), inv);
    }
    current.m_30.m = momentum;
    current.velocity.m = velocity;
    self->m_cur = index;
}

// @func 0x0095e3a0
float PoseDist(const Unk_HcomPose* a, const Unk_HcomPose* b)
{
    static const char file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/human-center-of-mass.cpp";
    RECON_ASSERT(a, "a", file, "PoseDist", 0x153);
    RECON_ASSERT(b, "b", file, "PoseDist", 0x154);
    RECON_ASSERT(a->points.count == b->points.count, "a->m_massPos.Size() == b->m_massPos.Size()",
                 file, "PoseDist", 0x155);
    float total = 0;
    for (I32 i = 0; i < (I32)a->points.count; ++i) {
        __m128 d = _mm_sub_ps(b->points.data[i].m, a->points.data[i].m);
        total += _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d))) * s_16e2cd0[i].m_mass;
    }
    return total;
}
