// t1ps4/src/game/player/player-lean-helper.cpp (TU 515, 0x4f16c0..0x4f4391, 16 functions; 6
// reconstructed).  Reconstruction by o55-gply-4.  Path from the assert __FILE__ strings.
//
// Collision probe setup for the player's lean / wall-top / gap / put-down checks.  A probe is
// the 0x90-byte record of the batch cast helpers (Unk_CastProbe90, unk/ndphys.h): start
// ('m_pos' in the asserts), direction ('m_vec') and radius.  Tuning floats come from the
// player-game settings block g_15f5110 (+0x284, +0x29c).
//
// Not reconstructed (left for a later batch): AdjustLeanApPosForPlankLength 0x4f16c0 and the
// functions working on the probe-helper object (probe array +0x08, cast job +0x10, count +0xe0,
// filter flags +0xe4/+0xe5): SetupGapDetectionProbes 0x4f1ec0, CheckGapDetectionResult
// 0x4f21f0, SetupPutdownDetectionProbes 0x4f2670, FindAdjacentPutdownProbes 0x4f2a30, 0x4f3020,
// 0x4f37b0, 0x4f3fb0, 0x4f41a0; and 0x4f20d0 (no caller; quaternion rotation of two constant
// offsets of a locator).
//
// Names with evidence (recorded earlier from the __FUNCTION__ strings of their asserts):
// SetupTwoLeanProbes, SetupWallTopProbes.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"   // Locator
#include "unk/game-object.h"   // NdGameObject, sub_07dcc00
#include "unk/anim-layer.h"    // sub_09dcbd0
#include "unk/ndphys.h"        // Unk_CastProbe90
#include "unk/game-player.h"   // g_15f5110

#define PLAYER_LEAN_HELPER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-lean-helper.cpp"

// Lanes x, y, z are finite (w ignored); same test as ik-ground-model.cpp's IsFinite3.
static inline bool IsFinite3(__m128 v)
{
    const __m128 inf = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    __m128 e = _mm_and_ps(_mm_permute_ps(v, 0xa4), inf);
    return _mm_movemask_ps(_mm_cmpeq_ps(e, inf)) == 0;
}

// @func 0x004f19d0
// Two horizontal probes from the ground position raised by h0 / h1 along upWs, both along
// probeDirWs scaled by g_15f5110 +0x29c, radius 0.1.  Caller 0x564120.
void SetupTwoLeanProbes(Unk_CastProbe90* probe0, Unk_CastProbe90* probe1, const Unk_Vec4& groundPosWs,
                        const Unk_Vec4& probeDirWs, const Unk_Vec4& upWs, float h0, float h1)
{
    RECON_ASSERT(IsFinite3(groundPosWs.m), "IsFinite(groundPosWs)", PLAYER_LEAN_HELPER_FILE,
                 "SetupTwoLeanProbes", 0x34);
    RECON_ASSERT(IsFinite3(probeDirWs.m), "IsFinite(probeDirWs)", PLAYER_LEAN_HELPER_FILE,
                 "SetupTwoLeanProbes", 0x35);
    RECON_ASSERT(IsFinite3(upWs.m), "IsFinite(upWs)", PLAYER_LEAN_HELPER_FILE, "SetupTwoLeanProbes", 0x36);

    float dist = *(const float*)(g_15f5110 + 0x29c);
    probe0->m_start.m = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(h0), upWs.m), groundPosWs.m);
    probe0->m_dir.m = _mm_mul_ps(_mm_set1_ps(dist), probeDirWs.m);
    probe0->m_radius = 0.1f;
    probe1->m_start.m = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(h1), upWs.m), groundPosWs.m);
    probe1->m_dir.m = _mm_mul_ps(_mm_set1_ps(dist), probeDirWs.m);
    probe1->m_radius = 0.1f;

    RECON_ASSERT(IsFinite3(probe0->m_start.m), "IsFinite(probe0.m_pos)", PLAYER_LEAN_HELPER_FILE,
                 "SetupTwoLeanProbes", 0x40);
    RECON_ASSERT(IsFinite3(probe0->m_dir.m), "IsFinite(probe0.m_vec)", PLAYER_LEAN_HELPER_FILE,
                 "SetupTwoLeanProbes", 0x41);
    RECON_ASSERT(IsFinite3(probe1->m_start.m), "IsFinite(probe1.m_pos)", PLAYER_LEAN_HELPER_FILE,
                 "SetupTwoLeanProbes", 0x42);
    RECON_ASSERT(IsFinite3(probe1->m_dir.m), "IsFinite(probe1.m_vec)", PLAYER_LEAN_HELPER_FILE,
                 "SetupTwoLeanProbes", 0x43);
}

// @func 0x004f1cc0
// One probe from 5 units above the ground position down 3.5 units along upWs, radius 0.1.
// Caller 0x564120.
void SetupWallTopProbes(Unk_CastProbe90* kickProbe, const Unk_Vec4& groundPosWs, const Unk_Vec4& upWs)
{
    RECON_ASSERT(IsFinite3(groundPosWs.m), "IsFinite(groundPosWs)", PLAYER_LEAN_HELPER_FILE,
                 "SetupWallTopProbes", 0x49);
    RECON_ASSERT(IsFinite3(upWs.m), "IsFinite(upWs)", PLAYER_LEAN_HELPER_FILE, "SetupWallTopProbes", 0x4a);

    kickProbe->m_start.m = _mm_add_ps(_mm_mul_ps(upWs.m, _mm_set1_ps(5.0f)), groundPosWs.m);
    kickProbe->m_dir.m = _mm_mul_ps(upWs.m, _mm_set1_ps(-3.5f));
    kickProbe->m_radius = 0.1f;

    RECON_ASSERT(IsFinite3(kickProbe->m_start.m), "IsFinite(kickProbe.m_pos)", PLAYER_LEAN_HELPER_FILE,
                 "SetupWallTopProbes", 0x50);
    RECON_ASSERT(IsFinite3(kickProbe->m_dir.m), "IsFinite(kickProbe.m_vec)", PLAYER_LEAN_HELPER_FILE,
                 "SetupWallTopProbes", 0x51);
}

// @func 0x004f1e60
// Height of a probe's contact above pRef (y of contact - ref, splatted) when the probe hit
// (+0x30 >= 0) a surface whose normal (+0x50) has y > 0.8; zero otherwise.  Caller 0x564120.
Unk_Vec4 sub_04f1e60(const Unk_CastProbe90* pProbe, const Unk_Vec4& ref)
{
    Unk_Vec4 r(_mm_setzero_ps());
    if (pProbe->field_30 >= 0.0f) {
        __m128 up = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
        if (_mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(pProbe->field_50.m, up))) > 0.8f)
            r.m = UnkV_Splat1(_mm_sub_ps(pProbe->field_40.m, ref.m));
    }
    return r;
}

// @func 0x004f3f70
// Locator of animation animId (channel 0xeb87513f, phase 0) placed relative to pApRef, from
// the object's anim control.  Caller MoveToWallPlacement 0x442ac0.
bool sub_04f3f70(NdGameObject* pObj, const Locator* pApRef, U32 animId, Locator* pOut)
{
    return sub_09dcbd0(sub_07dcc00(pObj), animId, pApRef, pOut, false, 0.0f);
}

// @func 0x004f4190
// Empty in this build; callers 0x2cc190 / 0x2cc8a0 pass a probe helper and the name
// "TapFacing" (debug hook [I]).
void sub_04f4190(void* pHelper, const char* name)
{
}

// @func 0x004f4390
// Empty; no caller or table reference (UNRESOLVED how it is reached).
void sub_04f4390()
{
}
