// shared/src/ndlib/anim/armik.cpp (TU 1124, 0xa08880..0xa0aaab, 24 functions).
// Reconstruction by o55-ndanim-8.  Path from the assert strings ('...ndlib/anim/armik.cpp');
// the inline Init overrides carry the header path '.\ndlib/anim/armik.h'.
//
// Two-bone arm IK.  Unk_ArmIkChain (ArmIkChain [N]) is a joint chain (joint-chain.cpp) from a
// shoulder up to the wrist or a prop joint of one arm, with the chain indices of the five arm
// joint names cached.  SolveArmIk [N] rotates the shoulder and the elbow so that the elbow
// reaches the request's goal position (law of cosines), blended by the request weight.
// Unk_ArmIk holds the left and the right chain.
//
// Names with image evidence: SolveArmIk (assert function), ArmIkChain and Init (assert message
// and function), m_armIndex, kLeftArm, kRightArm, shoulderOffset, elbowOffset, wristOffset,
// qq, oldQQ (assert text).  Everything else is a placeholder; roles are INFERRED.
//
// Rig setup and solve added by pending5.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/startup.h"      // g_1524a48
#include "unk/anim-layer.h"   // Unk_JointChain, Unk_ArmIkChain, Unk_ArmIk, Unk_ArmIkRequest

#define ARMIK_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/armik.cpp"

// @func 0x00a08880 sym=_ZL11sub_0a08880PcmPKcz
// @func 0x00a08940 sym=_ZL11sub_0a08940PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a08880, sub_0a08940)

// Joint name ids of each arm (0x115b740): [0] shared by both arms (chain root side), [1] shoulder,
// [2] elbow, [3] wrist, [4] end joint (prop/hand) [I roles; [1]..[3] from the SolveArmIk asserts].
static const uint32_t kArmJointNames[2][5] = {
    { 0x19d64d2a, 0x756e4e81, 0x56f87b24, 0x57f325c7, 0xa7479ec2 },   // kLeftArm
    { 0x19d64d2a, 0x43cd3726, 0x64819adf, 0x658ac43c, 0x05fc3888 },   // kRightArm
};

// @func 0x00a08a60
Unk_ArmIkChain::Unk_ArmIkChain()
{
    m_42 = false;
    m_type = 3;
}

// @func 0x00a08a90 sym=_ZN14Unk_ArmIkChain4InitEP7Processabb
// Builds the chain from the shoulder (or the shared root joint) to the wrist (or the end
// joint), then caches the chain index of each of the five arm joints.
bool Unk_ArmIkChain::Init(Process* pObj, int8_t armIndex, bool fromRoot, bool toProp)
{
    m_armIndex = armIndex;
    const uint32_t* pNames = kArmJointNames[armIndex];
    if (!Unk_JointChain::Init(pObj, fromRoot ? pNames[0] : pNames[1], toProp ? pNames[4] : pNames[3]))
        return false;
    m_joints[0] = sub_0a17200(this, kArmJointNames[m_armIndex][0]);
    m_joints[1] = sub_0a17200(this, kArmJointNames[m_armIndex][1]);
    m_joints[2] = sub_0a17200(this, kArmJointNames[m_armIndex][2]);
    m_joints[3] = sub_0a17200(this, kArmJointNames[m_armIndex][3]);
    m_joints[4] = sub_0a17200(this, kArmJointNames[m_armIndex][4]);
    return true;
}

// @func 0x00a08b70
void Unk_ArmIkChain::sub_0a08b70(float a, float b)
{
    m_42 = true;
    m_44 = a;
    m_48 = b;
}

// @func 0x00a08b80
Unk_ArmIkRequest::Unk_ArmIkRequest()
{
    memset(this, 0, sizeof(*this));
    m_armIndex = -1;
}

// ---- inline vector helpers of SolveArmIk (each one recurs, operation for operation) ----

// Joint and request vectors are read with unaligned loads (vmovups) in the original.
static inline __m128 ArmIk_Load(const Unk_Vec4* p)
{
    return _mm_loadu_ps((const float*)p);
}

// -(y axis of the rotation q) = -(2(xy - wz), 1 - 2(xx + zz), 2(yz + wx)).
static inline __m128 ArmIk_NegYAxis(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 a = _mm_sub_ps(_mm_mul_ps(x, y), _mm_mul_ps(w, z));
    __m128 b = _mm_add_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 qq = _mm_mul_ps(q, q);
    __m128 c = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(qq), UnkV_Splat2(qq)));
    __m128 r = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
    r = _mm_add_ps(_mm_add_ps(r, r), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
    return _mm_sub_ps(_mm_setzero_ps(), r);
}

// v rotated by the unit quaternion q.
static inline __m128 ArmIk_Rotate(__m128 q, __m128 v)
{
    __m128 t = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(v, 9), q), _mm_mul_ps(v, _mm_permute_ps(q, 9)));
    __m128 t1 = _mm_permute_ps(t, 9);
    __m128 a = _mm_mul_ps(UnkV_Splat3(q), t1);
    __m128 b = _mm_sub_ps(_mm_mul_ps(q, _mm_permute_ps(t1, 9)), _mm_permute_ps(_mm_mul_ps(q, t), 9));
    __m128 r = _mm_add_ps(a, _mm_permute_ps(b, 9));
    return _mm_add_ps(v, _mm_add_ps(r, r));
}

// Shortest-arc rotation taking the unit direction `from` to `to`: identity when they are
// (nearly) equal, (0, 1, 0, 0) when the cross product vanishes and they point apart.
static inline __m128 ArmIk_ShortestArc(__m128 from, __m128 to)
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

// Moves `to` along (from - to) so that |from - to| becomes `length` (lane 0), when it is off
// by more than 0.01.  Returns the offset to add.
static inline __m128 ArmIk_LengthFix(__m128 from, __m128 to, __m128 length)
{
    __m128 d = _mm_sub_ps(from, to);
    __m128 sq = UnkV_Dot3(d, d);
    __m128 r = UnkV_RsqrtNR(sq);
    __m128 len = _mm_and_ps(_mm_mul_ps(sq, r), _mm_cmple_ps(_mm_set1_ps(1.17549435e-38f), sq));
    __m128 off = _mm_setzero_ps();
    if (fabsf(_mm_cvtss_f32(_mm_sub_ps(len, UnkV_Splat0(length)))) > 0.01f)
        off = _mm_mul_ps(_mm_mul_ps(d, r),
                         _mm_add_ps(UnkV_Splat0(_mm_xor_ps(length, _mm_set1_ps(-0.0f))), len));
    return off;
}

// @func 0x00a08ba0
// Returns true without doing anything while g_1524a48[4] is set [I: an IK-off debug flag].
// Fails when the solved sine is NaN, or (weight > 0.5 and m_34 set) when the goal is out of
// reach.  On success the shoulder and then the elbow are rotated, each by the slerp from
// identity with weight m_blend, and m_result receives the elbow position put back at the
// lower arm length from the corrected elbow.
// Original quirk kept: the final correction compares the shoulder->elbow distance against the
// LOWER arm length (as compiled: the elbow position against the corrected elbow position).
bool SolveArmIk(Unk_ArmIkRequest* ik)
{
    if (g_1524a48[4])
        return true;

    Unk_JointChain* pChain = ik->m_pChain;
    int32_t shoulderOffset, elbowOffset, wristOffset;
    if (pChain->m_type == 3) {
        Unk_ArmIkChain* pArm = (Unk_ArmIkChain*)pChain;
        shoulderOffset = pArm->m_joints[1];
        elbowOffset    = pArm->m_joints[2];
        wristOffset    = pArm->m_joints[3];
    } else {
        RECON_ASSERT(ik->m_armIndex == kLeftArm || ik->m_armIndex == kRightArm,
                     "ik->m_armIndex == kLeftArm || ik->m_armIndex == kRightArm", ARMIK_FILE,
                     "SolveArmIk", 0x7e);
        shoulderOffset = sub_0a17200(pChain, kArmJointNames[ik->m_armIndex][1]);
        elbowOffset    = sub_0a17200(pChain, kArmJointNames[ik->m_armIndex][2]);
        wristOffset    = sub_0a17200(pChain, kArmJointNames[ik->m_armIndex][3]);
        RECON_ASSERT(shoulderOffset >= 0 && elbowOffset >= 0 && wristOffset >= 0,
                     "shoulderOffset >= 0 && elbowOffset >= 0 && wristOffset >= 0", ARMIK_FILE,
                     "SolveArmIk", 0x82);
    }

    __m128 elbowPos    = ArmIk_Load(&sub_0a17480(pChain, elbowOffset)[0]);
    __m128 elbowRot    = ArmIk_Load(&sub_0a17480(pChain, elbowOffset)[1]);
    __m128 shoulderPos = ArmIk_Load(&sub_0a17480(pChain, shoulderOffset)[0]);
    __m128 wristPos    = ArmIk_Load(&sub_0a17480(pChain, wristOffset)[0]);
    sub_0a17830(pChain, shoulderOffset, elbowOffset);
    sub_0a17830(pChain, elbowOffset, wristOffset);

    const __m128 kMin = _mm_set1_ps(1.17549435e-38f);
    __m128 upper    = _mm_sub_ps(elbowPos, shoulderPos);
    __m128 upperSq  = UnkV_Dot3(upper, upper);
    __m128 upperRs  = UnkV_RsqrtNR(upperSq);
    __m128 upperLen = _mm_and_ps(_mm_mul_ps(upperSq, upperRs), _mm_cmple_ps(kMin, upperSq));
    __m128 lower    = _mm_sub_ps(wristPos, elbowPos);
    __m128 lowerLen = UnkV_SafeSqrt(UnkV_Dot3(lower, lower));
    __m128 toTarget = _mm_sub_ps(ArmIk_Load(&ik->m_target), shoulderPos);
    __m128 targetSq = UnkV_Dot3(toTarget, toTarget);
    __m128 targetRs = UnkV_RsqrtNR(targetSq);
    __m128 targetLen = _mm_and_ps(_mm_mul_ps(targetSq, targetRs), _mm_cmple_ps(kMin, targetSq));

    float u = _mm_cvtss_f32(upperLen);
    float l = _mm_cvtss_f32(lowerLen);
    float t = _mm_cvtss_f32(targetLen);
    float reach = (u + l) * 0.99f;
    if (ik->m_blend > 0.5f && (t > reach || fabsf(u - l) > t) && ik->m_34)
        return false;

    // Elbow angle from the law of cosines; its sine gives the shoulder angle (law of sines).
    float d = t < reach ? t : reach;
    float c = (u * u + l * l - d * d) / (2.0f * u * l);
    c = c < 1.0f ? c : 1.0f;
    c = c > -1.0f ? c : -1.0f;
    float s = sqrtf(1.0f - c * c);
    if (s != s)
        return false;

    // Rotate the goal direction about the elbow's -y axis by asin(l s / d) to get the upper
    // arm direction.
    __m128 axis = ArmIk_NegYAxis(elbowRot);
    axis = _mm_mul_ps(axis, UnkV_RsqrtNR(UnkV_Dot3(axis, axis)));
    float halfAngle = asinf(l * s / d) * -0.5f;
    __m128 targetDir = _mm_mul_ps(targetRs, toTarget);
    __m128 axis3 = _mm_castsi128_ps(_mm_blend_epi16(_mm_setzero_si128(), _mm_castps_si128(axis), 0x3f));
    __m128 rot = _mm_mul_ps(_mm_set1_ps(sinf(halfAngle)), axis3);
    rot = _mm_blend_ps(_mm_set1_ps(cosf(halfAngle)), rot, 7);
    rot = _mm_mul_ps(rot, UnkV_RsqrtNR(UnkV_Dot4(rot, rot)));
    __m128 newDir = ArmIk_Rotate(rot, targetDir);
    newDir = _mm_mul_ps(newDir, UnkV_RsqrtNR(UnkV_Dot3(newDir, newDir)));
    __m128 upperDir = _mm_mul_ps(upperRs, upper);

    Unk_Vec4 identity(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    Unk_Vec4 qq(ArmIk_ShortestArc(upperDir, newDir));
    qq = sub_0cd19b0(identity, qq, Unk_Vec4(_mm_set1_ps(ik->m_blend)));
    RECON_ASSERT(sub_0c6e5d0(qq), "IsNormal(qq)", ARMIK_FILE, "SolveArmIk", 0xf6);
    sub_0a186c0(pChain, shoulderOffset, qq, true);

    // Put the elbow back at the upper arm length, move the wrist with it, then turn the lower
    // arm toward the goal.
    __m128 elbowNow = ArmIk_Load(&sub_0a17480(pChain, elbowOffset)[0]);
    __m128 elbowOff = ArmIk_LengthFix(shoulderPos, elbowNow, upperLen);
    __m128 elbowAdj = _mm_add_ps(elbowNow, elbowOff);
    __m128 toTarget2 = _mm_sub_ps(ArmIk_Load(&ik->m_target), elbowAdj);
    __m128 targetDir2 = _mm_mul_ps(toTarget2, UnkV_RsqrtNR(UnkV_Dot3(toTarget2, toTarget2)));
    __m128 wristAdj = _mm_add_ps(elbowOff, ArmIk_Load(&sub_0a17480(pChain, wristOffset)[0]));
    wristAdj = _mm_add_ps(wristAdj, ArmIk_LengthFix(elbowAdj, wristAdj, lowerLen));
    __m128 lowerDir = _mm_sub_ps(wristAdj, elbowAdj);
    lowerDir = _mm_mul_ps(lowerDir, UnkV_RsqrtNR(UnkV_Dot3(lowerDir, lowerDir)));

    qq = Unk_Vec4(ArmIk_ShortestArc(lowerDir, targetDir2));
    Unk_Vec4 oldQQ = sub_0cd19b0(identity, qq, Unk_Vec4(_mm_set1_ps(ik->m_blend)));
    qq = oldQQ;
    RECON_ASSERT(sub_0c6e5d0(oldQQ), "IsNormal(oldQQ)", ARMIK_FILE, "SolveArmIk", 0x118);
    sub_0a186c0(pChain, elbowOffset, oldQQ, true);

    __m128 elbowFinal = ArmIk_Load(&sub_0a17480(pChain, elbowOffset)[0]);
    _mm_storeu_ps((float*)&ik->m_result, _mm_add_ps(elbowFinal, ArmIk_LengthFix(elbowAdj, elbowFinal, lowerLen)));
    return true;
}

// @func 0x00a09890
Unk_ArmIk::Unk_ArmIk()
{
}

// @func 0x00a098f0
// Both chains: shoulder to the end joint, left arm then right arm.
void Unk_ArmIk::sub_0a098f0(void* pOwner)
{
    m_chain[0].Init((Process*)pOwner, 0, false, true);
    m_chain[1].Init((Process*)pOwner, 1, false, true);
}

// @func 0x00a09930
void Unk_ArmIk::sub_0a09930(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    m_chain[0].vf_18(delta, lo, hi);
    m_chain[1].vf_18(delta, lo, hi);
}

// @func 0x00a0a490
Unk_ArmIk_14eb548::Unk_ArmIk_14eb548(Unk_ArmIkRig* pRig)
    : m_pRig(pRig)
{
}

// @func 0x00a0a510
void Unk_ArmIk_14eb548::sub_0a09930(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)m_pRig;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_pRig = (Unk_ArmIkRig*)(q + delta);
    Unk_ArmIk::sub_0a09930(delta, lo, hi);
}

// The functions below are emitted here from the inline definitions in unk/anim-layer.h
// (original armik.h): destructors and the two asserting Init overrides of ArmIkChain.
// @func 0x00a0a890 sym=_ZN9Unk_ArmIkD1Ev
// @func 0x00a0a8c0 sym=_ZN9Unk_ArmIkD0Ev
// @func 0x00a0a900 sym=_ZN17Unk_ArmIk_14eb548D2Ev
// @func 0x00a0a930 sym=_ZN17Unk_ArmIk_14eb548D0Ev
// @func 0x00a0a9f0 sym=_ZN14Unk_ArmIkChainD1Ev
// @func 0x00a0aa00 sym=_ZN14Unk_ArmIkChainD0Ev
#include "unk/msg.h"

static bool ArmFinite3(const Unk_Vec4& v)
{
    __m128 mask=_mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    return !(_mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(v.m,mask),mask))&7);
}

static const Locator& ArmLocator(Unk_JointChainBase* chain,int joint)
{
    return *(const Locator*)sub_0a17480(chain,joint);
}


// @func 0x00a09980
bool sub_0a09980(Unk_ArmIk* self,void*,uint32_t arm,uint32_t skipOnFailure,float,float weight)
{
    if(weight==0)return false;
    float t=3*weight*weight-2*weight*weight*weight;
    if(t<=0)return false;
    ScopedTempAllocator temp("",0,"");
    for(auto& chain:self->m_chain)sub_0a17d80(&chain);
    auto right=&self->m_chain[arm];
    auto left=&self->m_chain[!arm];
    auto& rw=ArmLocator(right,right->m_joints[3]);
    auto& lw=ArmLocator(left,left->m_joints[3]);
    auto& rp=ArmLocator(right,right->m_joints[4]);
    auto& lp=ArmLocator(left,left->m_joints[4]);
    RECON_ASSERT(ArmFinite3(rw.m_pos),"IsFinite(rightWristLoc.GetTranslation())",ARMIK_FILE,"Apply",0x165);
    RECON_ASSERT(ArmFinite3(lw.m_pos),"IsFinite(leftWristLoc.GetTranslation())",ARMIK_FILE,"Apply",0x166);
    RECON_ASSERT(ArmFinite3(rp.m_pos),"IsFinite(rightPropLoc.GetTranslation())",ARMIK_FILE,"Apply",0x167);
    RECON_ASSERT(ArmFinite3(lp.m_pos),"IsFinite(leftPropLoc.GetTranslation())",ARMIK_FILE,"Apply",0x168);

    // Transport the offhand wrist from its prop frame to the other prop.
    __m128 delta=UnkQ_Mul(rp.m_rot.m,UnkQ_Conj(lp.m_rot.m));
    __m128 q=UnkQ_Mul(delta,lw.m_rot.m);
    Unk_Mat44 finalLocator;
    for(int i=0;i<3;i++) {
        __m128 axis=_mm_setr_ps(i==0,i==1,i==2,0);
        __m128 row=UnkQ_Rotate(q,axis);
        finalLocator.row[i]=_mm_mul_ps(row,UnkV_RsqrtNR(UnkV_Dot3(row,row)));
    }
    finalLocator.row[3]=_mm_add_ps(rp.m_pos.m,UnkQ_Rotate(delta,_mm_sub_ps(lw.m_pos.m,lp.m_pos.m)));
    Unk_Vec4 rotation;
    sub_0cd1060(&rotation,finalLocator);
    Unk_ArmIkRequest request;
    request.m_pChain=left;
    request.m_target=finalLocator.row[3];
    request.m_blend=t;
    request.m_34=false;
    RECON_ASSERT(ArmFinite3(request.m_target),"IsFinite(finalLocator.GetTranslation())",ARMIK_FILE,"Apply",0x17e);
    bool solved=false;
    if(t>0) {
        solved=SolveArmIk(&request);
        if(solved||uint8_t(skipOnFailure)!=1) {
            __m128 wrist=ArmLocator(left,left->m_joints[3]).m_rot.m;
            __m128 change=UnkQ_Mul(UnkQ_Conj(wrist),rotation.m);
            change=_mm_mul_ps(change,UnkV_RsqrtNR(UnkV_Dot4(change,change)));
            auto blend=sub_0cd19b0(Unk_Vec4(_mm_setr_ps(0,0,0,1)),Unk_Vec4(change),Unk_Vec4(_mm_set1_ps(t)));
            sub_0a18c10(left,left->m_joints[3],blend,true);
        }
    }
    for(auto& chain:self->m_chain)sub_0a180d0(&chain,true);
    return solved;
}

void sub_0a10830(Unk_JacobianIk*,Unk_JointChainBase*,void*,uint32_t,int,const void*);
struct Unk_IkSolveResult { uint32_t stopped,steps; float error; };
Unk_IkSolveResult sub_0a0e740(void*,void*);
struct Unk_ArmIkRig {
    Unk_JointChain_14eb760 tree;
    Unk_JacobianIk solver;
    Unk_ArmIkRig(Process*,uint32_t);
};
static_assert(offsetof(Unk_ArmIkRig,solver)==0x48,"arm rig solver");


// @func 0x00a0a320
Unk_ArmIkRig::Unk_ArmIkRig(Process* owner,uint32_t limits)
{
    tree.vf_68(owner,0xb5afab6e,2,0x05fc3888,0xa7479ec2);
    sub_0a169a0(&tree,limits);
    struct Record { uint32_t name,kind; uint64_t pad; Locator offset; bool enabled; };
    static_assert(sizeof(Record)==64,"effector record");
    Record goals[4];
    for(int i=0;i<4;i++) {
        goals[i].name=i<2?0x05fc3888:0xa7479ec2;
        goals[i].kind=i&1?1:2;
        goals[i].offset=Locator(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1));
        goals[i].enabled=true;
    }
    sub_0a10830(&solver,&tree,nullptr,0xb5afab6e,4,goals);
}


// @func 0x00a0a450
void sub_0a0a450(Unk_ArmIkRig* rig,intptr_t delta,uintptr_t lo,uintptr_t hi)
{
    rig->solver.sub_0a10ef0(delta,lo,hi);
    rig->tree.Unk_JointChain_14eb760::vf_18(delta,lo,hi);
}


// @func 0x00a0a580
bool sub_0a0a580(Unk_ArmIk_14eb548* self,void* context,uint32_t arm,bool skip,
                  float time,float weight,float ratio)
{
    if(ratio<0.01f||ratio>0.99f)return sub_0a09980(self,context,arm,skip,time,weight);
    if(weight==0)return false;
    float t=3*weight*weight-2*weight*weight*weight;
    if(t<=0)return false;
    ScopedTempAllocator temp("",0,"");
    auto rig=self->m_pRig;
    auto chain=&rig->tree;
    sub_0a17d80((Unk_JointChain*)chain);
    sub_0a16ed0(chain,false);
    Unk_JacobianIkRequest req;
    req.sub_0a0e260();
    req.m_00=(uintptr_t)chain;
    req.m_08=(uintptr_t)&rig->solver;
    req.m_10=0;
    req.m_420=1;
    req.m_424[0]=0.001f;
    req.m_424[2]=0.5f;
    req.m_424[3]=0;
    req.m_434=false;
    req.m_435=true;
    req.m_438=nullptr;
    int right=sub_0a17200(chain,0x05fc3888);
    int left=sub_0a17200(chain,0xa7479ec2);
    Unk_Vec4 f(_mm_set1_ps(arm?1-ratio:ratio));
    for(unsigned i=0;i<200;i++) {
        auto& a=ArmLocator(chain,right);
        auto& b=ArmLocator(chain,left);
        Unk_Vec4 pos(_mm_add_ps(a.m_pos.m,_mm_mul_ps(f.m,_mm_sub_ps(b.m_pos.m,a.m_pos.m))));
        auto rot=sub_0cd19b0(a.m_rot,b.m_rot,f);
        for(int j=0;j<4;j+=2) {
            req.m_goals[j].SetGoalRotation(rot,false);
            req.m_goals[j+1].SetGoalPosition(pos,false);
        }
        if(sub_0a0e740(&req,nullptr).error<0.005f)break;
    }
    sub_0a182a0((Unk_JointChain*)chain,true,t);
    return true;
}

// Unk_ArmIkChain::~Unk_ArmIkChain is inline in unk/anim-layer.h (derived destructors call the base
// destructor directly).

Unk_ArmIk_14eb548::~Unk_ArmIk_14eb548() = default;

// @func 0x00a0a970 sym=_ZN14Unk_ArmIkChain4InitEP7Process
bool Unk_ArmIkChain::Init(Process* pObj)
{
    RECON_ASSERTF(false, "false", ".\\ndlib/anim/armik.h", "Init", 0x32,
                  "this variant of Init() it not intended to be used for ArmIkChain");
    return Unk_JointChain::Init(pObj);
}

// @func 0x00a0aa20 sym=_ZN14Unk_ArmIkChain4InitEP7Processjj
bool Unk_ArmIkChain::Init(Process* pObj, uint32_t startJoint, uint32_t endJoint)
{
    RECON_ASSERTF(false, "false", ".\\ndlib/anim/armik.h", "Init", 0x33,
                  "this variant of Init() it not intended to be used for ArmIkChain");
    return Unk_JointChain::Init(pObj, startJoint, endJoint);
}
