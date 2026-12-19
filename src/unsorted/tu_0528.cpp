// TU 528, 0x51dc30..0x51e38b, 30 functions. No source path.
// Between bow-aim-control.cpp and player-move-scripted.cpp. Class and state
// names from registration at 0x51e2e0. Tables 0x14bccb8 and 0x14bd468.
#include "unk/player-tu0528.h"

Unk_TypeRecord g_15f5060;
Unk_StateRecord g_15f50f0;

// Instantiating the derived class emits these inherited virtual functions.
// Use the original implementations already present in unk/game-weapon.h.
// @func 0x0051e0a0 sym=_ZN17ProcessWeaponBase6vf_1e8Ev
// @func 0x0051e0b0 sym=_ZN17ProcessWeaponBase6vf_308Ev
// @func 0x0051e0c0 sym=_ZN17ProcessWeaponBase6vf_310Ev
// @func 0x0051e0d0 sym=_ZN17ProcessWeaponBase6vf_480Em
// @func 0x0051e0e0 sym=_ZN13ProcessWeapon6vf_6b8Ev
// @func 0x0051e0f0 sym=_ZN17ProcessWeaponBase6vf_6c0Ev
// @func 0x0051e150 sym=_ZN17ProcessWeaponBase6vf_730Etj
// @func 0x0051e160 sym=_ZN17ProcessWeaponBase6vf_740Ev
// @func 0x0051e170 sym=_ZN17ProcessWeaponBase6vf_748Ev
// @func 0x0051e180 sym=_ZN17ProcessWeaponBase6vf_750Ev
// @func 0x0051e190 sym=_ZN17ProcessWeaponBase6vf_760Ev
// @func 0x0051e1d0 sym=_ZN13ProcessWeapon6vf_778Ev
// @func 0x0051e1e0 sym=_ZN13ProcessWeapon6vf_780Ef

class ProcessMountedWeapon : public ProcessWeapon {
public:
    class Active : public ProcessWeapon::Active {
    public:
        ~Active() override;
        void OnEvent(Unk_Event*) override;
        void Update() override;
    };
    ~ProcessMountedWeapon() override;
    void vf_58() override;
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    void vf_378(U64) override;
    bool vf_6e8() override;
    bool vf_708() override;
    bool vf_718() override;
    void GetLocators(Locator*);
    Unk_AttachSystem* attachments() {return (Unk_AttachSystem*)sub_07e05f0(this);}
    Unk_AttachIndex indices[2]={0xff,0xff};   // attach slots, passed by value to GetLocator [V movzx byte]
};
static_assert(sizeof(ProcessMountedWeapon)==0x9c0,"factory allocation");
static_assert(offsetof(ProcessMountedWeapon,indices)==0x9bc,"locator indices");

// @func 0x0051dc30
void* sub_051dc30(void*,void* memory)
{
    if(!memory) memory=operator new(0x9c0);
    return new(memory) ProcessMountedWeapon;
}

// @func 0x0051de50
Process* sub_051de50(void* data)
{
    Unk_SpawnInfo_14ed1f0 info(0x4882e508,g_1769bb0.field_f8);
    info.field_28=data;
    return sub_0a80bb0(&info,nullptr);
}

// @func 0x0051dec0
I32 ProcessMountedWeapon::vf_60(Unk_ProcessSpawnInfo* info)
{
    I32 result=ProcessWeapon::vf_60(info);
    return result<0?0:result;
}

// @func 0x0051dee0
void ProcessMountedWeapon::vf_378(U64 arg)
{
    auto* data=(U8*)((Unk_ProcessSpawnInfo*)arg)->field_28;
    sub_0a04e30(attachments(),2);
    auto* sys=attachments();
    Unk_AttachPointSpec a(0x5b9ec3a8,0,*(Locator*)(data+0xc0));
    sub_0a05200(sys,&a);
    sys=attachments();
    Unk_AttachPointSpec b(0x2b4b863b,0,*(Locator*)(data+0xe0));
    sub_0a05200(sys,&b);
    sub_0a053b0(attachments(),indices,0x5b9ec3a8);
    sub_0a053b0(attachments(),indices+1,0x2b4b863b);
}

// @func 0x0051dfb0
void ProcessMountedWeapon::GetLocators(Locator* out)
{
    out[0]=GetLocator(attachments(),indices[0]);
    out[1]=GetLocator(attachments(),indices[1]);
}

// @func 0x0051e030
Unk_ProcessStateObj* sub_051e030(const Unk_StateRecord* record,void*)
{
    auto* state=new ProcessMountedWeapon::Active;
    state->m_pRecord=record;
    return state;
}

// @func 0x0051e060
void ProcessMountedWeapon::vf_58() {sub_0a802a0(this,&g_15f50f0);}

// @func 0x0051e070 sym=_ZN20ProcessMountedWeaponD1Ev
// @func 0x0051e080 sym=_ZN20ProcessMountedWeaponD0Ev
ProcessMountedWeapon::~ProcessMountedWeapon() {}

// @func 0x0051e100
bool ProcessMountedWeapon::vf_6e8() {return sub_06c17c0(this) && m_fireStart!=0;}

// @func 0x0051e130
bool ProcessMountedWeapon::vf_708() {return true;}

// @func 0x0051e140
bool ProcessMountedWeapon::vf_718() {return (m_flags>>7)&1;}

// @func 0x0051e1f0 sym=_ZN20ProcessMountedWeapon6ActiveD1Ev
// @func 0x0051e200 sym=_ZN20ProcessMountedWeapon6ActiveD0Ev
ProcessMountedWeapon::Active::~Active() {}

// @func 0x0051e220
void ProcessMountedWeapon::Active::OnEvent(Unk_Event* event)
{
    if(event->m_message!=0x94c04a82)
        return NdAttachableObject::Active::OnEvent(event);
    auto* owner=(ProcessMountedWeapon*)m_pOwner;
    auto* param=event->m_numParams>0?event->m_params:&g_17697c0;
    owner->GetLocators((Locator*)Unk_AsBoxed(param)->GetPointer());
}

// @func 0x0051e2d0
void ProcessMountedWeapon::Active::Update() {ProcessWeapon::Active::Update();}

// @func 0x0051e2e0
void sub_051e2e0()
{
    const char* name="ProcessMountedWeapon";
    U32 id=StringToStringId(name,true);
    U32 parent=StringToStringId("ProcessWeapon",true);
    sub_0beb8e0(&g_15f5060,(void*)name,id,sub_051dc30,0x10000,parent);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_15f5060,g_1520448);
    sub_001b9a0(&g_15f50f0,name,"Active",sub_051e030,StringToStringId("Active",true),6);
}
