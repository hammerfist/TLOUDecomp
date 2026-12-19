// TU 70. ProcessLimb and parent from type record at 0x66bf0. Private layout inferred. Owner lead.
#include "unk/game-object.h"
#include "unk/corelib-memory.h"
#include "unk/ndlib-util.h"
#include "unk/anim-layer.h"
inline void* operator new(size_t,void* p) noexcept {return p;}
Unk_TypeRecord g_156ab30;
Unk_StateRecord g_156abc0;
#include "unk/ndlib-fx.h"
extern U8 g_172e520[];
// Two words set by the static initialiser 0x66bf0 [V 0x66c06, 0x66c10].
struct Unk_156ab20 { U32 m_value; Unk_156ab20(U32 value) : m_value(value) {} };
static Unk_156ab20 g_156ab20(0);
static Unk_156ab20 g_156ab24(0xdf446d1d);
U32 g_156ab2c;
void sub_0043600(NdGameObject*,StringId32);
void sub_09f8d00(void*);
class ProcessLimb : public NdDrawableObject {
public:
    ~ProcessLimb() override;
    class Active : public Unk_ProcessStateObj {
    public:
        ~Active() override;
        static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord*,void*);
        void Exit() override;
        void Update() override;
    };
    void vf_58() override;
    ProcessLimb();
    void vf_10(I64,uintptr_t,uintptr_t) override;
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    void vf_78(Unk_Event*) override;
    U32 vf_278() override;
    void vf_378(U64) override;
    U32 vf_398() override;
    U32 vf_4d0() override;
    void vf_4d8(U64) override;
    U32 vf_4e8() override;
    U32 vf_5d8(U64) override;
    virtual void vf_658(U64);
    uintptr_t pointers[3];
    U8 pad3f8[8];
    float field400[5];
    U8 pad414[0xcc];
    U32 field4e0,field4e4,fx;
    float remaining;
    U8 flags,pad4f1[15];
};
static_assert(sizeof(ProcessLimb)==0x500,"factory allocation");

// @func 0x000650b0
void* sub_00650b0(void*,void* mem)
{
    if (!mem) mem=operator new(0x500);
    return new(mem) ProcessLimb;
}

// @func 0x00065190 sym=_ZN11ProcessLimbD2Ev


// @func 0x000651e0 sym=_ZN11ProcessLimbD0Ev
ProcessLimb::~ProcessLimb()
{
    --g_156ab2c;
    if (fx!=~0u) {
        sub_0a360b0(g_172e520,fx);
        fx=~0u;
    }
}


// @func 0x00066220
Unk_ProcessStateObj* ProcessLimb::Active::StateFactory(const Unk_StateRecord* record,void*)
{
    auto s=new Active;
    s->m_pRecord=record;
    return s;
}

// @func 0x00066bc0 sym=_ZN11ProcessLimb6ActiveD2Ev


// @func 0x00066bd0 sym=_ZN11ProcessLimb6ActiveD0Ev
ProcessLimb::Active::~Active() {}


// @func 0x00066250
void ProcessLimb::vf_58() { sub_0a802a0(this,&g_156abc0); }

// @func 0x00065130 sym=_ZN11ProcessLimbC2Ev
ProcessLimb::ProcessLimb()
{
    field4e0=field4e4=0;
    for (float& x:field400) x=0;
    fx=~0u;
    flags=(flags&0xf0)|2;
}


// @func 0x00065a70
void ProcessLimb::vf_10(I64 delta,uintptr_t lo,uintptr_t hi)
{
    NdDrawableObject::vf_10(delta,lo,hi);
    for (auto& p:pointers) if (p && p>=lo && p<hi) p+=delta;
}

// @func 0x00065b00
void ProcessLimb::vf_78(Unk_Event* event)
{
    if (*(U32*)event==0xa51f87ea) {
        flags|=2;
        return;
    }
    NdDrawableObject::vf_78(event);
}

// @func 0x00065ed0
U32 ProcessLimb::vf_5d8(U64 anim)
{
    sub_09f8a20((void*)anim,0x7339d08c,1,0,1);
    sub_09f8d00((void*)anim);
    sub_09f8d00((void*)anim);
    return 0;
}

// @func 0x00066060
void ProcessLimb::vf_658(U64 set) { sub_0043600(this,set); }

// @func 0x00066160
bool sub_0066160(U32 v) { return v==27||v==28||v==63; }

// @func 0x00066180
bool sub_0066180() { return *(U32*)((U8*)g_1524a70.field_00+0x3200)!=0; }

// @func 0x00066b70
U32 ProcessLimb::vf_278() { return field4e4; }

// @func 0x00066b80
U32 ProcessLimb::vf_398() { return 0; }

// @func 0x00066b90
U32 ProcessLimb::vf_4d0() { return fx; }

// @func 0x00066ba0
void ProcessLimb::vf_4d8(U64 value) { fx=value; }

// @func 0x00066bb0
U32 ProcessLimb::vf_4e8() { return field4e0; }


// @func 0x00066bf0 sym=_GLOBAL__sub_I_process_limb.cpp
static void RegisterTypes()
{
    const char* name="ProcessLimb";
    auto id=StringToStringId(name,true);
    auto parent=StringToStringId("NdDrawableObject",true);
    sub_0beb8e0(&g_156ab30,(void*)name,id,sub_00650b0,0x15400,parent);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_156ab30,g_1520448);
    sub_001b9a0(&g_156abc0,name,"Active",ProcessLimb::Active::StateFactory,StringToStringId("Active",true),6);
}
static struct Unk_Init70 { Unk_Init70() { RegisterTypes(); } } s_init70;

#include "unk/assert.h"
#include "unk/level.h"
void* sub_07e05f0(Process*);
void* sub_07dea90(Process*);
void* sub_07e0050(Process*);
I32 sub_07e00e0(Process*,U32);
const void* sub_09f8930(const void*);
const Unk_AttachPointSpec* GetPointSpec(const Unk_AttachSystem*,Unk_AttachIndex);
void DisableCapsuleAmbientOccluder(struct IDrawControl*,U32);
bool sub_08d8860(I32,I32,const Unk_AnimDataSub28*);
void sub_0a05120(Unk_AttachSystem*,const Unk_AttachSystem*);
void sub_0a051c0(Unk_AttachSystem*,Unk_AnimData*);
AnimLayer* sub_09fa290(void*,U32,U32,U32,void*);
EntitySpawner* sub_07a0730(const Unk_LevelMgr*,StringId32);
BoundFrame sub_0796fb0(const EntitySpawner*);
static const char limbFile[]="c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/process-limb.cpp";


// @func 0x00065760
bool sub_0065760(NdGameObject* obj,U32 joint)
{
    void* ctrl=sub_07dcc00(obj);
    if (!ctrl) return false;
    auto* cache=(const Unk_AnimDataSub28*)sub_09f8930(ctrl);
    if (!cache) return false;
    auto* sys=(Unk_AttachSystem*)sub_07e05f0(obj);
    if (!sys) return false;
    auto* dc=(IDrawControl*)sub_07e0050(obj);
    if (!dc) return false;
    I32 root=sub_07e00e0(obj,joint);
    if (!root) return false;
    const U32 count=sys->m_pointCount;
    for (U32 i=0;i<count;i++) {
        auto* spec=GetPointSpec(sys,i);
        if (!sub_08d8860(spec->m_jointIndex,root,cache))
            DisableCapsuleAmbientOccluder(dc,spec->m_jointIndex);
    }
    return true;
}

// @func 0x00065a10
void sub_0065a10(ProcessLimb* limb)
{
    auto* data=*(U8**)((U8*)limb+0x210);
    auto* layer=sub_09fa290(sub_07dcc00(limb),g_156ab24.m_value,1,502,data+0x98);
    if (layer) sub_09f5120(layer, 1, 0, 1);
}

// @func 0x00065f10
void ProcessLimb::vf_378(U64 args)
{
    auto* h=*(Unk_ProcessHandle**)(args+0x28);
    if (!h) return;
    auto* p=Unk_ProcessFromHandleNoMark(h->m_pRec,h->m_id);
    if (!p) return;
    auto* source=(Unk_AttachSystem*)sub_07e3df0((NdGameObject*)p);
    RECON_ASSERT(source,"pCharAttachSystem",limbFile,"SetupAttachSystem",318);
    if (!source) return;
    auto* dest=(Unk_AttachSystem*)sub_07e05f0(this);
    RECON_ASSERT(dest,"pAttachSystem",limbFile,"SetupAttachSystem",325);
    if (!dest) return;
    if (auto* data=(Unk_AnimData*)sub_07dea90(this)) {
        sub_0a05120(dest,source);
        sub_0a051c0(dest,data);
    }
}

// @func 0x000661a0
Unk_Vec4 sub_00661a0()
{
    U32 id=*(U32*)((U8*)g_1524a70.field_00+0x3200);
    if (id) {
        auto* sp=sub_07a0730((Unk_LevelMgr*)g_1524a70.field_48,id);
        if (sp) return sub_0796fb0(sp).GetLocatorWs().m_rot;
    }
    return Unk_Vec4(_mm_set_ps(1,0,0,0));
}

#include "unk/ndphys.h"
#include "unk/camera.h"
#include "unk/render.h"
#include <string.h>
#include <math.h>

void* sub_09f88d0(void*);
template<typename T> static T& limbAt(void* p,int offset)
{
    return *(T*)((U8*)p+offset);
}


// @func 0x00065850
void sub_0065850(ProcessLimb* limb,const void* source)
{
    void* ctrl=sub_07dcc00(limb);
    auto* layout=sub_09f88d0(ctrl);
    limbAt<U32>(limb,0x3f8)=limbAt<U32>(GetSkeleton(ctrl),4);
    limb->pointers[1]=limbAt<uintptr_t>(layout,8);
    auto* header=*(U8**)layout;
    U32 groups=header[0x16],count=header[0x18];
    auto* mask=(U64*)operator new[](16*count,16);
    if (source) memcpy(mask,source,16*count);
    else {
        memset(mask,0,16*count);
        for (U32 i=0;i<groups;i++) {
            auto* skel=limbAt<Unk_RsxSkel*>(sub_07dea90(limb),0x20);
            U32 joints=sub_09bb180(skel,i);
            for (U32 j=0;j<joints;j++) mask[2*i+(j>>6)]|=(1ULL<<63)>>(j&63);
        }
    }
    limb->pointers[2]=0;
    if (groups<count) memset(mask+groups*2,0,(count-groups)*16);
    limb->pointers[0]=(uintptr_t)mask;
    auto* layer=sub_09fa290(ctrl,0xb65365ad,1,501,limb->pointers);
    if (layer) sub_09f5120(layer, 1, 0, 1);
}

extern U8 g_15761d0[];
extern U32 g_15198e4,g_15198e8;
void sub_0c84610(U32);
void sub_0c84640(const char*,...);
Character* GetPlayer(I32);
Unk_Vec4 sub_07dcbe0(NdGameObject*);
struct LimbCandidate {
    Unk_ProcessHandle handle;
    float distance;
    bool offscreenOnly;
};


// @func 0x00065d90
bool sub_0065d90(Process* p,void* context)
{
    auto* choice=(LimbCandidate*)context;
    if (!choice||!Unk_TypeRecordIsA(p->field_38,&g_156ab30)) return true;
    auto pos=sub_07dcbe0((NdGameObject*)p);
    if (choice->offscreenOnly && sub_0aaa8a0((Unk_RenderCamera*)sub_0aa82a0(0),(const Unk_Vec4f*)&pos))
        return true;
    auto* player=GetPlayer(0);
    auto origin=player?limbAt<BoundFrame>(player,0xd0).GetLocatorWs().m_pos:*(Unk_Vec4*)g_172db10;
    auto d=pos.m-origin.m;
    auto square=d*d;
    float sum=square[0]+square[1]+square[2];
    float distance=sum>=1.17549435e-38f?sqrtf(sum):0;
    if (distance>choice->distance) {
        choice->distance=distance;
        choice->handle.m_pRec=p->m_pHandle;   // +0x0c is not written
        choice->handle.m_id=p->field_8c;
    }
    return true;
}


// @func 0x00065b20
void sub_0065b20()
{
    U32 n=g_156ab2c;
    if (g_15761d0[0xe8]) {
        sub_0c84610(2);
        sub_0c84640("Num ProcessLimbs: %d\n",n);
        sub_0c84610(2);
        sub_0c84640("Soft Limb Limit:  %u%s\n",g_15198e4,n>g_15198e4?" - Removing off-screen limbs":"");
        sub_0c84610(2);
        sub_0c84640("Hard Limb Limit:  %u%s\n",g_15198e8,n>g_15198e8?" - FORCING REMOVAL OF LIMBS":"");
    }
    if (g_15198e4>g_15198e8-1) g_15198e4=g_15198e8-1;
    for (int pass=0;pass<2;pass++) {
        while (n>(pass?g_15198e8:g_15198e4)) {
            LimbCandidate choice={{},0,!pass};
            sub_0a7a750(&g_1769bb0,g_1769bb0.field_c8,sub_0065d90,&choice);
            auto* p=Unk_ProcessFromHandle(choice.handle.m_pRec,choice.handle.m_id);
            if (!p) break;
            sub_0a7f5b0(p);
            --n;
        }
    }
}

void sub_091dd60(void*,U32);
void sub_091e460(Unk_CompositeBodyData*);
void sub_09218e0(Unk_CompositeBodyData*);
Unk_HkRigidBody* sub_08d4c10(void*,U32);
void sub_08d5670(void*,U32,const __m128*,const __m128*);
void sub_0945580(Unk_14e87b8*);


// @func 0x00066070
bool sub_0066070(ProcessLimb* limb)
{
    auto* body=limbAt<Unk_CompositeBodyData*>(limb,0x210);
    if (!body||limbAt<U32>(body,0x2c)!=1) return false;
    auto* child=*limbAt<void**>(body,0x78);
    auto* rag=((Unk_14e87b8*(*)(void*))(*(void***)child)[5])(child);
    if (!rag) return false;
    sub_091c500(body,3);
    sub_091dd60(body,9);
    sub_091e460(body);
    sub_09218e0(body);
    float mass=sub_0f6d530((U8*)sub_08d4c10(rag,0)+0x150);
    __m128 impulse=_mm_loadu_ps(limb->field400)*_mm_set1_ps(mass);
    __m128 angular=_mm_setzero_ps();
    sub_08d5670(rag,0,&impulse,&angular);
    sub_0940f60(rag,false);
    sub_0945580(rag);
    sub_0943db0(rag,false);
    return true;
}

#include "unk/game-ai.h"
#include "unk/ai-ray.h"
#include "unk/gamelib-script.h"
extern U8 g_15dee08[];
float GetProcessDeltaTime();
void sub_07e99a0(U8*);
void sub_08e3df0();
void sub_08e40f0();
U32 sub_08d2850(void*);
void* sub_08d4bb0(void*,U32);
bool sub_0920e40(Unk_CompositeBodyData*);
void sub_0920fd0(Unk_CompositeBodyData*);
Unk_Vec4 sub_0a6c600(const RigidBody*);
AnimLayer* sub_09fa230(void*,U32);

static Unk_Ray* limbRay()
{
    Unk_NpcManagerAccessB access;
    auto* caster=limbAt<Unk_RayCaster*>(access.m_pMgr,0x450);
    RECON_ASSERT(caster,"m_pRayCaster",".\\game/ai/agent/npc-manager.h","GetRayCaster",73);
    return caster->GetRay(0);
}

static void* limbChild(void* body)
{
    if (!body||!limbAt<U32>(body,0x2c)) return nullptr;
    auto** list=limbAt<void**>(body,0x78);
    if (!list||!*list) return nullptr;
    return ((void*(*)(void*))(*(void***)*list)[5])(*list);
}


// @func 0x00066550
bool sub_0066550(ProcessLimb::Active* state)
{
    if (!limbAt<U32>(g_156a488,0x33e0)||g_15dee08[0x32]) return false;
    auto* p=(ProcessLimb*)state->m_pOwner;
    if ((p->flags&8)||p->vf_b0().m_value<300) return false;
    void* child=limbChild(limbAt<void*>(p,0x210));
    if (!child||!sub_08d2850(child)) return false;
    auto* body=limbAt<RigidBody*>(child,0x58);
    if (!body) return false;
    auto v=sub_0a6c600(body).m;
    auto sq=v*v;
    return sqrtf(sq[0]+sq[1]+sq[2])<0.04f;
}


// @func 0x000666d0
void sub_00666d0(ProcessLimb::Active* state)
{
    auto* ray=limbRay();
    auto* p=(ProcessLimb*)state->m_pOwner;
    if (!(p->flags&4)) {
        if (ray->m_enabled) return;
        ray->m_enabled=true;
        auto* data=(Unk_AnimData*)sub_07dea90(p);
        auto* joint=sub_09f6a80((U8*)data+0x28,data->FindJointIndex(limbAt<U32>(p,0x410)));
        auto offset=limbAt<Unk_Vec4>(p,sub_0066180()?0x4b0:0x430);
        auto pos=joint->m_pos.m+UnkQ_Rotate(joint->m_rot.m,offset.m)+_mm_setr_ps(0,.2f,0,.2f);
        ray->SetSourcePosWs(pos);
        ray->SetDestPosWs(pos+_mm_setr_ps(0,-.5f,0,-.5f));
        p->flags|=4;
    } else if (ray->m_hasResult) {
        if (ray->m_hit) {
            auto d=ray->m_destPosWs.m-ray->m_sourcePosWs.m;
            auto sq=d*d;
            Locator hit;
            hit.m_pos=ray->m_sourcePosWs.m+d*_mm_set1_ps(ray->m_hitFraction/sqrtf(sq[0]+sq[1]+sq[2]));
            hit.m_rot=sub_00661a0();
            BoundFrame frame(hit,Unk_Binding(ray->GetHitBody()));
            int off=sub_0066160(ray->m_result)?0x460:sub_0066180()?0x4a0:0x420;
            sub_08cffe0(g_16970f0,&frame,limbAt<U32>(p,off),nullptr,0,limbFile,716);
        }
        ray->m_enabled=false;
        p->flags=(p->flags&~4)|8;
    }
}

// @func 0x00066a90
void ProcessLimb::Active::Exit()
{
    auto* ray=limbRay();
    auto* p=(ProcessLimb*)m_pOwner;
    if (p->flags&4) {
        ray->m_enabled=false;
        p->flags&=~4;
    }
}

// @func 0x00066260
void ProcessLimb::Active::Update()
{
    sub_07e99a0((U8*)this);
    auto* p=(ProcessLimb*)m_pOwner;
    if ((p->flags&3)==2) {
        sub_0066070(p);
        p->flags|=1;
        p->remaining=3;
    } else if ((p->flags&1)&&p->remaining>0) {
        p->remaining-=GetProcessDeltaTime();
        auto* body=limbAt<void*>(p,0x210);
        if (p->remaining<=0 && body && limbAt<U32>(body,0x2c)==1) {
            auto* child=limbChild(body);
            if (child&&limbAt<U32>(child,0x7c)==3) {
                sub_08e3df0();
                for (U32 i=0;i<sub_08d2850(child);i++)
                    if (auto* part=sub_08d4bb0(child,i)) limbAt<U32>(part,0x214)=0x40404040;
                sub_08e40f0();
            }
        }
    }
    auto* layer=sub_09fa230(sub_07dcc00(p),g_156ab24.m_value);
    auto* body=limbAt<Unk_CompositeBodyData*>(p,0x210);
    if (body&&sub_0920e40(body)) {
        if (layer) sub_09f5120(layer, 1, 0, 1);
        sub_0920fd0(body);
    } else if (layer&&sub_09c6e50(layer)!=0&&layer->GetCurrentFade()<.001f)
        sub_09f5120(layer, 0, 0, 1);
    if (sub_0066550(this)) sub_00666d0(this);
}

extern U32 g_156ab28;
bool sub_01ac200(void*,U32,bool);
void sub_09f6870(void*,void*);


// @func 0x00065240
I32 ProcessLimb::vf_60(Unk_ProcessSpawnInfo* info)
{
    ++g_156ab2c;
    auto* args=limbAt<U8*>(info,0x28);
    if (!args) return 0xcf10002;
    auto& h=*(Unk_ProcessHandle*)args;
    auto* source=(NdGameObject*)Unk_ProcessFromHandle(h.m_pRec,h.m_id);
    if (!source) return 0xcf10002;
    field4e0=source->vf_4e8();
    field4e4=source->vf_278();
    I32 code=NdDrawableObject::vf_60(info);
    if (code>0) return code;
    auto* draw=sub_07e0050(this);
    if (!draw) return 0xcf10000;
    U32 generated=sub_0be8750(0xd5727cf3,g_156ab28++,true);
    U32 name=limbAt<U32>(args,16),joint=limbAt<U32>(args,20);
    sub_0a802f0(this,name?name:generated);
    sub_0bee180((Unk_NdGameObject*)this);
    sub_0065760(this,joint);
    for (U32 i=0;i<limbAt<U32>(args,0x154);i++)
        sub_01ac200(draw,limbAt<U32>(args,0x134+4*i),false);
    sub_07e0830((NdGameObject*)this,3);
    auto* from=sub_09f88d0(sub_07dcc00(source));
    sub_09f6870(from,sub_09f88d0(sub_07dcc00(this)));
    alignas(16) U8 setup[0x80]={};
    limbAt<float>(setup,0x50)=1;
    limbAt<float>(setup,0x54)=-1;
    setup[0x59]=setup[0x5b]=setup[0x70]=1;
    limbAt<U32>(setup,0x74)=joint;
    code=vf_380((U64)setup);
    if (code>0) return code;
    flags=(flags&~3)|(limbAt<U32>(this,0xa8)!=name?2:0);
    memcpy(field400,args+0x20,16);
    auto* saved=sub_0921b30(limbAt<Unk_CompositeBodyData*>(source,0x210));
    sub_0065850(this,*(void**)saved);
    sub_0065a10(this);
    Unk_EffInfo eff;
    eff.field_04=0x68a84033;
    eff.field_08=limbAt<U32>(args,0x30);
    eff.m_hTarget.m_pRec=source->m_pHandle;
    eff.m_hTarget.m_id=source->field_8c;
    eff.field_58=eff.field_59=1;
    eff.field_68=joint;
    limbAt<U32>(&eff,0x70)=0x19d64d2a;
    eff.field_90=eff.field_94=2;
    memcpy((U8*)&eff+0xa0,args+0x40,32);
    limbAt<U32>(&eff,0xd4)=1;
    limbAt<Process*>(&eff,0x170)=source;
    void* control=limbAt<void*>(source,0x160);
    ((void(*)(void*,Unk_EffInfo*))(*(void***)control)[8])(control,&eff);
    vf_658(limbAt<U32>(args,0x130));
    flags&=~8;
    limbAt<U32>(this,0x410)=joint;
    for (int i=0;i<3;i++) {
        U8* dst=(U8*)this+0x420+i*64;
        U8* src=args+0x70+i*64;
        memcpy(dst,src,4);
        memcpy(dst+16,src+16,48);
    }
    ChangeParentProcess(source);
    return code;
}
