// TU 574, 0x5a7d50..0x5a89a3, 12 functions. Reconstruction by player1.
// No source path string. Between player-vault-jumps.cpp and melee-probes.cpp.
// [V] 0x58e360 constructs this interface at +0x20. The address point
// 0x14c43c0 shares the dispatchers 0x58a760 and 0x58a7d0 with TU 568.
// [I] Six probes per edge check the available drop and clearance.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "unk/game-object.h"
#include "unk/game-player.h"
#include "unk/player-climb-jumps.h"
#include "unk/player-jump.h"
#include "unk/ndphys.h"

namespace {
struct DropProbes {
    const uintptr_t* vtable;
    float depth;
    bool water;
    uint8_t pad_d[3];
    uint8_t list[0xf0];  // header, cast job, count and stamp [V TU 568]
    float minDepth;
    float distance;
    Unk_ProcessHandleRec* owner;
    uint32_t ownerId;
};
static_assert(offsetof(DropProbes, list) == 0x10, "probe list");
static_assert(offsetof(DropProbes, owner) == 0x108, "player handle");

inline __m128 mul(__m128 v, float scale) { return _mm_mul_ps(v, _mm_set1_ps(scale)); }
inline __m128 axisZ(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 sq = _mm_mul_ps(q, q);
    __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 b = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 c = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, c), b);
    return _mm_add_ps(_mm_add_ps(v, v), _mm_setr_ps(0, 0, 1, 0));
}

inline void cast(Unk_CastJob* job, int* index, const Unk_Vec4& a, const Unk_Vec4& b,
                 const void* filter, float radius)
{
    sub_0937240(job, *index, &a, &b);
    sub_09375a0(job, *index, filter);
    sub_09372b0(job, *index, radius);
    ++*index;
}

inline float depth(Unk_CastJob* job, int i, float scale)
{
    float length = 10.0f;
    if (sub_0937810(job, i, 0)) {
        if (sub_0937ba0(job, i, 0) & 0x200000)
            return 10000.0f;
        length *= _mm_cvtss_f32(sub_0937970(job, i, 0).m);
    }
    return length * scale + 0.15f;
}
}

// @func 0x005a7d50
void sub_05a7d50(void* p)
{
    DropProbes* self = (DropProbes*)p;
    self->vtable = vt_14c43b0 + 2;
    memset(self->list, 0, 0x10);
    sub_0936f00((Unk_CastJob*)(self->list + 0x10));
    *(uint32_t*)(self->list + 0xe0) = 0;
    self->minDepth = 1.5f;
    self->distance = 0.6f;
    self->owner = NULL;
    self->ownerId = 0;
}

// @func 0x005a7dc0
void sub_05a7dc0(void* p, float f) { ((DropProbes*)p)->minDepth = f; }

// @func 0x005a7dd0
void sub_05a7dd0(void* p, float f) { ((DropProbes*)p)->distance = f; }

// @func 0x005a7de0
void sub_05a7de0(void* p, Unk_JumpProbeEntry* entry, const Locator& loc,
                 Unk_CastJob* job, int* index, float scale)
{
    Unk_FeatureEdgeRef& edge = entry->m_edge;
    __m128 dir = axisZ(loc.m_rot.m);
    __m128 up = _mm_setr_ps(0, 1, 0, 0);
    __m128 pos = loc.m_pos.m;
    __m128 wall = edge.GetWallNormal(up).m;
    float reach = (0.5f * ((DropProbes*)p)->distance) * scale;
    __m128 target = _mm_add_ps(pos, mul(_mm_add_ps(dir, wall), reach));
    target = _mm_add_ps(mul(up, scale * 0.5f), target);
    Unk_Vec4 center = target;
    Unk_Vec4 below = _mm_sub_ps(_mm_add_ps(target, mul(dir, scale * 0.25f)), mul(up, scale));
    __m128 n = _mm_cvtss_f32(UnkV_Dot3(dir, edge.GetTopNormal().m)) >= 0.0f
        ? edge.GetTopNormal().m : up;
    __m128 along = _mm_sub_ps(dir, _mm_mul_ps(n, UnkV_Dot3(dir, n)));
    Unk_Vec4 behind = _mm_sub_ps(target, mul(along, scale));

    Unk_ProbeFilter28 clearance = {};
    clearance.m_layers = 0x1000da;
    cast(job, index, center, below, &clearance, scale * 0.4f);
    cast(job, index, behind, center, &clearance, scale * 0.4f);

    // Probe the same span twice, including layer 4 only on the second cast.
    Unk_FeatureFilter filter;
    sub_06ecf90(&filter, NULL);
    __m128 offset = mul(mul(dir, 0.3f), scale);
    for (int i = 0; i < 2; ++i) {
        if (i) filter.m_mask |= 4;
        Unk_FeatureFilter query = filter;
        Unk_Vec4 origin = loc.m_pos;
        edge.GetWallNormal(up);
        __m128 point = _mm_add_ps(origin.m, offset);
        Unk_Vec4 top = edge.GetTopNormal(), from;
        sub_0924c90(origin, top, _mm_sub_ps(point, up), _mm_add_ps(point, up), NULL, &from);
        if (_mm_cvtss_f32(UnkV_Splat1(from.m)) < _mm_cvtss_f32(UnkV_Splat1(point)))
            from = point;
        from = _mm_add_ps(from.m, _mm_setr_ps(0, 0.1f, 0, 0));
        __m128 end = _mm_add_ps(from.m, mul(_mm_setr_ps(0, -10, 0, 0), scale));
        Unk_Vec4 to = _mm_add_ps(end, mul(mul(dir, 2.68f), scale));
        sub_0937240(job, *index, &from, &to);
        sub_09372b0(job, *index, scale * 0.15f);
        sub_09375a0(job, *index, &query);
        ++*index;
    }
    pos = loc.m_pos.m;
    __m128 base = _mm_add_ps(pos, mul(edge.GetWallNormal(up).m, 0.4f));
    cast(job, index, base, _mm_add_ps(base, _mm_setr_ps(0, 0.5f, 0, 0.5f)), &filter, scale * 0.2f);

    Unk_ProbeFilter28 crossing = {};
    crossing.m_layers = 0x100018;
    __m128 delta = mul(edge.GetTopNormal().m, 0.8f);
    pos = loc.m_pos.m;
    cast(job, index, _mm_add_ps(pos, delta), _mm_sub_ps(pos, delta), &crossing, scale * 0.2f);
}

// @func 0x005a8570
int sub_05a8570(void*, int) { return 6; }

// @func 0x005a8580
bool sub_05a8580(void* p, Unk_JumpProbeEntry* entry, Unk_CastJob* job, int i, float scale)
{
    DropProbes* self = (DropProbes*)p;
    if (entry->m_edge.GetFlags() & 8) {
        if (sub_0937810(job, i + 5, 0)) {
            Unk_ProbeHitObject hit = sub_0937b40(job, i + 5, 0);
            NdGameObject* obj = (NdGameObject*)Unk_ProcessFromHandle(
                (Unk_ProcessHandleRec*)hit.m_rec, hit.m_pid);
            if (obj && uint8_t(obj->vf_3e8()) && obj->vf_3f0())
                return false;
        }
        self->water = false;
        self->depth = 1000.0f;
        return true;
    }
    if (sub_0937810(job, i + 4, 0))
        return false;
    float first = depth(job, i + 2, scale);
    float second = depth(job, i + 3, scale);
    bool water = false;
    if (sub_0937810(job, i + 3, 0)) {
        uint64_t bits = sub_0937ba0(job, i + 3, 0);
        if (first - second > 1.5f && (bits & 0x4000)) {
            Character* owner = (Character*)Unk_ProcessFromHandle(self->owner, self->ownerId);
            water = sub_059e4d0(owner, second);
            if (!water)
                first = 1000.0f;
        }
    }
    if (!(first > scale * self->minDepth))
        return false;
    if (*(float*)(g_15f5110 + 0x144) > first &&
        (sub_0937810(job, i, 0) || sub_0937810(job, i + 1, 0)))
        return false;
    self->depth = first;
    self->water = water;
    return true;
}

// @func 0x005a8910
bool sub_05a8910(void* p, float value, float scale)
{
    return value > scale * ((DropProbes*)p)->minDepth;
}

// @func 0x005a8920
void sub_05a8920(void* p, uint32_t count) { sub_058aa30(((DropProbes*)p)->list, p, count); }

// @func 0x005a8940
void sub_05a8940(void* p, float f) { sub_058aaf0(((DropProbes*)p)->list, p, f); }

// @func 0x005a8950
bool sub_05a8950(void* p, Character* player, void* best, void* previous, bool* hasPrevious, float scale)
{
    DropProbes* self = (DropProbes*)p;
    // Q14: handle fields chosen into locals and stored once, as the original does.
    Unk_ProcessHandleRec* owner = NULL;
    uint32_t ownerId = 0;
    if (player) {
        owner = player->m_pHandle;
        ownerId = player->field_8c;
    }
    self->owner = owner;
    self->ownerId = ownerId;
    return sub_058b910(self->list, p, best, previous, hasPrevious, scale);
}

// @func 0x005a8990
void sub_05a8990(void* p, const void* entry) { sub_058e260(((DropProbes*)p)->list, entry); }

// @func 0x005a89a0
bool sub_05a89a0(void*, Unk_CastJob*, int, float) { return false; }
