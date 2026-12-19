// TU 206, game/ai, 0x1a2f50..0x1a76e0, 27 functions. pending4.

#include "unk/ai-vision-controller.h"

using namespace Vision206;

// @func 0x001a3030
void sub_01a3030(void* p)
{
    at<Unk_ProcessHandleRec*>(p,0x808)=nullptr;
    at<U32>(p,0x810)=0;
    at<U16>(p,0x858)=0;
    at<U32>(p,0x85c)=0;
    at<U16>(p,0x85a)=at<U16>(g_15761d0,0x13c);
    at<U32>(p,0x800)=0;
    for(int i=0;i<128;++i){
        at<Unk_ProcessHandleRec*>(p,i*16)=nullptr;
        at<U32>(p,i*16+8)=0;
    }
    at<U32>(p,0x860)=0;
    __builtin_memset((U8*)p+0x818,0,32);
    __builtin_memset((U8*)p+0x848,0,16);
}

// @func 0x001a2f50
void sub_01a2f50(void* p)
{
    at<void*>(p,0x838)=nullptr;
    at<U32>(p,0x840)=0;
    sub_01a3030(p);
}

// @func 0x001a3250
void sub_01a3250(void* p)
{
    auto n=Unk_ProcessFromHandle(at<Unk_ProcessHandle>(p,0x808));
    auto record=LookupPointer(0x5bfca00e);   // its table (+0x10) is read again for each lookup [V 0x1a3308, 0x1a3333]
    auto& fallback=at<const void*>(p,0x850);
    const U32 key=slot<U32>(n,0xc18);   // Q14: called before the table is read
    fallback=(const void*)sub_0bc4820(at<const Unk_DcMap*>(record,16),key);
    if(!fallback)fallback=(const void*)sub_0bc4820(at<const Unk_DcMap*>(record,16),0xf19e22dc);
    at<const void*>(p,0x848)=nullptr;
    U32 id=at<U32>(p,0x860);
    if(id)at<const void*>(p,0x848)=(const void*)sub_0bc4820(at<const Unk_DcMap*>(record,16),id);
}

// @func 0x001a30c0
bool sub_01a30c0(void* p,Character* n)
{
    sub_01a3030(p);
    at<U32>(p,0x840)=0;
    // Q14: both handle words are chosen first and stored once [V 0x1a314a: xor eax; mov ecx, 0].
    U32 handleId=0;
    Unk_ProcessHandleRec* rec=nullptr;
    if(n){
        rec=at<Unk_ProcessHandleRec*>(n,0x78);
        handleId=at<U32>(n,0x8c);
    }
    at<Unk_ProcessHandleRec*>(p,0x808)=rec;
    at<U32>(p,0x810)=handleId;
    at<void*>(p,0x838)=nullptr;
    RECON_ASSERT(at<void*>(n,0xec8),"m_pSpawnInfo",".\\game/ai/agent/npc.h","GetSpawnInfo",0x300);
    U32 id=at<U32>(at<void*>(n,0xec8),0x20);
    if(!id){
        RECON_ASSERT(at<void*>(n,0x1040),"m_pInfo",".\\game/ai/skill/archetype.h","GetInfo",0x24);
        id=at<U32>(at<void*>(n,0x1040),0x98);
    }
    at<U32>(p,0x860)=id;
    sub_01a3250(p);
    return true;
}

// @func 0x001a3390
bool sub_01a3390(void* p)
{
    return at<U16>(p,0x858)>=at<U32>(p,0x800);
}

// @func 0x001a3350
void sub_01a3350(void* p)
{
    auto rec=at<Unk_ProcessHandleRec*>(p,0x808);
    U32 id=at<U32>(p,0x810);
    if(rec&&id&&rec->m_pProcess&&rec->m_pProcess->field_8c==id&&sub_01a3390(p))
        sub_01a33b0(p);
}

// @func 0x001a43a0
const Unk_AiVisionSettings* sub_01a43a0(void* p)
{
    if(!owner(p))return nullptr;
    auto custom=at<const Unk_AiVisionSettings**>(p,0x848);
    auto fallback=at<const Unk_AiVisionSettings**>(p,0x850);
    U32 mode=at<U32>(p,0x840);
    if(mode==1){
        if(custom&&custom[1])return custom[1];
        if(fallback)return fallback[1];
        mode=2;
    }
    if(mode==2){
        if(custom&&custom[2])return custom[2];
        if(fallback)return fallback[2];
    }
    if(custom&&custom[0])return custom[0];
    return fallback?fallback[0]:nullptr;
}

// @func 0x001a68f0
U32 sub_01a68f0(Character* n)
{
    if(!n)return 0;
    Vec velocity=at<V>(n,0x230).m;
    U32 flags=UnkV_Dot3(velocity,velocity)[0]<2;
    if(sub_0bebb00((Unk_TypeRecord*)n->field_38,0xa5a63e9b)&&sub_0473060((Unk_PlayerMoveMode*)((U8*)n+0x2528)))flags+=2;
    return flags;
}

// @func 0x001a7590
void sub_01a7590(void*){}

// @func 0x001a75a0
void sub_01a75a0(void*){}

// @func 0x001a75b0
bool sub_01a75b0(void* p,U32 id)
{
    at<U32>(p,0x860)=id;
    sub_01a3250(p);
    // Selected on the id rather than compared [V 0x1a75da].
    return id ? at<void*>(p,0x848)!=nullptr : at<void*>(p,0x848)==nullptr;
}

// @func 0x001a75f0
bool sub_01a75f0(Character* n)
{
    if(sub_0bebb00((Unk_TypeRecord*)n->field_38,0xf7eda26f)){
        if(slot<bool>(n,0x668))return true;
        U32 state=at<U32>(n,0x5a0);
        return state==1||state==21||state==6;
    }
    auto nav=(Unk_NavCharacter*)n;
    return Unk_TypeRecordIsA(n->field_38,g_167af58)&&
        (sub_086a2e0(nav)==2||sub_00c81c0(sub_0868840(nav)));
}

// @func 0x001a7690
bool sub_01a7690(Character* n)
{
    if(sub_0bebb00((Unk_TypeRecord*)n->field_38,0xf7eda26f)&&slot<bool>(n,0x750)&&slot<bool>(n,0x740))return true;
    return false;
}

// @func 0x001a76e0
Samples* sub_01a76e0(Samples* dst,const Samples* src)
{
    for(int i=0;i<32;++i)dst->ids[i]=src->ids[i];
    // Q14: copy the weights as a block between the two element-wise copies.
    __builtin_memmove(dst->weights, src->weights, sizeof(dst->weights));
    for(int i=0;i<32;++i)dst->points[i]=src->points[i];
    dst->count=src->count;
    return dst;
}


// @func 0x001a3830
U32 sub_01a3830(void* p)
{
    if(!owner(p)||!at<U16>(p,0x85a))return 0;
    U32 total=0;
    for(U32 i=at<U16>(p,0x858);i<at<U32>(p,0x800)&&total<at<U16>(p,0x85a);++i){
        auto obj=Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(p,i*16),at<U32>(p,i*16+8));
        if(obj)total+=sub_01a39b0(p,(Character*)obj,nullptr);
    }
    return total;
}

// @func 0x001a5a10
V sub_01a5a10(Character* n,bool force)
{
    if(!n)return V(_mm_setzero_ps());
    bool flagged=Unk_TypeRecordIsA(n->field_38,g_156feb0)&&(at<U8>(n,0x494)&2);
    bool character=Unk_TypeRecordIsA(n->field_38,&g_1645530);
    if(!force&&(flagged||at<U32>(n,0x30)==0xa5a63e9b)){
        U32 joint=(sub_0a7f180(n,0xd69dcc37)||(character&&at<U32>(n,0x5a0)==11))?0xb7483642:0x3664cf97;
        Locator loc;
        ((void(*)(Locator*,Character*,U32))at<void**>(n,0)[0x258/8])(&loc,n,joint);
        return loc.m_pos;
    }
    if(character){
        auto pack=slot<void*>(n,0x850);
        if(pack&&at<U32>(pack,8)==0xac710200&&at<U32>(n,0x5a0)==1){
            auto parent=at<BoundFrame>(pack,0x20).GetParentSpace();
            V point;
            ((void(*)(V*,void*))at<void**>(pack,0)[0x70/8])(&point,pack);
            return V(parent->m_pos.m+UnkQ_Rotate(parent->m_rot.m,point.m));
        }
    }
    if(sub_07e27b0(n)&&(at<U8>(sub_07e27b0(n),0x2d0)&1))return at<V>(sub_07e27b0(n),0);
    if(auto draw=sub_07e0050(n))return at<V>(sub_0acf4e0(draw),0);
    return at<BoundFrame>(n,0xd0).GetLocatorWs().m_pos;
}

// @func 0x001a5c70
U32 sub_01a5c70(void* p)
{
    auto entries=at<U8*>(p,0x838);
    if(entries)
        for(U32 i=0;i<at<U16>(p,0x85a);++i)
            if(!(entries[3*i+2]&128))return sizeof(Unk_VisionUnit);
    return 0;
}

static void consume206(void* p,bool secondary)
{
    auto& result=at<Unk_VisionResultEntry*>(p,secondary?0x830:0x828);
    if(!result)return;
    auto& a=at<U64>(p,0x818);
    auto& b=at<U64>(p,0x820);
    a=secondary?a|result->m_bitsA:result->m_bitsA;
    b=secondary?b|result->m_bitsB:result->m_bitsB;
    if(auto n=owner(p)){
        if(sub_00bb500(n))b=secondary?b|a:a;
        if(Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(n,0x1070),at<U32>(n,0x1078)))
            a=b=0xffff;
    }
    result=nullptr;
}

// @func 0x001a72d0
void sub_01a72d0(void* p){consume206(p,false);}

// @func 0x001a7430
void sub_01a7430(void* p){consume206(p,true);}


// @func 0x001a33b0
void sub_01a33b0(void* p)
{
    at<U16>(p,0x858)=0;
    at<U8>(p,0x85c)=at<U8>(p,0x85d);
    at<U8>(p,0x85e)=at<U8>(p,0x85f);
    at<U8>(p,0x85d)=at<U8>(p,0x85f)=0;
    auto cfg=sub_01a43a0(p);
    if(!cfg)return;
    auto n=owner(p);
    float range=__builtin_fmaxf(at<float>(cfg,0x14),at<float>(cfg,0x30));
    auto faction=at<U8>(n,0x178);
    V pos=at<BoundFrame>(n,0xd0).GetLocatorWs().m_pos;
    Unk_ProcessHandle queue[128]{};
    sub_021cab0(at<void*>(n,0xf40),sub_04aac00(0));
    U32 count=0;
    auto targets=[](){
        RECON_ASSERT(g_161f5c0,"s_pAiPotentialTargets","../../shared/src\\ailib/util/potential-targets.h","Get",23);
        return g_161f5c0;
    };
    for(U32 i=0;i<at<U32>(targets(),0x28);++i){
        auto entry=&at<Unk_ProcessHandle*>(targets(),0x18)[i];
        auto proc=Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(entry,0),at<U32>(entry,8));
        if(!proc)continue;
        auto obj=sub_07dbfd0(proc);
        if((at<U32>(obj,0x40)&0xc000)!=0x8000||obj==n)continue;
        Vec d=sub_01a5a10((Character*)obj,false).m-pos.m;
        if(UnkV_Dot3(d,d)[0]>range*range){
            if(auto knowledge=at<void*>(n,0xf40)){
                Unk_AiVisionStimulus stimulus;
                at<Unk_ProcessHandleRec*>(&stimulus,0x30)=at<Unk_ProcessHandleRec*>(obj,0x78);
                at<U32>(&stimulus,0x38)=at<U32>(obj,0x8c);
                at<float>(&stimulus,0x40)=0;
                sub_021d480(knowledge,&stimulus);
            }
        }else if(g_1645f10.sub_07ce550(faction,at<U8>(obj,0x178))){
            at<Unk_ProcessHandleRec*>(queue+count,0)=at<Unk_ProcessHandleRec*>(obj,0x78);
            at<U32>(queue+count,8)=at<U32>(obj,0x8c);
            ++count;
        }
    }
    for(U32 i=0;i<count;++i)at<Unk_ProcessHandle>(p,16*i)=queue[i];
    at<U32>(p,0x800)=count;
}

// @func 0x001a39b0
U32 sub_01a39b0(void* p,Character* target,Samples* out)
{
    if(out){
        out->count=1;
        out->ids[0]=0;
        out->weights[0]=1;
    }
    if(!target||!Unk_TypeRecordIsA(target->field_38,&g_1645530))return 1;
    auto player=sub_07be6b0(target);
    auto n=Unk_ProcessFromHandleNoCheck(at<Unk_ProcessHandleRec*>(p,0x808));
    bool ally=g_1645f10.sub_07ce520(at<U8>(n,0x178),at<U8>(target,0x178));
    if(player&&ally&&!slot<bool>((Process*)player,0x6c0))return 0;
    sub_01a75f0(target);
    Samples samples{};
    samples.count=sub_01a7690(target)?6:3;
    Vec offsets[]={_mm_setr_ps(0,.1f,0,.1f),_mm_setr_ps(.1f,0,0,0),_mm_setr_ps(-.1f,0,0,0)};
    for(U32 i=0;i<samples.count;++i){
        samples.ids[i]=0x0d455a42;
        samples.weights[i]=.4f;
        Vec rotation=at<BoundFrame>(target,0xd0).GetLocatorWs().m_rot.m;
        samples.points[i]=V(UnkQ_Rotate(rotation,offsets[i%3]));
    }
    if(out)sub_01a76e0(out,&samples);
    return samples.count;
}


// @func 0x001a44c0
V sub_01a44c0(Character* target,const Samples* samples,U32 i,bool flagged,float distance)
{
    if(!target)return V(_mm_setzero_ps());
    bool covered=sub_01a75f0(target)&&!flagged;
    bool extra=sub_01a7690(target);
    if(auto nav=sub_0095be0(target))
        if(sub_086a2e0((Unk_NavCharacter*)nav)==2)covered=true;
    if(i<samples->count&&samples->ids[i]){
        I32 index=sub_07e00e0(target,samples->ids[i]);
        auto anim=sub_07dcab0(target);
        if(index>=0&&anim){
            if(covered&&!(i>2&&extra)){
                Locator loc;
                ((void(*)(Locator*,Character*,U32))at<void**>(target,0)[0x258/8])(&loc,target,0x3664cf97);
                float blend=__builtin_fminf(1,__builtin_fmaxf(0,(distance-4)/3))*.4f;
                Vec low=loc.m_pos.m+_mm_setr_ps(0,-.4f,0,-.4f);
                return V(low+(loc.m_pos.m-low)*_mm_set1_ps(blend));
            }
            auto joint=sub_09f6a80((Unk_AnimDataSub28*)((U8*)anim+0x28),U32(index));
            return V(joint->m+_mm_setr_ps(0,.15f,0,.15f));
        }
    }
    return sub_01a5a10(target,false);
}

// @func 0x001a46f0
V sub_01a46f0(Character* n,const V* goal,const Samples* samples,U32 index)
{
    if(!n)return V(_mm_setzero_ps());
    Vec offset=samples->points[index].m;
    auto eye=[&](){
        Locator loc;
        ((void(*)(Locator*,Character*))at<void**>(n,0)[0x7f0/8])(&loc,n);
        return loc.m_pos.m;
    };
    if(at<U8>(n,0x494)&2){
        auto controller=at<void*>(at<void*>(at<void*>(n,0x610),8),0x68);
        if(controller&&slot<bool>(controller,0xa0))return V(eye()+offset);
    }
    Vec origin=eye();
    if(!slot<void*>(n,0x850)||at<U32>(slot<void*>(n,0x850),8)!=0xac710200||
        (sub_0649970()!=3&&slot<bool>(g_156a488,0x50)))return V(origin+offset);
    auto pack=slot<void*>(n,0x850);
    auto horizontal=[](Vec d){
        d[1]=d[3]=0;
        return d/_mm_sqrt_ps(UnkV_Dot3(d,d));
    };
    Vec front=UnkQ_Rotate(at<V>(pack,0x70).m,_mm_setr_ps(0,0,1,0));
    if(UnkV_Dot3(horizontal(goal->m-origin),horizontal(front))[0]>0){
        auto anchor=[&](int slotOffset){
            V point;
            ((void(*)(V*,void*))at<void**>(pack,0)[slotOffset/8])(&point,pack);
            return point.m;
        };
        U32 type=at<U32>(pack,0xc4);
        if(type<2){
            if(slot<U32>(n,0x460)==0x7a26270d){
                Vec up=UnkQ_Rotate(at<V>(pack,0x70).m,_mm_setr_ps(0,1,0,0));
                Vec base=at<V>(pack,0x60).m-sub_08a7490((Unk_CoverActionPack*)pack).m;
                origin=base+up*_mm_set1_ps(at<float>(pack,0xc0)*.75f)-front*_mm_set1_ps(.25f);
            }else origin=anchor(0x78);
        }else if(type<4){
            bool special=!(at<U64>(n,0xcd0)&(1ull<<51))&&at<U8>(GetCombatParams(n),0x17);
            bool left=(at<U64>(n,0xcd0)&(3ull<<50))==(1ull<<50);
            origin=anchor(special||left?0x78:0x80);
        }else if(type==4)origin=anchor(0x80);
        else origin[1]=__builtin_fmaxf(origin[1],at<BoundFrame>(n,0xd0).GetLocatorWs().m_pos.m[1]+1.7f);
    }
    return V(origin+offset);
}

// @func 0x001a3f10
U32 sub_01a3f10(void* p,Unk_CastJob* job,U32 index)
{
    Character* n=owner(p);
    if(!n||!sub_01a43a0(p))return index;
    auto& capacity=at<U16>(p,0x85a);
    U32 limit=at<U32>(g_15761d0,0x13c);
    capacity=limit<128?limit:128;
    Unk_AllocContext context{};
    at<U32>(&context,0)=11;
    auto& entries=at<U8*>(p,0x838);
    entries=(U8*)sub_0c812c0(capacity*3,&context,16);
    if(!entries)return index;
    for(U32 i=0;i<capacity;++i){
        entries[i*3]=entries[i*3+2]=0xff;
        entries[i*3+1]=0;
    }
    U32 count=0;
    for(U32 i=at<U16>(p,0x858);i<at<U32>(p,0x800)&&count<capacity;++i){
        auto target=(Character*)Unk_ProcessFromHandle(at<Unk_ProcessHandle>(p,i*16));
        if(!target)continue;
        Samples samples{};
        U32 rays=sub_01a39b0(p,target,&samples);
        if(!rays)continue;
        entries[3*count]=index;
        Vec d=at<BoundFrame>(n,0xd0).GetLocatorWs().m_pos.m-at<BoundFrame>(target,0xd0).GetLocatorWs().m_pos.m;
        float distance=__builtin_sqrtf(UnkV_Dot3(d,d)[0]);
        for(U32 j=0;j<rays;++j){
            V end=sub_01a44c0(target,&samples,j,at<U8>(n,0x494)&2,distance);
            V start=sub_01a46f0(n,&end,&samples,j);
            sub_0935fd0(job,index+j,&start,&end);
            Unk_ProcessHandle ignore{};
            sub_0936310(job,index+j,0x17aa1a,0x100,&ignore);
        }
        index+=rays;
        entries[3*count+2]=i;
        entries[3*count+1]=samples.count;
        ++count;
    }
    return index;
}

static U32 buildUnit206(void* p,Unk_VisionUnit* unit,Unk_VisionResultEntry* result,bool secondary)
{
    auto& dst=at<Unk_VisionResultEntry*>(p,secondary?0x830:0x828);
    dst=nullptr;
    if(!unit||!at<void*>(p,0x838))return 0;
    auto n=owner(p);
    auto cfg=sub_01a43a0(p);
    if(!cfg)return 0;
    Locator loc;
    auto getLocator=[&](I32 offset){
        ((void(*)(Locator*,Character*))at<void**>(n,0)[offset/8])(&loc,n);
    };
    if(secondary)getLocator(0xc68);
    if(!sub_01a5c70(p))return 0;
    unit->m_magic=0xbeefbeef;
    if(!secondary)getLocator(0x7f0);
    unit->field_00=loc.m_pos;
    unit->field_10=V(loc.m_rot.m);
    auto cone=[&](int base){
        return Unk_VisionCone{at<float>(cfg,base+8),at<float>(cfg,base+12),at<float>(cfg,base),
            at<float>(cfg,base+4),at<float>(cfg,base+16),at<float>(cfg,base+20)};
    };
    unit->m_coneA=cone(0);
    unit->m_coneB=cone(0x1c);
    unit->field_30=at<float>(cfg,0x5c);
    unit->field_34=at<float>(cfg,0x58);
    Vec forward=_mm_setr_ps(0,0,1,0);
    Vec dir=UnkQ_Rotate(loc.m_rot.m,forward);
    dir[1]=0;
    Vec lengthSq=UnkV_Dot3(dir,dir);
    dir=lengthSq[0]>1.e-30f?dir/_mm_sqrt_ps(lengthSq):forward;
    auto& frame=at<BoundFrame>(n,0xd0);
    unit->m_seg.m_start=V(frame.GetLocatorWs().m_pos.m+dir);
    unit->m_seg.m_radius=.5f;
    unit->m_seg.m_length=2;
    unit->m_dir=V(UnkQ_Rotate(frame.GetParentSpace()->m_rot.m,_mm_setr_ps(0,1,0,0)));
    U32 count=0;
    for(U32 i=0;i<at<U16>(p,0x85a);++i){
        auto index=[&](){return (I32)(signed char)at<U8*>(p,0x838)[i*3+2];};
        if(index()<0)continue;
        auto getTarget=[&](){
            int off=index()*16;
            return (Character*)Unk_ProcessFromHandle(at<Unk_ProcessHandle>(p,off));
        };
        auto center=sub_01a5a10(getTarget(),false);
        center.m[3]=.4f;
        unit->m_spheres[count]=center;
        unit->m_flags[count]=sub_01a68f0(getTarget());
        ++count;
    }
    unit->m_count=count;
    at<U64>(p,0x818)=at<U64>(p,0x820)=0;
    dst=result;
    return sizeof(*unit);
}

// @func 0x001a5f80
U32 sub_01a5f80(void* p,Unk_VisionUnit* unit,Unk_VisionResultEntry* result)
{
    return buildUnit206(p,unit,result,false);
}

// @func 0x001a6970
U32 sub_01a6970(void* p,Unk_VisionUnit* unit,Unk_VisionResultEntry* result)
{
    return buildUnit206(p,unit,result,true);
}


// @func 0x001a4bc0
void sub_01a4bc0(void* p,Unk_CastJob* job)
{
    auto n=owner(p);
    if(!n||!at<U8*>(p,0x838))return;
    auto knowledge=at<void*>(n,0xf40);
    if(!knowledge)return;
    auto& frame=at<BoundFrame>(n,0xd0);
    V origin=frame.GetLocatorWs().m_pos;
    bool debug=g_15761d0[0x22]&&sub_001b080(sub_0a73e90(),at<Unk_ProcessHandleRec*>(n,0x78),at<U32>(n,0x8c));
    for(U32 i=0;i<at<U16>(p,0x85a);++i){
        auto entry=at<U8*>(p,0x838)+3*i;
        if(entry[2]==0xff)continue;
        int offset=16*entry[2];
        auto& rec=at<Unk_ProcessHandleRec*>(p,offset);
        auto& id=at<U32>(p,offset+8);
        auto target=(Character*)Unk_ProcessFromHandle(rec,id);
        if(!target)continue;
        rec=nullptr;
        id=0;
        U64 bit=1ull<<(i&63);
        U32 first=entry[0];
        Samples samples{};
        U32 count=sub_01a39b0(p,target,&samples);
        if(!count||count!=at<U8*>(p,0x838)[3*i+1])continue;
        bool dead=Unk_TypeRecordIsA(target->field_38,&g_1645530)&&slot<bool>(target,0x6c0);
        auto visible=[&](U32 ray){
            if(!sub_0936800(job,ray,0))return true;
            auto hit=sub_0936bc0(job,ray,0);
            return Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(&hit,0),at<U32>(&hit,8))==target;
        };
        U32 hits=0;
        Vec sum=_mm_setzero_ps();
        float weight=0;
        for(U32 j=0;j<count;++j){
            V end=sub_09366d0(job,first+j);
            if(!visible(first+j))continue;
            ++hits;
            weight+=samples.weights[j];
            sum+=end.m;
        }
        auto& maskA=at<U64>(p,0x818);
        auto& maskB=at<U64>(p,0x820);
        if(auto cover=sub_00c81c0(slot<const Unk_ActionPack*>(n,0x850))){
            auto dir=sub_0936780(job,0);
            if(UnkV_Dot3(dir.m,sub_0898be0((const Unk_ActionPack*)cover).m)[0]>0)maskA|=bit;
        }
        float minDot=1;
        if(hits&&g_157de68){
            Locator eye;
            ((void(*)(Locator*,Character*))at<void**>(n,0)[0x7f0/8])(&eye,n);
            auto normalized=[](Vec v,Vec fallback){
                auto sq=UnkV_Dot3(v,v);
                return sq[0]>1.e-30f?v/_mm_sqrt_ps(sq):fallback;
            };
            Vec center=normalized(sum/_mm_set1_ps(float(hits))-eye.m_pos.m,_mm_setzero_ps());
            for(U32 j=0;j<count;++j){
                V end=sub_09366d0(job,first+j);
                if(!visible(first+j))continue;
                Vec dir=normalized(end.m-sub_09366b0(job,first+j).m,center);
                float dot=UnkV_Dot3(center,dir)[0];
                if(dot<minDot)minDot=dot;
            }
        }
        V point=sub_01a5a10(target,true);
        if(debug&&count>1){
            char label[128];
            sub_01316e0(label,"%0.0f%%",weight*100);
        }
        sub_009c740(n);
        bool allied=g_1645f10.sub_07ce520(at<U8>(target,0x178),at<U8>(n,0x178));
        U8 state=1;
        if(hits){
            if(!allied)state=!(maskB&bit)?2:(maskA&bit)?4:3;
            else if(!dead)state=(maskB&bit)?4:2;
            else if(maskA&bit)state=4;
            else{
                Vec delta=origin.m-point.m;
                if((maskB&bit)||__builtin_sqrtf(UnkV_Dot3(delta,delta)[0])<2)state=3;
            }
        }
        auto player=sub_021cab0(at<void*>(n,0xf40),sub_04aac00(0));
        if((sub_0649970()!=3||(player&&sub_020ec50(player)))&&
            Unk_TypeRecordIsA(target->field_38,g_156feb0)&&(at<U8>(target,0x494)&2))state=1;
        if(sub_021c6b0(at<void*>(n,0xf40),&point)||sub_07c4000()->sub_07c4260(sub_074a020(0).m_pos))state=1;
        if(slot<bool>(n,0xce0))state=2;
        Unk_AiVisionStimulus event;
        auto parent=frame.GetParentSpace();
        event.field_10.m=UnkQ_InvRotate(parent->m_rot.m,point.m-parent->m_pos.m);
        at<Unk_ProcessHandleRec*>(&event,0x30)=at<Unk_ProcessHandleRec*>(target,0x78);
        at<U32>(&event,0x38)=at<U32>(target,0x8c);
        event.field_4c=state==4;
        event.field_4d=state==3;
        event.field_4e=state==2;
        Vec delta=at<V>(n,0x110).m-at<BoundFrame>(target,0xd0).GetLocatorWs().m_pos.m;
        auto settings=sub_01a43a0(at<void*>(n,0xf18));
        event.pad_4f=__builtin_sqrtf(UnkV_Dot3(delta,delta)[0])<=at<float>(settings,0x18);
        bool seen=state!=1&&!(at<U8>(target,0x144)&2);
        at<float>(&event,0x40)=seen?weight:0;
        at<float>(&event,0x44)=seen?__builtin_fmaxf(.0005f,(1-minDot)*6.28318548f):0;
        event.field_20.m=UnkQ_InvRotate(frame.GetParentSpace()->m_rot.m,at<V>(target,0x230).m);
        if(g_1645f10.sub_07ce550(at<U8>(target,0x178),at<U8>(n,0x178))&&
            Unk_TypeRecordIsA(target->field_38,g_15dfea8)&&state!=1){
            if(state!=2)at<U8>(p,0x85d)=1;
            at<U8>(p,0x85f)=1;
        }
        sub_021d480(knowledge,&event);
    }
    at<U16>(p,0x858)+=at<U16>(p,0x85a);
    at<void*>(p,0x838)=nullptr;
}
