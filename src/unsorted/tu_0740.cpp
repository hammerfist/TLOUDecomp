// TU 740, 0x0743be0..0x0746d52, 15 functions.
// No source path string. Module inferred from neighbouring camera TUs.
#include "unk/camera-pose-recon.h"
#include "unk/spline.h"
#include "unk/ndphys.h"
#include "unk/msg.h"

using namespace Unk_Cam;
using Spline=Unk_CatmullRom;
extern U8 g_1637a68;
extern float g_1637a7c;
struct Composite939;
struct Body939;
Body939* sub_091e1f0(Composite939*);
Unk_CatmullRomParam sub_0786e20(const Spline*,float);
float sub_0786030(const Spline*,I32,float);
float sub_0745d90(const Spline*,float);
void sub_0c84610(U32);
struct SplineStart:Unk_CameraStartInfo {
    U32 id=0,mode=0;
    float speed=1,duration;
};
struct SplineSettings:Unk_CameraSettings {
    U32 mode;
    bool useDelta;
    alignas(16) Unk_Vec4 offset;
};
// File-local member wrappers: the constructor initialises these members in declaration order
// (handle, the two velocities, water, controller), so their initialisers are member constructors.
struct SplineHandle:Unk_CatmullRomHandle { SplineHandle() { sub_078aff0(this); } };
struct SplineWater:Unk_WaterDetector { SplineWater() { sub_0948730(); } };
class CameraControlSpline:public CameraControl {
public:
    CameraControlSpline();
    ~CameraControlSpline() override;
    bool vf_190(const Unk_CameraStartInfo&) override;
    Unk_CameraBlend vf_188(const Unk_CameraStartInfo&) override;
    Unk_CameraLocation vf_1b8(const Unk_CameraLocation&) override;
    EntitySpawner* read(SplineSettings*,U32,U32);
    void setup(U32);
    void sample(Locator&,float&,float&,float&,Locator&,float&,bool);
    void updateUp();
    Unk_Vec4 getUp() const;

    U32 mode;
    bool track,additive,delta,alignUp;
    U8 pad_1d4[12];
    Unk_Vec4 up;
    BoundFrame frame;
    float speed,duration;
    U8 pad_258[8];
    Unk_Camera1d0 tracking;
    Unk_Camera1f4 effects;
    U32 splineId;
    SplineHandle handle;
    EntitySpawner* spawners[128];
    float fov[128],values44[128],values48[128];
    I32 indices[128];
    float heights[128];
    I32 count;
    float distanceVelocity=0,paramVelocity=0,param,lastParam;
    Locator pose;
    float currentFov,current44,current48,height;
    float maxBacktrack,scale,maxParam;
    SplineWater water;
    float waterY;
    Unk_PidController controller;
    Unk_Vec4 offset;

    Spline* spline() {
        if (handle.m_index==0xffffffff) return nullptr;
        auto& s=sub_0782cd0(&g_1643670)[handle.m_index].m_spline;
        return s.m_pData==handle.m_pData?&s:nullptr;
    }
    void initialPose() {
        Locator change;
        sample(pose,currentFov,current44,current48,change,height,false);
    }
};
static_assert(sizeof(CameraControlSpline)==0x1200,"Spline camera size");

static Locator interpolate(const Locator& a,const Locator& b,float t)
{
    Locator result;
    __m128 weight=_mm_set1_ps(t);
    vec(&result,0)=vec(&a,0)+(vec(&b,0)-vec(&a,0))*weight;
    at<Unk_Vec4>(&result,16)=sub_0cd19b0(at<Unk_Vec4>(&a,16),at<Unk_Vec4>(&b,16),Unk_Vec4(weight));
    return result;
}
static Locator displacement(EntitySpawner* s)
{
    Process* p=sub_0796160(s);
    if (!p) return identity();
    auto* composite=at<Composite939*>(p,0x210);
    if (!composite) return identity();
    auto* body=sub_091e1f0(composite);
    if (!body) return identity();
    Locator a=world(at<Locator>(s,0),at<Locator>(body,0));
    Locator b=world(at<Locator>(s,0),at<Locator>(body,0x20));
    vec(&a,0)-=vec(&b,0);
    vec(&a,16)=multiply(conjugate(vec(&b,16)),vec(&a,16));
    return a;
}

// @func 0x00743be0 sym=_ZL31CameraControlSpline_TypeFactoryPvS_
__attribute__((used)) static void* CameraControlSpline_TypeFactory(void*,void* mem)
{
    if (!mem) mem=operator new(0x1200);
    return new(mem) CameraControlSpline;
}

// @func 0x00743c70
CameraControlSpline::CameraControlSpline()
{
}

// @func 0x00743ce0
bool CameraControlSpline::vf_190(const Unk_CameraStartInfo& info)
{
    return CameraControl::vf_190(info) && splineId==((const SplineStart&)info).id;
}

// @func 0x00743d10
Unk_CameraBlend CameraControlSpline::vf_188(const Unk_CameraStartInfo& base)
{
    const auto& info=(const SplineStart&)base;
    auto b=sub_0742b10(base);
    assign(field_d0,resolve(info.m_hTarget));
    speed=info.speed;
    duration=info.duration;
    at<U8>(this,0xe8)|=0x28;
    mode=info.mode;
    splineId=info.id;
    U32 settings=info.m_dcSettingsId;
    if (info.m_spawnerId) if (auto* sp=sub_07a0730(g_1524a70.field_48,info.m_spawnerId))
        if (auto* v=sub_079ea80(at<Unk_EntityDbTable*>(sp,0x68),0x6e0e10c1))
            settings=sub_079eba0(v,&settings);
    SplineSettings config;
    read(&config,settings?settings:0xb8b2bf68,info.m_spawnerId);
    additive=true;
    track=config.mode==0;
    delta=config.useDelta;
    setup(info.id);
    if (mode==2) {
        param=0;
        initialPose();
    }
    sub_074a020(m_screenIndex);
    sub_074f560();
    maxBacktrack=0;
    offset=config.offset;
    return b;
}

// @func 0x00743f60
EntitySpawner* CameraControlSpline::read(SplineSettings* settings,U32 id,U32 spawnerId)
{
    *settings=*(const SplineSettings*)dc(id);
    auto* sp=sub_07a0730(g_1524a70.field_48,spawnerId);
    sub_07429b0(settings,sp);
    return sp;
}

template<class T> static void swapKey(T& a,T& b) { T tmp=a; a=b; b=tmp; }

// @func 0x00744080
void CameraControlSpline::setup(U32 id)
{
    sub_078b000(&handle,sub_07824a0(&g_1643670,id,0));
    count=0;
    auto* path=spline();
    if (!path) return;
    auto entry=[path](U32 key) -> const Unk_ParamEntry* {
        const auto* data=path->m_pData;
        return data?sub_07a3700(key,at<I32>(data,0x18),at<Unk_ParamEntry*>(data,0x20)):nullptr;
    };
    auto flag=[&](U32 key,bool def) {
        auto* e=entry(key);
        return e?*sub_07a3770(e,&def):def;
    };
    delta=flag(0x6339f2f8,delta);
    track=!flag(0x065e47dc,!track);
    additive=!flag(0xf313e329,!additive);
    alignUp=flag(0xe014863f,false);
    scale=1;
    if (auto* e=entry(0x27aca821)) scale=*sub_07a3790(e,&scale);
    auto* levels=g_1524a70.field_48;
    for (U32 i=0;i<at<U32>(levels,0x48);i++) {
        void* level=at<void**>(levels,0x50)[i];
        void* list=at<void*>(level,0x198);
        if (!list) continue;
        for (int j=0;j<at<I32>(list,0x10);j++) {
            auto* s=at<EntitySpawner**>(list,8)[j];
            auto* table=at<Unk_EntityDbTable*>(s,0x68);
            auto* key=sub_079ea80(table,0x4ac9e1ee);
            U32 none=0;
            if ((key?sub_079eba0(key,&none):0)!=id) continue;
            auto readFloat=[table](U32 key,float def) {
                auto* v=sub_079ea80(table,key);
                return v?sub_079ebe0(v,&def):def;
            };
            float f=readFloat(0x6fbd6d25,75);
            float a=readFloat(0xe911398f,-1);
            float b=readFloat(0x32b461db,-1);
            I32 index=-1;
            if (auto* v=sub_079ea80(table,0x05c73d34)) index=sub_079eb40(v,&index);
            float h=readFloat(0x81bea8f3,0);
            if (index==-1) continue;
            spawners[count]=s;
            indices[count]=index;
            fov[count]=f;
            values44[count]=a;
            values48[count]=b;
            heights[count++]=h;
        }
    }
    for (int i=0;i<count;i++) for (int j=i+1;j<count;j++) if (indices[j]<indices[i]) {
        swapKey(indices[i],indices[j]);
        swapKey(spawners[i],spawners[j]);
        swapKey(fov[i],fov[j]);
        swapKey(values44[i],values44[j]);
        swapKey(values48[i],values48[j]);
        swapKey(heights[i],heights[j]);
    }
    distanceVelocity=0;
    controller.sub_0c01150();
    controller.sub_0c01160(3.5f,2,0,5);
    auto* target=resolve(field_d0);
    Unk_Vec4 pos=target?targetPoint(target):Unk_Vec4(_mm_setzero_ps());
    param=lastParam=maxParam=sub_0787b80(spline(),&pos,-1,nullptr);
    if (count>0) initialPose();
    waterY=fl(&pose,4);
}

// @func 0x00744840
void CameraControlSpline::sample(Locator& loc,float& f,float& a,float& b,
                                        Locator& change,float& h,bool)
{
    if (!spline()) setup(splineId);
    Spline* path=spline();
    if (!path) {
        count=0;
        loc=sub_074a020(m_screenIndex);
        f=g_172db10[m_screenIndex].m_fov;
        a=b=-1;
        h=0;
        return;
    }
    Unk_Vec4 pos(_mm_setzero_ps());
    if (resolve(field_d0)) {
        pos=targetPoint(resolve(field_d0));
        vec(&pos,0)+=vec(&offset,0);
    }
    float nearest=sub_0787b80(path,&pos,-1,nullptr);
    lastParam=param;
    switch (mode) {
    case 0: case 3: damp(param,paramVelocity,nearest,10*speed,GetProcessDeltaTime()); break;
    case 1: param=nearest; break;
    case 2: param=duration<0.01f?1:clamp(param+GetProcessDeltaTime()/duration); break;
    }
    maxParam=high(maxParam,param);
    if (maxParam>param)
        maxBacktrack=high(maxBacktrack,sub_0745d90(path,maxParam)-sub_0745d90(path,param));
    if (g_1637a68) {
        auto seg=sub_0786e20(path,param);
        Unk_Vec4 point,other,tangent;
        EvaluateLocal(path,seg.m_segment,seg.m_t,&point,&other,&tangent);
        sub_0c84610(4);
        sub_0c84640("tt = %f\n",param);
        Unk_SplineDrawParams draw;
        sub_0783050(&draw);
        draw.field_00=at<U64>(&pos,0);
        draw.field_08=20;
        draw.field_0c=10;
        at<U8>(&draw,0x14)=1;
        sub_0789f20(path,&draw);
    }
    if (!count) {
        sub_0bedd70("Error! Spline camera can't find any cameras to associate with %s!\n","");
        return;
    }
    if (count==1) {
        loc=sub_0795d20(spawners[0]);
        f=fov[0];
        a=sub_0a25670(values44[0]);
        b=sub_0a25690(values48[0]);
        h=heights[0];
        return;
    }
    auto controlTime=[&](int i) {
        auto point=sub_07855e0(path,indices[i]);
        return sub_0787b80(path,&point,-1,nullptr);
    };
    bool loop=sub_0785810(path);
    int prev=loop?count-1:0;
    float t0=controlTime(prev);
    for (int i=loop?0:1;i<count;i++) {
        float raw=controlTime(i);
        float t1=raw<t0?raw+1:raw;
        if ((param>=t0 && param<t1) || i==count-1 || (!loop && i==1 && t1>param)) {
            float u=clamp((t1-param)/high(0.001f,t1-t0));
            if (g_1637a68) {
                sub_0c84610(4); sub_0c84640("current index = %d\n",indices[i]);
                sub_0c84610(4); sub_0c84640("u = %f\n",u);
                sub_0c84610(4); sub_0c84640("controlPoint tt = %f\n",t1);
                sub_0c84610(4); sub_0c84640("prev controlPoint tt = %f\n",t0);
            }
            change=interpolate(displacement(spawners[prev]),displacement(spawners[i]),1-u);
            loc=interpolate(sub_0795d20(spawners[prev]),sub_0795d20(spawners[i]),1-u);
            f=u*fov[prev]+(1-u)*fov[i];
            a=u*sub_0a25670(values44[prev])+(1-u)*sub_0a25670(values44[i]);
            b=u*sub_0a25690(values48[prev])+(1-u)*sub_0a25690(values48[i]);
            h=u*heights[prev]+(1-u)*heights[i];
            break;
        }
        prev=i;
        t0=raw;
    }
}

// @func 0x00745d80
void sub_0745d80(CameraControl* c,Unk_CameraSettings* out,const EntitySpawner* sp)
{
    c->sub_07429b0(out,sp);
}

// @func 0x00745d90
float sub_0745d90(const Spline* path,float t)
{
    auto p=sub_0786e20(path,t);
    float d=0;
    for (int i=0;i<p.m_segment-1;i++) d+=sub_0785ff0(path,i);
    return d+sub_0786030(path,p.m_segment,p.m_t);
}

// @func 0x00745e30
void CameraControlSpline::updateUp()
{
    __m128 axis=Y();
    if (auto* p=resolve(field_d0)) {
        auto* parent=at<Process*(*)(Process*)>(*(void**)p,0x438)(p);
        Locator loc=parent?at<BoundFrame>(parent,0xd0).GetLocatorWs():identity();
        axis=rotate3(vec(&loc,16),Y());
    }
    up=Unk_Vec4(axis);
}

// @func 0x00745f70
Unk_Vec4 CameraControlSpline::getUp() const { return up; }

// @func 0x00745f80
Unk_CameraLocation CameraControlSpline::vf_1b8(const Unk_CameraLocation& input)
{
    updateUp();
    if (!count) {
        sub_0c84610(4);
        sub_0c84640("Error! Spline camera can't find any cameras to associate with the current spline %s!\n","");
        return input;
    }
    Locator target,change=identity();
    float f,a,b,h;
    sample(target,f,a,b,change,h,false);
    if (GetProcessDeltaTime()>0) GetProcessDeltaTime();
    if (delta || alignUp) {
        vec(&pose,0)+=vec(&change,0);
        vec(&pose,16)=multiply(vec(&pose,16),vec(&change,16));
    }
    float distance=length3(vec(&target,0)-vec(&pose,0)),remaining=distance;
    damp(remaining,distanceVelocity,0,8*speed,GetProcessDeltaTime());
    float t=distance>0.00001f?1-remaining/distance:1;
    pose=interpolate(pose,target,t);
    currentFov=currentFov*(1-t)+f*t;
    current44=current44*(1-t)+a*t;
    current48=current48*(1-t)+b*t;
    if (height>0) {
        water.Update(at<Unk_Vec4>(&pose,0),5);
        if (water.m_80?at<U8>(&water,0x30)!=0:water.m_pResult!=nullptr) {
            float dt=GetProcessDeltaTime();
            float surface=water.m_80?fl(&water,0x44):fl(water.m_pResult,0x14);
            float step=controller.Update(surface+height-waterY,dt)*dt;
            waterY+=step;
            fl(&pose,4)=waterY;
            if (g_1637a68) {
                sub_0c84610(4); sub_0c84640("Cam Spline Height Above Water: %.2f\n",waterY-surface);
                sub_0c84610(4); sub_0c84640("Cam Spline Y Velocity: %.2f\n",step/dt);
                sub_0c84610(4); sub_0c84640("Cam Spline Y Error accum: %.2f\n",fl(&controller,4));
            }
        }
    }
    Locator loc=pose;
    if (track) {
        Unk_Vec4 point(_mm_setzero_ps());
        if (resolve(field_d0)) {
            point=targetPoint(resolve(field_d0));
            vec(&point,0)+=vec(&offset,0);
        }
        Unk_Vec4 prev(rotate3(vec(&input,16),Z()));
        loc=sub_073bab0(&tracking,(const U8*)&input+0x54,&pose,&point,&prev,currentFov,scale,false,false);
    }
    float lens=currentFov;
    if (additive) {
        loc=effects.sub_0750310(m_screenIndex,loc,1,true);
        lens=effects.sub_0750650(m_screenIndex,lens,1);
    }
    if (mode==3 || alignUp) {
        auto& rotation=at<Unk_Vec4>(&loc,16);
        rotation=sub_0c6e230(Unk_Vec4(rotate3(vec(&rotation,0),Z())),Unk_Vec4(Y()),true);
        if (mode!=3) {
            __m128 axis=vec(&up,0),forward=rotate3(vec(&rotation,0),Z());
            __m128 plane=norm3(forward-axis*UnkV_Dot3(forward,axis),axis);
            auto level=sub_0c6e230(Unk_Vec4(plane),up,true);
            rotation=sub_0cd19b0(rotation,level,Unk_Vec4(_mm_set1_ps(g_1637a7c)));
        }
    }
    return Unk_CameraLocation(loc,lens,current44,current48);
}

// @func 0x00746be0 sym=_ZN19CameraControlSplineD2Ev
// @func 0x00746bf0 sym=_ZN19CameraControlSplineD0Ev
CameraControlSpline::~CameraControlSpline() {}

static const char kName[]="CameraControlSpline";
extern Unk_TypeRecord g_1637938;

// @func 0x00746c10 sym=_GLOBAL__sub_I_tu_0740.cpp
static void registerType()
{
    auto id=StringToStringId(kName,true);
    auto parent=StringToStringId("CameraControl",true);
    sub_0beb8e0(&g_1637938,(void*)kName,id,CameraControlSpline_TypeFactory,0x10000,parent);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1637938,g_1520448);
}
static struct Unk_Init740 { Unk_Init740() { registerType(); } } s_init740;
SplineStart g_16379d0;
Unk_CameraConfig g_1637a40("kCameraSpline",kName,&g_16379d0,0x70,Unk_CameraKind(2,0),Unk_CameraPriority(2));
