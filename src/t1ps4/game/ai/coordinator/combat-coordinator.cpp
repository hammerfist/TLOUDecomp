// TU 236, game/ai/coordinator, 0x1dda10..0x1e1ca0, 56 functions. pending4.
#include "unk/ai-combat-236.h"


// @func 0x001dda10
void sub_01dda10(){
    const float a[]={-2,0,0,2,4,3,8,8,42,8,50,2};
    const float b[]={-2,0,0,4,4,6,8,15,42,15,50,4};
    __builtin_memcpy(g_157e040.knots,a,sizeof(a));
    __builtin_memcpy(g_157e084.knots,b,sizeof(b));
    g_157e040.size=g_157e084.size=6;
}


// @func 0x001ddaa0
float sub_01ddaa0(){return 8.f;}


// @func 0x001ddab0
Curve sub_01ddab0(){
    Unk_NpcManagerAccess access;
    auto mgr=access.m_pMgr;
    if(at<I32>(mgr,0)==1&&at<U32>(sub_00c9250(mgr,0),0xa8)==0x7a26270d)return g_157e040;
    return g_157e084;
}


// @func 0x001ddb80
void sub_01ddb80(C* c){
    at<U8*>(c,0)=g_1495408+16;
    baseCtor235(c,12,&at<Unk_CoordinatorRole>(c,0xc0),g_151a160);
    at<U8*>(c,0)=g_1495408+16;
    at<I32>(c,0xb4)=0;
    for(I32 i=0;i<12;++i){
        at<I32>(c,0xc0+40*i)=0;
        at<I32>(c,0xc4+40*i)=0;
    }
    for(I32 i=0;i<2;++i){
        auto& t=tracks(c)[i];
        for(auto& sample:t.samples)sample.frame=0;
        clear(&t.handle,0);
    }
}


// @func 0x001ddd30
void sub_01ddd30(C* c){c->Coordinator::~Coordinator();}


// @func 0x001ddd40
void sub_01ddd40(C* c){
    c->Coordinator::~Coordinator();
    ::operator delete(c);
}


// @func 0x001ddf90
void sub_01ddf90(Track* t){
    clear(&t->handle,0);
    t->flags&=~1;
    t->index=-1;
    t->lastRot.m=_mm_setr_ps(0,0,0,1);
    t->lastPos.m=_mm_setzero_ps();
    t->pos.m=_mm_setzero_ps();
    t->dir.m=_mm_setr_ps(1,0,0,0);
    for(auto& s:t->samples)s.frame=none;
}


// @func 0x001ddd60
void sub_01ddd60(C* c){
    c->Coordinator::vf_10();
    at<I32>(c,0xb4)=tick();
    at<U8>(c,0xb8)=0;
    at<U32>(c,0xb0)=0;
    const I32 durations[]={1500,0x70000000,1500,600,600};
    for(I32 i=0;i<12;++i){
        auto role=(U8*)c+0xc0+40*i;
        I32* entries=nullptr;
        if(i<5){
            entries=&at<I32>(c,0x2a0+64*i);
            for(I32 j=0;j<8;++j){
                entries[2*j]=j;
                at<float>(entries,8*j+4)=__FLT_MAX__;
            }
        }
        at<I32*>(role,8)=entries;
        at<I32>(role,4)=i<5?durations[i]:none;
        at<I32>(role,16)=0;
        at<I32>(role,0)=none;
    }
    sub_01ddf90(tracks(c));
    sub_01ddf90(tracks(c)+1);
}


// Ages of the entity's +0x78 stamp and of its sub_020ca10 stamp.  Their temporaries share one
// slot above the caller's locals in 0x1de010 (inlined helpers' slots) [V rbp-0x28].
static inline Unk_AiFrame Unk_EntityStamp78Age(Unk_AiEntity* entity)
{
    return sub_020c9f0(entity,at<Unk_AiFrame>(entity,0x78));
}
static inline Unk_AiFrame Unk_EntityCa10Age(Unk_AiEntity* entity)
{
    return sub_020c9f0(entity,sub_020ca10(entity,-1));
}

// @func 0x001de010
I32 sub_01de010(C* c,Character* n,I32 role){
    if(role==7){
        if(at<I32>(GetCombatParams(n),12)!=1)return 1;
    }else if(!role){
        auto entity=sub_009c740(n);
        if(!entity||!at<bool>(sub_00c4330(),0)
           ||Unk_EntityStamp78Age(entity).m_value<150
           ||Unk_EntityCa10Age(entity).m_value<1501||sub_020ec50(entity))return 1;
    }else return 1;
    I32 count=group(c).sub_01d4ff0();
    return count<=5?count:5;
}


// @func 0x001de130
void sub_01de130(C* c){
    if(sub_01df3e0(c))at<I32>(c,0xb4)=tick();
}


// @func 0x001de0e0
void sub_01de0e0(C* c){
    c->Coordinator::vf_28();
    sub_01de130(c);
    sub_01de160(tracks(c));
    sub_01de160(tracks(c)+1);
}


// @func 0x001de540
bool sub_01de540(C* c,Character* n,I32 role,I32* age){
    Unk_BoxedValue out{},args[4]{};
    args[0].m_type=3;
    args[0].m_value=role;
    sub_0a71ca0(&out,nullptr,0,0xa82efe15,n?n->m_pHandle:nullptr,n?n->field_8c:0,args,args+1,args+2,args+3);
    if(at<U8>(&out,0))return false;
    I32 minAge=*age;
    return c->Coordinator::vf_70(n,role,&minAge);
}


// @func 0x001de620
void sub_01de620(C* c,Unk_AiEntity* e){
    if(e)at<U8>(e,0x1fe)&=0x7f;
    at<U32>(c,0xb0)=e?at<U32>(e,0x20):0;
}


// @func 0x001de640
void sub_01de640(C* c,Character* n){
    if(auto entity=GetEntityByGuid(at<void*>(n,0xf40),at<U32>(c,0xb0)))at<U8>(entity,0x1fe)|=0x80;
}


// @func 0x001de670
bool sub_01de670(C* c,Unk_AiEntity* e){
    return at<U32>(c,0xb0)==at<U32>(e,0x20);
}


// @func 0x001df710
bool sub_01df710(C*){return false;}


// @func 0x001df720
bool sub_01df720(C*,Character* n){return sub_00c2390(n,3);}


// @func 0x001e0a30
Track* sub_01e0a30(C* c,H h){return valid(h)?find(c,h):nullptr;}


// @func 0x001e0a90
const Track* sub_01e0a90(C* c,H h){return valid(h)?find(c,h):nullptr;}


// @func 0x001e0e30
void sub_01e0e30(C* c,H h){
    if(auto track=find(c,h))sub_01ddf90(track);
}


// @func 0x001e0fc0
bool sub_01e0fc0(Track* t,V* out){
    if(!(t->flags&1))return false;
    out[0]=t->pos;
    out[1]=sub_0c6e0b0(t->dir);
    return true;
}


// @func 0x001e1580
void sub_01e1580(Track* t,const V* pos,const V* dir,Unk_AiFrame stamp){
    t->flags|=1;
    t->index=(t->index+1)%4;
    auto& s=t->samples[t->index];
    s.pos=*pos;
    s.dir=*dir;
    s.frame=stamp.m_value;
}


// @func 0x001e15f0
Unk_AiFrame sub_01e15f0(C* c){return frame(tick()-at<I32>(c,0xb4));}


// @func 0x001e1900
I32 sub_01e1900(C*,char* out,U32 cap){return snprintf(out,cap,"combat coordinator");}


// @func 0x001e1920
void sub_01e1920(C*){}


// @func 0x001e1b90
bool sub_01e1b90(Track* t,V* pos,V* dir){
    if(!(t->flags&1))return false;
    Vec q=t->lastRot.m;
    if((_mm_movemask_ps(_mm_cmpeq_ps(t->lastPos.m,_mm_setzero_ps()))&7)==7&&
       _mm_movemask_ps(_mm_cmpeq_ps(q,_mm_setr_ps(0,0,0,1)))==15)return false;
    *pos=t->lastPos;
    auto x=UnkV_Splat0(q),y=UnkV_Splat1(q),z=UnkV_Splat2(q),w=UnkV_Splat3(q);
    auto axis=_mm_unpackhi_ps(_mm_unpackhi_ps(x*z+w*y,_mm_setzero_ps()-(x*x+y*y)),y*z-w*x);
    dir->m=axis+axis+_mm_setr_ps(0,0,1,0);
    return true;
}


// @func 0x001e1c40
void sub_01e1c40(){}


// @func 0x001e1c50
I32 Coordinator::vf_40(){return 0;}


// @func 0x001e1c60
void Coordinator::vf_60(){}


// @func 0x001e1c70
void Coordinator::vf_78(){}


// @func 0x001e1c80
I32 Coordinator::vf_80(void*,I32 role){return role;}


// @func 0x001e1c90
void Coordinator::vf_88(){}


// @func 0x001e1ca0
I32 Coordinator::vf_90(){return 0;}


// @func 0x001de680
bool sub_01de680(C* c,H h){
    Unk_ScopedProcessWriteLock lock("",0,"");
    auto& members=group(c);
    for(auto i=members.sub_01d57d0(),end=members.sub_01d5920();i!=end;++i){
        auto n=npc(i);
        if(at<U8>(n,0x494)&2)continue;
        auto e=sub_021cab0(at<void*>(n,0xf40),h);
        if(e&&sub_020d100(e))return true;
    }
    return false;
}


// @func 0x001de7e0
bool sub_01de7e0(C* c){
    Unk_ScopedProcessWriteLock lock("",0,"");
    auto& members=group(c);
    for(auto i=members.sub_01d57d0(),end=members.sub_01d5920();i!=end;++i){
        auto n=npc(i);
        if(at<U8>(n,0x494)&2)continue;
        auto e=sub_009c740(n);
        if(e&&(at<U8>(e,0x1ff)&16))return true;
    }
    return false;
}


// @func 0x001dec30
Unk_AiFrame sub_01dec30(void* obj){
    Unk_ScopedProcessWriteLock lock("",0,"");
    auto& members=group((C*)obj);
    I32 result=0x70000000;
    for(auto i=members.sub_01d57d0(),end=members.sub_01d5920();i!=end;++i){
        auto e=sub_009c740(npc(i));
        if(e&&at<U32>(e,0x48)-3<=1)result=0;
    }
    return frame(result);
}


// @func 0x001ded80
Unk_AiFrame sub_01ded80(void* obj,H h){
    Unk_ScopedProcessWriteLock lock("",0,"");
    auto& members=group((C*)obj);
    I32 result=0x70000000;
    for(auto i=members.sub_01d57d0(),end=members.sub_01d5920();i!=end;++i){
        auto e=sub_00bab90(npc(i),h);
        if(!e||at<U32>(e,0x48)-3>1)continue;
        I32 age=sub_020c9f0(e,sub_020b3c0(e,-1)).m_value;
        if(age<result)result=age;
        age=sub_020c9f0(e,at<Unk_AiFrame>(e,0x54)).m_value;
        if(age<result)result=age;
    }
    return frame(result);
}


// @func 0x001df3e0
bool sub_01df3e0(C* c){
    auto& members=group(c);
    for(auto i=members.sub_01d57d0(),end=members.sub_01d5920();i!=end;++i)
        if(sub_00c14a0(npc(i)))return true;
    return false;
}


// @func 0x001df730
bool sub_01df730(C* c){
    auto& members=group(c);
    for(auto i=members.sub_01d57d0(),end=members.sub_01d5920();i!=end;++i){
        auto n=npc(i);
        if(!slot<bool>(n,0x740)&&!sub_00b74e0(n))return true;
    }
    return false;
}


// @func 0x001def60
bool ShouldApproach(C* c,Character* n){
    auto e=sub_009c740(n);
    RECON_ASSERT(e,"pTargetEntity",COMBAT236_FILE,"ShouldApproach",0x1b6);
    if(sub_009f880(n)&&!slot<bool>(n,0xd20))return false;
    if(sub_020ec50(e)||sub_021de90(at<void*>(n,0xf40))->sub_0200350())return true;
    I32 age=sub_01ded80(c,at<H>(e,0x38)).m_value;
    if(sub_01df0c0(c,n))return false;
    if(sub_00c14a0(n))return !slot<bool>(n,0x740)||!sub_020d100(e);
    if(sub_01df3e0(c)&&(!sub_01de920(c)||c->sub_01e31f0(1)))return false;
    return age/300.f>30.f;
}


// @func 0x001e0740
bool sub_01e0740(C* c){
    const auto& members=group(c);
    for(I32 i=0;i<8;++i){
        auto n=(Character*)members.GetMember(i);
        if(!n||slot<bool>(n,0x6c0)||sub_009cde0(n))continue;
        if(auto e=sub_009c740(n)){
            V cur=sub_020cc60(e);
            V pos=sub_020b6c0(e,cur);
            if(sub_0860500(sub_00b8630(n),&pos,nullptr,.5f))return true;
        }
    }
    return false;
}


// @func 0x001e0f00
bool sub_01e0f00(C* c,H h,V* out){
    auto t=sub_01e0a30(c,h);
    return t&&sub_01e0fc0(t,out);
}


// @func 0x001e0c90
void sub_01e0c90(Track* t,H h){
    t->handle=h;
    t->flags|=1;
    auto p=resolve(&h,0);
    if(auto player=sub_049c990(p)){
        V pos=at<BoundFrame>(p,0xd0).GetLocatorWs().m_pos;
        auto loc=sub_074a020(at<I32>(player,0x27d4));
        V dir=direction(at<Vec>(&loc,16));
        dir.m[1]=0;
        t->lastRot=sub_0c6e230(dir,V(_mm_setr_ps(0,1,0,0)),true);
        t->lastPos=t->pos=pos;
        t->dir=dir;
    }
}


// @func 0x001e0af0
Track* sub_01e0af0(C* c,H h){
    if(!resolve(&h,0)||!is(Unk_ProcessFromHandleNoCheck(h.m_pRec),&g_1645530))return nullptr;
    for(I32 i=0;i<2;++i){
        auto t=tracks(c)+i;
        if(!valid(t->handle)){
            sub_01e0c90(t,h);
            return t;
        }
    }
    return nullptr;
}


// @func 0x001e1010
void sub_01e1010(C* c,Character* n){
    c->Coordinator::vf_50(n);
    auto h=handle(slot<Process*>(n,0xb90));
    if(slot<Process*>(n,0xb90)&&is(slot<Process*>(n,0xb90),&g_1645530)&&valid(h)&&!find(c,h))
        sub_01e0af0(c,h);
}


// @func 0x001e10f0
void sub_01e10f0(C* c,Character* n){
    c->Coordinator::vf_48(n);
    Unk_ScopedProcessWriteLock lock("",0,"");
    auto& members=group(c);
    auto i=members.sub_01d57d0(),end=members.sub_01d5920();
    auto h=slot<H>(n,0xb98);
    if(!valid(h)||!find(c,h))return;
    for(;i!=end;++i){
        auto m=npc(i);
        if(m==n)continue;
        auto other=slot<H>(m,0xb98);
        if(other.m_pRec==h.m_pRec&&other.m_id==h.m_id)return;
    }
    sub_01e0e30(c,h);
}


// @func 0x001e1390
void sub_01e1390(C* c,H h,void*,const V* heading){
    auto p=resolve(&h,0);
    auto t=p?sub_01e0a30(c,handle(p)):nullptr;
    if(t&&is(p,g_15dfea8)){
        V dir=*heading;
        dir.m[1]=0;
        V pos=at<BoundFrame>(p,0xd0).GetLocatorWs().m_pos;
        sub_01e1580(t,&pos,&dir,frame(p->field_b0->m_frame));
    }
}


// @func 0x001de920
bool sub_01de920(C* c){
    auto& members=group(c);
    for(auto i=members.sub_01d57d0(),end=members.sub_01d5920();i!=end;++i){
        auto n=npc(i);
        if(c->sub_01e2480(n,1))continue;
        if(!sub_00c2390(n,3)||!sub_00c2390(n,4))return false;
        auto e=sub_009c740(n);
        if(e&&sub_020d100(e)&&!sub_00c14a0(n))return false;
        auto a=GetAssignedPost(n,3);
        auto b=GetAssignedPost(n,4);
        auto post=sub_06dab00(&a)?&a:sub_06dab00(&b)?&b:nullptr;
        if(!post)return false;
        V pos=sub_06da820(post);
        if(length(at<BoundFrame>(n,0xd0).GetLocatorWs().m_pos.m-pos.m)>=2.f)return false;
    }
    return true;
}


// @func 0x001df0c0
bool sub_01df0c0(C* c,Character* n){
    auto& members=group(c);
    I32 count=0;
    for(auto i=members.sub_01d57d0(),end=members.sub_01d5920();i!=end;++i){
        auto m=npc(i);
        if(m==n||!sub_009c740(m)||!sub_009c740(n)||!sub_020d100(sub_009c740(m)))continue;
        if(!resolve(sub_009c740(m),0x38))continue;
        auto other=resolve(sub_009c740(m),0x38);
        if(other==resolve(sub_009c740(n),0x38))count+=sub_00ba380(m);
    }
    return count>0;
}


// @func 0x001df4e0
Unk_AiPostRef sub_01df4e0(C* c,Character* n){
    Unk_AiPostRef post{};
    at<I32>(&post,0x10)=-1;
    at<I32>(&post,0x38)=-1;
    if(!slot<bool>(n,0x740))return GetAssignedPost(n,3);
    if(at<I32>(GetCombatParams(n),12))return GetAssignedPost(n,4);
    if(at<bool>(GetCombatParams(n),0x22))post=GetAssignedPost(n,3);
    if(!at<bool>(GetCombatParams(n),0x21))return post;
    if(sub_06dab00(&post)&&(at<float>(&post,0x14)>=.01f||group(c).sub_01d69e0()>2))return post;
    auto e=sub_009c740(n);
    bool assigned=sub_06dab00(&post);
    if(e&&!assigned&&!sub_020d100(e)){
        V pos=sub_020b6c0(e,sub_020cc60(e));
        if(sub_0860500(sub_00b8630(n),&pos,nullptr,.5f))return GetAssignedPost(n,4);
    }
    return post;
}


// @func 0x001df850
bool sub_01df850(C* c,Character* n){
    auto e=sub_009c740(n);
    V pos=sub_020b6c0(e,sub_020cc60(e));
    Vec heading=norm(pos.m-at<BoundFrame>(n,0xd0).GetLocatorWs().m_pos.m);
    auto& members=group(c);
    for(auto i=members.sub_01d57d0(),end=members.sub_01d5920();i!=end;++i){
        auto m=npc(i);
        if(m==n)continue;
        V other=at<BoundFrame>(m,0xd0).GetLocatorWs().m_pos;
        if(length(other.m-at<BoundFrame>(n,0xd0).GetLocatorWs().m_pos.m)>6.f)continue;
        Vec velocity=at<Vec>(m,0x230);
        if(length(velocity)>=.5f&&UnkV_Dot3(norm(velocity),heading)[0]>=.4f)return true;
    }
    return false;
}


// @func 0x001e0810
void sub_01e0810(C* c,Unk_AiEntity* source){
    auto h=at<H>(source,0x38);
    if(!valid(h))return;
    for(I32 i=0;i<8;++i){
        if(auto n=(Character*)group(c).GetMember(i)){
            if(auto e=sub_00bab90(n,h))sub_021b5b0(at<void*>(n,0xf40),e);
        }
    }
}


// @func 0x001e1620
void sub_01e1620(C* c,H old,H next){
    auto& members=group(c);
    auto i=members.sub_01d57d0(),end=members.sub_01d5920();
    if(valid(old)&&find(c,old)){
        for(;i!=end;++i){
            auto n=Unk_ProcessFromHandleNoCheck(at<H>(i.m_pGroup,8+i.m_index*16).m_pRec);
            auto other=handle(slot<Process*>(n,0xb90));
            if(old.m_pRec==other.m_pRec&&old.m_id==other.m_id)break;
        }
        if(!(i!=end))sub_01e0e30(c,old);
    }
    if(valid(next)&&!find(c,next))sub_01e0af0(c,next);
}


// @func 0x001e1930
float sub_01e1930(Track* t,V* pos,V* dir){
    if(!(t->flags&1))return 0;
    auto p=Unk_ProcessFromHandleNoMark(t->handle.m_pRec,t->handle.m_id);
    if(!p)return 0;
    Vec a=_mm_setzero_ps(),b=_mm_setzero_ps();
    float weight=0;
    for(auto& s:t->samples){
        if(s.frame==none)continue;
        I32 now=p->field_b0->m_frame;
        if(now-1500>=s.frame)continue;
        float w=1.f-(now-s.frame)/1500.f;
        weight+=w;
        a+=s.pos.m*_mm_set1_ps(w);
        b+=s.dir.m*_mm_set1_ps(w);
    }
    pos->m=a;
    dir->m=b;
    return weight;
}


// @func 0x001de160
void sub_01de160(Track* t){
    if(!(t->flags&1))return;
    auto p=Unk_ProcessFromHandleNoMark(t->handle.m_pRec,t->handle.m_id);
    if(auto player=sub_049c990(p)){
        V pos=at<BoundFrame>(p,0xd0).GetLocatorWs().m_pos;
        Vec velocity=at<Vec>(p,0x230);
        Vec square=velocity*velocity;
        float speed=UnkV_SafeSqrt(UnkV_Splat0(square)+UnkV_Splat2(square))[0];
        auto loc=sub_074a020(at<I32>(player,0x27d4));
        V dir=direction(at<Vec>(&loc,16));
        dir.m[1]=dir.m[3]=0;
        V rot=sub_0c6e230(dir,V(_mm_setr_ps(0,1,0,0)),true);
        Vec blend=_mm_set1_ps(speed>3?.5f:.1f);
        Vec nextPos=t->lastPos.m+blend*(pos.m-t->lastPos.m);
        V nextRot=sub_0cd19b0(V(t->lastRot),rot,V(blend));
        t->lastPos.m=nextPos;
        t->lastRot=nextRot;
    }
    V pos{},dir{},last{},heading{};
    float weight=sub_01e1930(t,&pos,&dir);
    if(!(weight>0)){
        pos.m=dir.m=_mm_setzero_ps();
        weight=0;
    }
    if(sub_01e1b90(t,&last,&heading)){
        weight+=1;
        pos.m+=last.m;
        dir.m+=heading.m;
    }
    if(weight>0){
        Vec scale=UnkV_RecipNR(_mm_set1_ps(weight));
        t->pos.m+=(pos.m*scale-t->pos.m)*_mm_set1_ps(.05f);
        t->dir.m+=(dir.m*scale-t->dir.m)*_mm_set1_ps(.05f);
    }
}


// @func 0x001dfb70 sym=_Z11sub_01dfb70P11CoordinatorP9Characteri
float sub_01dfb70(C* c,Character* n,I32 role){
    const float reject=__FLT_MAX__;
    I32 index=group(c).sub_01d5c20(n,nullptr);
    bool special=sub_00b74e0(n);
    auto assigned=[&](I32 r){
        auto info=(U8*)c+0xc0+40*r;
        for(I32 i=0;i<at<I32>(info,16);++i)
            if(at<I32>(info,20+4*i)==index)return true;
        return false;
    };
    auto distance=[](Unk_AiEntity* entity){
        auto pos=sub_020cc60(entity);
        auto owner=resolve(entity,0x10);
        return length(pos.m-at<BoundFrame>(owner,0xd0).GetLocatorWs().m_pos.m);
    };
    auto inside=[&](Unk_AiEntity* entity){
        auto pos=sub_020b6c0(entity,sub_020cc60(entity));
        return sub_0860500(sub_00b8630(n),&pos,nullptr,.5f);
    };
    auto knowledge=at<void*>(n,0xf40);
    switch(role){
    case 0:{
        auto req=(AiRequest*)((at<U64>(n,0xf88)+47)&~U64(15));
        if(req->sub_0238000())return reject;
        if(assigned(0))return -reject;
        if(assigned(1)||sub_021efd0(knowledge))return reject;
        auto entity=sub_009c740(n);
        if(!entity)return reject;
        if(!sub_021de90(knowledge)->sub_01ffe00()&&slot<bool>(n,0x740)
            &&sub_020c9f0(entity,sub_020b3c0(entity,-1)).m_value<=1800)return reject;
        auto post=sub_01df4e0(c,n);
        if(!sub_06dab00(&post))return reject;
        V pos=sub_06da820(&post);
        if(length(at<BoundFrame>(n,0xd0).GetLocatorWs().m_pos.m-pos.m)<2.f)return reject;
        float range=distance(entity);
        return (special?20.f:sub_00c14a0(n)?-100.f:-0.f)-range;
    }
    case 1:{
        auto entity=sub_009c740(n);
        auto target=entity?resolve(entity,0x38):nullptr;
        if(!target||!sub_0bebb00(at<Unk_TypeRecord*>(target,0x38),0xf7eda26f))return reject;
        if(!at<bool>(GetCombatParams(n),0x14)&&!c->sub_01e2480(n,10))return reject;
        if(special||sub_01df3e0(c)||!slot<bool>(n,0xd20))return reject;
        I32 elapsed=n->field_b0->m_frame-at<I32>(n,0xf98);
        if(elapsed<I32(at<float>(sub_00c4330(),4)*300.f)||!(at<U8>(n,0xcd8)&32))return reject;
        bool current=c->sub_01e2480(n,1);
        float score=at<float>(n,0x4270);
        float ratio=score/at<float>(n,0x4274);
        if(ratio>3&&!at<bool>(GetCombatParams(n),0x17))return reject;
        if(ratio>2&&!current)score*=10;
        return current?score*.75f:score;
    }
    case 2:{
        auto entity=sub_009c740(n);
        if(!entity||!inside(entity))return reject;
        if(c->sub_01e2480(n,2))return -reject;
        return (sub_00b74e0(n)?100.f:0.f)+distance(entity);
    }
    case 3:{
        AiThreatGroup threats;
        threats.sub_01ffa00();
        auto skill=sub_0276670(at<void*>(n,0xf10),21);
        auto entity=sub_0246f60(skill,(Unk_Npc*)n);
        if(!entity&&!sub_00a48e0((Unk_Npc*)n))return reject;
        bool alternate=c->sub_01e2480(n,2);
        if(c->sub_01e2480(n,3))return -reject;
        float score=alternate?1000.f:0.f;
        if(c->sub_01e2480(n,1))score=500;
        for(I32 pass=0;pass<2;++pass){
            Unk_Targetable* targets[255];
            U32 size=g_15e1f70[0].sub_04b7a70(targets,255,true,true);
            for(U32 i=0;i<size;++i)
                if(targets[i]->sub_07b0b00()==n)score-=20;
        }
        if(entity)return inside(entity)?score+distance(entity):reject;
        auto pos=sub_00a4850((Unk_Npc*)n).m_pos;
        if(!sub_0860500(sub_00b8630(n),&pos,nullptr,.5f))return reject;
        pos=sub_00a4850((Unk_Npc*)n).m_pos;
        return score+length(pos.m-at<BoundFrame>(n,0xd0).GetLocatorWs().m_pos.m);
    }
    case 4:{
        AiThreatGroup first,second;
        first.sub_01ffa00();
        sub_021e600(knowledge,&first);
        second.sub_01ffa00();
        sub_021eef0(knowledge,&second);
        if(!first.sub_01ffbd0()&&!second.sub_01ffbd0())return reject;
        auto entity=first.sub_01ffb10();
        if(sub_0649970()!=3&&second.sub_01ffbd0()>0)entity=second.sub_01ffb10();
        return entity?distance(entity):reject;
    }
    default:return reject;
    }
}
