// t1ps4/src/game/anim/plugins/leg-ik-solver.plugin.cpp (TU 327, 0x280b10..0x2839a5, 20 functions;
// 20 reconstructed here).
// Path: the assert file string 'c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/anim/plugins/
// leg-ik-solver.plugin.cpp' (AdjustRootPositionFromLegs, 0x2816e0).
// Reconstruction by o55-ganim-1 and lead.
//
// Leg IK solver anim plugin.  The entry sub_0283790 (called by TU 328's plugin function) builds a
// solver object on the stack over the plugin data (parameters at +0x120, output at +0x370), the
// joint chain and the object transform, and runs its solve slot: vt_149b7e0 for parameter kinds 2
// and 3, vt_149b808 for kind 1.  The vt_149b808 solve brings the two world points of the
// parameters into object space and runs the two-leg solve sub_0281450.
//
// Class names UNRESOLVED (no type records); roles INFERRED.
#include <stddef.h>
#include <stdint.h>

#include "unk/anim-layer.h"   // Unk_JointChainBase
#include "unk/bound-frame.h"  // UnkQ_InvRotate
#include "unk/game-anim.h"    // Unk_LegIkPluginData, Unk_LegIkSolverParams, sub_0283790
#include "unk/simd-vec.h"     // Unk_Vec4, Unk_Mat44, sub_0cd1060

// Solver base: 0x28 bytes, vtable of 3 slots (D1, D0, solve).  [V 0x2837be..0x2837e4]
class Unk_LegIkSolver
{
public:
    virtual ~Unk_LegIkSolver() {}
    virtual void Solve() = 0;   // slot 2

    void  sub_0280b10(Unk_JointChainBase* pChain, const Unk_Mat44* pXform, Unk_LegIkPluginData* pData);
    void  sub_0281450(const Unk_Vec4& left, const Unk_Vec4& right);
    float sub_0281df0(float def) const;
    void  sub_0281e10(float* pMin, float* pMax) const;

    const Unk_LegIkSolverParams* m_pParams;   // +0x08 [V] plugin data +0x120
    U8*                          m_pOut;      // +0x10 [V] plugin data +0x370
    Unk_JointChainBase*          m_pChain;    // +0x18 [V 0x28148b] joint chain
    const Unk_Mat44*             m_pXform;    // +0x20 [V 0x28365d] object transform (rows 0..2 rotation,
                                              //        row 3 position) [I]
};

// Solver for parameter kinds 2 and 3: vt_149b7e0 (0x283980, 0x283990, 0x282a80).
class Unk_LegIkSolver_149b7e0 : public Unk_LegIkSolver
{
public:
    Unk_LegIkSolver_149b7e0(Unk_JointChainBase* pChain, const Unk_Mat44* pXform, Unk_LegIkPluginData* pData)
    {
        sub_0280b10(pChain, pXform, pData);
    }
    virtual ~Unk_LegIkSolver_149b7e0();
    virtual void Solve();   // 0x282a80
};

// Solver for parameter kind 1: vt_149b808 (0x283970, 0x2839a0, 0x283630).
class Unk_LegIkSolver_149b808 : public Unk_LegIkSolver
{
public:
    Unk_LegIkSolver_149b808(Unk_JointChainBase* pChain, const Unk_Mat44* pXform, Unk_LegIkPluginData* pData)
    {
        sub_0280b10(pChain, pXform, pData);
    }
    virtual ~Unk_LegIkSolver_149b808();
    virtual void Solve();   // 0x283630
};

// @func 0x00280b10 sym=_ZN15Unk_LegIkSolver11sub_0280b10EP18Unk_JointChainBasePK9Unk_Mat44P19Unk_LegIkPluginData
// INFERRED: bind the solver to the plugin data, chain and transform (inlined into the constructors).
void Unk_LegIkSolver::sub_0280b10(Unk_JointChainBase* pChain, const Unk_Mat44* pXform, Unk_LegIkPluginData* pData)
{
    m_pParams = &pData->m_params;
    m_pOut = pData->m_out;
    m_pChain = pChain;
    m_pXform = pXform;
}

// @func 0x00281df0 sym=_ZNK15Unk_LegIkSolver11sub_0281df0Ef
// INFERRED: m_118 for kind 3 when m_114 is set, else the argument (xmm0 returned untouched).
float Unk_LegIkSolver::sub_0281df0(float def) const
{
    if (m_pParams->m_kind == 3 && m_pParams->m_114)
        return m_pParams->m_118;
    return def;
}

// @func 0x00281e10 sym=_ZNK15Unk_LegIkSolver11sub_0281e10EPfS0_
// INFERRED: limits (-100, 100) for kind 3; unchanged otherwise.
void Unk_LegIkSolver::sub_0281e10(float* pMin, float* pMax) const
{
    if (m_pParams->m_kind == 3) {
        *pMin = -100.0f;
        *pMax = 100.0f;
    }
}

// Locator of a transform: rotation quaternion of rows 0..2 (w cleared; sub_0cd1060) and the
// position row 3 (w = 1).  [V 0x28365d..0x2836ad]
static inline Locator Unk_XformToLocator(const Unk_Mat44& xform)
{
    __m128i zero = _mm_setzero_si128();
    Unk_Mat44 m;
    m.row[0].m = _mm_castsi128_ps(_mm_blend_epi16(zero, _mm_castps_si128(xform.row[0].m), 0x3f));
    m.row[1].m = _mm_castsi128_ps(_mm_blend_epi16(zero, _mm_castps_si128(xform.row[1].m), 0x3f));
    m.row[2].m = _mm_castsi128_ps(_mm_blend_epi16(zero, _mm_castps_si128(xform.row[2].m), 0x3f));
    m.row[3].m = _mm_blend_ps(xform.row[3].m, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    Unk_Vec4 rot;
    sub_0cd1060(&rot, m);
    return Locator(m.row[3].m, rot.m);
}

// @func 0x00283630 sym=_ZN23Unk_LegIkSolver_149b8085SolveEv
// INFERRED: with both parameter flags set, the two world points in object space, then the
// two-leg solve.
void Unk_LegIkSolver_149b808::Solve()
{
    if (m_pParams && (m_pParams->m_10 & 1) && (m_pParams->m_40 & 1)) {
        Locator loc = Unk_XformToLocator(*m_pXform);
        Unk_Vec4 left(UnkQ_InvRotate(loc.m_rot.m, _mm_sub_ps(m_pParams->m_e0.m, loc.m_pos.m)));
        Unk_Vec4 right(UnkQ_InvRotate(loc.m_rot.m, _mm_sub_ps(m_pParams->m_f0.m, loc.m_pos.m)));
        sub_0281450(left, right);
    }
}

// @func 0x00283790
// INFERRED: solver entry (both solve slots inlined or called directly).
void sub_0283790(Unk_JointChainBase* pChain, const Unk_Mat44* pXform, Unk_LegIkPluginData* pData,
                 void* pUnused)
{
    (void)pUnused;
    if (pData->m_flags & 8) {
        U8 kind = pData->m_params.m_kind;
        if ((U32)(kind - 2) < 2) {
            Unk_LegIkSolver_149b7e0 solver(pChain, pXform, pData);
            solver.Solve();
        } else if (kind == 1) {
            Unk_LegIkSolver_149b808 solver(pChain, pXform, pData);
            solver.Solve();
        }
    }
}

// @func 0x00283970 sym=_ZN23Unk_LegIkSolver_149b808D2Ev
// @func 0x002839a0 sym=_ZN23Unk_LegIkSolver_149b808D0Ev
Unk_LegIkSolver_149b808::~Unk_LegIkSolver_149b808()
{
}

// @func 0x00283980 sym=_ZN23Unk_LegIkSolver_149b7e0D2Ev
// @func 0x00283990 sym=_ZN23Unk_LegIkSolver_149b7e0D0Ev
Unk_LegIkSolver_149b7e0::~Unk_LegIkSolver_149b7e0()
{
}


// Leg geometry and filter state inferred from the joint accesses and inlined
// copies in Solve. Scalar reductions may differ in rounding from the SIMD code.
namespace {
using Solver = Unk_LegIkSolver;
using V = Unk_Vec4;
template<typename T> const T& param(Solver* s, int k)
{
    return *reinterpret_cast<const T*>(reinterpret_cast<const U8*>(s->m_pParams)+k);
}
template<typename T> T& state(Solver* s, int k)
{
    return *reinterpret_cast<T*>(s->m_pOut+k);
}
float y(V v) { return _mm_cvtss_f32(UnkV_Splat1(v.m)); }
V withY(V v, float h) { return _mm_blend_ps(v.m,_mm_set1_ps(h),2); }
V up() { return _mm_setr_ps(0,1,0,0); }
V identity() { return _mm_setr_ps(0,0,0,1); }
V scale(V v,float f) { return _mm_mul_ps(v.m,_mm_set1_ps(f)); }
V add(V a,V b) { return _mm_add_ps(a.m,b.m); }
V diff(V a,V b) { return _mm_sub_ps(a.m,b.m); }
float dot(V a,V b) { return _mm_cvtss_f32(UnkV_Dot3(a.m,b.m)); }
float length(V a) { return __builtin_sqrtf(dot(a,a)); }
float recip(float f) { return _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(f))); }
V unit(V a,V fallback = _mm_setzero_ps())
{
    return UnkV_NormalizeOr(a.m,UnkV_Dot3(a.m,a.m),fallback.m);
}
V unitQ(V a) { return UnkV_NormalizeOr(a.m,UnkV_Dot4(a.m,a.m),identity().m); }
V cross(V a,V b)
{
    V c = diff(_mm_mul_ps(a.m,_mm_permute_ps(b.m,9)),_mm_mul_ps(b.m,_mm_permute_ps(a.m,9)));
    return _mm_permute_ps(c.m,9);
}
float clamp(float f,float lo=-1,float hi=1) { return f<lo?lo:(f>hi?hi:f); }
V between(V a,V b)
{
    float d = dot(a,b);
    if (!(d < .999999f)) return identity();
    V axis = cross(a,b);
    float n = length(axis);
    if (!(n > .00001f)) return d<0 ? up() : identity();
    V q = scale(axis,__builtin_sqrtf(.5f-.5f*d)/n);
    return _mm_blend_ps(q.m,_mm_set1_ps(d>-1?__builtin_sqrtf(.5f+.5f*d):0),8);
}
V rotation(V axis,float half)
{
    V q = scale(axis,__builtin_sinf(half));
    return unitQ(_mm_blend_ps(q.m,_mm_set1_ps(__builtin_cosf(half)),8));
}
float decay(float x) { return 1/(1+x+.48f*x*x+.235f*x*x*x); }
float spring(float value,float& velocity,float target,float rate,float dt)
{
    float f = decay(dt*rate), error = value-target;
    float step = dt*(velocity+rate*error);
    velocity = f*(velocity-rate*step);
    return target+f*(error+step);
}
float slope(V plane,V p,float threshold)
{
    return y(plane)>threshold ? -dot(withY(plane,0),p)*recip(y(plane)) : 0;
}
void finitePoint(V a)
{
    __m128 mask = _mm_set1_ps(__builtin_inff());
    if (_mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(a.m,mask),mask))&7)
        __asm__ volatile("int $0x41");
}
}

// @func 0x00280b30
void sub_0280b30(Solver* s,int leg,const V& target)
{
    int hip = param<short>(s,0x100+10*leg);
    int knee = param<short>(s,0x102+10*leg);
    int ankle = param<short>(s,0x104+10*leg);
    auto chain = s->m_pChain;
    auto joint = sub_0a176b0(chain,hip);
    V origin = joint[0], orientation = joint[1];
    V middle = *sub_0a176b0(chain,knee);
    V end = *sub_0a176b0(chain,ankle);
    V upper = diff(middle,origin), lower = diff(end,middle), reach = diff(target,origin);
    float a = length(upper), b = length(lower), c = __builtin_fminf(length(reach),a+b);
    V pole = scale(UnkQ_Rotate(orientation.m,param<V>(s,0x80+16*leg).m),-1);
    V dir = unit(diff(end,origin));
    V axis = unit(__builtin_fabsf(dot(dir,pole))<.9f ? cross(dir,pole) : cross(unit(lower),unit(upper)));
    // Solve the largest angle first, then use the sine rule for the other two.
    int large = c>b && c>a ? 0 : (b>c && b>a ? 1 : 2);
    int second = large ? 0 : 1;
    float side[] = {c,b,a}, angle[3];
    float x = side[large], z = side[second], w = side[3-large-second];
    angle[large] = __builtin_acosf(clamp((w*w+z*z-x*x)*recip(2*w*z)));
    angle[second] = __builtin_asinf(__builtin_sinf(angle[large])*z*recip(x));
    angle[3-large-second] = 3.14159265f-angle[large]-angle[second];
    if (!(length(axis)>1.17549435e-38f)) return;
    float old = __builtin_acosf(clamp(-dot(unit(upper),unit(lower))));
    sub_0a189e0(chain,knee,rotation(axis,.5f*(angle[0]-old)),true);
    V adjusted = diff(*sub_0a176b0(chain,ankle),origin);
    sub_0a189e0(chain,hip,between(unit(adjusted),unit(reach)),true);
}

// @func 0x002816e0
void sub_02816e0(Solver* s,V& left,V& right)
{
    finitePoint(left);
    finitePoint(right);
    auto chain = s->m_pChain;
    V root = *sub_0a176b0(chain,0);
    finitePoint(root);
    V feet[] = {*sub_0a176b0(chain,s->m_pParams->m_104),*sub_0a176b0(chain,s->m_pParams->m_10e)};
    float h = y(root);
    state<float>(s,0x74) = y(feet[0]);
    state<float>(s,0x78) = y(feet[1]);
    state<float>(s,0x7c) = y(left);
    state<float>(s,0x80) = y(right);
    state<float>(s,0x84) = state<float>(s,0x60) = h;
    float target = h+s->sub_0281df0(__builtin_fminf(y(left)-y(feet[0]),y(right)-y(feet[1])));
    float move = h-state<float>(s,0x64), dt = state<float>(s,0x50);
    state<float>(s,0x64) = h;
    float& pos = state<float>(s,0x54);
    float& prev = state<float>(s,0x58);
    float& speed = state<float>(s,0x5c);
    pos += move;
    prev += move;
    float desired = dt>.0001f ? (target-prev)/dt : 0;
    speed = param<U8>(s,0x135) ? 0 : spring(speed,state<float>(s,0x6c),desired,10,dt);
    pos = spring(pos+speed*dt,state<float>(s,0x70),target,7,dt);
    prev = target;
    float delta = pos-h;
    if (!(__builtin_fabsf(delta)<1000000)) __asm__ volatile("int $0x41");
    state<float>(s,0x68) = delta;
    V plane = param<V>(s,0xa0);
    float l = y(left)+slope(plane,feet[0],.1f), r = y(right)+slope(plane,feet[1],.1f);
    float high = __builtin_fmaxf(l,r), low = __builtin_fminf(l,r);
    float weight = param<float>(s,4);
    V& higher = y(left)<y(right)?right:left;
    higher = withY(higher,y(higher)-weight*__builtin_fmaxf(0,.4f-(pos-high)));
    float lo = low+(pos-low)-h, hi = high+(pos-high)-h;
    s->sub_0281e10(&lo,&hi);
    V shift = scale(up(),weight*clamp(delta,lo,hi));
    sub_0a195a0(static_cast<Unk_JointChain*>(chain),shift,true);
    V moved = add(root,shift);
    for (int i=0;i<2;++i) {
        V& point = i?right:left;
        V span = diff(root,feet[i]);
        if (length(diff(moved,point))>length(span))
            point = withY(point,y(point)+weight*(y(diff(moved,span))-y(point)));
    }
}

// @func 0x00281450 sym=_ZN15Unk_LegIkSolver11sub_0281450ERK8Unk_Vec4S2_
void Unk_LegIkSolver::sub_0281450(const V& left,const V& right)
{
    V points[] = {left,right};
    sub_02816e0(this,points[0],points[1]);
    for (int i=0;i<2;++i) {
        int joint = i ? m_pParams->m_10e : m_pParams->m_104;
        V prev = sub_0a176b0(m_pChain,joint)[1];
        sub_0280b30(this,i,points[i]);
        V after = sub_0a176b0(m_pChain,joint)[1];
        sub_0a189e0(m_pChain,joint,unitQ(UnkQ_Mul(prev.m,UnkQ_Conj(after.m))),true);
    }
}

// @func 0x00281e30
V sub_0281e30(Solver* s,U32 i,const V& fallback,V& normal)
{
    V point = fallback;
    normal = up();
    if ((param<U32>(s,0x10+48*i)&3)==3) {
        point = param<V>(s,0x20+48*i);
        point = withY(point,y(point)+param<float>(s,0x78));
        normal = param<V>(s,0x30+48*i);
    }
    normal = unit(withY(normal,__builtin_fmaxf(y(normal),.6f)),up());
    return point;
}

// @func 0x00281f10
float sub_0281f10(Solver* s,U32 i,const V& p)
{
    if (param<U8>(s,0xb0+i)) return param<float>(s,0xc4+16*i);
    return slope(param<V>(s,0xa0),p,.1f);
}

// @func 0x00281f90
V sub_0281f90(Solver* s,U32 i,const V* foot,const V& ground,const V& normal,V& outNormal)
{
    V pos = foot[0], plane = param<V>(s,0xa0);
    float project = dot(normal,diff(ground,pos))*recip(__builtin_fmaxf(y(normal),.5f));
    float base = sub_0281f10(s,i,pos);
    float offset = base+y(plane)*param<float>(s,0x70+4*i);
    float height = y(pos)-(base+offset);
    V q = foot[1];
    float tilt = 2*(_mm_cvtss_f32(UnkV_Splat2(q.m))*y(q)-
                    _mm_cvtss_f32(UnkV_Splat3(q.m))*_mm_cvtss_f32(q.m));
    if (param<U8>(s,1+i)) tilt = -tilt;
    float weight = param<float>(s,4)*(1-clamp((tilt-.7f)/-.7f,0,1));
    float low = param<float>(s,0x12c);
    float blend = weight*clamp((height-low)/(param<float>(s,0x128)-low),0,1);
    V point = withY(pos,y(pos)+(y(pos)+project+offset-(base+offset))*blend);
    low = param<float>(s,0x124);
    float t = weight*clamp((height-low)/(param<float>(s,0x120)-low),0,1);
    float angle = __builtin_acosf(clamp(dot(plane,normal)));
    float denom = __builtin_sinf(angle);
    if (denom<1.17549435e-38f)
        outNormal = unit(add(scale(plane,1-t),scale(normal,t)),normal);
    else
        outNormal = unit(scale(add(scale(plane,__builtin_sinf((1-t)*angle)),
                                   scale(normal,__builtin_sinf(t*angle))),recip(denom)));
    return point;
}

// @func 0x002823c0
V sub_02823c0(Solver* s,U32 i,const V& target)
{
    V& n = state<V>(s,i*16);
    V& v = state<V>(s,i*16+0x20);
    float dt = state<float>(s,0x50);
    if (param<U8>(s,0x135)) n = target;
    else if (dt>0) {
        float f = decay(dt*20);
        V error = diff(n,target);
        V change = scale(add(v,scale(error,20)),dt);
        v = scale(diff(v,scale(change,20)),f);
        n = unit(add(target,scale(add(error,change),f)),target);
    }
    return n;
}

// @func 0x00282510
V sub_0282510(Solver* s,U32 i,const V& p)
{
    float base = slope(param<V>(s,0xa0),p,0);
    float target = y(p)-base;
    float& h = state<float>(s,0x40+i*4);
    h = clamp(h,__builtin_fminf(target-.3f,-.3f),__builtin_fmaxf(target+.3f,.3f));
    h = param<U8>(s,0x135) ? target :
        spring(h,state<float>(s,0x48+i*4),target,target>0?25:75,state<float>(s,0x50));
    return withY(p,base+h);
}

// @func 0x00282690
V sub_0282690(Solver*,const V& target,const V& plane)
{
    if (!(__builtin_acosf(clamp(dot(target,plane)))*57.29578f>35)) return target;
    V q = between(plane,target);
    float angle = __builtin_atan2f(length(q),_mm_cvtss_f32(UnkV_Splat3(q.m)));
    V limited = rotation(unit(q,_mm_setr_ps(1,0,0,0)),clamp(angle,-.30543262f,.30543262f));
    return unit(UnkQ_Rotate(limited.m,plane.m),target);
}

// @func 0x00283250
void sub_0283250(Solver* s,const V& left,const V& right,const V& ln,const V& rn)
{
    s->sub_0281450(left,right);
    V plane = param<V>(s,0xa0), t = _mm_set1_ps(param<float>(s,4));
    V l = sub_0282690(s,ln,plane), r = sub_0282690(s,rn,plane);
    V ql = sub_0cd19b0(identity(),between(plane,l),t);
    V qr = sub_0cd19b0(identity(),between(plane,r),t);
    sub_0a189e0(s->m_pChain,s->m_pParams->m_104,ql,true);
    sub_0a189e0(s->m_pChain,s->m_pParams->m_10e,qr,true);
}

// @func 0x00282a80 sym=_ZN23Unk_LegIkSolver_149b7e05SolveEv
void Unk_LegIkSolver_149b7e0::Solve()
{
    if (!m_pParams || !(m_pParams->m_10&1) || !(m_pParams->m_40&1)) return;
    V feet[2][2], ground[2], normal[2], points[2], adjusted[2];
    for (int i=0;i<2;++i) {
        auto joint = sub_0a176b0(m_pChain,i?m_pParams->m_10e:m_pParams->m_104);
        feet[i][0] = joint[0];
        feet[i][1] = joint[1];
        ground[i] = sub_0281e30(this,i,feet[i][0],normal[i]);
    }
    for (int i=0;i<2;++i) ground[i] = sub_0282510(this,i,ground[i]);
    for (int i=0;i<2;++i) normal[i] = sub_02823c0(this,i,normal[i]);
    for (int i=0;i<2;++i)
        points[i] = sub_0281f90(this,i,feet[i],ground[i],normal[i],adjusted[i]);
    sub_0283250(this,points[0],points[1],adjusted[0],adjusted[1]);
}
