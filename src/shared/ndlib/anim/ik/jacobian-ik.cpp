// shared/src/ndlib/anim/ik/jacobian-ik.cpp (TU 1129, 0xa0d720..0xa110f1, 33 functions).
// Reconstruction by o55-ndanim-14.  Path from the assert file string at 0x115c0af.
//
// Jacobian IK: goals (position, rotation and two further kinds) set per end effector, a solver
// object (vtable 0x14eb638, one relocate slot) holding the joint -> limit map of joint-limits.cpp,
// its end effectors and joints, and a work state with per-joint arrays.  The solve itself (a
// damped least-squares step over a jacobian matrix, JacobianDampedLeastSquares and
// CreateJacobianMatrix [N]) is reconstructed below.  Layouts: unk/anim-layer.h (jacobian-ik section).
//
// Names with image evidence (assert function names): SetGoalPosition, SetGoalRotation, Init,
// SetEndEffectorEnabled.  Other names are placeholders; roles INFERRED.
//
// Remaining solver routines and matrix interface reconstructed below by pending5.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/anim-layer.h"


static const char s_file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/ik/jacobian-ik.cpp";

static_assert(sizeof(Unk_JacobianIkGoal) == 0x40, "Unk_JacobianIkGoal size");
static_assert(offsetof(Unk_JacobianIkRequest, m_goals) == 0x20, "m_goals");
static_assert(offsetof(Unk_JacobianIkRequest, m_438) == 0x438, "m_438");
static_assert(sizeof(Unk_JacobianIkEffector) == 0x40, "Unk_JacobianIkEffector size");
static_assert(sizeof(Unk_JacobianIkJoint) == 0x30, "Unk_JacobianIkJoint size");
static_assert(offsetof(Unk_JacobianIk, m_50) == 0x50, "m_50");
static_assert(offsetof(Unk_JacobianIkState, m_38) == 0x38, "m_38");

// @func 0x00a0d720 sym=_ZL11sub_0a0d720PcmPKcz
// @func 0x00a0d7e0 sym=_ZL11sub_0a0d7e0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a0d720, sub_0a0d7e0)

// @func 0x00a0d900
// Axis name (switch lowered to the relro table 0x14eb650).
const char* sub_0a0d900(int32_t axis)
{
    switch (axis) {
    case 0: return "x";
    case 1: return "y";
    case 2: return "z";
    default: return "???";
    }
}

// @func 0x00a0d920
// Degree-of-freedom name.
const char* sub_0a0d920(int32_t dof)
{
    switch (dof) {
    case 0: return "rot";
    case 1: return "trans";
    default: return "???";
    }
}

// @func 0x00a0d950
// Position goal (w forced to 1); with check set the goal must be unset or a position goal.
void Unk_JacobianIkGoal::SetGoalPosition(const Unk_Vec4& pos, bool check)
{
    if (check)
        RECON_ASSERT(m_type == kPosition || m_type == kGoalNone, "m_type == kPosition || m_type == kGoalNone",
                     s_file, "SetGoalPosition", 0x3d);
    m_type = kPosition;
    m_10 = Unk_Vec4(_mm_blend_ps(pos.m, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8));
}

// @func 0x00a0d9c0
// Rotation goal; with check set the goal must be unset or a rotation goal.
void Unk_JacobianIkGoal::SetGoalRotation(const Unk_Vec4& rot, bool check)
{
    if (check)
        RECON_ASSERT(m_type == kRotation || m_type == kGoalNone, "m_type == kRotation || m_type == kGoalNone",
                     s_file, "SetGoalRotation", 0x45);
    m_type = kRotation;
    m_10 = rot;
}

// @func 0x00a0da30
// Goal kind 3: a point (w = 1), an integer and a direction (w = 0).
void Unk_JacobianIkGoal::sub_0a0da30(const Unk_Vec4& pos, int32_t a, const Unk_Vec4& dir)
{
    m_type = 3;
    m_10 = Unk_Vec4(_mm_blend_ps(pos.m, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8));
    m_30 = a;
    m_20 = Unk_Vec4(_mm_blend_ps(dir.m, _mm_setzero_ps(), 8));
}

// @func 0x00a0da60
// Goal kind 4: two directions, each normalised (fallback (0, 0, 1)) with w = 0.
void Unk_JacobianIkGoal::sub_0a0da60(const Unk_Vec4& a, const Unk_Vec4& b)
{
    m_type = 4;
    const __m128 fallback = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    __m128 na = UnkV_NormalizeOr(a.m, UnkV_Dot3(a.m, a.m), fallback);
    m_10 = Unk_Vec4(_mm_blend_ps(na, _mm_setzero_ps(), 8));
    __m128 nb = UnkV_NormalizeOr(b.m, UnkV_Dot3(b.m, b.m), fallback);
    m_20 = Unk_Vec4(_mm_blend_ps(nb, _mm_setzero_ps(), 8));
}

// @func 0x00a0db50
Unk_Vec4 Unk_JacobianIkGoal::sub_0a0db50() const
{
    return m_10;
}

// @func 0x00a0db60
// Same body as 0xa0db50 (a second accessor).
Unk_Vec4 Unk_JacobianIkGoal::sub_0a0db60() const
{
    return m_10;
}

// @func 0x00a0db70
// Kind 3 goal data.
void Unk_JacobianIkGoal::sub_0a0db70(Unk_Vec4* pA, int32_t* pB, Unk_Vec4* pC) const
{
    *pA = m_10;
    *pB = m_30;
    *pC = m_20;
}

// @func 0x00a0db90
// Jacobian column of one joint degree of freedom for this goal: rotation-type goals (kinds 2..4)
// take weight * axis for a rotational dof; a position goal takes the axis for a translational
// dof and axis x (effector - joint) for a rotational one; anything else is zero.  pUnused (rdx)
// is never read.
Unk_Vec4 Unk_JacobianIkGoal::sub_0a0db90(void* pUnused, float weight, const Unk_Vec4& axis, uint8_t dof,
                                         const Unk_Vec4& jointPos, const Unk_Vec4& effectorPos) const
{
    (void)pUnused;
    Unk_Vec4 r(_mm_setzero_ps());
    if (m_type - 2 < 3) {
        if (dof == 0)
            r = Unk_Vec4(_mm_mul_ps(_mm_set1_ps(weight), axis.m));
    } else if (m_type == kPosition) {
        if (dof == 1) {
            r = axis;
        } else {
            __m128 v = axis.m;
            __m128 d = _mm_sub_ps(effectorPos.m, jointPos.m);
            __m128 c = _mm_sub_ps(_mm_mul_ps(v, _mm_permute_ps(d, 9)), _mm_mul_ps(d, _mm_permute_ps(v, 9)));
            r = Unk_Vec4(_mm_permute_ps(c, 9));
        }
    }
    return r;
}

// @func 0x00a0e250
// Reset: no goal, +0x34 = 1.
void Unk_JacobianIkGoal::sub_0a0e250()
{
    m_type = kGoalNone;
    m_34 = 1.0f;
}

// @func 0x00a0e260
// Initialises a request: header cleared, all sixteen goals reset, then the trailing fields.
void Unk_JacobianIkRequest::sub_0a0e260()
{
    m_00 = 0;
    m_08 = 0;
    m_10 = 0;
    for (int i = 0; i < 16; i++)
        m_goals[i].sub_0a0e250();
    m_420 = 0;
    m_424[0] = 0.0f;
    m_424[1] = 1.0f;
    m_424[2] = 1.0f;
    m_424[3] = -1.0f;
    m_434 = false;
    m_435 = false;
    m_438 = NULL;
}

// @func 0x00a0e3e0
// Builds the work state for a solver: three per-joint arrays of 32-byte entries, the joints'
// +0x04 values and an array of the solver's m_28 entries.
void Unk_JacobianIkState::Init(const Unk_JacobianIk* pJacobian)
{
    RECON_ASSERT(pJacobian, "pJacobian", s_file, "Init", 0x115);
    m_00 = pJacobian->m_48;
    m_18 = new Unk_JacobianIkCol[m_00];
    m_20 = new Unk_JacobianIkCol[m_00];
    m_28 = new Unk_JacobianIkCol[m_00];
    m_30 = new int32_t[m_00];
    for (uint32_t i = 0; i < (uint32_t)m_00; i++)
        m_30[i] = pJacobian->m_40[i].m_04;
    m_04 = pJacobian->m_28;
    m_38 = new float[m_04];
}

// @func 0x00a0e670
void Unk_JacobianIkState::sub_0a0e670()
{
    memset(m_18, 0, m_00 * sizeof(Unk_JacobianIkCol));
    memset(m_20, 0, m_00 * sizeof(Unk_JacobianIkCol));
    memset(m_28, 0, m_00 * sizeof(Unk_JacobianIkCol));
    memset(m_38, 0, m_04 * sizeof(float));
}

// @func 0x00a0e6d0
void Unk_JacobianIkState::sub_0a0e6d0(const Unk_JacobianIkState* pOther)
{
    memcpy(m_18, pOther->m_18, m_00 * sizeof(Unk_JacobianIkCol));
    memcpy(m_20, pOther->m_20, m_00 * sizeof(Unk_JacobianIkCol));
    memcpy(m_28, pOther->m_28, m_00 * sizeof(Unk_JacobianIkCol));
    memcpy(m_38, pOther->m_38, m_04 * sizeof(float));
    m_08 = pOther->m_08;
}

// @func 0x00a106e0
Unk_JacobianIk::Unk_JacobianIk()
{
    sub_0a12250((Unk_JointLimitMap*)m_08);
    m_20 = NULL;
    m_30 = NULL;
    m_28 = 0;
    m_38 = 0;
    m_40 = NULL;
    m_48 = 0;
    m_4c = 0.1f;
    m_50 = false;
}

// @func 0x00a10740
Unk_JacobianIk::~Unk_JacobianIk()
{
    sub_0a107c0();
}

// @func 0x00a107c0
// Frees the three arrays and the limit map; counts back to zero.
void Unk_JacobianIk::sub_0a107c0()
{
    if (m_20) {
        delete[] m_20;
        m_20 = NULL;
    }
    if (m_30) {
        delete[] m_30;
        m_30 = NULL;
    }
    if (m_40) {
        delete[] m_40;
        m_40 = NULL;
    }
    sub_0a122a0((Unk_JointLimitMap*)m_08);
    m_38 = 0;
    m_28 = 0;
    m_48 = 0;
}

// @func 0x00a10ea0
// Clears every joint's translation and resets its rotation to identity (tail-called by
// PostAnimBlending_SoftIkTest).
void Unk_JacobianIk::sub_0a10ea0()
{
    if (m_40) {
        for (int32_t i = 0; i < m_48; i++) {
            m_40[i].m_10 = Unk_Vec4(_mm_setzero_ps());
            m_40[i].m_20 = Unk_Vec4(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
        }
    }
}

// @func 0x00a10ef0
// Relocates the three arrays inside [lo, hi) by delta, then the limit map.
void Unk_JacobianIk::sub_0a10ef0(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)m_20;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_20 = (uint8_t*)(q + delta);
    q = (char*)m_30;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_30 = (Unk_JacobianIkEffector*)(q + delta);
    q = (char*)m_40;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_40 = (Unk_JacobianIkJoint*)(q + delta);
    sub_0a122e0((Unk_JointLimitMap*)m_08, delta, lo, hi);
}

// @func 0x00a10f50
// Enables or disables the end effector with both keys; asserts when there is none.
void Unk_JacobianIk::SetEndEffectorEnabled(int32_t key, int32_t index, bool enabled)
{
    for (uint32_t i = 0; i < m_38; i++) {
        if (m_30[i].m_00 == key && m_30[i].m_08 == index) {
            m_30[i].m_enabled = enabled;
            return;
        }
    }
    RECON_ASSERTF(false, "false", s_file, "SetEndEffectorEnabled", 0x482,
                  "Try to enable/disable end-effector not existed :[%s],[%d]!", "", index);
}

// @func 0x00a11000
// Empty; no direct callers.  Arguments UNRESOLVED.
void sub_0a11000()
{
}

// @func 0x00a110d0
// Empty; no direct callers.  Arguments UNRESOLVED.
void sub_0a110d0()
{
}

// @func 0x00a110e0
// Empty; no direct callers.  Arguments UNRESOLVED.
void sub_0a110e0()
{
}

// @func 0x00a110f0
// Empty; no direct callers.  Arguments UNRESOLVED.
void sub_0a110f0()
{
}
#include "unk/msg.h"
#include <math.h>

struct Unk_JointLimitMap {
    int16_t* m_joints;
    int16_t* m_limits;
    int32_t m_count;
};
struct Unk_JointLimits;
void sub_0a12260(Unk_JointLimitMap*,int);
void sub_0a156e0(Unk_JointLimits*,Unk_JointChain*,const Unk_JointLimitMap*);
Locator GetRawJointLocWs(Unk_JointChainBase*,int);
int sub_0007af0(char*,const char*,...);
float sub_1085fb0(float,int,int);

struct Unk_IkMatrix {
    float* elems;
    int16_t rows,cols;
    int count() const { return rows*cols; }
    float& at(int i,int j) const { return elems[i*cols+j]; }
};


using Matrix = Unk_IkMatrix;
void sub_0a112e0(Matrix*,int,int);
void sub_0a11330(Matrix*,const Matrix*);
void sub_0a113a0(Matrix*);
float sub_0a11580(const Matrix*,int,int);
void sub_0a115a0(Matrix*,int,int,float);
void sub_0a115c0(const Matrix*,Matrix*);
void sub_0a11650(Matrix*,float);
void sub_0a11690(Matrix*);
void sub_0a11ef0(Matrix*,const Matrix*,const Matrix*);

using Vec = __m128;
using Chain = Unk_JointChainBase;
using Ik = Unk_JacobianIk;
using Goal = Unk_JacobianIkGoal;
using Effector = Unk_JacobianIkEffector;
struct Unk_IkDof {
    uint32_t name;
    int16_t joint;
    int32_t axis,kind;
    float weight;
    uint32_t mask;
};
struct Unk_IkSolveResult { uint32_t stopped,steps; float error; };

namespace {
Vec basis(int i)
{
    Vec v=_mm_setzero_ps();
    if ((unsigned)i<3) v[i]=1;
    return v;
}
int indexOf(const Effector& e) { return (int16_t)e.pad_04; }
Locator offsetOf(const Effector& e) { return *(const Locator*)((const uint8_t*)&e+16); }
int enabled(Ik* ik,const char* func,int line)
{
    int n=0;
    for (unsigned i=0; i<ik->m_38; ++i) n+=ik->m_30[i].m_enabled;
    RECON_ASSERTF(n>0,"numEnabledEndEffectors > 0",s_file,func,line,
                  "We don't support zero number end-effectors yet, do we really need that?");
    return n;
}
void checkGoal(const Goal& goal,const Effector& e,const char* func,int line)
{
    const char* text="the order of goals and the order of end-effectors must match! goal:%d, end-effector:%d";
    if (goal.m_type==2 || goal.m_type==4) {
        RECON_ASSERTF(e.m_08==2 || e.m_08==4,
                      "eachEntry.endEffectorGoalType == IkGoal::kRotation || eachEntry.endEffectorGoalType == IkGoal::kLookDir",
                      s_file,func,line,text,goal.m_type,e.m_08);
    } else {
        RECON_ASSERTF((uint32_t)e.m_08==goal.m_type,"eachEntry.endEffectorGoalType == goal.GetGoalType()",
                      s_file,func,line+2,text,goal.m_type,e.m_08);
    }
}
}

// @func 0x00a0dc00
Unk_Vec4 sub_0a0dc00(const Goal* goal,const Locator& loc,float maxDistance)
{
    Vec result=_mm_setzero_ps(), q=_mm_set_ps(1,0,0,0);
    switch (goal->m_type) {
    case 1: {
        result=goal->m_10.m-loc.m_pos.m;
        float sq=UnkV_Dot3(result,result)[0];
        if (sq>maxDistance*maxDistance) result*=_mm_set1_ps(maxDistance/sqrtf(sq));
        break;
    }
    case 2:
        q=UnkQ_Mul(goal->m_10.m,UnkQ_Conj(loc.m_rot.m));
        break;
    case 3: {
        Vec from=_mm_setzero_ps();
        if ((unsigned)goal->m_30<4) {
            from=UnkQ_Rotate(loc.m_rot.m,basis(1+(goal->m_30>>1)));
            if (goal->m_30&1) from=_mm_setzero_ps()-from;
        }
        Vec to=goal->m_10.m-loc.m_pos.m;
        q=sub_0cd1ad0(_mm_blend_ps(from,_mm_setzero_ps(),8),_mm_blend_ps(to,_mm_setzero_ps(),8)).m;
        break;
    }
    case 4: {
        Vec from=UnkQ_Rotate(loc.m_rot.m,goal->m_20.m), to=goal->m_10.m;
        float d=UnkV_Dot3(from,to)[0];
        if (d<0.999999f) {
            Vec c=_mm_permute_ps(from*_mm_permute_ps(to,9)-to*_mm_permute_ps(from,9),9);
            float len=UnkV_SafeSqrt(UnkV_Dot3(c,c))[0];
            if (len>1e-5f) {
                q=c*_mm_set1_ps(sqrtf((1-d)*0.5f)/len);
                q=_mm_blend_ps(q,_mm_set1_ps(d>-1 ? sqrtf((1+d)*0.5f) : 0),8);
            } else if (d<0) q=basis(1);
        }
        break;
    }
    }
    if (goal->m_type-2<3) {
        auto sq=UnkV_Dot3(q,q);
        float angle=2*atan2f(UnkV_SafeSqrt(sq)[0],q[3]);
        if (angle>3.14159274f) angle-=6.28318548f;
        angle=angle>0.05f ? 0.05f : (angle<-0.05f ? -0.05f : angle);
        auto axis=sq[0]>1e-30f ? q*UnkV_RsqrtNR(sq) : basis(0);
        result=axis*_mm_set1_ps(angle);
    }
    return result*_mm_set1_ps(goal->m_34);
}

// @func 0x00a0fe80
Matrix* CreateJacobianMatrix(Ik* ik,const Goal* goals,Chain* chain)
{
    const char* func="CreateJacobianMatrix";
    RECON_ASSERT((int)ik->m_38<=16,"m_numEndEffectors <= JacobianIkInstance::kMaxNumGoals",s_file,func,0x3f8);
    int n=enabled(ik,func,0x3ff);
    auto* out=new Matrix;
    sub_0a112e0(out,3*n,ik->m_28);
    int row=0;
    for (unsigned i=0; i<ik->m_38; ++i) {
        auto& e=ik->m_30[i];
        if (!e.m_enabled) continue;
        auto loc=GetRawJointLocWs(chain,indexOf(e));
        RECON_ASSERT(i<16,"e < JacobianIkInstance::kMaxNumGoals",s_file,func,0x413);
        auto& goal=goals[i];
        checkGoal(goal,e,func,0x416);
        for (int j=0; j<ik->m_28; ++j) {
            auto& dof=((Unk_IkDof*)ik->m_20)[j];
            Vec value=_mm_setzero_ps();
            if (dof.mask&(1u<<i)) {
                auto joint=GetRawJointLocWs(chain,dof.joint);
                auto axis=UnkQ_Rotate(joint.m_rot.m,basis(dof.axis));
                auto deriv=goal.sub_0a0db90(nullptr,ik->m_4c,axis,dof.kind,joint.m_pos,loc.m_pos);
                value=deriv.m*_mm_set1_ps(dof.weight);
            }
            for (int k=0; k<3; ++k) sub_0a115a0(out,row*3+k,j,value[k]);
        }
        ++row;
    }
    return out;
}

// @func 0x00a0f4a0
bool JacobianDampedLeastSquares(Chain* chain,Ik* ik,const Goal* goals,float* output,float* error,float threshold)
{
    ScopedTempAllocator temp("",0,"");
    const char* func="JacobianDampedLeastSquares";
    int n=enabled(ik,func,0x273);
    auto* j=CreateJacobianMatrix(ik,goals,chain);
    Matrix transposed,rhs;
    sub_0a112e0(&transposed,j->cols,j->rows);
    sub_0a115c0(j,&transposed);
    sub_0a112e0(&rhs,3*n,1);
    float sum=0;
    int count=0;
    for (unsigned i=0; i<ik->m_38; ++i) {
        auto& e=ik->m_30[i];
        if (!e.m_enabled) continue;
        auto loc=GetRawJointLocWs(chain,indexOf(e));
        auto offset=offsetOf(e);
        loc.m_pos.m+=UnkQ_Rotate(loc.m_rot.m,offset.m_pos.m);
        loc.m_rot=UnkQ_Mul(loc.m_rot.m,offset.m_rot.m);
        RECON_ASSERT(i<16,"iEndEffector < JacobianIkInstance::kMaxNumGoals",s_file,func,0x289);
        checkGoal(goals[i],e,func,0x28d);
        Vec v=sub_0a0dc00(&goals[i],loc,0.05f).m;
        for (int k=0; k<3; ++k) sub_0a115a0(&rhs,3*count+k,0,v[k]);
        sum+=UnkV_Dot3(v,v)[0];
        ++count;
    }
    RECON_ASSERT(count==n,"count == numEnabledEndEffectors",s_file,func,0x29a);
    bool solve=!(threshold*threshold>sum);
    if (solve) {
        *error=sum;
        Matrix product,damped,augmented,solution,result;
        sub_0a112e0(&product,j->rows,transposed.cols);
        sub_0a11ef0(&product,j,&transposed);
        sub_0a11330(&damped,&product);
        sub_0a11650(&damped,0.25f);
        sub_0a112e0(&augmented,damped.rows,damped.cols+1);
        for (int i=0; i<damped.rows; ++i) {
            for (int k=0; k<damped.cols; ++k)
                sub_0a115a0(&augmented,i,k,sub_0a11580(&damped,i,k));
            sub_0a115a0(&augmented,i,damped.cols,sub_0a11580(&rhs,i,0));
        }
        sub_0a11690(&augmented);
        sub_0a112e0(&solution,n*3,1);
        for (int i=0; i<n*3; ++i) sub_0a115a0(&solution,i,0,sub_0a11580(&augmented,i,augmented.cols-1));
        sub_0a112e0(&result,transposed.rows,1);
        sub_0a11ef0(&result,&transposed,&solution);
        for (int i=0; i<transposed.rows; ++i) output[i]=sub_0a11580(&result,i,0);
        sub_0a113a0(&result);
        sub_0a113a0(&solution);
        sub_0a113a0(&augmented);
        sub_0a113a0(&damped);
        sub_0a113a0(&product);
    }
    sub_0a113a0(&rhs);
    sub_0a113a0(&transposed);
    return solve;
}


// @func 0x00a10830
void sub_0a10830(Ik* ik,Chain* chain,void*,uint32_t firstName,int count,const void* records)
{
    auto* limits=(Unk_JointLimitDefs*)sub_0a170e0(chain);
    int first=sub_0a17200(chain,firstName);
    if (first<0) {
        ik->m_50=false;
        return;
    }
    ik->m_38=count;
    ik->m_30=new Effector[count];
    for (int i=0; i<count; ++i) {
        auto* p=(const uint8_t*)records+0x40*i;
        auto& e=ik->m_30[i];
        e.m_00=*(const uint32_t*)p;
        *(int16_t*)&e.pad_04=sub_0a17200(chain,e.m_00);
        e.m_08=*(const int32_t*)(p+4);
        memcpy((uint8_t*)&e+16,p+16,32);
        e.m_enabled=p[0x30];
    }
    ik->m_28=ik->m_48=0;
    auto* map=(Unk_JointLimitMap*)ik->m_08;
    for (int pass=0; pass<2; ++pass) {
        int jointIndex=0, dofIndex=0;
        for (int j=first; j<chain->m_numJoints; ++j) {
            uint32_t name=sub_0a16e20(chain,j);
            int k=-1;
            const Unk_JointLimitDef* limit=nullptr;
            if (limits) {
                for (k=0; k<limits->m_count; ++k)
                    if (limits->m_pDefs[k].m_jointName==name) {
                        limit=&limits->m_pDefs[k];
                        break;
                    }
            }
            unsigned e=0;
            while (e<ik->m_38 && !sub_0a17310(chain,j,indexOf(ik->m_30[e]))) ++e;
            if (e==ik->m_38) continue;
            unsigned mask=limit ? limit->pad_04[0]&63 : 7;
            if (!mask) continue;
            for (int axis=0; axis<6; ++axis) {
                if (!(mask&(1u<<axis))) continue;
                if (pass) {
                    auto& d=((Unk_IkDof*)ik->m_20)[dofIndex];
                    d.name=name;
                    d.joint=j;
                    d.axis=axis%3;
                    d.kind=axis/3;
                    d.weight=limit ? *(const float*)(limit->pad_20+0x1c) : 1;
                }
                ++dofIndex;
            }
            if (pass) {
                auto& entry=ik->m_40[jointIndex];
                entry.m_00=j;
                entry.m_04=name;
                map->m_joints[jointIndex]=j;
                map->m_limits[jointIndex]=k;
            }
            ++jointIndex;
        }
        if (!pass) {
            ik->m_28=dofIndex;
            ik->m_48=jointIndex;
            ik->m_20=(uint8_t*)new Unk_IkDof[dofIndex];
            ik->m_40=new Unk_JacobianIkJoint[jointIndex];
            ik->sub_0a10ea0();
            sub_0a12260(map,jointIndex);
        }
    }
    for (int j=0; j<ik->m_28; ++j) {
        auto& dof=((Unk_IkDof*)ik->m_20)[j];
        dof.mask=0;
        for (unsigned i=0; i<ik->m_38; ++i)
            if (sub_0a17310(chain,dof.joint,indexOf(ik->m_30[i]))) dof.mask|=1u<<i;
    }
    ik->m_50=true;
}


// @func 0x00a0e740
Unk_IkSolveResult sub_0a0e740(void* data,void* work)
{
    auto& req=*(Unk_JacobianIkRequest*)data;
    auto* ik=(Ik*)req.m_08;
    auto* chain=(Chain*)req.m_00;
    auto* state=(Unk_JacobianIkState*)work;
    Unk_IkSolveResult result={};
    if (!ik->m_50) return result;
    ScopedTempAllocator temp("",0,"");
    auto* initial=new Locator[chain->m_numJoints];
    auto* weights=new float[chain->m_numJoints];
    auto* changes=new float[ik->m_28];
    auto* totals=new float[ik->m_28]();
    for (int j=0; j<chain->m_numJoints; ++j) weights[j]=req.m_424[2];
    auto* defs=(Unk_JointLimitDefs*)req.m_438;
    if (defs) {
        for (int i=0; i<defs->m_count; ++i) {
            auto& def=defs->m_pDefs[i];
            int joint=sub_0a17200(chain,def.m_jointName);
            if (joint<0) continue;
            float w=weights[i] * *(float*)(def.pad_20+0x20);
            weights[joint]=w>1 ? 1 : (w>0 ? w : 0);
        }
    }
    if (state) state->sub_0a0e670();
    auto identity=_mm_set_ps(1,0,0,0);
    for (int i=0; i<ik->m_48; ++i) {
        auto& entry=ik->m_40[i];
        int j=entry.m_00;
        initial[j]=*GetJointLocLs(chain,j);
        auto w=_mm_set1_ps(weights[j]);
        Locator delta(entry.m_10.m*w,sub_0cd19b0(identity,entry.m_20,w).m);
        if (state) ((Locator*)state->m_18)[i]=Locator(entry.m_10.m,entry.m_20.m);
        sub_0a18f60(chain,j,delta,true);
    }
    float maxAngle=req.m_424[3]*0.017453292f;
    for (; (int)result.steps<(int)req.m_420; ++result.steps) {
        UpdateAllJointLocsWs(chain);
        if (!JacobianDampedLeastSquares(chain,ik,req.m_goals,changes,&result.error,req.m_424[0])) {
            result.stopped=1;
            break;
        }
        for (int i=0; i<ik->m_28; ++i) {
            auto& dof=((Unk_IkDof*)ik->m_20)[i];
            float value=changes[i];
            if (dof.kind) {
                if (state) state->m_38[i]+=value;
                totals[i]+=value;
                sub_0a18ec0(chain,dof.joint,basis(dof.axis)*_mm_set1_ps(value),false);
            } else {
                value*=0.5f;
                float sum=totals[i]+value;
                if (maxAngle>0 && __builtin_fabsf(sum)>maxAngle) {
                    if (sum>0) value=maxAngle>totals[i] ? maxAngle-totals[i] : 0;
                    if (sum<0) value=-maxAngle<totals[i] ? -maxAngle-totals[i] : 0;
                }
                if (!value) continue;
                Vec q=identity;
                if ((unsigned)dof.axis<3) {
                    q[dof.axis]=sub_1085fb0(value,0,0);
                    q[3]=sub_1085fb0(value,1,0);
                }
                totals[i]+=value;
                if (state) state->m_38[i]+=value;
                sub_0a18c10(chain,dof.joint,q,false);
            }
        }
        chain->vf_30();
        if (!req.m_434) {
            if (req.m_10)
                sub_0a156e0((Unk_JointLimits*)req.m_10,(Unk_JointChain*)chain,(Unk_JointLimitMap*)ik->m_08);
            else if (defs) sub_0a199d0(chain,(Unk_JointChainLimitSel*)ik->m_08);
        }
    }
    if (state) {
        state->m_08.m_v[0]=req.m_420;
        state->m_08.m_v[1]=result.steps;
        memcpy(&state->m_08.m_v[2],&result.error,4);
    }
    UpdateAllJointLocsWs(chain);
    if (ik->m_40) {
        for (int i=0; i<ik->m_48; ++i) {
            auto& entry=ik->m_40[i];
            auto& start=initial[entry.m_00];
            auto& now=*GetJointLocLs(chain,entry.m_00);
            auto inv=UnkQ_Conj(start.m_rot.m);
            entry.m_10=UnkQ_Rotate(inv,now.m_pos.m-start.m_pos.m);
            entry.m_20=UnkQ_Mul(inv,now.m_rot.m);
            if (state) {
                ((Locator*)state->m_20)[i]=Locator(entry.m_10.m,entry.m_20.m);
                ((Locator*)state->m_28)[i]=GetRawJointLocWs(chain,entry.m_00);
            }
        }
    }
    if (req.m_424[1]<1) {
        for (int i=0; i<ik->m_48; ++i) {
            int j=ik->m_40[i].m_00;
            auto& start=initial[j];
            auto& now=*GetJointLocLs(chain,j);
            auto t=_mm_set1_ps(req.m_424[1]);
            Locator loc(start.m_pos.m+(now.m_pos.m-start.m_pos.m)*t,sub_0cd19b0(start.m_rot,now.m_rot,t).m);
            sub_0a19270(chain,j,loc,false);
        }
        chain->vf_30();
    }
    return result;
}

// @func 0x00a11010
void sub_0a11010(const uint32_t* stats,void*,void*,void*,bool print)
{
    char buffer[64];
    for (unsigned i=0; i<stats[0]; ++i)
        if (print) sub_0007af0(buffer,"%s:%.2f","",(int32_t)stats[5]/300.0f);
}
