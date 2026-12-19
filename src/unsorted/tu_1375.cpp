// TU 1375, 0xbc7380..0xbc948b (34 functions), reconstructed by pending7. Path unresolved.
#include "unk/nd-tu-statics.h"
// @func 0x00bc7380 sym=_ZL11sub_0bc7380PcmPKcz
// @func 0x00bc7440 sym=_ZL11sub_0bc7440PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0bc7380, sub_0bc7440)

#include "unk/nd-fader.h"
#include <float.h>
inline void* operator new(size_t,void* p) noexcept { return p; }

class Fader : public Process {
public:
    U32 priority;
    I32 rise,fall,hold,start;
    I32 water;
    Unk_Vec4 from,to;
    U32 mode;
    float low,high;
    Unk_Vec4 initial,velocity;
    float a,b;
    bool invert,audio;

    ~Fader() override;
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    U32 vf_80() override;
    void ProcessUpdate() override;
};
static_assert(sizeof(Fader)==0x140,"Fader size");
struct FadeParameters {
    U32 priority;
    float rise,fall,hold;
    __m128 offset;
    I32 water;
    U32 mode;
    float low,high;
    __m128 velocity;
    bool invert,audio;
};

// @func 0x00bc7560
void sub_0bc7560() {
    float zero0=0;
    sub_0bcbaa0(&g_1a7f6f8[0],&zero0);
    float zero1=0;
    sub_0bcbaa0(&g_1a7f700[0],&zero1);
    float zero2=0;
    sub_0bcbaa0(&g_1a7f6f8[1],&zero2);
    float zero3=0;
    sub_0bcbaa0(&g_1a7f700[1],&zero3);
}

// @func 0x00bc75d0
void* sub_0bc75d0(void*,void* mem) {
    if (!mem) mem=operator new(sizeof(Fader));
    auto p=new(mem) Fader;
    p->rise=p->fall=p->hold=p->start=0;
    return p;
}
static void setup(Unk_ProcessSpawnInfo& info,FadeParameters& params) {
    info.field_10=g_1769bb0.field_f0;
    info.field_28=&params;
}
static void spawnFade(FadeParameters& params) {
    Unk_SpawnInfo_14ed1f0 info(0x6019c7e);
    setup(info,params);
    sub_0a80bb0(&info,nullptr);
}

// @func 0x00bc7620
void sub_0bc7620(const Unk_Vec4* velocity,const int* ticks) {
    FadeParameters p={};
    p.velocity=velocity->m; p.rise=float(*ticks)/300; p.mode=7;
    spawnFade(p);
}

// @func 0x00bc76f0
void sub_0bc76f0() {
    Unk_Vec4 zero(_mm_setzero_ps());
    sub_0c1a690(&g_waterMgr,3,false,&zero);
}

// @func 0x00bc7720
void sub_0bc7720(U32 index,const Unk_Vec4* offset,float seconds) {
    FadeParameters p={};
    p.rise=seconds; p.mode=5; p.water=index; p.offset=offset->m;
    spawnFade(p);
}

// @func 0x00bc77e0
void sub_0bc77e0(float low,float high,float duration) {
    FadeParameters p={};
    p.rise=duration; p.mode=6; p.low=low; p.high=high;
    spawnFade(p);
}

// @func 0x00bc78a0
void sub_0bc78a0(float value,float seconds) {
    FadeParameters p={160,seconds,seconds,value};
    p.mode=2;
    Unk_SpawnInfo_14ed1f0 info(0x6019c7e);
    setup(info,p);
    if (auto f=(Fader*)Unk_ProcessFromHandle(g_1a7f708.m_pRec,g_1a7f708.m_id)) {
        f->b=value;
        f->a=value==0?1:0;
        f->rise=int(seconds*300);
        f->start=f->field_b0->m_frame;
    } else {
        Process* result=sub_0a80bb0(&info,nullptr);
        g_1a7f708.m_pRec=result?result->m_pHandle:nullptr;
        g_1a7f708.m_id=result?result->field_8c:0;
    }
}
static void fade(U32 priority,float rise,float hold,float fall,U32 mode,bool invert,bool audio) {
    FadeParameters p={priority,rise,fall,hold};
    p.mode=mode; p.invert=invert; p.audio=audio;
    spawnFade(p);
}

// @func 0x00bc7a70
void sub_0bc7a70(U32 p,bool audio,float a,float b,float c) { fade(p,a,b,c,0,false,audio); }

// @func 0x00bc7b40
void sub_0bc7b40(U32 p,bool audio,float a,float b) { fade(p,a,b,a,0,false,audio); }

// @func 0x00bc7c10
void sub_0bc7c10(U32 p,bool audio,float a) { fade(p,a,.5f,a,0,false,audio); }

// @func 0x00bc7ce0
void sub_0bc7ce0(U32 p,bool audio,float a,float b) { fade(p,a,b,a,0,true,audio); }

// @func 0x00bc7db0
void sub_0bc7db0(U32 p,float a,float b) { fade(p,0,b,a,1,true,false); }

// @func 0x00bc7e80
void sub_0bc7e80(U32 p,bool audio,float a,float b,float c) { fade(p,a,b,c,3,false,audio); }

// @func 0x00bc7f50
void sub_0bc7f50(U32 p,bool audio,float a) { fade(p,a,.5f,.5f,3,false,audio); }

// @func 0x00bc8020
void sub_0bc8020(U32 p,float a,float b,float c) { fade(p,a,b,c,4,false,false); }

// @func 0x00bc80e0
void sub_0bc80e0(U32 p,float a) { fade(p,a,.5f,a,4,false,false); }

static float squareComplement(float v) { return (1-v)*(1-v); }
static float* renderField(I32 view,int offset) { return (float*)(g_1a85e50+view*0x1110+offset); }
static bool allowSound() { return !sub_0aebb60((Unk_RenderOptions*)g_181a770); }

// @func 0x00bc81a0
void sub_0bc81a0(U32 priority,Unk_ProcessHandle h,float t) {
    Process* owner=Unk_ProcessFromHandle(h.m_pRec,h.m_id);
    float amount=squareComplement(t);
    sub_0bca190(&g_1520540,&amount,priority,owner,t);
}

// @func 0x00bc8260
void sub_0bc8260(U32 priority,Unk_ProcessHandle h,U32 audio,float t,float level) {
    float v=1-t;
    Process* p=Unk_ProcessFromHandle(h.m_pRec,h.m_id);
    for (int i=0;i<3;++i) sub_0bca190(renderField(0,0xc50+4*i),&v,priority,p,1);
    sub_0bca190(g_1a7f6f8,&t,priority,p,1);
    float gain=v*v;
    sub_0bca190(&g_1526220,&gain,priority,p,1);
    if (audio) {
        gain=squareComplement(level==FLT_MAX?t:level);
        sub_0bca190(&g_1520540,&gain,priority,p,t);
    }
}

// @func 0x00bc8410
void sub_0bc8410(U32 view,U32 priority,const I32* ticks,U32 audio,float t) {
    float v=1-t,gain=v*v;
    U32 keys[]={0x104f4069,0x4b9bf072,0x5c5e9b19};
    for (int i=0;i<3;++i) sub_0bca690(keys[i],renderField(view,0xc50+4*i),&v,priority,ticks,1);
    sub_0bca690(0xdea49a81,g_1a7f6f8+view,&t,priority,ticks,1);
    sub_0bca690(0x511dbdc0,&g_1526220+view,&gain,priority,ticks,1);
    if (!view && audio && allowSound()) sub_0bca690(0x49d8cf98,&g_1520540,&gain,priority,ticks,t);
}

// @func 0x00bc85c0
void sub_0bc85c0(U32 priority,Unk_ProcessHandle h,U32 audio,float t,float level) {
    Process* p=Unk_ProcessFromHandle(h.m_pRec,h.m_id);
    auto apply=[&](int off,float value){ sub_0bca190(renderField(0,off),&value,priority,p,t); };
    for (int i=0;i<3;++i) apply(0xc7c+4*i,1);
    for (int i=0;i<3;++i) apply(0xc50+4*i,.001f);
    for (int i=0;i<3;++i) apply(0xafc+4*i,1);
    apply(0xb08,0); apply(0xb0c,0); apply(0xb10,1);
    sub_0bca190(g_1a7f700,&t,priority,p,1);
    if (audio) {
        float gain=squareComplement(level==FLT_MAX?t:level);
        sub_0bca190(&g_1520540,&gain,priority,p,t);
    }
}

// @func 0x00bc8880
void sub_0bc8880(U32 view,U32 priority,const I32* ticks,U32 audio,float t) {
    U32 keys[]={0xe8287bc,0x555637a7,0x42935ccc,0x4c3f0c43,0x17ebbc58,0x2ed733};
    for (int i=0;i<6;++i) {
        float value=i<3?1.f:.001f;
        sub_0bca690(keys[i],renderField(view,(i<3?0xc7c:0xc50)+4*(i%3)),&value,priority,ticks,t);
    }
    sub_0bca690(0x5daf1ddd,g_1a7f700+view,&t,priority,ticks,1);
    if (!view && audio && allowSound()) {
        float gain=squareComplement(t);
        sub_0bca690(0x71e0da66,&g_1520540,&gain,priority,ticks,t);
    }
}

// @func 0x00bc8a70
void sub_0bc8a70(U32 p,Unk_ProcessHandleRec* rec,U32 id,bool audio,float t,float level) {
    auto fn=g_1a7f700[0]>g_1a7f6f8[0]?sub_0bc85c0:sub_0bc8260;
    fn(p,{rec,id},audio,t,level);
}

// @func 0x00bc8aa0
void sub_0bc8aa0(U32 p,const I32* ticks,bool audio,float t) {
    auto fn=g_1a7f700[0]>g_1a7f6f8[0]?sub_0bc8880:sub_0bc8410;
    fn(0,p,ticks,audio,t);
}

// @func 0x00bc8af0
bool sub_0bc8af0(int i) { return g_1a7f6f8[i]+g_1a7f700[i]>0; }

// @func 0x00bc8b20
float sub_0bc8b20(int i) { return g_1a7f6f8[i]; }

// @func 0x00bc8b30
void sub_0bc8b30(int i,float v) { g_1a7f6f8[i]=v; }
// @func 0x00bc8b40 sym=_ZN5FaderD2Ev
// @func 0x00bc8b50 sym=_ZN5FaderD0Ev
Fader::~Fader() {}

// @func 0x00bc8b70
I32 Fader::vf_60(Unk_ProcessSpawnInfo* info) {
    I32 error=Process::vf_60(info);
    if (error>0) return error;
    start=field_b0->m_frame;
    auto& p=*(FadeParameters*)info->field_28;
    b=p.hold;
    a=b==0?1:0;
    priority=p.priority;
    rise=int(p.rise*300);
    fall=int(p.fall*300);
    hold=int(p.hold*300);
    mode=p.mode; invert=p.invert; audio=p.audio;
    if (mode==5) {
        water=p.water;
        to.m=p.offset;
        auto v=sub_0c1a140(&g_waterMgr,water);
        from.m=_mm_setr_ps(v.x,v.y,v.z,v.y);
    } else if (mode==7) {
        initial=sub_0c1a6b0(&g_waterMgr,3);
        velocity.m=p.velocity;
    } else if (mode==6) { low=p.low; high=p.high; }
    m_flags&=~0x1000000;
    ProcessUpdate();
    return 0;
}

// @func 0x00bc8cf0
U32 Fader::vf_80() { return 0; }
static float clampFade(float t) { return !(t>0)?0:t>1?1:t; }
static __m128 interpolate(__m128 x,__m128 y,float t) {
    return _mm_add_ps(x,_mm_mul_ps(_mm_sub_ps(y,x),_mm_set1_ps(t)));
}

// @func 0x00bc8d00
void Fader::ProcessUpdate() {
    int elapsed=field_b0->m_frame-start;
    float t=rise>0?1+((rise-elapsed)/-300.f)/(rise/300.f):1;
    Unk_ProcessHandle h={m_pHandle,field_8c};
    auto amount=[&](float v){ float f=clampFade(v); return invert?1-f:f; };
    switch (mode) {
    case 0: case 3: {
        float after=(elapsed-rise-hold)/300.f;
        float gain=fall?1-(after>0?after:0)/(fall/300.f):1;
        auto fn=mode==3?sub_0bc85c0:sub_0bc8260;
        fn(priority,h,audio,amount(t*gain),FLT_MAX);
        if (elapsed<rise+fall+hold) return;
        break;
    }
    case 1: {
        float progress=elapsed>hold?clampFade((elapsed/300.f-hold/300.f)/((hold+fall)/300.f-hold/300.f)):0;
        sub_0bc8260(priority,h,0,amount(progress>t?progress:t),FLT_MAX);
        if (progress!=1) return;
        break;
    }
    case 2:
        t=clampFade(t);
        sub_0bc8260(priority,h,0,amount((1-t)*a+t*b),FLT_MAX);
        if (t!=1 || b!=0) return;
        break;
    case 4:
        if (elapsed<rise+hold) { sub_0bc81a0(priority,h,amount(t)); return; }
        t=fall>0?1+((rise+fall-elapsed)/-300.f)/(fall/300.f):1;
        sub_0bc81a0(priority,h,amount(1-t));
        if (elapsed<rise+fall) return;
        break;
    case 5: case 6: case 7:
        t=clampFade(t);
        t=t*t*(3-2*t);
        if (mode==5) {
            __m128 pos=interpolate(from.m,to.m,t);
            Unk_Vec3 v;
            __builtin_memcpy(&v,&pos,sizeof v);
            sub_0c1a0e0(&g_waterMgr,water,&v);
            Locator loc(pos,_mm_setr_ps(0,0,0,1));
            sub_0c1a240(&g_waterMgr,water,&loc);
        } else if (mode==6) {
            float u=clampFade(t);
            sub_0c1a5c0(&g_waterMgr,2,(1-u)*low+u*high);
        } else {
            Unk_Vec4 v(interpolate(initial.m,velocity.m,t));
            sub_0c1a690(&g_waterMgr,3,true,&v);
        }
        if (t!=1) return;
        break;
    default: return;
    }
    sub_0a7f5b0(this);
}

// @func 0x00bc9400
void sub_0bc9400() {
    U32 id=StringToStringId("Fader",true);
    U32 parent=StringToStringId("Process",true);
    sub_0beb8e0(&g_1a7f718,(void*)"Fader",id,sub_0bc75d0,0x10000,parent);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1a7f718,g_1520448);
    g_1a7f708.m_pRec=nullptr;
    g_1a7f708.m_id=0;
}
