// TU 744, 0x0752aa0..0x07534b7, 11 functions.
// No source path string. Module inferred from neighbouring camera TUs.
#include "unk/camera-recon.h"
using namespace Unk_Cam;
struct Unk_PivotInfo : Unk_CameraStartInfo {
    bool explicitFrame;
    U32 id;
    Unk_PivotInfo() : explicitFrame(false),id(0) {}
};
static_assert(__builtin_offsetof(Unk_PivotInfo,explicitFrame)==0x51,"pivot start flag");
class CameraControlPivot : public CameraControl {
public:
    ~CameraControlPivot();
    Unk_CameraBlend vf_188(const Unk_CameraStartInfo&) override;
    bool vf_190(const Unk_CameraStartInfo&) override;
    Unk_CameraLocation vf_1b8(const Unk_CameraLocation&) override;
    void sub_0752c30(Process*,const BoundFrame&);
    EntitySpawner* sub_0752c80(BoundFrame*,Unk_CameraSettings*,const Unk_PivotInfo*);
    Unk_CameraSettings settings;
    BoundFrame frame;
    Unk_Camera1f4 additive;
};
static_assert(sizeof(CameraControlPivot)==0x2a0,"factory size");

// @func 0x00752aa0 sym=_ZL30CameraControlPivot_TypeFactoryPvS_
__attribute__((used)) static void* CameraControlPivot_TypeFactory(void*,void* mem)
{
    if (!mem) mem=operator new(0x2a0);
    return new(mem) CameraControlPivot;
}

// @func 0x00752af0
void sub_0752af0(Unk_PivotInfo* out,BoundFrame* frame)
{
    new(out) Unk_PivotInfo;
    out->explicitFrame=true;
    out->m_loc=frame->GetLocatorWs();
    out->field_50=true;
    if (auto* body=at<RigidBodyHandle>(frame,8).ToBody())
        if (auto* p=sub_0a6c2d0(body)) out->id=at<U32>(p,0xa8);
}

// @func 0x00752bb0
bool sub_0752bb0(const Unk_PivotInfo* info,BoundFrame* frame)
{
    if (!info->explicitFrame || !info->field_50) return false;
    frame->SetLocatorWs(info->m_loc);
    if (info->id) {
        if (auto* p=sub_07eaa10(info->id)) frame->sub_0a7c150(Unk_Binding(getBody(p)));
    }
    return true;
}

// @func 0x00752c30
void CameraControlPivot::sub_0752c30(Process* p,const BoundFrame& value)
{
    // Q14: Resolve both handle fields before updating the camera pivot.
    auto* record = p ? p->m_pHandle : nullptr;
    U32 id = p ? p->field_8c : 0;
    field_d0.m_pRec = record;
    field_d0.m_id = id;
    frame=value;
    field_e8.m_all|=8;
}

// @func 0x00752c80
EntitySpawner* CameraControlPivot::sub_0752c80(BoundFrame* out,Unk_CameraSettings* cfg,const Unk_PivotInfo* info)
{
    *cfg=*(const Unk_CameraSettings*)LookupPointer(0x2b933c87);
    auto* s=sub_07a0730(g_1524a70.field_48,info->m_spawnerId);
    sub_07429b0(cfg,s);
    if (info->explicitFrame) sub_0752bb0(info,out);
    else {
        RigidBody* body=nullptr;
        if (s && sub_0796160(s)) body=getBody(sub_0796160(s));
        *out=BoundFrame(cfg->m_loc,Unk_Binding(body));
    }
    return s;
}

// @func 0x00752de0
Unk_CameraBlend CameraControlPivot::vf_188(const Unk_CameraStartInfo& info)
{
    auto result=sub_0742b10(info);
    BoundFrame out;
    sub_0752c80(&out,&settings,(const Unk_PivotInfo*)&info);
    sub_0752c30(resolve(info.m_hTarget),out);
    return result;
}

// @func 0x00752ef0
bool CameraControlPivot::vf_190(const Unk_CameraStartInfo& info)
{
    if (!CameraControl::vf_190(info)) return false;
    BoundFrame out;
    Unk_CameraSettings temp;
    sub_0752c80(&out,&temp,(const Unk_PivotInfo*)&info);
    auto a=out.GetLocatorWs().m_pos;
    auto d=a.m-frame.GetLocatorWs().m_pos.m;
    return _mm_movemask_ps(UnkV_Dot3(d,d)+_mm_set1_ps(-0.0001f))!=0;
}

// @func 0x00752fc0
Unk_CameraLocation CameraControlPivot::vf_1b8(const Unk_CameraLocation& prev)
{
    if (!resolve(field_d0)) return prev;
    auto pos=frame.GetLocatorWs().m_pos;
    auto* p=field_d0.m_pRec->m_pProcess;
    if (g_177157c|g_177157b) CheckProcessAccessConflict(p);
    if (g_177157d) RecordProcessAccess(p,"",0,"");
    __builtin_ia32_lfence();
    p->field_46=1;
    __builtin_ia32_sfence();
    auto point=targetPoint(p);
    auto aim=point.m+UnkQ_Rotate(settings.m_loc.m_rot.m,settings.field_30.m);
    auto q=sub_0c6e230(norm3(aim-pos.m,Y()),Y(),true);
    Locator loc(pos.m,q.m);
    auto result=additive.sub_0750310(m_screenIndex,loc,1,true);
    return Unk_CameraLocation(result,settings.m_fov);
}

// @func 0x00753350 sym=_ZN18CameraControlPivotD2Ev
// @func 0x00753360 sym=_ZN18CameraControlPivotD0Ev
CameraControlPivot::~CameraControlPivot() {}

static const char kName[]="CameraControlPivot";
extern Unk_TypeRecord g_163a2c8;

// @func 0x00753380 sym=_GLOBAL__sub_I_tu_0744.cpp
static void registerType()
{
    auto id=StringToStringId(kName,true);
    auto parent=StringToStringId("CameraControl",true);
    sub_0beb8e0(&g_163a2c8,(void*)kName,id,CameraControlPivot_TypeFactory,0x10000,parent);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_163a2c8,g_1520448);
}
static struct Unk_Init744 { Unk_Init744() { registerType(); } } s_init744;
Unk_PivotInfo g_163a360;
Unk_CameraConfig g_163a3c0("kCameraPivot",kName,&g_163a360,0x60,Unk_CameraKind(2,0),Unk_CameraPriority(2));
