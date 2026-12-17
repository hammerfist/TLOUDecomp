// TU 369. Four joypad attachment vtables at 0x14a5478..0x14a5538.
// Descriptive names inferred from inputs and the timestamp tests.
#include "unk/startup.h"
#include "unk/ndlib-io.h"
#include "unk/corelib-memory.h"
#include <math.h>
#include <string.h>
#include <immintrin.h>
void* operator new[](size_t);
extern float g_151a4d0,g_151a4d4,g_151a4d8,g_151a4dc,g_151a4e0,g_158bed0;

// @func 0x002ef4f0 sym=_ZN20Unk_JoypadAttachmentD2Ev


// @func 0x002ef500 sym=_ZN20Unk_JoypadAttachmentD0Ev
Unk_JoypadAttachment::~Unk_JoypadAttachment() {}

// @func 0x002ef840
void Unk_JoypadAttachment::vf_28() {}

class StickRotation : public Unk_JoypadAttachment {
    int stick,reverse,steps;
    float times[4]={},last=0;
    int quadrant=-1;
public:
    StickRotation(int i,int r,int n):stick(i),reverse(r),steps(n) {}
    ~StickRotation() override;
    void vf_10(Unk_Joypad*,int,float) override;
    float vf_18() override;
    uint32_t vf_20() override;
};

// @func 0x002ef850 sym=_ZN13StickRotationD2Ev


// @func 0x002ef860 sym=_ZN13StickRotationD0Ev
StickRotation::~StickRotation() {}

// @func 0x002ef870
void StickRotation::vf_10(Unk_Joypad* pad,int,float now)
{
    static float period=1.0f/g_151a4d0;
    static float maxDelay=period*0.25f;
    Unk_JoypadVec2 v;
    sub_0a457c0(pad,&v,stick,g_151a4d4,g_151a4d8);
    float x=v.x*0.70710677f,y=v.y*0.70710677f;
    float a=x-y,b=x+y;
    int current=-1;
    if (a>g_158bed0) {
        if (b>g_158bed0) current=1;
        else if (b<-g_158bed0) current=0;
    } else if (a<-g_158bed0) {
        if (b>g_158bed0) current=2;
        else if (b<-g_158bed0) current=3;
    }
    if (current>=0) {
        times[current]=now;
        quadrant=current;
    }
    if (quadrant<0) return;
    auto advance=[&](int i) {
        if (reverse) return i>0 ? i-1 : 3;
        return i==3 ? 0 : i+1;
    };
    int start=advance(quadrant);
    if (steps!=4) {
        start=advance(start);
        if (steps!=3) start=advance(start);
    }
    for (int i=start;i!=quadrant;) {
        int next=advance(i);
        float dt=times[next]-times[i];
        if (dt<0 || dt>maxDelay) return;
        i=next;
    }
    last=times[quadrant];
}

// @func 0x002efaf0
float StickRotation::vf_18() { return last; }

// @func 0x002efb00
uint32_t StickRotation::vf_20()
{
    auto settings=*(const unsigned char**)&g_1524a70;
    int index=*(const int*)(settings+0x2f4c)?1-stick:stick;
    // Q14: the index tests are written negated (the zero case is the cmov source).
    switch (steps) {
    case 4:
        if (reverse) return !index?0x47bb5537:0x84333578;
        return !index?0xb50c63fd:0x7fbdebdb;
    case 2:
        if (reverse) return !index?0xa169c33f:0x898a56b3;
        return !index?0xecb0ef30:0x996f7dd3;
    }
    return 0;
}
class StickStart : public Unk_JoypadAttachment {
    int stick;
    bool centered=true;
    float last=0;
public:
    explicit StickStart(int i):stick(i) {}
    ~StickStart() override;
    void vf_10(Unk_Joypad*,int,float) override;
    float vf_18() override;
    uint32_t vf_20() override;
};

// @func 0x002efb80 sym=_ZN10StickStartD2Ev


// @func 0x002efb90 sym=_ZN10StickStartD0Ev
StickStart::~StickStart() {}

// @func 0x002efba0
void StickStart::vf_10(Unk_Joypad* pad,int,float now)
{
    Unk_JoypadVec2 v;
    sub_0a457c0(pad,&v,stick,g_151a4dc,g_151a4e0);
    bool idle=v.x==0 && v.y==0;
    if (!idle && centered) last=now;
    centered=idle;
}

// @func 0x002efc20
float StickStart::vf_18() { return last; }

// @func 0x002efc30
// Q14: condition written negated (the zero case is the first constant loaded).
uint32_t StickStart::vf_20() { return !stick?0x448de053:0xe220b79f; }
class StickDoubleTap : public Unk_JoypadAttachment {
    float last=0;
    int right;
    float previous=0,center=0;
public:
    explicit StickDoubleTap(int r):right(r) {}
    ~StickDoubleTap() override;
    void vf_10(Unk_Joypad*,int,float) override;
    float vf_18() override;
    uint32_t vf_20() override;
    void vf_28() override;
};

// @func 0x002efc50 sym=_ZN14StickDoubleTapD2Ev


// @func 0x002efc60 sym=_ZN14StickDoubleTapD0Ev
StickDoubleTap::~StickDoubleTap() {}

// @func 0x002efc70
void StickDoubleTap::vf_10(Unk_Joypad* pad,int,float now)
{
    Unk_JoypadVec2 v;
    sub_0a457c0(pad,&v,0,0.5f,1);
    if (sqrtf(v.x*v.x+v.y*v.y)==0) center=now;
    if (now-center<0.5f && center>previous && (!right?v.x<0:v.x>0)) {
        if (now-previous<1) last=now;
        previous=now;
    }
}

// @func 0x002efd50
float StickDoubleTap::vf_18() { return last; }

// @func 0x002efd60
// Q14: as StickStart::vf_20.
uint32_t StickDoubleTap::vf_20() { return !right?0xceba09fb:0xce812e8f; }

// @func 0x002efd80
void StickDoubleTap::vf_28()
{
    last=0;
    previous=0;
    center=0;
}

class PadShake : public Unk_JoypadAttachment {
    __m128 samples[30];
    float times[30],last;
public:
    PadShake() { vf_28(); }
    ~PadShake() override;
    void vf_10(Unk_Joypad*,int,float) override;
    float vf_18() override;
    uint32_t vf_20() override;
    void vf_28() override;
};
static_assert(sizeof(PadShake)==0x270,"TU369 history layout");

// @func 0x002efd90 sym=_ZN8PadShakeD2Ev


// @func 0x002efda0 sym=_ZN8PadShakeD0Ev
PadShake::~PadShake() {}
static float magnitude369(__m128 v)
{
    float s=v[2]*v[2]+(v[0]*v[0]+v[1]*v[1]);
    if (!(s>=1.17549435e-38f)) return 0;
    float r=_mm_cvtss_f32(_mm_rsqrt_ss(_mm_set_ss(s)));
    return s*(r+0.5f*r*(1-r*r*s));
}

// @func 0x002efdb0
void PadShake::vf_10(Unk_Joypad* pad,int,float now)
{
    for (int i=29;i>0;--i) {
        samples[i]=samples[i-1];
        times[i]=times[i-1];
    }
    const float* a=pad->m_accelSmooth;
    samples[0]=_mm_setr_ps(a[0],a[1],a[2],a[1]);
    times[0]=now;
    float extrema[30],stamps[30];
    int count=0;
    for (int i=1;i<29;++i) {
        float x=magnitude369(samples[i]);
        float product=(x-magnitude369(samples[i-1]))*(x-magnitude369(samples[i+1]));
        if (!__builtin_signbit(product)) {
            extrema[count]=x;
            stamps[count++]=times[i];
        }
    }
    for (int i=1;i<count;++i) {
        if (fabsf(extrema[i]-extrema[i-1])<0.4f) continue;
        for (int j=i+1;j<count;++j) {
            if (fabsf(extrema[j]-extrema[j-1])<0.4f) continue;
            if (stamps[i]-stamps[j]<1.0f) {
                last=stamps[i];
                return;
            }
            break;
        }
    }
}

// @func 0x002f0140
float PadShake::vf_18() { return last; }

// @func 0x002f0150
uint32_t PadShake::vf_20() { return 0xe4def948; }

// @func 0x002f0160
void PadShake::vf_28()
{
    for (int i=0;i<30;++i) samples[i]=_mm_setzero_ps();
    for (int i=0;i<30;++i) times[i]=0;
    last=0;
}

// @func 0x002ef510
void sub_02ef510(Unk_JoypadAttachment*** out,uint32_t* count)
{
    Unk_AllocContext ctx={0x13};
    PushAllocator(&ctx,"",0,"");
    auto list=new Unk_JoypadAttachment*[13];
    for (int i=0;i<4;++i) list[i]=new StickRotation(1-i/2,i%2,4);
    list[4]=new StickStart(1);
    list[5]=new StickStart(0);
    list[6]=new StickDoubleTap(1);
    list[7]=new StickDoubleTap(0);
    list[8]=new PadShake;
    for (int i=0;i<4;++i) list[9+i]=new StickRotation(1-i/2,i%2,2);
    *out=list;
    *count=13;
    PopAllocator();
}
