// TU 332, 0x0286c20..0x028744f, 16 functions. No source path string.
// game/camera inferred from neighbouring units. Reconstructed by gplead.
#include "unk/camera.h"


#include "unk/game-object.h"
inline void* operator new(size_t,void* p) noexcept { return p; }
Process* sub_03aded0(Process*);
void sub_03919c0(void*,BoundFrame*,float*);
Unk_Vec4 sub_0c6e230(const Unk_Vec4&,const Unk_Vec4&,bool);
extern U32 g_1588828;
extern Unk_TypeRecord g_1588830,g_1588958;

struct Unk_NetDeathStart : Unk_CameraStartInfo { Unk_CameraHandle focus; };
static_assert(__builtin_offsetof(Unk_NetDeathStart,focus)==0x58,"second target");
class CameraControlNetDeath : public CameraControl {
    Unk_CameraHandle focus;
public:
    ~CameraControlNetDeath() override;
    Unk_CameraBlend vf_188(const Unk_CameraStartInfo&) override;
    bool vf_190(const Unk_CameraStartInfo&) override;
    Unk_CameraLocation vf_198(const Unk_CameraLocation&) override;
    Unk_CameraLocation vf_1b8(const Unk_CameraLocation&) override;
};
class CameraControlNetFollow : public CameraControl {
    U8 pad_1d0[16];
public:
    ~CameraControlNetFollow() override;
    Unk_CameraBlend vf_188(const Unk_CameraStartInfo&) override;
    Unk_CameraLocation vf_1b8(const Unk_CameraLocation&) override;
};
static_assert(sizeof(CameraControlNetDeath)==0x1e0 && sizeof(CameraControlNetFollow)==0x1e0,"factory sizes");


// @func 0x00286c20
void* CameraControlNetDeath_TypeFactory(void*,void* p) {
    if (!p) p=::operator new(0x1e0);
    return new(p) CameraControlNetDeath;
}

// @func 0x00286c70
Unk_CameraBlend CameraControlNetDeath::vf_188(const Unk_CameraStartInfo& info) {
    sub_0742b10(info);
    auto target=Unk_ProcessFromHandle(info.m_hTarget);
    // Q14: Load both handle fields before storing either one.
    auto record = target ? target->m_pHandle : nullptr;
    auto processId = target ? target->field_8c : 0;
    field_d0.m_pRec = record;
    field_d0.m_id = processId;
    field_e8.b3=1;
    auto& h=static_cast<const Unk_NetDeathStart&>(info).focus;
    focus.m_id=h.m_id;
    focus.m_pRec=h.m_pRec;
    Unk_CameraBlend blend;
    blend.m_time.m_value=300;
    blend.m_curve=2;
    return blend;
}

// @func 0x00286d70
Unk_CameraLocation CameraControlNetDeath::vf_198(const Unk_CameraLocation& input) {
    Locator loc=input.m_loc;
    if (auto t=Unk_ProcessFromHandle(focus)) {
        auto get=(*(Locator(***)(Process*,U32))t)[0x258/8];
        auto delta=get(t,0x0fb430ff).m_pos.m-loc.m_pos.m;
        auto dir=UnkV_NormalizeOr(delta,UnkV_Dot3(delta,delta),_mm_setr_ps(0,0,1,0));
        loc.m_rot=sub_0c6e230(dir,_mm_setr_ps(0,1,0,0),true);
    }
    return Unk_CameraLocation(loc);
}

// @func 0x00286ef0
Unk_CameraLocation CameraControlNetDeath::vf_1b8(const Unk_CameraLocation& in) {
    return Unk_CameraLocation(in.m_loc);
}

// @func 0x00286f30
bool CameraControlNetDeath::vf_190(const Unk_CameraStartInfo& info) {
    return CameraControl::vf_190(info);
}

// @func 0x00286f40
void* CameraControlNetFollow_TypeFactory(void*,void* p) {
    if (!p) p=::operator new(0x1e0);
    return new(p) CameraControlNetFollow;
}

// @func 0x00286f80
Unk_CameraBlend CameraControlNetFollow::vf_188(const Unk_CameraStartInfo& info) {
    auto t=Unk_ProcessFromHandle(info.m_hTarget);
    // Q14: Load both handle fields before storing either one.
    auto record = t ? t->m_pHandle : nullptr;
    auto processId = t ? t->field_8c : 0;
    field_d0.m_pRec = record;
    field_d0.m_id = processId;
    Unk_CameraBlend blend;
    blend.m_time.m_value=150;
    blend.m_curve=2;
    return blend;
}

// @func 0x00287050
Unk_CameraLocation CameraControlNetFollow::vf_1b8(const Unk_CameraLocation& in) {
    float fov=in.GetFov();
    BoundFrame frame(in.m_loc,Unk_Binding());
    auto t=sub_03aded0(Unk_ProcessFromHandle(field_d0));
    if (t) sub_03919c0((U8*)t+0x1030,&frame,&fov);
    return Unk_CameraLocation(frame.GetLocatorWs(),fov);
}

// @func 0x00287170 sym=_ZN21CameraControlNetDeathD2Ev
// @func 0x00287180 sym=_ZN21CameraControlNetDeathD0Ev
CameraControlNetDeath::~CameraControlNetDeath() {}

// @func 0x002871a0 sym=_ZN13CameraControl6vf_1a8ERK18Unk_CameraLocation
// @func 0x002871b0 sym=_ZN13CameraControl6vf_1d0Ev
// @func 0x002871c0 sym=_ZN13CameraControl6vf_200Ev

// @func 0x002871d0 sym=_ZN22CameraControlNetFollowD2Ev
// @func 0x002871e0 sym=_ZN22CameraControlNetFollowD0Ev
CameraControlNetFollow::~CameraControlNetFollow() {}

static const char kDeath[]="CameraControlNetDeath",kFollow[]="CameraControlNetFollow";

// @func 0x00287200 sym=_GLOBAL__sub_I_tu_0332.cpp
static struct Unk_Init332 {
    Unk_Init332() {
        g_1588828=0;
        auto id=StringToStringId(kDeath,true);
        sub_0beb8e0(&g_1588830,(void*)kDeath,id,CameraControlNetDeath_TypeFactory,
                    0x10000,StringToStringId("CameraControl",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1588830,g_1520448);
    }
} s_init332;
Unk_NetDeathStart g_15888c0;
Unk_CameraConfig g_1588930("kCameraNetDeath",kDeath,&g_15888c0,0x70,Unk_CameraKind(5,0),Unk_CameraPriority(2));
static struct Unk_Init332Follow {
    Unk_Init332Follow() {
        auto id=StringToStringId(kFollow,true);
        sub_0beb8e0(&g_1588958,(void*)kFollow,id,CameraControlNetFollow_TypeFactory,
                    0x10000,StringToStringId("CameraControl",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1588958,g_1520448);
    }
} s_init332Follow;
Unk_CameraStartInfo g_15889f0;
Unk_CameraConfig g_1588a50("kCameraNetFollow",kFollow,&g_15889f0,0x60,Unk_CameraKind(5,0),Unk_CameraPriority(2));
