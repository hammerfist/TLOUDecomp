// shared/src/ndlib/anim/footik.cpp (TU 1105, 0x9ef800..0x9f0bdb, 12 functions).
// Reconstruction by o55-ndanim-8.  Path from the assert strings; the inline Init overrides carry
// the header path '.\ndlib/anim/footik.h'.
//
// Leg IK chain: Unk_LegIkChain (LegIkChain [N]) is a joint chain (joint-chain.cpp, type 4) from
// a leg's root (or the shared root joint) to its end joint, with the chain indices of the six
// leg joint names cached (table g_1524e90).  SolveLegIk added by pending5.
//
// Names with image evidence: LegIkChain and Init (assert message and function), SolveLegIk
// (curated).  Everything else is a placeholder; roles are INFERRED.
//
// The request type Unk_LegIkRequest is declared in unk/anim-layer.h (moved there from
// unk/leg-ik.h by o55-ndanim-10).
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/anim-layer.h"       // Unk_JointChain, Unk_LegIkChain
#include "unk/gamelib-script.h"   // sub_07dea90

// @func 0x009ef800 sym=_ZL11sub_09ef800PcmPKcz
// @func 0x009ef8c0 sym=_ZL11sub_09ef8c0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09ef800, sub_09ef8c0)

// Joint name ids of each leg (.data 0x1524e90, read by Init and SolveLegIk): [0] shared by both
// legs (chain root side), [1] leg root, [2]..[5] further leg joints, [5] the end joint [I roles].
// Writable data in the image, hence not `static const`.
uint32_t g_1524e90[2][6] = {
    { 0x19d64d2a, 0x6051b77f, 0x9ac23022, 0xf273a70c, 0xd4d0e3f2, 0xce1363b3 },
    { 0x19d64d2a, 0x0d9c305d, 0xaf33bec5, 0xc00a46f7, 0xe1216d15, 0xfbe2ed54 },
};

void sub_09efbd0(const void* pJoints, int joint, Unk_Vec4* pDir, Unk_Vec4* pDir2);   // below

// @func 0x009ef9e0
Unk_LegIkChain::Unk_LegIkChain()
{
    m_type = 4;
}

// @func 0x009efa10 sym=_ZN14Unk_LegIkChain4InitEP7Processab
// Builds the chain from the leg root (or the shared root joint) to the end joint, then caches
// the chain index of each of the six leg joints.
bool Unk_LegIkChain::Init(Process* pObj, int8_t legIndex, bool fromRoot)
{
    m_legIndex = legIndex;
    const uint32_t* pNames = g_1524e90[legIndex];
    if (!Unk_JointChain::Init(pObj, fromRoot ? pNames[0] : pNames[1], pNames[5]))
        return false;
    m_joints[0] = sub_0a17200(this, g_1524e90[m_legIndex][0]);
    m_joints[1] = sub_0a17200(this, g_1524e90[m_legIndex][1]);
    m_joints[2] = sub_0a17200(this, g_1524e90[m_legIndex][2]);
    m_joints[3] = sub_0a17200(this, g_1524e90[m_legIndex][3]);
    m_joints[4] = sub_0a17200(this, g_1524e90[m_legIndex][4]);
    m_joints[5] = sub_0a17200(this, g_1524e90[m_legIndex][5]);
    return true;
}

// @func 0x009efb00
// Slot 14: refreshes the chain, then stores the two directions of the skeleton joint of chain
// joint m_joints[1] into the chain's joint data block (m_jointData +0x30, +0x40).
void Unk_LegIkChain::vf_70()
{
    sub_0a17d80(this);
    void* pAnim = sub_07dea90(sub_0a17130(this));
    const void* pJoints = *(void* const*)((uint8_t*)pAnim + 0x18);
    int joint = sub_0a171b0(this, m_joints[1]);
    sub_09efbd0(pJoints, joint, &m_jointData->m_30, &m_jointData->m_40);
}

// @func 0x009efbd0
// From the 3x4 transform `joint` of the array at pJoints +0x28 (base + the u32 offset at +0x30,
// 0x30 bytes per joint, three rows): *pDir = M (0, 0, -1) and *pDir2 = M *pDir, with M the
// upper 3x3 taken column by column.  No caller in the image; inlined in sub_09efb00.
void sub_09efbd0(const void* pJoints, int joint, Unk_Vec4* pDir, Unk_Vec4* pDir2)
{
    const uint8_t* pBlock = *(const uint8_t* const*)((const uint8_t*)pJoints + 0x28);
    const float* m = (const float*)(pBlock + *(const uint32_t*)(pBlock + 0x30) + joint * 0x30);
    __m128 r0 = _mm_loadu_ps(m);
    __m128 r1 = _mm_loadu_ps(m + 4);
    __m128 r2 = _mm_loadu_ps(m + 8);
    __m128 t0 = _mm_unpacklo_ps(r0, r1);
    __m128 t1 = _mm_unpackhi_ps(r0, r1);
    __m128 a = _mm_insert_ps(r2, r2, 0x6a);
    __m128 b = _mm_insert_ps(t1, r2, 0x8e);
    __m128 c0 = _mm_castpd_ps(_mm_unpacklo_pd(_mm_castps_pd(t0), _mm_castps_pd(a)));
    __m128 c1 = _mm_castpd_ps(_mm_unpackhi_pd(_mm_castps_pd(t0), _mm_castps_pd(a)));
    __m128 c2 = _mm_castpd_ps(_mm_unpacklo_pd(_mm_castps_pd(t1), _mm_castps_pd(b)));
    __m128 zero = _mm_setzero_ps();
    __m128 v = _mm_sub_ps(_mm_add_ps(_mm_mul_ps(c0, zero), _mm_mul_ps(c1, zero)), c2);
    _mm_storeu_ps((float*)pDir, v);
    __m128 w = _mm_add_ps(_mm_mul_ps(c2, UnkV_Splat2(v)),
                          _mm_add_ps(_mm_mul_ps(c0, UnkV_Splat0(v)), _mm_mul_ps(c1, UnkV_Splat1(v))));
    _mm_storeu_ps((float*)pDir2, w);
}

// @func 0x009efc60
// Unk_LegIkRequest constructor: zero the 0x60 bytes, m_50 = (0, pi, -pi, pi).
void sub_09efc60(Unk_LegIkRequest* pReq)
{
    __builtin_memset(pReq, 0, sizeof(*pReq));   // -ffreestanding: the builtin gives the inline clear
    pReq->m_50.m = _mm_setr_ps(0.0f, 3.14159274f, -3.14159274f, 3.14159274f);
}

// The functions below are emitted here from the inline definitions in unk/anim-layer.h
// (original footik.h): destructors and the two asserting Init overrides of LegIkChain.
// @func 0x009f0b20 sym=_ZN14Unk_LegIkChainD2Ev
// @func 0x009f0b30 sym=_ZN14Unk_LegIkChainD0Ev

#include <math.h>
#include "unk/startup.h"
static inline __m128 LegIk_ShortestArc(__m128 from, __m128 to)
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
            float cw = cw2 <= 0.0f ? 0.0f : sqrtf(cw2);
            float sw2 = 0.5f - h;
            float sw = sw2 <= 0.0f ? 0.0f : sqrtf(sw2);
            __m128 v = _mm_mul_ps(_mm_permute_ps(c, 9), _mm_set1_ps(sw / len));
            // (v.xyz, 1) then w replaced by cw, as the original shuffles do.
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
static __m128 LegAxis(__m128 a,__m128 b)
{
    return _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(a,_mm_permute_ps(b,9)),
                                     _mm_mul_ps(_mm_permute_ps(a,9),b)),9);
}

static __m128 LegUnit(__m128 v)
{
    return _mm_mul_ps(v,UnkV_RsqrtNR(UnkV_Dot3(v,v)));
}

static __m128 LegRotate(__m128 axis,float halfAngle,__m128 v)
{
    __m128 q=_mm_mul_ps(axis,_mm_set1_ps(sinf(halfAngle)));
    q=_mm_blend_ps(q,_mm_set1_ps(cosf(halfAngle)),8);
    q=_mm_mul_ps(q,UnkV_RsqrtNR(UnkV_Dot4(q,q)));
    return LegUnit(UnkQ_Rotate(q,v));
}

static float LegLength(__m128 v)
{
    return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(v,v)));
}

#define FOOTIK_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/footik.cpp"

// @func 0x009efc80
void SolveLegIk(Unk_LegIkRequest* ik)
{
    if(g_1524a48[4])return;
    auto chain=ik->m_pChain;
    int hip,knee,ankle;
    Unk_Vec4 reference;
    if(chain->m_type==4) {
        auto leg=(Unk_LegIkChain*)chain;
        hip=leg->m_joints[1];
        knee=leg->m_joints[2];
        ankle=leg->m_joints[3];
        reference=leg->m_jointData->m_30;
    } else {
        unsigned leg=*(unsigned*)ik->pad_08;
        RECON_ASSERT(leg<2,"ik->m_legIndex == kLeftLeg || ik->m_legIndex == kRightLeg",
                     FOOTIK_FILE,"SolveLegIk",0x76);
        hip=sub_0a17200(chain,g_1524e90[leg][1]);
        knee=sub_0a17200(chain,g_1524e90[leg][2]);
        ankle=sub_0a17200(chain,g_1524e90[leg][3]);
        RECON_ASSERT(hip>=0&&knee>=0&&ankle>=0,"hipOffset >= 0 && kneeOffset >= 0 && ankleOffset >= 0",
                     FOOTIK_FILE,"SolveLegIk",0x7a);
        auto anim=sub_07dea90(sub_0a17130(chain));
        Unk_Vec4 unused;
        sub_09efbd0(*(void**)((char*)anim+0x18),sub_0a171b0(chain,hip),&reference,&unused);
    }
    auto root=sub_0a17480(chain,hip)->m;
    auto mid=sub_0a17480(chain,knee)->m;
    auto end=sub_0a17480(chain,ankle)->m;
    auto upper=_mm_sub_ps(mid,root);
    if(ik->pad_20[0x10])ik->m_target=end;
    auto target=_mm_sub_ps(ik->m_target.m,root);

    // Solve the largest angle by the cosine rule, then one acute angle by the sine rule.
    const float pi=3.14159274f;
    float side[3]={LegLength(target),LegLength(_mm_sub_ps(end,mid)),LegLength(upper)};
    if(side[0]>side[1]+side[2])side[0]=side[1]+side[2];
    int i=side[0]>side[1]&&side[0]>side[2]?0:side[1]>side[0]&&side[1]>side[2]?1:2;
    int j=i==0?1:0;
    int k=3-i-j;
    float a=side[i],b=side[j],c=side[k];
    float cosine=(b*b+c*c-a*a)/(2*b*c);
    float angle[3];
    angle[i]=acosf(cosine<=1?(cosine>=-1?cosine:-1):1);
    angle[j]=asinf(sinf(angle[i])*b/a);
    angle[k]=pi-angle[i]-angle[j];
    auto limits=(const float*)&ik->m_50;
    float bend=angle[0]<limits[0]?limits[0]:angle[0]>limits[1]?limits[1]:angle[0];

    __m128 axis;
    if(ik->pad_20[0x11]) {
        auto pole=_mm_loadu_ps((float*)(ik->pad_20+0x20));
        axis=LegAxis(target,LegUnit(_mm_sub_ps(pole,root)));
    } else {
        auto pole=UnkQ_Rotate(sub_0a17480(chain,hip)[1].m,reference.m);
        float dot=_mm_cvtss_f32(UnkV_Dot3(pole,LegUnit(target)));
        if(fabsf(dot)>0.95f)pole=_mm_sub_ps(_mm_setzero_ps(),LegUnit(upper));
        axis=LegAxis(pole,target);
    }
    axis=LegUnit(axis);
    auto thigh=LegRotate(axis,angle[1]*0.5f,target);
    Unk_Vec4 rotation(LegIk_ShortestArc(LegUnit(upper),thigh));
    sub_0a186c0(chain,hip,rotation,true);
    auto shin=LegRotate(axis,(pi-bend)*-0.5f,thigh);
    end=sub_0a17480(chain,ankle)->m;
    mid=sub_0a17480(chain,knee)->m;
    rotation=LegIk_ShortestArc(LegUnit(_mm_sub_ps(end,mid)),shin);
    sub_0a186c0(chain,knee,rotation,true);
    memcpy(ik->pad_20,sub_0a17480(chain,ankle),16);
}

Unk_LegIkChain::~Unk_LegIkChain() = default;

// @func 0x009f0aa0 sym=_ZN14Unk_LegIkChain4InitEP7Process
bool Unk_LegIkChain::Init(Process* pObj)
{
    RECON_ASSERTF(false, "false", ".\\ndlib/anim/footik.h", "Init", 0x2a,
                  "this variant of Init() it not intended to be used for LegIkChain");
    return Unk_JointChain::Init(pObj);
}

// @func 0x009f0b50 sym=_ZN14Unk_LegIkChain4InitEP7Processjj
bool Unk_LegIkChain::Init(Process* pObj, uint32_t startJoint, uint32_t endJoint)
{
    RECON_ASSERTF(false, "false", ".\\ndlib/anim/footik.h", "Init", 0x2b,
                  "this variant of Init() it not intended to be used for LegIkChain");
    return Unk_JointChain::Init(pObj, startJoint, endJoint);
}
