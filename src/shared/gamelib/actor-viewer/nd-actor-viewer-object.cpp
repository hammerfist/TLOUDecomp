// TU 716. NdActorViewerObject and parent from type record at 0x6f5760. Private layout inferred. Owner lead.
#include "unk/game-object.h"
#include "unk/corelib-memory.h"
#include "unk/ndlib-util.h"
#include "unk/anim-layer.h"
inline void* operator new(size_t,void* p) noexcept {return p;}
Unk_TypeRecord g_16205c0;
Unk_StateRecord g_1620688;
#include "unk/actor-viewer.h"
#include "unk/level.h"
#include "unk/dmenu.h"
#include "unk/state-script.h"
#include "unk/cutscene.h"
#include <stdio.h>
#include <string.h>

#define AVO_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/actor-viewer/nd-actor-viewer-object.cpp"
using Actor716=NdActorViewerObject;
using Item716=Unk_DMenuItem;
template<class T>static T& field716(const void* p,U32 off){return *(T*)((U8*)p+off);}
Unk_ActorViewerSettings g_1620584;
U32 g_1620598;
struct Blend716 {U32 count;float values[4];bool flags[2];};
Blend716 g_16205a8;
Process* sub_0a7a300(Unk_ProcessMgr*,U32);
Item716* sub_0a2de60(Unk_DMenu*,const char*,int);
void sub_0a2dd70(Unk_DMenu*,Item716*);
const char* sub_0a28cd0(const Item716*);
void sub_06eef60(Actor716*,U32);
void sub_06f1cc0(Actor716*);
void sub_06f4d20(Actor716*);

// @func 0x006ed570
void sub_06ed570(Unk_ActorViewerSettings* settings)
{
    field716<U32>(settings,0)=1;
    field716<U32>(settings,4)=1;
    field716<float>(settings,8)=1;
    // INFERRED: byte flags at +0xc..+0x13 (the original's two dword stores are merged byte stores).
    field716<U8>(settings,12)=1;
    field716<U8>(settings,13)=1;
    field716<U8>(settings,14)=1;
    field716<U8>(settings,15)=1;
    field716<U8>(settings,16)=0;
    field716<U8>(settings,17)=0;
    field716<U8>(settings,18)=0;
    field716<U8>(settings,19)=1;
}
// Registration names NdSimpleObject. Constructor and destructor actually
// chain to NdDrawableObject (0x7a7210 and 0x7a75b0).

class NdActorViewerObject : public NdDrawableObject {
public:
    ~NdActorViewerObject() override;
    class Active : public NdDrawableObject::Active {
    public:
        ~Active() override;
        static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord*,void*);
        void OnEvent(Unk_Event*) override;
        void Enter() override;
        void Update() override;
    };
    void vf_58() override;
    void vf_10(I64,uintptr_t,uintptr_t) override;
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    void vf_340() override;
    void vf_348() override;
    void vf_350() override;
    void vf_378(U64) override;
    U32 vf_5c8(U64) override;
    U32 vf_5d8(U64) override;
    bool vf_620() override;
    void* vf_650(U64,U64) override;
    virtual Item716* vf_658();
    U8 beforeParams[0x410-sizeof(NdDrawableObject)];
    Unk_SsAnimateParams params;
    U32 index=0;
    U8 pad504[0xac];
    Unk_AnimStateUpdateArg arg;
    U8 pad5c0[0x30];
    Unk_ProcessHandle props[8];
    U8 tail[16];
};
static_assert(sizeof(NdActorViewerObject)==0x680,"factory allocation");

// @func 0x006ed5a0
void* sub_06ed5a0(void*,void* mem)
{
    if (!mem) mem=operator new(0x680);
    auto* obj=new(mem) NdActorViewerObject;
    for (auto& handle:obj->props) {
        handle.m_pRec=nullptr;
        handle.m_id=0;  // +0x0c padding in each handle is untouched.
    }
    return obj;
}

// @func 0x006eedc0 sym=_ZN19NdActorViewerObjectD2Ev


// @func 0x006eef20 sym=_ZN19NdActorViewerObjectD0Ev
NdActorViewerObject::~NdActorViewerObject()
{
    for(auto& h:props)if(auto* p=Unk_ProcessFromHandle(h))sub_0a7f5b0(p);
    auto* menu=(Unk_DMenu*)sub_0a28da0(g_172e1a0,"Actor Viewer");
    if(vf_260()&&menu){
        char text[128];
        __builtin_snprintf(text,sizeof text,"%d: %s...",field716<I32>(this,0x3e8)+1,"");
        sub_0a2dd70(menu,sub_0a2de60(menu,text,0));
    }
}


// @func 0x006f4ea0
Unk_ProcessStateObj* NdActorViewerObject::Active::StateFactory(const Unk_StateRecord* record,void*)
{
    auto s=new Active;
    s->m_pRecord=record;
    return s;
}

// @func 0x006f4f30 sym=_ZN19NdActorViewerObject6ActiveD2Ev


// @func 0x006f4f40 sym=_ZN19NdActorViewerObject6ActiveD0Ev
NdActorViewerObject::Active::~Active() {}


// @func 0x006f4ed0
void NdActorViewerObject::vf_58() { sub_0a802a0(this,&g_1620688); }


// @func 0x006f5760
void sub_06f5760()
{
    sub_06ed570(&g_1620584);
    g_16205a8={20,{.5f,1,10,1},{false,false}};
    const char* name="NdActorViewerObject";
    auto id=StringToStringId(name,true);
    auto parent=StringToStringId("NdSimpleObject",true);
    sub_0beb8e0(&g_16205c0,(void*)name,id,sub_06ed5a0,0x80000,parent);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_16205c0,g_1520448);
    sub_001b9a0(&g_1620688,name,"Active",NdActorViewerObject::Active::StateFactory,StringToStringId("Active",true),6);
}


// @func 0x006ede00
void NdActorViewerObject::vf_10(I64 delta,uintptr_t low,uintptr_t high)
{
    sub_0a0cc40((Unk_Tu1126Array*)&arg,delta,low,high);
    NdDrawableObject::vf_10(delta,low,high);
    for(U32 i=0x580;i<=0x5a0;i+=8){
        auto& ptr=field716<uintptr_t>(this,i);
        if(!ptr)continue;
        using Relocate=void(*)(uintptr_t,I64,uintptr_t,uintptr_t);
        (**(Relocate**)ptr)(ptr,delta,low,high);
        if(ptr&&low<=ptr&&ptr<high)ptr+=delta;
    }
}

// @func 0x006edf60
void* NdActorViewerObject::vf_650(U64 a,U64 b)
{
    if(g_1620584.field_12)return 0;
    field716<U32>(this,0x3d4)=4;
    return NdDrawableObject::vf_650(a,b);
}

// @func 0x006f4e50
void NdActorViewerObject::Active::Enter(){sub_07e9990();}

// @func 0x006f4e60
void NdActorViewerObject::Active::Update()
{
    if(Unk_AvObjFields(m_pOwner)->m_selected)sub_06f1cc0((Actor716*)m_pOwner);
    NdDrawableObject::Active::Update();
}

// @func 0x006f4e90
void NdActorViewerObject::Active::OnEvent(Unk_Event* event){m_pOwner->vf_78(event);}

// @func 0x006f4ee0
bool NdActorViewerObject::vf_620(){return 1;}

// @func 0x006f4d00
void NdActorViewerObject::vf_350(){NdGameObject::vf_350();sub_06f4d20(this);}

// @func 0x006eff80
Item716* NdActorViewerObject::vf_658()
{
    auto* menu=new Unk_DMenu;
    sub_0a2d900(menu,"Select Voice Character",0,0);
    auto* item=new Item716;
    sub_0a2cdc0(item,"Select Voice Character...",menu,nullptr,0);
    return item;
}


// @func 0x006ee780
void sub_06ee780(Actor716* p)
{
    p->index=0;
    field716<U32>(p,0x504)=0;
    field716<U8>(p,0x50e)=0;
    field716<U8>(p,0x510)=0;
    field716<U8>(p,0x511)=0;
    field716<U8>(p,0x512)=0;
    field716<U32>(p,0x5ac)=0;
}

// @func 0x006ee7c0
void sub_06ee7c0(U32 id,void*,void* entry)
{
    if(field716<U32>(entry,12)==id){
        auto* state=field716<U32*>(entry,0);
        if(*state==1)*state=0;
    }
}

// @func 0x006eef40
void sub_06eef40(Actor716* p,bool selected){Unk_AvObjFields(p)->m_selected=selected;}

// @func 0x006eef50
bool sub_06eef50(Actor716* p){return Unk_AvObjFields(p)->m_selected;}

// @func 0x006ef390
void sub_06ef390(Actor716* p,U32 id)
{
    field716<U32>(p,0x514)=id;
    sub_06eef40(p,true);
    sub_06eef60(p,id);
}

// @func 0x006ef3b0
void sub_06ef3b0(Actor716* p){field716<U32>(p,0x514)=0;}

// @func 0x006ef3c0
void sub_06ef3c0(Actor716* p)
{
    sub_06eef40(p,true);
    sub_06eef60(p,field716<U32>(p,0x51c));
    field716<U32>(p,0x524)=2;
}

// @func 0x006ef3f0
void sub_06ef3f0(Actor716* p)
{
    field716<U32>(p,0x51c)=0;
    field716<U32>(p,0x518)=0;
    g_1620598=0;
    field716<U32>(p,0x524)=0;
}

// @func 0x006ef420
void sub_06ef420(Actor716* p)
{
    U32 a=field716<U32>(p,0x518),b=field716<U32>(p,0x51c);
    auto& phase=field716<U32>(p,0x524);
    if(!a||!b)return;
    if(phase==1){sub_06eef60(p,b);phase=2;}
    else if(phase==2){sub_06eef60(p,a);phase=1;}
}

// @func 0x006ef480
void sub_06ef480(Actor716* p)
{
    sub_06eef40(p,true);
    sub_06eef60(p,field716<U32>(p,0x528));
}

// @func 0x006ef4a0
void sub_06ef4a0(Actor716* p)
{
    field716<U32>(p,0x528)=0;
    g_16205a8.flags[1]=false;
}
static Actor716* actor716(const Item716* item)
{
    return (Actor716*)sub_0a7a300(&g_1769bb0,U32(item->m_data));
}
static bool toggle716(Item716* item,I32 msg,U32 off,bool restart)
{
    auto* p=actor716(item);
    if(!p)return false;
    auto& flag=field716<bool>(p,off);
    if(msg==4){
        flag=!flag;
        if(off==0x509)p->sub_07cdd90(field716<Locator>(p,0x3f0));
        if(restart)sub_06eef60(p,0);
    }
    return flag;
}

// @func 0x006efaa0
bool sub_06efaa0(Item716* item,I32 msg){return toggle716(item,msg,0x50d,false);}

// @func 0x006efae0
bool sub_06efae0(Item716* item,I32 msg){return toggle716(item,msg,0x508,true);}

// @func 0x006efb30
bool sub_06efb30(Item716* item,I32 msg){return toggle716(item,msg,0x50a,true);}

// @func 0x006efb80
bool sub_06efb80(Item716* item,I32 msg){return toggle716(item,msg,0x511,true);}

// @func 0x006efbd0
bool sub_06efbd0(Item716* item,I32 msg){return toggle716(item,msg,0x50b,false);}

// @func 0x006efc10
bool sub_06efc10(Item716* item,I32 msg){return toggle716(item,msg,0x50c,false);}

// @func 0x006efca0
bool sub_06efca0(Item716* item,I32 msg){return toggle716(item,msg,0x509,true);}

// @func 0x006efc50
float sub_06efc50(Item716* item,I32 msg,float value)
{
    auto* p=actor716(item);
    if(!p)return 0;
    auto& current=field716<float>(p,0x3ec);
    if(msg==4)current=value;
    return current;
}

// @func 0x006f1100
bool sub_06f1100(Item716*,I32){return 0;}

// @func 0x006f4ef0
void* sub_06f4ef0(void* p){return (U8*)p+0x98;}

// @func 0x006f4f00
const void* sub_06f4f00(const void* p){return (const U8*)p+0x98;}
// Four one-byte ret bodies.

// @func 0x006f4f10
void sub_06f4f10(){}

// @func 0x006f4f20
void sub_06f4f20(){}

// @func 0x006f4f60
void sub_06f4f60(){}

// @func 0x006f4f70
void sub_06f4f70(){}

static void draw716(Item716* item,void* context,U32 x,U32 y,U32 style,U32 offset)
{
    auto* p=actor716(item);
    if(!p)return;
    U32 id=StringToStringId(field716<const char*>(item,0x28),true);
    // Q14: the flags and the coordinates are computed before the colour is picked [V 0x6f4ff6-0x6f5021].
    const U32 selected=style!=0;
    const bool current=field716<U32>(p,offset)==id;
    const float left=x+12,top=y;
    const U32& color=current?field716<U32>(item,0x5c):field716<U32>(item,0x58);
    sub_0a287b0(context,color,selected,sub_0a28cd0(item),left,top);
}

// @func 0x006f4f80
void sub_06f4f80(Item716* item){sub_0a28c60(item);}

// @func 0x006f4f90
void sub_06f4f90(Item716* item){sub_0a28c60(item);operator delete(item);}

// @func 0x006f4fb0
void sub_06f4fb0(Item716* item,void* ctx,U32 x,U32 y,U32,U32 style)
{
    draw716(item,ctx,x,y,style,0x410);
}

// @func 0x006f5080
void sub_06f5080(Item716* item){sub_0a28c60(item);}

// @func 0x006f5090
void sub_06f5090(Item716* item){sub_0a28c60(item);operator delete(item);}

// @func 0x006f50b0
void sub_06f50b0(Item716* item,void* ctx,U32 x,U32 y,U32,U32 style)
{
    draw716(item,ctx,x,y,style,0x518);
}

// @func 0x006f5180
void sub_06f5180(Item716* item){sub_0a28c60(item);}

// @func 0x006f5190
void sub_06f5190(Item716* item){sub_0a28c60(item);operator delete(item);}

// @func 0x006f51b0
void sub_06f51b0(Item716* item,void* ctx,U32 x,U32 y,U32,U32 style)
{
    draw716(item,ctx,x,y,style,0x51c);
}

// @func 0x006f5280
void sub_06f5280(Item716* item){sub_0a28c60(item);}

// @func 0x006f5290
void sub_06f5290(Item716* item){sub_0a28c60(item);operator delete(item);}

// @func 0x006f52b0
void sub_06f52b0(Item716* item,void* ctx,U32 x,U32 y,U32,U32 style)
{
    draw716(item,ctx,x,y,style,0x528);
}

U32 sub_0be8750(U32,I32,bool);
Locator sub_0795d20(const EntitySpawner*);
struct Unk_SpawnerRef;
EntitySpawner* sub_07a6ad0(Unk_SpawnerRef*);
void sub_09f7190(void*,U32,float);
void* sub_0a0ccd0(void*,U32);

// @func 0x006eef60
void sub_06eef60(Actor716* p,U32 id)
{
    auto& anim=field716<U32>(p,0x410);
    if(id)anim=id;
    else if(!anim)return;
    Unk_AnimSimplePlayParams play;
    play.m_17=field716<bool>(p,0x50a);
    play.m_14=field716<bool>(p,0x511);
    if(field716<bool>(p,0x508)){
        auto* spawn=sub_07a6ad0((Unk_SpawnerRef*)((U8*)Unk_GetLevelMgr()+0xd0));
        auto loc=spawn?sub_0795d20(spawn):field716<Locator>(p,0x3f0);
        if(field716<bool>(p,0x508)){
            play.m_apRef=BoundFrame(loc,Unk_Binding());
            play.m_18=1;
        }
    }
    if(!sub_07dcc00(p))return;
    char name[32];
    auto& current=field716<I32>(&g_1620584,0);
    auto& highest=field716<I32>(&g_1620584,4);
    sprintf(name,"layer%u",U32(current));
    auto* layer=sub_09f9d20(sub_07dcc00(p),StringToStringId(name,true));
    if(!layer)return;
    sub_09e1050(layer,anim,&play);
    auto* data=sub_09d8120(field716<const Unk_AnimTable*>(layer,16),anim);
    field716<U32>(layer,0x24)=data&&(field716<U8>(data,0x24)&2)?2:1;
    sub_09f5120((AnimLayer*)layer, 1, 0, 1);
    if(current>highest)highest=current;
}
// The item's name is read before the actor lookup in every caller.
static const char* name716(Item716* item){return field716<const char*>(item,0x28);}
static U32 menuId716(const char* name){return StringToStringId(name,true);}

// @func 0x006f0420
static bool sub_06f0420(Item716* item,I32 msg)
{
    if(msg==4){
        const char* name=name716(item);
        if(auto* p=actor716(item)){
            sub_06ef3f0(p);
            sub_06ef3b0(p);
            sub_06eef40(p,true);
            sub_06eef60(p,menuId716(name));
        }
    }
    return false;
}

// @func 0x006f11b0
bool sub_06f11b0(Item716* item,I32 msg)
{
    if(msg!=4)return false;
    const char* name=name716(item);
    if(auto* p=actor716(item)){
        sub_06ef3f0(p);
        sub_06ef4a0(p);
        sub_06ef390(p,menuId716(name));
    }
    return true;
}
static bool slot716(Item716* item,I32 msg,U32 offset)
{
    if(msg!=4)return false;
    const char* name=name716(item);
    auto* p=actor716(item);
    if(!p)return false;
    sub_06ef3b0(p);
    sub_06ef4a0(p);
    field716<U32>(p,offset)=menuId716(name);
    if(offset!=0x520&&field716<U32>(p,0x518)&&field716<U32>(p,0x51c))sub_06ef3c0(p);
    return true;
}

// @func 0x006f13f0
bool sub_06f13f0(Item716* item,I32 msg){return slot716(item,msg,0x518);}

// @func 0x006f1490
bool sub_06f1490(Item716* item,I32 msg){return slot716(item,msg,0x51c);}

// @func 0x006f18b0
bool sub_06f18b0(Item716* item,I32 msg){return slot716(item,msg,0x520);}

// @func 0x006f1820
bool sub_06f1820(Item716* item,I32 msg)
{
    if(msg!=4)return false;
    auto* p=actor716(item);
    if(!p)return false;
    sub_06ef420(p);
    return true;
}

// @func 0x006f1ba0
bool sub_06f1ba0(Item716* item,I32 msg)
{
    if(msg!=4)return false;
    const char* name=name716(item);
    auto* p=actor716(item);
    if(!p)return false;
    sub_06ef3b0(p);
    sub_06ef3f0(p);
    field716<U32>(p,0x528)=menuId716(name);
    sub_06ef480(p);
    return true;
}
static U32 layerId716(){return sub_0be8750(0xc362e71e,field716<I32>(&g_1620584,0),true);}

// @func 0x006f1c30
bool sub_06f1c30(Actor716* p,Locator* out)
{
    auto id=layerId716();
    auto* layer=sub_09f9d20(sub_07dcc00(p),id);
    if(!layer)return false;
    auto* inst=sub_09b5ef0(layer);
    if(!inst)return false;
    *out=const_cast<BoundFrame&>(sub_09d07a0(inst)).GetLocatorWs();
    return true;
}

// @func 0x006f38a0
void sub_06f38a0(Actor716* p)
{
    for(auto& h:p->props){
        sub_0a7f5c0(h.m_pRec,h.m_id);
        h.m_pRec=nullptr;
        h.m_id=0;
    }
}
void sub_06f4320(Actor716*);

// @func 0x006f4280
void NdActorViewerObject::vf_348()
{
    NdGameObject::vf_348();
    if(field716<bool>(this,0x50b)){
        auto* cache=(U8*)field716<void*>(sub_07dcc00(this),0x18)+0x28;
        sub_09f7190(cache,0,1.f);   // an empty function [V 0x9f7190]
    }
    U32 n=field716<U32>(this,0x5bc);
    for(U32 i=0;i<n;i++){
        auto item=sub_0a0ccd0(&arg,i);
        if(item&&field716<void*>(item,8))vf_2f8((U64)item);
    }
    sub_06f4320(this);
}

// @func 0x006f4d20
void sub_06f4d20(Actor716* p)
{
    auto slots=(void**)((U8*)p+0x580);
    for(int i=0;i<5;i++)if(!slots[i])return;
    if(!field716<U32>(p,0x528)||!g_16205a8.flags[1])return;
    sub_09f88d0(sub_07dcc00(p));
    auto control=sub_07dcc00(p);
    auto id=layerId716();
    if(!control)return;
    auto layer=sub_09f9d20(control,id);
    if(!layer||!field716<U32>(layer,0x84)||!sub_09b5ef0(layer))return;
    using Update=void(*)(void*);
    auto update=[](void* slot){field716<Update>(field716<void*>(slot,0),16)(slot);};
    if(g_16205a8.flags[0])update(slots[4]);
    else for(int i=0;i<4;i++)update(slots[i]);
}

#include "unk/msg.h"

// @func 0x006eea40
U32 NdActorViewerObject::vf_5c8(U64 arg)
{
    I32 result=NdGameObject::vf_5c8(arg);
    if(result>0)return result;
    if(g_1620584.field_10){
        auto* data=(Unk_AnimData*)arg;
        data->SetStateA(0,1);data->SetStateA(1,0);
        data->SetStateB(0,4);data->SetStateB(1,0);
    }
    return 0;
}
static U32 layerName716(U32 i)
{
    char name[16];
    sprintf(name,"layer%u",i);
    return StringToStringId(name,true);
}
// Where the original formats the name before fetching the anim control (the hash comes after it).
struct LayerText716 { char name[16]; explicit LayerText716(U32 i) { sprintf(name,"layer%u",i); } };

// @func 0x006eeab0
void sub_06eeab0(Actor716* p)
{
    for(I32 i=1;i<=3;i++){
        LayerText716 text(i);
        auto* layer=(AnimLayer*)sub_09f9d20(sub_07dcc00(p),StringToStringId(text.name,true));
        if(field716<I32>(&g_1620584,4)<i)sub_09f5120(layer, 0, 0, 1);
        else if(field716<I32>(&g_1620584,0)==i)sub_09f5120(layer, field716<float>(&g_1620584,8), 0, 1);
    }
}

// @func 0x006eec20
U32 NdActorViewerObject::vf_5d8(U64 arg)
{
    auto* control=(void*)arg;
    for(int i=0;i<3;i++)sub_09f8ad0(control,2);
    for(int i=1;i<=3;i++)sub_09f9460(control,layerName716(i),1,i);
    auto* layer=sub_09f9d20(control,0xe2ddd867);
    Unk_AnimSimplePlayParams play;
    sub_09e1050(layer,0x41c84248,&play);
    sub_09f5120((AnimLayer*)layer, 1, 0, 1);
    sub_06eeab0(this);
    field716<U32>(field716<void*>(control,24),8)=0;
    return 0;
}

// @func 0x006ef1b0
bool sub_06ef1b0(Actor716* p,Locator* loc)
{
    *loc=Locator(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1));
    if(field716<bool>(p,0x508)){
        auto* spawner=sub_07a6ad0((Unk_SpawnerRef*)((U8*)Unk_GetLevelMgr()+0xd0));
        if(spawner) *loc=sub_0795d20(spawner);
        else *loc=field716<Locator>(p,0x3f0);
    }
    return field716<bool>(p,0x508);
}
static U32 skeleton716(void* control)
{
    return field716<U32>(field716<void*>(field716<void*>(control,24),24),0x50);
}

// @func 0x006ef250
const char* sub_06ef250(Actor716* p,const char* name,I32 direction)
{
    auto* control=sub_07dcc00(p);
    if(!g_1724d00)return nullptr;
    U32 skel=skeleton716(control);
    const char* closest=nullptr;
    int sign=direction<0?-1:1;
    for(U32 i=0;i<g_1724d00;i++){
        auto& table=g_1721d00[i];
        if(table.m_skelId!=skel)continue;
        auto& group=*table.m_pGroup;
        for(I32 j=0;j<group.m_numEntries;j++){
            auto& e=group.m_pEntries[j];
            if(!U32(e.m_00))continue;
            auto* entry=*e.m_ppItem;
            if(!entry||field716<U32>(entry,0x40)!=skel)continue;
            auto candidate=field716<const char*>(entry,0);
            if(strcmp(candidate,name)*sign<=0)continue;
            if(!closest||(!(field716<U8>(entry,0x24)&16)&&strcmp(candidate,closest)*sign<0))
                closest=candidate;
        }
    }
    return closest;
}
void sub_0a10830(Unk_JacobianIk*,Unk_JointChainBase*,void*,U32,int,const void*);
bool limitsInit716(void*,Process*,U32) __asm__("_ZN15Unk_JointLimits4InitEP7Processj");
struct Unk_IkSolveResult {U32 stopped,steps;float error;};
Unk_IkSolveResult sub_0a0e740(void*,void*);
I32 sub_07e00e0(Process*,U32);

// End joint record handed to 0xa10830; +8..+0xf and the tail are left unwritten [V 0x6ed716-0x6ed72b].
struct JointGoal716 {
    U32 joint,count;
    Locator goal;       // 0x10
    U8 enabled;         // 0x30
    explicit JointGoal716(U32 j):joint(j),count(1),goal(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1)),enabled(1) {}
};
static_assert(offsetof(JointGoal716,goal)==0x10 && offsetof(JointGoal716,enabled)==0x30,"joint goal record");

// @func 0x006ed6b0
void sub_06ed6b0(void* obj,Process* owner,U32 limits,U32 first,U32 end)
{
    auto* chain=(Unk_JointChain*)((U8*)obj+0x98);
    chain->Unk_JointChain::Init(owner,first,end);
    sub_0a169a0(chain,limits);
    JointGoal716 record(end);
    sub_0a10830((Unk_JacobianIk*)((U8*)obj+64),chain,(void*)1,first,1,&record);
    limitsInit716((U8*)obj+8,owner,limits);
    field716<U32>(obj,0xd8)=first;
    field716<U32>(obj,0xdc)=end;
}
static void relocate716(void* p,I64 delta,uintptr_t low,uintptr_t high)
{
    using Move=void(*)(void*,I64,uintptr_t,uintptr_t);
    for(int i=0;i<2;i++){
        void* part=(U8*)p+(i?0x40:0x98);
        field716<Move>(field716<void*>(part,0),i?0:24)(part,delta,low,high);
    }
    sub_0a12350((U8*)p+8,delta,low,high);
}

// @func 0x006ed770
void sub_06ed770(void* p,I64 d,uintptr_t l,uintptr_t h){relocate716(p,d,l,h);}

// @func 0x006edba0
void sub_06edba0(void* p,I64 d,uintptr_t l,uintptr_t h){relocate716(p,d,l,h);}

// @func 0x006edc00
void sub_06edc00(void* obj,const void* args)
{
    ScopedTempAllocator temp("",0,"");
    using Get=Unk_JointChain*(*)(void*);
    auto* chain=field716<Get>(field716<void*>(obj,0),8)(obj);
    sub_0a17d80(chain);
    sub_0a16ed0(chain,false);
    Unk_JacobianIkRequest req;
    req.sub_0a0e260();
    req.m_00=(U64)chain;
    req.m_08=(U64)obj+64;
    req.m_10=(U64)obj+8;
    req.m_424[0]=.001f;
    req.m_424[3]=field716<float>(args,12);
    req.m_434=false;req.m_435=true;
    req.m_438=sub_0a170e0(chain);
    req.m_420=field716<U32>(args,0);
    req.m_424[2]=field716<float>(args,4);
    // The original has no bound here: more than 16 goals write past m_goals [V 0x6edcea].
    auto count=field716<U32>(args,16);
    for(U32 i=0;i<count;i++){
        const auto& from=field716<const Unk_JacobianIkGoal*>(args,24)[i];
        auto& to=req.m_goals[i];
        to.m_type=from.m_type;
        to.m_10=from.m_10;
        to.m_20=from.m_20;
        field716<U64>(&to,0x30)=field716<U64>(&from,0x30);   // m_30 and m_34; +0x38 is not copied
    }
    sub_0a0e740(&req,nullptr);
    sub_0a182a0(chain,true,field716<float>(args,8));
}

// @func 0x006edd30
void sub_06edd30(void* obj)
{
    ScopedTempAllocator temp("",0,"");
    auto* chain=(Unk_JointChain*)((U8*)obj+0x98);
    sub_0a17d80(chain);
    sub_0a1a000(chain);
    using Finalize=void(*)(Unk_JointChain*);
    field716<Finalize>(field716<void*>(chain,0),40)(chain);
}

// @func 0x006edd90
void sub_06edd90(void* obj,Process* p,Unk_AnimDataSub28* cache)
{
    auto* chain=(Unk_JointChain*)((U8*)obj+0x98);
    for(U32 i=1;i<(U32)field716<I16>(obj,0xb2);i++)
        sub_09f6a80(cache,sub_07e00e0(p,sub_0a16e20(chain,i)));
}

using Menu716=Unk_DMenu;
using Callback716=Unk_DMenuCallback;
Item716* sub_06effe0(const char*,U32,void*,Callback716,U64);
void sub_06f0a80(Callback716,Unk_RetargetEntry*,Menu716*,Callback716,U64);
static Menu716* menu716(const char* label)
{
    auto* menu=new Menu716;
    sub_0a2d900(menu,label,0,0);
    return menu;
}
static Item716* entry716(const char* label,Menu716* menu)
{
    auto* item=new Item716;
    sub_0a2cdc0(item,label,menu,nullptr,0);
    return item;
}
static void add716(Menu716* menu,Item716* item){if(item)sub_0a2dcc0(menu,item);}
static void button716(Menu716* menu,const char* label,Callback716 cb,U64 id,U64 data=0)
{
    auto* item=new Item716;
    sub_0a29930(item,label,cb,id,data);
    add716(menu,item);
}
static Item716* number716(){return (Item716*)operator new(0xc8);}
static void int716(Menu716* menu,const char* label,I32* value,I32 max)
{
    auto* it=number716();
    Unk_DMenuIntPair range={0,max},steps={1,10};
    sub_0a2aed0(it,label,value,&range,&steps);
    add716(menu,it);
}
static void flag716(Menu716* menu,const char* label,bool* value)
{
    auto* item=new Item716;
    sub_0a29830(item,label,value);
    add716(menu,item);
}
struct Retarget716 {Menu716* menu;Callback716 cb;U64 id;};

// @func 0x006f0a60
void sub_06f0a60(U32 skel,U32 arg,Unk_RetargetEntry* entry,void* context)
{
    if(field716<U32>(entry,12)!=skel)return;
    auto& c=*(Retarget716*)context;
    sub_06f0a80(c.cb,entry,c.menu,c.cb,c.id);   // the first argument is not read by the callee [V 0x6f0a68, 0x6f0a80]
}

// @func 0x006f0f20
Item716* sub_06f0f20(const char* label,void* control,Callback716 cb,U64 id)
{
    auto* anim=field716<void*>(control,24);
    RECON_ASSERT(field716<void*>(anim,24),"animData.m_pCurSkel",AVO_FILE,"CreateRetargetedAnimationMenu",1191);
    auto* skel=field716<void*>(anim,24);   // read again after the assert [V 0x6f0f83]
    U32 key=field716<U32>(skel,0x50),arg=field716<U32>(field716<void*>(skel,40),4);
    auto* menu=menu716("Select Retargeted Animation");
    auto* item=entry716(label,menu);
    Retarget716 ctx={menu,cb,id};
    sub_09d4340(key,arg,sub_06f0a60,&ctx);
    return item;
}

// @func 0x006ef920
Item716* sub_06ef920(Actor716* p)
{
    const U32 id=p->field_8c;   // read before the sub_07dcc00 call [V 0x6ef926]
    return sub_06effe0("Select Animation...",1,sub_07dcc00(p),sub_06f0420,id);
}

// @func 0x006ef960
Item716* sub_06ef960(Actor716* p)
{
    U32 id=p->field_8c;   // read before the sub_07dcc00 call [V 0x6ef966]
    return sub_06f0f20("Select Retargeted Animation...",sub_07dcc00(p),sub_06f0420,id);
}

// @func 0x006ef9a0
Item716* sub_06ef9a0(Actor716* p)
{
    auto* menu=menu716("Select Collision");
    if(auto* res=sub_09cb4d0(p->vf_260())){
        char text[256];
        const U32 id=p->field_8c;   // read before the text is built [V 0x6ef9f6]
        __builtin_strcpy(text,field716<const char*>(res,0));
        sprintf(text+__builtin_strlen(text),"(jointed %u)",field716<U32>(res,0x24));
        button716(menu,text,sub_06f1100,id,U32(uintptr_t(res)));
    }
    return entry716("Select Collision...",menu);
}
extern const char* g_1519620[0x49];
void sub_0becb40(void**,void*);

// @func 0x006efdc0
bool sub_06efdc0(Item716* it,I32 msg)
{
    auto* p=actor716(it);
    auto& flag=field716<bool>(it,0x98);
    U32 terrain=field716<U32>(it,0x48);
    if(msg==3||msg==4){
        Unk_BoxedValue result,args[4]={};
        if(msg==4){
            args[0].m_type=9;
            sub_0becb40((void**)&args[0],&terrain);
        }
        sub_0a71ca0(&result,nullptr,0,msg==3?0xcf882b69:0xa2b128a4,
            p?p->m_pHandle:nullptr,p?p->field_8c:0,args,args+1,args+2,args+3);
        if(msg==3)flag=U32(result.m_value)==terrain;
    }
    return flag;
}

// @func 0x006efd00
Item716* sub_06efd00(Actor716* p)
{
    const U32 id=p->field_8c;   // read once, first [V 0x6efd0e]
    auto* menu=menu716("Select Terrain");
    auto* item=entry716("Select Terrain...",menu);
    for(U32 i=0;i<73;i++)button716(menu,g_1519620[i],sub_06efdc0,id,i);
    return item;
}

// @func 0x006f1110
Item716* sub_06f1110(Actor716* p)
{
    auto* menu=menu716("Analyze Foot Contact");
    const U32 id=p->field_8c;   // read before the sub_07dcc00 call [V 0x6f113d]
    add716(menu,sub_06effe0("Select Anim...",1,sub_07dcc00(p),sub_06f11b0,id));
    return entry716("Analyze Foot Contact...",menu);
}
const void* sub_0bc4d50(U32,U32,const void*);
extern Unk_SsManager g_1642b90;

// @func 0x006f1530
Item716* sub_06f1530(Actor716* p)
{
    auto* menu=menu716("Select Weight");
    auto* data=sub_0bc4d50(0xb17af722,0x3be1d0f0,nullptr);
    bool first=true;
    if(data)for(U32 i=0;i<field716<U32>(data,0);i++){
        auto id=field716<U32*>(data,8)[i];
        RECON_ASSERT(id,"weightTypeId != INVALID_STRING_ID",AVO_FILE,"CreatePoseMatchWeightMenu",1370);
        if(sub_0bc4d50(id,0x3be1d0f0,nullptr)){
            button716(menu,"",sub_06f18b0,p->field_8c);
            if(first){field716<U32>(p,0x520)=id;first=false;}
        }else sub_0776d40(&g_1642b90,"Pose Match Weight [%s] not found\n","");
    }
    return entry716("Select Pose Match Weight...",menu);
}
I32 g_162059c,g_16205a0;
bool g_16205a4;

// @func 0x006f16b0
Item716* sub_06f16b0(Actor716* p)
{
    auto* menu=menu716("Compare 2 Dst Frames (Need SRC & DST Anim Selected)");
    int716(menu,"Select Frame 1",&g_162059c,1000);
    int716(menu,"Select Frame 2",&g_16205a0,1000);
    button716(menu,"Switch Play Src/Dst Anim",sub_06f1820,p->field_8c);
    flag716(menu,"Toggle Compare!",&g_16205a4);
    return entry716("Compare 2 Frames...",menu);
}

// @func 0x006f1260
Item716* sub_06f1260(Actor716* p)
{
    auto* menu=menu716("Pose Matching");
    auto src=sub_06effe0("Select Src Anim...",2,sub_07dcc00(p),sub_06f13f0,p->field_8c);
    auto dst=sub_06effe0("Select Dst Anim...",3,sub_07dcc00(p),sub_06f1490,p->field_8c);
    add716(menu,src);add716(menu,dst);
    int716(menu,"Select Src Anim Frame",(I32*)&g_1620598,1000);
    add716(menu,sub_06f1530(p));
    add716(menu,sub_06f16b0(p));
    button716(menu,"Switch Play Src/Dst Anim",sub_06f1820,p->field_8c);
    return entry716("Pose Matching...",menu);
}

// @func 0x006f1920
Item716* sub_06f1920(Actor716* p)
{
    auto* menu=menu716("Prototype Ik");
    add716(menu,sub_06effe0("Select Ik Anim...",4,sub_07dcc00(p),sub_06f1ba0,p->field_8c));
    int716(menu,"Jacobian Max Iterations",(I32*)&g_16205a8.count,100);
    const char* labels[]={"Jacobian Restore Factor","Jacobian Blend Factor",
        "Jacobian Max Delta Angle Degrees Per Solve","Ball Target Strength"};
    for(int i=0;i<4;i++){
        auto* item=number716();
        Unk_DMenuFloatPair range={0,i==2?180.f:1.f},steps={i==2?.1f:.01f,i==2?1.f:.1f};
        sub_0a2ba30(item,labels[i],g_16205a8.values+i,&range,&steps);
        add716(menu,item);
    }
    flag716(menu,"Full Body Ik",g_16205a8.flags);
    flag716(menu,"Toggle Ik!",g_16205a8.flags+1);
    return entry716("Prototype Ik...",menu);
}
void sub_0a2b040(Item716*,I32,I32);

// @func 0x006ef4c0
void sub_06ef4c0(Actor716* p)
{
    Unk_AllocContext alloc={10};
    PushAllocator(&alloc,"",0,"");
    auto* root=(Menu716*)sub_0a28da0(g_172e1a0,"Actor Viewer");
    if(p->vf_260()&&root){
        char text[128];
        I32 number=field716<I32>(p,0x3e8)+1;
        __builtin_snprintf(text,sizeof text,"%d: %s (%s)",number,"",Unk_AvObjFields(p)->m_name);
        auto* menu=menu716(text);
        __builtin_snprintf(text,sizeof text,"%d: %s...",number,"");
        auto* item=entry716(text,menu);
        add716(root,item);
        U32 id=p->field_8c;
        item->m_data=id;
        add716(menu,sub_06ef920(p));
        add716(menu,sub_06ef960(p));
        add716(menu,sub_06ef9a0(p));
        for(int i=0;i<2;i++){
            auto* it=number716();
            sub_0a2ae00(it,i?"Selected Layer":"Active Layers",sub_0a29e90,1,"%d",&field716<I32>(&g_1620584,i?0:4),0);
            sub_0a2b040(it,1,3);
            add716(menu,it);
        }
        auto* separator=(Item716*)operator new(0x90);
        sub_0a29510(separator);add716(menu,separator);
        button716(menu,"Focus on this Actor",sub_06efaa0,id);
        button716(menu,"Play Relative to ApRef",sub_06efae0,id);
        button716(menu,"Mirror",sub_06efb30,id);
        button716(menu,"Force Looping",sub_06efb80,id);
        button716(menu,"Display Joints",sub_06efbd0,id);
        button716(menu,"Display All AP References",sub_06efc10,id);
        auto* rotate=number716();
        sub_0a2b960(rotate,"Rotate",(Callback716)sub_06efc50,0,"%3.2f",(float*)(uintptr_t)id);
        add716(menu,rotate);
        button716(menu,"No Align Movement",sub_06efca0,id);
        add716(menu,sub_06efd00(p));
        add716(menu,p->vf_658());
    }
    PopAllocator();
}

#include <strings.h>
#include <math.h>
using Clip716=Unk_9f99e0_Entry;
static const char* clipName716(const Clip716* clip){return field716<const char*>(clip,0);}

// @func 0x006f04b0
I32 sub_06f04b0(const Clip716* a,const Clip716* b)
{
    RECON_ASSERT(a&&b,"a && b",AVO_FILE,"CompareArtItemAnims",838);
    auto* nameA=clipName716(a);
    auto* nameB=clipName716(b);
    RECON_ASSERT(nameA&&nameB,"nameA && nameB",AVO_FILE,"CompareArtItemAnims",841);
    return strcmp(nameA,nameB);
}

// @func 0x006f1010
char* sub_06f1010(char* out,U32 width,const Clip716* clip,bool pad)
{
    RECON_ASSERT(clip,"pAnim",AVO_FILE,"FormatAnimNameForMenuItem",1209);
    auto* animName=clipName716(clip);
    RECON_ASSERT(animName,"animName",AVO_FILE,"FormatAnimNameForMenuItem",1211);
    strncpy(out,animName,width);
    out[width]=0;
    if(pad){
        for(U32 i=strlen(out);i<width;i++)out[i]=' ';
    }
    return out;
}
static void swap716(Clip716*& a,Clip716*& b){auto* t=a;a=b;b=t;}

// @func 0x006f5380
// QuickSort from the inlined '.\\corelib/util/bigsort.h' template (same algorithm as the copy in msg-mem):
// median of three, insertion sort below 7 elements, explicit stack of index pairs. The insertion sort
// scans down to index 0, not to l, as in the original.
void sub_06f5380(Clip716** arr,I32 n,I32(*cmp)(const Clip716*,const Clip716*),I32* istack,U32 bufferSize)
{
    I32 ir=n-1,jstack=0,l=0; // Q14: jstack before l, matching the zeroing order
    for(;;){
        if(ir-l<7){
            for(I32 j=l+1;j<=ir;++j){
                auto* a=arr[j];
                I32 i;
                for(i=j-1;i>=0;--i){
                    if(cmp(arr[i],a)<=0)break;
                    arr[i+1]=arr[i];
                }
                arr[i+1]=a;
            }
            if(jstack==0)break;
            ir=istack[jstack];
            l=istack[jstack-1];
            jstack-=2;
        }else{
            const I32 k=(l+ir)>>1;
            swap716(arr[k],arr[l+1]);
            if(cmp(arr[l],arr[ir])>0)swap716(arr[l],arr[ir]);
            if(cmp(arr[l+1],arr[ir])>0)swap716(arr[l+1],arr[ir]);
            if(cmp(arr[l],arr[l+1])>0)swap716(arr[l],arr[l+1]);
            I32 i=l+1,j=ir;
            auto* a=arr[l+1];
            for(;;){
                do ++i; while(i<=j&&cmp(arr[i],a)<0);
                do --j; while(j>=i&&cmp(arr[j],a)>0);
                if(j<i)break;
                swap716(arr[i],arr[j]);
            }
            arr[l+1]=arr[j];
            arr[j]=a;
            jstack+=2;
            // The bound is compared against the buffer size in bytes, not in entries, as in the original.
            RECON_ASSERT(jstack<=(I32)bufferSize,"jstack <= (I32)bufferSize",".\\corelib/util/bigsort.h","QuickSort",79);
            if(ir-i+1>=j-l){
                istack[jstack]=ir;
                istack[jstack-1]=i;
                ir=j-1;
            }else{
                istack[jstack]=j-1;
                istack[jstack-1]=l;
                l=i;
            }
        }
    }
}
extern void* g_14d7c08[],*g_14d7ca8[],*g_14d7d48[],*g_14d7de8[];

// @func 0x006f0550
Item716* sub_06f0550(Clip716** clips,U32 kind,U32 start,U32 end,U32 width,bool pad,Callback716 cb,U64 id)
{
    RECON_ASSERT(end>start,"iEnd > iStart",AVO_FILE,"CreateAnimationSubmenu",1236);
    if(width>30)width=30;
    char* a=(char*)__builtin_alloca(width+1);
    sub_06f1010(a,width,clips[start],pad);
    char* b=(char*)__builtin_alloca(width+1);
    sub_06f1010(b,width,clips[end-1],false);
    U32 size=2*width+10;
    char* label=(char*)__builtin_alloca(size);
    __builtin_snprintf(label,size,"%s <TO> %s...",a,b);
    label[size-1]=0;
    char* title=(char*)__builtin_alloca(size);
    __builtin_snprintf(title,size,"%s <TO> %s",clipName716(clips[start]),clipName716(clips[end-1]));
    title[size-1]=0;
    auto* menu=menu716(title);
    auto* parent=entry716(label,menu);
    for(U32 i=start;i<end;i++){
        auto* pAnim=clips[i];
        RECON_ASSERT(pAnim,"pAnim",AVO_FILE,"CreateAnimationSubmenu",1265);
        auto* animName=clipName716(pAnim);
        RECON_ASSERT(animName,"animName",AVO_FILE,"CreateAnimationSubmenu",1268);
        // INFERRED: the four item classes differ only in their vtable.
        Item716* pItemBool=nullptr;
        void** table=nullptr;
        switch(kind){
        case 1:table=g_14d7c08;break;
        case 2:table=g_14d7ca8;break;
        case 3:table=g_14d7d48;break;
        case 4:table=g_14d7de8;break;
        }
        if(table){
            pItemBool=new Item716;
            sub_0a29930(pItemBool,animName,cb,id,U32(uintptr_t(animName)));
            field716<void**>(pItemBool,0)=table+2;
        }
        RECON_ASSERT(pItemBool,"pItemBool",AVO_FILE,"CreateAnimationSubmenu",1287);
        sub_0a2dcc0(menu,pItemBool);   // added even when null, as in the original
    }
    return parent;
}
// INFERRED: one helper for the menu builder that CreateAnimationMenu and CreateRetargetAnimationMenuForSkel
// each contain; their asserts carry the enclosing function's name and lines, passed in here.
// UNRESOLVED: the two original copies are not identical. CreateAnimationMenu reads the clip's type before
// it tests the clip for null and reads the skeleton id only once the table count is non-zero (this helper
// reads it up front, which faults differently on a bad skeleton); CreateRetargetAnimationMenuForSkel does not
// test the clip at all. This helper follows neither copy exactly.
// Both callers carry their own copy of the body (their assert lines differ) [V 0x6effe0, 0x6f0a80].
template <U32 allocLine,U32 countLine>
static Item716* clips716(const char* label,U32 kind,U32 skel,Callback716 cb,U64 id,Menu716* parent,
                         const char* func)
{
    U32 count=0,width=0;
    Clip716** clips=nullptr;
    for(int pass=0;pass<2;pass++){
        U32 n=0;
        for(U32 i=0;i<g_1724d00;i++){
            if(g_1721d00[i].m_skelId!=skel)continue;
            auto* group=g_1721d00[i].m_pGroup;
            for(int j=0;j<group->m_numEntries;j++){
                auto& e=group->m_pEntries[j];
                if(!U32(e.m_00))continue;
                auto* clip=*e.m_ppItem;
                if(!clip||field716<U32>(clip,0x1c)!=0x6d1fbc6e||field716<U32>(clip,0x40)!=skel)continue;
                if(!parent&&(field716<U8>(clip,0x24)&16))continue;
                if(pass){
                    clips[n]=clip;
                    auto len=strlen(clipName716(clip));
                    if(width<len)width=len;
                }
                n++;
            }
        }
        if(!pass){
            if(!n)return nullptr;
            count=n;
            Unk_AllocContext alloc={11};
            clips=(Clip716**)sub_0c812c0(count*sizeof(Clip716*),&alloc,4);
            RECON_ASSERT(clips,"apArtItemAnim",AVO_FILE,func,allocLine);
        }else RECON_ASSERT(n==count,"iAnim == animCount",AVO_FILE,func,countLine);
    }
    {
        ScopedTempAllocator temp("",0,"");
        auto* stack=new I32[2*count];
        sub_06f5380(clips,count,sub_06f04b0,stack,count*8);
    }
    float target=sqrtf(2.f*count);
    U32 pages=__builtin_ceilf(count/target),step=U32(target);
    if(pages<3){pages=1;step=count;}
    if(pages>25){step=__builtin_ceilf(float(count)/(parent?pages:25));pages=25;}
    auto* menu=menu716(label);
    char text[512];
    if(parent)sprintf(text,"%s...",label);
    auto* entry=entry716(parent?text:label,menu);
    if(parent)add716(parent,entry);
    for(U32 i=0;pages>0;i+=step,pages--){
        U32 end=pages==1||i+step>count?count:i+step;
        if(i<end)add716(menu,sub_06f0550(clips,kind,i,end,width,pages>1,cb,id));
    }
    return entry;
}

// @func 0x006effe0
Item716* sub_06effe0(const char* label,U32 kind,void* control,Callback716 cb,U64 id)
{
    RECON_ASSERT(field716<void*>(field716<void*>(control,24),24),"animData.m_pCurSkel",AVO_FILE,"CreateAnimationMenu",854);
    return clips716<904,955>(label,kind,skeleton716(control),cb,id,nullptr,"CreateAnimationMenu");
}

// @func 0x006f0a80
void sub_06f0a80(Callback716,Unk_RetargetEntry* entry,Menu716* menu,Callback716 cb,U64 id)
{
    U32 skel=field716<U32>(entry,8);
    const char* name=sub_09d1400(skel);
    if(!field716<U16>(entry,0x22))clips716<1077,1124>(name,1,skel,cb,id,menu,"CreateRetargetAnimationMenuForSkel");
}


// @func 0x006ed7d0
void sub_06ed7d0(void* obj,Process* owner,U32 limits,U32 root,I32 count,const U32* ends)
{
    auto* chain=(Unk_JointChain_14eb760*)((U8*)obj+0x98);
    chain->Unk_JointChain_14eb760::vf_70(owner,root,count,ends);
    sub_0a169a0(chain,limits);
    RECON_ASSERT(count<=16,"numEndJoints <= sc_maxEndEffs",AVO_FILE,"Init",164);
    alignas(16) U8 records[16][64]={};
    for(int i=0;i<16;i++){
        field716<float>(records[i],44)=1;
        if(i<count){
            field716<U32>(records[i],0)=ends[i];
            field716<U32>(records[i],4)=1;
            records[i][48]=1;
        }
    }
    sub_0a10830((Unk_JacobianIk*)((U8*)obj+64),chain,(void*)1,root,count,records);
    limitsInit716((U8*)obj+8,owner,limits);
}
void* sub_07e05f0(Process*);
Unk_Vec4 sub_0c73ab0(const Unk_Vec4&,U32);

// @func 0x006ee7e0
void NdActorViewerObject::vf_378(U64)
{
    auto* sys=(Unk_AttachSystem*)sub_07e05f0(this);
    bool extra=sub_07e00e0(this,0x1f67b8a5)>=0&&sub_07e00e0(this,0x12249e7c)>=0;
    sub_0a04e30(sys,extra?6:3);
    Unk_AttachPointSpec a(0x19d64d2a,0);
    sub_0a05200(sys,&a);
    Unk_AttachPointSpec b(0x61a48e01,sub_07e00e0(this,0x5fc3888));
    sub_0a05200(sys,&b);
    Unk_AttachPointSpec c(0xe446a2ce,sub_07e00e0(this,0xa7479ec2));
    sub_0a05200(sys,&c);
    if(!extra)return;
    const float h=1.57079637f;
    const U32 ids[]={0x3423a12c,0x7cfd1127,0xc2854b4};
    const __m128 offsets[]={_mm_setr_ps(0,-.1f,-.01f,-.1f),_mm_setr_ps(.05f,0,.03f,0),_mm_setr_ps(-.05f,0,.03f,0)};
    for(int i=0;i<3;i++){
        I32 joint=sub_07e00e0(this,i?0x1f67b8a5:0x12249e7c);
        auto rotation=sub_0c73ab0(_mm_setr_ps(h,0,i==0?0:i==1?h:-h,0),0);
        Unk_AttachPointSpec spec(ids[i],joint,Locator(offsets[i],rotation.m));
        sub_0a05200(sys,&spec);
    }
}
struct Unk_NdGameObject;
struct Unk_DcMap;
void sub_0bee180(Unk_NdGameObject*);
void* sub_07dea90(Process*);
void sub_07de110(Process*,Unk_ProcessSpawnInfo*);
void sub_07e0830(NdGameObject*,U32);
void* LookupPointerOrDefault(U32,void*);
U64 sub_0bc4820(const Unk_DcMap*,U32);
void constructLimits716(void*) __asm__("_ZN15Unk_JointLimitsC2Ev");
extern void* g_14d7b30[],*g_14d7b60[],*g_14d7bd8[];
static void* newChain716(bool full)
{
    auto* obj=new U8[0xe0]();
    field716<void**>(obj,0)=g_14d7bd8+2;
    constructLimits716(obj+8);
    new(obj+64) Unk_JacobianIk;
    field716<void**>(obj,0)=(full?g_14d7b60:g_14d7b30)+2;
    if(full)new(obj+0x98) Unk_JointChain_14eb760;
    else new(obj+0x98) Unk_JointChain;
    return obj;
}

// @func 0x006edf80
I32 NdActorViewerObject::vf_60(Unk_ProcessSpawnInfo* info)
{
    I32 result=NdDrawableObject::vf_60(info);
    if(result>0)return result;
    Unk_AvObjFields(this)->m_name[0]=0;
    field716<U32>(&g_1620584,0)=field716<U32>(&g_1620584,4)=1;
    sub_0a0cbf0((Unk_Tu1126Array*)&arg,30);
    auto loc=field716<Locator*>(info,32);
    field716<Locator>(this,0x3f0)=loc?*loc:field716<BoundFrame>(this,0xd0).GetLocatorWs();
    vf_3b8(0);
    field716<float>(this,0x3ec)=0;
    field716<U32>(this,0x508)=0;
    field716<bool>(this,0x50c)=false;
    field716<U32>(this,0x3e8)=field716<U32>(info,40);
    memset((U8*)this+0x514,0,32);
    g_1620598=0;g_162059c=0;g_16205a0&=~255;
    memset((U8*)this+0x540,0,64);
    g_16205a8={20,{.5f,1,10,1},{false,false}};
    field716<U32>(this,0x410)=0;
    index=field716<U32>(this,0x504)=field716<U32>(this,0x5a8)=0;
    memset((U8*)this+0x50d,0,6);
    auto mesh=vf_260();
    auto map=(Unk_DcMap*)LookupPointerOrDefault(0x1b405df2,nullptr);
    if(map)if(auto data=sub_0bc4820(map,mesh)){
        auto* target=field716<void*>(this,0x160);
        using Set=void(*)(void*,U64);
        field716<Set>(field716<void*>(target,0),24)(target,data);
    }
    Unk_AvObjFields(this)->m_nameId=0;
    vf_288();
    sub_07de110(this,info);
    sub_0bee180((Unk_NdGameObject*)this);
    auto* data=sub_07dea90(this);
    sub_09d4340(field716<U32>(field716<void*>(data,24),0x50),field716<U32>(field716<void*>(data,32),4),
        (Unk_SkelRetargetFn)sub_06ee7c0,nullptr);
    auto slots=(void**)((U8*)this+0x580);
    memset(slots,0,40);
    U32 joints[]={0x16192022,0x57f325c7,0x20ba5985,0x658ac43c,0x6051b77f,0xce1363b3,0xd9c305d,0xfbe2ed54};
    for(auto joint:joints)if(sub_07e00e0(this,joint)<0)return 0;
    sub_07e0830(this,3);
    for(int i=0;i<4;i++)slots[i]=newChain716(false);
    for(int i=0;i<4;i++)sub_06ed6b0(slots[i],this,0x8a1a529a,joints[2*i],joints[2*i+1]);
    slots[4]=newChain716(true);
    U32 ends[]={joints[1],joints[3],joints[5],joints[7]};
    sub_06ed7d0(slots[4],this,0x8a1a529a,0x19d64d2a,4,ends);
    return 0;
}

using Inst716=Unk_AnimSimpleInstance;
void sub_09e0260(Inst716*,float,bool);
void sub_0a0cac0(void*,bool,bool,bool,bool,void*,float,float,float);

// @func 0x006f34e0
void sub_06f34e0(Actor716* p,U32 layerId)
{
    float dt=field716<bool>(p,0x50e)?0:field716<float>(field716<void*>(&g_1524a70,24),0xa8);
    auto ctrl=sub_07dcc00(p);
    if(!ctrl)return;
    auto* layer=sub_09f9d20(ctrl,layerId);
    if(!layer||!field716<U32>(layer,0x84))return;
    auto* inst=sub_09e1350(layer,0);
    if(!inst)return;
    bool manual=g_1524d10[0x108],seek=manual&&g_1524d10[0x109];
    auto* clip=field716<Clip716*>(inst,0x60);
    auto* data=clip?field716<void*>(clip,0x28):nullptr;
    if(data&&(!seek||g_1524d10[0x10b])){
        float rate=(manual?field716<float>(g_1524d10,0x104):1)*field716<float>(inst,0x88);
        float last=float(sub_09e01d0(inst))-1;
        float scale=field716<float>(data,0x2c)*30;
        float previous=sub_09e0140(inst);
        field716<float>(inst,0x80)=previous;
        if(seek)sub_09e0260(inst,field716<float>(g_1524d10,0x100)/scale,true);
        else if(!(field716<U8>(inst,0x98)&4)){
            auto& phase=field716<float>(inst,0x7c);
            phase+=rate*dt*field716<float>(data,0x24)*field716<float>(data,0x1c);
            field716<float>(inst,0x78)=phase*last;
        }
        float overshoot=sub_09e0140(inst)-1;
        if(overshoot>0)sub_09e01f0(inst,sub_09e03a0(inst)?overshoot-__builtin_floorf(overshoot):1,false);
        float phase=sub_09e0140(inst);
        if(phase<0)sub_09e01f0(inst,sub_09e03a0(inst)?phase+1:0,false);
        phase=sub_09e0140(inst);
        auto* track=field716<void*>(field716<Clip716*>(inst,0x60),0x48);
        if(track&&!(manual&&g_1524d10[0x10e])){
            float span=scale*last,start=previous*span,end=phase*span;
            bool forward=seek?bool(g_1524d10[0x10c]):rate>=0;
            bool wrapped=forward?start>end:end>start;
            if(!seek||g_1524d10[0x10d]==wrapped)
                sub_0a0cac0(track,forward,sub_09e03a0(inst),false,true,&p->arg,start,end,span);
        }
    }
    auto& timer=field716<float>(inst,0x8c);
    auto& weight=field716<float>(inst,0x94);
    if(timer>0){
        timer-=dt;
        float duration=field716<float>(inst,0x90);
        float t=(duration-timer)/duration;
        weight=sub_09dbeb0(field716<U8>(inst,0x9a),t<0?0:t>1?1:t);
    }else weight=1;
}
static float length716(__m128 v){auto q=v*v;return __builtin_sqrtf(q[0]+q[1]+q[2]);}

// @func 0x006f4060
float sub_06f4060(Actor716*,Inst716* inst)
{
    if(!inst)return 0;
    auto* clip=field716<Clip716*>(inst,0x60);
    if(!clip||!field716<void*>(clip,0x28))return 0;
    auto* data=field716<void*>(clip,0x28);
    float t=sub_09e0140(inst),step=field716<float>(data,0x24);
    float other=t+(step<t?-step:step);
    Locator pts[2];
    bool bound=sub_09d0780(inst);
    for(int i=0;i<2;i++){
        U32 skel=field716<U32>(clip,0x40);
        float phase=i?other:t;
        if(bound){
            auto frame=const_cast<BoundFrame&>(sub_09d07a0(inst)).GetLocatorWs();
            sub_09dc800(skel,clip,&frame,0xeb87513f,pts+i,false,phase);
        }else if(!sub_09dc5f0(skel,clip,0x76655cc5,pts+i,false,false,0,phase))return 0;
    }
    float dt=__builtin_fabsf(other-t)*field716<float>(data,0x2c)*field716<float>(data,0x28);
    return dt>0?length716(pts[1].m_pos.m-pts[0].m_pos.m)/dt:0;
}

#include "unk/text.h"
struct Unk_PosRot;
void sub_0c6f650(Unk_PosRot*,const Unk_Mat44&);
const U8* sub_0a74fc0();
void sub_07e83e0();
void sub_09faf50(void*,const Locator*,void*,U32);
static void align716(Actor716* p,Inst716* inst)
{
    sub_09d0760(inst,field716<bool>(p,0x508));
    auto& spawn=field716<Locator>(p,0x3f0);
    if(field716<bool>(p,0x509)){p->sub_07cdd90(spawn);return;}
    Locator result;
    if(sub_09d0780(inst)){
        Locator identity(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1));
        if(sub_09e6a60(inst,&identity,&result)){p->sub_07cdd90(result);return;}
    }
    sub_09d0790(inst,field716<BoundFrame>(p,0xd0));
    auto base=spawn;
    if(sub_09e6a60(inst,&spawn,&result))base=result;
    float angle=field716<I32>(sub_0a74fc0(),16)/300.f*field716<float>(p,0x3ec)+field716<float>(p,0x5ac);
    float c=cosf(angle),s=sinf(angle);
    Unk_Mat44 matrix;
    field716<Unk_Vec4>(&matrix,0)=UnkQ_Rotate(base.m_rot.m,_mm_setr_ps(c,0,-s,0));
    field716<Unk_Vec4>(&matrix,16)=UnkQ_Rotate(base.m_rot.m,_mm_setr_ps(0,1,0,0));
    field716<Unk_Vec4>(&matrix,32)=UnkQ_Rotate(base.m_rot.m,_mm_setr_ps(s,0,c,0));
    base.m_pos.m[3]=1;
    field716<Unk_Vec4>(&matrix,48)=base.m_pos;
    sub_0c6f650((Unk_PosRot*)&result,matrix);
    p->sub_07cdd90(result);
}

// @func 0x006f39f0
void NdActorViewerObject::vf_340()
{
    NdDrawableObject::vf_340();
    auto* ctrl=sub_07dcc00(this);
    Inst716* inst=nullptr;
    auto& settings=g_1620584;
    if(ctrl){
        LayerText716 text(field716<U32>(&settings,0));
        auto* layer=sub_09f9d20(sub_07dcc00(this),StringToStringId(text.name,true));
        if(layer)inst=sub_09b5ef0(layer);
        if(inst)align716(this,inst);
    }
    if(field716<bool>(this,0x50c)){
        LayerText716 text(field716<U32>(&settings,0));
        sub_09f9d20(sub_07dcc00(this),StringToStringId(text.name,true));
        sub_07e83e0();
    }
    auto* selection=sub_0a73e90();
    ProcessSnapshot* snap=nullptr;
    if(m_pHandle&&field_8c&&field716<Process*>(m_pHandle,8)==this)snap=(ProcessSnapshot*)field_80;
    if(!(snap&&sub_0a73a90(snap)&&sub_0a73940(snap)&&selection->sub_0bead10(field716<U32>(snap,32)))&&settings.field_0e){
        Locator ref;
        bool relative=field716<bool>(this,0x508);
        if(relative)sub_06f1c30(this,&ref);
        field716<BoundFrame>(this,0xd0).GetLocatorWs();
        if(inst&&settings.field_11){
            char label[256];
            sprintf(label,"%s %0.2fm/s",relative?"Align (thin)":"Align",sub_06f4060(this,inst));
        }
    }
    if(field716<bool>(&settings,19)&&ctrl){
        U8 save=g_1524d10[0x8a];g_1524d10[0x8a]=0;
        auto loc=field716<BoundFrame>(this,0xd0).GetLocatorWs();
        sub_09faf50(ctrl,&loc,nullptr,2);
        g_1524d10[0x8a]=save;
    }
}
struct Unk_T1359Vec
{
    float m_v[4];
    Unk_T1359Vec() {}
    Unk_T1359Vec(const Unk_T1359Vec& o) { memcpy(m_v, o.m_v, sizeof(m_v)); }
};
Unk_T1359Vec sub_0baa6a0(const float*,const Unk_T1359Vec&);
static Unk_Vec4 target716(void* input,Unk_Vec4 pos)
{
    auto result=sub_0baa6a0((float*)((U8*)input+0x31c),(const Unk_T1359Vec&)pos);
    return _mm_loadu_ps(result.m_v);
}
struct Solve716 {U32 iterations;float restore,blend,angle;U32 count;Unk_JacobianIkGoal* goals;};
static void solve716(void* chain,Unk_JacobianIkGoal* goals,U32 n)
{
    auto* v=g_16205a8.values;
    Solve716 args={g_16205a8.count,v[0],v[1],v[2],n,goals};
    sub_06edc00(chain,&args);
}

// @func 0x006f4320
void sub_06f4320(Actor716* p)
{
    auto slots=(void**)((U8*)p+0x580);
    for(int i=0;i<5;i++)if(!slots[i])return;
    static const U32 ends[]={0x57f325c7,0x658ac43c,0xce1363b3,0xfbe2ed54};
    auto* cache=(Unk_AnimDataSub28*)sub_09f88d0(sub_07dcc00(p));
    auto& ik=field716<Unk_JacobianIk>(slots[4],64);
    auto* points=(Unk_Vec4*)((U8*)p+0x540);
    bool* dragging=(bool*)((U8*)p+0x52c);
    bool* enabled=dragging+4;
    if(!field716<U32>(p,0x528)||!g_16205a8.flags[1]){
        for(int i=0;i<4;i++){
            auto jointIndex=sub_07e00e0(p,ends[i]);
            RECON_ASSERT(jointIndex>=0,"jointIndex >= 0",AVO_FILE,"PostAnimBlending_SoftIkTest",2692);
            auto* pos=sub_09f6a80(cache,jointIndex);
            enabled[i]=dragging[i]=false;
            points[i]=*pos;
        }
        ik.sub_0a10ea0();
        return;
    }
    auto* control=sub_07dcc00(p);
    if(!control)return;
    auto* layer=sub_09f9d20(control,layerId716());
    if(!layer||!field716<U32>(layer,0x84)||!sub_09b5ef0(layer))return;
    for(int i=0;i<4;i++){
        auto jointIndex=sub_07e00e0(p,ends[i]);
        RECON_ASSERT(jointIndex>=0,"jointIndex >= 0",AVO_FILE,"PostAnimBlending_SoftIkTest",2592);
        sub_09f6a80(cache,jointIndex);   // the original fetches the joint position here and does not use it
        auto input=field716<void*>(&g_1524a70,24);
        if(field716<U8>(input,0x330)&1)dragging[i]=false;
        if((field716<U8>(input,0x32c)&1)&&length716(target716(input,points[i]).m-points[i].m)<.05f)
            dragging[i]=enabled[i]=true;
        if(dragging[i])points[i]=target716(input,points[i]);
    }
    bool full=g_16205a8.flags[0],any=false;
    Unk_JacobianIkGoal goals[4];
    for(int i=0;i<4;i++){
        if(!full&&!enabled[i])continue;
        goals[i].sub_0a0e250();
        if(full)ik.SetEndEffectorEnabled(ends[i],1,enabled[i]);
        goals[i].SetGoalPosition(enabled[i]?points[i]:Unk_Vec4(_mm_setzero_ps()),false);
        float strength=g_16205a8.values[3];
        field716<float>(goals+i,0x34)=strength<0?0:strength>1?1:strength;
        any|=enabled[i];
        if(!full)solve716(slots[i],goals+i,1);
    }
    if(full&&any)solve716(slots[4],goals,4);
}

#include "unk/camera.h"
Level* sub_079f6c0(const Unk_LevelMgr*,U32);
void sub_0798fb0(Level*);
void AnimateJoints(const Unk_Mat44*,Unk_AnimSkelInfo*,Clip716*,const int*,int,Unk_Mat44*,float,void*,void*,void*);
bool sub_09edb20(const Unk_9ed470_Params*,I32*);
float ComputeJointDifference(void*,void*,U32,const Unk_JointWeight*,U32,I16,U32,const Clip716*,U32,const Clip716*,U32,void*,void*,U32,float);
struct Pose716 {Unk_AnimJointXform* joints;U32 count;};
struct Sequence716 {
    Pose716* poses;
    I32 m_numFrames;
    Pose716& GetFrameBuffer(I32 frame)
    {
        RECON_ASSERT(frame>=0&&frame<m_numFrames,"frame >= 0 && frame < m_numFrames",".\\ndlib/anim/pose-matching.h",
                     "GetFrameBuffer",225);
        return poses[frame];
    }
};
static Sequence716 sample716(U32 id,Unk_AnimSkelInfo* skel,Clip716* clip,U32 frames,I32* indices,U32 count)
{
    Sequence716 result={new Pose716[frames](),I32(frames)};
    for(U32 i=0;i<frames;i++)result.poses[i]={new Unk_AnimJointXform[count],count};
    for(U32 i=0;i<frames;i++){
        Locator identity(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1)),loc;
        sub_09dc800(id,clip,&identity,0xeb87513f,&loc,false,float(i)/frames);
        Unk_Mat44 root;
        for(int j=0;j<3;j++){
            auto axis=_mm_setzero_ps();axis[j]=1;
            field716<Unk_Vec4>(&root,j*16)=UnkQ_Rotate(loc.m_rot.m,axis);
        }
        loc.m_pos.m[3]=1;
        field716<Unk_Vec4>(&root,48)=loc.m_pos;
        AnimateJoints(&root,skel,clip,indices,count,nullptr,float(i),result.GetFrameBuffer(I32(i)).joints,nullptr,nullptr);
    }
    return result;
}
static U32 clampFrame716(I32 frame,U32 n){return frame<0?0:U32(frame)>n?n:U32(frame);}

// @func 0x006f2820
void sub_06f2820(Actor716* p)
{
    auto* control=sub_07dcc00(p);
    auto a=field716<U32>(p,0x518),b=field716<U32>(p,0x51c);
    if(!a||!b)return;
    auto* src=sub_09f99e0(control,a);
    auto* dst=sub_09f99e0(control,b);
    if(!src||!dst)return;
    auto id=p->vf_2c0(nullptr);
    auto* skel=sub_09d13b0(id);
    auto joint=sub_09de540(field716<void*>(skel,0x38),field716<U32>(skel,0x24),0x19d64d2a);
    U32 ns=field716<U16>(field716<void*>(src,40),34);
    U32 nd=field716<U16>(field716<void*>(dst,40),34);
    g_1620598=clampFrame716(g_1620598,ns);
    U32 settings=field716<U32>(p,0x520),count=0,scale=0;
    Unk_JointWeight weights[64];
    ConvertJointWeights(settings,id,&scale,weights,&count,64);
    RECON_ASSERT(count<=64,"numJointDiffWeights <= sc_maxNumJointDiffWeights",AVO_FILE,"UpdatePoseMatchingTest",2397);
    I32 indices[64];
    for(U32 i=0;i<count;i++)indices[i]=weights[i].m_jointIndex;
    ScopedTempAllocator temp("",0,"");
    auto from=sample716(id,skel,src,ns,indices,count);
    auto to=sample716(id,skel,dst,nd,indices,count);
    U32 frames[]={clampFrame716(g_162059c,nd),clampFrame716(g_16205a0,nd)};
    if(g_16205a4&&frames[0]!=frames[1]){
        alignas(16) U8 results[2][2048];
        U32 sizes[2]={};
        for(int i=0;i<2;i++)
            ComputeJointDifference(&from,&to,0xeb87513f,weights,count,joint,id,src,g_1620598,
                dst,frames[i],results[i],sizes+i,128,field716<float>(&scale,0));
        RECON_ASSERT(sizes[0]==sizes[1],"numFrameResults1 == numFrameResults2",AVO_FILE,"UpdatePoseMatchingTest",2471);
    }else{
        Unk_9ed470_Params args;
        sub_09ed470(&args);
        args.m_00=settings|(U64(id)<<32);
        args.m_08=1;
        field716<Clip716*>(&args,16)=src;field716<Clip716*>(&args,24)=dst;
        field716<U32>(&args,32)=g_1620598;
        args.m_channel=0xeb87513f;
        args.m_30=0;
        field716<Sequence716*>(&args,56)=&from;
        field716<Sequence716*>(&args,64)=&to;
        I32 best=-1;
        sub_09edb20(&args,&best);
    }
}
bool sub_09ea370(const Unk_9ea340_Params*,void*,void*);
void* sub_07e0050(Process*);
void* sub_0acf4e0(void*);
Unk_Vec4 sub_0c6e230(const Unk_Vec4&,const Unk_Vec4&,bool);
void sub_074a110(Unk_CameraManager*,const Locator*,bool);
bool sub_09e0310(const Inst716*);
const Unk_9f99e0_Clip* sub_09e0300(const Inst716*);
static float step716(I32 n,bool playback=false)
{
    static const float values[]={.125f,.25f,.5f,1,1,2,4};
    if(n<-7||n>7||!n)return 0;
    auto v=values[n<0?-n-1:n-1];
    if(playback&&v>2)v=2;
    return n<0?-v:v;
}
static void playback716(Actor716* p,Inst716* inst,void* state,I32 tick,I32 dial)
{
    auto buttons=field716<U32>(state,0x7cc);
    auto held=field716<U64>(state,0x900);
    auto pressed=field716<U64>(state,0x910);
    auto extra=field716<U32>(state,0x7d4);
    auto& pause=field716<bool>(p,0x50e);
    auto& seeking=field716<bool>(p,0x510);
    auto& trigger=field716<bool>(p,0x512);
    auto& frame=field716<float>(p,0x504);
    float speed=1;
    I32 now=field716<I32>(state,0xa0);
    if(sub_06eef50(p)){
        trigger=false;
        if(buttons&0x40)pause=!pause;
        if(held&1)pause=false;
        if(dial||tick)pause=true;
        else if((pressed&0xce)||(extra&0x6000)){
            pause=true;
            trigger=(held&0xce)||(buttons&0x6000);
        }
        seeking=dial!=0;
        if(seeking)speed=step716(dial,true);
        if(pause&&trigger)p->index=now;
    }else sub_06ee780(p);
    if(sub_09e0310(inst)){
        sub_09e0140(inst);
        U32 n=sub_09e01d0(inst);
        float last=(n-1.f)*field716<float>(sub_09e0300(inst),44)*30;
        float old=sub_09d0690(inst);
        bool loop=sub_09e03a0(inst),forward=false,wrap=false,jump=false;
        if(sub_06eef50(p)&&pause){
            frame=old;
            if(!seeking){
                if((pressed&64)||(extra&0x2000)){frame=0;jump=true;}
                else if((pressed&128)||(extra&0x4000)){frame=loop?last-1:last;jump=true;}
                else{
                    if(now>=I32(p->index)){
                        float k=pressed&16?2.f:1.f;
                        if(pressed&4)frame=(__builtin_ceilf((frame-.1f)*k)-1)/k;
                        else if(pressed&8){frame=(__builtin_floorf((frame+.1f)*k)+1)/k;forward=true;}
                        p->index=now+((held&0xff0000)?180:30);
                    }
                    if(tick){frame=(__builtin_floorf(frame*2)+tick)*.5f;forward=tick>0;}
                }
                if(frame!=old){
                    if(frame<0){frame=loop?last-1:0;wrap=loop;}
                    else if(frame>last||(loop&&frame==last)){frame=loop?0:last;wrap=loop;}
                }
            }
        }
        field716<float>(g_1524d10,0x100)=frame;
        field716<float>(g_1524d10,0x104)=speed;
        g_1524d10[0x108]=sub_06eef50(p);
        g_1524d10[0x109]=pause&&!seeking;
        g_1524d10[0x10a]=field716<bool>(p,0x511);
        g_1524d10[0x10b]=frame!=old||!field716<bool>(p,0x50f)||!pause||seeking;
        g_1524d10[0x10c]=forward;
        g_1524d10[0x10d]=wrap;
        g_1524d10[0x10e]=jump;
        field716<bool>(p,0x50f)=pause;
    }
    auto clip=field716<Clip716*>(inst,0x60);
    bool prev=(held&0x200)||(buttons&16),next=(held&0x800)||(buttons&32);
    if(clip&&field716<const char*>(clip,0)&&(prev||next)&&g_1620584.field_0d){
        auto name=sub_06ef250(p,clipName716(clip),prev?-1:1);
        sub_06eef60(p,StringToStringId(name,true));
    }
}

// @func 0x006f1cc0
void sub_06f1cc0(Actor716* p)
{
    auto* state=field716<void*>(&g_1524a70,24);
    auto* ctrl=sub_07dcc00(p);
    if(ctrl){
        auto& mode=field716<I32>(p,0x5a8);
        if(field716<U8>(state,0x7cc)&128)mode=mode>1?0:mode+1;
        I32 tick=field716<I32>(state,0x7dc),dial=field716<I32>(state,0x7e0);
        if(mode==1&&(tick||dial)){
            auto& angle=field716<float>(p,0x5ac);
            constexpr float pi=3.14159274f;
            if(dial)angle-=step716(dial)*pi/20;
            else angle=__builtin_ceilf((angle-tick*pi/10-.001f)/pi*10)/10*pi;
            angle=__builtin_fmodf(angle,2*pi);
            if(angle<-pi)angle+=2*pi;
            if(angle>pi)angle-=2*pi;
        }
        auto& view=field716<Locator>(g_172db10,0);
        if(field716<U8>(state,0x7d5)&1){
            auto pos=field716<Unk_Vec4>(sub_0acf4e0(sub_07e0050(p)),0);
            auto q=sub_0c6e230(pos.m-view.m_pos.m,_mm_setr_ps(0,1,0,0),true);
            Locator loc(view.m_pos.m,q.m);
            sub_074a110(sub_0748060(0),&loc,true);
        }
        if(mode==2&&(tick||dial)){
            float dist=dial?step716(dial)*.125f:tick*.5f;
            Locator loc(view.m_pos.m+_mm_set1_ps(dist)*field716<Unk_Vec4>(g_172db10,0x260).m,view.m_rot.m);
            sub_074a110(sub_0748060(0),&loc,true);
        }
        if((field716<U8>(state,0x910)&1)&&(field716<U8>(state,0x900)&16)){
            auto* draw=sub_07e0050(p);
            for(U32 i=0;i<field716<U32>(draw,32);i++){
                auto name=sub_09cb6b0(field716<U32>(field716<void*>(draw,24),i*0x210+24));
                if(name)if(auto* level=sub_079f6c0(Unk_GetLevelMgr(),StringToStringId(name,true)))sub_0798fb0(level);
            }
        }
        U32 id=layerName716(field716<U32>(&g_1620584,0));
        auto layer=sub_09f9d20(sub_07dcc00(p),id);
        if(layer)if(auto* inst=sub_09b5ef0(layer))playback716(p,inst,state,mode?0:tick,mode?0:dial);
        if(auto id=field716<U32>(p,0x514)){
            auto* anim=sub_09f99e0(ctrl,id);
            Unk_9ea340_Params params;
            sub_09ea340(&params);
            params.m_00=p->vf_2c0(nullptr);
            params.m_08=(U64)anim;
            params.m_channel=0xeb87513f;
            params.m_14=1;
            alignas(16) U8 left[0x310]={},right[0x310]={};
            sub_09ea370(&params,left,right);
        }
        sub_06f2820(p);
    }
    field716<U32>(p,0x5bc)=0;
    for(U32 i=1;i<=3;i++)sub_06f34e0(p,layerName716(i));
    sub_06eeab0(p);
}
