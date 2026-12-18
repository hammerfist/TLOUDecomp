// shared/src/ndlib/anim/ik/joint-limits.cpp (TU 1131, 0xa12050..0xa16169, 24 functions).
// Reconstruction by o55-ndanim-8.  Path from the assert strings ('...anim/ik/joint-limits.cpp').
//
// Joint limits of a character: a DC symbol (Unk_ScriptPointer) names an array of 0x48-byte
// constraint definitions; Init builds one 0x90-byte entry per definition through the three
// SetupJointConstraint* builders [N].  ApplyJointLimit [N] clamps one joint of a chain against an
// entry's limit data (entry +0x10).  A joint->limit map (two int16 arrays, used by the jacobian IK
// in jacobian-ik.cpp) applies the limits of a whole chain.  The twist helpers return twice the
// atan2 of the z/w parts of a quaternion product a * conj(b).
//
// Names with image evidence: ApplyJointLimit, SetupJointConstraintAnim,
// SetupJointConstraintConePoints, SetupJointConstraintEllipticalCone (assert function names).
// Other names are placeholders; roles are INFERRED.
//
// Constraint builders and limit application reconstructed by pending5.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/state-script.h"     // Unk_ScriptPointer, sub_002e8f0, Unk_ScriptPointerGet
#include "unk/ndlib-io.h"         // sub_00fad40
#include "unk/corelib-memory.h"   // sub_0c81070 (operator delete[])
#include "unk/anim-layer.h"       // sub_0a12350 declaration

// @func 0x00a12050 sym=_ZL11sub_0a12050PcmPKcz
// @func 0x00a12110 sym=_ZL11sub_0a12110PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a12050, sub_0a12110)

// ---- file-local layouts (only this TU touches them so far; jacobian-ik.cpp, TU 1129, will
// share Unk_JointLimitMap when it is reconstructed) ----

// Unk_JointLimitData (limit data of one joint, 0x80 bytes) and ApplyJointLimit are declared in
// unk/anim-layer.h (moved there by o55-ndanim-10: the joint chain holds an array of them).

// One limit entry, 0x90 bytes; the constructor (0xa12230) zeroes it.
struct Unk_JointLimitEntry
{
    Unk_JointLimitEntry();

    uint8_t            pad_00[0x10];
    Unk_JointLimitData m_data;   // +0x10 [V 0xa15765]
};

// One 0x48-byte constraint definition of the DC array (data +0x08; count at data +0x00):
// Unk_JointLimitDef / Unk_JointLimitDefs in unk/anim-layer.h (moved there by o55-ndanim-24, the
// joint chain reads the same array).

class Unk_JointLimits
{
public:
    Unk_JointLimits();                                    // 0xa12320
    bool Init(Process* pOwner, StringId32 defsName);      // 0xa12440

    Unk_ProcessHandleRec* m_pOwnerRec;   // +0x00 [V 0xa1246a] owner +0x78 (handle record)
    uint32_t              m_ownerId;     // +0x08 [V 0xa1246d] owner +0x8c (unique id)
    uint32_t              pad_0c;
    Unk_ScriptPointer     m_defs;        // +0x10 [V 0xa12492] DC symbol of the definitions
    Unk_JointLimitEntry*  m_pEntries;    // +0x28 [V 0xa12582]
    int32_t               m_numEntries;  // +0x30 [V 0xa12524]
};

// Joint -> limit-entry map: m_joints[i] is a chain joint, m_limits[i] its entry (< 0 = none).
struct Unk_JointLimitMap
{
    int16_t* m_joints;   // +0x00 [V 0xa15725]
    int16_t* m_limits;   // +0x08 [V 0xa15705]
    int32_t  m_count;    // +0x10 [V 0xa12277]
};

// Defined in this TU (ApplyJointLimit: unk/anim-layer.h).
bool SetupJointConstraintAnim(Unk_JointLimits* pLimits, Unk_JointLimitEntry* pEntry,
                              Unk_JointLimitDef* pDef);
bool SetupJointConstraintConePoints(Unk_JointLimits* pLimits, Unk_JointLimitEntry* pEntry,
                                    Unk_JointLimitDef* pDef);
bool SetupJointConstraintEllipticalCone(Unk_JointLimits* pLimits, Unk_JointLimitEntry* pEntry,
                                        Unk_JointLimitDef* pDef);

// @func 0x00a12230
Unk_JointLimitEntry::Unk_JointLimitEntry()
{
    memset(this, 0, sizeof(*this));
}

// @func 0x00a12250
// Unk_JointLimitMap constructor (inlined form: both arrays NULL, count 0).
void sub_0a12250(Unk_JointLimitMap* pMap)
{
    pMap->m_joints = NULL;
    pMap->m_limits = NULL;
    pMap->m_count = 0;
}

// @func 0x00a12260
void sub_0a12260(Unk_JointLimitMap* pMap, int count)
{
    pMap->m_count = count;
    pMap->m_joints = new int16_t[count];
    pMap->m_limits = new int16_t[count];
}

// @func 0x00a122a0
void sub_0a122a0(Unk_JointLimitMap* pMap)
{
    if (pMap->m_joints)
        sub_0c81070(pMap->m_joints);
    if (pMap->m_limits)
        sub_0c81070(pMap->m_limits);
    pMap->m_joints = NULL;
    pMap->m_limits = NULL;
    pMap->m_count = 0;
}

// @func 0x00a122e0
void sub_0a122e0(Unk_JointLimitMap* pMap, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)pMap->m_joints;
    if (q < (char*)hi && q >= (char*)lo && q)
        pMap->m_joints = (int16_t*)(q + delta);
    q = (char*)pMap->m_limits;
    if (q < (char*)hi && q >= (char*)lo && q)
        pMap->m_limits = (int16_t*)(q + delta);
}

// @func 0x00a12320
Unk_JointLimits::Unk_JointLimits()
{
    m_pOwnerRec = NULL;
    m_ownerId = 0;
    m_defs.m_ptr = NULL;
    m_defs.m_loadCount = -1;
    m_defs.m_id = 0;
    m_defs.m_pInfo = NULL;
    m_pEntries = NULL;
}

// @func 0x00a12350
// Relocates the five pointers of every entry, then the entry array itself.
void sub_0a12350(void* pJointLimits, int64_t delta, uintptr_t lo, uintptr_t hi)
{
    Unk_JointLimits* self = (Unk_JointLimits*)pJointLimits;
    for (int64_t i = 0; i < self->m_numEntries; i++) {
        for (int k = 0; k < 5; k++) {
            char* q = (char*)self->m_pEntries[i].m_data.m_ptrs[k];
            if (q < (char*)hi && q >= (char*)lo && q)
                self->m_pEntries[i].m_data.m_ptrs[k] = q + delta;
        }
    }
    char* q = (char*)self->m_pEntries;
    if (q < (char*)hi && q >= (char*)lo && q)
        self->m_pEntries = (Unk_JointLimitEntry*)(q + delta);
}

// @func 0x00a12440
// Records the owner's handle, looks the definitions up (when a name is given), allocates one
// entry per definition and lets the first matching builder set it up.  Returns false when the
// symbol is missing or empty.  The previous entry array is freed at the end.
bool Unk_JointLimits::Init(Process* pOwner, StringId32 defsName)
{
    m_pOwnerRec = pOwner ? pOwner->m_pHandle : NULL;
    m_ownerId = pOwner ? pOwner->field_8c : 0;
    if (defsName != 0) {
        Unk_ScriptPointer p;
        p.m_ptr = NULL;
        p.m_loadCount = -1;
        p.m_id = defsName;
        p.m_pInfo = NULL;
        sub_002e8f0(&p);
        m_defs = p;
    }
    if (Unk_ScriptPointerGet(&m_defs) == NULL)
        return false;
    if (((Unk_JointLimitDefs*)sub_00fad40(&m_defs))->m_count == 0)
        return false;

    Unk_JointLimitEntry* pOld = m_pEntries;
    int32_t n = ((Unk_JointLimitDefs*)sub_00fad40(&m_defs))->m_count;
    m_numEntries = n;
    m_pEntries = new Unk_JointLimitEntry[n];
    memset(m_pEntries, 0, sizeof(Unk_JointLimitEntry) * n);
    for (int64_t i = 0; i < m_numEntries; i++) {
        Unk_JointLimitEntry* pEntry = &m_pEntries[i];
        Unk_JointLimitDef* pDef =
            (Unk_JointLimitDef*)((uint8_t*)((Unk_JointLimitDefs*)sub_00fad40(&m_defs))->m_pDefs + i * 0x48);
        if (!SetupJointConstraintAnim(this, pEntry, pDef) &&
            !SetupJointConstraintConePoints(this, pEntry, pDef))
            SetupJointConstraintEllipticalCone(this, pEntry, pDef);
    }
    if (pOld)
        sub_0c81070(pOld);
    return true;
}

// ---- twist angle helpers ----

// 2 * atan2(r.z, r.w) of r = a * conj(b), the product written out as in the original
// (accumulated from zero, w term first).
static inline __m128 JointLimits_Conj(__m128 b)
{
    return _mm_xor_ps(b, _mm_setr_ps(-0.0f, -0.0f, -0.0f, 0.0f));
}
static inline float JointLimits_Twist(__m128 a, __m128 bc, __m128 zero)
{
    __m128 nb = _mm_sub_ps(_mm_setzero_ps(), bc);
    __m128 s1 = _mm_shuffle_ps(bc, nb, 0x1b);
    __m128 s2 = _mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(_mm_blend_ps(nb, bc, 9)), 1));
    __m128 s3 = _mm_permute_ps(_mm_blend_ps(nb, bc, 0xa), 0xb1);
    __m128 r = _mm_add_ps(_mm_mul_ps(bc, UnkV_Splat3(a)), zero);
    r = _mm_add_ps(r, _mm_mul_ps(UnkV_Splat0(a), s1));
    r = _mm_add_ps(_mm_mul_ps(UnkV_Splat1(a), s2), r);
    r = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(a), s3), r);
    float t = atan2f(_mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(r), 1))),
                     _mm_cvtss_f32(_mm_permute_ps(r, 0xe7)));
    return t + t;
}
// fmodf into (-2pi, 2pi), then into [-pi, pi].
static inline float JointLimits_Wrap(float a)
{
    a = fmodf(a, 6.28318548f);
    if (-3.14159274f > a)
        a += 6.28318548f;
    else if (a > 3.14159274f)
        a += -6.28318548f;
    return a;
}

// @func 0x00a154e0
// Twist of a and of b relative to `ref`, wrapped; returns their midpoint and half spread.
void sub_0a154e0(const Unk_Vec4& a, const Unk_Vec4& b, const Unk_Vec4& ref, float* pMid,
                 float* pHalfRange)
{
    __m128 rc = JointLimits_Conj(_mm_loadu_ps((const float*)&ref));
    float ta = JointLimits_Twist(_mm_loadu_ps((const float*)&a), rc, _mm_setzero_ps());
    float tb = JointLimits_Twist(_mm_loadu_ps((const float*)&b), rc, _mm_setzero_ps());
    ta = JointLimits_Wrap(ta);
    tb = JointLimits_Wrap(tb);
    float hi = ta > tb ? ta : tb;
    float lo = tb < ta ? tb : ta;
    *pMid = (hi + lo) * 0.5f;
    *pHalfRange = (hi - lo) * 0.5f;
}

// @func 0x00a156b0
// UNRESOLVED: returns 0; no caller or table reference, so the owner and parameters are unknown.
int32_t sub_0a156b0()
{
    return 0;
}

// @func 0x00a156c0
// Number of entries (no caller in the image).
int32_t sub_0a156c0(const Unk_JointLimits* self)
{
    return self->m_numEntries;
}

// @func 0x00a156d0
// Entry `index` (no caller in the image).
Unk_JointLimitEntry* sub_0a156d0(Unk_JointLimits* self, int index)
{
    return &self->m_pEntries[index];
}

// @func 0x00a156e0
// Applies the limit of every mapped joint of the chain.
void sub_0a156e0(Unk_JointLimits* self, Unk_JointChain* pChain, const Unk_JointLimitMap* pMap)
{
    for (int64_t i = 0; i < pMap->m_count; i++) {
        int64_t limit = pMap->m_limits[i];
        if (limit >= 0) {
            int joint = pMap->m_joints[i];
            int unused;   // UNRESOLVED: never read by ApplyJointLimit; the original leaves rdx undefined
            ApplyJointLimit(pChain, &self->m_pEntries[limit].m_data, unused, joint, NULL);
        }
    }
}

// @func 0x00a15750
// Applies entry `index` to `joint` of the chain (no caller in the image).
void sub_0a15750(Unk_JointLimits* self, Unk_JointChain* pChain, int joint, int index)
{
    int unused;   // UNRESOLVED: see sub_0a156e0
    ApplyJointLimit(pChain, &self->m_pEntries[index].m_data, unused, joint, NULL);
}

// @func 0x00a16010
// Twist of a relative to b minus `offset`, wrapped into (-pi, pi] (no caller in the image).
float sub_0a16010(const Unk_Vec4& a, const Unk_Vec4& b, float offset)
{
    __m128 bc = JointLimits_Conj(_mm_loadu_ps((const float*)&b));
    float t = JointLimits_Twist(_mm_loadu_ps((const float*)&a), bc, _mm_setzero_ps()) - offset;
    t = t <= -3.14159274f ? t + 6.28318548f : t;
    t = 3.14159274f < t ? t + -6.28318548f : t;
    return t;
}

// @func 0x00a160e0
// Twist of a relative to b (no caller in the image).
float sub_0a160e0(const Unk_Vec4& a, const Unk_Vec4& b)
{
    __m128 bc = JointLimits_Conj(_mm_loadu_ps((const float*)&b));
    return JointLimits_Twist(_mm_loadu_ps((const float*)&a), bc, _mm_setzero_ps());
}
#include "unk/startup.h"
#include "unk/game-object.h"
#include "unk/gamelib-script.h"
#include "unk/ndphys.h"

void AnimateJoints(const Unk_Mat44*,Unk_AnimSkelInfo*,Unk_9f99e0_Entry*,const int*,int,
                   Unk_Mat44*,float,void*,void*,void*);
#define LIMITS_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/ik/joint-limits.cpp"

namespace {
using Limit=Unk_JointLimitData;
using Entry=Unk_JointLimitEntry;
using Def=Unk_JointLimitDef;
using Vec=Unk_Vec4;

struct ConePoint { const Vec* direction; uint64_t pad; };
struct ConePoints { int count; const ConePoint* points; };
struct LimitParams {
    uint32_t id,pad;
    const Vec* axis;
    float minimum,maximum,radius;
    int count;
    float scaleX,scaleY;
    const ConePoints* list;
    uint32_t animation,joint;
    bool flip;
};
static_assert(offsetof(LimitParams,flip)==0x38,"constraint definition");

constexpr float radians=0.01745329238f;
constexpr float pi=3.14159274f;

static __m128 UnitZ() { return _mm_setr_ps(0,0,1,0); }
static __m128 UnitY() { return _mm_setr_ps(0,1,0,0); }
static float Dot(__m128 a,__m128 b) { return _mm_cvtss_f32(UnkV_Dot3(a,b)); }
static __m128 Cross(__m128 a,__m128 b)
{
    return _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(a,_mm_permute_ps(b,9)),
                                     _mm_mul_ps(_mm_permute_ps(a,9),b)),9);
}
static __m128 Unit(__m128 a,__m128 fallback)
{
    auto d=UnkV_Dot3(a,a);
    return _mm_cvtss_f32(d)>1e-30f?_mm_mul_ps(a,UnkV_RsqrtNR(d)):fallback;
}
static __m128 AxisAngle(__m128 axis,float angle)
{
    float h=angle*0.5f;
    __m128 q=_mm_blend_ps(_mm_mul_ps(axis,_mm_set1_ps(sinf(h))),_mm_set1_ps(cosf(h)),8);
    return _mm_mul_ps(q,UnkV_RsqrtNR(UnkV_Dot4(q,q)));
}
static float& HalfRange(Limit* l) { return *(float*)l->pad_70; }

static void SetBasis(Limit* l,__m128 rotation,__m128 forward)
{
    l->m_20=forward;
    auto z=UnkQ_Rotate(rotation,UnitZ());
    auto axis=Unit(Cross(z,forward),z);
    float cosine=Dot(z,forward);
    float angle=acosf(cosine<0?0:cosine>1?1:cosine);
    l->m_30=UnkQ_Mul(AxisAngle(axis,angle),rotation);
}

static void SetupPlanes(Limit* l,bool uniform)
{
    auto points=(Vec*)l->m_ptrs[0];
    auto radial=(Vec*)l->m_ptrs[1];
    auto normal=(Vec*)l->m_ptrs[2];
    for(int i=0;i<l->m_type;i++) {
        radial[i]=Cross(l->m_20.m,points[i].m);
        normal[i]=Cross(points[i].m,points[(i+1)%l->m_type].m);
        if(uniform) {
            if(l->m_ptrs[3])((float*)l->m_ptrs[3])[i]=l->m_6c;
            if(l->m_ptrs[4])((float*)l->m_ptrs[4])[i]=HalfRange(l);
        }
    }
}

static void AllocateLimit(Limit* l,int count)
{
    if(l->m_ptrs[0]&&l->m_type==count)return;
    l->m_type=count;
    for(int i=0;i<3;i++)l->m_ptrs[i]=new Vec[count];
    for(int i=3;i<5;i++)l->m_ptrs[i]=new float[count];
}

static int ResolveJoint(Process* owner,Entry* entry,Def* def,const char* caller,unsigned line)
{
    int index=sub_07e00e0(owner,def->m_jointName);
    if(index>=0) {
        RECON_ASSERT(entry,"pJointData != NULL",LIMITS_FILE,caller,line);
        *(int*)entry->pad_00=index;
        *(uint32_t*)(entry->pad_00+4)=def->m_jointName;
    }
    return index;
}

static const Unk_JointParams* SetBindPose(Process* owner,int joint,Limit* l)
{
    auto anim=(Unk_AnimData*)sub_07dea90(owner);
    auto pose=sub_09bb0b0((const Unk_RsxSkel*)anim->m_20);
    l->m_00=pose[joint].m_trans;
    l->m_10=pose[joint].m_rot;
    return pose;
}
}


// @func 0x00a14900
void sub_0a14900(Limit* l,const Def* def)
{
    const auto& d=*(const LimitParams*)def;
    auto axis=d.axis?Unit(d.axis->m,UnitZ()):UnitZ();
    SetBasis(l,l->m_10.m,UnkQ_Rotate(l->m_10.m,axis));
    float low=d.minimum*radians,high=d.maximum*radians;
    float mid=(low+high)*0.5f;
    HalfRange(l)=low<=high?high-mid:0;
    if(mid>pi)mid+=2*pi;
    if(mid>pi)mid-=2*pi;
    l->m_6c=mid;
    float rx=d.radius*d.scaleX*radians;
    float ry=d.radius*d.scaleY*radians;
    for(int i=0;i<d.count;i++) {
        float a=(i*2*pi)/d.count;
        float x=rx*cosf(a),y=ry*sinf(a);
        float tilt=sqrtf(x*x+y*y);
        auto swingAxis=UnkQ_Rotate(AxisAngle(UnitZ(),atan2f(y,x)),UnitY());
        auto direction=UnkQ_Rotate(AxisAngle(swingAxis,tilt),UnitZ());
        ((Vec*)l->m_ptrs[0])[i]=UnkQ_Rotate(l->m_30.m,direction);
    }
    SetupPlanes(l,true);
}


// @func 0x00a14700
bool SetupJointConstraintEllipticalCone(Unk_JointLimits* self,Entry* entry,Def* def)
{
    auto owner=Unk_ProcessFromHandle(self->m_pOwnerRec,self->m_ownerId);
    int joint=ResolveJoint(owner,entry,def,"SetupJointConstraintEllipticalCone",0xea);
    if(joint<0||def->m_1c<3)return false;
    auto l=&entry->m_data;
    AllocateLimit(l,def->m_1c);
    SetBindPose(owner,joint,l);
    sub_0a14900(l,def);
    *(int*)(entry->pad_00+8)=3;
    return true;
}


// @func 0x00a14010
bool SetupJointConstraintConePoints(Unk_JointLimits* self,Entry* entry,Def* def)
{
    auto& d=*(const LimitParams*)def;
    if(!d.list||!d.axis)return false;
    auto owner=Unk_ProcessFromHandle(self->m_pOwnerRec,self->m_ownerId);
    int joint=ResolveJoint(owner,entry,def,"SetupJointConstraintConePoints",0x11a);
    if(joint<0||d.list->count<3)return false;
    auto l=&entry->m_data;
    AllocateLimit(l,d.list->count);
    SetBindPose(owner,joint,l);
    SetBasis(l,l->m_10.m,d.axis->m);
    float low=d.minimum*radians,high=d.maximum*radians;
    l->m_6c=JointLimits_Wrap((low+high)*0.5f);
    HalfRange(l)=fabsf(high-low)*0.5f;
    for(int i=0;i<l->m_type;i++)((Vec*)l->m_ptrs[0])[i]=*d.list->points[i].direction;
    SetupPlanes(l,true);
    *(int*)(entry->pad_00+8)=2;
    return true;
}


// @func 0x00a15250
Locator sub_0a15250(Unk_JointLimits*,Unk_AnimSkelInfo* skel,Unk_9f99e0_Entry* anim,
                      int joint,int parent,float frame)
{
    int indices[]={joint,parent};
    Unk_Mat44 identity={{_mm_setr_ps(1,0,0,0),UnitY(),UnitZ(),_mm_setr_ps(0,0,0,1)}};
    Unk_Mat44 pose[2];
    sub_09dc530(anim->field_28,frame);
    AnimateJoints(&identity,skel,anim,indices,parent<0?1:2,pose,frame,nullptr,nullptr,nullptr);
    auto& base=parent<0?identity:pose[1];
    Vec a,b;
    sub_0cd1060(&a,pose[0]);
    sub_0cd1060(&b,base);
    return Locator(UnkQ_InvRotate(b.m,_mm_sub_ps(pose[0].row[3].m,base.row[3].m)),
                   UnkQ_Mul(UnkQ_Conj(b.m),a.m));
}


// @func 0x00a12660
bool SetupJointConstraintAnim(Unk_JointLimits* self,Entry* entry,Def* def)
{
    if(!((uint8_t*)g_1524a70.field_00)[0x31c5])return false;
    auto owner=Unk_ProcessFromHandle(self->m_pOwnerRec,self->m_ownerId);
    int joint=ResolveJoint(owner,entry,def,"SetupJointConstraintAnim",0x16c);
    if(joint<0)return false;
    auto& d=*(const LimitParams*)def;
    int sample=d.joint?sub_07e00e0(owner,d.joint):joint;
    if(sample<0)return false;
    auto data=(Unk_AnimData*)sub_07dea90(owner);
    int parent=sub_09f6e20(&data->m_28,sample);
    if(!d.animation)return false;
    auto anim=sub_09f99e0(sub_07dcc00((NdGameObject*)owner),d.animation);
    if(!anim||anim->field_28->field_22<12)return false;
    auto l=&entry->m_data;
    int n=anim->field_28->field_22/3-1;
    AllocateLimit(l,n);
    auto skel=(Unk_AnimSkelInfo*)((Unk_AnimData*)sub_07dea90(owner))->m_pSkelInfo;
    auto pose=SetBindPose(owner,joint,l);
    auto flip=AxisAngle(_mm_setr_ps(1,0,0,0),pi);
    // Each group of three frames describes a direction and both twist extremes.
    for(int i=0;i<=n;i++) {
        float f=i*3+1;
        auto center=sub_0a15250(self,skel,anim,sample,parent,f);
        auto lo=sub_0a15250(self,skel,anim,sample,parent,f-1);
        auto hi=sub_0a15250(self,skel,anim,sample,parent,f+1);
        auto direction=UnkQ_Rotate(center.m_rot.m,UnitZ());
        if(d.flip)direction=UnkQ_Rotate(flip,direction);
        if(!i) {
            sub_0a154e0(lo.m_rot,hi.m_rot,center.m_rot,&l->m_6c,&HalfRange(l));
            SetBasis(l,pose[sample].m_rot,direction);
        } else {
            ((Vec*)l->m_ptrs[0])[i-1]=direction;
            sub_0a154e0(lo.m_rot,hi.m_rot,center.m_rot,
                         (float*)l->m_ptrs[3]+i-1,(float*)l->m_ptrs[4]+i-1);
        }
    }
    SetupPlanes(l,false);
    *(int*)(entry->pad_00+8)=1;
    return true;
}


// @func 0x00a15780
void ApplyJointLimit(Unk_JointChainBase* chain,Limit* l,int,int joint,void* scratch)
{
    RECON_ASSERT(chain,"pJoints != NULL",LIMITS_FILE,"ApplyJointLimit",0x22f);
    RECON_ASSERT(l,"ikData != NULL",LIMITS_FILE,"ApplyJointLimit",0x230);
    if(!l->m_type)return;
    sub_0a171b0(chain,joint);
    auto local=*GetJointLocLs(chain,joint);
    auto direction=UnkQ_Rotate(local.m_rot.m,UnitZ());
    auto radial=(Vec*)l->m_ptrs[1];
    auto normals=(Vec*)l->m_ptrs[2];
    float mid=l->m_6c,range=HalfRange(l);
    int edge=-1;
    bool inside=true;
    float a=Dot(direction,radial[0].m);
    for(int i=0;i<l->m_type;i++) {
        int j=(i+1)%l->m_type;
        float b=Dot(direction,radial[j].m);
        if(a>=0&&b<0) {
            edge=i;
            float distance=Dot(direction,normals[i].m);
            inside=distance>=0;
            float depth=distance>0?distance:0;
            float total=a-b+depth;
            auto interpolate=[&](void* data,float center) {
                auto p=(float*)data;
                return p?((-b/total)*p[i]+(a/total)*p[j]+(depth/total)*center):center;
            };
            mid=interpolate(l->m_ptrs[3],mid);
            range=interpolate(l->m_ptrs[4],range);
            break;
        }
        a=b;
    }
    float twist=sub_0a16010(local.m_rot,l->m_10,mid);
    if(!inside&&!(l->m_74&0x200)) {
        auto n=normals[edge].m;
        auto diff=_mm_sub_ps(direction,l->m_20.m);
        float t=-Dot(l->m_20.m,n)/Dot(diff,n);
        direction=Unit(_mm_add_ps(l->m_20.m,_mm_mul_ps(diff,_mm_set1_ps(t))),l->m_20.m);
        auto y=UnkQ_Rotate(local.m_rot.m,UnitY());
        auto rotation=sub_0c6e230(Vec(direction),Vec(y),true);
        sub_0a190f0(chain,joint,rotation,true);
        local=*GetJointLocLs(chain,joint);
        twist=sub_0a16010(rotation,l->m_10,mid);
    }
    float clamped=twist>range?range:twist< -range?-range:twist;
    if(!(l->m_74&0x200)&&fabsf(clamped-twist)>1.1920929e-7f)
        sub_0a18900(chain,joint,Vec(AxisAngle(direction,clamped-twist)),true);
    if(scratch) {
        struct Result { bool inside; uint8_t pad[15]; Locator pose; Vec direction; int edge; float twist; };
        auto r=(Result*)scratch;
        r->inside=inside;
        r->pose=local;
        r->direction=direction;
        r->edge=edge;
        r->twist=clamped;
    }
}
