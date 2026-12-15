// Original path absent. game/anim from neighbour-interpolation
// TU 323, 0x027da30..0x027eb1b, 10 pending functions. Reconstructed by pending9.
// INFERRED field roles, external prototypes and class layouts unless noted.
#include "unk/anim-gesture-aim.h"

struct Aim323 {
    U8 snap;
    bool resetFrame;
    Unk_Vec4 previous;
    Unk_Vec2 angles,velocity;
    Unk_Vec4 correction;
};
struct Damped323 {Unk_Vec2 angles,velocity;};
static Unk_Vec4 vector323(__m128 v) {Unk_Vec4 r; r.m=v; return r;}
static Unk_Vec4 identity323() {return vector323(_mm_setr_ps(0,0,0,1));}
static Unk_Vec4 rot323(const Locator& loc) {return vector323(_mm_loadu_ps((const float*)&loc.m_rot));}
static Unk_Vec4 mul323(Unk_Vec4 a,Unk_Vec4 b) {
    auto x=a.m,y=b.m,n=_mm_setzero_ps()-x;
    auto i=_mm_shuffle_ps(x,n,0x1b);
    auto j=_mm_blend_ps(n,x,9);
    auto k=_mm_blend_ps(n,x,10);
    auto q=x*_mm_shuffle_ps(y,y,255)+i*_mm_shuffle_ps(y,y,0);
    q+=_mm_shuffle_ps(j,j,0x4e)*_mm_shuffle_ps(y,y,0x55);
    q+=_mm_shuffle_ps(k,k,0xb1)*_mm_shuffle_ps(y,y,0xaa);
    return vector323(q);
}
static __m128 cycle323(__m128 v) {return _mm_shuffle_ps(v,v,9);}
static __m128 inverse323(__m128 q,__m128 v) {
    auto a=v*cycle323(q)-q*cycle323(v);
    auto b=cycle323(a);
    auto c=cycle323(cycle323(q*a)-q*cycle323(b));
    auto d=_mm_shuffle_ps(q,q,255)*b+c;
    return v+(d+d);
}
static __m128 rotate323(__m128 q,__m128 v) {
    __m128 a=cycle323(v)*q-v*cycle323(q);
    __m128 b=cycle323(a);
    __m128 c=cycle323(cycle323(b)*q-cycle323(q*a));
    __m128 d=_mm_shuffle_ps(q,q,255)*b+c;
    return v+(d+d);
}
static void reset323(Aim323& s) {
    s.correction=identity323();
    s.velocity={0,0};
    s.snap=s.resetFrame=true;
}

// @func 0x0027da30
void sub_027da30(void* p) {reset323(*(Aim323*)p);}

// @func 0x0027da60
void sub_027da60(void* p) {reset323(*(Aim323*)p);}

// @func 0x0027e8a0
void sub_027e8a0(void* p) {
    auto& s=*(Aim323*)p;
    s.correction=identity323();
    s.velocity={0,0};
}

// @func 0x0027e8c0
void sub_027e8c0(void* p,const Unk_Vec2& angles) {
    auto& s=*(Aim323*)p;
    reset323(s);
    s.snap=false;
    s.angles=angles;
}

// @func 0x0027e8f0
void sub_027e8f0(void* p) {sub_027e8c0(p,sub_0c754c0(0,0));}

// @func 0x0027e430
Unk_Vec2 sub_027e430(Aim323* s,const Unk_Vec2& a,float margin,float turn) {
    if (a.x>180-margin || a.x<margin-180) {
        float direction=fabsf(s->velocity.x)>20?s->velocity.x:s->angles.x;
        if (fabsf(turn)>25) direction=-turn;
        if (direction*a.x<0) return sub_0c754c0(direction>0?180:-180,a.y);
    }
    return a;
}

// @func 0x0027e4e0
Damped323 sub_027e4e0(Aim323* s,const Unk_Vec2& dest,float dt,float speed) {
    if (s->snap) return {dest,s->velocity};
    float x=dt*speed;
    float decay=1.f/(1+x+x*(x*.48f)+x*(x*(x*.235f)));
    auto velocity=s->velocity;
    auto damp=[&](float start,float end,float& v) {
        float diff=start-end;
        float step=dt*(v+diff*speed);
        v=(v-step*speed)*decay;
        return end+(diff+step)*decay;
    };
    float yaw=damp(s->angles.x,dest.x,velocity.x);
    float pitch=damp(s->angles.y,dest.y,velocity.y);
    return {sub_0c754c0(yaw,pitch),velocity};
}
static float inv323(float len2) {
    float x=_mm_cvtss_f32(_mm_rsqrt_ss(_mm_set_ss(len2)));
    return x+(x*.5f)*(1-x*x*len2);
}

// @func 0x0027e5b0
Unk_Vec4 sub_027e5b0(Aim323* s,const Unk_Vec4& from,const Unk_Vec4& to,float dt,float limit) {
    float t=dt*at<float>(g_15761d0,0x254);
    t=t<0?0:t>1?1:t;
    auto a=vector323(_mm_blend_ps(from.m,_mm_setzero_ps(),8));
    auto b=vector323(_mm_blend_ps(to.m,_mm_setzero_ps(),8));
    auto delta=sub_0cd1ad0(a,b);
    auto q=mul323(s->correction,sub_0cd19b0(identity323(),delta,vector323(_mm_set1_ps(t))));
    auto v=(float*)&q;
    float length2=v[0]*v[0]+v[1]*v[1]+v[2]*v[2];
    float inv=inv323(length2);
    float angle=2*atan2f(length2>=1.17549435e-38f?length2*inv:0,v[3]);
    if (limit>.785398185f) limit=.785398185f;
    angle=(angle>limit?limit:angle< -limit?-limit:angle)*.5f;
    auto axis=length2>1.e-30f?q.m*_mm_set1_ps(inv):_mm_set_ss(1);
    auto out=_mm_blend_ps(axis*_mm_set1_ps(sinf(angle)),_mm_set1_ps(cosf(angle)),8);
    auto sq=out*out;
    auto pairs=sq+_mm_shuffle_ps(sq,sq,0x39);
    float norm=_mm_cvtss_f32(pairs+_mm_shuffle_ps(pairs,pairs,0x4e));
    return vector323(out*_mm_set1_ps(inv323(norm)));
}
static Bounds312 bounds323(const Unk_GestureAngleLimits& b) {return {b.m_00,b.m_04,b.m_08,b.m_0c};}

// @func 0x0027da90
Unk_Vec2 sub_027da90(void* p,const Unk_Vec4* delta,const Unk_Vec4* ref,const Unk_GestureAngleLimits* limits,
        const Locator* joint,const Locator* owner,bool debug,float dt,float speed,float margin,float turn,float weight) {
    auto s=(Aim323*)p;
    auto b=bounds323(*limits);
    auto q=joint?rot323(*joint):identity323();
    auto raw=sub_0c754e0(vector323(inverse323(q.m,delta->m)));
    auto target=sub_02779a0(b,sub_027e430(s,raw,margin,turn));
    auto smooth=sub_027e4e0(s,target,dt,speed);
    auto frame=mul323(rot323(*owner),q);
    auto change=identity323();
    if (!s->resetFrame) {
        auto prev=s->previous;
        prev.m=_mm_xor_ps(prev.m,_mm_setr_ps(-0.f,-0.f,-0.f,0));
        change=mul323(prev,frame);
    }
    auto dir=sub_0c755d0(smooth.angles);
    auto transformed=sub_0c754e0(vector323(inverse323(change.m,dir.m)));
    auto local=sub_0277b30(b,smooth.angles,transformed);
    auto base=sub_0c755d0(local);
    auto correction=weight<.8f?identity323():s->correction;
    auto result=local;
    if (ref) {
        if (weight>=.8f) {
            float a=b.top-local.y,c=local.y-b.bottom;
            float maxAngle=(a<c?a:c)*.0174532924f*.75f;
            correction=sub_027e5b0(s,*ref,vector323(rotate323(q.m,base.m)),dt,maxAngle);
        }
        auto corrected=sub_0c754e0(vector323(rotate323(correction.m,base.m)));
        result=sub_0277b30(b,local,corrected);
    }
    if (g_15761d0[0x253] && debug) {
        sub_0c755d0(local);
        if (ref) sub_0c755d0(result);
    }
    s->snap=s->resetFrame=false;
    s->previous=frame;
    s->angles=local;
    s->velocity=smooth.velocity;
    s->correction=correction;
    return result;
}

// @func 0x0027e940
bool sub_027e940(NdGameObject* owner,const Unk_GestureDef* def,const Unk_Vec4& target) {
    auto loc=at<BoundFrame>(owner,0xd0).GetLocatorWs();
    auto info=(const Unk_GestureTargetInfo*)def;
    auto delta=inverse323(rot323(loc).m,target.m-loc.m_pos.m)-sub_027f2c0(info,owner).m;
    auto q=identity323();
    if (auto control=sub_07dcc00(owner)) if (auto layer=sub_09fade0(control)) {
        auto joint=sub_027f220(info,(Unk_AnimStateLayer*)layer);
        if (joint.m_valid) q=rot323(joint.m_loc);
    }
    auto bounds=bounds323(GetGestureAngleLimits(def));
    return sub_0277e70(bounds,sub_0c754e0(vector323(inverse323(q.m,delta))));
}
