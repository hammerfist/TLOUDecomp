// Original path absent. game/anim from string-content
// TU 316, 0x027ba40..0x027ca68, 26 pending functions. Reconstructed by pending9.
// INFERRED field roles, external prototypes and class layouts unless noted.
#include "unk/anim-gesture-snapshot.h"

struct Gesture316 {
    void** vt;
    I32 index;
    Unk_GestureDefHolder* (*lookup)(void*,I32);
    Unk_GestureAnimTrack tracks[2];
    alignas(16) U8 aim[64];
    Unk_Vec2 angles;
    alignas(16) U8 data[0x180];
    Unk_Vec4 previous;
    float target,weight,velocity;
    Cache315* cache() {return (Cache315*)data;}
};
static_assert(sizeof(Gesture316)==0x260,"gesture state");

// @func 0x0027ba40
void* sub_027ba40(I32 index,decltype(Gesture316::lookup) lookup) {
    auto p=new Gesture316;
    p->vt=vt_149b4f0+2;
    p->index=index;
    p->lookup=lookup;
    sub_027da30(p->aim);
    p->angles=sub_0c754c0(0,0);
    sub_027b5d0(p->cache());
    p->target=p->weight=1;
    p->velocity=0;
    return p;
}

// @func 0x0027bb20
void sub_027bb20(Gesture316*) {}

// @func 0x0027bb30
void sub_027bb30(Gesture316* p) {operator delete(p);}

// @func 0x0027bb40
void sub_027bb40(Gesture316*) {}

// @func 0x0027bb50
void sub_027bb50(Gesture316*) {}

// @func 0x0027bb60
void sub_027bb60(Gesture316*) {}

// @func 0x0027bb70
bool sub_027bb70(Gesture316*) {return false;}

// @func 0x0027bb80
bool sub_027bb80(Gesture316*) {return false;}

// @func 0x0027bb90
bool sub_027bb90(Gesture316*) {return false;}

// @func 0x0027bba0
bool sub_027bba0(Gesture316*) {return false;}

// @func 0x0027bbb0
void sub_027bbb0(Gesture316* p) {sub_027e8f0(p->aim);}

// @func 0x0027bbc0
void sub_027bbc0(Gesture316* p,const U32* ids) {
    for (int i=0;i<2;++i) {
        auto& t=p->tracks[i];
        if (t.m_track.a!=ids[i]) {
            t.m_track.Set(ids[i]);
            t.m_20=0;
        }
    }
}

// @func 0x0027bc50
void sub_027bc50(Gesture316* p,float weight) {p->target=weight;}

// @func 0x0027bc60
U32 sub_027bc60(Gesture316* p,void* control) {return p->weight<.0001f?0:vf<U32>(p,0x70,control);}

// @func 0x0027bc80
U32 sub_027bc80(Gesture316*) {return 0;}
static const Unk_AnimStateInstance* current316(void* control) {
    auto layer=(Unk_AnimStateLayer*)sub_09fade0(control);
    return layer?sub_09fbd30(layer):nullptr;
}
static U32 key316(const Unk_AnimStateInstance* inst) {return at<U32>((void*)inst,0x164);}

// @func 0x0027bc90
U32 sub_027bc90(Gesture316* p,void* control) {
    auto current=current316(control);
    return current?sub_027b920(p->cache(),key316(current)):0;
}

// @func 0x0027bce0
bool sub_027bce0(Gesture316* p,const Unk_Vec4& target,NdGameObject* owner) {
    auto control=sub_07dcc00(owner);
    if (!control) return false;
    auto id=vf<U32>(p,0x60,control);
    auto def=id?sub_027ec80(id):nullptr;
    return def && sub_027e940(owner,def,target);
}

// @func 0x0027bd50
float sub_027bd50(Gesture316*) {return -1;}

// @func 0x0027bd60
bool sub_027bd60(Gesture316*) {return false;}

// @func 0x0027bd70
I32 sub_027bd70(Gesture316*) {return -1;}

// @func 0x0027bd80
float sub_027bd80(Gesture316*) {return 0;}

// @func 0x0027c690
U32 sub_027c690(Gesture316* p,void* control) {return vf<U32>(p,0x60,control);}

// @func 0x0027c6a0
void sub_027c6a0(Gesture316* p,void* control,NdGameObject* owner,const Unk_GestureDef* def) {
    bool enabled=false;
    if (def) {
        auto kind=at<U32>((void*)def,0x80);
        if (kind==0xe83a8507 || kind==0xa399fa92) enabled=vf<U32>(p,0x70,control)!=0;
    }
    if (auto layer=sub_09fad80(control)) if (auto inst=sub_09fbd30(layer))
        if (inst->sub_09b6a20()==0x19e54575) enabled=true;
    float target=enabled?p->target:0;
    if (at<U32>(owner,0x30)==0x14b9c02) {
        float dt=at<float>(at<void*>(owner,0xb0),0x18);
        float x=dt*5;
        float decay=1.f/(1+x+x*(x*.48f)+x*(x*(x*.235f)));
        float delta=p->weight-target;
        float step=dt*(p->velocity+5*delta);
        p->velocity=decay*(p->velocity-step*5);
        p->weight=target+decay*(delta+step);
    } else p->weight=target;
    if (auto data=sub_09fa7b0(control)) at<float>(data,0x34)=g_15761d0[0x258]?0:p->weight;
}

// @func 0x0027bd90
void sub_027bd90(Gesture316* p,void* control,NdGameObject* owner) {
    auto layer=sub_09fad80(control);
    if (!layer) return;
    sub_027b680(p->cache(),layer);
    auto loc=at<BoundFrame>(owner,0xd0).GetLocatorWs();
    p->previous.m=_mm_loadu_ps((float*)&loc.m_rot);
    for (auto& t:p->tracks) t=sub_027ecc0(t.m_track,control);
    auto id=p->tracks[0].m_20;
    if (!sub_027ec80(id)) {
        id=p->tracks[1].m_20;
        if (!sub_027ec80(id)) id=0;
    }
    auto def=sub_027ec80(id);
    if (g_15761d0[0x259]) {
        sub_0c84610(2);
        auto name=vf<const char*>(owner,0x30);
        vf<U32>(p,0x60,control);
        sub_0c84640("%-18s - dominant: %-40s %-10s actual: %-40s\n",name,"",def?"":"INVALID","");
    }
    if (def) *p->lookup(control,p->index)=*def;
    sub_027c6a0(p,control,owner,def);
    if (!vf<U32>(p,0x70,control)) {
        auto inst=sub_09fbd30(layer);
        if (inst && inst->sub_09b6a20()==0x19e54575) sub_027e8c0(p->aim,sub_0c754c0(0,45));
        else vf<void>(p,0x48);
    }
}
static Unk_Vec4 vector316(__m128 v) {Unk_Vec4 r; r.m=v; return r;}
static Unk_Vec4 identity316() {return vector316(_mm_setr_ps(0,0,0,1));}
static Unk_Vec4 rot316(const Locator& loc) {return vector316(_mm_loadu_ps((const float*)&loc.m_rot));}
static Unk_Vec4 mul316(Unk_Vec4 a,Unk_Vec4 b) {
    auto x=a.m,y=b.m,n=_mm_setzero_ps()-x;
    auto i=_mm_shuffle_ps(x,n,0x1b);
    auto j=_mm_blend_ps(n,x,9);
    auto k=_mm_blend_ps(n,x,10);
    auto q=x*_mm_shuffle_ps(y,y,255)+i*_mm_shuffle_ps(y,y,0);
    q+=_mm_shuffle_ps(j,j,0x4e)*_mm_shuffle_ps(y,y,0x55);
    q+=_mm_shuffle_ps(k,k,0xb1)*_mm_shuffle_ps(y,y,0xaa);
    return vector316(q);
}
static __m128 cycle316(__m128 v) {return _mm_shuffle_ps(v,v,9);}
static __m128 inverse316(__m128 q,__m128 v) {
    auto a=v*cycle316(q)-q*cycle316(v);
    auto b=cycle316(a);
    auto c=cycle316(cycle316(q*a)-q*cycle316(b));
    auto d=_mm_shuffle_ps(q,q,255)*b+c;
    return v+(d+d);
}

static Unk_Vec4 conjugate316(Unk_Vec4 q) {
    q.m=_mm_xor_ps(q.m,_mm_setr_ps(-0.f,-0.f,-0.f,0));
    return q;
}

// @func 0x0027c820
Unk_Vec2 sub_027c820(Gesture316*,void* aim,const Unk_GestureDef* def,NdGameObject* owner,const Unk_GestureAim* input,float weight) {
    auto layer=(Unk_AnimStateLayer*)sub_09fade0(sub_07dcc00(owner));
    alignas(16) U8 provider[32];
    if (at<U32>((void*)def,0x80)==0xe83a8507) sub_027d690(provider,(Process*)owner);
    else sub_027d4f0(provider,(Process*)owner);
    struct Target {Unk_Vec4 point;float scale;};
    auto target=vf<Target>(provider,0);
    float dt=at<float>(at<void*>(owner,0xb0),0x18);
    auto loc=at<BoundFrame>(owner,0xd0).GetLocatorWs();
    auto info=(const Unk_GestureTargetInfo*)def;
    auto dir=sub_027ee60(info,(Process*)owner,&loc,input);
    auto joint=sub_027f220(info,layer);
    auto delta=vector316(inverse316(rot316(loc).m,target.point.m-loc.m_pos.m)-sub_027f2c0(info,owner).m);
    auto limits=GetGestureAngleLimits(def);
    float turn=sub_0bebb00(at<Unk_TypeRecord*>(owner,0x38),0xa5a63e9b)?at<float>(owner,0x2af0):0;
    return sub_027da90(aim,&delta,dir.m_valid?&dir.m_dir:nullptr,&limits,joint.m_valid?&joint.m_loc:nullptr,
        &loc,false,dt,target.scale,at<float>((void*)def,0x84),turn,weight);
}

// @func 0x0027bfa0
void sub_027bfa0(Gesture316* p,Unk_AnimStateInstance* inst,NdGameObject* owner,const Unk_GestureAim* input) {
    if (g_15dee08[0x32]) return;
    auto snap=&at<Unk_AnimStateSnapshot>(inst,0x90);
    auto hit=sub_027f870(snap);
    if (!hit.m_pNode) return;
    auto cache=p->cache();
    U32 key=key316(inst);
    if (!sub_027b920(cache,key)) {
        Unk_GestureQuery query={hit.m_pNode,0};
        if (auto id=sub_027f6f0(&query,snap)) sub_027b760(cache,key,id);
    }
    U32 id=sub_027b920(cache,key316(inst));
    auto control=sub_07dcc00(owner);
    bool current=control && current316(control)==inst;
    auto def=sub_027ec80(id);
    if (!def) {
        if (current) sub_027da60(p->aim);
        return;
    }
    auto joint=sub_027f190((const Unk_GestureTargetInfo*)def,inst);
    Unk_Vec2 angles;
    if (current) {
        angles=sub_027c820(p,p->aim,def,owner,input,hit.m_blend);
        p->angles=angles;
    } else {
        auto old=sub_027b970(cache,key316(inst));
        if (old.valid) {
            Vector315 saved;
            sub_027b9d0(&saved,cache,key316(inst));
            auto jointChange=identity316();
            if (saved.valid && joint.m_valid) jointChange=mul316(conjugate316(saved.value),rot316(joint.m_loc));
            auto frame=at<BoundFrame>(owner,0xd0).GetLocatorWs();
            auto change=mul316(mul316(conjugate316(p->previous),rot316(frame)),jointChange);
            auto limits=GetGestureAngleLimits(def);
            Unk_Vec2 from={old.value.x,old.value.y};
            auto dir=vector316(inverse316(change.m,sub_0c755d0(from).m));
            angles=sub_0277b30({limits.m_00,limits.m_04,limits.m_08,limits.m_0c},from,sub_0c754e0(dir));
        } else {
            auto ctrl=sub_07dcc00(owner);
            auto active=ctrl?current316(ctrl):nullptr;
            if (!active) return;
            auto pair=sub_027b970(cache,key316(active));
            angles=pair.valid?Unk_Vec2{pair.value.x,pair.value.y}:p->angles;
        }
    }
    sub_027b860(cache,key316(inst),{angles.x,angles.y});
    if (joint.m_valid) sub_027b8c0(cache,key316(inst),rot316(joint.m_loc));
    auto output=p->lookup(sub_07dcc00(owner),p->index);
    U8 saved[0x88];
    memcpy(saved,output,sizeof(saved));
    *output=*def;
    if (at<U8>(inst,0x12c)&1) angles.x=-angles.x;
    *(Unk_GestureVec2*)output=Unk_GestureVec2{angles.x,angles.y};
    snap->sub_09cfaa0((const Unk_AnimStateDesc*)sub_09fa790(sub_07dcc00(owner)));
    memcpy(output,saved,sizeof(saved));
}
