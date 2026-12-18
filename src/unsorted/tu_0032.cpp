// TU 32. SyncEase::getNorm named by diagnostic 0x108db00.
// Clock, curve and parameter layouts inferred from the frame calculations. Owner lead.
#include "unk/process.h"
#include "unk/startup.h"
#include <math.h>

struct Unk_SyncFrame {
    U32 frame;
    U32 get() {
        if (!frame) frame=GetContextProcess()->field_b0->m_frame;
        return frame;
    }
};
struct Unk_Sync {
    // The derived curve reuses the four bytes after period at +0x14.
    // A non-POD base permits tail padding reuse in the target ABI.
    Unk_Sync() {}
    void* opaque;
    U32 pong;
    float offset;
    U32 period;
    float phase(U32 tick) const { return fmodf(float(tick%period)+offset,float(period)); }
};
struct Unk_SyncParams {
    void* opaque;
    U32 period;
    float offset;
    U32 pong;
    float first,second;
};
// Four floats start at +0x14 (0x38eb0). Inheritance would insert
// four bytes of tail padding before start.
struct Unk_EaseParams {
    void* opaque;
    U32 period;
    float offset;
    U32 pong;
    float first,second,start,end;
};
static_assert(__builtin_offsetof(Unk_EaseParams, start)==0x1c, "ease start");
struct SyncEase : Unk_Sync {
    float accel,decel,base,ratio,total,start,end;
    float getNorm(Unk_SyncFrame*);
};
struct Unk_SyncLinear : Unk_Sync { float start,end; };
static_assert(sizeof(Unk_SyncLinear)==0x20 && sizeof(SyncEase)==0x30, "curve layout");
static float bound(float x,float low=0,float high=1) { return x<low?low:x>high?high:x; }


// @func 0x00038c30
float sub_0038c30(Unk_Sync* p,Unk_SyncFrame* clock)
{
    auto t=clock->get();
    float n=float(p->period);
    return p->phase(t)/n;
}

// @func 0x00038c90
float sub_0038c90(Unk_Sync* p) { return p->offset/float(p->period); }

// @func 0x00038cb0
void sub_0038cb0(Unk_Sync* p,Unk_SyncFrame* clock,float target)
{
    auto t=clock->get();
    float n=float(p->period);
    float wanted=fmodf(target,n);
    float diff=wanted-p->phase(t)/n;
    p->offset=fmodf(n+n*diff+p->offset,n);
}

// @func 0x00038d60
Unk_SyncFrame* sub_0038d60(Unk_SyncFrame* out,Unk_Sync* p,Unk_SyncFrame* clock)
{
    auto t=clock->get();
    float n=float(p->period);
    float norm=fmodf(n+(float(t%p->period)+p->offset),n)/n;
    out->frame=t+U32(I64(n-n*norm));
    return out;
}

// @func 0x00038df0
void sub_0038df0(Unk_Sync* p,U32 period,bool pong,float offset)
{
    p->pong=pong;
    p->period=period;
    p->offset=fmodf(float(period)*offset,float(period));
}

// @func 0x00038e20
float sub_0038e20(Unk_Sync* p,Unk_SyncFrame* clock)
{
    float value=p->phase(clock->get())/float(p->period);
    if (p->pong&1) {
        value+=value;
        if (value>=1) value=2-value;
    }
    return value;
}

// @func 0x00038eb0
void sub_0038eb0(Unk_EaseParams* p,U32 period,bool pong,void* context,float offset)
{
    p->period=period;
    p->offset=offset;
    p->pong=pong;
    p->first=p->second=p->start=p->end=.15f;
    p->opaque=context;
}

// @func 0x00038ed0
void sub_0038ed0(SyncEase* p,const Unk_EaseParams* params)
{
    p->pong=params->pong;
    p->period=params->period;
    p->offset=fmodf(float(p->period)*params->offset,float(p->period));
    float end=bound(params->end);
    p->start=params->period*bound(params->start,0,1-end);
    p->end=params->period*end;
    float first=bound(params->first),second=bound(params->second,.001f);
    float sum=first+second;
    if (sum>1) first=1-second;
    float last=first+(sum>1?0:1-sum);
    p->accel=first;
    p->decel=last;
    p->base=first*first;
    p->ratio=first/(1-last);
    float middle=first*(last-first);
    p->total=p->base+(middle+middle)+(1-last)*(1-last)*p->ratio;
}

// @func 0x00039060
float SyncEase::getNorm(Unk_SyncFrame* clock)
{
    U32 t=clock->get();
    if (!(pong&1)) {
        sub_0c84610(6);
        sub_0c84a70("<SDW> Attempting to use SyncEase::getNorm() in unsupported non-pong mode.\n");
        return 0;
    }
    float width=(period-(start+end))*.5f;
    float time=phase(t);
    bool rising=time<start+width;
    if (!rising) time-=start+width;
    float pause=rising?start:end;
    float u=(bound(time,pause,pause+width)-pause)/width;
    float value;
    if (u<accel) value=u*u;
    else if (u<decel) value=base+2*(accel*(u-accel));
    else value=total-(1-u)*(1-u)*ratio;
    value/=total;
    return rising?value:1-value;
}

// @func 0x000391d0
void sub_00391d0(Unk_SyncParams* p,U32 period,bool pong,void* context,float offset)
{
    p->period=period;
    p->offset=offset;
    p->pong=pong;
    p->first=p->second=.15f;
    p->opaque=context;
}

// @func 0x000391f0
void sub_00391f0(Unk_SyncLinear* p,const Unk_SyncParams* params)
{
    p->pong=params->pong;
    p->period=params->period;
    p->offset=fmodf(float(p->period)*params->offset,float(p->period));
    float end=bound(params->second);
    p->start=params->period*bound(params->first,0,1-end);
    p->end=params->period*end;
}

// @func 0x000392c0
float sub_00392c0(Unk_SyncLinear* p,Unk_SyncFrame* clock)
{
    float time=p->phase(clock->get());
    float width=p->period-(p->start+p->end);
    if (!(p->pong&1)) return bound((time-p->start)/width);
    width*=.5f;
    if (time<p->start+width) return bound((time-p->start)/width);
    time-=p->start+width;
    return 1-bound((time-p->end)/width);
}
