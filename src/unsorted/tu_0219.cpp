// TU 219, 0x01bddb0..0x01be3fc, 11 functions. No source path string.
// game/ai/component inferred by neighbour-interpolation. Owner pending2. Offsets and virtual signatures inferred.
#include "unk/ai-anim-controllers.h"
using namespace Unk_Ctrl;

#include "unk/game-weapon.h"
#include "unk/level.h"

// The two base classes live in nd-prop-control.cpp and prop-control.cpp.
// The controller slots below follow vtable 0x1495090.
class Unk_PropControl {
public:
    Unk_PropControl();
    virtual ~Unk_PropControl();
    virtual U32 vf_10(U32);
    virtual U32 vf_18(const Unk_SpawnInfo_14ed1f0*);
    virtual bool vf_20(U32);
    virtual Process* vf_28(const void*,const void*);
    I32 sub_07a9710(U32);
    I32 sub_07a96d0(U32) const;
    I32 sub_07aae40(I32) const;
    I32 sub_07aae60(I32) const;
    Process* sub_07a9990(I32) const;
    Unk_ProcessHandle sub_07a9a30(I32) const;
    I32 GiveProp(Process*,U32);
    U8 pad_08[0x40];
    Unk_ProcessHandleRec* owner;
    U32 ownerId;
    U32 field_54;
};
class Unk_GamePropControl : public Unk_PropControl {
public:
    U32 vf_10(U32) override;
    bool vf_20(U32) override;
    Process* vf_28(const void*,const void*) override;
};
class Unk_1495080 : public Unk_GamePropControl {
public:
    Unk_1495080();
    ~Unk_1495080() override;
    U32 vf_18(const Unk_SpawnInfo_14ed1f0*) override;
    I32 index() const {
        I32 i=sub_07aae60(serial);
        return i>=0 ? i : sub_07a96d0(4);
    }
    I32 serial;
};
static_assert(sizeof(Unk_1495080)==0x60,"derived controller");
NdGameObject* sub_0088740(const Unk_PropControl*);

struct Unk_NetWeaponDef;
const Unk_NetWeaponDef* sub_06be9d0(U32);
U32 sub_0104ce0(const U32*);
void MsgSetThreadChannel(I32);
void sub_0c84a70(const char*,...);


// @func 0x001bddb0 sym=_ZN11Unk_1495080C2Ev
Unk_1495080::Unk_1495080() : Unk_GamePropControl(),serial(-1) {}

// @func 0x001bddf0
Character* sub_01bddf0(Unk_PropControl* props) { return sub_0095ba0(sub_0088740(props)); }

// @func 0x001bde10
U32 Unk_1495080::vf_18(const Unk_SpawnInfo_14ed1f0* info)
{
    auto npc=sub_0095ba0(sub_0088740(this));
    auto simple=sub_00ed3e0(sub_0088740(this));
    if (npc) {
        auto spawn=[npc]() {
            RECON_ASSERT(at<void*>(npc,0xec8),"m_pSpawnInfo",".\\game/ai/agent/npc.h","GetSpawnInfo",0x301);
            return at<void*>(npc,0xec8);
        };
        if (at<U32>(spawn(),0x1c)) return at<U32>(spawn(),0x1c);
    }
    if (simple && at<U32>(simple,0x3d8)) return at<U32>(simple,0x3d8);
    if (auto spawner=at<void*>((void*)info,0x58)) {
        auto table=at<Unk_EntityDbTable*>(spawner,0x68);
        if (!table) return 0;
        auto value=sub_079ea80(table,0x2a34f70a);
        const char* def=nullptr;
        auto name=value ? sub_079ebd0(value,&def) : nullptr;
        return name ? StringToStringId(name,true) : 0;
    }
    if (npc) {
        RECON_ASSERT(at<void*>(npc,0x1040),"m_pInfo",".\\game/ai/skill/archetype.h","GetInfo",0x24);
        return at<U32>(at<void*>(npc,0x1040),0x18);
    }
    auto settings=simple ? at<void*>(simple,0x710) : nullptr;
    return settings ? at<U32>(settings,0x18) : 0;
}

// @func 0x001bdfd0
U32 sub_01bdfd0(U32 kind)
{
    static const U32 slots[]={
        0x8a0249b5,0x80e37582,0x80e37582,0x8a0249b5,0,0xff2b9f33,0xff2b9f33,
        0,0,0,0x80e37582,0,0x80e37582
    };
    return kind-1<13 ? slots[kind-1] : 0;
}

// @func 0x001bdff0
void sub_01bdff0(Unk_1495080* self,void* record,I32 count,bool byKind)
{
    if (!record) return;
    U32 attach=0x61a48e01;
    if (at<U32>(record,4)==7) attach=0xe446a2ce;
    else if (byKind) {
        if (auto def=sub_06be9d0(at<U32>(record,0))) {
            U32 kind=at<U32>((void*)def,0xc);
            if (kind-1<13 && (0x146f>>(kind-1)&1)) attach=sub_01bdfd0(kind);
        }
    }
    Unk_WeaponSpawnData spawn={};
    spawn.m_10.m[3]=spawn.m_30.m[3]=1;
    spawn.m_65=g_115ae20;
    spawn.m_7c=-1;
    spawn.m_a2=0xff;
    spawn.m_a4[0]=spawn.m_a4[1]=~0u;
    spawn.m_78=at<U32>(record,0);
    if (auto owner=Unk_ProcessFromHandle(self->owner,self->ownerId)) {
        spawn.m_40=(U64)owner->m_pHandle;
        spawn.m_48=owner->field_8c;
    }
    spawn.m_5c=0x19d64d2a;
    spawn.m_58=attach;
    at<U8>(&spawn,0x8a)=1;
    spawn.m_80=at<U64>(record,0x28);
    if (count<0) count=sub_0104ce0(&at<U32>(record,0x60));
    spawn.m_7c=count;
    if (auto upgrades=at<void*>(record,8)) __builtin_memcpy(&spawn.m_90,upgrades,11);
    if (auto prop=sub_06be8f0(&spawn)) self->serial=self->GiveProp(prop,4);
    else {
        MsgSetThreadChannel(6);
        sub_0c84a70("Failed spawning weapon process\n");
    }
}

// @func 0x001be290
bool sub_01be290(void* props,U32 id)
{
    auto self=(Unk_1495080*)props;
    auto i=self->sub_07a9710(id);
    if (i<0) return false;
    auto serial=self->sub_07aae40(i);
    if (serial==-1) return false;
    self->serial=serial;
    return true;
}

// @func 0x001be2d0
Process* sub_01be2d0(const Unk_1495080* self)
{
    I32 i=self->index();
    return i<0 ? nullptr : self->sub_07a9990(i);
}

// @func 0x001be320
Unk_ProcessHandle sub_01be320(const Unk_1495080* self)
{
    I32 i=self->index();
    return i<0 ? Unk_ProcessHandle{} : self->sub_07a9a30(i);
}

// @func 0x001be370
bool sub_01be370(const Unk_1495080* self)
{
    auto h=sub_01be320(self);
    auto obj=h.m_pRec && h.m_id ? at<Process*>(h.m_pRec,8) : nullptr;
    return obj && obj->field_8c==h.m_id;
}

// @func 0x001be3d0 sym=_ZN11Unk_1495080D2Ev


// @func 0x001be3e0 sym=_ZN11Unk_1495080D0Ev
Unk_1495080::~Unk_1495080() {}
