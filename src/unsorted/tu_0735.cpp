// TU 735, 0x07386f0..0x0738f87, 12 functions.
// No source path string. Module inferred from neighbouring camera TUs.
#include "unk/camera-recon.h"
using namespace Unk_Cam;

// @func 0x007386f0
Unk_Vec2f sub_07386f0(const Spring* s)
{
    return {s->change*s->dir.x,s->change*s->dir.y};
}

// @func 0x00738700
void sub_0738700(Spring* s,Unk_Vec2f v,float speed)
{
    float l=length2(v);
    float m=l>0 ? 1/l : 1;
    s->dir={v.x*m,v.y*m};
    s->x=s->change=0;
    s->speed=speed;
    s->velocity=l;
}

// @func 0x00738760
void sub_0738760(Spring* s,float dt)
{
    float x=s->x;
    float d=s->speed*dt;
    float damp=1/(1+d+d*(0.48f*d)+d*(d*(0.235f*d)));
    float move=(s->velocity+x*s->speed)*dt;
    s->velocity=(s->velocity-s->speed*move)*damp;
    s->x=(x+move)*damp+0.0f;
    s->change=s->x-x;
}

// @func 0x007387f0
bool sub_07387f0(const Spring* s) { return s->x<0.01f && s->velocity<0.01f; }

// @func 0x00738810
Unk_Vec2f sub_0738810(const Spring* s) { return {s->x*s->dir.x,s->x*s->dir.y}; }

// @func 0x00738820
void sub_0738820(Spring* s,float factor)
{
    s->x*=factor;
    s->change*=factor;
    s->velocity=0;
}

// @func 0x00738840
void Unk_1639e60::sub_0738840() { ((Springs*)this)->count=0; }

// @func 0x00738850
void Unk_1639e60::sub_0738850()
{
    auto& p=*(Springs*)this;
    float dt=GetProcessDeltaTime();
    auto old=p.pos;
    p.delta=p.pos={0,0};
    for (int i=0;i<p.count;++i) {
        auto* s=p.items+i;
        sub_0738760(s,dt);
        auto d=sub_07386f0(s);
        p.delta.x+=d.x;
        p.delta.y+=d.y;
        auto v=sub_0738810(s);
        p.pos.x+=v.x;
        p.pos.y+=v.y;
        if (sub_07387f0(s)) {
            *s=p.items[--p.count];
            --i;
        }
    }
    float len=length2(p.pos);
    if (len>p.limit) {
        float factor=p.limit/len;
        p.pos.x*=factor;
        p.pos.y*=factor;
        p.delta={p.pos.x-old.x,p.pos.y-old.y};
        for (int i=0;i<p.count;++i) sub_0738820(p.items+i,factor);
    }
    float mag=length2(p.pos);
    if (mag>p.peak) p.peak=mag;
}

// @func 0x00738aa0
Locator Unk_1639e60::sub_0738aa0(Locator loc,float blend,bool flag)
{
    if (flag) {
        auto v=((Springs*)this)->pos;
        float roll=v.x*0.0174532925f*(-0.5f)*blend;
        auto pitch=halfAngle(X(),v.y*blend*0.0174532925f*0.5f);
        auto yaw=halfAngle(Y(),v.x*blend*0.0174532925f*0.5f);
        auto rot=UnkQ_Mul(UnkQ_Mul(pitch,yaw),halfAngle(Z(),roll*0.5f));
        loc.m_rot=UnkQ_Mul(loc.m_rot.m,rot);
    }
    return loc;
}

// @func 0x00738e40
float sub_0738e40(const Unk_1639e60* p)
{
    return ((const Springs*)p)->pos.x*0.0174532925f*(-0.5f);
}

// @func 0x00738e60
void Unk_1639e60::sub_0738e60(Unk_Vec2f v,float a,float b)
{
    auto& p=*(Springs*)this;
    if (p.count<16) sub_0738700(&p.items[p.count++],v,a);
    p.limit=b;
}

// @func 0x00738ee0
Unk_1639e60::Unk_1639e60()
{
    auto& p=*(Springs*)this;
    for (auto& s:p.items) s.velocity=0;
    p.count=0;
    p.limit=__FLT_MAX__;
    p.peak=0;
}
