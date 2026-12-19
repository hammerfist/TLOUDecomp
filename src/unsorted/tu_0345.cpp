// TU 345, 0x02b7270..0x02b80c1, 21 functions. No source path string.
// game/camera inferred from neighbouring units. Reconstructed by gplead.
#include "unk/camera.h"


#include "unk/game-object.h"
#include "unk/anim-layer.h"
#include "unk/ndphys.h"
#include "unk/ndlib-util.h"
inline void* operator new(size_t,void* p) noexcept { return p; }
void sub_0c84610(U32);
void sub_0c84640(const char*,...);
void sub_0286010(void*,Process*);
extern Unk_TypeRecord g_158adb0;

class CameraControlAnimatedAdjusted : public CameraControlAnimated {
public:
    BoundFrame focal;
    U8 valid;
    Locator last;
    bool hasLast;
    U8 pad_6f1[31];
    float scale;
    Unk_CameraHandle ignored[3],source;
    U8 index;
    Locator field_760;
    Unk_Vec4 field_780,field_790;
    U32 field_7a0;
    float field_7a4;
    bool field_7a8;
    alignas(16) U8 job[0xd0];
    CameraControlAnimatedAdjusted() : index(255) {
        field_760.m_pos=_mm_setzero_ps();
        field_760.m_rot=_mm_setr_ps(0,0,0,1);
        field_780=_mm_setzero_ps();
        field_790=_mm_setzero_ps();
        field_7a0=0;
        field_7a4=1;
        field_7a8=true;
        sub_0936f00((Unk_CastJob*)job);
        field_7a0=0;
    }
    ~CameraControlAnimatedAdjusted() override;
    Unk_CameraBlend vf_188(const Unk_CameraStartInfo&) override;
    bool vf_190(const Unk_CameraStartInfo&) override;
    void vf_1a8(const Unk_CameraLocation&) override;
    void vf_1b0() override;
    Unk_CameraLocation vf_1b8(const Unk_CameraLocation&) override;
    void vf_260(const Unk_CameraAnimFrame&) override;
    void vf_78(Unk_Event*) override;
    void sub_02b7570();
    void sub_02b7690(const BoundFrame&);
    void sub_02b76b0(Process*,U8);
    void sub_02b7780();
    void sub_02b7790(Process*);
    void sub_02b77c0(Process*);
    void sub_02b77f0(Process*);
};
static_assert(sizeof(CameraControlAnimatedAdjusted)==0x880,"factory size");
static_assert(__builtin_offsetof(CameraControlAnimatedAdjusted,source)==0x748,"attach source");
static inline void setTarget(Unk_CameraHandle& h,Process* obj) {
    // Q14: both words are chosen first and stored once [V 0x2b76b0: xor eax; mov ecx, 0; test].
    decltype(h.m_pRec) rec=nullptr;
    U32 id=0;
    if (obj) {
        rec=obj->m_pHandle;
        id=obj->field_8c;
    }
    h.m_pRec=rec;
    h.m_id=id;
}

// @func 0x002b7270
void* CameraControlAnimatedAdjusted_TypeFactory(void*,void* p) {
    if (!p) p=::operator new(0x880);
    return new(p) CameraControlAnimatedAdjusted;
}

// @func 0x002b73a0
Unk_CameraBlend CameraControlAnimatedAdjusted::vf_188(const Unk_CameraStartInfo& info) {
    focal=BoundFrame();
    valid = false;
    hasLast = false;
    scale=1;
    return CameraControlAnimated::vf_188(info);
}

// @func 0x002b7420
bool CameraControlAnimatedAdjusted::vf_190(const Unk_CameraStartInfo& info) {
    return CameraControlAnimated::vf_190(info);
}

// @func 0x002b7430
void CameraControlAnimatedAdjusted::vf_1a8(const Unk_CameraLocation&) {
    if (!m_frame.field_c9) {
        sub_0c84610(2);
        sub_0c84640("No animated focal point for player collision!\n");
    }
}

// @func 0x002b7460
Unk_CameraLocation sub_02b7460(void*,const Unk_CameraLocation& input) { return input; }

// @func 0x002b74a0
Unk_CameraLocation CameraControlAnimatedAdjusted::vf_1b8(const Unk_CameraLocation& loc) {
    auto result=CameraControlAnimated::vf_1b8(loc);
    last=result.m_loc;
    hasLast=true;
    return result;
}

// @func 0x002b7520
void CameraControlAnimatedAdjusted::vf_260(const Unk_CameraAnimFrame& frame) {
    CameraControlAnimated::vf_260(frame);
    sub_02b7570();
    if (valid) {
        m_frame.field_c9=true;
        m_frame.m_frame1=focal;
    }
}

// @func 0x002b7570
void CameraControlAnimatedAdjusted::sub_02b7570() {
    auto p=Unk_ProcessFromHandleNoMark(source.m_pRec,source.m_id);
    if (!p) return;
    auto sys=(Unk_AttachSystem*)sub_07e3df0((NdGameObject*)p);
    if (!sys || !sub_0a054f0(sys,index)) return;
    BoundFrame frame(*(BoundFrame*)((U8*)p+0xd0));
    frame.sub_0a7c000(GetLocator(sys,index).m_pos);
    valid=true;
    focal=frame;
}

// @func 0x002b7690
void CameraControlAnimatedAdjusted::sub_02b7690(const BoundFrame& frame) { valid=true; focal=frame; }

// @func 0x002b76b0
void CameraControlAnimatedAdjusted::sub_02b76b0(Process* p,U8 i) { setTarget(source,p); index=i; }

// @func 0x002b76e0
void CameraControlAnimatedAdjusted::vf_1b0() {
    CameraControlAnimated::vf_1b0();
    sub_0286010(&field_760,Unk_ProcessFromHandleNoMark(source.m_pRec,source.m_id));
}

// @func 0x002b7780
void CameraControlAnimatedAdjusted::sub_02b7780() { field_7a8=false; }

// @func 0x002b7790
void CameraControlAnimatedAdjusted::sub_02b7790(Process* p) { setTarget(ignored[0],p); }

// @func 0x002b77c0
void CameraControlAnimatedAdjusted::sub_02b77c0(Process* p) { setTarget(ignored[1],p); }

// @func 0x002b77f0
void CameraControlAnimatedAdjusted::sub_02b77f0(Process* p) { setTarget(ignored[2],p); }

// @func 0x002b7820
void CameraControlAnimatedAdjusted::vf_78(Unk_Event* event) {
    if (event->m_message!=0xf29e6405) return Process::vf_78(event);
    auto param=event->m_numParams>0 ? event->m_params : &g_17697c0;
    auto obj=Unk_AsBoxed(param)->GetPointer();
    if (!obj) return;
    bool accept=true;
    for (auto& h:ignored) {
        if (obj==Unk_ProcessFromHandle(h)) { accept=false; break; }
    }
    // Only the low byte of the payload is meaningful for this boolean response.
    *(bool*)&event->m_response.m_value=accept;
    event->m_response.m_type=1;
}

// @func 0x002b7a50 sym=_ZN29CameraControlAnimatedAdjustedD2Ev
// @func 0x002b7a90 sym=_ZN29CameraControlAnimatedAdjustedD0Ev
CameraControlAnimatedAdjusted::~CameraControlAnimatedAdjusted() {
    sub_0927c10((Unk_CastJob*)job);
}

// @func 0x002b7ad0 sym=_ZN21CameraControlAnimated6vf_1e8Ev
// Inlined virtual in camera.h.

// @func 0x002b7ae0
Unk_CameraAnimSourceList::Unk_CameraAnimSourceList() {
    for (auto& s:m_sources) {
        s.m_pRec=nullptr;
        s.m_pid=0;
        s.m_instanceId=0;
        s.field_1c=0;
        s.field_2c=0;
        s.field_18=false;
        s.field_20=true;
        s.field_28=-1;
    }
    m_numAnimations=0;
    field_304=false;
}
static const char kAdjusted[]="CameraControlAnimatedAdjusted";

// @func 0x002b7f70 sym=_GLOBAL__sub_I_tu_0345.cpp
static struct Unk_Init345 {
    Unk_Init345() {
        auto id=StringToStringId(kAdjusted,true);
        sub_0beb8e0(&g_158adb0,(void*)kAdjusted,id,CameraControlAnimatedAdjusted_TypeFactory,
                    0x10000,StringToStringId("CameraControlAnimated",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_158adb0,g_1520448);
    }
} s_init345;
Unk_CameraAnimatedStartInfo g_158ae40;
Unk_CameraConfig g_158aeb0("kCameraAnimatedAdjusted",kAdjusted,&g_158ae40,0x70,Unk_CameraKind(3,0),Unk_CameraPriority(2));
