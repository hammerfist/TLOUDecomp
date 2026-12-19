// Original path absent. game/anim from string-content
// TU 313, 0x0277eb0..0x02794ea, 28 pending functions. Reconstructed by pending9.
// INFERRED field roles, external prototypes and class layouts unless noted.
#include "unk/anim-gesture-layers.h"

struct Params313 {
    Unk_SsGroupInstance* group;
    I32 index;
    U32 kind;
    Process* target;
    I32 priority;
    bool mirror,loop;
    U16 flags;
    float duration,phase,fadeIn,fadeOut,stop;
    U32 field34;
    U8* status;
};
struct Blend313 {
    float value,target,remaining;
    void update(float dt) {
        if (remaining>0) {
            float t=dt/remaining;
            value+=(t<1?t:1)*(target-value);
            remaining-=dt;
        } else value=target;
    }
};
// Result of starting a gesture, one byte returned by value (never extended to 32 bits) [V 0x278268].
// Bit 0: started; 4: a gesture of higher priority plays.
struct Status313 { U8 m_bits; };
using Lookup313=Unk_GestureDefHolder* (*)(void*,I32);
struct Gesture313 {
    void** vt;
    bool starting;
    I32 index;
    Lookup313 lookup;
    U32 id,last;
    Unk_GestureAnimTrack track;
    float remaining;
    Params313 args;
    alignas(16) U8 provider[32];
    U8 aim[64];
    Unk_SsAction action;
    Blend313 first,second;
    U32 layerId(bool additive) {
        const U32 base=index;   // read before the name is hashed [V 0x278404]
        return sub_0be8750(sub_0be8610(0xa8616ceb,additive?"additive-":"partial-",true),base,true);
    }
    void finish() {
        if (at<U8>(this,0x114)&2) sub_076ec60(&action);
    }
    void bind(Params313* params) {
        Unk_SsAction* bound=&action;
        if (at<U8>(this,0x114)&2) sub_076ec60(bound);
        if (params && params->group) {
            auto h=sub_07747a0(params->group);
            sub_076ea40(bound,h.m_pRec,h.m_id,params->index);
        }
    }
};
static_assert(sizeof(Gesture313)==0x130,"gesture layers");
static Params313 defaults313() {return {nullptr,0,0,nullptr,3,false,false,0,-1,0,-1,-1,-1,0,nullptr};}

// @func 0x00277eb0
void* sub_0277eb0(I32 index,Lookup313 lookup) {
    auto p=new Gesture313;
    p->vt=vt_149b310+2;
    p->starting=false;
    p->index=index;
    p->lookup=lookup;
    p->id=p->last=0;
    p->args=defaults313();
    sub_027da30(p->aim);
    sub_076e9c0(&p->action);
    Unk_Vec4 point;
    point.m=_mm_setzero_ps();
    sub_027d3e0(p->provider,point);
    p->first=p->second={0,0,-1};
    return p;
}

// @func 0x00277fc0
void sub_0277fc0(Gesture313*) {}

// @func 0x00277fd0
void sub_0277fd0(Gesture313* p) {operator delete(p);}

// @func 0x00277fe0
void sub_0277fe0(Gesture313*) {}

// @func 0x00277ff0
void sub_0277ff0(Gesture313* p,void* control) {
    for (int i=0;i<2;++i) {
        Unk_AnimStateLayerParams arg;
        sub_09f8590(&arg);
        arg.m_mode=i+1;
        arg.m_priority=44+2*p->index+i;
        arg.m_08=1;
        arg.m_0c=2;
        arg.m_10=64ull+(32768ull<<32);
        arg.m_28=arg.m_2c=0;
        arg.m_2e[0]=arg.m_2e[1]=arg.m_2e[2]=arg.m_2e[3]=arg.m_2e[4]=arg.m_2e[5]=0;
        arg.m_2e[6]=1;
        sub_09f8b50(control,p->layerId(i),&arg);
    }
}

// @func 0x002780f0
void sub_02780f0(Gesture313* p,void* control) {
    for (int i=0;i<2;++i) {
        auto layer=sub_09f9f40(control,p->layerId(i));
        sub_09f5120(layer, 0, 0, 1);
        if (!(at<U8>(control,0x288)&1)) {
            at<void*>(layer,0x520)=g_1512c00;
            at<void*>(layer,0x528)=g_1512c10;
        }
    }
}

// @func 0x00278370
void sub_0278370(Gesture313*) {}

// @func 0x00278380
void sub_0278380(Gesture313*) {}

// @func 0x00278390
void sub_0278390(Gesture313*) {}

// @func 0x002783a0
U32 sub_02783a0(Gesture313* p) {return p->id;}

// @func 0x002783b0
U32 sub_02783b0(Gesture313* p) {return p->track.m_track.a;}

// @func 0x002783c0
U32 sub_02783c0(Gesture313*) {return 0;}

// @func 0x002783d0
U32 sub_02783d0(Gesture313*) {return 0;}

// @func 0x002783e0
float sub_02783e0(Gesture313* p,void* control) {
    if (!vf<U32>(p,0x60)) return -1;
    auto def=sub_027ec80(p->id);
    if (!def) return -1;
    if (auto layer=sub_09fabc0(control,p->layerId(def->m_entries[0].m_animA==0x298449e7)))
        if (auto inst=sub_09fbd30(layer)) return inst->sub_09e2e50();
    return -1;
}

// @func 0x00278480
bool sub_0278480(Gesture313* p,I32 priority) {return !p->id || p->args.priority<priority;}

// @func 0x00278490
I32 sub_0278490(Gesture313* p) {return p->id?p->args.priority:-1;}

// @func 0x002784a0
float sub_02784a0(Gesture313* p,U32 id) {
    // Q14: source test order picked so the emitted order (0xe14bb062 first) matches [V 0x2784a0].
    if (id==0x5b3c7c02) {
        float t=p->first.value;
        return t*(t*(3-2*t));
    }
    if (id==0xe14bb062) return p->second.value;
    return 0;
}

// @func 0x00278900
void sub_0278900(Gesture313*) {}

// @func 0x00278910
// The field is chosen by address and loaded once [V 0x278916: add rdi, 0x18; mov eax, [rdi]].
U32 sub_0278910(Gesture313* p) {return *(p->id?&p->id:&p->last);}

// @func 0x00278fe0
bool sub_0278fe0(Gesture313* p,void* control,bool instant,Params313* args) {
    auto a=sub_09fa100(control,p->layerId(false));
    auto b=sub_09fa100(control,p->layerId(true));
    float fade=0;
    if (!instant) {
        if (args && args->stop>=0) fade=args->stop;
        else fade=p->id?p->args.fadeOut:.5f;
    }
    p->track.m_track.Set(0);
    auto track=sub_027ecc0(p->track.m_track,control);
    p->track.m_track=track.m_track;
    p->track.m_20=track.m_20;
    p->id=0;
    sub_09f5120((AnimLayer*)a, 0, fade, 2);
    sub_09f5120((AnimLayer*)b, 0, fade, 2);
    p->first.target=0;
    p->first.remaining=1.5f;
    p->second.target=0;
    p->second.remaining=fade;
    return true;
}

// @func 0x00278350
// The result of sub_0278fe0 is not used (a plain jump, not the constant it always returns) [V 0x278358].
void sub_0278350(Gesture313* p,void* control,Params313* args) {sub_0278fe0(p,control,false,args);}

// @func 0x00278360
void sub_0278360(Gesture313* p,void* control) {sub_0278fe0(p,control,true,nullptr);}
static bool room313(const Unk_AnimStateLayer* layer) {
    auto mask=at<U64>((void*)layer,0x4d0);
    auto free=(mask+1)&~mask;
    return free && U32(__builtin_ctzll(free))<at<U32>((void*)layer,0x4d8);
}

// @func 0x00279190
bool sub_0279190(Gesture313* p,void* control,bool* loop,bool* hold) {
    auto a=sub_09fabc0(control,p->layerId(false));
    auto b=sub_09fabc0(control,p->layerId(true));
    if (!a || !b) return false;
    if (!vf<U32>(p,0x60,control)) return sub_09c6e50((const AnimLayer*)a)>0 || sub_09c6e50((const AnimLayer*)b)>0;
    auto def=sub_027ec80(p->id);
    if (!def || p->remaining==0) return true;
    if (hold && at<U8>((void*)def,0x94)) *hold=true;
    if (loop && p->args.loop) *loop=true;
    if (!room313(a) || !room313(b)) return false;
    auto inst=sub_09fbd30(def->m_entries[0].m_animA==0x298449e7?b:a);
    if (!inst) return false;
    float phase=inst->sub_09e2e50();
    float length=inst->sub_09b6c90();
    float out=at<float>((void*)def,0x8c);
    float threshold=1;
    if (out>0 && !p->args.loop) threshold-=out/(length>.001f?length:.001f);
    return phase+.00001f>=threshold;
}

// @func 0x002793e0
void sub_02793e0(Gesture313* p,void* control,float phase) {
    if (!vf<U32>(p,0x60)) return;
    auto def=sub_027ec80(p->id);
    if (!def) return;
    auto set=[&](bool additive,U32 id) {
        if (id!=0x298449e7) if (auto layer=sub_09fa100(control,p->layerId(additive)))
            if (auto inst=sub_09fbd50(layer)) sub_09e2e60(inst,phase);
    };
    const U32 additiveAnim=def->m_entries[0].m_animB;   // read before the calls [V 0x279419]
    set(false,def->m_entries[0].m_animA);
    set(true,additiveAnim);
}


// @func 0x00278930 sym=_Z11sub_0278930P10Gesture313jP9Params313Pv
Status313 sub_0278930(Gesture313* p,U32 id,Params313* params,void* control) {
    auto partial=sub_09fa100(control,p->layerId(false));
    auto additive=sub_09fa100(control,p->layerId(true));
    I32 priority=params?params->priority:3;
    if (!room313(partial) || !room313(additive)) return {0};
    if (p->id && p->args.priority>priority) return {4};
    auto track=p->track;
    track.m_track.Set(id);
    track=sub_027ecc0(track.m_track,control);
    if (!track.m_20) return {0};
    auto def=sub_027ec80(track.m_20);
    if (!def) return {0};
    p->track=track;
    p->id=track.m_20;
    auto& args=p->args;
    args=params?*params:defaults313();
    p->remaining=args.duration;
    if (args.fadeIn<0) args.fadeIn=at<float>((void*)def,0x88);
    if (args.fadeOut<0) args.fadeOut=at<float>((void*)def,0x8c);
    if (at<U8>((void*)def,0x7d)) args.loop=true;
    p->last=p->id;
    auto holder=p->lookup(control,p->index);
    *holder=*def;
    at<bool>(holder,0x84)=args.mirror;
    auto start=[&](Unk_AnimStateLayer* layer,U32 clip,const char* suffix) {
        if (clip==0x298449e7) {
            sub_09f5120((AnimLayer*)layer, 0, .5f, 2);
            return;
        }
        sub_09f5120((AnimLayer*)layer, 1, args.fadeIn, 2);
        const char* shape=def->m_kind==3?"1x3":def->m_kind==5?"1x5":"3x3";
        auto key=sub_0be8610(0xc08f194d,shape,true);
        key=sub_0be8750(sub_0be8610(key,suffix,true),p->index,true);
        Unk_AnimFadeParams fade;
        fade.m_a0=args.phase;
        fade.m_a4=args.fadeIn;
        fade.m_a8=.2f;
        fade.m_c8=2;
        fade.m_mode=fade.m_c9_2=fade.m_c9_3=fade.m_c9_4=fade.m_hasApRef=fade.m_c9_8=fade.m_c9_9=0;
        sub_09cd0d0(layer,key,&fade);
        p->starting=true;
    };
    start(partial,def->m_entries[0].m_animA,"-partial-");
    start(additive,def->m_entries[0].m_animB,"-additive-");
    static const float times[]={1.5f,.75f,.5f};
    auto index=at<U8>((void*)def,0x7c);
    p->first.target=index?1:0;
    p->first.remaining=times[index];
    p->second.target=at<U8>((void*)def,0x95)?1:0;
    p->second.remaining=args.fadeIn;
    sub_027da60(p->aim);
    return {1};
}

// @func 0x002781f0
// Returns the status of sub_0278930 unchanged (4 when a gesture of higher priority plays) [V 0x278215].
Status313 sub_02781f0(Gesture313* p,U32 id,Process* obj,void* control,Params313* params) {
    Status313 status={0};
    if (id) {
        status=sub_0278930(p,id,params,control);
        if (status.m_bits&1) {
            p->bind(params);
            sub_027d420(p->provider,obj);
            status.m_bits=1;
        }
    }
    return status;
}

// @func 0x00278280
Status313 sub_0278280(Gesture313* p,U32 id,const Unk_Vec4& point,void* control,Params313* params) {
    Status313 status={0};
    if (id) {
        status=sub_0278930(p,id,params,control);
        if (status.m_bits&1) {
            p->bind(params);
            if (params && params->kind==0x6cc50261) sub_027d790(p->provider,params->target);
            else if (params && params->kind==0x58b2d6fd) sub_027d4f0(p->provider,params->target);
            else sub_027d3e0(p->provider,point);
            status.m_bits=1;
        }
    }
    return status;
}
static __m128 cycle313(__m128 v) {return _mm_shuffle_ps(v,v,9);}
static __m128 inverse313(__m128 q,__m128 v) {
    auto a=v*cycle313(q)-q*cycle313(v);
    auto b=cycle313(a);
    auto c=cycle313(cycle313(q*a)-q*cycle313(b));
    auto d=_mm_shuffle_ps(q,q,255)*b+c;
    return v+(d+d);
}

// @func 0x002784e0
void sub_02784e0(Gesture313* p,void* control,Process* owner) {
    float dt=at<float>(at<void*>(owner,0xb0),0x18);
    p->first.update(dt);
    p->second.update(dt);
    if (p->id && p->remaining>=0) {
        p->remaining-=dt;
        if (p->remaining<0) p->remaining=0;
    }
    if (vf<U32>(p,0x60,control)) if (auto def=sub_027ec80(p->id)) {
        auto output=(Unk_GestureVec2*)p->lookup(control,p->index);
        auto loc=at<BoundFrame>(owner,0xd0).GetLocatorWs();
        auto info=(const Unk_GestureTargetInfo*)def;
        auto reference=sub_027f2c0(info,(NdGameObject*)owner);
        struct Target {Unk_Vec4 point; float scale;};
        auto target=vf<Target>(p->provider,0);
        Unk_Vec4 delta;
        delta.m=inverse313(_mm_loadu_ps((float*)&loc.m_rot),target.point.m-loc.m_pos.m)-reference.m;
        auto dir=sub_027ee60(info,owner,&loc,nullptr);
        auto limits=GetGestureAngleLimits(def);
        auto joint=sub_027f220(info,sub_09fad80(control));
        float offset=at<U32>(owner,0x30)==0xa5a63e9b?at<float>(owner,0x2af0):0;
        auto angles=sub_027da90(p->aim,&delta,dir.m_valid?&dir.m_dir:nullptr,&limits,joint.m_valid?&joint.m_loc:nullptr,
            &loc,false,dt,target.scale,at<float>((void*)def,0x84),offset,1);
        if (p->args.mirror) angles=sub_0c754c0(-angles.x,angles.y);
        *output=Unk_GestureVec2{angles.x,angles.y};
    }
    if (!p->starting) {
        bool loop=false,hold=false;
        if (sub_0279190(p,control,&loop,&hold)) {
            if (loop) sub_02793e0(p,control,0);
            else {
                p->finish();
                if (!hold) vf<bool>(p,0x38,control,(Params313*)nullptr);
            }
        }
    }
    p->starting=false;
    if (!vf<U32>(p,0x60,control)) p->finish();
    if (vf<U32>(p,0x60,control) && sub_027ec80(p->id)) {
        auto next=sub_027ecc0(p->track.m_track,control);
        if (next.m_20==p->track.m_20) p->track=next;
        else vf<bool>(p,0x38,control,(Params313*)nullptr);
    }
}
