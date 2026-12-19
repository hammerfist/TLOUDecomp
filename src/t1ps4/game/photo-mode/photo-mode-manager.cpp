// t1ps4/src/game/photo-mode/photo-mode-manager.cpp
// TU 370, 0x02f0180..0x02f5d1a, 130 pending functions. Reconstructed by pending9.
// INFERRED field roles, external prototypes and class layouts unless noted.
#include "unk/photo-mode-private.h"

// Photo-mode manager. Controller names and order from the initializer at
// 0x2f5a10. Vtables kept explicit to preserve the inherited FSM slots.
static const char file370[]="c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/photo-mode/photo-mode-manager.cpp";
alignas(16) U8 g_158bf10[0x200];
static U32 g_158bed8;
static U64 g_158bee0;
static U32 g_158bee8[5];
// The nine control-mode state descriptors are separate external objects, 0x18 apart: the
// original reaches each through its own relaxed GOT load [V 0x2f3e00, 0x2f0983].
Unk_FsmStateDesc g_158c110, g_158c128, g_158c140, g_158c158, g_158c170, g_158c188, g_158c1a0, g_158c1b8, g_158c1d0;
static Unk_ScriptNativeRecord g_158c1e8,g_158c200;
static Unk_Fsm_14f2948& machine370(void* p) { return at<Unk_Fsm_14f2948>(p,8); }
static I32 tick370() { return at<I32>(g_1524a70.field_18,0x1c0); }
static void* config370() { return (void*)LookupPointer(0x9353ed16); }
static bool go370(void* p,Unk_FsmStateDesc& desc) { return machine370(p).SetupNextState(&desc,nullptr,0); }

// @func 0x002f0180
void sub_02f0180(void* p) {
    at<void**>(p,0)=vt_14a5578+2;
    machine370(p).Unk_Fsm_14f2948::~Unk_Fsm_14f2948();
}

// @func 0x002f4910
void sub_02f4910(Unk_Fsm_14f2948* f) { f->Unk_Fsm_14f2948::~Unk_Fsm_14f2948(); }

// @func 0x002f4920
void sub_02f4920(Unk_Fsm_14f2948* f) { sub_02f4910(f); operator delete(f); }
static Unk_FsmState* newState370(const Unk_FsmStateDesc* desc,void** vt) {
    auto state=(Unk_FsmState*)operator new(32);
    at<I32>(state,24)=0;
    at<void**>(state,0)=vt+2;
    state->field_10=desc;
    return state;
}

// @func 0x002f4970
void sub_02f4970(Unk_FsmState* state) {
    RECON_ASSERT(state->m_owner,"pSelf","../../shared/src\\ndlib/util/finite-state-machine.h","LatchStartTime",0x61);
    at<I32>(state,24)=tick370();
}

// Camera: factory, state request, destructor pair, empty Enter and label.

// @func 0x002f42e0
Unk_FsmState* sub_02f42e0(const Unk_FsmStateDesc* desc,void*) { return newState370(desc,vt_14a55e8); }

// @func 0x002f3de0
bool sub_02f3de0(void* p) { return go370(p,g_158c110); }

// @func 0x002f4940
void sub_02f4940(Unk_FsmState*) {}

// @func 0x002f4950
void sub_02f4950(Unk_FsmState* state) { operator delete(state); }

// @func 0x002f4960
void sub_02f4960(Unk_FsmState*) {}

// @func 0x002f4ae0
const char* sub_02f4ae0(Unk_FsmState*) { return "Camera"; }

// Fov: factory, state request, destructor pair, empty Enter and label.

// @func 0x002f4320
Unk_FsmState* sub_02f4320(const Unk_FsmStateDesc* desc,void*) { return newState370(desc,vt_14a5638); }

// @func 0x002f3e00
bool sub_02f3e00(void* p) { return go370(p,g_158c128); }

// @func 0x002f4af0
void sub_02f4af0(Unk_FsmState*) {}

// @func 0x002f4b00
void sub_02f4b00(Unk_FsmState* state) { operator delete(state); }

// @func 0x002f4b10
void sub_02f4b10(Unk_FsmState*) {}

// @func 0x002f4c60
const char* sub_02f4c60(Unk_FsmState*) { return "FOV"; }

// Dof: factory, state request, destructor pair, empty Enter and label.

// @func 0x002f4430
Unk_FsmState* sub_02f4430(const Unk_FsmStateDesc* desc,void*) { return newState370(desc,vt_14a5688); }

// @func 0x002f3e20
bool sub_02f3e20(void* p) { return go370(p,g_158c140); }

// @func 0x002f4c70
void sub_02f4c70(Unk_FsmState*) {}

// @func 0x002f4c80
void sub_02f4c80(Unk_FsmState* state) { operator delete(state); }

// @func 0x002f4c90
void sub_02f4c90(Unk_FsmState*) {}

// @func 0x002f4ef0
const char* sub_02f4ef0(Unk_FsmState*) { return "DOF"; }

// Lut: factory, state request, destructor pair, empty Enter and label.

// @func 0x002f4470
Unk_FsmState* sub_02f4470(const Unk_FsmStateDesc* desc,void*) { return newState370(desc,vt_14a56d8); }

// @func 0x002f3e40
bool sub_02f3e40(void* p) { return go370(p,g_158c158); }

// @func 0x002f4f00
void sub_02f4f00(Unk_FsmState*) {}

// @func 0x002f4f10
void sub_02f4f10(Unk_FsmState* state) { operator delete(state); }

// @func 0x002f4f20
void sub_02f4f20(Unk_FsmState*) {}

// @func 0x002f50d0
const char* sub_02f50d0(Unk_FsmState*) { return "LUT"; }

// Frame: factory, state request, destructor pair, empty Enter and label.

// @func 0x002f4590
Unk_FsmState* sub_02f4590(const Unk_FsmStateDesc* desc,void*) { return newState370(desc,vt_14a5728); }

// @func 0x002f3e60
bool sub_02f3e60(void* p) { return go370(p,g_158c170); }

// @func 0x002f50e0
void sub_02f50e0(Unk_FsmState*) {}

// @func 0x002f50f0
void sub_02f50f0(Unk_FsmState* state) { operator delete(state); }

// @func 0x002f5100
void sub_02f5100(Unk_FsmState*) {}

// @func 0x002f5380
const char* sub_02f5380(Unk_FsmState*) { return "Frame"; }

// Vignette: factory, state request, destructor pair, empty Enter and label.

// @func 0x002f4680
Unk_FsmState* sub_02f4680(const Unk_FsmStateDesc* desc,void*) { return newState370(desc,vt_14a5778); }

// @func 0x002f3e80
bool sub_02f3e80(void* p) { return go370(p,g_158c188); }

// @func 0x002f5390
void sub_02f5390(Unk_FsmState*) {}

// @func 0x002f53a0
void sub_02f53a0(Unk_FsmState* state) { operator delete(state); }

// @func 0x002f53b0
void sub_02f53b0(Unk_FsmState*) {}

// @func 0x002f5610
const char* sub_02f5610(Unk_FsmState*) { return "Vignette"; }

// FilmGrain: factory, state request, destructor pair, empty Enter and label.

// @func 0x002f46c0
Unk_FsmState* sub_02f46c0(const Unk_FsmStateDesc* desc,void*) { return newState370(desc,vt_14a57c8); }

// @func 0x002f3ea0
bool sub_02f3ea0(void* p) { return go370(p,g_158c1a0); }

// @func 0x002f5620
void sub_02f5620(Unk_FsmState*) {}

// @func 0x002f5630
void sub_02f5630(Unk_FsmState* state) { operator delete(state); }

// @func 0x002f5640
void sub_02f5640(Unk_FsmState*) {}

// @func 0x002f5770
const char* sub_02f5770(Unk_FsmState*) { return "FilmGrain"; }

// Exposure: factory, state request, destructor pair, empty Enter and label.

// @func 0x002f4700
Unk_FsmState* sub_02f4700(const Unk_FsmStateDesc* desc,void*) { return newState370(desc,vt_14a5818); }

// @func 0x002f3ec0
bool sub_02f3ec0(void* p) { return go370(p,g_158c1b8); }

// @func 0x002f5780
void sub_02f5780(Unk_FsmState*) {}

// @func 0x002f5790
void sub_02f5790(Unk_FsmState* state) { operator delete(state); }

// @func 0x002f57a0
void sub_02f57a0(Unk_FsmState*) {}

// @func 0x002f58f0
const char* sub_02f58f0(Unk_FsmState*) { return "Exposure"; }

// HideCharacter: factory, state request, destructor pair, empty Enter and label.

// @func 0x002f4790
Unk_FsmState* sub_02f4790(const Unk_FsmStateDesc* desc,void*) { return newState370(desc,vt_14a5868); }

// @func 0x002f3ee0
bool sub_02f3ee0(void* p) { return go370(p,g_158c1d0); }

// @func 0x002f5900
void sub_02f5900(Unk_FsmState*) {}

// @func 0x002f5910
void sub_02f5910(Unk_FsmState* state) { operator delete(state); }

// @func 0x002f5920
void sub_02f5920(Unk_FsmState*) {}

// @func 0x002f5a00
const char* sub_02f5a00(Unk_FsmState*) { return "HideCharacter"; }

// @func 0x002f0960
void sub_02f0960(void* p) {
    auto& mode=at<U32>(p,0x78);
    switch (mode) {
    case 0: go370(p,g_158c110); break;
    case 1: go370(p,g_158c128); break;
    case 2: go370(p,g_158c140); break;
    case 3: go370(p,g_158c158); break;
    case 4: go370(p,g_158c170); break;
    case 5: go370(p,g_158c188); break;
    case 6: go370(p,g_158c1a0); break;
    case 7: go370(p,g_158c1b8); break;
    case 8: go370(p,g_158c1d0); break;
    default:
        RECON_ASSERTF(false,"false",file370,"GoCurrentControlMode",0x370,"PhotoModeManager: Invalid control mode!");
        mode=0;
        go370(p,g_158c110);
        break;
    }
}

// @func 0x002f48f0
bool sub_02f48f0(void* p) {
    at<U32>(p,0x78)=0;
    return go370(p,g_158c110);
}

// @func 0x002f48e0
U32 sub_02f48e0(void*) { return 32; }

// @func 0x002f0300
void sub_02f0300(void* p) {
    at<void**>(p,0)=vt_14a5578+2;
    new((U8*)p+8) Unk_Fsm_14f2948;
    at<void**>(p,8)=vt_14a55c0+2;
    at<U32>(p,0x68)=0x100;
    at<U32>(p,0x6c)=0;
    at<U32>(p,0x74)=0;
    at<U8>(p,0xd8)=0;
    at<Unk_CameraConfig*>(p,0xe8)=&g_16378d0;
    at<Unk_ProcessHandleRec*>(p,0xf0)=nullptr;
    at<U32>(p,0xf8)=0;
    at<U8>(p,0x111)=0;
    memset((U8*)p+0x160,0,17);
    memset((U8*)p+0x114,0,16);
    memset((U8*)p+0x140,0,24);
    memset((U8*)p+0x1a0,0,48);
    for (int i=0x90;i<=0xa4;i+=4) at<U32>(p,i)=0xc0000000;
    at<U8>(p,0x70)=0;
    at<U64>(p,0xd0)=0;
    at<U8>(p,0xde)=0;
    at<U32>(p,0xda)=0;
}

// @func 0x002f47d0
Unk_ScriptValue sub_02f47d0(int,Unk_ScriptValue*,const void*) {
    U8 enabled=1;
    I32 duration=60;
    g_158bf10[0x70]=1;
    sub_0bca420(0x0f12048d,g_158bf10+0x70,&enabled,0xe7,&duration,1.f);
    return {};
}

// @func 0x002f3f30
void sub_02f3f30(void* p,float value) {
    at<float>(p,0x140)=value;
    I32 duration=0;   // Q14: declared after the store, which places its zeroing just before the call
    sub_0bca690(0xcadda697,&at<float>(p,0x140),&value,0x66,&duration,1.f);
}

// @func 0x002f4820
Unk_ScriptValue sub_02f4820(int argc,Unk_ScriptValue* argv,const void* self) {
    ScriptArgIterator args(argc,argv,self,1);
    float value=args.NextFloat(0,g_1520714);
    if (value>0) sub_02f3f30(g_158bf10,value);
    return {};
}

// @func 0x002f5a10
void sub_02f5a10() {
    g_158bed8=0;
    g_158bee0=0x4000000;
    sub_02f0300(g_158bf10);
    __cxa_atexit(sub_02f0180,g_158bf10,g_1520448);
    g_158bee8[0]=0xcb004d6e;
    g_158bee8[1]=g_158bee8[2]=0xc9f7799b;
    g_158bee8[3]=0xbdc16188;
    g_158bee8[4]=0xcf934c46;
    sub_00e9700(&g_158c110,sub_02f42e0,"Camera",3);
    sub_00e9700(&g_158c128,sub_02f4320,"Fov",3);
    sub_00e9700(&g_158c140,sub_02f4430,"Dof",3);
    sub_00e9700(&g_158c158,sub_02f4470,"Lut",3);
    sub_00e9700(&g_158c170,sub_02f4590,"Frame",3);
    sub_00e9700(&g_158c188,sub_02f4680,"Vignette",3);
    sub_00e9700(&g_158c1a0,sub_02f46c0,"FilmGrain",3);
    sub_00e9700(&g_158c1b8,sub_02f4700,"Exposure",3);
    sub_00e9700(&g_158c1d0,sub_02f4790,"HideCharacter",3);
    Unk_ScriptNativeFn fixed=sub_02f47d0,clip=sub_02f4820;
    sub_0bc3b70(&g_158c1e8,&fixed,StringToStringId("photo-mode-use-fixed-vis-pos",true));
    sub_0bc3b70(&g_158c200,&clip,StringToStringId("photo-mode-clip-to-ceiling",true));
}

struct Slider370 { float value,target,initial,velocity; };
static float clamp370(float x,float low,float high) { return (x<high?x:high)>low?(x<high?x:high):low; }

// @func 0x002f01a0
void sub_02f01a0(void* p) {
    auto& slider=*(Slider370*)p;
    slider.value=slider.target=slider.initial;
    slider.velocity=0;
}

// @func 0x002f01b0
void sub_02f01b0(void* p,float value) {
    auto& slider=*(Slider370*)p;
    slider.value=slider.target=slider.initial=value;
    slider.velocity=0;
}

// @func 0x002f01d0
void sub_02f01d0(void* p,void* clock,float rate,float low,float high) {
    auto& slider=*(Slider370*)p;
    // Clamped with packed min / max of splats [V 0x2f01d5..0x2f01f0].
    __m128 hi=_mm_set1_ps(high),lo=_mm_set1_ps(low);
    __m128 value=_mm_set1_ps(slider.target+rate*at<float>(clock,24));
    slider.target=_mm_cvtss_f32(_mm_max_ps(_mm_min_ps(value,hi),lo));
}
static void smooth370(Slider370& s,float dt,float target,float speed) {
    float x=dt*speed;
    float decay=1.f/(1.f+x+x*(x*.48f)+x*(x*(x*.235f)));
    float delta=s.value-target;
    float step=dt*(s.velocity+delta*speed);
    s.velocity=decay*(s.velocity-step*speed);
    s.value=target+decay*(delta+step);
}

// @func 0x002f0200
void sub_02f0200(void* p,void* clock,float speed) {
    auto& slider=*(Slider370*)p;
    smooth370(slider,at<float>(clock,24),slider.target,speed);
}

// @func 0x002f0280
void sub_02f0280(void* p,void* clock,float target,float speed) {
    smooth370(*(Slider370*)p,at<float>(clock,24),target,speed);
}

// @func 0x002f07e0
void sub_02f07e0(void* p,U8 enabled,bool primary) {
    if (primary) memset((U8*)p+0x7c,enabled,9);
    else memset((U8*)p+0x85,enabled,9);
}

// @func 0x002f0810
void sub_02f0810(void* p) { at<U32>(p,0x158)=0; }

// @func 0x002f0820
void sub_02f0820(void* p) { at<U32>(p,0x1d0)=0; at<float>(p,0x1e4)=1; }

// @func 0x002f0840
void sub_02f0840(void* p) { at<U32>(p,0x18c)=0; at<U8>(p,0x190)=0; }

// @func 0x002f0860
void sub_02f0860(void* p) {
    auto cfg=config370();
    float low=at<float>(cfg,0xd10);
    at<float>(p,0x194)=(at<float>(p,0x198)-low)/(at<float>(cfg,0xd14)-low);
    at<U8>(p,0x19c)=0;
}

// @func 0x002f08b0
void sub_02f08b0(void* p) { sub_02f01b0((U8*)p+0x148,at<float>(g_172db10,48)); }

// @func 0x002f08e0
void sub_02f08e0(void* p) {
    auto cfg=config370();
    for (int i=0;i<2;++i) {
        auto range=(float*)((U8*)cfg+0xd50+i*12);
        at<float>(p,0x1f0+4*i)=(range[0]-range[1])/(range[2]-range[1]);
    }
}

// @func 0x002f0a80
void sub_02f0a80(void*) {}

// @func 0x002f0a90
void* sub_02f0a90() { return (U8*)g_1524a70.field_18+0x1b0; }

// @func 0x002f0ab0
void* sub_02f0ab0() { return (U8*)g_1524a70.field_18+0x1470; }

// @func 0x002f0ad0
bool sub_02f0ad0(void* p,float seconds) {
    return tick370()-at<I32>(p,0x90)<=I32(seconds*300.f);
}

// @func 0x002f0b00
bool sub_02f0b00(void* p,U32 mode,bool force) {
    return mode<9 && (force || !at<U8>(p,0x1f8)) && at<U8>(p,0x7c+mode) && at<U8>(p,0x85+mode);
}

// @func 0x002f0b40
bool sub_02f0b40(void* p) { return !at<U8>(p,0x1f8); }

// @func 0x002f0b50
void sub_02f0b50(void* p,U32 mode,bool enabled,bool primary) {
    if (mode<9) {
        if (primary) ((U8*)p+0x7c)[mode]=enabled;
        else ((U8*)p+0x85)[mode]=enabled;
    }
}

// @func 0x002f0b70
void sub_02f0b70(void* p,float v) { at<float>(p,0x1b8)=v; at<I32>(p,0xa4)=tick370(); }

// @func 0x002f0b90
float sub_02f0b90(void* p) { return at<float>(p,0x1c0); }

// @func 0x002f0ba0
bool sub_02f0ba0(void* p) { return at<U32>(p,0x74) || at<U8>(p,0x68); }

// @func 0x002f48c0
bool sub_02f48c0(void* p) { return sub_02f0ba0(p) && at<U8>(p,0xd8); }

// @func 0x002f0bb0
void sub_02f0bb0(void* p) {
    auto& h=at<Unk_ProcessHandle>(p,0xf0);
    if (h.m_pRec && h.m_id && h.m_pRec->m_pProcess && h.m_pRec->m_pProcess->field_8c==h.m_id) return;
    Unk_CameraStartInfo info;
    at<float>(&info,0x54)=-1;
    at<U8>(&info,0x58)=1;
    info.m_kind=0x5ffffffd;
    auto mgr=sub_0748060(0);
    auto cfg=at<const Unk_CameraConfig*>(p,0xe8);
    Unk_CameraBlend blend;
    auto cam=(Process*)sub_0749c20(mgr,&cfg,&blend,&info);
    // Q14: build the handle in a local, then copy it into the slot [V 0x2f0c6f..0x2f0c8a].
    Unk_ProcessHandle camHandle;
    camHandle.m_pRec=cam?cam->m_pHandle:nullptr;
    camHandle.m_id=cam?cam->field_8c:0;
    h=camHandle;
}

// @func 0x002f0ca0
void sub_02f0ca0(void* p) {
    auto h=at<Unk_ProcessHandle>(p,0xf0);
    if (auto cam=Unk_ProcessFromHandle(h.m_pRec,h.m_id)) {
        // Only the time word is written [V 0x2f0d2d], after the slot is loaded.
        auto setBlend=(*(void(***)(void*,const Unk_ProcessFrames*,int))cam)[0x1c8/8];
        Unk_ProcessFrames time;
        time.m_value=0;
        setBlend(cam,&time,2);
    }
}

// @func 0x002f0d40
bool sub_02f0d40(void* p) { return !vf<bool>(p,16) && at<U8>(p,0x7c) && at<U8>(p,0x85); }

// @func 0x002f3f00
bool sub_02f3f00(void* p) { return at<U8>(p,0xda) && (at<U8>(p,0xdb) || at<U8>(p,0x70)); }

// @func 0x002f3f80
bool sub_02f3f80(void* p,Unk_Vec4* plane) {
    auto player=GetPlayer(0);
    float y=at<float>(p,0x6c);
    if (!(y>0)) y=at<float>(p,0x140);
    if (y==0) y=at<float>(p,0x144);
    if (!player || !(y>.001f) || !at<U8>(p,0xd8)) return false;
    auto pos=at<BoundFrame>(player,0xd0).GetLocatorWs().m_pos;
    plane->m=_mm_setr_ps(0,-1,0,((float*)&pos)[1]+y);
    return true;
}

// @func 0x002f4070
U32 sub_02f4070(void*) { return ~0u; }

// @func 0x002f4080
void sub_02f4080(U8* p,const Unk_Vec4& pos) {
    at<I32>(p,0xa0)=tick370();
    at<Unk_Vec4>(p,0x130)=pos;
}

// @func 0x002f40b0
bool sub_02f40b0(void*,Unk_Vec4*) { return false; }

// @func 0x002f40c0
void sub_02f40c0(void* p,const I32* delta) {
    const int offsets[]={0x90,0x94,0xa4,0x98,0x9c,0xa0};
    for (int off:offsets) if (at<U32>(p,off)!=0xc0000000) at<U32>(p,off)+=*delta;
}
void sub_02f2000(void*,I32);

// @func 0x002f4140
void sub_02f4140(void* p,I32 mode) {
    sub_02f2000(p,1);
    for (int i=0x90;i<=0xa4;i+=4) at<U32>(p,i)=0xc0000000;
    if (mode!=1) {
        sub_02f0840(p);
        sub_02f0820(p);
        sub_02f08b0(p);
        sub_02f0810(p);
        sub_02f08e0(p);
        sub_02f0860(p);
        at<U32>(p,0xe0)=0;
    }
}

// @func 0x002f4290
Unk_Vec4* sub_02f4290(Unk_Vec4* out,void* p,const Unk_Vec4& fallback) {
    *out=vf<bool>(p,8,.5f)?at<Unk_Vec4>(p,0xb0):fallback;
    return out;
}

// @func 0x002f44b0
void* sub_02f44b0(void* p) {
    return at<U32>(p,0x184)-2u<3?(U8*)p+0x160:nullptr;
}


// @func 0x002f0430
void sub_02f0430(void* p) {
    U32 bytes=sub_0c7d010(0x78);
    if (!bytes) bytes=1;
    Unk_AllocContext context={5};
    void* memory=sub_0c811e0(bytes,&context);
    AllocatorHeap heap;
    heap.sub_0c7ec20(memory,bytes);
    PushAllocator((Unk_Allocator*)&heap,"",0,"");
    U32 size=vf<U32>(p,0x28);
    machine370(p).InitRaw(p,size<32?32:size,0);
    auto cfg=config370();
    at<U32>(p,0x78)=0;
    memset((U8*)p+0x7c,1,18);
    at<float>(p,0x100)=1;
    memset((U8*)p+0x104,0,14);
    at<U64>(p,0xd0)=0;
    at<U64>(p,0x140)=0;
    at<U8>(p,0xde)=0;
    at<U32>(p,0xda)=0;
    sub_0bcbaa0(&at<float>(p,0x140),&at<float>(p,0x140));
    U8 disabled=0;
    at<U8>(p,0x70)=0;
    sub_0bcb980(&at<U8>(p,0x70),&disabled);
    sub_02f01a0((U8*)p+0x114);
    at<U8>(p,0xd9)=1;
    at<U32>(p,0xe0)=0;
    at<Unk_Vec4>(p,0xb0).m=_mm_setzero_ps();
    at<Unk_Vec4>(p,0xc0).m=_mm_setr_ps(0,0,0,1);
    sub_02f0810(p);
    memset((U8*)p+0x180,0,12);
    memset((U8*)p+0x1d0,0,16);
    at<U32>(p,0x1e8)=at<U32>(p,0x1e4)=0;
    sub_02f0840(p);
    at<U8>(p,0x19c)=0;
    at<float>(p,0x198)=.5f;
    sub_02f0860(p);
    sub_02f08b0(p);
    memset((U8*)p+0x1a0,0,16);
    sub_02f01b0((U8*)p+0x1b0,at<float>(cfg,0xeb0));
    sub_02f01b0((U8*)p+0x1c0,at<float>(cfg,0xeb4));
    at<U16>(p,0x19d)=0;
    at<U8>(p,0x1ec)=0;
    sub_02f08e0(p);
    at<Unk_CameraConfig*>(p,0xe8)=&g_158a780;
    for (int i=0x90;i<=0xa4;i+=4) at<U32>(p,i)=0xc0000000;
    at<U32>(p,0x78)=0;
    sub_02f0960(p);
    PopAllocator();
}
struct Axis370 {
    float x,y,rest[6];
    explicit Axis370(Unk_Joypad* pad) { sub_07534c0(this,pad); }
    float dominant() const { return fabsf(y)<fabsf(x)?-x:y; }
    float length2() const { return x*x+y*y; }
};
static Unk_Joypad* pad370() { return (Unk_Joypad*)sub_02f0ab0(); }
static Unk_Joypad* altPad370() { return (Unk_Joypad*)((U8*)g_156a480+0x830); }
static bool pressed370(Unk_Joypad* pad,U32 id) { return sub_0a44b40(pad,id,false); }
static bool reset370(Unk_Joypad* pad) { return pressed370(pad,0x24dc5f68); }
static bool free370() { return !at<U32>(g_1524a70.field_20,32); }
static int cycle370(Unk_Joypad* pad) {
    if (pressed370(pad,0x8bb01e6f)) return -1;
    return pressed370(pad,0x2ac6eb47)?1:0;
}
static float delta370() { return at<float>(g_1524a70.field_18,0x1c8); }
static bool adjust370(float& amount,Unk_Joypad* pad,float speed) {
    if (pressed370(pad,0xfe6e6c4b)) {
        amount+=float(at<I32>(g_1524a70.field_18,0x1cc))/-300.f*speed;
        if (amount<0) amount=0;
    } else if (pressed370(pad,0xeb20a69)) {
        amount+=float(at<I32>(g_1524a70.field_18,0x1cc))/300.f*speed;
        if (amount>1) amount=1;
    } else return false;
    return true;
}

// @func 0x002f49d0
bool sub_02f49d0(Unk_FsmState* s) {
    auto p=s->m_owner;
    if (!sub_02f0b00(p,0,false)) return true;
    auto cfg=config370();
    if (free370()) {
        auto pad=pad370();
        float input=pressed370(pad,0x93978a7)?-1.f:pressed370(pad,0x71faef59)?1.f:0.f;
        sub_02f01d0((U8*)p+0x114,sub_02f0a90(),input*at<float>(cfg,0xe74),at<float>(cfg,0xe7c),at<float>(cfg,0xe80));
        if (reset370(pad)) at<float>(p,0x118)=0;
    }
    return true;
}

// @func 0x002f4b20
bool sub_02f4b20(Unk_FsmState* s) {
    auto p=s->m_owner;
    if (sub_02f0b40(p)) {
        auto pad=pad370();
        Axis370 axis(pad);
        auto cfg=config370();
        float hi=sub_02f0b00(p,0,false)?at<float>(cfg,0xe90):at<float>(p,0x150);
        sub_02f01d0((U8*)p+0x148,sub_02f0a90(),axis.dominant()*at<float>(cfg,0xe84),at<float>(cfg,0xe8c),hi);
        if (reset370(pad)) sub_02f01a0((U8*)p+0x148);
        sub_0c84610(2);
        sub_0c84640("PhotoMode: FOV: %.2f degrees\n",at<float>(p,0x148));
    }
    return true;
}

// @func 0x002f4ca0
bool sub_02f4ca0(Unk_FsmState* s) {
    auto p=s->m_owner;
    if (!sub_02f0b40(p)) return true;
    auto cfg=config370();
    auto range=(void*)LookupPointer(0x5eb35427);
    auto pad=altPad370();
    Axis370 axis(pad);
    auto& enabled=at<U8>(p,0x19d);
    if (axis.length2()>0) enabled=1;
    auto& dist=at<float>(p,0x1b4);
    dist=clamp370(dist-axis.dominant()*at<float>(cfg,0xeac)*delta370(),at<float>(range,4),at<float>(range,12));
    float rate=pressed370(pad,0xfe6e6c4b)?-at<float>(cfg,0xec0):pressed370(pad,0xeb20a69)?at<float>(cfg,0xec0):0;
    sub_02f01d0((U8*)p+0x1c0,sub_02f0a90(),rate,at<float>(cfg,0xeb8),at<float>(cfg,0xebc));
    if (free370() && cycle370(pad)) enabled^=1;
    if (reset370(pad)) {
        enabled=0;
        sub_02f01a0((U8*)p+0x1c0);
        sub_02f01a0((U8*)p+0x1b0);
    }
    sub_0c84610(2);
    sub_0c84640("PhotoMode: DOF: %s dist: %.2f m\n",enabled?"enabled":"disabled",at<float>(p,0x1b0));
    return true;
}

// @func 0x002f4f30
bool sub_02f4f30(Unk_FsmState* s) {
    auto p=s->m_owner;
    if (!sub_02f0b40(p)) return true;
    auto cfg=config370();
    auto pad=pad370();
    auto& index=at<I32>(p,0x1d0);
    if (free370()) {
        int count=at<I32>(cfg,0xd20);
        int d=cycle370(pad);
        if (d) index=(index+(d<0?count-1:1))%count;
        else if (reset370(pad)) index=0;
    }
    adjust370(at<float>(p,0x1e4),pad,at<float>(cfg,0xe94));
    if (reset370(pad)) sub_02f0820(p);
    return true;
}
struct Frame370 { U32 name; const char* path; U32 style; };
static bool localized370(U32 id) { return id==0xabec669f || id==0xbf38d339 || id==0xb7c4d715; }

// @func 0x002f5110
bool sub_02f5110(Unk_FsmState* s) {
    auto p=s->m_owner;
    if (!sub_02f0b40(p)) return true;
    auto cfg=config370();
    int index=at<I32>(p,0x158);
    auto pad=pad370();
    auto frames=at<Frame370*>(cfg,0xd00);
    I32 count=at<I32>(cfg,0xcf8);
    bool localized=localized370(frames[index].name);
    if (free370()) {
        int d=cycle370(pad);
        if (!d) {
            if (reset370(pad)) index=0;
        } else if (localized) {
            U32 boundary=d<0?0xabec669f:0xb7c4d715;
            for (int i=0;i<count;++i) if (frames[i].name==boundary) index=i+d;
        } else index=(index+(d<0?count-1:1))%count;
    }
    if (localized370(frames[index].name)) {
        U32 lang=at<U32>(&g_1a89630,8+64*at<U32>(&g_1a89630,0x6ac));
        U32 id=lang==14?0xbf38d339:lang==8?0xb7c4d715:0xabec669f;
        for (int i=0;i<count;++i) if (frames[i].name==id) index=i;
    }
    at<I32>(p,0x158)=index;
    return true;
}

// @func 0x002f53c0
bool sub_02f53c0(Unk_FsmState* s) {
    auto p=s->m_owner;
    if (!sub_02f0b40(p)) return true;
    config370();
    auto pad=altPad370();
    Axis370 axis(pad);
    auto& enabled=at<U8>(p,0x1ec);
    if (free370() && cycle370(pad)) enabled^=1;
    if (adjust370(at<float>(p,0x1f0),pad,.6f)) enabled=1;
    auto& value=at<float>(p,0x1f4);
    if (axis.length2()>.01f) {
        enabled=1;
        value+=axis.dominant()*-.7f*delta370();
    }
    value=clamp370(value,0,1);
    if (reset370(pad)) sub_02f08e0(p);
    return true;
}

// @func 0x002f5650
bool sub_02f5650(Unk_FsmState* s) {
    auto p=s->m_owner;
    if (!sub_02f0b40(p)) return true;
    auto pad=pad370();
    float speed=at<float>(config370(),0xe94);
    auto& changed=at<U8>(p,0x190);
    changed=0;
    float amount=at<float>(p,0x18c);
    bool adjusted=adjust370(amount,pad,speed);
    if (adjusted || reset370(pad)) {
        if (!adjusted) amount=0;
        // A reset is considered only when neither adjustment is active.
        changed=amount!=at<float>(p,0x18c);
        at<float>(p,0x18c)=amount;
    }
    return true;
}

// @func 0x002f57b0
bool sub_02f57b0(Unk_FsmState* s) {
    auto p=s->m_owner;
    if (sub_02f0b40(p)) {
        auto pad=pad370();
        if (adjust370(at<float>(p,0x194),pad,at<float>(config370(),0xec8))) at<U8>(p,0x19c)=1;
        if (reset370(pad)) sub_02f0860(p);
    }
    return true;
}

// @func 0x002f5930
bool sub_02f5930(Unk_FsmState* s) {
    auto p=s->m_owner;
    if (sub_02f0b40(p)) {
        auto pad=pad370();
        int d=cycle370(pad);
        auto& index=at<I32>(p,0xe0);
        if (d) index=(index+(d<0?4:1))%5;
        if (reset370(pad)) index=0;
    }
    return true;
}
struct Table370 { I32 count; U32* data; };
struct Pair370 { U32 id,value; };   // entry of the table at +0xa0

// @func 0x002f2390
void sub_02f2390(void* p,void* cfg) {
    at<U8>(p,0xdb)=0;
    auto& ids=at<Table370*>(cfg,0x98);
    if (ids) for (I32 i=0;i<ids->count;++i) if (sub_0835a50(g_164a780,ids->data[i])) {
        at<U8>(p,0xdb)=1;
        break;
    }
}

// @func 0x002f2410
void sub_02f2410(void* p,void* cfg) {
    at<float>(p,0x144)=0;
    auto& entries=at<Table370*>(cfg,0xa0);
    if (entries) for (I32 i=0;i<entries->count;++i) {
        const auto& item=((const Pair370*)entries->data)[i];
        if (sub_0835a50(g_164a780,item.id)) {
            at<U32>(p,0x144)=item.value;
            break;
        }
    }
}

// @func 0x002f24a0
void sub_02f24a0(void* p) {
    if (!at<U8>(p,0x1f8)) return;
    auto pad=pad370();
    Axis370 axis(pad);
    if (pressed370(pad,0x8bb01e6f)) at<U8>(p,0x1f9)=1;
    else if (pressed370(pad,0x2ac6eb47)) at<U8>(p,0x1f9)=0;
    if (fabsf(axis.x)>.5f) at<U8>(p,0x1f9)=axis.x<0;
}

// @func 0x002f4360
void sub_02f4360(void*,void*,void* cfg,float* nearOut,float* farOut,float focus,float scale) {
    static float angle=1.570296287536621f;
    float low=at<float>(cfg,4);
    float t=((focus>low?focus:low)-low)/(at<float>(cfg,12)-low+.001f);
    float ratio=tanf(t*angle);
    *nearOut=scale*.5f;
    *farOut=scale*.5f*(ratio<1?1:ratio);
}

// @func 0x002f44d0
void* sub_02f44d0(void* p) {
    InitializeThreadAllocStack();
    Unk_AllocContext context={0x2e};
    PushAllocator(&context,"",0,"");
    auto frame=at<Frame370*>(config370(),0xd00)+at<I32>(p,0x180);
    char path[256];
    sprintf(path,"%s/vtex1/%s.dds",(char*)g_1524a70.field_00+0x1998,frame->path);
    at<Unk_TextureMap>(p,0x160).Create(path);
    at<U32>(p,0x184)=2;
    PopAllocator();
    sub_0c7dc10();
    sub_0c823c0(nullptr);
    return nullptr;
}

// @func 0x002f45d0
void sub_02f45d0(void* p,float* a,float* b,float* c,float* d) {
    auto cfg=config370();
    int n=at<I32>(cfg,0xd40);
    if (n<=0) return;
    auto style=at<Frame370*>(cfg,0xd00)[at<I32>(p,0x158)].style;
    struct Record { U32 id; float c,d,a,b; };
    auto entries=at<Record*>(cfg,0xd48);
    for (int i=0;i<n;++i) if (entries[i].id==style) {
        *a=entries[i].a;
        *b=entries[i].b;
        *c=entries[i].c;
        *d=entries[i].d;
        break;
    }
}

// @func 0x002f4740
void sub_02f4740(void* p,float* out) {
    auto cfg=config370();
    float t=at<float>(p,0x194);
    *out=(1-t)*at<float>(cfg,0xd10)+t*at<float>(cfg,0xd14);
}

static Process* resolve370(void* p,int offset) {
    auto h=at<Unk_ProcessHandle>(p,offset);
    return Unk_ProcessFromHandle(h.m_pRec,h.m_id);
}
struct Hide370 { I32 mode,phase; bool special; Table370* extra; };

// @func 0x002f35e0 sym=_Z11sub_02f35e0P7ProcessPv
bool sub_02f35e0(Process* p,void* context) {
    auto& hide=*(Hide370*)context;
    U32 id=at<U32>(p,0xa8);
    bool exception=id==0xb23a1293 || id==0x10be378c || id==0x605a6577 || id==0x69e101c4;
    auto character=(Process*)sub_07be670(p);
    auto simple=sub_00ed3e0(p);
    auto ragdoll=(Process*)sub_0044f60(p);
    auto carry=(Process*)sub_02c1ad0(p);
    auto object=(Process*)sub_07dbfd0(p);
    auto friendly=[](void* obj){return g_1645f10.sub_07ce520(at<U8>(obj,0x178),sub_0062b50(0));};
    auto enemy=[](void* obj){return g_1645f10.sub_07ce550(at<U8>(obj,0x178),sub_0062b50(0));};
    bool first=false,second=false,third=false,force=false;
    void* draw=nullptr;
    if (character) {
        draw=sub_07e0050(character);
        void* info=nullptr;
        if (auto npc=sub_0095ba0(character)) {
            info=at<void*>(npc,0x1008);
            first=at<U32>(npc,0xa8)==0x14fef648 && hide.special;
            second=(friendly(npc) || first) && !exception;
            third=enemy(npc) || exception;
        } else if (auto player=sub_049c950(character)) {
            info=vf<void*>(player,0x9d0);
            first=second=true;
        }
        if (info) force=sub_0037ca0((Character*)character,info,1,1);
    } else if (simple) {
        draw=sub_07e0050((Process*)simple);
        first=at<U32>(simple,0xa8)==0x14fef648 && hide.special;
        second=(friendly(simple) || first || at<U32>(simple,0xa8)==0x83b7e09d) && !exception;
        third=enemy(simple) || exception;
        force=sub_00f3f50(simple,true);
    } else if (ragdoll) {
        draw=sub_07e0050(ragdoll);
        second=friendly(ragdoll);
        third=enemy(ragdoll);
    } else if (carry) {
        auto owner=resolve370(carry,0x670);
        if (!owner || !sub_0a7f180(carry,0x8957b53b)) return true;
        draw=sub_07e0050(carry);
        first=at<U32>(owner,0x30)==0xa5a63e9b;
        second=friendly(owner) || first;
        third=enemy(owner);
    } else if (object) {
        if (at<U32>(object,0x30)!=0x77b29b37) {
            if (!hide.extra) return true;
            for (int i=0;i<hide.extra->count;++i) if (hide.extra->data[i]==at<U32>(object,0xa8)) {
                second=true;
                break;
            }
            if (!second) return true;
        }
        draw=sub_07e0050(object);
    }
    if (draw) {
        bool selected=hide.mode==1?first:hide.mode==2?second:hide.mode==3?third:hide.mode==4;
        if (hide.phase!=2 && (selected || (force && hide.phase!=1))) sub_0ad0180((IDrawControl*)draw);
        else sub_0ad0260((IDrawControl*)draw);
    }
    return true;
}

// @func 0x002f3aa0
bool sub_02f3aa0(Process* p,void*) {
    if (auto obj=(Process*)sub_07d3a90(p)) {
        auto draw=(IDrawControl*)sub_07e0050(obj);
        auto parent=Unk_ProcessFromHandle(at<Unk_ProcessHandle>(obj,0x3e0));
        auto source=parent?(IDrawControl*)sub_07e0050(parent):nullptr;
        if (draw) sub_0ad0680(draw,source);
    }
    return true;
}

// @func 0x002f2540
void sub_02f2540(void* p,I32 phase,void* cfg) {
    auto player=(Process*)GetPlayer(0);
    Hide370 args={at<I32>(p,0xe0),phase,player && sub_0a7f180(player,0x5abc2b77),at<Table370*>(cfg,0xa8)};
    sub_0a7a750(&g_1769bb0,g_1769bb0.field_a0,sub_02f35e0,&args);
    sub_0a7a750(&g_1769bb0,g_1769bb0.field_a0,sub_02f3aa0,nullptr);
}

// @func 0x002f25e0
void sub_02f25e0(void* p) {
    I32 index=at<I32>(p,0x158);
    auto& state=at<I32>(p,0x184);
    auto& loaded=at<I32>(p,0x180);
    auto& fade=at<float>(p,0x188);
    switch (state) {
    case 0:
        if (index && at<U8>(p,0xd8)) {
            state=1;
            loaded=index;
            Unk_ThreadAttr attr={0x10000,699,~0u,0,"Load vTex"};
            CreateThread(&attr,sub_02f44d0,p);
        }
        break;
    case 2:
        fade+=delta370()*4;
        if (fade>=1) {fade=1; state=3;}
        break;
    case 3:
        if (loaded!=index || !at<U8>(p,0xd8)) {loaded=0; state=6;}
        break;
    case 6:
        state=0;
        sub_0afa960((U8*)p+0x160,1);
        break;
    }
}

// @func 0x002f2710
void sub_02f2710(void* p) {
    auto cfg=config370();
    auto table=sub_0b1fe90(g_1961b70);
    auto name=[cfg,table](I32 index,I32 line) {
        U32 id=at<U32>(at<void*>(cfg,0xd28),index*8+4);
        auto path=sub_0b1fea0(g_1961b70,table,id);
        RECON_ASSERT(path && *path,"lutTextureFile != NULL && lutTextureFile[0] != '\\0'",file370,"UpdateLoadingLut",line);
        return path;
    };
    auto& selected=at<I32>(p,0x1d0);
    auto& current=at<I32>(p,0x1d4);
    auto& previous=at<I32>(p,0x1d8);
    auto& state=at<I32>(p,0x1dc);
    auto& active=at<U8>(p,0xd8);
    switch (state) {
    case 0:
        if (selected && active) {
            state=1;
            current=selected;
            RequestLoadLut(g_1961b70,name(current,0x780));
        }
        if (active && selected) return;
        if (previous) {
            RequestUnloadLut(g_1961b70,name(previous,0x78a));
            previous=0;
        }
        at<float>(p,0x1e0)=at<float>(p,0x1e4);
        break;
    case 1:
        if (sub_0b22480(g_1961b70,name(current,0x796))) {
            state=3;
            at<float>(p,0x1e0)=at<float>(p,0x1e4);
            at<float>(p,0x1e8)=1;
            sub_0036090(g_1518510);
        }
        break;
    case 3:
        if (previous) {
            RequestUnloadLut(g_1961b70,name(previous,0x7a7));
            previous=0;
        }
        if (current==selected && active) at<float>(p,0x1e0)=at<float>(p,0x1e4);
        else {
            state=5;
            if (active) previous=current;
            if (!selected || !active) sub_00360c0(g_1518510);
        }
        break;
    case 5:
        if (previous==current) { current=0; state=0; }
        else state=6;
        break;
    case 6:
        state=0;
        RequestUnloadLut(g_1961b70,name(current,0x7d4));
        current=0;
        break;
    }
}
static __m128 cycleXYZ370(__m128 v) { return _mm_shuffle_ps(v,v,9); }
static __m128 rotate370(__m128 q,__m128 v) {
    __m128 a=cycleXYZ370(v)*q-v*cycleXYZ370(q);
    __m128 b=cycleXYZ370(a);
    __m128 c=cycleXYZ370(cycleXYZ370(b)*q-cycleXYZ370(q*a));
    __m128 d=_mm_shuffle_ps(q,q,255)*b+c;
    return v+(d+d);
}

// @func 0x002f3b70
void sub_02f3b70(void* p) {
    if (!vf<bool>(p,8,2.f)) return;
    auto cfg=config370();
    auto& roll=at<Slider370>(p,0x114);
    smooth370(roll,delta370(),at<U8>(p,0xd8)?roll.target:0,at<float>(cfg,0xe78));
    float half=roll.value*.01745329238474369f*.5f;
    __m128 axis=at<Unk_Vec4>(g_172db10,0x260).m;
    __m128 q=_mm_blend_ps(axis*_mm_set1_ps(sinf(half)),_mm_set1_ps(cosf(half)),8);
    __m128 sq=q*q;
    __m128 a=sq+_mm_shuffle_ps(sq,sq,0x39);
    __m128 n=a+_mm_shuffle_ps(a,a,0x4e);
    n=_mm_shuffle_ps(n,n,0);
    __m128 r=_mm_rsqrt_ps(n);
    q*=r+(_mm_set1_ps(1.f)-r*r*n)*(r*_mm_set1_ps(.5f));
    auto& x=at<Unk_Vec4>(g_172db10,0x240);
    auto& y=at<Unk_Vec4>(g_172db10,0x250);
    x.m=rotate370(q,x.m);
    y.m=rotate370(q,y.m);
    sub_0aa8850((Unk_RenderCamera*)((U8*)g_172db10+0x40));
}

static void play370(I32 i) {
    alignas(16) U8 info[0x220];
    sub_07033f0(info,g_158bee8[i],0);
    sub_0a80bb0((Unk_ProcessSpawnInfo*)info,nullptr);
}

// @func 0x002f1760
bool sub_02f1760(void* p,void* cfg,bool* special) {
    if (special) *special=false;
    auto cam=sub_0748420(sub_0748060(0),false);
    auto player=(Process*)GetPlayer(0);
    I32 now=tick370();
    if (vf<bool>(g_15ff120,0x40,0xd38744bdu) || vf<bool>(g_15ff120,0x40,0x9f92a95eu)) at<I32>(p,0x9c)=now;
    bool cooled=now-at<I32>(p,0x9c)>149;
    auto active=[cfg](int offset){
        auto& table=at<Table370*>(cfg,offset);
        if (table) for (I32 i=0;i<table->count;++i) if (sub_0835a50(g_164a780,table->data[i])) return true;
        return false;
    };
    bool allowed=!active(0x88);
    U8& camera=at<U8>(p,0x7c);
    if (active(0x90)) camera=0;
    bool paused=!at<U8>(p,0xd8) && !at<float>(g_156a480,0xa8);
    if (!cam || !player || g_15dee08[0x32]) return false;
    bool blocked=sub_0a7f180(player,0x3494d726);
    if (blocked) at<I32>(p,0x94)=now;
    if (sub_0a7f180(player,0x6074763)) camera=0;
    auto isType=[cam](Unk_TypeRecord& type){
        U32 idx=at<U32>(&type,0x14);
        return (at<U64>(at<void*>(cam,0x38),32+8*(idx>>6))>>(idx&63))&1;
    };
    switch (at<U32>(cam,0x30)) {
    case 0x2115a4e: case 0x1bae78e8: case 0x462fb37a:
        if (!sub_0a7f180(player,0xbc9990a7)) camera=0;
        break;
    case 0x58d01cce:
        if (!sub_0a7f180(player,0x1d5fb978) && !sub_0a7f180(player,0xd69dcc37)) camera=0;
        break;
    default:
        if (isType(g_162d260)) {
            if (!sub_0a7f180(player,0xbc9990a7) && at<void*>(cam,0x118)!=&g_1512d68) camera=0;
        } else if (!isType(g_158a688) && special && at<void*>(cam,0x118)==&g_1512d48) *special=true;
    }
    if (vf<bool>(player,0x668) && !(at<float>(player,0x28b4)>at<float>(player,0x28bc))) camera=0;
    auto config=(const Unk_CameraConfig*)g_158a9b0;
    if (auto c=sub_028c7d0(0,&config)) if (vf<bool>(c,0x1f0)) camera=0;
    bool hud=sub_0610d30(g_15ff120);
    float alpha=g_1526220;
    bool input=vf<bool>(g_1520720,0x38);
    return !sub_03145e0(g_158d680) && !sub_0314600(g_158d680) && !input && !hud && alpha==1 && cooled
        && !paused && !blocked && now-at<I32>(p,0x94)>=301 && allowed;
}

// @func 0x002f1b90
void sub_02f1b90(void* p,void* cfg) {
    Locator loc=sub_074a020(0);
    auto q=(float*)&loc.m_rot;
    float y=2*(q[1]*q[2]-q[3]*q[0]);
    __m128 axis=_mm_setr_ps(2*(q[0]*q[2]+q[3]*q[1]),y,1-2*(q[0]*q[0]+q[1]*q[1]),y);
    _mm_storeu_ps(&at<float>(p,0xb0),loc.m_pos.m+axis*_mm_set1_ps(at<float>(g_181a770,32)));
    at<I32>(p,0x90)=tick370();
    at<U8>(p,0xd8)=1;
    _mm_storeu_ps(&at<float>(p,0x100),_mm_set_ss(1));
    sub_02f01b0((U8*)p+0x114,at<float>(p,0x11c));
    sub_02f08b0(p);
    at<U8>(p,0x190)=0;
    at<U8>(p,0xd9)=1;
    at<float>(p,0xa8)=0;
    at<U8>(p,0x1f8)=0;
    if (tick370()-at<I32>(p,0xa4)>=151) at<float>(p,0x1b8)=at<float>(cfg,0x68);
    sub_02f01b0((U8*)p+0x1b0,at<float>(p,0x1b8));
    at<U8>(p,0x111)=tick370()-at<I32>(p,0xa0)<75;
    at<U8>(p,0xda)=1;
    sub_02f2390(p,cfg);
    g_1526120[0x77]=sub_02f0d40(p);
    at<U8>(p,0xde)=1;
    ((Unk_NdFrameState*)g_156a480)->sub_09b3f50(true);
    if (sub_02f0b00(p,0,false)) sub_02f0bb0(p);
    play370(3);
    if (auto player=GetPlayer(0)) {
        vf<void>(at<void*>(player,0x11b0),0xb8);
        if (auto control=at<void*>(player,0x10a8))
            if (auto obj=vf<Unk_51d420_Obj*>(control,0xb8)) sub_051d420(obj);
    }
    g_181a770[0x408]=1;
    alignas(16) U8 block[0x1110];
    sub_0bdeb60(0,block);
    float old=at<float>(p,0x198);
    at<float>(p,0x198)=at<float>(block,0xb14);
    if (fabsf(at<float>(p,0x198)-old)>.001f) sub_02f0860(p);
}

// @func 0x002f2000
void sub_02f2000(void* p,I32 mode) {
    auto cfg=config370();
    at<U8>(p,0xd8)=0;
    g_181a770[0x16d]=1;
    at<float>(g_181a770,0x770)=0;
    at<U8>(p,0x19d)=at<U8>(p,0x1f8)=at<U8>(p,0x111)=0;
    at<U32>(p,0x144)=0;
    sub_02f0ca0(p);
    if (at<U8>(p,0xde)) ((Unk_NdFrameState*)g_156a480)->sub_09b3f50(false);
    at<U8>(p,0xde)=at<U8>(p,0xdd)=0;
    I32 duration=0;
    float zero=0;
    at<float>(&g_1525030,0x3c)=at<float>(&g_1525030,0x38)=0;
    sub_0bca690(0x10695fe5,&at<float>(&g_1525030,0x3c),&zero,102,&duration,1);
    if (!mode) at<float>(&g_1525030,16)=at<float>(p,0x150);
    at<U8>(p,0xdc)=!mode;
    sub_02f07e0(p,1,false);
    sub_02f2540(p,2,(U8*)cfg+0xe48);
    if (!mode) {
        play370(4);
        const U32 commands[]={0xb420e516,0xabd6b2bd,0xa6688eab,0x101cfcef,0x2b833c32,0x3de433b4,0xc8e948bc,0x697d6393,
            0x2ebf443d,0x994b1606,0xc6bcf05f,0x90e7b79c,0x17becf2,0x59c6a3da,0x52ce592b,0xffd20ef3,
            0x3860f127,0x6b383328,0x870c4603,0x715e51e6,0x5472dbe5,0xb2beed83};
        sub_0a46110((Unk_Joypad*)((U8*)g_1524a70.field_18+0xe50),.2f,0,commands,22);
    }
    g_181a770[0x408]=0;
}


// @func 0x002f2b00
void sub_02f2b00(void* p,void* cfg,void* range) {
    auto& focus=at<Slider370>(p,0x1b0);
    auto& width=at<Slider370>(p,0x1c0);
    auto& amount=at<Slider370>(p,0x1a0);
    smooth370(focus,delta370(),focus.target,at<float>(range,0));
    smooth370(width,delta370(),width.target,at<float>(cfg,0x7c));
    bool enabled=at<U8>(p,0x19d);
    float target=enabled?1.f:0.f;
    if (amount.target!=target) amount.velocity=0;
    amount.target=target;
    smooth370(amount,delta370(),amount.target,at<float>(cfg,0x60)*(enabled?1.f:.5f));
    if (!g_181a770[0x473] || !(amount.value>0)) return;
    auto camera=sub_0748420(sub_0748060(0),false);
    if (!camera) return;
    float nearLimit,farLimit;
    sub_02f4360(p,cfg,range,&nearLimit,&farLimit,focus.value,width.value);
    nearLimit=focus.value-nearLimit;
    if (nearLimit<0) nearLimit=0;
    farLimit+=focus.value;
    auto apply=[camera](int off,float value,float blend) {
        sub_0bca190(&at<float>(g_1a85e50,off),&value,0x68,camera,blend);
    };
    float first=clamp370(amount.value*2,0,1);
    float second=clamp370((amount.value-.5f)*2,0,1);
    apply(0xcc8,1,second);
    apply(0xce0,at<float>(range,0x1c),second);
    apply(0xce4,0,second);
    apply(0xce8,0,second);
    apply(0xcec,at<float>(range,0x20),second);
    apply(0xcf0,nearLimit*at<float>(range,0x14),first);
    apply(0xcf4,nearLimit,first);
    apply(0xcf8,farLimit,first);
    apply(0xcfc,farLimit*at<float>(range,0x18),first);
    apply(0xcd0,1,second);
    apply(0xcd4,0,second);
    apply(0xcd8,0,second);
    apply(0xcdc,0,second);
    apply(0xccc,1,second);
}

// @func 0x002f3060
void sub_02f3060(void* p,void* cfg) {
    if (!at<U8>(p,0xd8) && !at<I32>(p,0x1d4)) return;
    auto mix=[cfg](int off,float t){return at<float>(cfg,off)*(1-t)+at<float>(cfg,off+4)*t;};
    float grain=at<float>(p,0x18c);
    I32 index=at<I32>(g_15ffd00,0x508);
    alignas(16) U8 block[0x1110];
    sub_0bdeb60(index,block);
    at<I32>(block,0xdec)=grain>0;
    at<float>(block,0xdf0)=mix(0x520,grain);
    at<float>(block,0xdf4)=mix(0x528,grain);
    at<I32>(block,0xdf8)=at<U8>(p,0x190);
    bool changing=at<I32>(p,0x1dc)==3;
    if (changing || at<I32>(p,0x1d8)) {
        I32 lut=at<I32>(p,changing?0x1d4:0x1d8);
        at<float>(block,0xb30)=1;
        Unk_RsBlendRef ref={1,{},at<U32>(at<void*>(cfg,0x3b0),lut*8+4),0,0};
        auto dst=&at<Unk_RsBlendRef>(block,0xb40);
        bool show=changing || (at<U8>(p,0xd8) && at<I32>(p,0x1d0));
        sub_0bdfe50(dst,dst,&ref,show?clamp370(at<float>(p,0x1e0),.001f,.999f):.001f);
        dst->m_00=1;
    }
    at<I32>(block,0xdd0)=at<U8>(p,0x1ec);
    // Style lookup normally supplies all four values. An unknown style keeps the block defaults.
    sub_02f45d0(p,&at<float>(block,0xdd8),&at<float>(block,0xddc),&at<float>(block,0xde4),&at<float>(block,0xde8));
    at<float>(block,0xdd4)=mix(0x3dc,at<float>(p,0x1f0));
    at<float>(block,0xde0)=mix(0x3e8,at<float>(p,0x1f4));
    if (at<U8>(p,0x19c)) sub_02f4740(p,&at<float>(block,0xb14));
    U32 duration=0;
    sub_0bdb7d0(index,0x92d9442c,block,100,&duration,1);
    auto apply=[&block](int off) {
        I32 time=0;
        sub_0bca690(0x92d9442c,&at<float>(g_1a85e50,off),&at<float>(block,off),160,&time,1);
    };
    apply(0xdf0);
    apply(0xdf4);
    I32 time=0;
    sub_0bca5c0(0x92d9442c,&at<I32>(g_1a85e50,0xdd0),&at<I32>(block,0xdd0),160,&time,1);
    for (int off=0xdd4;off<=0xde8;off+=4) apply(off);
    at<float>(g_181a770,0x770)=1-at<float>(p,0x1f0)*at<float>(p,0xa8);
}


// @func 0x002f0d80
void sub_02f0d80(void* p) {
    I32& mode=at<I32>(p,0x78);
    I32 old=mode;
    auto& active=at<U8>(p,0xd8);
    bool desired=active;
    auto manager=sub_0748060(0);
    auto clock=g_1524a70.field_18;
    auto input=(Unk_Joypad*)((U8*)clock+0x830);
    auto cfg=(U8*)config370();
    void* settings=cfg+0xe48;
    auto range=(void*)LookupPointer(0x5eb35427);
    sub_02f07e0(p,1,true);
    auto& dialog=at<U8>(p,0x1f8);
    auto& confirm=at<U8>(p,0x1f9);
    auto option=[](I32 off){return at<U8>(at<void*>(&g_1524a70,0),off);};
    if (sub_02f0ba0(p)) {
        if (pressed370(input,option(0x2e81)?0x77520225:0x7ff733b9)) {
            desired=!active;
            if (active && at<U8>(p,0x69)) {
                desired=true;
                if (!dialog) dialog=confirm=1;
            }
        }
    } else {
        at<float>(p,0x100)=1;
        desired=false;
    }
    bool consumed=false;
    if (dialog) {
        bool swap=option(0x31d0);
        bool accept=pressed370(input,swap?0x2bb163c5:0x7f2a7d92);
        bool cancel=pressed370(input,swap?0x7f2a7d92:0x2bb163c5);
        if (accept && confirm) desired=false;
        if (accept || cancel) { dialog=0; consumed=true; }
    }
    bool special;
    if (!sub_02f1760(p,settings,&special)) desired=false;
    if (desired!=active) {
        if (desired) sub_02f1b90(p,settings);
        else sub_02f2000(p,0);
    }
    auto& fov=at<Slider370>(p,0x148);
    float zero=0,one=1;
    I32 duration=0;
    auto scale=&at<float>(&g_1525030,0x3c);
    if (!active) {
        at<U8>(p,0x110)=0;
        auto camera=sub_0748420(manager,false);
        U32 idx=at<U32>(&g_158a688,0x14);
        bool strafe=camera && ((at<U64>(at<void*>(camera,0x38),32+8*(idx>>6))>>(idx&63))&1);
        at<void*>(p,0xe8)=strafe?at<void*>(camera,0x118):&g_158a780;
        fov.initial=at<float>(g_172db10,48);
        if ((U64(GetCurrentFrameNumber())>=at<U64>(p,0xd0) || !vf<bool>(p,8,2.f)) && at<U8>(p,0xdd)) {
            at<U8>(p,0xdd)=0;
            *scale=at<float>(&g_1525030,0x38)=0;
            sub_0bca690(0x10695fe5,scale,&zero,102,&duration,1);
            at<float>(&g_1525030,16)=fov.initial;
        }
        if (at<U8>(p,0xdc)) {
            at<U8>(p,0xdc)=at<U8>(p,0xda)=at<U8>(p,0xdb)=0;
            g_1526120[0x77]=0;
        }
    } else {
        sub_0a44aa0(pad370(),false,0);
        g_1526120[0x77]=sub_02f0d40(p);
        at<I32>(p,0x90)=at<I32>(clock,0x1c0);
        auto player=GetPlayer(0);
        at<U8>(p,0x110)=player && vf<bool>(at<void*>(player,0x1138),0x68) && vf<bool>(at<void*>(player,0x1138),0x1d0);
        sub_02f2390(p,settings);
        sub_02f2410(p,settings);
        if (!at<U8>(settings,0)) g_181a770[0x16d]=0;
        int count=at<U8>(p,0x6b)?8:9;
        auto pad=(Unk_Joypad*)((U8*)clock+0x1470);
        if (free370()) {
            if (!dialog) {
                if (pressed370(pad,0x9de40d4)) { play370(0); mode=(mode+count-1)%count; }
                else if (pressed370(pad,0xdefdec3a)) { play370(0); mode=(mode+1)%count; }
                if (reset370(pad)) play370(2);
            }
            if (cycle370(pad) && ((U32(mode)<=8 && (0x13c>>mode&1)) || dialog)) play370(1);
        }
        if (mode!=old) sub_02f0960(p);
        machine370(p).sub_0c02960();
        if (auto state=machine370(p).m_pState) vf<bool>(state,0x30);
        smooth370(fov,at<float>(clock,0x1c8),fov.target,at<float>(cfg,0xe88));
        sub_0bcbaa0(scale,&zero);
        sub_0bca690(0x10695fe5,scale,&one,101,&duration,1);
        *scale=at<float>(&g_1525030,0x38)=1;
        at<float>(&g_1525030,16)=fov.value;
        if (free370() && !consumed && !dialog) {
            if (pressed370(pad,0x7f2a7d92)) at<U8>(p,0xd9)^=1;
            if (at<U8>(p,0x6b) && pressed370(pad,0x937bc407)) at<I32>(p,0xe0)=!at<I32>(p,0xe0);
        }
        sub_02f24a0(p);
        sub_02f2540(p,special && !sub_02f0b00(p,0,false),settings);
    }
    if (auto hud=at<void*>(g_15ff120,0x5c0)) at<I32>(hud,12)=active;
    sub_02f25e0(p);
    sub_02f2710(p);
    sub_02f2b00(p,settings,range);
    auto& fade=at<float>(p,0xa8);
    if (fade!=0 || at<I32>(p,0x184)!=1) {
        fade+=at<float>(clock,0x1c8)*4;
        if (fade>1) fade=1;
    }
    sub_02f3060(p,cfg+0x978);
}
