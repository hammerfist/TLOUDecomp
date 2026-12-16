// TU 31, SimpleBeam. Type and Active state registration at 0x38b80.
// Slot types and private fields inferred from the image. Owner lead.
#include "unk/game-object.h"
#include "unk/camera.h"
#include "unk/ndlib-util.h"
#include "unk/anim-layer.h"
#include "unk/corelib-memory.h"
inline void* operator new(size_t,void* p) noexcept {return p;}
void* sub_07dea90(Process*);
I32 sub_07e00e0(Process*,StringId32);
void** sub_0b7ad50(void*,U32);
Unk_TypeRecord g_1568b28;
Unk_StateRecord g_1568bb8;
template<class T> static T& field(void* p,int offset) { return *(T*)((U8*)p+offset); }
class SimpleBeam : public NdSimpleObject {
public:
    class Active : public NdSimpleObject::Active {
    public:
        ~Active() override;
        void Update() override;
        static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord*,void*);
    };
    ~SimpleBeam() override;
    void vf_78(Unk_Event*) override;
    void vf_58() override;
    Unk_ParticleRef particle;
    I32 joint;
    U8 pad[0x1c];
};
static_assert(offsetof(SimpleBeam,particle)==0x410 && sizeof(SimpleBeam)==0x440,"factory layout");

// @func 0x00038270
void* sub_0038270(void*,void* mem)
{
    if (!mem) mem=operator new(0x440);
    auto p=new(mem) SimpleBeam;
    p->particle.m_p=nullptr;
    p->particle.m_gen=0;
    p->joint=-1;
    return p;
}

// @func 0x000382f0
void SimpleBeam::vf_78(Unk_Event* event)
{
    switch (event->m_message) {
    case 0xa712d760: {
        U64 handle=(event->m_numParams>0?event->m_params[0]:g_17697c0).m_value;
        void** pParticle=nullptr;
        U32 gen=0;
        if (handle) {
            pParticle=sub_0b7ad50(g_16970f0+0x9a8,U32(handle));
            gen=U32(handle>>32);
        }
        particle.m_p=pParticle;
        particle.m_gen=gen;
        sub_08ce1a0(g_16970f0,&particle,0x64e7249e,0.f);
        break;
    }
    case 0x2357e55d:
        if (sub_07dea90(this)) {
            auto& param=event->m_numParams>0?event->m_params[0]:g_17697c0;
            joint=sub_07e00e0(this,U32(param.m_value));
        }
        break;
    }
    NdDrawableObject::vf_78(event);
}

// @func 0x000383d0
Unk_ProcessStateObj* SimpleBeam::Active::StateFactory(const Unk_StateRecord* record,void*)
{
    auto s=new Active;
    s->m_pRecord=record;
    return s;
}

// @func 0x00038400
void SimpleBeam::vf_58() { sub_0a802a0(this,&g_1568bb8); }

// @func 0x00038410 sym=_ZN10SimpleBeamD2Ev


// @func 0x00038420 sym=_ZN10SimpleBeamD0Ev
SimpleBeam::~SimpleBeam() {}

// Leaf virtual methods emitted in this TU. Empty slots are single ret instructions.

// @func 0x00038440
bool sub_0038440(void* p) { return (field<U8>(p,0x147) & 0x10) != 0; }

// @func 0x00038450
U32 sub_0038450(void*) { return 0; }

// @func 0x00038460
Locator sub_0038460(void*) { return Locator(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1)); }

// @func 0x00038480
void sub_0038480(void*) {  }

// @func 0x00038490
void sub_0038490(void*) {  }

// @func 0x000384a0
U32 sub_00384a0(void*) { return 0; }

// @func 0x000384b0
bool sub_00384b0(void*) { return true; }

// @func 0x000384c0
bool sub_00384c0(void*) { return true; }

// @func 0x000384d0
bool sub_00384d0(void* p) { return (field<U8>(p,0x147) & 0x4) != 0; }

// @func 0x000384e0
bool sub_00384e0(void*) { return true; }

// @func 0x000384f0
U32 sub_00384f0(void*) { return 0; }

// @func 0x00038500
U32 sub_0038500(void*) { return 0x2a; }

// @func 0x00038510
void sub_0038510(void*) {  }

// @func 0x00038520
void sub_0038520(void*) {  }

// @func 0x00038530
void sub_0038530(void*) {  }

// @func 0x00038540
void sub_0038540(void*) {  }

// @func 0x00038550
U32 sub_0038550(void*) { return 0; }

// @func 0x00038560
U32 sub_0038560(void*) { return 0; }

// @func 0x00038570
U32 sub_0038570(void*) { return 0; }

// @func 0x00038580
U32 sub_0038580(void*) { return 0; }

// @func 0x00038590
U32 sub_0038590(void*) { return 0; }

// @func 0x000385a0
void sub_00385a0(void* p, void* value) { field<void*>(sub_07dea90((Process*)p),0x170)=value; }

// @func 0x000385c0
void* sub_00385c0(void* p) { auto obj=(Process*)p; return sub_07dea90(obj) ? field<void*>(sub_07dea90(obj),0x170) : nullptr; }

// @func 0x000385f0
void* sub_00385f0(void* p) { auto obj=(NdGameObject*)p; return sub_07dcab0(obj) ? field<void*>(sub_07dcab0(obj),0x170) : nullptr; }

// @func 0x00038620
U32 sub_0038620(void*) { return 0; }

// @func 0x00038630
U32 sub_0038630(void*) { return 0; }

// @func 0x00038640
bool sub_0038640(void*) { return true; }

// @func 0x00038650
void sub_0038650(void*) {  }

// @func 0x00038660
U32 sub_0038660(void*) { return 0; }

// @func 0x00038670
bool sub_0038670(void* p) { return (field<U8>(p,0x2f1) & 0x1) != 0; }

// @func 0x00038680
U32 sub_0038680(void*) { return 0; }

// @func 0x00038690
U32 sub_0038690(void*) { return 0; }

// @func 0x000386a0
U32 sub_00386a0(void*) { return 0; }

// @func 0x000386b0
U32 sub_00386b0(void*) { return 0; }

// @func 0x000386c0
void sub_00386c0(void* p) { field<U8>(p,0x147)|=8; }

// @func 0x000386d0
void sub_00386d0(void* p) { field<U8>(p,0x147)&=~8; }

// @func 0x000386e0
bool sub_00386e0(void* p) { return (field<U8>(p,0x147) & 0x1) != 0; }

// @func 0x000386f0
void* sub_00386f0(void* p) { return field<void*>(p,0x2c0); }

// @func 0x00038700
bool sub_0038700(void*) { return true; }

// @func 0x00038710
U32 sub_0038710(void*) { return 0; }

// @func 0x00038720
bool sub_0038720(void*) { return true; }

// @func 0x00038730
void sub_0038730(void*) {  }

// @func 0x00038740
U32 sub_0038740(void*) { return 0; }

// @func 0x00038750
U32 sub_0038750(void* p) { return field<U32>(p,0x408); }

// @func 0x00038760
U32 sub_0038760(void*) { return 0xffffffff; }

// @func 0x00038770
void sub_0038770(void*) {  }

// @func 0x00038780
void sub_0038780(void*) {  }

// @func 0x00038790
U32 sub_0038790(void*) { return 0; }

// @func 0x000387a0
U32 sub_00387a0(void*) { return 0x1; }

// @func 0x000387b0
U32 sub_00387b0(void*) { return 0; }

// @func 0x000387c0
U32 sub_00387c0(void* p) { return field<U32>(p,0x404); }

// @func 0x000387d0
void sub_00387d0(void*) {  }

// @func 0x000387e0
void sub_00387e0(void*) {  }

// @func 0x000387f0
void sub_00387f0(void*) {  }

// @func 0x00038800
void sub_0038800(void*) {  }

// @func 0x00038810
void sub_0038810(void*) {  }

// @func 0x00038820
void sub_0038820(void*) {  }

// @func 0x00038830
U32 sub_0038830(void*) { return 0; }

// @func 0x00038840
U32 sub_0038840(void*) { return 0; }

// @func 0x00038850
U32 sub_0038850(void*) { return 0; }

// @func 0x00038860
U32 sub_0038860(void*) { return 0; }

// @func 0x00038870
U32 sub_0038870(void*) { return 0; }

// @func 0x00038880
U32 sub_0038880(void*) { return 0; }

// @func 0x00038890
U32 sub_0038890(void*) { return 0; }

// @func 0x000388a0
U32 sub_00388a0(void*) { return 0; }

// @func 0x000388b0
void sub_00388b0(void*) {  }

// @func 0x000388c0
void sub_00388c0(void*) {  }

// @func 0x000388d0
void sub_00388d0(void*) {  }

// @func 0x000388e0
U32 sub_00388e0(void*) { return 0; }

// @func 0x000388f0
float sub_00388f0(void*) { return -1.f; }

// @func 0x00038900
bool sub_0038900(void*) { return true; }

// @func 0x00038910
bool sub_0038910(void*) { return true; }

// @func 0x00038920
float sub_0038920(void*) { return 0.f; }

// @func 0x00038930
void sub_0038930(void* p, U32 value) { field<U32>(p,0x408)=value; }

// @func 0x00038940
void sub_0038940(void* p, U32 value) { field<U32>(p,0x404)=value; }

// @func 0x00038950 sym=_ZN10SimpleBeam6ActiveD2Ev


// @func 0x00038960 sym=_ZN10SimpleBeam6ActiveD0Ev
SimpleBeam::Active::~Active() {}

// @func 0x00038980
void SimpleBeam::Active::Update()
{
    auto p=(SimpleBeam*)m_pOwner;
    if (p->joint==-1 || !p->particle.m_p || !p->particle.m_gen) return;
    auto data=sub_07dea90(p);
    if (!data) return;
    auto pose=sub_09f6a80((Unk_AnimDataSub28*)((U8*)data+0x28),U32(p->joint));
    auto axis=[](__m128 q){
        auto v=UnkQ_Rotate(q,_mm_setr_ps(0,0,1,0));
        return v*UnkV_RsqrtNR(UnkV_Dot3(v,v));
    };
    auto alignment=UnkV_Dot3(axis(pose[1].m),axis(g_172db10[0].m_loc.m_rot.m));
    sub_08ce1a0(g_16970f0,&p->particle,0x64e7249e,-_mm_cvtss_f32(alignment));
}

// @func 0x00038b80
void sub_0038b80()
{
    const char* name="SimpleBeam";
    auto id=StringToStringId(name,true);
    auto parent=StringToStringId("NdSimpleObject",true);
    sub_0beb8e0(&g_1568b28,(void*)name,id,sub_0038270,0x10000,parent);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1568b28,g_1520448);
    sub_001b9a0(&g_1568bb8,name,"Active",SimpleBeam::Active::StateFactory,StringToStringId("Active",true),6);
}
