// TU 115, game/ai/simple, 0xedaf0..0xf6c20, 6 functions. pending4.

#include "unk/simple-npc.h"
using namespace Simple115;
static const char file115[]="c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/simple/simple-npc.cpp";


// @func 0x000ecc70
void sub_00ecc70(Character* n)
{
    if(auto info=slot<void*>(n,0x138)){
        // Q14: the default sits in its own 8-aligned slot: a one-member object, not a scalar.
        struct { StringId32 m_value; } def = {0};
        auto found=sub_079ea80(at<Unk_EntityDbTable*>(info,0x68),0xcb46d523);
        U32 value=found?sub_079eba0(found,&def.m_value):0;
        if(auto obj=at<void*>(n,0x410))slot<void>(obj,0x98,value);
    }
}

// @func 0x000ecd20
void sub_00ecd20(void*,void* cmd,I32 kind){at<I32>(cmd,0x38)=kind;}

// @func 0x000ed0e0
bool sub_00ed0e0(void* cmd){return U32(at<I32>(cmd,0x38)-1)>1 || !at<I32>(cmd,0x20);}

// @func 0x000ed100
bool sub_00ed100(I32 kind){return U32(kind)-1<2;}

// @func 0x000ed370
Character* sub_00ed370(void*,void* storage)
{
    auto n=(Character*)(storage?storage: ::operator new(0x9c0));
    sub_00ed460(n);
    return n;
}

// @func 0x000ed3a0
Unk_ProcessStateObj* sub_00ed3a0(const Unk_StateRecord* rec,void*)
{
    auto obj=::operator new(0x18);
    at<void**>(obj,0)=vt_1480f58+2;
    at<const Unk_StateRecord*>(obj,0x10)=rec;
    return (Unk_ProcessStateObj*)obj;
}

// @func 0x000ed3d0
bool sub_00ed3d0(Process* proc){return sub_0a802a0(proc,&g_15757f0);}

// @func 0x000ed3e0
Character* sub_00ed3e0(Process* proc)
{
    // Q14: Spell out the type check to match the return sequence.
    if (!proc || !Unk_TypeRecordIsA(proc->field_38, g_1575760)) return nullptr;
    return (Character*)proc;
}

// @func 0x000ed420
// Q14: Spell out the type check to match the return sequence.
Character* sub_00ed420(Process* proc)
{
    if (!proc || !Unk_TypeRecordIsA(proc->field_38, g_1575760)) return nullptr;
    return (Character*)proc;
}
static void unregister115(Character* n)
{
    auto& index=at<U32>(n,0x3bc);
    if(index!=g_15204e0){
        sub_06df7b0(g_16155a0,n,index);
        index=g_15204e0;
    }
}

// @func 0x000ed7a0
void sub_00ed7a0(Character* n)
{
    unregister115(n);
    ((Process*)n)->Process::vf_150();
}

// @func 0x000ed7e0
void sub_00ed7e0(Character* n)
{
    unregister115(n);
    if(auto obj=at<void*>(n,0x6f8))slot<void>(obj,0x10);
    if(auto obj=at<void*>(n,0x708))slot<void>(obj,8);
    ((NdGameObject*)n)->NdGameObject::vf_158();
}

// @func 0x000ed850
void sub_00ed850(Character* n)
{
    at<void**>(n,0)=vt_14808b0+2;
    if(auto move=moveOf(n)){slot<void>(move,8);at<void*>(n,0x6f0)=nullptr;}
    if(auto obj=at<void*>(n,0x6f8))slot<void>(obj,8);
    if(auto obj=at<void*>(n,0x410)){slot<void>(obj,0xf0);at<void*>(n,0x410)=nullptr;}
    if(auto props=at<void*>(n,0x718))closeProps115(props);
    ((NdGameObject*)n)->NdGameObject::~NdGameObject();
}

// @func 0x000ed8e0
void sub_00ed8e0(Character* n){sub_00ed850(n);::operator delete(n);}

// @func 0x000ed970
void sub_00ed970(Character* n)
{
    auto loc=at<BoundFrame>(n,0xd0).GetLocatorWs();
    V fwd(forward(loc.m_rot.m));
    sub_00e6bf0(moveOf(n),&fwd,at<float>(moveOf(n),0xfc));
    at<I32>(n,0x9a0)=2;
    setFlags(n,flags(n)&0xfdefff);
}

// @func 0x000eda50
void* sub_00eda50(Process* n){return moveOf(n);}

// @func 0x000eda60
void sub_00eda60(Character* n,float speed){at<float>(n,0x6d8)=sub_00e61e0(moveOf(n),speed);}

// @func 0x000eda90
void* sub_00eda90(Character* n)
{
    auto obj=at<void*>(n,0x6f8);
    return obj?obj:g_1520548;
}

// @func 0x000edab0
U32 sub_00edab0(Character* n)
{
    auto& id=at<U32>(n,0x3d0);
    if(g_1575e50[0x16] && id==0xe29a1a47)id=0x636c7217;
    return id;
}

// @func 0x000edae0
U32 sub_00edae0(Character*){return 0x73456c08;}

// @func 0x000eeb90
const char* sub_00eeb90(Character*){return "simple-npc";}

// @func 0x000ef6e0
I32 sub_00ef6e0(Character* n)
{
    if(auto anim=sub_07dcc00((NdGameObject*)n)){sub_09f9640(anim);return 0;}
    return 0xcf10000;
}

// @func 0x000ef710
void sub_00ef710(Character*,void* anim)
{
    if(!anim)return;
    auto state=sub_09f9630(anim);
    sub_0104b10();
    for(int i=0;i<6;i++)at<float>(state,0x98+4*i)=1;
}

// @func 0x000efb10
const char* sub_00efb10(Character*){return "";}

// @func 0x000efc10
const void* sub_00efc10(Character* n)
{
    auto id=at<U32>(n,0x3d4);
    if(!id)return nullptr;
    auto data=sub_01b0e70(&g_151a138);
    return sub_0bc4d50(id,at<U32>((void*)data,4),nullptr);
}

// @func 0x000efc50
bool sub_00efc50(Character* n,U64 arg){return ((NdGameObject*)n)->NdGameObject::vf_5f0(arg) || at<I32>(n,0x6d4);}

// @func 0x000efc80
void sub_00efc80(Character* n)
{
    at<U8>(n,0x3ba)&=~2;
    if(!tracker(n))at<Unk_SplineTracker*>(n,0x2c0)=new Unk_SplineTracker();
}

// @func 0x000efcc0
void sub_00efcc0(Character*){}

// @func 0x000efcd0
void sub_00efcd0(Character* n,const Unk_NavPoly* poly){at<NavPolyHandle>(n,0x868)=NavPolyHandle(poly);}

// @func 0x000f0360
U32 sub_00f0360(Character* n){return at<U32>(n,0x6d0);}

// @func 0x000f0370
bool sub_00f0370(Character* n,const Unk_AiFrame* t){return at<I32>(n,0x6e0)>=*(const I32*)t;}

// @func 0x000f0380
U32 sub_00f0380(Character* n,U64 arg)
{
    I32 result=((NdGameObject*)n)->NdGameObject::vf_5c8(arg);
    return result<0?0:result;
}

// @func 0x000f03a0
I32 sub_00f03a0(Character* n,void* anim)
{
    I32 result=sub_00f03f0(n,anim);
    if(result>0)return result;
    result=sub_09f8fa0(anim,0x41673d06);
    if(result>0)return result;
    slot<void>(n,0x648,anim);
    slot<void>(n,0x650,anim);
    return 0;
}

// @func 0x000f09d0
U32 sub_00f09d0(Character* n)
{
    auto overlays=at<void*>(sub_07dcc00((NdGameObject*)n),0x48);
    RECON_ASSERT(overlays,"pOverlays",file115,"GetOverlaySnapshotHash",0x563);
    if(!overlays)return 0;
    auto hash=at<U32*>(overlays,0);
    return hash?*hash:0;
}

// @func 0x000f1de0
void sub_00f1de0(Character* n){at<SsAnimate*>(n,0x6e8)->sub_075f690(1);}

// @func 0x000f1e00
void sub_00f1e00(Character* n,U32 id){if(U32 mask=GetNavGroupMaskFromSid(id))at<U32>(n,0x420)=mask;}

// @func 0x000f1e30
bool sub_00f1e30(Character* n){return frame(n)-at<I32>(n,0x6dc)<40;}

// @func 0x000f2560
void sub_00f2560(Character* n){at<I32>(n,0x430)=at<I32>(n,0x434)=at<I32>(n,0x438)=0;}

// @func 0x000f2580
void sub_00f2580(void*,void* cmd,I32 kind,const V* goal,U32 id,float speed)
{
    at<I32>(cmd,0x38)=kind;
    at<V>(cmd,0)=*goal;
    at<U32>(cmd,0x40)=id;
    at<float>(cmd,0x44)=speed;
}

// @func 0x000f25a0
void sub_00f25a0(void*,void* cmd,I32 kind,U32 user,U32 id,float value)
{
    at<I32>(cmd,0x38)=kind;
    at<U32>(cmd,0x3c)=user;
    at<U32>(cmd,0x40)=id;
    at<float>(cmd,0x44)=value;
}

// @func 0x000f25b0
bool sub_00f25b0(Character* n,void* cmd)
{
    auto kind=at<I32>(cmd,0x38);
    if(kind==-1)return false;
    if(!sub_00ed100(kind))return true;
    auto active=tracker(n)->sub_07c6560();
    auto index=at<U32>(cmd,0x10);
    const Unk_CatmullRom* next=nullptr;
    if(index!=-1u){
        auto record=(U8*)sub_0782cd0(&g_1643670)+index*0x120;
        if(at<void*>(record,0x20)==at<void*>(cmd,0x18))
            next=(Unk_CatmullRom*)((U8*)sub_0782cd0(&g_1643670)+index*0x120+0x10);
    }
    RECON_ASSERT(next,"pNewSpline != NULL",file115,"IsReady",0x924);
    float t=0;
    return active==next || tracker(n)->sub_07c6380(&at<Unk_SplineTransfer>(cmd,0x10),&t);
}

// @func 0x000eccd0
void* sub_00eccd0(Character* n)
{
    if(at<I32>(n,0x438)<=0 || at<I32>(n,0x430)<0)return nullptr;
    auto cmd=command(n,0);
    return sub_00f25b0(n,cmd)?cmd:nullptr;
}

// @func 0x000f26b0
bool sub_00f26b0(Character* n,void* out)
{
    auto cmd=sub_00eccd0(n);
    if(!cmd)return false;
    memcpy(out,cmd,0x50);
    --at<I32>(n,0x438);
    auto& head=at<I32>(n,0x430);
    if(++head>=at<I32>(n,0x448))head-=at<I32>(n,0x448);
    return true;
}

// @func 0x000f2d80
void sub_00f2d80(Character*){}

// @func 0x000f2d90
bool sub_00f2d90(Character* n)
{
    if(sub_00f0360(n)==5)return true;
    if(at<I32>(n,0x430)<0)return false;
    for(int i=0;i<at<I32>(n,0x438);i++){
        auto cmd=command(n,i);
        if(!sub_00f25b0(n,cmd))break;
        if(at<I32>(cmd,0x38)==5)return true;
    }
    return false;
}


// @func 0x000f3c80
bool sub_00f3c80(void* p,void*,void* visitor){slot<void>(visitor,0x28,p);return true;}

// @func 0x000f3f10
void sub_00f3f10(Character* n)
{
    sub_00f2790(n);
    if(GetProcessDeltaTime()>0)sub_00f2fa0(n);
}

// @func 0x000f5260
bool sub_00f5260(Character*){return false;}

// @func 0x000f5a60
bool sub_00f5a60(void* p,void*,bool* result)
{
    if(!(at<U8>(p,0xf9)&8))return true;
    *result=false;
    return false;
}

// @func 0x000f5cf0
Locator sub_00f5cf0(void*,const Locator* loc){return *loc;}

// @func 0x000f6aa0
void sub_00f6aa0(Character* n){if(auto obj=at<void*>(n,0x410))slot<void>(obj,0x50);}

// @func 0x000f6ac0
void sub_00f6ac0(Character* n,const V* v){at<V>(n,0x840)=*v;}

// @func 0x000f8320
U32 sub_00f8320(Character* n){return at<U8>(n,0x178)==sub_0062a70()?0x3b0de89c:0x5308479d;}

// @func 0x000f84e0
U32 sub_00f84e0(Character*){return 8;}

// @func 0x000f85c0
U32 sub_00f85c0(Character* n){return at<U32>(n,0x3d4);}

// @func 0x000f85d0
Process* sub_00f85d0(Character* n)
{
    auto props=at<void*>(n,0x718);
    if(!props)return nullptr;
    auto index=propIndex115(props,4);
    return index==-1?nullptr:propAt115(props,index);
}

// @func 0x000f8850
void sub_00f8850(Character*){}

// @func 0x000f8860
void sub_00f8860(Character*){}

// @func 0x000f8870
void sub_00f8870(Character* n,bool force)
{
    if(slot<bool>(n,0x420) || force)at<I32>(n,0x9a8)=frame(n);
}

// @func 0x000f88b0
void sub_00f88b0(Character* n,bool force)
{
    if(slot<bool>(n,0x420) || force){
        at<I32>(n,0x9ac)=frame(n);
        at<I32>(n,0x9a8)=frame(n);
    }
}

// @func 0x000f88f0
bool sub_00f88f0(Character* n){return !(flags(n)&0x8000) && (at<U8>(n,0x147)&1);}

// @func 0x000f8ca0
I32 sub_00f8ca0()
{
    I32 count=3;
    sub_0bcb9e0(&g_1519ac8,&count);
    I32 value=1;
    // Q14: the duration sits in its own 8-aligned slot: a one-member object, not a scalar.
    struct { I32 m_value; } duration = {0};
    sub_0bca4f0(0xda0291b0,&g_1519ac8,&value,0xa0,&duration.m_value,1);
    return 0;
}

// @func 0x000fa460
I32 sub_00fa460(const float* a,const float* b)
{
    // Sign of the first lane of the 16-byte difference, computed with vector compares.
    __m128 delta=_mm_sub_ps(_mm_loadu_ps(a),_mm_loadu_ps(b));
    __m128 zero=_mm_setzero_ps();
    __m128 isPos=_mm_cmplt_ps(zero,delta);
    __m128 isNeg=_mm_cmplt_ps(delta,zero);
    __m128 pos=_mm_and_ps(isPos,_mm_set_ss(1.0f));
    return (I32)_mm_cvtss_f32(_mm_or_ps(_mm_and_ps(isNeg,_mm_set_ss(-1.0f)),pos));
}

// @func 0x000fa610
void sub_00fa610(Unk_ProcessStateObj* p){p->Unk_ProcessStateObj::~Unk_ProcessStateObj();}

// @func 0x000fa620
void sub_00fa620(Unk_ProcessStateObj* p){sub_00fa610(p);::operator delete(p);}

// @func 0x000fa640
void sub_00fa640(SsAnimate* p){p->SsAnimate::~SsAnimate();}

// @func 0x000fa650
void sub_00fa650(SsAnimate* p){sub_00fa640(p);::operator delete(p);}

// @func 0x000fa670
bool sub_00fa670(SsAnimate* p){return p->sub_075daa0() || at<U8>(p,0x15c);}

// @func 0x000fa6a0
void sub_00fa6a0(Character*){}

// @func 0x000fa7a0
bool sub_00fa7a0(Character*){return false;}

// @func 0x000fa8d0
void sub_00fa8d0(Character*){}

// @func 0x000faa20
void sub_00faa20(Character*){}

// @func 0x000faa30
bool sub_00faa30(Character*){return false;}

// @func 0x000fab00
void* sub_00fab00(Character* n){return (U8*)n+0x8a0;}

// @func 0x000fab10
void* sub_00fab10(Character* n){return at<void*>(n,0x410);}

// @func 0x000fab20
I32 sub_00fab20(Character*){return -1;}

// @func 0x000fab30
U32 sub_00fab30(Character* n){return at<U32>(n,0x990);}

// @func 0x000fab40
void sub_00fab40(Character* n,U32 id){at<U32>(n,0x990)=id;}

// @func 0x000fab50
bool sub_00fab50(Character*){return false;}

// @func 0x000fab60
U32 sub_00fab60(Character* n){return at<U32>(n,0x3cc);}

// @func 0x000fab70
I32 sub_00fab70(Character*){return 4;}

// @func 0x000fab80
I32 sub_00fab80(Character*){return 1;}

// @func 0x000fab90
I32 sub_00fab90(Character*){return 0x60;}

// @func 0x000faba0
void* sub_00faba0(Character* n){return at<void*>(n,0x758);}

// @func 0x000fabb0
V sub_00fabb0(Character* n){return at<V>(n,0x780);}

// @func 0x000fabc0
void sub_00fabc0(Character*){}

// @func 0x000fabd0
void sub_00fabd0(void*){}

// @func 0x000fabe0
void sub_00fabe0(void* p){::operator delete(p);}

// @func 0x000fabf0
Character* sub_00fabf0(void* p){return at<Character*>(p,8);}

// @func 0x000fac00
void sub_00fac00(void*,U32* out)
{
    out[0]=0;
    out[1]=0;
    out[2]=1;
    out[3]=0;
    out[4]=0;
}

// @func 0x000fac20
SsAnimate* sub_00fac20(void* p,I32 index)
{
    RECON_ASSERT(at<Character*>(p,8),"m_pSNpc",file115,"GetController",0x128);
    return index?nullptr:at<SsAnimate*>(at<Character*>(p,8),0x6e8);
}

// @func 0x000fac80
bool sub_00fac80(void*){return false;}

// @func 0x000fad40
void* sub_00fad40(Unk_ScriptPointer* ref)
{
    const char* file="../../shared/src\\ndlib/script/script-manager.h";
    RECON_ASSERTF(ref->m_id,"(m_symbolId != INVALID_STRING_ID)",file,"get",0x199,
                  "Access to uninitialized ScriptManager::Pointer!");
    Unk_ScriptPointerGet(ref);
    // The symbol-name argument is the empty-string constant (0x109bd86) in this build.
    RECON_ASSERTF(ref->m_ptr,"m_ptr",file,"get",0x19b,
                  "ScriptManager::Pointer::get failed with symbol '%s'","");
    return ref->m_ptr;
}

static const Unk_CatmullRom* spline115(void* h)
{
    U32 id=at<U32>(h,0);
    if(id==-1u)return nullptr;
    auto rec=(U8*)sub_0782cd0(&g_1643670)+id*0x120;
    return at<void*>(rec,0x20)==at<void*>(h,8)?
        (Unk_CatmullRom*)((U8*)sub_0782cd0(&g_1643670)+id*0x120+0x10):nullptr;
}


// @func 0x000f1fb0
const Unk_CatmullRom* sub_00f1fb0(Character* n,bool active,void** out)
{
    if(out)*out=nullptr;
    auto result=active?tracker(n)->sub_07c6560():nullptr;
    for(int i=at<I32>(n,0x438);i-->0;){
        auto cmd=command(n,i);
        if(!sub_00ed100(at<I32>(cmd,0x38)))continue;
        result=spline115(cmd+0x10);
        RECON_ASSERT(result,"pSpline",file115,"GetLastTransferSpline",0x7d5);
        if(out)*out=cmd;
        break;
    }
    return result;
}


// @func 0x000f19e0
void sub_00f19e0(Character* n,void* cmd,U32 kind,U32 id,I32 mode,U32 mover)
{
    at<U32>(cmd,0x38)=kind;
    at<U32>(cmd,0x3c)=mover;
    if(!tracker(n)){
        at<I32>(cmd,0x38)=-1;
        sub_0bedd70("simple-npc-request-%s: SNPC '%s' has no spline tracker -- ignoring request.\n",
                    sub_00fd170(kind),slot<const char*>(n,0x30));
        return;
    }
    const Unk_CatmullRom* path=sub_07824a0(&g_1643670,id,0);
    if(!path){
        if(id){
            at<I32>(cmd,0x38)=-1;
            sub_0bedd70("simple-npc-request-%s: SNPC '%s': Could not find spline '%s'.\n",
                        sub_00fd170(kind),slot<const char*>(n,0x30),"");
            return;
        }
        path=tracker(n)->sub_07c6560();
        mode=0;
    }
    sub_078b000(&at<Unk_CatmullRomHandle>(cmd,0x10),path);
    at<I32>(cmd,0x20)=mode;
}


// @func 0x000ed110
I32 sub_00ed110(void* cmd,char* dest,size_t size)
{
    int used=snprintf(dest,size,"[0x%04x] behavior %s: ",at<U16>(cmd,0x48),sub_00fd170(at<U32>(cmd,0x38)));
    auto path=spline115((U8*)cmd+0x10);
    auto from=spline115((U8*)cmd+0x28);
    if(path){
        used+=snprintf(dest+used,size-used,"xfer to %s from %s @ %.1f m (%s)",sub_0784d80(path),
                       from?sub_0784d80(from):"<none>",at<float>(cmd,0x24),
                       at<I32>(cmd,0x20)==1?"split":at<I32>(cmd,0x20)==2?"join":"immediate");
    }else{
        auto reached=sub_0108ce0(at<U32>(cmd,0x40));
        if(at<U32>(cmd,0x3c))
            used+=snprintf(dest+used,size-used," target '%s' [reached: %s, radius: %.1f]","",reached,at<float>(cmd,0x44));
        else
            used+=snprintf(dest+used,size-used," goal (%.1f, %.1f, %.1f) [reached: %s, radius: %.1f]",
                           vec(cmd,0)[0],vec(cmd,0)[1],vec(cmd,0)[2],reached,at<float>(cmd,0x44));
    }
    return used;
}

static bool selected115(Character* n)
{
    auto p=(Process*)n;
    return g_1575e50[0x3d]&&sub_001b080(sub_0a73e90(),p->m_pHandle,p->field_8c);
}


// @func 0x000ecd30
void sub_00ecd30(Character* n,void* cmd)
{
    I32 kind=at<I32>(cmd,0x38);
    if(kind==-1)return;
    at<U64>(cmd,0x48)=at<U64>(g_156a480,0x38);
    auto path=spline115((U8*)cmd+0x10);
    auto mode=at<I32>(cmd,0x20);
    sub_078b000(&at<Unk_CatmullRomHandle>(cmd,0x10),nullptr);
    at<I32>(cmd,0x20)=0;
    if(sub_00ed100(kind)){
        auto from=sub_00f1fb0(n,true,nullptr);
        at<U8>(tracker(n),0x50)=(at<U8>(tracker(n),0x50)&~8)|(kind==2?8:0);
        if(!tracker(n)->sub_07c5510(&at<Unk_SplineTransfer>(cmd,0x10),path,mode,from)){
            if(path!=from){
                sub_0bedd70("SNPC '%s': could not build spline transfer request '%s' -> '%s'\n","",
                            from?sub_0784d80(from):"<null>",path?sub_0784d80(path):"<null>");
                RECON_ASSERT(false,"false",file115,"RequestBehavior",0x8b2);
            }
            return;
        }
        RECON_ASSERT(spline115((U8*)cmd+0x10),"pNewSpline != NULL",file115,"RequestBehavior",0x8b8);
    }
    auto& count=at<I32>(n,0x438);
    auto cap=at<I32>(n,0x448);
    if(count==cap){
        sub_0bedd70("SimpleNpc '%s' overflowed behavior request queue! Dropping oldest request!\n",slot<const char*>(n,0x30));
        if(count>0){
            --count;
            auto& head=at<I32>(n,0x430);
            if(++head>=cap)head-=cap;
        }
    }
    auto& tail=at<I32>(n,0x434);
    auto index=tail;
    if(++tail==cap)tail=0;
    count++;
    memcpy(at<U8*>(n,0x440)+0x50*index,cmd,0x50);
    at<I32>(n,0x6e0)=frame(n);
    if(selected115(n)){
        char text[256];
        sub_00ed110(cmd,text,256);
    }
}


// @func 0x000f0810
void sub_00f0810(Character* n,const char* layer,const char* mode,I32 a,I32 b)
{
    RECON_ASSERT(layer,"layer",file115,"RequestAnimationOverlay",0x540);
    RECON_ASSERT(mode,"mode",file115,"RequestAnimationOverlay",0x541);
    auto overlays=at<Unk_AnimOverlays*>(sub_07dcc00((NdGameObject*)n),0x48);
    RECON_ASSERT(overlays,"pOverlays",file115,"RequestAnimationOverlay",0x544);
    if(!overlays)return;
    U32 id=StringToStringId(layer,true);
    if(overlays->GetLayerIndex(id)<0){
        sub_0bedd70("SNPC: Request for unknown overlay layer '%s' <- mode '%s'\n",layer,mode);
        return;
    }
    auto before=overlays->sub_09ee550(id);
    auto next=sub_0108c90("simple-npc",layer,mode);
    selected115(n);
    overlays->sub_09ee180(next,false);
    if(before!=next)sub_00e7e20(moveOf(n),id,a,b);
}

struct alignas(16) Request115 {
    V goal;
    Unk_SplineTransfer transfer;
    I32 kind;
    U32 mover,flags;
    float radius;
    U64 stamp;
    Request115():goal(zero()),kind(-1),mover(0),flags(0),radius(-1),stamp(0){
        // Every construction site then clears the transfer through one more "none" handle
        // copied into both handles (e.g. 0xed59f..0xed5b8, 0xf8ff6..0xf901c).
        Unk_CatmullRomHandle none;
        sub_078b000(&none,NULL);
        transfer.m_spline=none;
        transfer.m_from=none;
        transfer.m_value=0;
    }
};
static_assert(sizeof(Request115)==0x50,"behavior queue entry");


// @func 0x000f8d00
Unk_ScriptValue sub_00f8d00(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto n=sub_00ed3e0(args.sub_0812670(g_1520710,g_1520714));
    if(n)sub_00f2560(n);
    return Unk_SV(0);
}


// @func 0x000f8da0
Unk_ScriptValue sub_00f8da0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto n=sub_00ed3e0(args.sub_0812670(g_1520710,g_1520714));
    return Unk_SV(n?sub_00e6020(moveOf(n)):0);
}


// @func 0x000f8e40
Unk_ScriptValue sub_00f8e40(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto n=sub_00ed3e0(args.sub_0812670(g_1520710,g_1520714));
    auto id=args.sub_0811a90(0,g_1520714);
    auto blend=args.NextFloat(0,g_1520714);
    if(n)sub_00e5980(moveOf(n),id,blend);
    return Unk_SV(0);
}


// @func 0x000f8f10
Unk_ScriptValue sub_00f8f10(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto n=sub_00ed3e0(args.sub_0812670(g_1520710,g_1520714));
    args.sub_0811a90(0,g_1520714);
    if(n){
        Request115 cmd;
        cmd.kind=0;
        sub_00ecd30(n,&cmd);
    }
    return Unk_SV(0);
}


// @func 0x000f9060
Unk_ScriptValue sub_00f9060(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto n=sub_00ed3e0(args.sub_0812670(g_1520710,g_1520714));
    auto id=args.sub_0811a90(0,g_1520714);
    auto mode=args.sub_08119f0(0,g_1520714);
    if(n&&id){
        Request115 cmd;
        sub_00f19e0(n,&cmd,1,id,mode,0);
        sub_00ecd30(n,&cmd);
    }
    return Unk_SV(0);
}


// @func 0x000f91f0
Unk_ScriptValue sub_00f91f0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto n=sub_00ed3e0(args.sub_0812670(g_1520710,g_1520714));
    auto id=args.sub_0811a90(0,g_1520714);
    auto mode=args.sub_08119f0(0,g_1520714);
    if(n&&id){
        Request115 cmd;
        sub_00f19e0(n,&cmd,2,id,mode,0);
        sub_00ecd30(n,&cmd);
    }
    return Unk_SV(0);
}


// @func 0x000f9380
Unk_ScriptValue sub_00f9380(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto n=sub_00ed3e0(args.sub_0812670(g_1520710,g_1520714));
    auto id=args.sub_0811a90(0,g_1520714);
    auto mover=args.sub_0811a90(0,g_1520714);
    auto mode=args.sub_08119f0(0,g_1520714);
    if(n&&id&&mover){
        Request115 cmd;
        sub_00f19e0(n,&cmd,2,id,mode,mover);
        sub_00ecd30(n,&cmd);
    }
    return Unk_SV(0);
}


// @func 0x000f9530
Unk_ScriptValue sub_00f9530(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto n=sub_00ed3e0(args.sub_0812670(g_1520710,g_1520714));
    auto goal=(const V*)args.sub_0811b90(g_1520710,g_1520714);
    auto mask=args.sub_08119f0(0,g_1520714);
    auto flag=args.sub_08119d0(true,g_1520714);
    auto radius=args.NextFloat(-1,g_1520714);
    if(n&&goal){
        Request115 cmd;
        cmd.flags=mask|(flag?4:0);
        cmd.radius=radius;
        cmd.kind=3;
        cmd.goal=*goal;
        sub_00ecd30(n,&cmd);
    }
    return Unk_SV(0);
}


// @func 0x000f9910
Unk_ScriptValue sub_00f9910(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);   // r8d = 1 at 0xf9930
    auto n=sub_00ed3e0(args.sub_0812670(g_1520710,g_1520714));
    auto goal=args.sub_0811a90(0,g_1520714);
    auto mask=args.sub_08119f0(0,g_1520714);
    auto flag=args.sub_08119d0(true,g_1520714);
    auto radius=args.NextFloat(-1,g_1520714);
    if(n&&goal){
        Request115 cmd;
        cmd.flags=mask|(flag?4:0);
        cmd.radius=radius;
        cmd.kind=4;
        cmd.mover=goal;
        sub_00ecd30(n,&cmd);
    }
    return Unk_SV(0);
}


// @func 0x000f9720
Unk_ScriptValue sub_00f9720(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto n=sub_00ed3e0(args.sub_0812670(g_1520710,g_1520714));
    auto result=n?sub_0bee150(slot<U32>(n,0x260)):0;
    return Unk_SV(result==0xfb777d0e||result==0xbce52abe);
}


// @func 0x000f97d0
Unk_ScriptValue sub_00f97d0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto n=sub_00ed3e0(args.sub_0812670(g_1520710,g_1520714));
    if(!n)return Unk_SV(0);
    if(at<I32>(n,0x430)>=0){
        for(int i=0;i<at<I32>(n,0x438);i++){
            auto c=command(n,i);
            if(!sub_00f25b0(n,c))break;
            if((1u<<(at<U32>(c,0x38)&31))&0x18)return Unk_SV(0);
        }
    }
    return Unk_SV(sub_00f0360(n)-3>1 || at<U8>(n,0x8ed));
}


// @func 0x000f9af0
Unk_ScriptValue sub_00f9af0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto n=sub_00ed3e0(args.sub_0812670(g_1520710,g_1520714));
    auto proc=n?sub_00ff570((U8*)n+0x8c0):nullptr;
    return Unk_SV(proc?at<U32>(proc,0xa8):0);
}


// @func 0x000f9ba0
Unk_ScriptValue sub_00f9ba0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto n=sub_00ed3e0(args.sub_0812670(g_1520710,g_1520714));
    auto mode=(const char*)args.sub_0811b70("no-change",g_1520714);
    auto layer=(const char*)args.sub_0811b70("locomotion",g_1520714);
    auto a=args.sub_08119f0(0,g_1520714);
    auto b=args.sub_08119f0(0,g_1520714);
    if(n&&layer&&mode)sub_00f0810(n,layer,mode,a,b);
    return Unk_SV(0);
}


// @func 0x000f9cb0
Unk_ScriptValue sub_00f9cb0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto n=sub_00ed3e0(args.sub_0812670(g_1520710,g_1520714));
    auto id=args.sub_0811a90(0x23691828,g_1520714);
    auto flag=args.sub_08119d0(false,g_1520714);
    if(n)sub_00e5e40(moveOf(n),id?id:0x23691828,flag);
    return Unk_SV(0);
}


// @func 0x000f9da0
Unk_ScriptValue sub_00f9da0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto n=sub_00ed3e0(args.sub_0812670(g_1520710,g_1520714));
    auto id=args.sub_0811a90(0,g_1520714);
    if(n&&id)sub_00f1e00(n,id);
    return Unk_SV(0);
}


// @func 0x000f9e60
Unk_ScriptValue sub_00f9e60(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto n=sub_00ed3e0(args.sub_0812670(g_1520710,g_1520714));
    auto flag=args.sub_08119d0(true,g_1520714);
    if(n)setFlags(n,(flags(n)&~0x800)|(flag?0x800:0));
    return Unk_SV(0);
}


// @func 0x000f9f40
Unk_ScriptValue sub_00f9f40(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto n=sub_00ed3e0(args.sub_0812670(g_1520710,g_1520714));
    auto val=args.NextFloat(1,g_1520714);
    if(n)at<float>(sub_09f9630(sub_07dcc00((NdGameObject*)n)),0xa4)=val;
    return Unk_SV(0);
}


// @func 0x000fa020
Unk_ScriptValue sub_00fa020(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto n=sub_00ed3e0(args.sub_0812670(g_1520710,g_1520714));
    auto val=args.NextFloat(1,g_1520714);
    if(n)sub_00e61d0(moveOf(n),val);
    return Unk_SV(0);
}


// @func 0x000fa0e0
Unk_ScriptValue sub_00fa0e0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto n=sub_00ed3e0(args.sub_0812670(g_1520710,g_1520714));
    auto radius=args.NextFloat(15,g_1520714);
    auto other=n?sub_00fd3e0(g_1575e50,n,radius):nullptr;
    return Unk_SV(other?at<U32>(other,0xa8):0);
}

struct Entry115 {Vec dist;U32 id;U8 pad[60];};


// @func 0x000fae40
void sub_00fae40(Entry115* list,I32 count,I32 (*cmp)(const float*,const float*),I32* stack,I32 size)
{
    auto compare=[cmp](const Entry115& a,const Entry115& b){return cmp((const float*)&a,(const float*)&b);};
    // Records have a stride of 0x50, but only the first 0x44 bytes move.
    auto copy=[](Entry115& dst,const Entry115& src){__builtin_memmove(&dst,&src,0x44);};
    auto swap=[copy](Entry115& a,Entry115& b){
        Entry115 tmp;
        copy(tmp,a);
        copy(a,b);
        copy(b,tmp);
    };
    I32 lo=0,hi=count-1,top=0;
    for(;;){
        if(hi-lo<7){
            for(int i=lo+1;i<=hi;i++){
                Entry115 item;
                copy(item,list[i]);
                int j=i;
                while(j>0&&compare(list[j-1],item)>0){
                    copy(list[j],list[j-1]);
                    j--;
                }
                copy(list[j],item);
            }
            if(!top)break;
            hi=stack[top--];
            lo=stack[top--];
            continue;
        }
        swap(list[lo+1],list[(lo+hi)>>1]);
        if(compare(list[lo],list[hi])>0)swap(list[lo],list[hi]);
        if(compare(list[lo+1],list[hi])>0)swap(list[lo+1],list[hi]);
        if(compare(list[lo],list[lo+1])>0)swap(list[lo],list[lo+1]);
        Entry115 pivot;
        copy(pivot,list[lo+1]);
        int i=lo+1,j=hi;
        for(;;){
            do{++i;}while(i<=j&&compare(list[i],pivot)<0);
            do{--j;}while(j>=i&&compare(list[j],pivot)>0);
            if(j<i)break;
            swap(list[i],list[j]);
        }
        copy(list[lo+1],list[j]);
        copy(list[j],pivot);
        RECON_ASSERT(top+2<=size,"jstack <= (I32)bufferSize","../../shared/src\\corelib/util/bigsort.h","QuickSort",0x4f);
        if(hi-i+1>=j-lo){
            stack[++top]=i;
            stack[++top]=hi;
            hi=j-1;
        }else{
            stack[++top]=lo;
            stack[++top]=j-1;
            lo=i;
        }
    }
}


// @func 0x000fa1c0
Unk_ScriptValue sub_00fa1c0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto pos=(const V*)args.sub_0811b90(g_1520710,g_1520714);
    auto radius=args.NextFloat(15,g_1520714);
    U32 faction=args.sub_0811a10(0,g_1520714);
    args.NextFloat(-1,g_1520714);
    U8 side=sub_0062b70(faction);
    if(!pos||radius<=0||!g_1645f10.sub_07ce750(side))return Unk_SV(0);
    alignas(16) U8 out[0x910];
    sub_00fd390(g_1575e50,out,side,pos,radius);
    auto count=at<U32>(out,0x904);
    if(!count)return Unk_SV(0);
    ScopedTempAllocator temp("",0,"");
    auto list=(Entry115*)::operator new[](count*0x50);
    U32 id=sub_07b60f0();
    auto group=sub_07b3f80(id,nullptr);
    if(!args.sub_0811990(group))return Unk_SV(0);
    auto offset=at<U32>(out,0x900);
    for(U32 i=0;i<count;i++){
        auto member=out+(offset+i)*0x30;
        auto delta=pos->m-vec(member,0);
        list[i].dist=UnkV_Dot3(delta,delta);
        list[i].id=at<U32>(member,0x20);
    }
    if(count>=2){
        ScopedTempAllocator tmp("",0,"");
        auto bytes=count*0x50;
        sub_00fae40(list,count,sub_00fa460,(I32*)::operator new[](bytes),bytes);
    }
    for(U32 i=0;i<count;i++)append115(group,list[i].id);
    return Unk_SV(id);
}


// @func 0x000efa30
U32 sub_00efa30(Character* n)
{
    auto entries=(U8*)::operator new[](0xc0);
    for(int i=0;i<8;i++){
        at<U32>(entries,i*24+20)=0;
        at<U64>(entries,i*24+8)=0;
    }
    at<void*>(n,0x8a0)=entries;
    at<U64>(n,0x8a8)=8;
    at<U64>(n,0x8b0)=0;
    at<I32>(n,0x8b8)=at<I32>(g_156a480,0x30)-1;
    slot<void>(n,0x210);
    return 0;
}

static void* propRecord115(Character* n)
{
    auto id=at<U32>(n,0x3d4);
    if(!id)return nullptr;
    auto module=sub_01b0e70((Unk_ScriptPointer*)&g_151a138);
    return (void*)sub_0bc4d50(id,at<U32>(module,4),nullptr);
}
static Process* heldProp115(void* control)
{
    if(!control)return nullptr;
    I32 index=propIndex115(control,4);
    return index==-1?nullptr:propAt115(control,index);
}


// @func 0x000f8610
Process* sub_00f8610(Character* n,U32 id)
{
    auto& props=at<void*>(n,0x718);
    auto previous=heldProp115(props);
    auto control=props;
    if(!control)return nullptr;
    if(previous&&sub_06c0f30(previous)==id)return previous;
    if(previous){
        dropProp115(control,previous);
        sub_0a7f5b0(previous);
    }
    Process* result=nullptr;
    if(id){
        if(auto record=propRecord115(n))
            sub_01bdff0((Unk_1495080*)control,record,0x7fffffff,false);
        else{
            Unk_WeaponSpawnData spawn;
            spawn.m_40=at<U64>(n,0x78);
            spawn.m_48=at<U32>(n,0x8c);
            spawn.m_58=0x61a48e01;
            spawn.m_5c=0x19d64d2a;
            spawn.m_78=id;
            spawn.m_7c=0x7fffffff;
            result=sub_06be8f0(&spawn);
            if(result)giveProp115(control,result,4);
        }
    }
    heldProp115(props);
    return result;
}


// @func 0x000ef970
void sub_00ef970(Character* n)
{
    if(heldProp115(at<void*>(n,0x718)))return;
    if(auto info=slot<void*>(n,0x138)){
        bool def=false;
        auto found=sub_079ea80(at<Unk_EntityDbTable*>(info,0x68),0x5c514121);
        if(found&&sub_079eb50(found,&def))return;
    }
    if(auto rec=propRecord115(n))
        if(at<U32>(rec,0))sub_00f8610(n,at<U32>(rec,0));
}


// @func 0x000efb20
U32 sub_00efb20(Character* n,U64 arg,void* source)
{
    auto rec=propRecord115(n);
    auto cfg=at<void*>(n,0x3c0);
    auto& props=at<void*>(n,0x718);
    if((rec&&at<U32>(rec,0))||(cfg&&at<U32>(cfg,0x1c))||at<U32>(source,0x630)){
        props=::operator new(0x60);
        initProps115(props);
    }
    if(props)loadProps115(props,source);
    U32 result=((NdGameObject*)n)->NdGameObject::vf_5e0(arg,(U64)source);
    sub_01ac740((Unk_DmSet*)source,sub_07e0050((Process*)n));
    return result;
}


// @func 0x000f03f0
I32 sub_00f03f0(Character* n,void* anim)
{
    AllocateOverlays(anim,at<U32>(settings(n),0xcc),true);
    auto layers=at<Unk_AnimOverlays*>(anim,0x48);
    RECON_ASSERT(layers,"pOverlays",file115,"SetupAnimOverlays",0x525);
    if(!layers)return 0xcf60004;
    layers->sub_09ee180(sub_0108c90("simple-npc","performance","no-change"),false);
    layers->sub_09ee180(at<U32>(n,0x418),false);
    layers->sub_09ee180(sub_0108c90("simple-npc","injured","no-change"),true);
    layers->sub_09ee180(at<U32>(n,0x41c),false);
    layers->sub_09ee180(sub_0108c90("simple-npc","carry","default"),true);
    return 0;
}


// @func 0x000f0550
void sub_00f0550(Character* n,void* anim)
{
    auto cfg=settings(n);
    U32 kind=slot<U32>(n,0x260);
    U32 ids[]={0x76655cc5,0xdaed7278};
    U32 first=slot<U32>(n,0x668);
    U32 second=kind==0x9d1378e2?7:slot<U32>(n,0x660);
    U32 third=slot<U32>(n,0x670);
    Unk_AnimStateLayerParams params;
    sub_09f8590(&params);
    params.m_mode=1;
    params.m_priority=14;
    params.m_08=first;
    params.m_0c=second;
    params.m_10=third|(U64(0x4000)<<32);
    params.m_28=2;
    params.m_20=(U64)ids;
    params.m_2c=0x101;
    sub_09f8b50(anim,0x7339d08c,&params);
    if(auto obj=at<void*>(n,0x410))slot<void>(obj,8,anim);
    if(at<U16>(cfg,0xbe)){
        sub_09f8a20(anim,0xd7d78739,1,6,2);
        at<U8>(n,0x3ba)|=16;
        if(at<U8>(cfg,0xbe))sub_09f8ea0(anim,0x388a0699,1,13);
    }
    if(at<U32>(n,0x3d4)){
        sub_09f8a20(anim,0x2dcf3713,1,5,2);
        at<U8>(n,0x3ba)|=8;
    }
    at<U32>(at<void*>(n,0x3c0),0x5c)=0x5d2424dc;
    at<U32>(n,0x3cc)=0x5d2424dc;
}


// @func 0x000f0730
void sub_00f0730(Character* n,void* anim)
{
    auto cfg=settings(n);
    at<U16>(anim,0x288)=1;
    if(auto obj=at<void*>(n,0x410))slot<void>(obj,16,anim);
    if(at<U8>(cfg,0xbe)){
        auto ctrl=::operator new(0x2c8);
        sub_0a07670(ctrl,n);
        at<void*>(n,0x700)=ctrl;
        sub_09f5120(sub_09fa580(anim,0x388a0699,ctrl), 1, 0, 1);
    }
}


// @func 0x000f1710
void sub_00f1710(Character* n,U32 a,U32 b)
{
    if(at<U8>(settings(n),0xc6))((NdGameObject*)n)->NdGameObject::vf_3c0(a,b);
}


// @func 0x000f1f00
void* sub_00f1f00(Character* n,U32 mask)
{
    if(at<I32>(n,0x430)>=0){
        for(int i=0;i<at<I32>(n,0x438);i++){
            auto c=command(n,i);
            if(!sub_00f25b0(n,c))break;
            if((1u<<(at<U32>(c,0x38)&31))&mask)return c;
        }
    }
    return nullptr;
}


// @func 0x000f1e50
bool sub_00f1e50(Character* n)
{
    if(sub_00f1f00(n,0x18))return false;
    return at<U32>(n,0x6d0)-3>1||at<U8>(n,0x8ed);
}


// @func 0x000f4cd0
void sub_00f4cd0(Character* n,U32 id)
{
    at<U8>(n,0x3b9)|=0x80;
    if(auto draw=sub_07e0050((Process*)n)){
        sub_0ad09c0(draw,0x200);
        sub_0ad0930(draw,0x48000);
    }
    if(auto body=at<Composite939*>(n,0x210))sub_091c500(body,0);
    if(auto layer=sub_09f9d20(sub_07dcc00((NdGameObject*)n),0x2dcf3713))
        sub_09f5120((AnimLayer*)layer, 0, 0.1f, 1);
    // Q14: copy both IDs as 32-bit payloads, then pass two separate invalid slots.
    Unk_BoxedValue param0, param1, param2, param3;
    const U32 actorId = at<U32>(n, 0xa8);
    param0.m_type = 3;
    __builtin_memcpy(&param0.m_value, &actorId, sizeof(U32));
    param1.m_type = 3;
    __builtin_memcpy(&param1.m_value, &id, sizeof(U32));
    param2.m_type = 0;
    param2.m_value = 0;
    param3.m_type = 0;
    param3.m_value = 0;
    sub_0777390(&g_1642b90, 0xb4fddda5, &param0, &param1, &param2, &param3);
}


// @func 0x000f1ae0
void sub_00f1ae0(Character* n,bool skip)
{
    if(!skip){
        auto loc=at<BoundFrame>(n,0xd0).GetLocatorWs();
        V direction(zero()-forward(loc.m_rot.m));
        sub_00e9880(moveOf(n),&direction);
    }
    sub_00f4cd0(n,0);
    V value(zero());
    sub_07deaa0((NdGameObject*)n,&value);
}


// @func 0x000f20e0
void sub_00f20e0(Unk_AnimData* anim)
{
    auto proc=Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(anim,0xa0),at<U32>(anim,0xa8));
    auto n=sub_00ed3e0(proc);
    auto loc=at<BoundFrame>(n,0xd0).GetLocatorWs();
    auto& old=at<Locator>(n,0x390);
    bool changed=(_mm_movemask_ps(_mm_cmpeq_ps(loc.m_pos.m,old.m_pos.m))&7)!=7||
                  _mm_movemask_ps(_mm_cmpeq_ps(loc.m_rot.m,old.m_rot.m))!=15;
    old=loc;
    auto& body=at<Composite939*>(n,0x210);
    if(changed){
        if(body){
            auto cache=&at<Unk_AnimDataSub28>(anim,0x28);
            auto world=at<Locator*>(anim,0x38);
            for(int i=0;i<at<U16>(at<void*>(cache,0),14);i++){
                int parent=sub_09f6e20(cache,i);
                auto base=parent<0?loc:world[parent];
                auto joint=sub_09f6c50(cache,i);
                Locator current;
                current.m_pos.m=base.m_pos.m+UnkQ_Rotate(base.m_rot.m,joint->m_trans.m);
                current.m_rot.m=UnkQ_Mul(base.m_rot.m,joint->m_rot.m);
                sub_09f6c30(cache,i,&current);
            }
        }
        anim->SetLocator(loc);
        if(!(at<U8>(anim,0)&1)){
            sub_07e83f0(n,(U8*)anim,&loc);
            sub_07e94c0((U8*)anim);
        }
    }
    if(body){
        sub_09206a0(body);
        UpdateCloth(body);
    }
}


// @func 0x000f2420
void sub_00f2420(Character* n)
{
    if(at<U32>(n,0x144)&0x40000)return;
    at<U32>(n,0x144)|=0x40000;
    at<Locator>(n,0x390)=at<BoundFrame>(n,0xd0).GetLocatorWs();
    auto& anim=at<Unk_AnimData*>(n,0x158);
    if(anim){
        sub_07e0830((NdGameObject*)n,0);
        sub_09ff3b0((Unk_AnimMgr*)g_172ad80,anim,(void*)sub_00f20e0);
    }
}


// @func 0x000f24b0
void sub_00f24b0(Character* n)
{
    if(!(at<U32>(n,0x144)&0x40000))return;
    auto cfg=settings(n);
    at<U32>(n,0x144)&=~0x40000;
    sub_07e0830((NdGameObject*)n,at<U8>(cfg,0xe7)||at<void*>(n,0x718)?3:2);
    sub_09ff3b0((Unk_AnimMgr*)g_172ad80,at<Unk_AnimData*>(n,0x158),nullptr);
}


// @func 0x000f6530
V* sub_00f6530(V* out,Character* n)
{
    auto loc=at<BoundFrame>(n,0xd0).GetParentSpace();
    out->m=UnkQ_InvRotate(loc->m_rot.m,vec(n,0x230));
    return out;
}


// @func 0x000f6ad0
void sub_00f6ad0(Character* n,const V* pos)
{
    auto loc=at<BoundFrame>(n,0xd0).GetParentSpace();
    vec(n,0x840)=UnkQ_InvRotate(loc->m_rot.m,pos->m-loc->m_pos.m);
}


// @func 0x000f6b60
void sub_00f6b60(Character* n,void* arg)
{
    Unk_EffInfo info;
    U64 a=0,b=0;
    if(auto obj=at<void*>(n,0x160)){
        slot<void>(obj,0x38,&info,arg,n,(U8*)n+0x758,&a,&b,n,0,0,0,0);
        slot<void>(obj,0x40,&info);
    }
}


// @func 0x000f84f0
bool sub_00f84f0(Character* n)
{
    U32 stamp=at<U32>(g_156a480,0x30);
    if(at<U32>(n,0x8b8)==stamp)return false;
    at<U32>(n,0x8b8)=stamp;
    if(at<U32>(n,0x8a8)){
        auto dict=&at<FactDictionary>(n,0x8a0);
        FactEntry actor(0xffb75566,Unk_BoxedValue{at<U32>(n,0xa8),0,3});
        sub_0007480(dict,&actor);
        U8 faction=at<U8>(n,0x178);
        FactEntry side(0x38b89420,Unk_BoxedValue{sub_07ce230(&faction),0,3});
        sub_0007480(dict,&side);
    }
    return true;
}


// @func 0x000fa6b0
void* sub_00fa6b0(SsAnimate* state)
{
    auto ctrl=sub_07dcc00(state->GetOwner());
    RECON_ASSERT(ctrl,"pAnimControl",file115,"HookGetScriptInfo",0x95);
    auto info=sub_09f9630(ctrl);
    RECON_ASSERT(info,"pInfo",file115,"HookGetScriptInfo",0x98);
    RECON_ASSERT(state->sub_075d7d0()==0x7339d08c,"false",file115,"HookGetScriptInfo",0x9d);
    return (U8*)info+0x130;
}


// @func 0x000fa7b0
U32 sub_00fa7b0(SsAnimate* state,Unk_SsAnimateParams* req,bool additive)
{
    RECON_ASSERT(state->sub_075d7d0()==0x7339d08c,"false",file115,"HookGetPluggableStateId",0xb4);
    BoundFrame out;
    bool bound=sub_075d1d0(req,&out,state->GetOwner(),nullptr);
    auto mask=at<U32>(req,0x70);
    U32 result=at<U32>(req,0);
    if(!(mask&0x400000)){
        bound|=(mask&0x20)!=0;
        U32 type=at<U32>(req,0x3c);
        if(type!=4){
            if(additive)
                result=type==1?(bound?0x92105fc2:0x3d93e866):(bound?0x4fc83b90:0xefbd0734);
            else
                result=type==1?(bound?0xd92da6b0:0xc028d73f):(bound?0xc16536ee:0x75354064);
        }
    }
    return result&&at<U32>(req,0x58)?sub_0be8610(result,"-gesture",true):result;
}


// @func 0x000fa8e0
void sub_00fa8e0(SsAnimate* state)
{
    state->SsAnimate::sub_075fcd0();
    auto n=(Character*)state->GetOwner();
    Request115 cmd;
    cmd.kind=5;
    sub_00ecd30(n,&cmd);
}


// @func 0x000fa990
bool sub_00fa990(SsAnimate* state,const Unk_SsAnimateRequest& req,U32 id,bool add,const BoundFrame* frame,U32* handle)
{
    bool ok=state->SsAnimate::HookFadeToState(req,id,add,frame,handle);
    auto n=state->GetOwner();
    auto layer=slot<void*>(n,0x2d0);
    if(ok){
        // Q14: Fetch the movement object before reading the animation request field.
        auto* move = moveOf(n);
        at<U32>(move,0x180)=at<U32>((void*)&req,0x74);
        if(layer){
            U32 gesture=at<U32>((void*)&req,0x58);
            if(gesture)slot<void>(layer,0x98,gesture);
            else{
                U64 empty=0;
                slot<void>(layer,0xa0,&empty);
            }
        }
    }
    return ok;
}


// @func 0x000faa40
bool sub_00faa40(SsAnimate* state)
{
    auto n=(Character*)state->GetOwner();
    return at<U32>(n,0x6d0)==5||sub_00f1f00(n,1<<5);
}


// @func 0x000fac90
bool sub_00fac90(Unk_AnimStateInstance* state,void*,void* data)
{
    auto mask=at<U32>(state,0xf8);
    if(!(mask&0x28)||!(mask&0x80000))return true;
    BoundFrame frame(state->sub_09e2d40());
    if(at<RigidBody*>(data,8)==at<RigidBodyHandle>((void*)&state->sub_09e2d40(),8).ToBody()){
        if(g_1575574[8])frame.GetLocatorWs();
        vec(&frame,0x40)+=vec(data,0x10);
        state->sub_09e2cc0(frame);
    }
    return true;
}


// @func 0x000ecb10
void sub_00ecb10(SsAnimate* state)
{
    auto n=(Character*)state->GetOwner();
    if(at<U32>(state,0xa8))sub_00ecc70(n);
    auto first=at<I32>(n,0x438)>0&&at<I32>(n,0x430)>=0?command(n,0):nullptr;
    if(!first||!sub_00f25b0(n,first)){
        Request115 cmd;
        cmd.kind=0;
        sub_00ecd30(n,&cmd);
    }
    state->SsAnimate::sub_075fea0();
}


// @func 0x000ef760
void sub_00ef760(Character* n)
{
    auto data=at<void*>(n,0x260);
    if(!data)return;
    auto poly=sub_08991d0(&at<NavPolyHandle>(n,0x868));
    Unk_NavMesh* mesh=nullptr;
    if(poly){
        auto handle=at<Unk_NavMeshHandle>(poly,0x58);
        mesh=sub_08990d0(&handle);
    }
    Unk_NavMeshHandle handle;
    sub_08990b0(&handle,mesh);
    at<Unk_NavMeshHandle>(data,0x10)=handle;
    if(mesh){
        auto loc=at<BoundFrame>(n,0xd0).GetLocatorWs();
        auto local=UnkQ_InvRotate(vec(mesh,0x90),loc.m_pos.m-vec(mesh,0x80));
        for(int i=0;i<3;i++){
            U32 bits=at<U32>(&local,i*4);
            U32 exp=(bits>>23)&255;
            U16 half=exp<=112?0:exp>142?0x7c00:(bits>>13)-0x1c000&0x7fff;
            at<U16>(data,i*2)=half|((bits>>16)&0x8000);
        }
    }
    if(poly)at<U8>(data,0x24)=(at<U8>(data,0x24)&~0x40)|(at<U8>(poly,0x61)&0x40);
}


// @func 0x000f1790
I32 sub_00f1790(Character* n,Unk_ProcessSpawnInfo* info)
{
    auto cfg=settings(n);
    bool enabled=at<U8>(cfg,0xc5);
    at<U32>(n,0x3bc)=sub_00fd190(g_1575e50,n,enabled?at<float>(cfg,0x9c):0,enabled?at<float>(cfg,0x98):0);
    slot<void>(moveOf(n),0x58);
    auto& kind=at<U32>(n,0x424);
    if(!kind)kind=tracker(n)&&tracker(n)->sub_07c6560()?0xb02bcf8d:0x41c84248;
    Request115 cmd;
    if(kind==0xb02bcf8d||kind==0x1cd7af1e)
        sub_00f19e0(n,&cmd,kind==0xb02bcf8d?1:2,at<U32>(n,0x6d4),0,0);
    else cmd.kind=0;
    if(cmd.kind!=-1)sub_00ecd30(n,&cmd);
    auto result=((NdGameObject*)n)->NdGameObject::vf_68(info);
    at<U32>(n,0x144)=(at<U32>(n,0x144)&~0x1000)|(at<U8>(cfg,0xc7)<<12);
    at<void*>(n,0x710)=at<void*>(n,0x3c0)=nullptr;
    if(auto draw=sub_07e0050((Process*)n))sub_0ad09c0(draw,0x2000);
    bool def=false;
    if(slot<bool>(info,8,0x8fed4799,&def))sub_00f1ae0(n,true);
    return result;
}


// @func 0x000f1bb0
void sub_00f1bb0(Character* n,I64 delta,uintptr_t lo,uintptr_t hi)
{
    auto relocate=[&](int offset,int method){
        auto& ptr=at<void*>(n,offset);
        if(ptr){
            if(method>=0)slot<void>(ptr,method,delta,lo,hi);
            if(method==-2)relocateProps115(ptr,delta,lo,hi);
            if(ptr&&(uintptr_t)ptr>=lo&&(uintptr_t)ptr<hi)ptr=(U8*)ptr+delta;
        }
    };
    relocate(0x708,0);
    relocate(0x6f0,0x30);
    relocate(0x6f8,0x30);
    relocate(0x700,0x40);
    relocate(0x718,-2);
    relocate(0x6e8,-1);
    relocate(0x410,0x18);
    relocate(0x8a0,-1);
    relocate(0x860,8);
    relocate(0x440,-1);
    ((NdGameObject*)n)->NdGameObject::vf_10(delta,lo,hi);
}


// @func 0x000f2e50
void sub_00f2e50(Character* n)
{
    sub_00f2790(n);
    at<SsAnimate*>(n,0x6e8)->sub_075f690(0);
    slot<void>(moveOf(n),0x48);
    float dt=GetProcessDeltaTime();
    int period=at<int>(n,0x9b8);
    if(period>g_1519ac8)period=g_1519ac8;
    if(at<U32>(g_156a488,0x2f64))period=1;
    if(dt>0){
        auto tick=at<I64>(at<void*>((void*)&g_1524a70,0x18),0x28);
        if(U32(tick%period)==slot<U32>(n,0xd0)%U32(period))sub_00f2fa0(n);
        else sub_00f39a0(n);
    }
    if(at<void*>(n,0x410))
        if(auto anim=sub_07dcc00((NdGameObject*)n))
            if(auto layer=sub_09fad80(anim))
                sub_09fe4c0(layer,(Unk_AnimInstanceVisitor)sub_00f3c80,at<void*>(n,0x410));
    if(at<U8>(settings(n),0xf9))sub_00f3ca0(n);
    ((NdGameObject*)n)->NdGameObject::vf_340();
}


// @func 0x000f45f0
void sub_00f45f0(Character* n)
{
    ((NdGameObject*)n)->NdGameObject::vf_350();
    auto cfg=settings(n);
    if(at<U32>(n,0x3bc)!=g_15204e0&&(g_1575e50[11]||at<U8>(cfg,0xc5))){
        sub_00fd2f0(g_1575e50,n,at<U32>(n,0x3bc),at<float>(cfg,(flags(n)&0x8000)?0xa0:0x9c),at<float>(cfg,0x98));
        sub_00f4750(n);
    }
    if(at<U8>(cfg,0xc9)&&g_1575e50[0x3e]&&!g_1575e50[13]&&!(flags(n)&1))slot<void>(n,0x230);
    else slot<void>(n,0x238);
    if(!at<U8>(cfg,0xca)){
        bool on=sub_00f3f50(n,false);
        auto draw=(IDrawControl*)sub_07e0050((Process*)n);
        if(on)sub_0ad0180(draw);
        else sub_0ad0260(draw);
    }
    if(((Unk_ListenMode*)g_178c858)->sub_0a9d5e0(0))sub_00f4950(n);
    if(at<I32>(n,0x9a0)>0)--at<I32>(n,0x9a0);
}


// @func 0x000f50c0
V* sub_00f50c0(V* out,Character* n,const V* goal,const V* axis)
{
    auto& dir=vec(n,0x7b0);
    auto weight=fill(3*GetProcessDeltaTime());
    dir+=(axis->m-dir)*weight;
    auto& point=vec(n,0x7c0);
    auto& velocity=vec(n,0x7d0);
    Vec target=goal->m;
    Vec offset=point-target;
    float dt=GetProcessDeltaTime(),x=dt*20;
    Vec decay=fill(1/(1+x+x*(x*0.48f)+x*(x*(x*0.235f))));
    Vec step=(velocity+offset*fill(20))*fill(dt);
    velocity=(velocity-step*fill(20))*decay;
    out->m=(target+(offset+step)*decay)+zero();
    Vec direction=dir;
    float projection=dot(direction,out->m-goal->m);
    if(__builtin_fabsf(projection)>0.25f){
        velocity=zero();
        projection=clamp(projection,-0.25f,0.25f);
    }
    // Project every step onto the axis, including points already inside the limit.
    out->m=direction*fill(projection)+goal->m;
    point=out->m;
    return out;
}


// @func 0x000f6960
void sub_00f6960(Character* n,const V* matrix)
{
    auto rotate=[matrix](Vec v){return matrix[0].m*fill(v[0])+matrix[1].m*fill(v[1])+matrix[2].m*fill(v[2]);};
    vec(n,0x780)=rotate(vec(n,0x780));
    vec(n,0x770)=rotate(vec(n,0x770))+matrix[3].m;
    vec(n,0x7a0)=rotate(vec(n,0x7a0))+matrix[3].m;
    vec(n,0x7c0)=rotate(vec(n,0x7c0))+matrix[3].m;
    vec(n,0x7b0)=rotate(vec(n,0x7b0));
    vec(n,0x7d0)=zero();
}


// @func 0x000f4750
void sub_00f4750(Character* n)
{
    if(flags(n)&0x100)return;
    auto caster=at<Unk_RayCaster*>(n,0x860);
    RECON_ASSERT(caster,"m_pRayCaster",".\\game/ai/simple/simple-npc.h","GetRayCaster",0xb8);
    auto ray=caster->GetRay(0);
    float dt=GetProcessDeltaTime()==0?1/30.f:GetProcessDeltaTime();
    auto& frame=at<BoundFrame>(n,0xd0);
    auto center=frame.GetLocatorWs().m_pos.m+fill(dt)*xz(vec(n,0x230));
    auto q=frame.GetParentSpace()->m_rot.m;
    auto down=zero()-UnkQ_Rotate(q,_mm_setr_ps(0,1,0,0));
    source115(ray,V(center-down*fill(0.75f)));
    dest115(ray,V(center+down));
    at<U32>(ray,0x20)=at<U8>(settings(n),0xc3)?2:0x10001a;
    at<U8>(ray,0x5a)|=1;
}


// @func 0x000f3ca0
void sub_00f3ca0(Character* n)
{
    auto player=GetPlayer(0);
    if(!player||!sub_04aefd0(player))return;
    float radius=at<float>(n,0x74c);
    auto a=sub_07dcbe0((NdGameObject*)n);
    auto b=sub_07dcbe0((NdGameObject*)player);
    auto diff=b.m-a.m;
    if(dot(diff,diff)>(radius+0.4f)*(radius+0.4f))return;
    V pos=at<BoundFrame>(player,0xd0).GetLocatorWs().m_pos;
    V goal(pos.m+a.m+unit(diff,_mm_setr_ps(1,0,0,0))*fill(radius+0.4f)-b.m);
    auto col=&at<Unk_NdPlayerCollision>(player,0x1e30);
    auto target=sub_07fce40(col,&pos,&goal,sub_07f9950(col),false,(Process*)n,false);
    ((NdLocatableObject*)player)->sub_07cde20(target);
    auto p=(Process*)player;
    Unk_BoxedValue result,empty={};
    sub_0a71ca0(&result,nullptr,0,0x1b827c31,p->m_pHandle,p->field_8c,&empty,&empty,&empty,&empty);
}


// @func 0x000f5270
V* sub_00f5270(V* out,Character* n,const V* previous,const V* proposed)
{
    *out=*proposed;
    auto reference=vec(n,0x770);
    auto goal=_mm_blend_ps(proposed->m,reference,2);
    auto corrected=goal;
    if(!(flags(n)&0x40)&&at<void*>(n,0x758)){
        V smooth,point(goal);
        sub_00f50c0(&smooth,n,&point,&at<V>(n,0x780));
        corrected=_mm_blend_ps(proposed->m,smooth.m,2);
    }else{
        vec(n,0x7b0)=vec(n,0x780);
        vec(n,0x7c0)=reference;
    }
    if(g_15207a0[0xa0])corrected=goal;
    if(at<void*>(n,0x758)){
        if(flags(n)&0x40)out->m=_mm_blend_ps(proposed->m,corrected,2);
        else{
            Vec delta=corrected-previous->m;
            Vec change=proposed->m-previous->m;
            Vec limit=_mm_max_ps(UnkV_SafeSqrt(UnkV_Dot3(change,change)),fill(0.01f));
            Vec distance=UnkV_SafeSqrt(UnkV_Dot3(delta,delta));
            out->m=previous->m+_mm_min_ps(distance,limit)*unit(delta,zero());
        }
        at<float>(n,0x750)=0;
    }else if(flags(n)&0x20){
        float drop=-at<float>(n,0x748)*GetProcessDeltaTime();
        out->m=previous->m+_mm_setr_ps(0,drop,0,drop);
        at<float>(n,0x750)+=GetProcessDeltaTime();
    }
    return out;
}


// @func 0x000f39a0
void sub_00f39a0(Character* n)
{
    auto move=moveOf(n);
    sub_00e7f00(move,false);
    Locator loc=at<Locator>(move,0x70);
    V previous=at<V>(n,0x110);
    auto layer=sub_09fa100(sub_07dcc00((NdGameObject*)n),0x7339d08c);
    auto snap=sub_09fbd70(layer);
    auto& offset=vec(n,0x790);
    if(snap&&(at<U8>((void*)snap,0x69)&2))offset=zero();
    else{
        if(at<void*>(n,0x758))at<float>(n,0x748)=0;
        else at<float>(n,0x748)+=GetProcessDeltaTime()*10;
        V corrected;
        sub_00f5270(&corrected,n,&previous,&loc.m_pos);
        offset=corrected.m-loc.m_pos.m;
        if(flags(n)&0x40)setFlags(n,flags(n)&~0x40);
        else offset*=fill(1-sub_09df4d0(layer,0x200,2));
        loc.m_pos.m+=offset;
    }
    ((NdLocatableObject*)n)->sub_07cddf0(loc);
    sub_00ef760(n);
    if(at<U32>(n,0x6d0)==5||sub_00f1f00(n,1<<5)||at<U8>(settings(n),0xe7)){
        at<I32>(n,0x9b4)=at<I32>(at<void*>(n,0x6e8),0x84);
        setFlags(n,flags(n)|0x200000);
    }else{
        if(flags(n)&0x200000)sub_00e72f0(move,at<I32>(n,0x9b4));
        setFlags(n,flags(n)&~0x200000);
    }
}


// @func 0x000f8350
void sub_00f8350(Character* n,void* event)
{
    if(flags(n)&8)return;
    auto source=Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(event,8),at<U32>(event,0x10));
    if(!at<U32>(event,0xa4)){
        struct Hit {
            V direction,point;
            float time;
            bool flag;
        } data={V(unit(vec(event,0xd0),_mm_setr_ps(1,0,0,0))),at<V>(event,0xc0),-1,bool(at<U8>(event,0x9b4)&1)};
        sub_00e9880(moveOf(n),&data.direction);
        sub_00f4cd0(n,at<U32>(source,0xa8));
    }
}


// @func 0x000f8910
void sub_00f8910(U8* state)
{
    auto n=at<Character*>(state,8);
    settings(n);
    auto sphere=sub_07dcbe0((NdGameObject*)n);
    bool active=sub_00fd670(g_1575e50,&sphere)&&!g_1575e50[0x40];
    setFlags(n,(flags(n)&~1)|active);
    sub_07e99a0(state);
    slot<void>(moveOf(n),0x38);
    sub_00f4dc0(n);
    auto caster=at<Unk_RayCaster*>(n,0x860);
    RECON_ASSERT(caster,"m_pRayCaster",".\\game/ai/simple/simple-npc.h","GetRayCaster",0xb8);
    auto ray=caster->GetRay(0);
    bool hit=(at<U8>(ray,0x5a)&6)==6;
    auto body=hit?hitBody115(ray):nullptr;
    RigidBodyHandle handle;
    sub_0a6dec0(&handle,body);
    memcpy((U8*)n+0x760,&handle,12);
    if(hit)slot<void>(n,0x1a8,body);
    if(auto other=at<void*>(n,0x6f8))slot<void>(other,0x20);
    auto loc=at<BoundFrame>(n,0xd0).GetParentSpace();
    V out;
    sub_00e4fe0(&out,&at<Unk_SimpleTarget>(n,0x810),loc,&at<Locator>(n,0x110));
    at<V>(n,0x840)=out;
    sub_00f6aa0(n);
}


// @func 0x000f8af0
bool sub_00f8af0(Character* n,Process* waiter,U32 arg,float distance)
{
    if(!tracker(n))return false;
    void* request=nullptr;
    auto spline=sub_00f1fb0(n,true,&request);
    if(tracker(n)->sub_07c6560()!=spline){
        if(!spline){
            selected115(n);
            return false;
        }
        RECON_ASSERT(request,"pRequest",file115,"NotifyAtSplineDistance",0x15ba);
    }else if(!(distance>tracker(n)->sub_07c6370(true))){
        at<float>(n,0x284)=g_1121254;
        sub_078b000(&at<Unk_CatmullRomHandle>(n,0x2b0),nullptr);
        selected115(n);
        return false;
    }
    at<float>(n,0x284)=distance;
    sub_078b000(&at<Unk_CatmullRomHandle>(n,0x2b0),spline);
    sub_076ea40(&at<Unk_SsAction>(n,0x288),waiter->m_pHandle,waiter->field_8c,arg);
    selected115(n);
    return true;
}


// @func 0x000fa4a0
Unk_ScriptValue sub_00fa4a0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto n=sub_00ed3e0(args.sub_0812670(g_1520710,g_1520714));
    bool skip=args.sub_08119d0(false,g_1520714);
    if(n)sub_00f1ae0(n,skip);
    return Unk_SV(0);
}


U32 g_1575678;

// @func 0x000fb5d0
void sub_00fb5d0()
{
    g_1575678=0;
    initPad115(g_1575680);
    auto type=(Unk_TypeRecord*)g_1575760;
    auto id=StringToStringId("SimpleNpc",true);
    auto parent=StringToStringId("NdGameObject",true);
    sub_0beb8e0(type,(void*)"SimpleNpc",id,(Unk_TypeCreateFn)sub_00ed370,0x3e800,parent);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,type,g_1520448);
    sub_001b9a0(&g_15757f0,"SimpleNpc","Active",(Unk_StateFactoryFn)sub_00ed3a0,StringToStringId("Active",true),6);
    auto bind=[](int index,const char* name,Unk_ScriptNativeFn fn){
        sub_0bc3b70(&g_1575818[index],&fn,StringToStringId(name,true));
    };
    bind(0,"simple-npc-no-bucket",(Unk_ScriptNativeFn)sub_00f8ca0);
    bind(1,"simple-npc-clear-requests",(Unk_ScriptNativeFn)sub_00f8d00);
    bind(2,"simple-npc-get-loco-state",(Unk_ScriptNativeFn)sub_00f8da0);
    bind(3,"simple-npc-force-loco-state",(Unk_ScriptNativeFn)sub_00f8e40);
    bind(4,"simple-npc-request-idle",(Unk_ScriptNativeFn)sub_00f8f10);
    bind(5,"simple-npc-request-spline-move",(Unk_ScriptNativeFn)sub_00f9060);
    bind(6,"simple-npc-request-spline-flock",(Unk_ScriptNativeFn)sub_00f91f0);
    bind(7,"simple-npc-request-spline-flock-with-mover",(Unk_ScriptNativeFn)sub_00f9380);
    bind(8,"simple-npc-request-flock-to-goal",(Unk_ScriptNativeFn)sub_00f9530);
    bind(9,"simple-npc-is-female?",(Unk_ScriptNativeFn)sub_00f9720);
    bind(10,"simple-npc-reached-goal?",(Unk_ScriptNativeFn)sub_00f97d0);
    bind(11,"simple-npc-request-chase",(Unk_ScriptNativeFn)sub_00f9910);
    bind(12,"simple-npc-get-chase-target",(Unk_ScriptNativeFn)sub_00f9af0);
    bind(13,"simple-npc-set-anim-overlay",(Unk_ScriptNativeFn)sub_00f9ba0);
    bind(14,"simple-npc-set-anim-params",(Unk_ScriptNativeFn)sub_00f9cb0);
    bind(15,"simple-npc-set-nav-group",(Unk_ScriptNativeFn)sub_00f9da0);
    bind(16,"simple-npc-enable-adjust-to-nav-mesh",(Unk_ScriptNativeFn)sub_00f9e60);
    bind(17,"simple-npc-set-movement-speed-scale",(Unk_ScriptNativeFn)sub_00f9f40);
    bind(18,"simple-npc-set-turn-rate-scale",(Unk_ScriptNativeFn)sub_00fa020);
    bind(19,"simple-npc-find-nearest-victim",(Unk_ScriptNativeFn)sub_00fa0e0);
    bind(20,"simple-npc-find-neighbors",(Unk_ScriptNativeFn)sub_00fa1c0);
    bind(21,"simple-npc-die",(Unk_ScriptNativeFn)sub_00fa4a0);
}


// @func 0x000ed460
void sub_00ed460(Character* n)
{
    base115(n);
    at<void**>(n,0)=vt_14808b0+2;
    at<U32>(n,0x3bc)=g_15204e0;
    at<void*>(n,0x3c0)=nullptr;
    memset((U8*)n+0x3e0,0,0x38);
    at<I32>(n,0x3e8)=at<I32>(n,0x400)=-1;
    at<I32>(n,0x430)=at<I32>(n,0x434)=at<I32>(n,0x438)=0;
    at<void*>(n,0x440)=nullptr;
    at<I32>(n,0x448)=0;
    auto buffer=(U8*)n+0x450;
    for(int i=0;i<8;i++)new(buffer+0x50*i) Request115;
    at<void*>(n,0x440)=buffer;
    at<I32>(n,0x448)=8;
    memset((U8*)n+0x6dc,0,0x34);
    memset((U8*)n+0x718,0,0x18);
    vec(n,0x730)=_mm_setr_ps(0,0,0,1);
    memset((U8*)n+0x740,0,0x14);
    memset((U8*)n+0x758,0,0x14);
    vec(n,0x770)=zero();
    vec(n,0x780)=vec(n,0x7b0)=_mm_setr_ps(0,1,0,0);
    vec(n,0x790)=vec(n,0x7a0)=vec(n,0x7c0)=vec(n,0x7d0)=zero();
    at<U32>(n,0x7e0)=0;
    memset((U8*)n+0x7e8,0,12);
    memset((U8*)n+0x7f8,0,12);
    sub_00e4f30(&at<Unk_SimpleTarget>(n,0x810));
    memset((U8*)n+0x840,0,0x28);
    new((U8*)n+0x868) NavPolyHandle(nullptr);
    memset((U8*)n+0x870,0,0x20);
    memset((U8*)n+0x8a0,0,0x18);
    memset((U8*)n+0x8c0,0,12);
    sub_00ff640((U8*)n+0x8f0);
    memset((U8*)n+0x998,0,0x18);
    at<U32>(n,0x3b8)=0x20;
}


// @func 0x000f4dc0
void sub_00f4dc0(Character* n)
{
    auto& frame=at<BoundFrame>(n,0xd0);
    auto transform=frame.sub_0a7c430();
    auto caster=at<Unk_RayCaster*>(n,0x860);
    RECON_ASSERT(caster,"m_pRayCaster",".\\game/ai/simple/simple-npc.h","GetRayCaster",0xb8);
    auto ray=caster->GetRay(0);
    auto ps=frame.GetParentSpace();
    if(!(at<U8>(ray,0x5a)&2)){
        vec(n,0x770)=vec(n,0x110);
        return;
    }
    auto& ground=at<U64>(n,0x758);
    ground=0;
    if(at<U8>(ray,0x5a)&4){
        auto local=[&](Vec v){return UnkQ_InvRotate(ps->m_rot.m,UnkQ_Rotate(transform.m_rot.m,v));};
        auto delta=unit(vec(ray,0x10)-vec(ray,0),zero())*fill(at<float>(ray,0x40)-0.75f);
        vec(n,0x770)=vec(n,0x110)+local(delta);
        vec(n,0x780)=local(vec(ray,0x30));
        ground=at<U16>(ray,0x26);
        if(!slot<U64>(n,0x678))ground=0x100;
        vec(n,0x7a0)=vec(n,0x770);
    }
    if(!(flags(n)&0x200))setFlags(n,flags(n)|0x240);
}


// @func 0x000f5a80
Locator sub_00f5a80(Character* n,void*,void* input)
{
    auto move=moveOf(n);
    switch(at<U32>(input,0xa20)){
    case 0:sub_01020d0((Process*)n);break;
    case 1:sub_01020f0((Process*)n,input);break;
    case 2:sub_0102b20((Process*)n,input);break;
    case 3:case 4:
        sub_0103d10((Process*)n,input);
        if(at<U32>(input,0xa20)==4){
            auto target=sub_00ed3e0(sub_00ff570((U8*)n+0x8c0));
            if(target)at<I32>(target,0x6dc)=frame(target);
        }
        break;
    }
    if(flags(n)&0x40000)sub_0101b80((Process*)n);
    if(at<U8>(input,0xd41)&&(g_1575e50[0x26]||g_1575e50[0x27]||g_1575e50[0x28])&&tracker(n)){
        if(auto path=tracker(n)->sub_07c6560()){
            sub_0789f20(path,nullptr);
            tracker(n)->GetCurrentPoint();
        }
    }
    if(at<U32>(n,0x6d0)==5||sub_00f1f00(n,1<<5)||at<U8>(at<void*>(input,0x10),0xe7)){
        at<I32>(n,0x9b4)=at<I32>(at<void*>(n,0x6e8),0x84);
        setFlags(n,flags(n)|0x200000);
    }else{
        if(flags(n)&0x200000)sub_00e72f0(move,at<I32>(n,0x9b4));
        setFlags(n,flags(n)&~0x200000);
    }
    return sub_00e8d90(move,at<U8>(input,0xd41));
}


// @func 0x000eeba0
I32 sub_00eeba0(Character* n,Unk_Targetable* target)
{
    static const struct {U32 slot,id;} points[]={
        {0,0x4f62cd9d},{1,0x9c4fb3b0},{7,0xc41df4de},{2,0x1ec37151},
        {8,0x879756d8},{14,0x8e1d5eef},{9,0x3411880a},{3,0xf23d57ff},
        {4,0xc7ccd918},{5,0xce0d66d3},{6,0xbed82340},{10,0x56b68bd7},
        {11,0x63470530},{12,0xf336091c},{13,0xc6c787fb}
    };
    int count=(flags(n)&8)?4:(flags(n)&4)?15:1;
    for(int i=0;i<count;i++){
        Unk_TargetSpot spot;
        spot.m_attachIdx=FindAttachPoint((NdGameObject*)n,points[i].id);
        target->AddSpot(points[i].slot,spot);
    }
    return 0;
}


// @func 0x000ef080
I32 sub_00ef080(Character* n,void* info)
{
    auto option=[info](U32 id,bool def){return slot<bool>(info,8,id,&def);};
    alignas(32) U8 params[0x80]={};
    at<float>(params,0x50)=1;
    at<float>(params,0x54)=-1;
    params[0x70]=1;
    if(flags(n)&8){
        if((flags(n)&0x4000)||g_1575e50[0x15])return 0;
        params[0x59]=params[0x5b]=1;
        auto& type=at<I32>(params,0x10);
        type=8;
        if(option(0x5e61ec3a,false))type=0;
        if(option(0x3a878a4b,false))type=1;
        if(option(0xdbd3f292,false))type=2;
        else if(option(0xaa3c24e3,false))type=3;
        slot<void>(n,0x380,params);
        auto body=at<Composite939*>(n,0x210);
        if(!body)return 0;
        bool a=option(0xa35aa4e4,false),b=option(0xc6cc3582,false);
        if(a||b)sub_091dd60(body,a?(b?11:4):9);
        sub_07e27c0((NdGameObject*)n,true);
        if(!option(0xb7ac754,true))sub_0921780(body,false);
        if(option(0x8d3f49ef,false)||option(0xdde5eca6,false))sub_0921890(body,0);
        else if(auto entity=at<void*>(info,0x58)){
            if(auto prop=sub_079ea80(at<Unk_EntityDbTable*>(entity,0x68),0xd5287e92)){
                float one=1;
                float scale=sub_079ebe0(prop,&one);
                sub_0921840(body,true);
                sub_0921890(body,scale<1e-6f?1e6f:1/scale);
            }
        }
        return 0;
    }
    auto& script=at<Unk_ScriptPointer>(n,0x3f8);
    auto reset=[&](U32 id){
        Unk_ScriptPointer value={nullptr,-1,id,nullptr};
        sub_002e8f0(&value);
        script=value;
    };
    reset(0);
    if(!(flags(n)&0x4000)&&!g_1575e50[0x15]){
        reset((flags(n)&4)?0x1f80658a:0xb1b52446);
        if(auto def=Unk_ScriptPointerGet(&script)){
            at<void*>(params,0)=n;
            at<I32>(params,0x10)=2;
            at<U32>(params,0x14)=at<U32>(def,0);
            at<void*>(params,0x18)=slot<void*>(n,0x3a8);
            at<void*>(params,0x48)=def;
            auto status=slot<I32>(n,0x380,params);
            if(status>0)return status;
        }else reset(0);
    }
    if(auto body=at<Composite939*>(n,0x210)){
        sub_091dc40(body,0xe2b046b4);
        sub_091dd60(body,6);
        sub_091e0a0(body,0x40000);
        sub_091e0f0(body,true);
        sub_091e040(body,13);
        for(U32 i=0;i<at<U32>(body,0x10);i++){
            auto rigid=(RigidBody*)(at<U8*>(body,0x48)+i*0x120);
            if(sub_0907650(rigid)==0x19d64d2a){
                sub_0909670(rigid,13);
                sub_0909800(rigid,0x200);
            }
        }
        at<U8>(body,0)|=2;
        if(!sub_091c500(body,2))return 0xcf60005;
    }
    return 0;
}


// @func 0x000f4950
void sub_00f4950(Character* n)
{
    if(!g_15761d0[0x288])return;
    auto cfg=(U8*)LookupPointer(0xd1c44138);
    if(!cfg)return;
    Vec velocity=vec(n,0x230);
    bool active=slot<bool>(n,0x420);
    if(active){
        float speed=length(velocity);
        if(speed>at<float>(cfg,0x24))slot<void>(n,0x2b8,0);
        else if(speed>at<float>(cfg,0x40))slot<void>(n,0x2b0,0);
    }
    int tick=frame(n);
    auto age=[&](int offset){return (tick-at<I32>(n,offset))/300.f;};
    auto profile=cfg+(age(0x9ac)<at<float>(cfg,0x1c)?0x28:age(0x9a8)<at<float>(cfg,0x20)?0x44:0x60);
    auto& intensity=at<float>(n,0x9b0);
    float target=active?at<float>(profile,0):0;
    float speed=active?1/(at<float>(profile,4)+0.001f):2;
    if(target<intensity)speed=-speed;
    intensity+=age(0x9a4)*speed;
    if((speed>0&&intensity>target)||(speed<0&&intensity<target))intensity=target;
    intensity=clamp(intensity,0,1);
    auto wave=[&](int offset){return sub_00c3ae0((int(at<float>(profile,offset))*tick%300)/300.f);};
    float pulse=wave(12);
    wave(20);
    float value=clamp(intensity-pulse*at<float>(profile,8),0,1);
    V color(_mm_setr_ps(0,0,clamp(2*value-1,0,1),clamp(2*value,0,1)));
    sub_07deaa0((NdGameObject*)n,&color);
    at<I32>(n,0x9a4)=tick;
    slot<void>(n,0x2a8,0.f);
}


// @func 0x000f5610
void sub_00f5610(Character* n,void* anim,bool usePath)
{
    auto obj=(NdLocatableObject*)n;
    auto& frame=at<BoundFrame>(n,0xd0);
    if(at<void*>(n,0x708)&&usePath&&!g_1575574[10]){
        auto current=frame.GetLocatorWs();
        Locator next;
        if(slot<bool>(at<void*>(n,0x708),0x18,&current,&next)){
            auto horizontal=norm(xz(forward(current.m_rot.m)));
            V direction(norm(_mm_blend_ps(horizontal,forward(next.m_rot.m),2)));
            auto cross=[](Vec a,Vec b){return _mm_permute_ps(a*_mm_permute_ps(b,9)-b*_mm_permute_ps(a,9),9);};
            auto side=norm(cross(_mm_setr_ps(0,1,0,0),direction.m));
            V up(norm(cross(direction.m,side)));
            next.m_rot=sub_0c6e230(direction,up,true);
            obj->sub_07cdd90(next);
        }
        return;
    }
    bool allowed=true;
    auto layer=sub_09fabc0(anim,0x7339d08c);
    sub_09fe630((Unk_AnimStateLayer*)layer,(Unk_AnimInstanceVisitor)sub_00f5a60,&allowed);
    if(!allowed)return;
    U32 mode=at<U32>(n,0x7e0);
    if(mode>1)return;
    Vec q=mode?vec(n,0x120):frame.GetLocatorWs().m_rot.m;
    q=_mm_blend_ps(zero(),q,10);
    V upright(UnkV_NormalizeOr(q,UnkV_Dot4(q,q),zero()));
    if(mode)obj->sub_07cdf00(upright);
    else obj->sub_07cded0(upright);
}


// @func 0x000f65c0
void sub_00f65c0(Character* n,RigidBody* body)
{
    auto obj=(NdLocatableObject*)n;
    if(body){
        if(auto p=sub_0a6c2d0(body)){
            auto ctrl=at<Unk_PlatformControl*>(p,0x278);
            if(!ctrl||at<RigidBodyHandle>(ctrl,0x428).ToBody()!=body||!sub_08a1cd0(ctrl))
                body=obj->sub_07cdf20();
        }
    }
    Unk_Binding binding(body);
    if(at<Unk_Binding>(n,0xd0)==binding)return;
    auto old=at<BoundFrame>(n,0xd0).GetParentSpace();
    Vec position=body?vec(body,0):zero();
    Vec rotation=body?vec(body,0x10):_mm_setr_ps(0,0,0,1);
    auto delta=UnkQ_InvRotate(rotation,old->m_pos.m-position);
    auto q=UnkQ_Mul(UnkQ_Conj(rotation),old->m_rot.m);
    V change[4]={V(UnkQ_Rotate(q,_mm_setr_ps(1,0,0,0))),
                 V(UnkQ_Rotate(q,_mm_setr_ps(0,1,0,0))),
                 V(UnkQ_Rotate(q,_mm_setr_ps(0,0,1,0))),
                 V(_mm_blend_ps(delta,fill(1),8))};
    obj->NdLocatableObject::vf_1a8((U64)body);
    sub_00f6960(n,change);
}

static const Unk_NavPoly* nearPoly115(const Unk_NavPoly* poly,Unk_NavMesh* mesh,const V& point)
{
    V local(UnkQ_InvRotate(vec(mesh,0x90),point.m-vec(mesh,0x80))-vec(mesh,0x50));
    if(sub_089bef0(poly,local))return poly;
    for(int i=0;i<poly->m_numAdjacent;i++){
        U32 index=poly->m_adjacent[i];
        if(index==-1u)continue;
        RECON_ASSERT(index<at<U16>(mesh,0x7c),"i < m_polyCount","../../shared/src\\gamelib/gameplay/nav/nav-mesh.h","GetPoly",0x124);
        auto neighbor=at<Unk_NavPoly*>(mesh,0x48)+index;
        if(sub_089bef0(neighbor,local))return neighbor;
    }
    return nullptr;
}


// @func 0x000efd00
I32 sub_00efd00(Character* n,V* out,const V* start,const V* goal,void* data,bool probe)
{
    *out=*goal;
    auto& handle=at<NavPolyHandle>(n,0x868);
    auto poly=sub_08991d0(&handle);
    const Unk_NavPoly* target=nullptr;
    if(poly)target=nearPoly115(poly,sub_08991b0(&handle),*goal);
    if(!target){
        Unk_FindNavMeshParams query={};
        query.m_pos=*goal;
        query.m_yThreshold=1;
        query.m_bindSpawnerId=g_1133080;
        sub_089a6e0(g_1520860,&query);
        target=query.m_pPoly;
    }
    if(probe){
        float margin=at<float>(at<void*>(data,0x10),0x60);
        Unk_NavMeshMoveEx move={};
        move.m_iEdge=-1;
        move.m_start=*start;
        move.m_move.m=goal->m-start->m;
        move.m_pStartPoly=poly;
        auto dir=unit(move.m_move.m,zero());
        if(margin>0)move.m_move.m+=dir*fill(margin);
        move.m_start.m-=dir*fill(0.01f);
        move.m_move.m+=dir*fill(0.01f);
        g_1575a50.sub_00fbf30(&move,at<U32>(n,0x420));
        move.m_pPoly=poly;
        if(poly&&!move.m_hit&&(!target||margin>0))sub_00fc1b0(&move,sub_08991b0(&handle));
        if(move.m_hit){
            target=move.m_pPoly;
            if(margin>0)move.m_end.m-=dir*fill(margin);
            *out=move.m_end;
            if(target){
                auto id=at<Unk_NavMeshHandle>((void*)target,0x58);
                if(auto mesh=sub_08990d0(&id)){
                    auto diff=goal->m-move.m_end.m;
                    auto normal=move.m_normal.m;
                    V slide(move.m_end.m+diff-normal*fill(dot(normal,diff)));
                    if(auto end=nearPoly115(target,mesh,slide)){
                        target=end;
                        *out=slide;
                    }else{
                        Unk_NavMeshProbe q;
                        q.m_pos=slide;
                        q.m_radius=1;
                        q.m_pPoly=nullptr;
                        sub_089da70(mesh,&q);
                        if(q.m_pPoly){
                            target=q.m_pPoly;
                            *out=q.m_nearest;
                        }
                    }
                }
            }
        }
    }
    handle=NavPolyHandle(target);
    return 0;
}


// @func 0x000f2790
void sub_00f2790(Character* n)
{
    Request115 req;
    auto& head=at<I32>(n,0x430);
    auto& count=at<I32>(n,0x438);
    auto& kind=at<I32>(n,0x6d0);
    while(count>0&&head>=0){
        auto first=command(n,0);
        if(!sub_00f25b0(n,first))break;
        req=*(Request115*)first;
        count--;
        if(++head>=at<I32>(n,0x448))head-=at<I32>(n,0x448);
        auto cfg=settings(n);
        if((flags(n)&0x8000)&&req.kind!=5)continue;
        if(selected115(n)){
            char desc[256];
            sub_00ed110(&req,desc,sizeof(desc));
        }
        auto old=kind;
        kind=req.kind;
        if(kind!=5&&old==5){
            struct {void** table;Character* actor;} ctrl={vt_1481038+2,n};
            Unk_Event event;
            Unk_BoxedValue reason={0,0,2},empty={};
            sub_0084f80(&event,0xd9cb0c6d,nullptr,0,&reason,&empty,&empty,&empty);
            sub_0760a30(&event,(Unk_SsAnimateController*)&ctrl);
            sub_0a72680(&event);
        }
        if(kind==1||kind==2){
            // The name argument is the empty-string constant (0x109bd86) in this build.
            RECON_ASSERTF(tracker(n),"m_pSplineTracker",file115,"UpdateBehavior",0x99e,
                          "SimpleNpc '%s' has no spline tracker!","");
            RECON_ASSERTF(!tracker(n)->sub_07c5bb0(),"!m_pSplineTracker->IsTransferInProgress()",file115,"UpdateBehavior",0x99f,
                          "SimpleNpcs shouldn't be using the SplineTracker transfer mechanism");
            auto current=tracker(n)->sub_07c6560();
            if(auto path=spline115(&req.transfer)){
                if(current!=path){
                    at<U8>(n,0x3ba)&=~2;
                    at<I32>(n,0x6e4)=frame(n);
                    memset((U8*)n+0x870,0,0x20);
                    slot<void>(tracker(n),8,path,0);
                }
                auto loc=at<BoundFrame>(n,0xd0).GetLocatorWs();
                tracker(n)->sub_07c6630(&loc.m_pos);
            }
        }
        auto chase=(U8*)n+0x8c0;
        sub_00ff4f0(chase,0,0,-1,0);
        if(kind==0)at<float>(n,0x6d8)=0;
        if(kind>=1&&kind<=4){
            at<float>(n,0x6d8)=1;
            if(kind!=1){
                float extent=at<U8>(cfg,0xe8)?sub_00e6240(moveOf(n),0x2c3b883d,nullptr):0;
                if(kind==3)sub_00ff410(chase,&req.goal,req.flags,req.radius,extent);
                else sub_00ff4f0(chase,req.mover,req.flags,req.radius,extent);
            }
        }
        at<U16>(n,0x8ec)=0;
    }
}


// @func 0x000f7bf0
void sub_00f7bf0(Character* n,const Unk_Event* event)
{
    bool inactive=flags(n)&0x8000;
    auto attack=sub_003dd90(event);
    if(!attack){
        sub_0c84610(3);
        sub_0c84640("SNpc '%s' got an attack even with no attack info\n","");
        return;
    }
    bool direct=!at<U32>(attack,0xa4);
    if(!direct&&inactive)return;
    auto source=Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(attack,8),at<U32>(attack,0x10));
    sub_00f8350(n,attack);
    if(!(flags(n)&0x8000))return;
    bool special=direct&&(at<U8>(attack,0x9b4)&1);
    sub_04b92d0(g_15e1f70,(NetCharacter*)n,false,special);
    bool upgrade=sub_06c49d0(at<U32>(attack,0xa0),&at<Unk_WeaponUpgrades>(attack,0x858));
    if(!source)return;
    if(at<U32>(source,0x30)==0xa5a63e9b&&special){
        auto ctx=GetContextProcess();
        Unk_Event msg;
        sub_00134e0(&msg,0x13011b9c,ctx?ctx->m_pHandle:nullptr,ctx?ctx->field_8c:0);
        auto push=[&](U64 value,U32 type){
            RECON_ASSERT(msg.m_numParams<64,"m_numParams < kMaxFixedParams",".\\ndlib/process/event.h","PushParam",0xb8);
            msg.m_params[msg.m_numParams++]={value,0,type};
        };
        push(0x203a0b28,3);
        push(0x7f7fffff,6);
        push(0x7f7fffff,6);
        push(0,3);
        push(U64(upgrade)<<47,5);
        push(0xffffffff,3);
        push(1,1);
        sub_0a72050(&msg,source,false);
        sub_0a72680(&msg);
    }
    Unk_BoxedValue target,arg={at<U32>(attack,0xa4),0,3},result,empty={};
    auto p=(Process*)n;
    sub_0becb20((BoxedValue*)&target,{p->m_pHandle,p->field_8c});
    sub_0a71ca0(&result,nullptr,0,0x463230c3,source->m_pHandle,source->field_8c,&target,&arg,&empty,&empty);
}


// @func 0x000f3f50
bool sub_00f3f50(Character* n,bool test)
{
    if(!n||!sub_07e3df0((NdGameObject*)n))return false;
    float padding=sub_0ad0340((IDrawControl*)sub_07e0050((Process*)n))?0.1f:0;
    float scale=test&&(flags(n)&16)?0.75f:1;
    auto camera=sub_0aa82a0(0);
    bool debug=g_15761d0[0x62];
    V normal=at<V>(camera,0x220);
    V center(vec(camera,0x230)+normal.m*fill(at<float>(camera,0x248)));
    Vec delta=center.m-at<BoundFrame>(n,0xd0).GetLocatorWs().m_pos.m;
    if(!debug&&dot(delta,delta)>9)return false;
    V corners[8],origin(zero());
    sub_0aaa4a0((Unk_RenderCamera*)camera,(Unk_Vec4f*)corners,(Unk_Vec4f*)&origin,0,0);
    float limit=length(center.m-corners[0].m);
    auto body=at<void*>(n,0x210);
    bool result=false;
    for(U32 i=0;i<at<U32>(body,0x10);i++){
        auto item=at<U8*>(body,0x48)+i*0x120;
        if((at<U32>(item,0xac)&0xe000)!=0x4000)continue;
        auto shape=at<void*>(item,0xe8);
        if(!shape)continue;
        auto half=UnkQ_Rotate(vec(item,0x10),_mm_setr_ps(0,at<float>(shape,0x24)*0.5f,0,0))*fill(scale);
        float radius=at<float>(shape,0x20);
        if(!(radius>0)){
            radius=at<float>(shape,0x28);
            if(radius<at<float>(shape,0x2c))radius=at<float>(shape,0x2c);
        }
        radius=(radius+padding)*scale;
        V a(vec(item,0)-half),b(vec(item,0)+half);
        if(test&&!(flags(n)&16)){
            auto axis=half+half;
            float size=length(axis);
            float t=size>1e-6f?dot(center.m-a.m,unit(axis,zero()))/size:0;
            auto sep=center.m-(a.m+axis*fill(clamp(t,0,1)));
            if(dot(sep,sep)<=radius*radius)result=true;
        }else{
            V closest;
            sub_0924c90(center,normal,a,b,&closest,nullptr);
            float distance=dot(normal.m,center.m-closest.m);
            if(__builtin_fabsf(distance)<=radius){
                auto projected=closest.m+normal.m*fill(distance);
                auto offset=projected-center.m;
                float size=length(offset);
                if(size>limit)projected=center.m+offset*fill(limit/size);
                auto sep=closest.m-projected;
                if(dot(sep,sep)<radius*radius)result=true;
            }
        }
        if(result&&!debug)break;
    }
    return result&&(test||sub_0037b70((Process*)n));
}


// @func 0x000f5d10
void sub_00f5d10(Character* n,void* out)
{
    auto cfg=settings(n);
    auto move=moveOf(n);
    auto kind=at<U32>(n,0x6d0);
    auto& frame=at<BoundFrame>(n,0xd0);
    at<Character*>(out,0)=n;
    at<U32>(out,8)=at<U32>(n,0x420);
    at<void*>(out,0x10)=cfg;
    at<U32>(out,0xa20)=kind;
    at<U8>(out,0xd41)=0;
    if(kind==2||g_1575e50[11]){
        auto pos=frame.GetLocatorWs().m_pos;
        sub_00fd340(g_1575e50,(U8*)out+0x30,n,&pos,at<float>(cfg,0x5c));
        if(g_1575e50[0x20]&&at<U8>(out,0xd41))frame.GetLocatorWs();
    }else at<U64>(out,0x930)=0;
    at<V>(out,0x940)=frame.GetLocatorWs().m_pos;
    // These horizontal vectors use the unguarded reciprocal square root.
    auto horizontal=[](__m128 v){
        v=xz(v);
        return _mm_mul_ps(v,UnkV_RsqrtNR(UnkV_Dot3(v,v)));
    };
    auto direction=horizontal(forward(frame.GetLocatorWs().m_rot.m));
    vec(out,0x950)=direction;
    auto perpendicular=[](__m128 v){
        auto x=_mm_permute_ps(v,0);
        auto y=_mm_permute_ps(v,0x54);
        return _mm_unpackhi_ps(_mm_blend_ps(v,_mm_sub_ps(_mm_setzero_ps(),x),8),y);
    };
    vec(out,0x960)=perpendicular(direction);
    auto heading=horizontal(sub_00e5180(&at<float>(move,0xf8)).m);
    vec(out,0x970)=heading;
    float speed=at<float>(move,0xfc);
    at<float>(out,0xa18)=speed;
    at<float>(out,0xa1c)=sub_00e6210(move,speed)?0:speed;
    vec(out,0x980)=perpendicular(vec(out,0x970));
    at<Unk_NavPoly*>(out,0x20)=sub_08991d0(&at<NavPolyHandle>(n,0x868));
    float step=at<float>(move,0xa0);
    vec(out,0x990)=fill(step);
    vec(out,0x9a0)=fill(step>0.01f?step:0.01f);
    auto spline=tracker(n)?tracker(n)->sub_07c6560():nullptr;
    if(spline&&(kind==1||kind==2)){
        at<const Unk_CatmullRom*>(out,0x18)=spline;
        if(!(at<U8>(move,0x184)&1)&&!at<U8>(cfg,0))
            tracker(n)->sub_07c6630((U8*)out+0x940);
        at<float>(out,0xa10)=tracker(n)->sub_07c61c0();
        at<V>(out,0x9b0)=tracker(n)->GetCurrentPoint();
        vec(out,0x9c0)=horizontal(tracker(n)->GetCurrentTangent().m);
        auto next=step+at<float>(out,0xa10);
        at<float>(out,0xa14)=next;
        tracker(n)->sub_07c4da0(next);
        at<V>(out,0x9d0)=tracker(n)->GetCurrentPoint();
        vec(out,0x9e0)=horizontal(tracker(n)->GetCurrentTangent().m);
        float distance=length(xz(vec(out,0x9b0)-vec(out,0x940)));
        vec(out,0xa00)=fill(distance);
        float look=at<float>(cfg,0x2c);
        if(kind==1){
            float range=at<float>(cfg,0x30);
            float blend=clamp((distance-range)/-range,0,1);
            look=look*(1-blend)+blend*at<float>(cfg,0x28);
        }
        float goal=look+at<float>(out,0xa10);
        I32 hint=at<I32>(tracker(n),0x48);
        auto p=sub_0787200(spline,&hint,goal);
        at<V>(out,0x9f0)=sub_0786340(spline,p.m_segment,p.m_t);
        auto end=tracker(n)->sub_07c4e30();
        float excess=tracker(n)->sub_07c66e0(goal,false)-end;
        if(excess>0){
            p=sub_0787200(spline,nullptr,end);
            auto tangent=sub_0786720(spline,p.m_segment,p.m_t);
            vec(out,0x9f0)+=unit(tangent.m,_mm_setr_ps(1,0,0,0))*fill(excess);
        }
    }else at<void*>(out,0x18)=nullptr;
    bool probe=(kind>=2&&kind<=4)||(kind==5&&!(flags(n)&0x400))||(kind<=5&&(g_1575e50[9]&1));
    at<U8>(out,0xd40)=probe&&sub_00fc5b0((Process*)n,&at<Unk_SnpcProbeResult>(out,0xa30),
                                          g_1575e50[0x21]&&at<U8>(out,0xd41));
}


// @func 0x000f2fa0
void sub_00f2fa0(Character* n)
{
    auto& frame=at<BoundFrame>(n,0xd0);
    frame.GetParentSpace();
    auto old=at<Locator>(n,0x110);
    at<Locator>(n,0x720)=old;
    auto layer=sub_09fa100(sub_07dcc00((NdGameObject*)n),0x7339d08c);
    auto snap=sub_09fbd70(layer);
    U64 mask=snap?at<U64>((void*)snap,0x68):0;
    sub_00e7f00(moveOf(n),false);
    alignas(16) U8 input[0xd50];
    sub_00f5d10(n,input);
    auto next=sub_00f5a80(n,nullptr,input);
    auto pos=next.m_pos;
    auto adjusted=pos;
    bool useNav=(flags(n)&0x800)&&!(mask&0x400);
    auto& kind=at<U32>(n,0x6d0);
    bool shouldProbe=useNav||g_1575e50[9]||(kind>=2&&kind<=4)||((kind==1||kind==5)&&!(flags(n)&0x400));
    if(kind<=5&&shouldProbe)sub_00efd00(n,&adjusted,&old.m_pos,&pos,input,useNav);
    auto correction=adjusted.m-pos.m;
    if(g_1575e50[0x24]&&length(correction)>0.05f){
        char text[256];
        snprintf(text,sizeof(text),"navmesh adjust %5.3f",length(correction));
        frame.GetLocatorWs();
    }
    if(useNav)pos=adjusted;
    auto& offset=vec(n,0x790);
    if(mask&0x200)offset=zero();
    else{
        if(at<void*>(n,0x758))at<float>(n,0x748)=0;
        else at<float>(n,0x748)+=GetProcessDeltaTime()*10;
        V corrected;
        sub_00f5270(&corrected,n,&old.m_pos,&pos);
        offset=corrected.m-pos.m;
        if(flags(n)&0x40)setFlags(n,flags(n)&~0x40);
        else offset*=fill(1-sub_09df4d0(layer,0x200,2));
        pos.m+=offset;
    }
    auto& ground=at<V>(n,0x7a0);
    if(pos.m[1]-ground.m[1]<-500&&kind!=5&&!sub_00f1f00(n,1<<5)){
        next.m_pos=pos=ground;
        char text[256];
        snprintf(text,sizeof(text),"%s fell out of the world!",slot<const char*>(n,0x30));
        Unk_BoxedValue actor={at<U32>(n,0xa8),0,3},empty={};
        sub_0777390(&g_1642b90,0xcbb34cf6,&actor,&empty,&empty,&empty);
    }
    auto obj=(NdLocatableObject*)n;
    Locator loc=next;
    loc.m_pos=pos;
    obj->sub_07cddf0(loc);
    auto debug=[&](){
        auto proc=(Process*)n;
        if(g_1575574[6]&&sub_001b080(sub_0a73e90(),proc->m_pHandle,proc->field_8c))frame.GetLocatorWs();
    };
    debug();
    sub_00f5610(n,sub_07dcc00((NdGameObject*)n),!(mask&0x200));
    V rot=at<V>(n,0x120);
    obj->sub_07cdf00(rot);
    debug();
    auto invalid=[](Vec v){
        Vec inf=fill(__builtin_inff());
        return _mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(v,inf),inf));
    };
    RECON_ASSERT(!(invalid(vec(n,0x110))&7)&&!invalid(vec(n,0x120)),"IsFinite(GetLocatorPs())",file115,"UpdateRootLocator",0xf2f);
    auto spline=tracker(n)?tracker(n)->sub_07c6560():nullptr;
    if(spline&&at<void*>((void*)spline,0x10)&&(kind==1||kind==2)){
        if(kind==2){
            auto ws=frame.GetLocatorWs();
            tracker(n)->sub_07c6630(&ws.m_pos);
        }
        float arc=tracker(n)->sub_07c6370(true);
        float end=tracker(n)->sub_07c4e30();
        if(!(flags(n)&0x20000)&&!sub_0785810(spline)&&arc>=end-0.01f){
            setFlags(n,flags(n)|0x20000);
            auto info=at<void*>((void*)spline,0x10);
            Unk_BoxedValue actor={at<U32>(n,0xa8),0,3},id={at<U32>(info,0),0,3},empty={};
            sub_0777390(&g_1642b90,0x2a9f3c12,&actor,&id,&empty,&empty);
        }
    }
    auto shift=pos.m-next.m_pos.m;
    if(length(shift)<1000&&!g_1575574[7]){
        struct {Character* n; RigidBody* body; Vec shift;} ctx={n,obj->sub_07cdf20(),shift};
        auto current=sub_09fad80(sub_07dcc00((NdGameObject*)n));
        sub_09fe4c0(current,(Unk_AnimInstanceVisitor)sub_00fac90,&ctx);
    }
    if(auto data=at<void*>(n,0x260)){
        at<U32>(data,0x2c)=at<U32>(data,0x30)=0;
        sub_00ef760(n);
    }
}


// @func 0x000f6c20
void sub_00f6c20(Character* n,Unk_Event* event)
{
    auto& response=event->m_response;
    auto answer=[&](bool val){response={U64(val),0,1};};
    if(auto ctrl=at<void*>(n,0x410)){
        U64 result=slot<U64>(ctrl,0x20,event);
        if(result&255){
            if(result>>32)response={result>>32,0,3};
            else answer(result&0xff00);
            return;
        }
    }
    auto count=event->m_numParams;
    auto p=event->m_params;
    auto first=count>0?p:&g_17697c0;
    auto& target=at<Unk_SimpleTarget>(n,0x810);
    auto aux=at<void*>(n,0x6f8);
    struct {void** table;Character* actor;} controller={vt_1481038+2,n};
    auto ctrl=(Unk_SsAnimateController*)&controller;
    switch(event->m_message){
    case 0x7d6c9090:
        if(count>0)answer(true);
        break;
    case 0x1da9f3f4:answer(at<U32>(n,0x144)&0x8000000);break;
    case 0x9f893922:if(aux)sub_002d1d0(aux,event);break;
    case 0x13011b9c:if(aux)sub_002cf90(aux,event);break;
    case 0xf5dbfaa7:if(aux)slot<void>(aux,0xf8,false);break;
    case 0x32be7c35:if(aux)slot<void>(aux,0xf8,true);break;
    case 0x2fd9036a:if(aux)answer(slot<bool>(aux,0xd8));break;
    case 0x71580f30:if(aux)answer(slot<bool>(aux,0xe8));break;
    case 0x6f437411:if(aux)slot<void>(aux,0xc8);break;
    case 0x60683ccb:if(aux)slot<void>(aux,0xc0,at<float>(first,0));break;
    case 0x05516acb:sub_0761320(event,ctrl);break;
    case 0xaf4a581f:sub_0760cc0(event,ctrl);break;
    case 0x269cfceb:sub_07612c0(event,ctrl);break;
    case 0x09a3f435:HandleEventAnimate(event,ctrl);break;
    case 0x8c87ce3f:sub_0760e40(event,ctrl);break;
    case 0x48582245:sub_0761030(event,ctrl);break;
    case 0xf946d2c9:sub_07613d0(event,ctrl);break;
    case 0xd9cb0c6d:
        if(at<U32>(n,0x6d0)==5||sub_00f1f00(n,1<<5))sub_0760a30(event,ctrl);
        break;
    case 0x6d7dd92d:{
        auto frame=(BoundFrame*)Unk_AsBoxed(first)->GetPointer();
        auto layer=sub_09fa100(sub_07dcc00((NdGameObject*)n),0x7339d08c);
        UpdateCurrentApReference(layer,*frame);
        break;
    }
    case 0x0539335e:sub_00f7bf0(n,event);break;
    case 0x03fb7b87:
        answer(false);
        if(sub_00f1fb0(n,false,nullptr))answer(true);
        break;
    case 0x490dc812:
        if(count>0){
            if(tracker(n))tracker(n)->sub_07c4da0(at<float>(p,0));
            answer(true);
        }
        break;
    case 0x0d6704b5:
    case 0xda169d5e:
        if(tracker(n)){
            void* transfer=nullptr;
            bool pending=event->m_message==0x0d6704b5&&sub_00f1fb0(n,true,&transfer)!=tracker(n)->sub_07c6560();
            if(pending)RECON_ASSERT(transfer,"pRequest",file115,"EventHandler",0x1181);
            at<float>(&response,0)=pending?at<float>(transfer,0x24):tracker(n)->sub_07c6370(true);
            response.m_type=6;
        }
        break;
    case 0x0985239f:
        if(count>0){
            Request115 request;
            U32 id=p->m_value;
            if(id)sub_00f19e0(n,&request,1,id,0,0);
            else request.kind=0;
            sub_00ecd30(n,&request);
            answer(true);
        }
        break;
    case 0xf515bd98:{
        bool success=false;
        if(count>=2){
            U32 id=p->m_value;
            if(!id||sub_07824a0(&g_1643670,id,0)){
                Request115 request;
                if(id)sub_00f19e0(n,&request,1,id,p[1].m_value,0);
                else request.kind=0;
                sub_00ecd30(n,&request);
                success=true;
            }else sub_0bedd70("transfer-to-spline: Unable to find spline '%s' for object '%s' to transfer to.\n",
                               "",slot<const char*>(n,0x30));
        }
        answer(success);
        break;
    }
    case 0x58b2d6fd:
        if(count>=2){
            if(auto point=(V*)Unk_AsBoxed(p)->GetPointer()){
                auto loc=at<BoundFrame>(n,0xd0).GetParentSpace();
                V local(UnkQ_InvRotate(loc->m_rot.m,point->m-loc->m_pos.m));
                sub_00e4fb0(&target,&local);
            }
        }
        break;
    case 0xea4f3c96:
        if(count>=4){
            auto process=Unk_ProcessFromHandle((Unk_ProcessHandleRec*)p->m_value,p->m_extra);
            I32 joint=p[2].m_value;
            auto obj=sub_07dc010(process);
            if(joint>=0&&obj)sub_00e4f90(&target,(NdGameObject*)obj,joint);
        }
        break;
    case 0x583d42f2:sub_00e4fd0(&target);break;
    case 0x3c757360:
        if(auto props=at<void*>(n,0x718)){
            if(count>0){
                int index=propNamed115(props,p->m_value);
                if(index>=0){
                    if(auto prop=propAt115(props,index))response={at<U32>(prop,0xa8),0,3};
                }
            }
        }
        break;
    case 0xd54676e0:
        response.m_type=9;
        sub_0becb40((void**)&response.m_value,(U8*)n+0x8a0);
        break;
    case 0x2f25eda5:
        if(count>0&&U32(p->m_value)){
            Unk_ScriptPointer cfg={nullptr,-1,U32(p->m_value),nullptr};
            sub_002e8f0(&cfg);
            if(Unk_ScriptPointerGet(&cfg))at<Unk_ScriptPointer>(n,0x3e0)=cfg;
        }
        break;
    case 0xa3eb8144:{
        auto anim=sub_07dcc00((NdGameObject*)n);
        auto cache=anim?(Unk_AnimDataSub28*)sub_09f88d0(anim):nullptr;
        auto index=sub_07e00e0((Process*)n,0x12249e7c);
        auto& point=at<V>(n,0x850);
        if(cache&&index>=0)point=*sub_09f6a80((const Unk_AnimDataSub28*)cache,U32(index));
        else point.m=at<BoundFrame>(n,0xd0).GetLocatorWs().m_pos.m+_mm_setr_ps(0,1,0,0);
        response.m_type=10;
        sub_0becb40((void**)&response.m_value,&point);
        break;
    }
    case 0x26344b84:
        if(count>=2){
            at<float>(n,0x6d8)=sub_00e61e0(moveOf(n),at<float>(p,0));
            answer(true);
        }
        break;
    default:((NdGameObject*)n)->NdGameObject::vf_78(event);break;
    }
}


// @func 0x000f0a30
void sub_00f0a30(Character* n,void* info)
{
    auto proc=(Process*)n;
    RECON_ASSERT(sub_07e0050(proc),"GetDrawControl()",file115,"SetupAttachSystem",0x5bb);
    auto system=(Unk_AttachSystem*)sub_07e05f0(proc);
    auto cfg=at<void*>(n,0x710);
    U32 def=cfg?at<U32>(cfg,0x1c):0;
    U32 id=slot<U32>(info,0x20,0xf0c9171f,&def);
    auto custom=id?(const Unk_CustomAttachSpecArray*)LookupPointer(id):nullptr;
    U32 extra=custom?CountCustomAttachPoints(proc,custom):0;
    bool small=flags(n)&8,full=flags(n)&4;
    U32 count=extra+(small?5:full?31:6);
    sub_0a04e30(system,count);
    RECON_ASSERT(at<U32>(system,0)>=count,"pAttachSystem->GetAllocCount() >= baseCount",file115,"SetupAttachSystem",small?0x5cf:0x5df);
    auto add=[&](U32 key,U32 joint){
        Unk_AttachPointSpec point(key,joint?sub_07e00e0(proc,joint):0);
        sub_0a05200(system,&point);
    };
    auto offset=[&](U32 key,U32 joint,Vec pos,Vec rotation){
        Locator loc;
        loc.m_pos.m=pos;
        loc.m_rot.m=rotation;
        Unk_AttachPointSpec point(key,sub_07e00e0(proc,joint),loc);
        sub_0a05200(system,&point);
    };
    Vec identity=_mm_setr_ps(0,0,0,1);
    Vec raised=_mm_setr_ps(0,0,0.07f,0);
    auto tilt=[](float angle){
        Vec q=_mm_setr_ps(__builtin_sinf(angle),0,0,__builtin_cosf(angle));
        return UnkV_NormalizeOr(q,UnkV_Dot4(q,q),zero());
    };
    add(0x19d64d2a,0);
    if(small){
        offset(0x9c4fb3b0,0x85c9cae8,zero(),identity);
        offset(0xc41df4de,0x62aa0073,zero(),identity);
        add(0x4f62cd9d,0xd37f506c);
        add(0x1ec37151,0x5c11c590);
    }else{
        if(full){
            add(0x25e2f760,0x0d455a42);
            offset(0x9c4fb3b0,0x12249e7c,raised,identity);
            offset(0xc41df4de,0x1f67b8a5,raised,identity);
        }
        add(0x4f62cd9d,0xb5afab6e);
        if(full)add(0x5994133b,0xabe8fb6b);
        offset(0x8e1d5eef,0xaf29e6dc,zero(),tilt(0.91629786f));
        if(full){
            add(0x1ec37151,0x5c11c590);
            add(0x879756d8,0x756e4e81);
            add(0x3411880a,0x43cd3726);
            add(0xf23d57ff,0x56f87b24);
            add(0xc7ccd918,0x64819adf);
            add(0xf336091c,0x57f325c7);
            add(0xc6c787fb,0x658ac43c);
            add(0x7141cb0e,0x0d9c305d);
            add(0xc2c715dc,0x6051b77f);
            add(0xce0d66d3,0x9ac23022);
            add(0xbed82340,0xaf33bec5);
            add(0x56b68bd7,0xf273a70c);
            add(0x63470530,0xc00a46f7);
        }
        add(0x61a48e01,0x05fc3888);
        add(0xe446a2ce,0xa7479ec2);
        add(0xb1cfbb99,0x12249e7c);
        if(full){
            add(0x9d7786d1,0x12249e7c);
            add(0xcc286738,0x1f67b8a5);
            add(0xad047a,0xaf29e6dc);
            add(0x5bd59e0a,0xa26ac005);
            offset(0xf1a6ec92,0x12249e7c,raised,tilt(0.78539816f));
            float right=1.57079637f;
            offset(0x3423a12c,0x12249e7c,_mm_setr_ps(0,-0.1f,-0.01f,-0.1f),
                   sub_0c73ab0(V(_mm_setr_ps(right,0,0,0)),0).m);
            offset(0x7cfd1127,0x1f67b8a5,_mm_setr_ps(0.05f,0,0.03f,0),
                   sub_0c73ab0(V(_mm_setr_ps(right,0,right,0)),0).m);
            offset(0x0c2854b4,0x1f67b8a5,_mm_setr_ps(-0.05f,0,0.03f,0),
                   sub_0c73ab0(V(_mm_setr_ps(right,0,-right,0)),0).m);
        }
    }
    if(custom)AddCustomAttachPoints(proc,custom);
}

static U8* spawn115()
{
    Unk_AllocContext context={11};
    auto p=(U8*)sub_0c81190(0x9e0,&context);
    if(!p)return nullptr;
    sub_0bee270((ResolvedLook*)(p+0x98));
    at<U64>(p,0x770)=0;
    at<I32>(p,0x778)=-1;
    p[0x77c]=sub_0062b40();
    at<U32>(p,0x780)=0;
    vec(p,0x790)=zero();
    vec(p,0x7a0)=_mm_setr_ps(0,0,0,1);
    at<U64>(p,0x7b0)=0;
    zone115(p+0x7c0);
    memset(p+0x858,0,12);
    new(p+0x870) BoundFrame;
    memset(p+0x8d0,0,12);
    for(int i=0;i<4;i++)p[0x910+i*0x40]&=~1;
    memset(p,0,0x18);
    memset(p+0x1c,0,0x65);
    at<U16>(p,0x86)=0xffff;
    at<U64>(p,0x88)=0;
    at<I32>(p,0x90)=-1;
    return p;
}

static U32 variant115(U32 id)
{
    auto index=at<I32>(&g_156aad0,0x10);
    if(index>=0){
        const U32 groups[]={0xecf46f98,0x9e9df399,0x1ffd08d4};
        for(auto key:groups){
            auto record=(void*)LookupPointer(key);
            auto sources=at<void*>(record,0x18);
            for(I32 i=0;i<at<I32>(sources,0);i++){
                if(at<U32*>(sources,8)[i]==id)
                    return at<U32*>(at<void*>(record,0x28),8)[index];
            }
        }
    }
    return id;
}


// @func 0x000edaf0
I32 sub_00edaf0(Character* n,Unk_ProcessSpawnInfo* info)
{
    auto obj=(NdGameObject*)n;
    auto proc=(Process*)n;
    auto spawn=spawn115();
    at<void*>(n,0x3c0)=spawn;
    if(!spawn)return 0xcf10004;
    setupSpawn115(spawn,info);
    auto id=[&](U32 key,U32 fallback){return slot<U32>(info,0x20,key,&fallback);};
    auto option=[&](U32 key,bool fallback){return slot<bool>(info,8,key,&fallback);};
    auto number=[&](U32 key){I32 def=0;return slot<I32>(info,0x10,key,&def);};
    U32 config=id(0x70c67c33,0xa882dfa1);
    auto entity=at<void*>(info,0x58);
    if(entity&&at<U32>(entity,0x28)==0xfda70c3b)config=0xb99ba212;
    Unk_ScriptPointer script={nullptr,-1,config,nullptr};
    sub_002e8f0(&script);
    at<Unk_ScriptPointer>(n,0x3e0)=script;
    auto cfg=(U8*)settings(n);
    if(!cfg){
        sub_0776d40(&g_1642b90,"SimpleNpc '%s': cannot locate DC config '%s\n",slot<const char*>(n,0x30),"");
        return 0xcf10002;
    }
    auto flag=[&](U32 mask,bool on){setFlags(n,(flags(n)&~mask)|(on?mask:0));};
    flag(0x40000,option(0x658ec9e1,cfg[0xc8]));
    if(cfg[0xbe])at<U32>(n,0x13c)+=2;
    auto name=at<const char*>(cfg,0xd8);
    auto user=StringToStringId(name,true);
    flag(16,user!=0);
    at<U32>(n,0x9b8)=at<U32>(cfg,0x10c);
    if(!cfg[0xe7]){
        if(g_1575e50[5])return 0xcf10000;
        if(g_1575e50[6]&&entity&&!sub_0a73e90()->sub_0bead10(at<U32>(entity,0x28)))return 0xcf10000;
        auto& limit=at<I32>(g_1575e50,0);
        if(limit>=0&&sub_00fd1b0(g_1575e50)>=limit)return 0xcf10000;
    }
    at<U32>(n,0x3c8)=at<U32>(spawn,0xc);
    at<U32>(n,0x3cc)=at<U32>(spawn,0x5c);
    at<U32>(n,0x3d0)=variant115(at<U32>(spawn,0x60));
    at<U32>(n,0x3d4)=at<U32>(spawn,0x14);
    at<U32>(n,0x3d8)=at<U32>(spawn,0x1c);
    at<void*>(n,0x718)=nullptr;
    at<I32>(n,0x990)=-1;
    at<I32>(n,0x6dc)=0xc0000000;
    sub_00ff3d0((U8*)n+0x8c0);
    vec(n,0x890)=zero();
    at<I32>(n,0x9a0)=0;
    vec(n,0x7a0)=vec(n,0x770)=vec(n,0x7c0)=vec(n,0x110);
    vec(n,0x780)=vec(n,0x7b0)=_mm_setr_ps(0,1,0,0);
    vec(n,0x790)=vec(n,0x7d0)=zero();
    at<U64>(n,0x758)=1;
    flag(8,cfg[0xe6]);
    flag(0x800,cfg[0xf8]);
    flag(4,cfg[0xc2]||cfg[0xe7]);
    at<void*>(n,0x708)=nullptr;
    auto& archetype=at<void*>(n,0x710);
    archetype=archetype115(spawn);
    if(!archetype){
        sub_0776d40(&g_1642b90,"Simple Npc '%s': cannot locate AI archetype\n",slot<const char*>(n,0x30));
        return 0xcf10002;
    }
    flag(0x400,option(0xf9a936f4,cfg[0xbc]));
    flag(0x4000,option(0x5a35f930,cfg[0xc1]));
    at<void*>(n,0x410)=!number(0x0a351852)&&!g_1575e50[12]&&!cfg[0xbd]?sub_02794f0(n):nullptr;
    auto caster=::operator new(0x18);
    ray115(caster);
    at<void*>(n,0x860)=caster;
    at<U32>(n,0x6d4)=id(0x6405a12b,0);
    at<U32>(n,0x424)=id(0x2ae7a28b,0);
    at<I32>(n,0x6d0)=-1;
    at<I32>(n,0x6e0)=at<I32>(n,0x6e4)=0xc0000000;
    at<I32>(n,0x438)=at<I32>(n,0x434)=at<I32>(n,0x430)=0;
    const char* def="no-change";
    at<U32>(n,0x418)=sub_0108c90("simple-npc","locomotion",slot<const char*>(info,0x28,0xf789dc43,&def));
    at<U32>(n,0x41c)=sub_0108c90("simple-npc","misc",slot<const char*>(info,0x28,0xc3e6487d,&def));
    auto status=obj->NdGameObject::vf_60(info);
    if(status>0)return status;
    at<U8>(n,0x43)|=2;
    at<U32>(n,0x144)=(at<U32>(n,0x144)&~0x1000000)|(U32(option(0x72156d9e,at<U8>(settings(n),0x108)))<<24);
    at<I32>(n,0x9a4)=frame(n);
    at<I32>(n,0x9a8)=at<I32>(n,0x9ac)=0xc0000000;
    at<float>(n,0x9b0)=0;
    if(flags(n)&16){
        sub_0a6ef30(proc,name);
        sub_0a802f0(proc,user);
    }
    if(flags(n)&8){
        auto ground=CreateHugGroundController(obj,0xb8e0dbd5);
        at<void*>(n,0x708)=ground;
        if(ground)at<U8>(ground,0x75d)=0;
        else sub_0776d40(&g_1642b90,"SimpleNpc %s has invalid hug ground info -- it won't hug ground\n",
                         slot<const char*>(info,0,"unknown"));
    }
    slot<void>(n,0xc8,at<void*>(&g_1769bb0,cfg[0xe7]?0xe0:0xc8));
    if(cfg[0xc7]&&!sub_07e29c0(obj)){
        auto control=(Unk_07fde00*)::operator new(0x40);
        sub_07fde00(control,slot<U32>(n,0x460),true);
        sub_07dea80(obj,control);
    }
    sub_07e0830(obj,3);
    auto& faction=at<U8>(n,0x178);
    auto assign=[&](U32 group){
        auto i=g_1645f10.sub_07ce710(group);
        if(i!=255)slot<void>(n,0x3b8,i);
    };
    if(archetype&&faction==sub_0062a30()&&at<U32>(archetype,16))assign(at<U32>(archetype,16));
    assign(id(0x38b89420,0));
    RECON_ASSERT(sub_0062bb0(faction),"ValidateFactionId(GetFactionId())",file115,"Init",0x304);
    at<U32>(n,0x420)=sub_00fbb50(faction);
    if(cfg[0xe5])at<U8>(n,0x146)&=~1;
    else if(cfg[0xe4]||g_1645f10.sub_07ce520(faction,sub_0062a50()))at<U8>(n,0x146)|=1;
    if(at<float>(n,0x74c)==0)at<float>(n,0x74c)=0.5f;
    if((flags(n)&4)||cfg[0xc4]){
        auto target=new Unk_Targetable(proc);
        sub_07e27a0(obj,target);
        status=sub_00eeba0(n,target);
        if(status>0)return status;
        at<U8>(target,0x318)=(at<U8>(target,0x318)&~2)|(option(0x38ea08a8,false)<<1);
    }
    status=sub_00ef080(n,info);
    if(status>0)return status;
    auto state=::operator new(0x170);
    initAnimate115(state,proc,0x7339d08c);
    at<void**>(state,0)=vt_1480fa0+2;
    at<void*>(n,0x6e8)=state;
    sub_0bee180((Unk_NdGameObject*)n);
    auto anim=sub_07dcc00(obj);
    if(!anim)return 0xcf10000;
    sub_09f9640(anim);
    anim=sub_07dcc00(obj);
    status=sub_09f9160(anim,slot<U32>(n,0x658));
    if(status>0)return status;
    auto moveId=id(0x7c853fad,at<U32>(cfg,0xe0));
    auto move=::operator new(0x190);
    sub_00e5410(move,moveId);
    at<void*>(n,0x6f0)=move;
    slot<void>(move,0x10,n);
    if(auto aux=at<void*>(n,0x410)){
        slot<void>(aux,0);
        sub_00ecc70(n);
    }
    if(anim){
        auto params=sub_09f9630(anim);
        sub_0104b10();
        for(int i=0;i<6;i++)at<float>(params,0x98+4*i)=1;
    }
    if(auto draw=sub_07e0050(proc)){
        auto update=option(0xe3a0913f,false)?sub_0ad09c0:sub_0ad0930;
        update(draw,0x200);
        update(draw,0x48000);
        if(g_1645f10.sub_07ce550(faction,g_1645f10.sub_07ce710(0xcde4b742)))sub_0ad0930(draw,0x4000);
    }
    at<void*>(n,0x6f8)=nullptr;
    if(!option(0xe3c647a4,false)){
        auto voice=new Unk_SimpleVox;
        at<void*>(n,0x6f8)=voice;
        voice->bind(proc,id(0x2be2f3bd,0));
        voice->call<void>(0x70,number(0xc21c5b90)!=0);
    }
    if(auto ray=at<void*>(n,0x860))slot<void>(ray,0);
    if(tracker(n))tracker(n)->sub_07c61d0(6);
    if(option(0xa281ed2f,cfg[0xc0])&&!g_15761d0[0xf2]){
        if(auto blocker=blocker115(&g_167b450,proc,1,nullptr)){
            at<U32>(blocker,0x18)=proc->field_8c;
            SetNavBlocker(obj,blocker);
        }
    }
    sub_00ef760(n);
    if(auto props=at<void*>(n,0x718)){
        setupProps115(props,proc,info,1);
        syncProps115(props);
    }else if(!cfg[0xe7])sub_07e0830(obj,2);
    sub_00ef970(n);
    sub_00efa30(n);
    at<SsAnimate*>(n,0x6e8)->sub_075dd30(number(0x78812e7e)==0);
    sub_0bee180((Unk_NdGameObject*)n);
    at<I32>(n,0x9b4)=1;
    return 0;
}
