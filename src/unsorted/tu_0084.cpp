// TU 84. FacebookPostAction and parent from type record at 0x75880. Private layout inferred. Owner lead.
#include "unk/game-object.h"
#include "unk/corelib-memory.h"
#include "unk/ndlib-util.h"
#include "unk/anim-layer.h"
inline void* operator new(size_t,void* p) noexcept {return p;}
Unk_TypeRecord g_156cae0;

#include "unk/sce-net.h"
#include "unk/state-script.h"
#include "unk/gamelib-script.h"
#include "unk/text.h"
#include "../shared/corelib/system/platform/thread-ps4.h"
extern "C" int snprintf(char*,size_t,const char*,...);
extern U8 g_1647ab8,g_1647ab9;
extern void* g_15c1f80;
void* sub_03a6f50(void*);
void sub_0bbd5a0(Unk_ScriptValue*);
Unk_ScriptNativeRecord g_156cb70,g_156cb88;
static U32 g_156c660;
static Unk_FacebookPost g_156c668;   // .bss 0x156c668: the image references it only from this TU
static Unk_FacebookPost g_156c8a0;   // .bss 0x156c8a0: the image references it only from this TU
char g_156c7a0[256];
static U8 g_156cad8;
void* sub_00757d0(void*);
class FacebookPostAction : public Process {
public:
    ~FacebookPostAction() override;

    FacebookPostAction() { sub_076e9c0(&action); }
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    U32 vf_80() override;
    void ProcessUpdate() override;
    Unk_SsAction action;
    U8 pad_f0[0x10];
};
static_assert(sizeof(FacebookPostAction)==0x100,"factory allocation");

// @func 0x00075410
void* sub_0075410(void*,void* mem)
{
    if (!mem) mem=operator new(0x100);
    return new(mem) FacebookPostAction;
}

// @func 0x00075370 sym=_ZN18FacebookPostActionD2Ev


// @func 0x00075380 sym=_ZN18FacebookPostActionD0Ev
FacebookPostAction::~FacebookPostAction() {}



// @func 0x000753a0
I32 FacebookPostAction::vf_60(Unk_ProcessSpawnInfo* info)
{
    sub_076e9f0(&action);
    return Process::vf_60(info);
}

// @func 0x000753d0
void FacebookPostAction::ProcessUpdate()
{
    if ((((U8*)this)[0xec]&2) && !(g_156cad8&1)) {
        sub_076ec60(&action);
        sub_0a7f5b0(this);
    }
}

// @func 0x00075460
Unk_ScriptValue sub_0075460(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator args(argc,argv,self,5);
    Unk_NpId account;
    if (sceNpGetNpId(sub_09a6dd0(),&account)!=0 || !g_1647ab8) {
        args.sub_08118f0("wait-facebook-post-photo-booth can't post!!! -- You aren't logged in to PSN!");
        return Unk_SV(0);
    }
    U32 index[5];
    for (auto& i:index) i=U32(args.sub_08119f0(-1,g_1520714))-1;
    auto instance=sub_07624b0(sub_0761c10(),-1);
    auto group=sub_0762560(sub_0761c10(),-1);
    auto track=(U8*)sub_0762610(sub_0761c10(),-1);
    if (!instance || !group || !track || (g_156cad8&1)) return Unk_SV(0);
    for (auto i:index) if (i>=3) return Unk_SV(0);
    Unk_SpawnInfo_14ed1f0 info(0xc3ff9700u);
    auto p=(FacebookPostAction*)sub_0a80bb0(&info,nullptr);
    if (!p) return Unk_SV(0);
    g_156c8a0.message=sub_0be50f0(&g_1a89460,0x26fa5841);
    snprintf(g_156c7a0,sizeof(g_156c7a0),"%s/gallery1/photobooth/%1d-%1d%1d%1d%1d.jpg",
        (char*)g_156a488+0x1998,index[0],index[1],index[2],index[3],index[4]);
    g_156c668.source=g_156c7a0;
    g_156c668.caption=g_1647ab9?sub_0be50f0(&g_1a89460,0xf602c161):"";
    sub_07748e0();
    sub_0bbd5a0(args.m_argv);
    auto handle=sub_07747a0(group);
    sub_076ea40(&p->action,handle.m_pRec,handle.m_id,*(I16*)(*(U8**)(track+0x18)+4));
    Unk_ThreadAttr attr={0x8000,699,~0u,0,"PostingFB"};
    g_156cad8=1;
    CreateThread(&attr,sub_00757d0,nullptr);
    return Unk_SV(1);
}

// @func 0x000757d0
void* sub_00757d0(void*)
{
    if (g_156c668.source) g_16e45e0.sub_098d8f0(&g_156c668);
    g_156cad8=0;
    sub_0c823c0(nullptr);
    return nullptr;
}

// @func 0x00075810
Unk_ScriptValue sub_0075810(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator args(argc,argv,self,0);
    return Unk_SV(*(I32*)((U8*)sub_03a6f50(g_15c1f80)+0x1df8));
}

// @func 0x00075870
U32 FacebookPostAction::vf_80() { return 0; }

// @func 0x00075880
void sub_0075880()
{
    g_156c660=0;
    g_156c668={};
    g_156c8a0={};
    const char* name="FacebookPostAction";
    auto id=StringToStringId(name,true);
    auto parent=StringToStringId("Process",true);
    sub_0beb8e0(&g_156cae0,(void*)name,id,sub_0075410,0x10000,parent);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_156cae0,g_1520448);
    RECON_REGISTER_NATIVE(g_156cb70,"wait-facebook-post-photo-booth",sub_0075460);
    RECON_REGISTER_NATIVE(g_156cb88,"facebook-permitted?",sub_0075810);

}
