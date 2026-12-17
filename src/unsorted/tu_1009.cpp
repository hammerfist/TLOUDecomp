// TU 1009, 0x0982ef0..0x098360e, 9 functions.
// No source path string. Module inferred from neighbouring camera TUs.
#include "unk/camera-recon.h"
using namespace Unk_Cam;
extern U8 g_1a85e50[];
void sub_093a840();

struct Unk_CutsceneInfo : Unk_CameraStartInfo {
    U32 pad;
    Unk_ProcessHandle source;
    Unk_CutsceneInfo() { source.m_pRec=nullptr; source.m_id=0; }
};
class CameraControlCutscene : public CameraControl {
public:
    ~CameraControlCutscene();
    Unk_CameraBlend vf_188(const Unk_CameraStartInfo&) override;
    bool vf_190(const Unk_CameraStartInfo&) override;
    void vf_1b0() override;
    Unk_CameraLocation vf_1b8(const Unk_CameraLocation&) override;
    void* sub_0982f60();

    Unk_ProcessHandle source;
    float previous;
    Unk_CameraLocation last;
    CameraControlCutscene() { source.m_pRec=nullptr; source.m_id=0; }
};
static_assert(sizeof(CameraControlCutscene)==0x240,"cutscene camera");
static_assert(__builtin_offsetof(Unk_CutsceneInfo,source)==0x58,"source handle");

// @func 0x00982ef0
Unk_CameraBlend CameraControlCutscene::vf_188(const Unk_CameraStartInfo& info)
{
    auto& h=at<Unk_ProcessHandle>(&info,0x58);
    source.m_id=h.m_id;
    source.m_pRec=h.m_pRec;
    previous=-1;
    field_e8.m_all|=2;
    return sub_0742b10(info);
}

// @func 0x00982f30
bool CameraControlCutscene::vf_190(const Unk_CameraStartInfo& info)
{
    auto& h=at<Unk_ProcessHandle>(&info,0x58);
    // Q14: if/return true gives the original's "mov al,1 ... je" tail [V 0x982f4e].
    if (field_c8==info.m_spawnerId && source.m_pRec==h.m_pRec && source.m_id==h.m_id)
        return true;
    return false;
}

// @func 0x00982f60
void* CameraControlCutscene::sub_0982f60()
{
    auto* p=Unk_ProcessFromHandle(source);
    return p?at<void*>(p,0x140):nullptr;
}

// @func 0x00982ff0
Unk_CameraLocation CameraControlCutscene::vf_1b8(const Unk_CameraLocation&)
{
    auto* p=sub_0982f60();
    if (p) {
        if (!sub_0749f90(sub_0748060(0)) && fl(p,0x3c)<0.5f) {
            static const int in[]={0x2c,0x30,0x34,0x38,0x44,0x48,0x40,0x28};
            static const int out[]={0xe24,0xe28,0xe58,0xe5c,0xe18,0xe20,0xe1c,0xe14};
            for (int i=0;i<8;++i) {
                I32 duration=0;
                sub_0bca690(0x309b71da,&fl(g_1a85e50,out[i]),&fl(p,in[i]),230,&duration,1);
            }
        }
        last=Unk_CameraLocation(*(Locator*)p,fl(p,0x20));
    }
    return last;
}

// @func 0x00983330
void CameraControlCutscene::vf_1b0()
{
    auto* p=sub_0982f60();
    if (!p) return;
    if (previous<0) previous=fl(p,0x24);
    if (fabsf(fl(p,0x24)-previous)>0.3f) {
        sub_093a840();
        sub_0749f00(sub_0748060(m_screenIndex));
    }
    previous=fl(p,0x24);
}

// @func 0x00983440 sym=_ZL33CameraControlCutscene_TypeFactoryPvS_
__attribute__((used)) static void* CameraControlCutscene_TypeFactory(void*,void* mem)
{
    if (!mem) mem=operator new(0x240);
    return new(mem) CameraControlCutscene;
}

// @func 0x009834a0 sym=_ZN21CameraControlCutsceneD2Ev
// @func 0x009834b0 sym=_ZN21CameraControlCutsceneD0Ev
CameraControlCutscene::~CameraControlCutscene() {}

static const char kName[]="CameraControlCutscene";
extern Unk_TypeRecord g_16e4438;

// @func 0x009834d0 sym=_GLOBAL__sub_I_tu_1009.cpp
static void registerType()
{
    auto id=StringToStringId(kName,true);
    auto parent=StringToStringId("CameraControl",true);
    sub_0beb8e0(&g_16e4438,(void*)kName,id,CameraControlCutscene_TypeFactory,0x10000,parent);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_16e4438,g_1520448);
}
static struct Unk_Init1009 { Unk_Init1009() { registerType(); } } s_init1009;
Unk_CutsceneInfo g_16e44d0;
Unk_CameraConfig g_16e4540("kCameraCutscene",kName,&g_16e44d0,0x70,Unk_CameraKind(5,0xfffffff),Unk_CameraPriority(2));
