// t1ps4/src/game/ai/knowledge/environment-analyzer.cpp (TU 251, 0x217d80..0x219e11, 32 functions;
// 22 reconstructed here).  Reconstruction by o55-gkn-1.  Path from the assert strings.
//
// The environment analyzer of an NPC's knowledge (0x310 bytes, built inline by the knowledge
// constructor sub_0219f20 and stored at knowledge +0x128; vtable 0x14961a8, 3 slots).  It owns
// a grid (Unk_EnvAnalyzerGrid, +0x10, 0x2e0 bytes) that caches, for kResolution = 32 directions
// around the NPC on the XZ plane, a free length (+0x144).  Queries take a world direction: its
// XZ angle (GetAngleRadWs) selects two neighbouring cached lengths, interpolated linearly.
//
// Names with image evidence (assert function names / text): GetVecWsNormFromIndex,
// GetCachedVecLength, GetAngleRadWs, kResolution; theta, finalAngleRad.  Class names are
// placeholders (file name only).
//
// Not reconstructed (claims released): 0x218650 (550 bytes), 0x218880 (682), 0x218b30 (1339): the
// grid update steps; 0x219120 (756) and 0x219420 (499): vtable slots 0 and 1; 0x2196f0 (951) and
// its sret wrapper 0x219ab0 (return type unknown); 0x219b00 (765).  DebugIsLookIndexInLookCorridor
// (0x219070) was not claimed by this agent.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <math.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/simd-vec.h"
#include "unk/msg.h"          // ScopedTempAllocator
#include "unk/ailib.h"        // Unk_AiProcessHandle

#define ENVIRONMENT_ANALYZER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/knowledge/environment-analyzer.cpp"

extern float g_151a1c0;   // .data, 15.0 [V 0x217fed]; owner UNRESOLVED (likely this TU)

static const float kTwoPi = 6.28318548f;   // [V 0x10b4fa8, 0x10b5050]

static inline bool Unk_EaIsFinite(float f)
{
    union { float f; U32 u; } v;
    v.f = f;
    return (v.u & 0x7f800000) != 0x7f800000;
}

// The cached lengths (0x2e0 bytes, cleared as a whole). [V offsets]
struct Unk_EnvAnalyzerGrid
{
    enum { kResolution = 32 };   // [N] assert text; cmp 0x20

    void   Clear();
    void   Update(void* p);
    static Unk_Vec4 GetVecWsNormFromIndex(I32 index);
    static Unk_Vec4 sub_0217f90(float angleRad);
    float  GetCachedVecLength(I32 index) const;
    static float GetAngleRadWs(const Unk_Vec4& dirWs);
    float  sub_02181a0(float angleRad) const;
    bool   sub_0218330(const Unk_Vec4& dirWs, float dist) const;
    float  sub_0218350(const Unk_Vec4& dirWs) const;
    void   sub_0218650();            // 0x218650, not reconstructed
    void   sub_0218880();            // 0x218880, not reconstructed
    void   sub_0218b30(void* p);     // 0x218b30, not reconstructed; p UNRESOLVED (from the knowledge update)

    U8     pad_000[0x144];
    float  m_lengths[kResolution];   // +0x144 [V] cached length per direction
    U8     pad_1c4[0x2e0 - 0x1c4];
};

class Unk_EnvAnalyzer
{
public:
    virtual void vf_00();            // 0x219120, not reconstructed
    virtual void vf_08();            // 0x219420, not reconstructed
    virtual U32  vf_10();            // 0x219620

    void  Init(Process* pOwner);
    void  sub_0217dd0();
    void  sub_0217de0();
    void  sub_0217e10();
    void  sub_0217e30();
    void  Update(void* p);
    bool  sub_02196b0(const Unk_Vec4& dirWs, float dist) const;
    float sub_02196e0(const Unk_Vec4& dirWs) const;

    // +0x00 vptr
    U8                  pad_08[8];
    Unk_EnvAnalyzerGrid m_grid;      // +0x010 [V]
    U8                  m_enabled;   // +0x2f0 [V] set by sub_0217de0, cleared with the grid (whole byte tested)
    U8                  pad_2f1[7];
    Unk_AiProcessHandle m_hOwner;    // +0x2f8 [V] the NPC
};

// @func 0x00217d80
// Caller sub_0219f20 (knowledge constructor).  The grid clear and the flag store are one memset.
void Unk_EnvAnalyzer::Init(Process* pOwner)
{
    m_hOwner = Unk_AiProcessHandle(pOwner);
    m_grid.Clear();
    m_enabled = 0;
}

// @func 0x00217dc0
void Unk_EnvAnalyzerGrid::Clear()
{
    memset(this, 0, sizeof(*this));
}

// @func 0x00217dd0
// No callers.
void Unk_EnvAnalyzer::sub_0217dd0()
{
    m_grid.Clear();
}

// @func 0x00217de0
// Clear and enable (callers sub_00c2a70, sub_0260700).
void Unk_EnvAnalyzer::sub_0217de0()
{
    m_grid.Clear();
    m_enabled = 1;
}

// @func 0x00217e10
// Clear and disable (callers sub_00c2b70, sub_0260a80).
void Unk_EnvAnalyzer::sub_0217e10()
{
    m_grid.Clear();
    m_enabled = 0;
}

// @func 0x00217e30
// Empty (caller sub_021a520).  UNRESOLVED: parameters.
void Unk_EnvAnalyzer::sub_0217e30()
{
}

// @func 0x00217e40
// Caller sub_021b830 (knowledge update).
void Unk_EnvAnalyzer::Update(void* p)
{
    if (m_enabled != 0)
        m_grid.Update(p);
}

// @func 0x00217e80
void Unk_EnvAnalyzerGrid::Update(void* p)
{
    sub_0218650();
    sub_0218880();
    sub_0218b30(p);
}

// @func 0x00217eb0
// Opens and closes a scoped temp allocator, nothing else (caller sub_01d8ec0).
// UNRESOLVED: parameters (none are read).
void sub_0217eb0()
{
    ScopedTempAllocator alloc("", 0, "");
}

// @func 0x00217ee0
// Unit XZ direction of direction index `index`: (cos a, 0, sin a, 0), a = index * 2pi / 32.
Unk_Vec4 Unk_EnvAnalyzerGrid::GetVecWsNormFromIndex(I32 index)
{
    RECON_ASSERT(index >= 0 && index < kResolution, "index >= 0 && index < kResolution",
                 ENVIRONMENT_ANALYZER_FILE, "GetVecWsNormFromIndex", 0x78);
    float angle = (float)index * kTwoPi * 0.03125f;
    float c = cosf(angle);
    float s = sinf(angle);
    return Unk_Vec4(_mm_setr_ps(c, 0.0f, s, 0.0f));
}

// @func 0x00217f90
// Unit XZ direction of an angle: (cos a, 0, sin a, 0).  No callers.
Unk_Vec4 Unk_EnvAnalyzerGrid::sub_0217f90(float angleRad)
{
    float c = cosf(angleRad);
    float s = sinf(angleRad);
    return Unk_Vec4(_mm_setr_ps(c, 0.0f, s, 0.0f));
}

// @func 0x00217fe0
// 0 unless a; g_151a1c0 (15) unless b; else g_151a1c0 * x.  No callers.
float sub_0217fe0(bool a, bool b, float x)
{
    float r = 0.0f;
    if (a) {
        r = g_151a1c0;
        if (b)
            r *= x;
    }
    return r;
}

// @func 0x00218010
// Cached length of a direction less 0.5, or 0 when it is not above 0.5.
float Unk_EnvAnalyzerGrid::GetCachedVecLength(I32 index) const
{
    RECON_ASSERT(index >= 0 && index < kResolution, "index >= 0 && index < kResolution",
                 ENVIRONMENT_ANALYZER_FILE, "GetCachedVecLength", 0x91);
    float len = m_lengths[index];
    return (0.5f < len) ? len + -0.5f : 0.0f;
}

// @func 0x00218080
// Angle of a unit XZ direction around +Y, in [0, 2pi): acos(x), mirrored when z < 0.
float Unk_EnvAnalyzerGrid::GetAngleRadWs(const Unk_Vec4& dirWs)
{
    __m128 cosTheta = UnkV_Dot3(dirWs.m, _mm_set_ss(1.0f));
    cosTheta = _mm_max_ps(_mm_min_ps(cosTheta, _mm_set1_ps(1.0f)), _mm_set1_ps(-1.0f));
    float theta = acosf(_mm_cvtss_f32(cosTheta));
    RECON_ASSERT(Unk_EaIsFinite(theta), "IsFinite(theta)", ENVIRONMENT_ANALYZER_FILE, "GetAngleRadWs", 0x9f);
    float z = ((const float*)&dirWs)[2];
    float finalAngleRad = theta;
    if (!(z >= 0.0f))
        finalAngleRad = (z <= 0.0f) ? kTwoPi - theta : 0.0f;
    RECON_ASSERT(Unk_EaIsFinite(finalAngleRad), "IsFinite(finalAngleRad)", ENVIRONMENT_ANALYZER_FILE,
                 "GetAngleRadWs", 0xa8);
    return finalAngleRad;
}

// @func 0x002181a0
// Cached length at an angle: linear between the two neighbouring directions (wrapping at 32).
float Unk_EnvAnalyzerGrid::sub_02181a0(float angleRad) const
{
    const float step = 0.196349546f;   // 2pi / 32 [V 0x10b4fac]
    __m128 a = _mm_max_ps(_mm_min_ps(_mm_set1_ps(angleRad), _mm_set1_ps(kTwoPi)), _mm_setzero_ps());
    float angle = _mm_cvtss_f32(a);
    __m128 fi = _mm_cvtepi32_ps(_mm_set1_epi32((I32)floorf(angle / step)));
    fi = _mm_max_ps(_mm_min_ps(fi, _mm_set1_ps(31.0f)), _mm_setzero_ps());
    I32 i0 = (I32)_mm_cvtss_f32(fi);
    I32 i1 = (i0 + 1) % kResolution;
    float t = (angle - (float)i0 * step) / step;
    t = t > 0.0f ? t : 0.0f;
    float l0 = GetCachedVecLength(i0);
    t = t < 1.0f ? t : 1.0f;
    float l1 = GetCachedVecLength(i1);
    return (1.0f - t) * l0 + t * l1;
}

// @func 0x00218330
bool Unk_EnvAnalyzerGrid::sub_0218330(const Unk_Vec4& dirWs, float dist) const
{
    return sub_0218350(dirWs) >= dist;
}

// @func 0x00218350
// Cached length in a world direction (Y dropped, normalised; zero vector -> angle of (0,0,0)).
float Unk_EnvAnalyzerGrid::sub_0218350(const Unk_Vec4& dirWs) const
{
    __m128 v = _mm_blend_ps(_mm_setzero_ps(), dirWs.m, 0xd);
    Unk_Vec4 dir(UnkV_NormalizeOr(v, UnkV_Dot3(v, v), _mm_setzero_ps()));
    return sub_02181a0(GetAngleRadWs(dir));
}

// @func 0x00219620
// Slot 2: 0x10 while the owner lives and the analyzer is enabled, else 0.  UNRESOLVED: role.
U32 Unk_EnvAnalyzer::vf_10()
{
    if (Unk_ProcessFromHandleNoMark(m_hOwner.m_pRec, m_hOwner.m_id) == NULL)
        return 0;
    return m_enabled != 0 ? 0x10 : 0;
}

// @func 0x002196b0
// The free length towards dirWs reaches dist (6 callers in the NPC look / move code).
bool Unk_EnvAnalyzer::sub_02196b0(const Unk_Vec4& dirWs, float dist) const
{
    return m_grid.sub_0218350(dirWs) >= dist;
}

// @func 0x002196e0
float Unk_EnvAnalyzer::sub_02196e0(const Unk_Vec4& dirWs) const
{
    return m_grid.sub_0218350(dirWs);
}

// @func 0x00219ad0
// value is one of the first count bytes of pList.  No callers.
bool sub_0219ad0(U8 value, const U8* pList, int8_t count)
{
    for (I64 i = 0; i < count; i++) {
        if (pList[i] == value)
            return true;
    }
    return false;
}

// @func 0x00219e00
// Empty, no callers.  UNRESOLVED: owner and parameters.
void sub_0219e00()
{
}

// @func 0x00219e10
// Empty, no callers.  UNRESOLVED: owner and parameters.
void sub_0219e10()
{
}
