struct Unk_DMenuItem;
// TU 39. ProcessLightEdit and parent from type record at 0x3fb30. Private layout inferred. Owner lead.
#include "unk/game-object.h"
#include "unk/corelib-memory.h"
#include "unk/ndlib-util.h"
#include "unk/anim-layer.h"
inline void* operator new(size_t,void* p) noexcept {return p;}
Unk_TypeRecord g_1569050;
Unk_StateRecord g_15690e0;
#include "unk/camera.h"
#include "unk/startup.h"
#include "unk/ndlib-io.h"
#include "unk/render.h"
#include <stdio.h>
extern Unk_CameraConfig g_162cfd0;
extern U8 g_1569038;
Unk_ProcessHandle g_1569040;
Unk_Vec4 sub_0c6e230(const Unk_Vec4&,const Unk_Vec4&,bool);
struct Unk_Light39 {
    U8 pad[16];
    float pos[4],direction[3],angle;
    U8 tail[32];
};
static Unk_Light39& light39(int i) { return ((Unk_Light39*)&g_1a88070)[i]; }
class ProcessLightEdit : public Process {
public:
    ~ProcessLightEdit() override;
    class Active : public Unk_ProcessStateObj {
    public:
        ~Active() override;
        static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord*,void*);
        Unk_ProcessHandle camera;
        void Enter() override;
        void Exit() override;
        void Update() override;
    };
    void vf_58() override;
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    void vf_78(Unk_Event*) override;
    U32 vf_80() override;
    I32 index;
    U8 pad_cc[0x14];
};
static_assert(sizeof(Process)==0xc8,"light index at +0xc8");
static_assert(sizeof(ProcessLightEdit)==0xe0,"factory allocation");

// @func 0x0003f500
void* sub_003f500(void*,void* mem)
{
    if (!mem) mem=operator new(0xe0);
    return new(mem) ProcessLightEdit;
}

// @func 0x0003f6e0 sym=_ZN16ProcessLightEditD2Ev


// @func 0x0003f6f0 sym=_ZN16ProcessLightEditD0Ev
ProcessLightEdit::~ProcessLightEdit() {}


// @func 0x0003f550
Unk_ProcessStateObj* ProcessLightEdit::Active::StateFactory(const Unk_StateRecord* record,void*)
{
    auto s=new Active;
    s->camera.m_pRec=nullptr;
    s->camera.m_id=0;  // The factory leaves the trailing padding alone.
    s->m_pRecord=record;
    return s;
}

// @func 0x0003f770 sym=_ZN16ProcessLightEdit6ActiveD2Ev


// @func 0x0003f780 sym=_ZN16ProcessLightEdit6ActiveD0Ev
ProcessLightEdit::Active::~Active() {}


// @func 0x0003f590
void ProcessLightEdit::vf_58() { sub_0a802a0(this,&g_15690e0); }

// @func 0x0003f540
U32 ProcessLightEdit::vf_80() { return 0x28; }

// @func 0x0003f5a0
bool sub_003f5a0(Unk_DMenuItem* item,I32 msg)
{
    I64 key=*(I64*)((U8*)item+0x50);
    Unk_BoxedValue answer,args[4]={};
    sub_0a71ca0(&answer,nullptr,0,0x5075eff,g_1569040.m_pRec,g_1569040.m_id,
                args,args+1,args+2,args+3);
    I32 current=answer.m_type?I32(answer.m_value):-1;
    if (msg==4) {
        if (key==current) {
            sub_0a7f5c0(g_1569040.m_pRec,g_1569040.m_id);
            current=-1;
        } else {
            Unk_SpawnInfo_14ed1f0 info(U32(0xd50f33ff));
            info.field_28=&key;
            sub_0a80bb0(&info,nullptr);
            current=I32(key);
        }
    }
    return key==current;
}

// @func 0x0003f710
I32 ProcessLightEdit::vf_60(Unk_ProcessSpawnInfo* info)
{
    ((U8*)this)[0x42]&=~2;
    index=*(I32*)info->field_28;
    g_1569040.m_pRec=m_pHandle;   // only the record and id are stored; +0x0c is left as it was
    g_1569040.m_id=field_8c;
    return 0;
}

// @func 0x0003f750
void ProcessLightEdit::vf_78(Unk_Event* event)
{
    if (*(U32*)event==0x5075eff) {
        *(I32*)&event->m_response.m_value=index;
        event->m_response.m_type=2;
    }
}

// @func 0x0003f7a0
void ProcessLightEdit::Active::Enter()
{
    auto& light=light39(((ProcessLightEdit*)m_pOwner)->index);
    const float* d=light.direction;
    const float* p=light.pos;
    Locator pose;
    pose.m_pos.m=_mm_setr_ps(p[0],p[1],p[2],p[1]);
    pose.m_rot=sub_0c6e230(Unk_Vec4(_mm_setr_ps(d[0],d[1],d[2],d[1])),Unk_Vec4(_mm_setr_ps(0,1,0,0)),true);
    sub_074a110(sub_0748060(0),&pose,true);
    const Unk_CameraConfig* config=&g_162cfd0;
    Unk_CameraBlend blend;
    blend.m_curve=2;
    auto c=(Process*)sub_0749c20(sub_0748060(0),&config,&blend,nullptr);
    camera={c?c->m_pHandle:nullptr,c?c->field_8c:0,0};
}

// @func 0x0003f8c0
void ProcessLightEdit::Active::Exit()
{
    if (auto c=(CameraControl*)Unk_ProcessFromHandle(camera.m_pRec,camera.m_id)) {
        Unk_ProcessFrames frames;
        frames.m_value=0;
        c->vf_1c8(frames,2);
    }
}

// @func 0x0003f960
void ProcessLightEdit::Active::Update()
{
    sub_0a44aa0((Unk_Joypad*)((U8*)g_156a480+0xe50),true,4);
    auto self=(ProcessLightEdit*)m_pOwner;
    if (g_1569038) {
        char label[80];
        for (int i=0;i<3;++i)
            if (self->index!=i) sprintf(label,"Light %d: Angle = %0.4f",i,light39(i).angle);
    }
    auto& light=light39(self->index);
    auto view=(const float*)g_172db10;
    for (int i=0;i<3;++i) light.pos[i]=view[i];
    float x=view[4],y=view[5],z=view[6],w=view[7];
    float dx=2*(x*z+w*y),dy=2*(y*z-w*x),dz=1-2*(x*x+y*y);
    // Rotate away from the pole by 0.1 degrees [V 0x3faf0].
    const float c=0.99999845f,s=0.0017453282f;
    if (dz<1.0f) {
        light.direction[0]=dx*c-dy*s;
        light.direction[1]=dx*s+dy*c;
        light.direction[2]=dz;
    } else {
        light.direction[0]=dx*c-dz*s;
        light.direction[1]=dy;
        light.direction[2]=dx*s+dz*c;
    }
}


// @func 0x0003fb30
void sub_003fb30()
{
    g_1569040.m_pRec=nullptr;
    g_1569040.m_id=0;
    const char* name="ProcessLightEdit";
    auto id=StringToStringId(name,true);
    auto parent=StringToStringId("Process",true);
    sub_0beb8e0(&g_1569050,(void*)name,id,sub_003f500,0x10000,parent);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1569050,g_1520448);
    sub_001b9a0(&g_15690e0,name,"Active",ProcessLightEdit::Active::StateFactory,StringToStringId("Active",true),6);
}
