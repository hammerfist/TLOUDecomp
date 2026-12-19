// t1ps4/src/game/ai/knowledge/environment-analyzer.cpp (TU 251, 0x217d80..0x219e11, 32 functions;
// 31 reconstructed here).  Reconstruction by o55-gkn-1.  Path from the assert strings.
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
struct Unk_CastJob;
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
    void   GatherLookGreatlyChangingVectors();            // 0x218650
    void   GatherLookShortVectors();            // 0x218880
    void   sub_0218b30(void* p);     // 0x218b30; p UNRESOLVED (from the knowledge update)

    bool DebugIsLookIndexInLookCorridor(int8_t index) const;
    int8_t nextRay,lastRay;
    U8 valid[32],hit[32],pad_42[2];
    float fraction[32];
    I32 rayId[32];
    float  m_lengths[kResolution];   // +0x144 [V] cached length per direction
    int8_t changing[32],m_numLookGreatlyChangingVectors,shortVectors[32],m_numLookShortVectors;
    U8 pad_206[10];
    struct Corridor {
        int8_t first,last;
        U8 pad_02[14];
        Unk_Vec4 start,end;
    } corridors[4];
    int8_t numCorridors;
    U8 pad_2d1[15];
};

class Unk_EnvAnalyzer
{
public:
    virtual U32 SetupRaycastJob(Unk_CastJob*,U32);            // 0x219120
    virtual void ProcessRaycastJobResults(Unk_CastJob*);            // 0x219420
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
    GatherLookGreatlyChangingVectors();
    GatherLookShortVectors();
    sub_0218b30(p);
}

// @func 0x00217eb0
// Opens and closes a scoped temp allocator, nothing else.  Neither argument is read; the only
// caller, sub_01d8ec0, passes the analyzer and its character [V 0x1d8f62].
void sub_0217eb0(Unk_EnvAnalyzer*, Character*)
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
    if (!a)
        return 0.0f;
    float r = g_151a1c0;
    if (b)
        r *= x;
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

static float Unk_LookDistance(const Unk_EnvAnalyzerGrid* grid,int i)
{
    float value=grid->GetCachedVecLength(i);
    return value>.5f?value-.5f:0;
}


// @func 0x00218650
void Unk_EnvAnalyzerGrid::GatherLookGreatlyChangingVectors()
{
    m_numLookGreatlyChangingVectors=0;
    for(int i=0;i<kResolution;++i) {
        float center=Unk_LookDistance(this,i);
        float next=Unk_LookDistance(this,(i+1)%kResolution);
        float prev=Unk_LookDistance(this,(i+31)%kResolution);
        if(center>0 && next>0 && prev>0 &&
           (fabsf(center-prev)>3 || fabsf(center-next)>3 || (next>center && prev>center)))
            changing[m_numLookGreatlyChangingVectors++]=i;
    }
    RECON_ASSERT(m_numLookGreatlyChangingVectors<=kResolution,"m_numLookGreatlyChangingVectors <= kResolution",
                 ENVIRONMENT_ANALYZER_FILE,"GatherLookGreatlyChangingVectors",0xf2);
}


// @func 0x00218880
void Unk_EnvAnalyzerGrid::GatherLookShortVectors()
{
    m_numLookShortVectors=0;
    for(int j=0;j<m_numLookGreatlyChangingVectors;++j) {
        int i=changing[j];
        float center=Unk_LookDistance(this,i);
        float next=Unk_LookDistance(this,(i+1)%kResolution);
        float prev=Unk_LookDistance(this,(i+31)%kResolution);
        if(center>0 && next>0 && prev>0 && center<5 && (next-center>3 || prev-center>3))
            shortVectors[m_numLookShortVectors++]=i;
    }
    RECON_ASSERT(m_numLookShortVectors<=kResolution,"m_numLookShortVectors <= kResolution",
                 ENVIRONMENT_ANALYZER_FILE,"GatherLookShortVectors",0x112);
}

static Unk_Vec4 Unk_EnvOrigin(void* p)
{
    return ((Unk_Vec4(*)(void*))(*(void***)p)[0x7f0/8])(p);
}


// @func 0x00218b30
void Unk_EnvAnalyzerGrid::sub_0218b30(void* p)
{
    numCorridors=0;
    auto origin=Unk_EnvOrigin(p);
    if(m_numLookShortVectors<2) return;
    for(int i=0;i<m_numLookShortVectors && numCorridors<4;++i) {
        int a=shortVectors[i], b=shortVectors[(i+1)%m_numLookShortVectors];
        int span=b+(b<a?32:0)-a;
        if(span<2 || span*11.25f>=70) continue;
        float start=Unk_LookDistance(this,a),end=Unk_LookDistance(this,b);
        bool open=true;
        for(int k=(a+1)%32;k<b;++k) {
            float depth=Unk_LookDistance(this,k);
            if(depth-end<3 || depth-start<3) {open=false;break;}
        }
        if(!open) continue;
        auto& corridor=corridors[numCorridors++];
        corridor.first=a;
        corridor.last=b;
        corridor.start.m=origin.m+GetVecWsNormFromIndex(a).m*_mm_set1_ps(start);
        corridor.end.m=origin.m+GetVecWsNormFromIndex(b).m*_mm_set1_ps(end);
    }
}


// @func 0x00219070
bool Unk_EnvAnalyzerGrid::DebugIsLookIndexInLookCorridor(int8_t index) const
{
    RECON_ASSERT(index>=0 && index<kResolution,"index >= 0 && index < kResolution",
                 ENVIRONMENT_ANALYZER_FILE,"DebugIsLookIndexInLookCorridor",0x157);
    for(int i=0;i<numCorridors;++i) {
        int first=corridors[i].first,last=corridors[i].last;
        if(first<=index && index<=last+(last<first?32:0)) return true;
    }
    return false;
}

#include "unk/ndphys.h"

// @func 0x00219120
U32 Unk_EnvAnalyzer::SetupRaycastJob(Unk_CastJob* job,U32 base)
{
    RECON_ASSERT(job,"pRaycastJob != NULL",ENVIRONMENT_ANALYZER_FILE,"SetupRaycastJob",0x179);
    RECON_ASSERT((U8)m_grid.nextRay<32,"m_openSpace.m_nextRayIndex >= 0 && m_openSpace.m_nextRayIndex < kResolution",
                 ENVIRONMENT_ANALYZER_FILE,"SetupRaycastJob",0x17b);
    auto owner=Unk_ProcessFromHandleNoMark(m_hOwner.m_pRec,m_hOwner.m_id);
    if(!owner || !m_enabled) return base;
    auto origin=Unk_EnvOrigin(owner);
    for(int i=0;i<16;++i) {
        int index=m_grid.nextRay+i;
        RECON_ASSERT((U32)index<32,"openSpaceIndex >= 0 && openSpaceIndex < kResolution",
                     ENVIRONMENT_ANALYZER_FILE,"SetupRaycastJob",0x186);
        Unk_Vec4 end=origin.m+m_grid.GetVecWsNormFromIndex(index).m*_mm_set1_ps(g_151a1c0);
        m_grid.rayId[index]=base+i;
        m_grid.valid[index]=m_grid.hit[index]=1;
        m_grid.fraction[index]=-1;
        sub_0935fd0(job,base+i,&origin,&end);
        U64 ignore[2]={};
        sub_0936310(job,base+i,0x10201a,0x100,ignore);
    }
    m_grid.lastRay=m_grid.nextRay;
    m_grid.nextRay=(m_grid.nextRay+16)%32;
    return base+16;
}


// @func 0x00219420
void Unk_EnvAnalyzer::ProcessRaycastJobResults(Unk_CastJob* job)
{
    RECON_ASSERT(job,"pRaycastJob != NULL",ENVIRONMENT_ANALYZER_FILE,"ProcessRaycastJobResults",0x1a2);
    auto owner=Unk_ProcessFromHandleNoMark(m_hOwner.m_pRec,m_hOwner.m_id);
    if(!owner || !m_enabled) return;
    Unk_EnvOrigin(owner);
    for(int i=0;i<16;++i) {
        int index=m_grid.lastRay+i;
        RECON_ASSERT((U32)index<32,"lastIndex >= 0 && lastIndex < kResolution",
                     ENVIRONMENT_ANALYZER_FILE,"ProcessRaycastJobResults",0x1ad);
        if(m_grid.valid[index]) {
            int id=m_grid.rayId[index];
            m_grid.hit[index]=sub_0936800(job,id,0);
            m_grid.fraction[index]=sub_0936870(job,id,0).m[0];
            m_grid.m_lengths[index]=!m_grid.valid[index]?0:m_grid.hit[index]?
                m_grid.fraction[index]*g_151a1c0:g_151a1c0;
        } else {
            m_grid.hit[index]=1;
            m_grid.fraction[index]=-1;
            m_grid.rayId[index]=-1;
            m_grid.m_lengths[index]=0;
        }
    }
}


// @func 0x002196f0
Unk_Vec4 sub_02196f0(const Unk_Vec4& origin,const U16* data)
{
    auto angle=[&](int i) {
        auto v=((const Unk_Vec4*)data)[i].m-origin.m;
        return Unk_EnvAnalyzerGrid::GetAngleRadWs(UnkV_NormalizeOr(v,UnkV_Dot3(v,v),_mm_setzero_ps()));
    };
    float a=angle(1),b=angle(2);
    if(b<a) b+=kTwoPi;
    float mid=.5f*(a+b);
    return Unk_EnvAnalyzerGrid::sub_0217f90(mid>kTwoPi?kTwoPi:mid<0?0:mid);
}


// @func 0x00219ab0
Unk_Vec4 sub_0219ab0(const Unk_Vec4& origin,const U16* data)
{
    return sub_02196f0(origin,data);
}

#include "unk/nav.h"
struct Unk_NavCharacter;
Unk_NavControl* sub_08693c0(const Unk_NavCharacter*);
void* sub_0898540(void*);
void sub_0898520(void*,const void*);
extern U8 g_1512bd8[];


// @func 0x00219b00
U32 sub_0219b00(void*,const Unk_NavCharacter* npc,U32* handles,U32 max)
{
    auto pos=*(const Unk_Vec4*)((const U8*)npc+0x110);
    auto nav=sub_08693c0(npc);
    U32 count=0;
    auto gather=[&](const Unk_Vec4& origin) {
        Unk_ActionPack* packs[256];
        U32 n=nav->sub_089f550(origin,0xac710200,packs,max<256?max:256,8);
        for(U32 i=0;i<n && count<max;++i) {
            if(!packs[i]) continue;
            U32 j=0;
            while(j<count && sub_0898540(handles+j)!=packs[i]) ++j;
            if(j==count) sub_0898520(handles+count++,packs[i]);
        }
    };
    gather(pos);
    auto state=*(U8**)((U8*)npc+0x600);
    auto current=*(U8**)(state+0x10);
    if(current && *(void**)(current+0x10)==g_1512bd8) {
        auto path=(Unk_PathWaypoints*)(state+0x440);
        U32 n=*(U32*)path;
        RECON_ASSERT(n<=64,"m_count >= 0 && m_count <= kMaxCount","../../shared/src\\gamelib/gameplay/nav/path-waypoints.h","GetWaypointCount",0x26);
        if(n>=2 && n<=64) gather(path->sub_0897b70(8));
    }
    return count;
}
