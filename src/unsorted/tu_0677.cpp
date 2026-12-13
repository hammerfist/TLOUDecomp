// TU 677, 0x6aa750..0x6ab3f1 (2 functions), reconstructed by gp10.
// No source path. Both callers use the multi-projectile spawn and target list.
// INFERRED: the script table is an array of radius/weight pairs indexed by spot.
#include "unk/game-weapon.h"
#include "unk/game-player.h"
#include "unk/game-ai.h"
#include "unk/anim-layer.h"
#include "unk/gamelib-script.h"
#include "unk/script.h"
#include "unk/camera.h"
#include "unk/assert.h"
#include <math.h>

static inline __m128 length3(__m128 v)
{
    return UnkV_SafeSqrt(UnkV_Dot3(v, v));
}

static inline float spotAngle(__m128 v, __m128 forward, float radius, __m128 distance)
{
    __m128 direction = UnkV_NormalizeOr(v, UnkV_Dot3(v, v), forward);
    float arc = asinf(radius * _mm_cvtss_f32(UnkV_RecipNR(distance)));
    float dot = _mm_cvtss_f32(UnkV_Dot3(direction, forward));
    float clamped = dot <= 1.f ? (dot > -1.f ? dot : -1.f) : 1.f;
    float diff = acosf(clamped) - arc;
    return diff > 0.f ? diff : 0.f;
}

// @func 0x006aa750
float sub_06aa750(const Unk_Vec4& a, const Unk_Vec4& b, const Unk_Vec4& axis, float radius)
{
    return spotAngle(a.m - b.m, axis.m, radius, length3(b.m - a.m));
}

static inline float clamp01(float x)
{
    return x > 0.f ? (x < 1.f ? x : 1.f) : 0.f;
}

// @func 0x006aa8c0
void sub_06aa8c0(const Unk_MultiBulletSpawn* spawn, Unk_PelletTargets* out)
{
    if (!spawn->m_pPellets->m_pCurve)
        return;
    auto upgrades = (const Unk_WeaponUpgrades*)&spawn->m_tag;
    float range = sub_06c5190(spawn->m_weaponId, upgrades);
    float scale = sub_0866d50(spawn->m_pPellets->m_pCurve) / range;
    if (spawn->m_flags & 0x80)
        scale /= spawn->m_pPellets->m_c4;

    Unk_Targetable* targets[255];
    U32 index = spawn->m_c0;
    __m128 origin = _mm_loadu_ps((const float*)spawn->pad_a0);
    __m128 rotation = spawn->m_b0.m;
    auto table = g_1512a18 + index * 0x43a0ULL;
    U32 count = ((Unk_TargetManager*)table)->sub_04b7a70(targets, 255, true, true);
    ((Unk_CameraLocation*)((U8*)GetPtr(index) + 0x120))->GetFov();
    struct Unk_06aa8c0 {
        U32 count;
        struct { float radius, weight; } items[1];
    };
    auto weights = (const Unk_06aa8c0*)LookupPointerOrDefault(0xd42b5a29, nullptr);
    if (!weights)
        return;
    float total = 0;
    for (U32 i = 0; i < weights->count; ++i)
        total += weights->items[i].weight;

    auto angles = (const float*)spawn->m_pPellets->pad_54;
    float inner = .5f * angles[0], outer = .5f * angles[1];
    float spread = sub_06c52a0(spawn->m_weaponId, upgrades);
    inner = (inner * .01745329252f) * spread;
    outer = (outer * .01745329252f) * spread;
    __m128 forward = UnkQ_Rotate(rotation, _mm_setr_ps(0, 0, 1, 0));

    for (U32 i = 0; i < count; ++i) {
        auto target = targets[i];
        auto npc = sub_0095ba0(target->sub_07b0b00());
        bool eligible = (spawn->m_flags & 1) && (!npc || npc->vf_8a0());
        auto record = sub_04b4140(table, target, false);
        if (!record || !record[0x8b])
            continue;

        bool special = false;
        float sum = 0, inside = 0, outside = 0, best = 3.402823466e38f;
        __m128 closest = _mm_setzero_ps(), weighted = _mm_setzero_ps();
        for (U32 j = 0; j < record[0x8b]; ++j) {
            U8 id = record[0x7c + j];
            const auto& spot = target->m_spots[id <= 14 ? id : 0];
            __m128 pos = spot.m_pos.m;
            __m128 distance = length3(origin - pos);
            float angle = spotAngle(pos - origin, forward, weights->items[id].radius, distance);
            if (best > angle) {
                best = angle;
                closest = pos;
            }
            if (!(outer >= angle))
                continue;
            float w = weights->items[id].weight;
            if (inner > angle) {
                inside += w;
                if (angle == 0.f) {
                    auto attach = spot.m_attachIdx;
                    auto sys = (Unk_AttachSystem*)sub_07e05f0(target->sub_07b0b00());
                    if (GetPointSpec(sys, attach)->m_id == 0x9c4fb3b0 && eligible &&
                        *(const float*)((const U8*)spawn->m_pPellets + 0x174) > _mm_cvtss_f32(distance))
                        special = true;
                }
            } else {
                outside += w;
            }
            weighted += pos * _mm_set1_ps(w);
            sum += w;
        }
        if (!(sum > 0.f))
            continue;

        __m128 mean = weighted * UnkV_RecipNR(_mm_set1_ps(sum));
        __m128 distance = length3(origin - mean);
        float damage = sub_0866810(spawn->m_pPellets->m_pCurve, _mm_cvtss_f32(distance) * scale);
        float factor = 1.f;
        if (!special && !(inside > outside)) {
            float angle = spotAngle(mean - origin, forward, -1.f, distance);
            factor = clamp01(1.f - clamp01((angle - inner) / (outer - inner)));
        }
        auto settings = spawn->m_pPellets;
        damage = (sum / total) * (damage * factor);
        if (special)
            damage *= *(const float*)((const U8*)settings + 0x168);
        damage = damage < settings->m_50 ? damage : settings->m_50;
        U32 amount = (U32)(I64)(damage + .5f);
        auto owner = target->sub_07b0b00();
        auto rec = owner ? owner->m_pHandle : nullptr;
        U32 pid = owner ? owner->field_8c : 0;
        RECON_ASSERTF(out->m_count < out->m_capacity, "m_size < m_allocSize",
            "../../shared/src\\corelib/containers/list-array.h", "PushBack", 196,
            "ListArray: m_size(%u) met or exceeded m_allocSize(%u)", out->m_count, out->m_capacity);
        auto& dst = out->m_pItems[out->m_count];
        dst.m_hProcess.m_pRec = rec;
        dst.m_hProcess.m_id = pid;
        dst.m_pos.m = closest;
        dst.m_damage = amount;
        dst.m_24 = special;
        // The original also copies eleven bytes of uninitialized trailing padding.
        ++out->m_count;
    }
}
