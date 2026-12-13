// TU 578. [N] FindMeleeImprovWeaponHints via the asserts at 0x5b41ef and 0x5b42ef.
// [V] The query passes its first 0x3030 bytes to TU 597. Reconstruction by player10.
#include "unk/player-pack-search.h"
#include "unk/game-player.h"
#include "unk/game-object.h"
#include "unk/anim-layer.h"
#include "unk/msg.h"
#include "unk/level.h"
#include "unk/spline.h"
#include "unk/script.h"
#include "unk/assert.h"

#define SEARCH_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/melee/melee-improv-weapon-search.cpp"
using namespace player_pack;

void* operator new(size_t);
inline void* operator new(size_t, void* p) { return p; }
I32 sub_07d87d0(const Unk_Vec4*, U32, StringId32, NdGameObject**, I32);
void* sub_07e05f0(Process*);

// @func 0x005b3ba0
Segment sub_05b3ba0(const Unk_CatmullRom* spline, U32 index)
{
    Segment result;
    result.a = sub_07855e0(spline, index);
    result.b = sub_07855e0(spline, (index + 1) % sub_0785870(spline));
    auto delta = result.b.m - result.a.m;
    auto half = _mm_set1_ps(.5f);
    auto center = result.a.m + delta*half;
    auto radius = UnkV_SafeSqrt(UnkV_Dot3(delta,delta))*half;
    result.center.m = _mm_blend_ps(center, radius, 8);
    auto& handle = *(const RigidBodyHandle*)((const U8*)spline + 0xb8);
    sub_0a6dec0(&result.handle, handle.ToBody());
    return result;
}

// @func 0x005b4760
void sub_05b4760() {} // [V] Single ret.

// @func 0x005b4770
void sub_05b4770(Results* out)
{
    new (out) Results;
    out->field00 = out->count = 0;
}

namespace {
struct SearchData {
    Inputs input;
    Results* destination;
    U8 pad3038[8];
    alignas(16) U8 results[sizeof(Results)];
};
static_assert(sizeof(SearchData) == 0x3a50, "search allocation");

void collectPacks(Edge& edge, const Unk_CatmullRom* spline)
{
    U32 empty = 0;
    const U32* key = &empty;
    if (auto data = spline->m_pData) {
        auto tag = sub_07a3700(0x7cbcb823, data->m_numTags, data->m_tags);
        if (tag) key = sub_07a3830(tag, &empty);
    }
    auto record = (const U8*)LookupPointerOrDefault(*key, nullptr);
    edge.count = 0;
    while (record) {
        auto& entry = edge.entries[edge.count++];
        entry.record = record;
        entry.offset.m = _mm_blend_ps(_mm_loadu_ps((const float*)record), _mm_setzero_ps(), 8);
        RECON_ASSERT(edge.count < 4, "splineInfo.m_numActionPacks < SplineInfo::kMaxActionPacksPerSpline",
                     SEARCH_FILE, "FindMeleeImprovWeaponHints", 94);
        record = *(const U8* const*)(record+0x38);
    }
}
}

// @func 0x005b3ce0
U32 FindMeleeImprovWeaponHints(Unk_Vec4 sphere, Unk_PackResult594* out, U32 max)
{
    ScopedTempAllocator allocator("", 0, "");
    auto search = new SearchData;
    auto& input = search->input;
    auto results = (Results*)search->results;
    sub_05b4770(results);
    search->destination = results;
    NdGameObject* objects[64];
    auto expanded = sphere;
    expanded.m[3] += 1.5f;
    U32 count = sub_07d87d0(&expanded, 0x129e4c10, 0, objects, 64);
    RECON_ASSERT(count < 64, "numNearbyObjs < kMaxNearby", SEARCH_FILE, "FindMeleeImprovWeaponHints", 49);
    input.center = sphere;
    input.numPoints = 0;
    for (U32 i = 0; i < count; ++i) {
        auto obj = objects[i];
        auto points = sub_07e05f0((Process*)obj);
        auto n = *((U32*)points+1);
        for (U32 j = 0; j < n; ++j) {
            input.points[input.numPoints] = GetLocator(sub_07e05f0((Process*)obj), Unk_AttachIndex(j));
            input.ids[input.numPoints++] = *(U32*)((U8*)obj + 0x4a8);
            RECON_ASSERT(input.numPoints < 64, "searchData.m_input.m_numPickups < searchData.m_input.kMaxPickups",
                         SEARCH_FILE, "FindMeleeImprovWeaponHints", 62);
        }
    }
    Unk_CatmullRom* paths[32];
    U32 n = sub_07827b0(&g_1643670, sphere, paths, 32, 0xf4ff4b0e, 0, sphere.m[3]);
    input.count = 0;
    for (U32 i = 0; i < n; ++i) {
        auto spline = paths[i];
        for (U32 j = 0; j+1 < sub_0785870(spline); ++j) {
            auto& edge = input.edges[input.count];
            static_cast<Segment&>(edge) = sub_05b3ba0(spline, j);
            collectPacks(edge, spline);
            ++input.count;
            RECON_ASSERT(input.count < 48, "searchData.m_input.m_numSplines < searchData.m_input.kMaxSplines",
                         SEARCH_FILE, "FindMeleeImprovWeaponHints", 97);
        }
    }
    if (!g_15f8988[0x34]) sub_05fc390(&input, results);
    for (U32 i = 0; i < results->count; ++i) {
        auto& candidate = results->targets[i];
        candidate.frame = BoundFrame(candidate.location, Unk_Binding(candidate.handle));
    }
    auto found = results->count < max ? results->count : max;
    __builtin_memcpy(out, results->targets, found * sizeof(*out));
    return found;
}
