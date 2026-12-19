#include <math.h>
// TU 548, 0x5469a0..0x54ea1c, 59 functions. player-active.cpp [N path].
// Player::Active table 0x14be150, shared callbacks also used by other player states.
#include "unk/player-active.h"

namespace {
using Vec=Unk_Vec4;
template<typename T> T& at(void* p,size_t offset) {return *(T*)((U8*)p+offset);}
template<typename R,typename... A> R slot(void* p,size_t offset,A... a)
{
    return ((R(*)(void*,A...))(*(void***)p)[offset/8])(p,a...);
}
inline Unk_PlayerJoypad* pad(void* p) {return (Unk_PlayerJoypad*)((U8*)p+0x1cb0);}
inline I32 tick(Character* p) {return at<I32>(p->field_b0,0x10);}
}

// @func 0x0054e9f0 sym=_ZN16Unk_PlayerActiveD1Ev
// @func 0x0054ea00 sym=_ZN16Unk_PlayerActiveD0Ev
Unk_PlayerActive::~Unk_PlayerActive() {}

// @func 0x0054e5f0
Unk_Vec4 Unk_PlayerStateBase::vf_50()
{
    return GetDefaultCameraLookAtPoint((Character*)m_pOwner);
}

// @func 0x0054e610
void Unk_PlayerStateBase::OnEvent(Unk_Event* event)
{
    if(at<U32>(event,0)!=0x9e2c1d8f) {
        m_pOwner->vf_78(event);
        return;
    }
    auto& point=at<Vec>(m_pOwner,0x1bc0);
    point=vf_50();
    struct Reply { void* value; U32 pad,type; } reply;
    reply.type=10;
    sub_0becb40(&reply.value,&point);
    __builtin_memcpy((U8*)event+0x18,&reply,16);
}

// @func 0x0054e6f0
void Unk_PlayerStateBase::vf_58() {}

// @func 0x0054e700
void Unk_PlayerStateBase::vf_60()
{
    I32 count;
    sub_04f4990(g_15eed78,&count,0x9ed024da);
    if(count<=0 && sub_04a5620((Character*)m_pOwner)==0x3a13a31d && !slot<bool>(g_156a488,0x30))
        sub_0841560(at<Unk_NdMessageManager*>(&g_1524a70,0x78),0xe6bdb8e3);
}

// @func 0x0054e770
bool sub_054e770(Character* p)
{
    bool mode=sub_0472b10((U8*)p+0x2528)[0x88]!=0;
    bool gated=sub_064c2b0();
    bool a=sub_0a7f180(p,0xbc9990a7);
    bool b=sub_0a7f180(p,0x25d76468);
    return sub_08359e0(g_164a780,0x5df88f3b) && !mode && !gated && !a && !b;
}

// @func 0x0054e7f0
void Unk_PlayerStateBase::vf_68() {}

// @func 0x00549970
void sub_0549970(Character* p)
{
    sub_0549300(p);
    sub_0548dd0(p);
}

// @func 0x00549ad0
void sub_0549ad0(Character* p)
{
    U32 old=at<U32>(p,0x136c);
    if(old>=8) at<U32>(p,0x136c)=0;
    else if(old) at<U32>(p,0x136c)=old-1;
}

// @func 0x0054a460
void sub_054a460(Character* p)
{
    float interval=at<float>(g_15f5110,0x64);
    auto& value=at<float>(p,0x13f0);
    if(interval>=.1f) {
        float diff=at<float>(p,0x13f4)-value;
        float step=__builtin_fmaxf(GetProcessDeltaTime()*(1/interval),0);
        value+=diff<0?__builtin_fmaxf(diff,-step):__builtin_fminf(diff,step);
    }
    if(value>0) sub_04aa590(p);
    else sub_04aa990(p);
}

// @func 0x0054a6d0
void sub_054a6d0(Character* p)
{
    if(g_15f7680 && sub_07be4e0(pad(p),0xb2beed83,false) && !slot<bool>(at<void*>(p,0x1078),0x50))
        slot<void>(at<void*>(p,0x1078),0x30);
}

// @func 0x0054abf0
bool sub_054abf0(Character* p)
{
    return !at<bool>(p,0x2780) && !sub_04a5810(p) && !slot<bool>(p,0x3d8)
        && !slot<bool>(p,0xb68) && sub_07be4e0(pad(p),0xa0c81788,false);
}

// @func 0x0054b4b0
void sub_054b4b0(Character* p)
{
    if(at<bool>(p,0x1440)) {
        auto a=sub_07be450(pad(p),0);
        auto b=sub_07be450(pad(p),1);
        if(a.x*a.x+a.y*a.y>.01f || b.x*b.x+b.y*b.y>.01f)
            at<bool>(p,0x1440)=false;
    }
}

// @func 0x0054b870
void sub_054b870(Character*) {}

// @func 0x0054b880
void sub_054b880(Character* p)
{
    float range=float(slot<int>(at<void*>(p,0x3e8),0xb8))-1;
    float wave=sinf(at<I32>(sub_0a74fc0(),0x10)/300.f)*.5f+.5f;
    slot<void>(at<void*>(p,0x3e8),0x50,U32(range*wave)+1);
}

// @func 0x0054b900
void sub_054b900(Character* p)
{
    auto& end=at<I32>(p,0x1740);
    if(end>0 && tick(p)>end) {
        at<U8>(sub_07e27b0(p),0x318)&=~1;
        end=0;
    }
}

static inline Unk_Vec4 worldPosition(BoundFrame& frame)
{
    return frame.GetLocatorWs().m_pos;
}

static inline void addSphere(__m128 center,float radius)
{
    Unk_Vec4 sphere(_mm_blend_ps(center,_mm_set1_ps(radius),8));
    sub_0aa4930((const Unk_Vec4f*)&sphere);
}

// @func 0x0054b940
void sub_054b940(Character* p)
{
    addSphere(worldPosition(p->m_boundFrame).m,.5f);
}

// @func 0x0054b990
void sub_054b990(Character* p)
{
    auto xy=sub_028cd40(at<U32>(p,0x27d4));
    sub_0610e40((Unk_GameHud*)(g_15ff120+U64(at<U32>(p,0x27d4))*0x5f0),xy.x,xy.y);
}

// @func 0x0054bf80
void sub_054bf80(Character* p)
{
    if(!sub_04f4860(g_15eed78)) return;
    int now=tick(p);
    if(now>at<I32>(p,0x1208)) {
        sub_04f5690(g_15eed78,0x37420141,p,0,0,0);
        at<I32>(p,0x1208)=now+int(at<float>(g_15eed78,12)*300.f);
    }
}

// @func 0x0054ca20
void sub_054ca20(Character* p)
{
    if(g_15dee08[0x32] || (!sub_0a7f180(p,0x25d76468) && sub_0a7f2c0(p)!=0x25d76468))
        sub_04b2e10(p);
}



namespace {
inline void expire(Character* p,int offset,float duration)
{
    Unk_BoxedValue ret,arg={},empty={};
    arg.m_type=6;
    at<float>(&arg,0)=duration;
    sub_0a71ca0(&ret,nullptr,0,0x020cd8c3,at<Unk_ProcessHandleRec*>(p,offset),
        at<U32>(p,offset+8),&arg,&empty,&empty,&empty);
}
inline Unk_ProcessFrames frames(int ticks)
{
    Unk_ProcessFrames t;
    t.m_value=ticks;
    return t;
}
inline I32 screen(void* p) {return at<I32>(p,0x27d4);}
}

// @func 0x00547dd0
void sub_0547dd0(Character* p,bool slow)
{
    expire(p,0x13c8,slow?2:.75f);
    sub_0735e00(1,1);
    at<void*>(p,0x13c8)=nullptr;
    at<U32>(p,0x13d0)=0;
}

// @func 0x00548240
void sub_0548240(Character* p,bool fade)
{
    if(fade) expire(p,0x13d8,2);
    else sub_0a7f5c0(at<Unk_ProcessHandleRec*>(p,0x13d8),at<U32>(p,0x13e0));
    at<void*>(p,0x13d8)=nullptr;
    at<U32>(p,0x13e0)=0;
}

// @func 0x005483b0
void sub_05483b0(Character* p,const Unk_ActiveShake* shake,U32 skel,U32 group,bool start,
                 float from,float to,U32* ids,I32* count,I32 capacity)
{
    auto* entry=sub_09d7100(skel,group,shake->animation,true);
    bool loop=entry && (at<U8>(entry,0x24)&1);
    U32 id=shake->id?shake->id:shake->name+shake->animation;
    if(start) {
        if(*count<capacity) ids[(*count)++]=id;
        if(loop || (shake->start>=from && to>shake->start))
            sub_074f8c0(screen(p),id,shake->name,shake->animation,
                frames(int(shake->fadeIn*300)),frames(3000),shake->target,0,shake->speed,
                false,loop || shake->id,true);
    } else if(loop || shake->stop) {
        sub_074fa70(screen(p),id,frames(int(shake->fadeOut*300)));
    }
}

// @func 0x00548300
void sub_0548300(Character* p,U32 key,const Unk_DcMap* map,U32 skel,U32 group,bool start,
                 float from,float to,U32* ids,I32* count,I32 capacity)
{
    int i=sub_0bc48a0(map,key);
    if(i<0) return;
    while(map->m_keys[i]==key) {
        sub_05483b0(p,(const Unk_ActiveShake*)map->m_values[i],skel,group,start,from,to,ids,count,capacity);
        ++i; // the map stores consecutive entries of the same key
        if(i==map->m_count) break;
    }
}

// @func 0x00548510
void sub_0548510(Character* p)
{
    struct Setting { I32 mode; U32 animation; float target,speed; };
    auto* map=(const Unk_DcMap*)LookupPointer(0x68689f83);
    for(int i=0;i<map->m_count;i++) {
        auto* cfg=(const Setting*)map->m_values[i];
        bool active=cfg->mode==sub_0649970();
        U32 key=map->m_keys[i];
        if(active) sub_074f8c0(screen(p),key,key,cfg->animation,frames(300),frames(3000),
                              cfg->target,0,cfg->speed,false,true,false);
        else sub_074fa70(screen(p),key,frames(300));
    }
}

// @func 0x00549300
void sub_0549300(Character* p)
{
    Unk_ProbeResult hit={};
    hit.m_t=-1;
    auto read=[&](int offset,int output) {
        auto* job=(Unk_CastJob*)((U8*)p+offset);
        if(!sub_0937210(job)) return;
        sub_0923d00("",0,"");
        float t=sub_0924400(job,at<Vec>(p,offset+0xd0),&hit);
        at<U64>(p,output)=t>=0?hit.m_surface:0;
    };
    read(0x1650,0x2468);
    read(0x1490,0x2478);
    read(0x1570,0x2470);
}

// @func 0x00549990
void sub_0549990(Character* p)
{
    auto* setting=(const float*)LookupPointer(0x880397e9);
    auto& blend=at<float>(p,0x1364);
    if(at<I32>(g_156a480,0x58)>at<I32>(p,0x1368))
        blend=__builtin_fmaxf(0,blend+(-1/setting[1])*at<float>(g_156a480,0x60));
    for(int i=0;i<3;i++) {
        float target=1;
        I32 duration=0;
        sub_0bca690(0x6f4935f4,&at<float>(g_1a85e50,screen(p)*0x1110+0xc7c+4*i),
                    &target,100,&duration,blend);
    }
}

// @func 0x0054a730
void sub_054a730(Character* p)
{
    auto& key=at<U32>(p,0x13b0);
    if(slot<bool>(p,0x6c0)) return;
    if(!at<U32>(p,0x13b0)) return;
    if(!(sub_064fc70()>0) || !((tick(p)-at<I32>(p,0x13b4))/300.f>=.5f)) return;
    if(!at<bool>(p,0x13b8)) {
        U64 mask=key==0x179bf7e7?0x800000000000ULL:0x1000000000000ULL;
        slot<void>((U8*)at<void*>(p,0x1080)+0x128,0xb0,0x27f15486,0,mask,0);
    }
    // The key and its tick are cleared together [V 0x54a7e0].
    key=0;
    at<I32>(p,0x13b4)=0;
}

// @func 0x0054b530
void sub_054b530(Character* p)
{
    if(sub_07bd8a0() || !g_15f5110[0x20d] || sub_0314600(g_158d680) || sub_037cd90()) return;
    if(!sub_07be4e0(pad(p),0xe92e6b62,true)) return;
    if(sub_037cd90()) {
        int n=slot<int>(at<void*>(p,0x3e8),0xb0);
        if(n!=slot<int>(at<void*>(p,0x3e8),0xb8) || sub_0a7f180(p,0x4f875693)) return;
        slot<void>(at<void*>(p,0x10e8),0x78);
        slot<void>(at<void*>(p,0x10e8),0x130,0x11a89844);
        sub_07be5c0(pad(p),0xe92e6b62);
        slot<void>(p,0x9f0);
    } else if(!sub_0a7f180(p,0xa6a64bf5)) slot<void>(p,0xa58);
}

// @func 0x0054bb70
void sub_054bb70(Character* p)
{
    for(int i=0;i<5;i++)
        if(auto* anim=at<SsAnimate*>(p,0x1110+8*i)) anim->sub_075f690(1);
    slot<void>(at<void*>(p,0x1090),0xb0);
}

// @func 0x0054e0f0
const Unk_AnimTreeKeyRecord* sub_054e0f0(Unk_AnimStateLayer* layer,void* control)
{
    auto* req=sub_09cd620(layer,0);
    if(req && req->m_dc==4)
        return sub_09b4c20((const Unk_AnimTreeKeySource*)sub_09fa7c0(control),at<U32>(req,0xe0));
    if(req && req->m_dc!=2) return nullptr;
    auto* state=sub_09fbd30(layer);
    if(!state) return nullptr;
    auto* result=sub_09e39c0(state,req?at<U32>(req,0xe0):0x11e3b022,(void*)sub_09fa790(control));
    return result?*(const Unk_AnimTreeKeyRecord* const*)((const U8*)result+0x20):nullptr;
}



// @func 0x005485f0
void sub_05485f0(Character* p)
{
    U32 key=sub_09cd890(sub_09fad80(sub_07dcc00(p)));
    auto* active=sub_09fbd50(sub_09fad80(sub_07dcc00(p)));
    float from=active->sub_09b6c00();
    float to=active->sub_09b6bb0();
    auto* resource=sub_0a583f0(at<Unk_PackageMgr*>(&g_1524a70,0x38),0xb6fe5bb2,nullptr);
    auto* table=at<void*>(at<void*>(resource,0x30),0x10);
    auto* data=sub_0a5c8c0(table,0x827a8e14);
    U32 skel=at<U32>(data,0x50),group=at<U32>(at<void*>(data,0x28),4);
    auto* map=(const Unk_DcMap*)LookupPointer(0xfb4de072);
    U32 ids[100],names[100];
    I32 count=0,nameCount=0;
    sub_0548300(p,key,map,skel,group,true,from,to,ids,&count,100);
    struct Keys { U32 entries[128]; U32 count; } keys;
    keys.count=0;
    auto& snapshot=at<Unk_AnimStateSnapshot>(active,0x90);
    auto* node=((const Unk_AnimStateSnapshot&)snapshot).GetNodeByIndex(at<U32>(active,0x128));
    if(node) {
        float blend=__builtin_fminf(at<float>(active,0x154),at<float>(active,0x148));
        const_cast<Unk_AnimSnapshotNode*>(node)->vf_100(&snapshot,&keys,blend);
    }
    for(U32 i=0;i<keys.count;i++)
        sub_0548300(p,keys.entries[i],map,skel,group,true,from,to,ids,&count,100);
    GetArrayOfNameIds(names,100,&nameCount);
    for(int i=0;i<nameCount;i++) {
        if(names[i]==key) continue;
        U32 j=0;
        while(j<keys.count && names[i]!=keys.entries[j]) ++j;
        if(j==keys.count) sub_0548300(p,names[i],map,skel,group,false,from,to,ids,&count,100);
    }
    sub_074fbc0(screen(p),ids,count);
}

// @func 0x0054e4e0
void sub_054e4e0(Character* p,void* control,const void* entry)
{
    auto* settings=*(const Unk_PlayerStateInfo* const*)((const U8*)entry+0x58);
    if(!settings) settings=sub_04a0d80();
    if(!settings) return;
    static const char* const cover[]={"cover-dir-default","cover-dir-into-left","cover-dir-into-right",
                                      "cover-dir-away","cover-dir-away-left","cover-dir-away-right"};
    static const char* const gesture[]={"gesture-state-cover-peek-l","gesture-state-cover-peek-r",
                                        "gesture-state-cover-peek-over-l","gesture-state-cover-peek-over-r"};
    at<U8>(p,0x578)|=1;
    U32 which=*(const U32*)((const U8*)settings+0x20);
    bool valid=which>=1 && which<=5;
    U32 id=sub_04b0050(cover[valid?which:0]);
    if(!valid) at<U8>(p,0x578)&=~1;
    at<Unk_AnimOverlays*>(control,0x48)->sub_09ee180(id,false);
    id=sub_04b0050("gesture-state-default");
    U32 pose=*(const U32*)((const U8*)settings+0x34);
    if(pose>=1 && pose<=4) id=sub_04b0050(gesture[pose-1]);
    at<Unk_AnimOverlays*>(control,0x48)->sub_09ee180(id,false);
}



// Single ret instructions, no direct callers in xrefs. Parameter lists unresolved.
// @func 0x005469a0
void sub_05469a0() {}
// @func 0x005469b0
void sub_05469b0() {}
// @func 0x005469c0
void sub_05469c0() {}
// @func 0x00549ac0
void sub_0549ac0() {}
// @func 0x0054b980
void sub_054b980() {}

namespace {
inline __m128 forward(__m128 q)
{
    float x=q[0],y=q[1],z=q[2],w=q[3];
    float yz=y*z-w*x;
    auto v=_mm_setr_ps(x*z+w*y,yz,-(x*x+y*y),yz);
    return v+v+_mm_setr_ps(0,0,1,0);
}
}

// @func 0x0054a510
void sub_054a510(Character* p)
{
    float weight=__builtin_fminf(1,GetProcessDeltaTime()*5);
    auto& dir=at<Vec>(p,0x1450);
    auto old=dir.m*_mm_set1_ps(1-weight);
    dir=forward(p->m_boundFrame.GetLocatorWs().m_rot.m)*_mm_set1_ps(weight)+old;
    auto fallback=forward(p->m_boundFrame.GetLocatorWs().m_rot.m);
    dir=UnkV_NormalizeOr(dir.m,UnkV_Dot3(dir.m,dir.m),fallback);
}

// @func 0x0054a800
void sub_054a800(Character* p)
{
    auto& frame=p->m_boundFrame;
    if(g_15f767b) {
        sub_0c84610(2);
        float x=frame.GetLocatorWs().m_pos.m[0];
        float y=frame.GetLocatorWs().m_pos.m[1];
        float z=frame.GetLocatorWs().m_pos.m[2];
        sub_0c84640("Player position: (%0.4f, %0.4f, %0.4f)\n",x,y,z);
        sub_0c84610(2);
        x=frame.GetLocatorWs().m_rot.m[0];
        y=frame.GetLocatorWs().m_rot.m[1];
        z=frame.GetLocatorWs().m_rot.m[2];
        float w=frame.GetLocatorWs().m_rot.m[3];
        sub_0c84640("Player orientation: (%0.4f, %0.4f, %0.4f, %0.4f)\n",x,y,z,w);
        auto v=at<Vec>(p,0x1e90).m;
        sub_0c84610(2);
        sub_0c84640("Player velocity: (%0.4f, %0.4f, %0.4f)\n",v[0],v[1],v[2]);
    }
    if(g_15f767c>0) {
        frame.GetLocatorWs();
        frame.GetLocatorWs();
    }
}

// @func 0x0054a9a0
void sub_054a9a0(Character* p)
{
    auto* joy=pad(p);
    if(sub_07be4e0(joy,0x6333da76,false)) at<I32>(p,0x1020)=tick(p);
    auto* settings=(const float*)LookupPointer(0x86c52473);
    auto* config=(const Unk_CameraConfig*)g_158a9b0;
    int next=g_158a9a4[screen(p)]!=1;
    auto* camera=sub_028c7d0(screen(p),&config);
    auto canToggle=[&]() {
        return sub_07be4e0(joy,0x4985627a,false) && tick(p)-at<I32>(p,0x1020)>int(settings[2]*300);
    };
    if(camera) {
        g_15f5110[1]=0;
        if(!slot<bool>(camera,0x2c0,next) || !canToggle()) return;
        g_158a9a4[screen(p)]=next;
        sub_04f4bd0(g_15eed78,1,0x70f34210,0);
        auto key=slot<U32>(camera,0x2e8);
        alignas(16) U8 data[0x78];
        sub_02a5cb0(data,key,&p->m_boundFrame,slot<void*>(p,0x718));
        void* type=g_158a9b0;
        U64 params=0;
        sub_028c780(screen(p),&type,0,&params,data);
    } else if(g_15f5110[0x2ee] && canToggle() && sub_028c6b0(screen(p)) &&
              at<U32>(sub_028c6b0(screen(p)),0x30)==0x32b86952) {
        g_15f5110[1]=1;
        g_158a9a4[screen(p)]=next;
        sub_04f4bd0(g_15eed78,1,0x70f34210,0);
    }
}

// @func 0x0054b9d0
void sub_054b9d0(Character* p)
{
    if(!g_15f8988[0x39]) return;
    auto dir=sub_07be3d0(pad(p),0);
    float amount=sub_07be490(pad(p),0);
    if(amount<=0) {
        auto aim=forward(sub_074a020(screen(p)).m_rot.m);
        aim=_mm_blend_ps(aim,_mm_setzero_ps(),10);
        dir=UnkV_NormalizeOr(aim,UnkV_Dot3(aim,aim),dir.m);
    }
    auto* ctrl=at<void*>(p,0x1170);
    auto pos=p->m_boundFrame.GetLocatorWs().m_pos;
    alignas(16) U8 result[0x3a0];
    ((void(*)(void*,void*,Vec*,Vec*,bool,float))(*(void***)ctrl)[0xa8/8])(result,ctrl,&dir,&pos,true,amount);
}



namespace {
// The lookup here checks access but does not set Process +0x46.
Process* inspectHandle(void* h,bool check=true)
{
    auto* rec=at<Unk_ProcessHandleRec*>(h,0);
    U32 id=at<U32>(h,8);
    if(!rec || !id || !rec->m_pProcess || rec->m_pProcess->field_8c!=id) return nullptr;
    auto* p=rec->m_pProcess;
    if(check) {
        if(g_177157b|g_177157c) CheckProcessAccessConflict(p);
        if(g_177157d) RecordProcessAccess(p,"",0,"");
    }
    return p;
}
}

// @func 0x0054b660
void sub_054b660(Character* p)
{
    bool set=inspectHandle(g_15f5110+8,false) || slot<void*>(at<void*>(p,0x1088),0x108,7);
    if(set) {
        auto*& props=at<void*>(p,0xfe0);
        if(props) {
            U32 count=at<U32>(props,0x38);
            for(U32 i=0;i<count;++i) {
                auto* entry=sub_07a9a80_prop(props,i);
                auto* obj=sub_07a9990_prop(props,i);
                if(entry && obj) sub_0ad0930(sub_07e0050(obj),0x820);
            }
        }
    }
    auto apply=set?sub_0ad0930:sub_0ad09c0;
    apply(sub_07e0050(p),0x20);
    if(auto* obj=Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(p,0x1748),at<U32>(p,0x1750)))
        apply(sub_07e0050(obj),0x20);
}

// @func 0x0054c000
void sub_054c000(Character* p)
{
    if(!(at<float>(g_1a85e50,screen(p)*0x1110+0x109c)>.5f) && !g_15f7699) return;
    int now=tick(p);
    if(sub_0a7f240(p)!=0xf60bc7de) return;
    auto* layer=sub_09fa100(sub_07dcc00(p),0x7339d08c);
    bool recovery=layer && sub_09cd890(layer)==0x41c84248;
    bool alternate=slot<bool>(p,0x950);
    if(!recovery && !alternate) return;
    struct Config { float interval[4]; U32 effect[2]; };
    auto* cfg=(const Config*)LookupPointer(0x1e98e732);
    U32 mode=sub_0649970();
    int index=(mode==3 || mode==4?0:2)+int(alternate);
    if(now-at<I32>(p,0x27bc)<int(cfg->interval[index]*300)) return;
    U32 id=cfg->effect[alternate];
    if(!id) return;
    Unk_EffInfo effect(0x68a84033,id,p,0x0d455a42,1,0);
    slot<void>(at<void*>(p,0x160),0x40,&effect);
    at<I32>(p,0x27bc)=now;
}

static void clearTarget(void* target,Unk_NavCharacter* owner)
{
        at<void*>(target,0x28)=nullptr;
        at<U32>(target,0x30)=0;
        at<U8>(target,0x38)=g_115ae20.m_value;
        at<I32>(target,0x3c)=-1;
        at<bool>(target,0x20)=false;
        at<Vec>(target,0x48)=_mm_setzero_ps();
        slot<void>(target,8,owner);
}

// @func 0x0054de30
void sub_054de30(void* target,Unk_NavCharacter* owner)
{
    using Query=bool(*)(Unk_NavCharacter*,void*,Vec*);
    auto clear=[&]() {clearTarget(target,owner);};
    Vec pos;
    I32 joint=at<I32>(target,0x3c);
    U8 index=at<U8>(target,0x38);
    if(auto query=at<Query>(target,0x48)) {
        pos=_mm_setzero_ps();
        if(!query(owner,at<void*>(target,0x50),&pos)) return clear();
    } else if(joint>=0) {
        auto* obj=(NdGameObject*)inspectHandle((U8*)target+0x28);
        if(!obj || !sub_07dcc00(obj)) return clear();
        auto* data=at<U8*>(sub_07dcc00(obj),0x18);
        pos=*sub_09f6a80((Unk_AnimDataSub28*)(data+0x28),U32(joint));
    } else if(index==g_115ae20.m_value) {
        if(at<bool>(target,0x20)) slot<void>(target,0,owner,&at<Vec>(target,0x10));
        return;
    } else {
        auto* obj=(NdGameObject*)inspectHandle((U8*)target+0x28);
        if(!obj) return clear();
        auto* sys=(Unk_AttachSystem*)sub_07e3df0(obj);
        if(sys && sub_0a054f0(sys,index)) pos=GetLocator(sys,index).m_pos;
        else pos=obj->m_boundFrame.GetLocatorWs().m_pos;
    }
    slot<void>(target,0,owner,&pos);
}

// @func 0x0054e800
void sub_054e800(Character* p)
{
    ScopedTempAllocator temp("",0,"");
    struct Buffer { int count,capacity; void* data; } buffer={0,16,operator new[](0x300)};
    int view=screen(p);
    auto camera=sub_074a020(view);
    auto* obj=slot<void*>(p,0x718);
    if(!obj || !sub_06c1070(obj) || !at<U32>(sub_06c1070(obj),0x48)) return;
    alignas(16) U8 request[0xe0]={};
    at<U32>(request,0x78)=sub_06c0f30(obj);
    __builtin_memcpy(request+0x7c,(U8*)obj+0x700,11);
    at<void*>(request,0x98)=sub_06c1070(obj);
    at<Locator>(request,0xa0)=camera;
    at<I32>(request,0xc0)=view;
    request[0xd0]=1;
    sub_06aa8c0((const Unk_MultiBulletSpawn*)request,(Unk_PelletTargets*)&buffer);
}



// @func 0x00548dd0
void sub_0548dd0(Character* p)
{
    auto job=[&](int offset){return (Unk_CastJob*)((U8*)p+offset);};
    for(int offset=0x1650;;) {
        if(sub_0937210(job(offset))) sub_0937230(job(offset));
        if(offset==0x1570) break;
        offset=offset==0x1650?0x1490:0x1570;
    }
    U32 state=sub_0a7f240(p);
    bool along=state==0x95d8aeb1 || state==0x3b7a2de5 || state==0x69fbe076 || slot<bool>(p,0x968);
    Vec start,end;
    start=p->m_boundFrame.GetLocatorWs().m_pos.m+_mm_setr_ps(0,.1f,0,.1f);
    end=start.m+(along?forward(p->m_boundFrame.GetLocatorWs().m_rot.m):_mm_setr_ps(0,-.85f,0,-.85f));
    auto attachment=[&](U32 key) {
        Unk_AttachIndex index(0xff);
        sub_0a053b0(sub_07e05f0(p),&index,key);
        return GetLocator(sub_07e05f0(p),index);
    };
    auto right=attachment(0xa5c6681c);
    auto left=attachment(0xd5132d8f);
    auto endpoint=[](const Locator& loc,float dist) {
        auto q=loc.m_rot.m;
        float x=q[0],y=q[1],z=q[2],w=q[3];
        auto v=_mm_setr_ps(x*y-w*z,-(x*x+z*z),y*z+w*x,-(x*x+z*z));
        return loc.m_pos.m+(v+v+_mm_setr_ps(0,1,0,0))*_mm_set1_ps(dist);
    };
    auto a=endpoint(right,.25f),b=endpoint(left,-.25f);
    slot<void>(sub_0a7dd80(p),0x88,&start);
    auto cast=[&](int offset,const Vec& from,__m128 to,float radius) {
        Vec& dir=at<Vec>(p,offset+0xd0);
        dir=to-from.m;
        sub_0936fc0(job(offset),1,16,0,10,nullptr,0);
        sub_0923d00("",0,"");
        U64 filter[5]={0x10001a};
        sub_0924380(job(offset),&from,&dir,filter,radius);
    };
    cast(0x1650,start,end.m,.1f);
    cast(0x1570,right.m_pos,a,.25f);
    cast(0x1490,left.m_pos,b,.25f);
}

// @func 0x0054e1c0
void sub_054e1c0(Character* p,U32 bucket,U32 kind)
{
    if(bucket==4 && kind==2) sub_04b0f00(p);
    if(bucket==4 && kind==1) {
        void* control=sub_07dcc00(p);
        auto* layer=sub_09fad80(control);
        sub_054e4e0(p,control,sub_09e2cf0(sub_09fbd50(layer)));
        sub_049dc80(p)->sub_07f3f20(0);
        bool off=slot<bool>(at<void*>(p,0x2788),0x68);
        U32 id=sub_04b0050(off?"streaming-idle-toggle-off":"streaming-idle-toggle-on");
        auto* sets=at<Unk_AnimOverlays*>(control,0x48);
        if(sets && !sets->IsOverlaySet(id)) {
            sets->sub_09ee180(id,false);
            auto* state=sub_09fbd50(layer);
            auto* snapshot=state?sub_09e2cf0(state):nullptr;
            auto* entry=state->sub_09b6a30();
            bool busy=sub_09cd840(layer);
            bool queued=sub_09cd010(layer,0x11e3b022);
            if(!busy && entry && !queued && snapshot && state &&
               (at<U32>((void*)entry,0x24)&4) && !at<U32>(snapshot,0x40)) {
                BoundFrame ref;
                sub_09ce7a0(layer,&ref);
                float phase=state->sub_09e2e50();
                U32 key=sub_09cd890(layer);
                Unk_AnimFadeParams fade;
                fade.m_a0=phase;
                fade.m_a4=fade.m_a8=.5f;
                fade.m_c8=5;
                fade.m_apRef=ref;
                fade.m_hasApRef=1;
                fade.m_c9_9=0;
                sub_09cd0d0(layer,key,&fade);
            }
        }
        if(auto* key=sub_054e0f0(layer,control)) sub_054e4e0(p,control,key);
        slot<void>(at<void*>(p,0x2788),0x50);
    }
    sub_07bf4b0(p,bucket,kind);
}



namespace {
inline bool disallowed(Character* p)
{
    if(slot<bool>(p,0x6c0)) return true;
    static const U32 ids[]={0x25d76468,0x98374a4c,0xfa711f68,0x951b93ff,0xc82cc954,
        0x8934fe7e,0x5ec9a3e7,0x812ac4c3,0x7be89434,0x3494d726,0x9a3985af,0xd69dcc37,0xe9be68ac};
    for(U32 id:ids) if(sub_0a7f180(p,id)) return true;
    return false;
}
inline bool movementBlocks(Character* p)
{
    return sub_04a5810(p) || slot<bool>(p,0x3d8) || slot<bool>(p,0xb68);
}
inline bool stateBlocks(Character* p)
{
    return sub_0a7f180(p,0xbc9990a7) && !slot<bool>(at<void*>(p,0x1170),0x200);
}
}

// @func 0x0054b1c0
void sub_054b1c0(Character* p)
{
    if(Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(p,0x22e0),at<U32>(p,0x22e8)) &&
       (at<U8>(p,0x22f4)&2)) return;
    if(!(sub_07be4e0(pad(p),0xa0c81788,false) && slot<bool>(sub_0a7dd80(p),0x80))
       && !(g_15f5110[0x59] && sub_064c120())) return;
    auto*& ctrl=at<void*>(p,0x1088);
    if(slot<bool>(ctrl,0x310)) return;
    if(!slot<void*>(p,0x718)) {
        if(!slot<bool>(g_156a488,0x50) || !sub_0a7f180(p,0xf60bc7de)) return;
        slot<void>(ctrl,0x170,1);
        if(!slot<void*>(p,0x718)) return;
    }
    if(sub_0a7de90(p) || movementBlocks(p) || stateBlocks(p) || disallowed(p)) return;
    slot<void>(ctrl,0x60,0);
}

// @func 0x0054ac60
void sub_054ac60(Character* p)
{
    auto* item=slot<void*>(p,0x718);
    U32 id=item?sub_06c0f30(item):0;
    if(id==0x21056c8b || sub_0a7de90(p) || !slot<bool>(at<void*>(p,0x1098),0x40)
       || !slot<bool>(sub_0a7dd80(p),0x80)) return;
    auto*& ctrl=at<void*>(p,0x1088);
    bool special=sub_0a7f180(p,0xd69dcc37) || sub_0a7f180(p,0x69fbe076);
    if(!special) slot<void>(ctrl,0x380);
    if(stateBlocks(p) || movementBlocks(p) || disallowed(p)) return;
    bool alternate=false;
    if(special) {
        if(!item) return;
        if(slot<bool>(item,0x6c8)) {
            auto* inventory=at<void*>(p,0x11c0);
            alternate=slot<int>(inventory,0xa8,slot<U32>(item,0x6b0))>0;
        }
        bool command=sub_054abf0(p);
        if(at<bool>(&g_1568970,0x1a) || !(command||alternate) || sub_06c1510(item)) return;
        if(!ctrl || !slot<bool>(ctrl,0x370,item) || !slot<bool>(sub_0a7dd80(p),0x78)
           || !slot<bool>(ctrl,0x378,item)) return;
    } else {
        if(!(sub_054abf0(p) && !at<bool>(&g_1568970,0x1a) && slot<bool>(ctrl,0x320,item))) {
            if(slot<int>(ctrl,0x88)==-1) return;
            if(slot<void*>(ctrl,0x110) && sub_06c0f30(slot<void*>(ctrl,0x110))==0xbae7bafd) return;
            if(g_15f7698 || !slot<bool>(ctrl,0x368,item)) return;
            alternate=true;
        }
    }
    if(alternate) {
        sub_04f4e00(g_15eed78,1,0x975350cf,id);
        sub_04f6120(g_15eed78,0x94a0c68e);
    } else {
        sub_04f4bd0(g_15eed78,1,0xe35e2fd2,0);
        sub_04f4e00(g_15eed78,1,0x1e80cdf3,id);
    }
    if(special) slot<void>(ctrl,0x380);
    slot<void>(at<void*>(p,0x1098),0x78);
}

// @func 0x0054bc00
void sub_054bc00(Character* p)
{
    auto* obj=slot<Process*>(at<void*>(p,0x1088),0x108,7);
    if(!obj) return;
    Unk_BoxedValue answer,empty={};
    sub_0a71ca0(&answer,nullptr,0,0xb1e5fa22,obj->m_pHandle,obj->field_8c,&empty,&empty,&empty,&empty);
    if(!answer.m_type || !U8(answer.m_value) || !(at<float>(obj,0x7e4)>0)) return;
    Unk_Targetable* targets[255];
    int count=sub_04b7a70(g_1512a18+screen(p)*0x43a0,targets,255,true,true);
    for(int i=0;i<count;++i) {
        auto* t=targets[i];
        if(!(t->m_validMask&1)) continue;
        auto look=forward(sub_074a020(screen(p)).m_rot.m);
        auto pos=at<Vec>(t,0).m;
        auto diff=pos-sub_074a020(screen(p)).m_pos.m;
        auto direction=UnkV_NormalizeOr(diff,UnkV_Dot3(diff,diff),_mm_setr_ps(0,0,1,0));
        if(UnkV_Dot3(direction,look)[0]>.965925826f) {
            auto* target=t->sub_07b0b00();
            sub_0a71ca0(&answer,p->m_pHandle,p->field_8c,0xc6c29e22,target?target->m_pHandle:nullptr,
                        target?target->field_8c:0,&empty,&empty,&empty,&empty);
        }
    }
}



namespace {
inline void setVolume(Character* p,int offset,float level)
{
    Unk_BoxedValue ret,arg={},empty={};
    arg.m_type=6;
    at<float>(&arg,0)=level;
    sub_0a71ca0(&ret,nullptr,0,0x019fe6d8,at<Unk_ProcessHandleRec*>(p,offset),
        at<U32>(p,offset+8),&arg,&empty,&empty,&empty);
}
inline float saturated(float x)
{
    return __builtin_fminf(1,__builtin_fmaxf(0,x));
}
}

// @func 0x005479d0
void sub_05479d0(Character* p)
{
    auto* config=(const float*)LookupPointer(at<U32>(p,0x13ac));
    float low=config?config[7]:.25f;
    float high=config?config[8]:1.f;
    float volume=config?config[9]:.2f;
    float health=slot<float>(at<void*>(p,0x3e8),0x108);
    static I32 last[2]={}; // g_15f7688
    if(!Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(p,0x13c8),at<U32>(p,0x13d0))) {
        if(health<=low && health>0) sub_0a7f180(p,0x4f875693);
        return;
    }
    if(health>=high) return sub_0547dd0(p,false);
    float t=saturated((health-low)/(high-low));
    float mix=volume*t+(1-t);
    setVolume(p,0x13c8,__builtin_fminf(__builtin_fmaxf(1,volume),
                        __builtin_fmaxf(mix,__builtin_fminf(1,volume))));
    sub_0735e00(1,__builtin_fminf(1,__builtin_fmaxf(.75f,.75f*(1-t)+t)));
    I32 now=at<I32>(sub_0a74fc0(),0x10);
    auto& previous=last[screen(p)];
    float elapsed=(now-previous)/300.f;
    if(elapsed>=.75f || elapsed<0) {
        previous=at<I32>(sub_0a74fc0(),0x10);
        sub_084b110(screen(p),0xda5120d4,false,1,-1);
    }
}

// @func 0x00547ea0
void sub_0547ea0(Character* p)
{
    auto* body=p->sub_07cdf20();
    auto* owner=body?sub_0a6c2d0(body):nullptr;
    bool supported=owner && at<U32>(owner,0x30)==0xdfddf753;
    float height=0;
    if(supported) {
        height=p->m_boundFrame.GetLocatorWs().m_pos.m[1];
        height-=at<BoundFrame>(owner,0xd0).GetLocatorWs().m_pos.m[1];
    }
    auto& record=at<Unk_ProcessHandleRec*>(p,0x13d8);
    auto& id=at<U32>(p,0x13e0);
    if(Unk_ProcessFromHandle(record,id)) {
        if(!supported) sub_0548240(p,true);
    } else if(supported) {
        alignas(16) U8 storage[0x220];
        auto* info=(Unk_SfxSpawnInfo*)storage;
        Unk_ProcessHandle parent;
        at<Unk_ProcessHandleRec*>(&parent,0)=p->m_pHandle;
        at<U32>(&parent,8)=p->field_8c;
        sub_0702e10(info,0x496d7bf5,parent,0,0,3);
        auto* sound=sub_0a80bb0(info,nullptr);
        record=sound?sound->m_pHandle:nullptr;
        id=sound?sound->field_8c:0;
    }
    if(Unk_ProcessFromHandle(record,id)) {
        float t=saturated(height/5);
        setVolume(p,0x13d8,t+(1-t)*.2f);
    }
}



// @func 0x00549480 sym=_ZN19Unk_PlayerStateBase5vf_88Ev
void sub_0549480(Unk_PlayerStateBase* state,Vec* probes)
{
    auto* p=(Character*)state->m_pOwner;
    BoundFrame ref;
    auto* layer=sub_09fad80(sub_07dcc00(p));
    U32 key=sub_09cd890(layer);
    U32 anim=sub_09fbd30(layer)->sub_09b6a20();
    sub_09ce530(layer,&ref);
    if(sub_0a7f180(p,0xd69dcc37)) {
        auto offset=forward(p->m_boundFrame.GetLocatorWs().m_rot.m)*_mm_set1_ps(.5f);
        probes[3]=offset+probes[0].m;
    }
    bool sides=false,center=false;
    switch(key) {
    case 0x0082c898: case 0xf7fa3ce2: case 0x923b9fd5:
        sides=slot<bool>(g_156a488,0x50);
        center=key==0x923b9fd5 || slot<bool>(g_156a488,0x50);
        break;
    case 0xd8a4b390: case 0xf69d98ef:
        center=true;
        break;
    case 0xe76e8920: case 0x52b7e88d: case 0x5e58d10d: case 0x5603bf63:
    case 0xe3f7a0ef: case 0x401a2cb9: case 0x52aea86c: case 0xab318597:
        center=sides=true;
        break;
    case 0x87e6e247: case 0x87ffa2a6: case 0x2cb38ede: case 0x32f1736a: case 0x3988d2da:
        sides=true;
        break;
    }
    auto set=[&](int i) {
        probes[i]=ref.GetLocatorWs().m_pos.m+_mm_setr_ps(0,.1f,0,.1f);
        probes[i+3]=probes[i].m+_mm_setr_ps(0,-.5f,0,-.5f);
    };
    if(sides) {
        set(1);
        probes[2]=probes[1];
        probes[5]=probes[4];
    }
    if(center) set(0);
    if(anim==0x741cacc0 || anim==0xd6fc9376 || anim==0x02b9f104) {
        auto loc=ref.GetLocatorWs();
        auto q=loc.m_rot.m;
        auto v=_mm_setr_ps(anim==0x02b9f104?.5f:-.5f,.5f,.1f,.5f);
        auto perm=[](__m128 x) {return _mm_permute_ps(x,9);};
        auto cross=q*perm(v)-perm(q)*v;
        auto correction=UnkV_Splat3(q)*perm(cross)+perm(q*perm(perm(cross))-perm(q*cross));
        probes[0]=correction+correction+v+loc.m_pos.m;
        probes[3]=probes[0].m+_mm_setr_ps(0,-1,0,-1);
    }
}



// @func 0x00549b00
void sub_0549b00(Character* p)
{
    auto& visible=at<U8>(p,0x1370);
    auto& previous=at<U8>(p,0x1371);
    bool hide=!visible || at<U8>(p,0x1372);
    if(hide) sub_0acf930((IDrawControl*)sub_07e0050(p));
    else {
        at<I32>(p,0x1374)=0;
        if(!previous) {
            sub_0acfd80((IDrawControl*)sub_07e0050(p));
            sub_046eb70(p);
        } else sub_046e830(p,screen(p));
    }
    auto send=[&](Unk_ProcessHandleRec* rec,U32 id,bool perScreen) {
        Unk_BoxedValue answer,empty={},arg={};
        if(!hide && perScreen) {
            arg.m_type=3;
            arg.m_value=U32(screen(p));
        }
        U32 event=hide?0x196ae292:perScreen?0x271af020:0xb6907664;
        sub_0a71ca0(&answer,nullptr,0,event,rec,id,&arg,&empty,&empty,&empty);
    };
    auto notify=[&](Process* obj,bool perScreen) {
        send(obj?obj->m_pHandle:nullptr,obj?obj->field_8c:0,perScreen);
    };
    bool perScreen=previous!=0;
    notify(Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(p,0x1748),at<U32>(p,0x1750)),perScreen);
    send(at<Unk_ProcessHandleRec*>(g_15f5110,8),at<U32>(g_15f5110,0x10),perScreen);
    slot<void>(at<void*>(p,0x1088),0x3a8,hide,hide || !perScreen);
    auto*& props=at<void*>(p,0xfe0);
    if(props) {
        U32 count=at<U32>(props,0x38);
        for(U32 i=0;i<count;i++) {
            auto* obj=sub_07a9990_prop(props,i);
            if(!hide) {
                if(!obj) continue;
                auto* draw=sub_07e0050(obj);
                if(draw && sub_0acf660(draw,0x92d65f24) && at<bool>(p,0x6e0)) continue;
            }
            notify(obj,previous!=0);
        }
    }
    if(hide) ++at<I32>(p,0x1374);
    else slot<void>(at<void*>(p,0x1198),0xa8);
    previous=visible;
    visible=1;
}



// @func 0x0054c180 sym=_Z11sub_054c180P9Character
void sub_054c180(Character* p)
{
    auto* local=sub_03ecb60(g_15d5d40,screen(p));
    if(!local || !sub_07be4e0(pad(p),0x78c6d73b,false)) return;
    auto* config=(const Unk_CameraConfig*)g_158a9b0;
    auto* camera=sub_028c7d0(screen(p),&config);
    if(!camera) return;
    auto* times=(const float*)LookupPointer(0x7d957133);
    if(!times) return;
    auto* target=slot<NdGameObject*>(camera,0x2f8);
    if(!target) return;
    auto handle=[](Process* obj){return Unk_ProcessHandle{obj->m_pHandle,obj->field_8c};};
    if(g_151dbf8.sub_038d380(0xb077386f,handle(target),nullptr)) {
        auto* tracker=sub_03f4800(g_15d5d40,target);
        if(!tracker) return;
        I32 index=-1;
        auto* buff=(U8*)sub_03898a0(tracker,0xb077386f,&index);
        if(!buff || index<0) return;
        auto* entry=sub_0382460(tracker,index);
        if(!entry) return;
        auto* name=sub_038ae20(local,tracker);
        auto* text=sub_0be50f0(&g_1a89460,at<U32>(entry,4));
        char message[128];
        sub_0be51e0(&g_1a89460,message,128,0x601e3e06,name,text,nullptr);
        auto texture=sub_0af6800(buff+0x18);
        I32 duration=1200;
        sub_0612d50((Unk_GameHud*)(g_1512a10+screen(p)*0x5f0),10,message,&texture,-1,&duration);
        return;
    }
    if(auto* spots=sub_07e27b0(target)) {
        auto* rec=sub_04b4140(g_1512a18+screen(p)*0x43a0,spots,false);
        if(rec && (rec[0x8c]&16)) {
            if(!g_151dbf8.sub_038d380(0xa42094f9,handle(p),nullptr)) return;
            auto* mode=at<void*>(p,0x2640);
            if(!mode || !slot<bool>(mode,0x48,at<void*>(p,0x2530))) return;
        }
    }
    auto invalid=[](void* obj) {return slot<bool>(obj,0x6c0) || slot<bool>(obj,0x6c8);};
    auto* character=(Process*)sub_07be6b0(target);
    if(character && invalid(character)) return;
    for(U32 i=0;i<8;i++)
        if(sub_0389de0(sub_03ec900(g_15d5d40,i),handle(target))) return;
    auto* clouds=sub_07c4000();
    Vec origin=p->m_boundFrame.GetLocatorWs().m_pos;
    Vec dest=target->m_boundFrame.GetLocatorWs().m_pos;
    if(clouds->sub_07c4330(origin,dest)) return;
    auto extra=[&](U32 key){return g_151dbf8.sub_038d490(key,handle(p),0,nullptr);};
    I32 base=int(times[character?0:1]*300);
    sub_0438ab0(handle(p),handle(target),frames(base+int(extra(0xd4bfae76)*300)));
    I32 duration=int(times[0]*300)+int(extra(0xd4bfae76)*300);
    Vec center=target->m_boundFrame.GetLocatorWs().m_pos;
    float radius=extra(0x8fd1072c);
    if(!(radius>1.17549435e-38f)) return;
    Vec tolerance(_mm_set1_ps(radius));
    U8 faction=at<U8>(p,0x178);
    auto nearby=[&](Process* obj,bool network) {
        if(!obj || obj==target || invalid(obj)) return;
        if(!g_1645f10.sub_07ce550(at<U8>(obj,0x178),faction)) return;
        Vec pos=at<BoundFrame>(obj,0xd0).GetLocatorWs().m_pos;
        if(!sub_06e0110(center,pos,tolerance)) return;
        if(network && g_151dbf8.sub_038d380(0xb077386f,handle(obj),nullptr)) return;
        sub_0438ab0(handle(p),handle(obj),frames(duration));
    };
    for(U32 i=0;i<8;i++) {
        auto* tracker=sub_03ec900(g_15d5d40,i);
        if(tracker) nearby(Unk_ProcessFromHandle(tracker->field_08,tracker->field_10),true);
    }
    Unk_NpcManagerAccess access;
    for(U32 i=0;i<access.m_pMgr->m_numNpc;i++) nearby(sub_00c9250(access.m_pMgr,i),false);
}


namespace {
void activeEvent(Process* dest,U32 event,Unk_BoxedValue a={},Unk_BoxedValue b={},Unk_BoxedValue c={})
{
    Unk_BoxedValue result,empty={};
    sub_0a71ca0(&result,nullptr,0,event,dest->m_pHandle,dest->field_8c,&a,&b,&c,&empty);
}

void queueActivePlayer(Character* p)
{
    volatile U64& lock=at<U64>(g_172ad80,0x2a30);
    for(U64 tries=1;lock || !__sync_bool_compare_and_swap(&lock,0,~U64(0));++tries) {
        if(tries>=10001) sub_0c823f0(1);
        _mm_pause();
    }
    _mm_lfence();
    auto append=[&](int count,int offset) {
        U8* entry=g_172ad80+offset+0x50*at<U32>(g_172ad80,count)++;
        at<Unk_ProcessHandleRec*>(entry,0)=p?p->m_pHandle:nullptr;
        at<U32>(entry,8)=p?p->field_8c:0;
    };
    append(0x2a0c,0x2018);
    append(0x2a10,0x2028);
    _mm_sfence();
    __sync_lock_test_and_set(&lock,0);
}
}

// @func 0x0054ca70
void sub_054ca70(Unk_PlayerStateBase* state)
{
    auto* p=(Character*)state->m_pOwner;
    U8* bytes=(U8*)p;
    if(!sub_0a7f180(p,0xf60bc7de)) sub_04a6750(p,0x35b2c66f);
    if((bytes[0x41]&0x40) && !g_15dee08[0x32]) {
        if(auto* lambda=(const Unk_ScriptLambda*)LookupPointerOrDefault(0x6e6f8a0c,nullptr)) {
            Unk_ScriptValue arg;
            arg.m_u64=p->field_a8;
            Unk_ScriptEvalChecked(lambda,0x6e6f8a0c,1,&arg);
        }
    }
    if(auto* other=slot<Process*>(p,0x720)) {
        at<I32>(p,0x11ec)=tick(p);
        at<Unk_ProcessHandleRec*>(p,0x11f0)=other->m_pHandle;
        at<U32>(p,0x11f8)=other->field_8c;
    }
    sub_04b0f50(p);
    auto* settings=(const U32*)sub_049dc90(p);
    auto* mode=(Unk_PlayerMoveMode*)(bytes+0x2528);
    if(settings[6]) sub_0474230(mode,settings[6]);
    if(settings[7]) sub_0474190(mode,settings[7]);
    sub_054c000(p);

    auto* joy=pad(p);
    int now=tick(p);
    I32& a=at<I32>(p,0x1024);
    I32& b=at<I32>(p,0x1028);
    constexpr I32 unset=I32(0xc0000000);
    if(sub_07be4e0(joy,0xb420e516,false)) a=now;
    if(sub_07be4e0(joy,0x42f684d3,false)) b=now;
    if(b!=unset && now-b>=11) {
        if(at<I32>(p,0x102c)<b) sub_04f5690(g_15eed78,0x515a604f,p,0,0,0);
        b=unset;
    }
    if(a!=unset && now-a>=11) {
        if(!sub_0a7f180(p,0x5ec9a3e7) && !sub_0a7f180(p,0xd69dcc37))
            sub_04f5690(g_15eed78,0x6769d558,p,sub_0a7f240(p),0,0);
        a=unset;
    }
    if(!sub_0a7f180(p,0xe0325b40)) sub_054bf80(p);
    state->vf_68();
    if(sub_07be4e0(joy,0xa84cd62c,false))
        if(auto* actor=slot<Process*>(at<void*>(p,0x1088),0x108,7))
            activeEvent(actor,0xa84cd62c);
    if(bytes[0x13a9]) {
        auto key=sub_09cd890(sub_09fad80(sub_07dcc00(p)));
        auto id=sub_09fbd50(sub_09fad80(sub_07dcc00(p)))->sub_09b6a20();
        if(key!=0x41c84248 && !sub_0a7f180(p,0x6bb69bff) && !sub_0a7f180(p,0x77adc34f) &&
           id!=0xf916afff && id!=0x7283658d) bytes[0x13a9]=0;
    }
    void* anim=sub_07dcc00(p);
    sub_0472bc0(mode,false);
    auto* listener=at<void*>(p,0x27c0);
    auto* health=at<void*>(p,0x3e8);
    if(listener && health) {
        U32 id=p->field_a8;
        float value=slot<float>(health,0x190);
        slot<void>(listener,0,id,value);
    }
    sub_046ce20(p);
    auto& collision=at<Unk_NdPlayerCollision>(p,0x1e30);
    if(collision.sub_07fd740()) activeEvent(p,0x91f4ca21);
    auto delta=collision.sub_07fb320(false).m_pos.m;
    delta[3]=1;
    at<Vec>(p,0xfb0).m+=delta;
    sub_054b9d0(p);
    sub_057ec70(bytes+0x27e0);
    sub_057eba0(bytes+0x27e0,p);
    sub_054b990(p);
    sub_054ca20(p);
    if(g_15f8988[0x36] && slot<bool>(at<void*>(p,0x1170),0x1e8)) p->m_boundFrame.GetLocatorWs();
    if(at<float>(g_15f5110,0x40)>10000) {
        U8 on=1;
        I32 duration=0;
        sub_0bca420(0x3385fa01,g_15f5110+0x16e,&on,100,&duration,1);
    }
    if(at<U64>(p,0x2ad0) &&
       ((sub_0534fe0(p)==1 && (sub_0a7f180(p,0xe1939f43) || sub_0a7f180(p,0xf60bc7de))) ||
        sub_0a7f180(p,0x12d842c0) || sub_0a7f180(p,0x7861af68))) {
        sub_09ce110(sub_09fad80(anim),255);
        slot<void>(p,0x9e8);
    }
    sub_04ccd00(p);
    float base=sub_09a3670();
    float level=slot<float>(at<U8*>(p,0x1080)+0x128,0x130)*100;
    sub_07edb50(bytes+0x1478,base>level?base:level,sub_07dcc00(p));

    auto update=[&](int offset,int method){slot<void>(at<void*>(p,offset),method);};
    update(0x1140,0x60);
    update(0x1088,0x398);
    update(0x1108,0x30);
    update(0x1090,0x38);
    update(0x1098,0x30);
    update(0x10a0,0x68);
    update(0x1080,0x30);
    if(at<void*>(p,0x10f0)) update(0x10f0,0x30);
    update(0x10f8,0x30);
    update(0x10e0,0x38);
    update(0x11c8,0x30);
    update(0x1170,0x90);
    update(0x10d8,0x78);
    if(slot<bool>(at<void*>(p,0x11c0),0x118,0xad62aa44))
        sub_0841560((Unk_NdMessageManager*)g_15ffd10,0xb8caa2df);
    sub_051ed60(p,slot<bool>(p,0x668));
    sub_04aeb10(p);
    sub_04ae760();
    auto* camera=sub_0748060(screen(p));
    sub_074a110(camera,(const Locator*)(g_1512b78+screen(p)*0x2e0),false);
    auto& count=at<U32>(p,0x136c);
    if(count>=8) count=0;
    else if(count) --count;
    sub_0549990(p);
    sub_0549b00(p);
    sub_054bc00(p);
    sub_054a460(p);
    if(p->m_boundFrame.GetLocatorWs().m_pos.m[1]<-175 && !sub_0a7f180(p,0x4f875693))
        slot<void>(p,0x9f0);
    sub_054a510(p);
    sub_054a6d0(p);

    Vec out;
    ((void(*)(Vec*,Character*))(*(void***)p)[0x890/8])(&out,p);
    float target=out.m[1];
    float dt=GetProcessDeltaTime(),k=dt*20;
    auto& vel=at<float>(p,0x1218);
    auto& pos=at<float>(p,0x121c);
    float decay=1/(1+k+k*(k*.48f)+k*(k*(k*.235f)));
    float diff=pos-target;
    float change=dt*(vel+20*diff);
    vel=decay*(vel-20*change);
    pos=target+decay*(diff+change);
    sub_04a5900(p);
    at<U32>(p,0x1480)=at<U32>(p,0x1484);
    auto loc=p->m_boundFrame.GetLocatorWs();
    sub_0c12300(g_1a93220,(const Unk_Vec3f*)&loc.m_pos);
    sub_054a800(p);
    sub_054a730(p);
    if(at<bool>(&g_1568970,0x1a)) bytes[0x1e24]=1;
    else {
        if(!bytes[0x1e24]) sub_054a9a0(p);
        bytes[0x1e24]=0;
    }
    sub_054b4b0(p);
    state->vf_58();
    if(slot<bool>(at<void*>(p,0x1100),0x50)) {
        sub_0c84610(2);
        sub_0c84640("HIT REACTIN VULN\n");
        sub_07bec40(p,0x11);
    }
    sub_04d5030(bytes+0x18a0,p);
    sub_04d5930(bytes+0x18a0,p);
    g_15f5110[0x138]=g_15f5110[0x192]=0;
    auto* data=sub_09fa7a0(sub_07dcc00(p));
    float value=*(const float*)(sub_0472b10(mode)+0x60);
    at<float>(data,0x84)=value*g_151dbf8.sub_038d6a0(0x8cfe1c46,0,1,nullptr);
    if(at<void*>(p,0x1158)) update(0x1158,0x68);
    update(0x1170,0x140);
    int clock=at<I32>(sub_0a74fc0(),0x10);
    at<I32>(sub_09fa7a0(anim),4)=clock;
    sub_07e99a0((U8*)state);
    slot<void>(slot<void*>(p,0x370),0x20);
    queueActivePlayer(p);
    sub_05f81a0(p);
    if(g_15f5110[0x1f9]) {
        if(void* obj=slot<void*>(p,0x718)) {
            U32 index=at<U32>(&g_160e650,0x14);
            if(at<U64>(at<void*>(obj,0x38),0x20+(index>>6)*8)&(U64(1)<<(index&63)))
                sub_0684e20(obj);
        }
    }
    sub_0566870(bytes+0x1e20,p);
    auto* ad=sub_09fa7a0(anim);
    at<I32>(ad,4)=tick(p);
    at<U32>(ad,0x14)=at<U32>(sub_09fa7b0(anim),4);
    auto* nav=(Unk_NavCharacter*)p;
    sub_054de30(bytes+0x12c0,nav);
    sub_054de30(bytes+0x1240,nav);
    if(tick(p)>at<I32>(p,0x1340)) clearTarget(bytes+0x12c0,nav);
    if(g_15f7682) {
        if(auto* sys=(Unk_AttachSystem*)sub_07e05f0(p)) {
            GetLocator(sys,FindPointIndexById(sys,0x9c4fb3b0));
            p->m_boundFrame.GetParentSpace();
            Vec discard;
            ((void(*)(Vec*,Character*))(*(void***)p)[0x768/8])(&discard,p);
        }
    }
    if(!g_15f7683[screen(p)]) {
        auto* config=(const Unk_CameraConfig*)g_158a9b0;
        if(sub_028c7d0(screen(p),&config))
            activeEvent(p,0x04a510f4,{0x3dcccccd,0,6},{0,0,3},{1,0,1});
        else activeEvent(p,0x06ab7515,{1,0,1});
    }
    sub_054ac60(p);
    bytes[0x2780]=0;
    sub_054b1c0(p);
    sub_04a41e0(p,GetProcessDeltaTime());
    if(g_15dee08[0x32]) sub_054c180(p);
    sub_0469c00(p);
    if(bytes[0x1850]) update(0x10a8,0xd0);
    sub_04b2f10(p);
}

namespace {
float unit(float x) {return x>0?(x<1?x:1):0;}

void updateLightBar(Character* p,void* health,bool dim)
{
    Unk_ScriptPointer ref={nullptr,-1,0xc33dfd56,nullptr};
    sub_002e8f0(&ref);
    auto* cfg=(U8*)Unk_ScriptPointerGet(&ref);
    if(!cfg || (at<U8>(p,0x5f0)&2) || g_15198f8.sub_00727f0()==5) {
        sub_0a4d280(screen(p),false);
        return;
    }
    float value=slot<float>(health,0x108);
    float scale=dim && !(at<float>(cfg,0xd8)>value)?32.f:128.f;
    float low=at<float>(cfg,0xe0);
    float t=unit((value-low)/(at<float>(cfg,0xdc)-low));
    auto a=_mm_loadu_ps((float*)(cfg+0xe4));
    auto b=_mm_loadu_ps((float*)(cfg+0xf4));
    auto dot=[](__m128 v){return v[2]+(v[0]+v[1]);};
    float angle=acosf(__builtin_fminf(1.f,__builtin_fmaxf(-1.f,dot(a*b))));
    float sine=sinf(angle);
    __m128 color;
    if(sine<1.17549435e-38f) {
        color=a*_mm_set1_ps(t)+b*_mm_set1_ps(1-t);
        float len2=dot(color*color);
        float inv=_mm_rsqrt_ss(_mm_set_ss(len2))[0];
        inv+=.5f*inv*(1-len2*(inv*inv));
        color=len2>1.e-30f?color*_mm_set1_ps(inv):a;
    } else {
        float first=sinf(angle*(1-t));
        float second=sinf(angle*t);
        float inv=_mm_rcp_ss(_mm_set_ss(sine))[0];
        inv+=inv*(1-inv*sine);
        color=(b*_mm_set1_ps(first)+a*_mm_set1_ps(second))*_mm_set1_ps(inv);
    }
    sub_0a4d160(screen(p),U8(int(scale*color[0])),U8(int(scale*color[1])),U8(int(scale*color[2])),2);
}

void updateHudNotice(Character* p,Unk_GameHud* hud)
{
    auto control=[&](){return at<void*>(p,0x1198);};
    if(slot<bool>(control(),0x58) && !slot<bool>(control(),0x80)) {
        float a=slot<float>(control(),0x60);
        sub_0610820(hud,a,slot<float>(control(),0x70));
    } else if(g_15dee08[0x32] && slot<bool>(control(),0xb8)) {
        if(slot<bool>(control(),0xc0)) {
            slot<void>(control(),0xc8);
            auto* other=slot<Process*>(control(),0xe8);
            if(!other) return;
            auto* local=sub_03f42e0(g_15d5d40,p);
            auto* remote=sub_03f4800(g_15d5d40,other);
            if(local && remote) {
                char message[128]={};
                sub_0be51e0(&g_1a89460,message,128,0xf2351d53,sub_038ae20(local,remote),nullptr,nullptr);
                auto texture=sub_0af54e0(0xbd1f2141,0);
                I32 duration=900;
                sub_0612d50((Unk_GameHud*)(g_1512a10+screen(p)*0x5f0),7,message,&texture,-1,&duration);
            }
        } else {
            slot<void>(control(),0xf0);
            if(slot<bool>(control(),0xb8)) {
                I32 n=slot<I32>(control(),0xe0);
                float progress=slot<float>(control(),0xd8);
                sub_0610820(hud,progress,float(n));
                if(progress>=1) slot<void>(control(),0xd0);
            }
        }
    }
}

void checkHudHint(Character* p)
{
    if(g_15dee08[0x32]) return;
    void* selected=slot<void*>(at<void*>(p,0x1088),0x110);
    if(!selected || tick(p)-at<I32>(&g_15198f8,0x28)<180001 ||
       tick(p)-at<I32>(&g_15198f8,0x2c)<540001 || slot<I32>(selected,0x6b8)) return;
    auto count=[&](U32 key){return slot<I32>(at<void*>(p,0x11c0),0xa8,key);};
    if(count(slot<U32>(selected,0x6b0))) return;
    void* collection=slot<void*>(at<void*>(p,0x1088),0x410);
    alignas(16) U8 entries[8][0x30];
    int n=sub_054efc0(collection,sub_06c1220(selected),(Unk_54efc0Entry*)entries,8);
    for(int i=0;i<n;++i) {
        U32 id=at<U32>(entries[i],0);
        if(id==sub_06c0f30(selected)) continue;
        if(at<I32>(entries[i],4)<=0) {
            void* def=sub_06bf260(id);
            if(!def || count(at<U32>(def,0x70))<=0) continue;
        }
        if(!slot<bool>(g_156a488,0x50)) {
            sub_0841560((Unk_NdMessageManager*)g_15ffd10,0xa0c69d0f);
            at<I32>(&g_15198f8,0x2c)=at<I32>(GetContextProcess()->field_b0,0x10);
        }
        break;
    }
}
}

// @func 0x005469d0
void sub_05469d0(Character* p)
{
    auto* hud=(Unk_GameHud*)(g_15ff120+screen(p)*0x5f0);
    auto controller=[&](){return at<void*>(p,0x1088);};
    slot<I32>(controller(),0x98);
    U8* data=at<U8*>(hud,0x568);
    slot<void>(controller(),0x400,data+0x20);
    slot<void>(controller(),0x408,data+0x2f0);
    float age=(tick(p)-at<I32>(p,0x2790))/300.f;
    sub_06107c0(hud,at<I32>(p,0x2794),at<I32>(p,0x27a0),unit(4*age),unit((1.5f-age)*2));
    at<U32>(data,0x5d4)=at<U32>(p,0x27ac);
    data[0x5c0]=slot<I32>(controller(),0x98)==5;
    __builtin_memcpy(data+0x5d8,(U8*)p+0x27b0,12);
    checkHudHint(p);
    at<float>(p,0x1730)-=GetProcessDeltaTime();
    at<float>(p,0x1734)-=GetProcessDeltaTime();
    auto input=[&](U32 id){
        return sub_07be4e0(pad(p),id,false) && at<float>(at<void*>(&g_1524a70,0x18),0x60)!=0 &&
               !g_15f5110[0xb8] && !at<U8>(&g_1568970,0x1a) && !sub_0a7f180(p,0x25d76468);
    };
    if(input(0xdaf287b0)) at<float>(p,0x1730)=1;
    if(input(0x65bf51c6)) at<float>(p,0x1734)=.1f;
    bool show=(slot<bool>(controller(),0x310) || g_15dee08[0x32]) && !g_15f5110[0xb9];
    if(slot<void*>(controller(),0x108,4) && !show) {
        for(int i=0;i<3 && !show;++i) {
            U8* row=data+0x830+i*0xc0;
            if(at<float>(row,0xb0)>0) {
                auto* def=sub_06be9d0(at<U32>(row,0));
                if(def && def->m_slotKind==2) show=true;
            }
        }
    }
    ((Unk_NdHud*)hud)->sub_0af4740(0x400);
    auto* health=at<void*>(p,0x3e8);
    auto frames=[&](int offset){
        I32 value;
        ((void(*)(I32*,void*))(*(void***)health)[offset/8])(&value,health);
        return value;
    };
    int a=slot<I32>(health,0xb0);
    int b=slot<I32>(health,0xa0);
    int c=slot<I32>(health,0xb8);
    int d=slot<I32>(health,0xc0);
    sub_06107f0(hud,a,b,c,d,frames(0x88)/300.f);
    at<float>(data,0x11d0)=g_15dee08[0x32]?at<float>(p,0x2784):slot<float>(at<void*>(p,0x1138),0x2d8);
    bool dim=sub_064c2b0();
    updateLightBar(p,health,dim);
    at<I32>(p,dim?0x1830:0x1834)=tick(p);
    float elapsed=(tick(p)-at<I32>(p,dim?0x1834:0x1830))/300.f;
    bool fade=dim?elapsed>10:elapsed<5;
    int first=frames(0x88);
    int second=frames(0x98);
    if(auto* obj=sub_0699380(slot<Process*>(controller(),0x108,7)))
        slot<void>(obj,0x768,data+0x12cc,data+0x12c8,data+0x12c4);
    at<float>(data,0x11c8)=slot<float>(p,0x9c8,true);
    at<float>(data,0x11cc)=slot<float>(p,0x9c8,false);
    auto photo=[](){return sub_02f0ba0(g_158bf10) && g_158bf10[0xd8];};
    void* clock=photo()?(void*)((U8*)g_156a480+0x1b0):p->field_b0;
    float& alpha=at<float>(p,0x1738);
    if(sub_0a7f240(p)!=0x3494d726) {
        float speed=2,goal=1;
        if(photo()) {
            speed=10;
            goal=0;
        } else if(!show && second>2099 && first>2399 && !at<U32>(g_15f5110,0x33c) &&
                  fade && !(1>at<float>(data,0x11d0)) &&
                  (sub_0056a20(g_156a488,2) || (slot<I32>(health,0xb0)>=40 &&
                   !sub_0a7f180(p,0x492861a1) && !sub_0a7f180(p,0x8934fe7e)))) {
            speed=.5f;
            goal=0;
        }
        float step=__builtin_fmaxf(0.f,speed*at<float>(clock,0x18));
        alpha+=__builtin_fmaxf(-step,__builtin_fminf(goal-alpha,step));
    }
    sub_0610840(hud,alpha);
    if(alpha>0) ((Unk_NdHud*)hud)->sub_0af4740(0x40);
    sub_0610820(hud,-1,0);
    updateHudNotice(p,hud);
    if(slot<bool>(p,0x6c0)) return;
    if(sub_028c6b0(screen(p)) && slot<bool>(sub_028c6b0(screen(p)),0x208)) {
        void* type=g_158ad80;
        U64 params=0;
        sub_028c780(screen(p),&type,0,&params,nullptr);
    }
    auto mark=[&](U32 mask){((Unk_NdHud*)(g_1512a10+screen(p)*0x5f0))->sub_0af4740(mask);};
    mark(0x200);
    slot<void>(at<void*>(p,0x11c0),0x188,data+0x1740);
    at<U32>(data,0x12d0)=at<U32>(p,0x27a4);
    at<U32>(data,0x12d4)=at<U32>(p,0x27a8);
    int start=at<I32>(p,0x2790);
    if(start && tick(p)-start<=450) mark(4);
    if(at<U8>(p,0x1401)&4) mark(0x1000000);
}
